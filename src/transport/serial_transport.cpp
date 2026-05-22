#include "transport/transport.hpp"

#if defined(_WIN32)
#include "transport/windows_error.hpp"

#include <windows.h>

#include <string>

namespace escpos {
namespace {

// Helpers
std::string BuildPortPath(const char* portName)
{
    std::string name = portName;
    if (name.find("\\\\.\\") == 0) {
        return name;
    }

    return "\\\\.\\" + name;
}

bool MapParity(uint8_t parity, BYTE& value, BOOL& enabled)
{
    switch (parity) {
    case 0:
        value   = NOPARITY;
        enabled = FALSE;
        return true;
    case 1:
        value   = ODDPARITY;
        enabled = TRUE;
        return true;
    case 2:
        value   = EVENPARITY;
        enabled = TRUE;
        return true;
    case 3:
        value   = MARKPARITY;
        enabled = TRUE;
        return true;
    case 4:
        value   = SPACEPARITY;
        enabled = TRUE;
        return true;
    default:
        return false;
    }
}

bool MapStopBits(uint8_t stopBits, BYTE& value)
{
    switch (stopBits) {
    case 1:
        value = ONESTOPBIT;
        return true;
    case 2:
        value = TWOSTOPBITS;
        return true;
    default:
        return false;
    }
}

DWORD WaitTimeout(uint32_t timeoutMs)
{
    return timeoutMs == 0 ? INFINITE : timeoutMs;
}

class HandleGuard {
public:
    explicit HandleGuard(HANDLE handle)
        : handle_(handle)
    {
    }

    ~HandleGuard()
    {
        if (handle_ != INVALID_HANDLE_VALUE) {
            CloseHandle(handle_);
        }
    }

    HANDLE Get() const
    {
        return handle_;
    }

    HANDLE Release()
    {
        HANDLE handle = handle_;
        handle_       = INVALID_HANDLE_VALUE;
        return handle;
    }

private:
    HANDLE handle_;
};

class PendingWrite {
public:
    PendingWrite()
        : event_(CreateEventA(0, TRUE, FALSE, 0))
    {
        ZeroMemory(&overlapped_, sizeof(overlapped_));
        overlapped_.hEvent = event_;
    }

    ~PendingWrite()
    {
        if (event_ != 0) {
            CloseHandle(event_);
        }
    }

    HANDLE Event() const
    {
        return event_;
    }

    OVERLAPPED* Overlapped()
    {
        return &overlapped_;
    }

    bool IsValid() const
    {
        return event_ != 0;
    }

private:
    HANDLE     event_;
    OVERLAPPED overlapped_;
};

enum SerialOpenFailureKind {
    SerialOpenFailureNone,
    SerialOpenFailureOpen,
    SerialOpenFailureConfiguration
};

HANDLE OpenSerialHandle(const char* portName, std::string& error)
{
    std::string portPath = BuildPortPath(portName);
    HANDLE handle        = CreateFileA(
        portPath.c_str(),
        GENERIC_WRITE,
        0,
        0,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OVERLAPPED,
        0);

    if (handle == INVALID_HANDLE_VALUE) {
        error = BuildWindowsError("Serial open failed");
    }

    return handle;
}

void ApplyLineSignals(HANDLE handle, bool dtrEnabled, bool rtsEnabled)
{
    EscapeCommFunction(handle, dtrEnabled ? SETDTR : CLRDTR);
    EscapeCommFunction(handle, rtsEnabled ? SETRTS : CLRRTS);
}

bool SetupConfiguredState(
    HANDLE       handle,
    uint32_t     baudRate,
    BYTE         parityValue,
    BOOL         parityEnabled,
    BYTE         stopBitsValue,
    uint32_t     timeoutMs,
    bool         dtrEnabled,
    bool         rtsEnabled,
    std::string& error)
{
    DCB dcb;
    ZeroMemory(&dcb, sizeof(dcb));
    dcb.DCBlength = sizeof(dcb);

    if (!GetCommState(handle, &dcb)) {
        error = BuildWindowsError("Serial state read failed");
        return false;
    }

    dcb.BaudRate        = baudRate;
    dcb.ByteSize        = 8;
    dcb.Parity          = parityValue;
    dcb.StopBits        = stopBitsValue;
    dcb.fBinary         = TRUE;
    dcb.fParity         = parityEnabled;
    dcb.fOutxCtsFlow    = FALSE;
    dcb.fOutxDsrFlow    = FALSE;
    dcb.fDtrControl     = dtrEnabled ? DTR_CONTROL_ENABLE : DTR_CONTROL_DISABLE;
    dcb.fDsrSensitivity = FALSE;
    dcb.fTXContinueOnXoff = TRUE;
    dcb.fOutX           = FALSE;
    dcb.fInX            = FALSE;
    dcb.fErrorChar      = FALSE;
    dcb.fNull           = FALSE;
    dcb.fRtsControl     = rtsEnabled ? RTS_CONTROL_ENABLE : RTS_CONTROL_DISABLE;
    dcb.fAbortOnError   = FALSE;

    if (!SetCommState(handle, &dcb)) {
        error = BuildWindowsError("Serial state write failed");
        return false;
    }

    COMMTIMEOUTS timeouts;
    ZeroMemory(&timeouts, sizeof(timeouts));
    timeouts.ReadIntervalTimeout         = timeoutMs;
    timeouts.ReadTotalTimeoutConstant    = timeoutMs;
    timeouts.WriteTotalTimeoutConstant   = timeoutMs;
    timeouts.ReadTotalTimeoutMultiplier  = 0;
    timeouts.WriteTotalTimeoutMultiplier = 0;

    if (!SetCommTimeouts(handle, &timeouts)) {
        error = BuildWindowsError("Serial timeout setup failed");
        return false;
    }

    ApplyLineSignals(handle, dtrEnabled, rtsEnabled);
    return true;
}

// Transport
class SerialTransport : public ITransport {
public:
    SerialTransport(HANDLE handle, uint32_t timeoutMs)
        : handle_(handle)
        , timeoutMs_(timeoutMs)
    {
    }

    ~SerialTransport()
    {
        std::string error;
        Close(error);
    }

    bool Write(const uint8_t* data, uint32_t size, std::string& error)
    {
        if (handle_ == INVALID_HANDLE_VALUE) {
            error = "Serial port is closed";
            return false;
        }
        if (data == 0 && size != 0) {
            error = "Serial write data is required";
            return false;
        }

        uint32_t sent = 0;
        while (sent < size) {
            DWORD remaining = static_cast<DWORD>(size - sent);
            DWORD written   = 0;

            PendingWrite* pending = new PendingWrite();
            if (!pending->IsValid()) {
                delete pending;
                error = BuildWindowsError("Serial write event creation failed");
                return false;
            }

            BOOL writeStarted = WriteFile(handle_, data + sent, remaining, 0, pending->Overlapped());
            if (!writeStarted) {
                DWORD code = GetLastError();
                if (code != ERROR_IO_PENDING) {
                    error = BuildWindowsError("Serial write failed");
                    delete pending;
                    return false;
                }

                DWORD waitResult = WaitForSingleObject(pending->Event(), WaitTimeout(timeoutMs_));
                if (waitResult == WAIT_TIMEOUT) {
                    AbortPendingWrite(pending);
                    error = "Serial write timed out";
                    return false;
                }
                if (waitResult != WAIT_OBJECT_0) {
                    error = BuildWindowsError("Serial write wait failed");
                    AbortPendingWrite(pending);
                    return false;
                }
            }

            if (!GetOverlappedResult(handle_, pending->Overlapped(), &written, FALSE)) {
                error = BuildWindowsError("Serial write completion failed");
                delete pending;
                return false;
            }
            delete pending;

            if (written == 0) {
                error = "Serial write wrote zero bytes";
                return false;
            }

            sent += written;
        }

        return true;
    }

    bool Flush(std::string& error)
    {
        if (handle_ == INVALID_HANDLE_VALUE) {
            error = "Serial port is closed";
            return false;
        }

        return true;
    }

    bool Close(std::string& error)
    {
        if (handle_ == INVALID_HANDLE_VALUE) {
            return true;
        }

        HANDLE handle = handle_;
        handle_       = INVALID_HANDLE_VALUE;
        CancelIo(handle);

        if (!CloseHandle(handle)) {
            error = BuildWindowsError("Serial close failed");
            return false;
        }

        return true;
    }

private:
    void AbortPendingWrite(PendingWrite* pending)
    {
        if (handle_ == INVALID_HANDLE_VALUE) {
            return;
        }

        CancelIo(handle_);

        if (pending != 0 && WaitForSingleObject(pending->Event(), 1000) == WAIT_OBJECT_0) {
            DWORD ignored = 0;
            GetOverlappedResult(handle_, pending->Overlapped(), &ignored, FALSE);
            delete pending;
            return;
        }

        HANDLE handle = handle_;
        handle_       = INVALID_HANDLE_VALUE;
        CloseHandle(handle);
    }

    HANDLE   handle_;
    uint32_t timeoutMs_;
};

std::unique_ptr<ITransport> TryOpenConfigured(
    const SerialOpenOptions& options,
    BYTE                     parityValue,
    BOOL                     parityEnabled,
    BYTE                     stopBitsValue,
    SerialOpenFailureKind&   failureKind,
    std::string&             error)
{
    failureKind = SerialOpenFailureNone;

    HandleGuard handle(OpenSerialHandle(options.portName, error));
    if (handle.Get() == INVALID_HANDLE_VALUE) {
        failureKind = SerialOpenFailureOpen;
        return std::unique_ptr<ITransport>();
    }

    if (!SetupConfiguredState(
            handle.Get(),
            options.baudRate,
            parityValue,
            parityEnabled,
            stopBitsValue,
            options.timeoutMs,
            options.dtrEnabled,
            options.rtsEnabled,
            error)) {
        failureKind = SerialOpenFailureConfiguration;
        return std::unique_ptr<ITransport>();
    }

    return std::unique_ptr<ITransport>(new SerialTransport(handle.Release(), options.timeoutMs));
}

std::unique_ptr<ITransport> TryOpenDirect(
    const SerialOpenOptions& options,
    SerialOpenFailureKind&   failureKind,
    std::string&             error)
{
    failureKind = SerialOpenFailureNone;

    HandleGuard handle(OpenSerialHandle(options.portName, error));
    if (handle.Get() == INVALID_HANDLE_VALUE) {
        failureKind = SerialOpenFailureOpen;
        return std::unique_ptr<ITransport>();
    }

    ApplyLineSignals(handle.Get(), options.dtrEnabled, options.rtsEnabled);
    return std::unique_ptr<ITransport>(new SerialTransport(handle.Release(), options.timeoutMs));
}

}

// Factory
std::unique_ptr<ITransport> OpenSerialTransport(
    const char*  portName,
    uint32_t     baudRate,
    uint8_t      parity,
    uint8_t      stopBits,
    uint32_t     timeoutMs,
    std::string& error)
{
    SerialOpenOptions options;
    options.portName    = portName;
    options.baudRate    = baudRate;
    options.parity      = parity;
    options.stopBits    = stopBits;
    options.timeoutMs   = timeoutMs;
    options.openMode    = SerialOpenAuto;
    options.dtrEnabled  = true;
    options.rtsEnabled  = false;

    return OpenSerialTransportEx(options, error);
}

std::unique_ptr<ITransport> OpenSerialTransportEx(
    const SerialOpenOptions& options,
    std::string&             error)
{
    if (options.portName == 0 || options.portName[0] == '\0') {
        error = "Serial port name is required";
        return std::unique_ptr<ITransport>();
    }
    if (options.baudRate == 0) {
        error = "Serial baud rate is required";
        return std::unique_ptr<ITransport>();
    }
    if (options.openMode != SerialOpenConfigured && options.openMode != SerialOpenDirect && options.openMode != SerialOpenAuto) {
        error = "Serial open mode is invalid";
        return std::unique_ptr<ITransport>();
    }

    BYTE parityValue   = NOPARITY;
    BOOL parityEnabled = FALSE;
    BYTE stopBitsValue = ONESTOPBIT;

    if (!MapParity(options.parity, parityValue, parityEnabled)) {
        error = "Serial parity is invalid";
        return std::unique_ptr<ITransport>();
    }
    if (!MapStopBits(options.stopBits, stopBitsValue)) {
        error = "Serial stop bits are invalid";
        return std::unique_ptr<ITransport>();
    }

    SerialOpenFailureKind failureKind = SerialOpenFailureNone;

    if (options.openMode == SerialOpenDirect) {
        return TryOpenDirect(options, failureKind, error);
    }

    std::string configuredError;
    std::unique_ptr<ITransport> transport = TryOpenConfigured(
        options,
        parityValue,
        parityEnabled,
        stopBitsValue,
        failureKind,
        configuredError);

    if (transport || options.openMode == SerialOpenConfigured || failureKind != SerialOpenFailureConfiguration) {
        error = configuredError;
        return transport;
    }

    std::string directError;
    transport = TryOpenDirect(options, failureKind, directError);
    if (transport) {
        error.clear();
        return transport;
    }

    error = configuredError + "; direct serial open fallback failed: " + directError;
    return std::unique_ptr<ITransport>();
}

}

#else

namespace escpos {

// Factory
std::unique_ptr<ITransport> OpenSerialTransport(
    const char*,
    uint32_t,
    uint8_t,
    uint8_t,
    uint32_t,
    std::string& error)
{
    SerialOpenOptions options;
    options.portName    = 0;
    options.baudRate    = 0;
    options.parity      = 0;
    options.stopBits    = 0;
    options.timeoutMs   = 0;
    options.openMode    = SerialOpenAuto;
    options.dtrEnabled  = false;
    options.rtsEnabled  = false;

    return OpenSerialTransportEx(options, error);
}

std::unique_ptr<ITransport> OpenSerialTransportEx(
    const SerialOpenOptions&,
    std::string&             error)
{
    error = "Serial transport is not supported on non Windows builds";
    return std::unique_ptr<ITransport>();
}

}

#endif
