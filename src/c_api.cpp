#include "escpos/escpos.h"
#include "escpos/printer_command.hpp"
#include "transport/transport.hpp"

#include <cstring>
#include <limits>
#include <memory>
#include <new>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

// Handle state
struct PrinterHandle {
    std::unique_ptr<escpos::ITransport> transport;
    std::string                         last_error;
};

struct CommandHandle {
    escpos::PrinterCommand command;
    std::string            last_error;
};

std::string g_last_error;

// Error helpers
void StoreError(std::string& target, const char* message)
{
    try {
        target = message == 0 ? "" : message;
    } catch (...) {
    }
}

void StoreError(std::string& target, const std::string& message)
{
    try {
        target = message;
    } catch (...) {
    }
}

void SetGlobalError(const char* message)
{
    StoreError(g_last_error, message);
}

void SetGlobalError(const std::string& message)
{
    StoreError(g_last_error, message);
}

void SetPrinterError(PrinterHandle* handle, const char* message)
{
    if (handle != 0) {
        StoreError(handle->last_error, message);
        return;
    }

    SetGlobalError(message);
}

void SetPrinterError(PrinterHandle* handle, const std::string& message)
{
    if (handle != 0) {
        StoreError(handle->last_error, message);
        return;
    }

    SetGlobalError(message);
}

void SetCommandError(CommandHandle* handle, const char* message)
{
    if (handle != 0) {
        StoreError(handle->last_error, message);
        return;
    }

    SetGlobalError(message);
}

void ClearPrinterError(PrinterHandle* handle)
{
    SetPrinterError(handle, "");
}

void ClearCommandError(CommandHandle* handle)
{
    SetCommandError(handle, "");
}

int32_t FinishPrinterException(PrinterHandle* handle)
{
    try {
        throw;
    } catch (const std::bad_alloc&) {
        SetPrinterError(handle, "out of memory");
        return ESCPOS_ERROR_OUT_OF_MEMORY;
    } catch (const std::exception& error) {
        SetPrinterError(handle, error.what());
        return ESCPOS_ERROR_UNKNOWN;
    } catch (...) {
        SetPrinterError(handle, "unknown error");
        return ESCPOS_ERROR_UNKNOWN;
    }
}

int32_t FinishCommandException(CommandHandle* handle)
{
    try {
        throw;
    } catch (const std::bad_alloc&) {
        SetCommandError(handle, "out of memory");
        return ESCPOS_ERROR_OUT_OF_MEMORY;
    } catch (const std::exception& error) {
        SetCommandError(handle, error.what());
        return ESCPOS_ERROR_UNKNOWN;
    } catch (...) {
        SetCommandError(handle, "unknown error");
        return ESCPOS_ERROR_UNKNOWN;
    }
}

// Validation helpers
bool IsValidParity(uint8_t value)
{
    return value <= ESCPOS_PARITY_SPACE;
}

bool IsValidStopBits(uint8_t value)
{
    return value == ESCPOS_STOP_BITS_ONE || value == ESCPOS_STOP_BITS_TWO;
}

bool IsValidSerialOpenMode(uint8_t value)
{
    return value == ESCPOS_SERIAL_OPEN_CONFIGURED ||
           value == ESCPOS_SERIAL_OPEN_DIRECT ||
           value == ESCPOS_SERIAL_OPEN_AUTO;
}

bool IsValidAlignment(uint8_t value)
{
    return value <= ESCPOS_ALIGN_RIGHT;
}

bool IsValidCutMode(uint8_t value)
{
    return value <= ESCPOS_CUT_PARTIAL;
}

bool IsValidBarcodeType(uint8_t value)
{
    return value >= ESCPOS_BARCODE_UPC_A && value <= ESCPOS_BARCODE_CODE128;
}

bool IsValidHriPosition(uint8_t value)
{
    return value <= ESCPOS_HRI_BOTH;
}

bool IsValidQrErrorLevel(uint8_t value)
{
    return value >= ESCPOS_QR_ERROR_L && value <= ESCPOS_QR_ERROR_H;
}

bool IsValidTransmitStatus(uint8_t value)
{
    return value == 1 || value == 2 || value == 49 || value == 50;
}

bool IsNotSupported(const std::string& error)
{
    return error.find("not supported") != std::string::npos;
}

// Copy helpers
int32_t CopyStringToBuffer(const std::string& text, char* buffer, uint32_t bufferSize, uint32_t* requiredSize)
{
    if (text.size() >= std::numeric_limits<uint32_t>::max()) {
        return ESCPOS_ERROR_BUFFER_TOO_SMALL;
    }

    const uint32_t required = static_cast<uint32_t>(text.size() + 1);

    if (requiredSize != 0) {
        *requiredSize = required;
    }

    if (buffer == 0 || bufferSize < required) {
        return ESCPOS_ERROR_BUFFER_TOO_SMALL;
    }

    std::memcpy(buffer, text.c_str(), required);
    return ESCPOS_OK;
}

int32_t CopyBytesToBuffer(const uint8_t* data, uint32_t size, uint8_t* buffer, uint32_t bufferSize, uint32_t* requiredSize)
{
    if (requiredSize != 0) {
        *requiredSize = size;
    }

    if (size == 0) {
        return ESCPOS_OK;
    }

    if (buffer == 0 || bufferSize < size) {
        return ESCPOS_ERROR_BUFFER_TOO_SMALL;
    }

    std::memcpy(buffer, data, size);
    return ESCPOS_OK;
}

int32_t ValidateByteInput(CommandHandle* handle, const uint8_t* data, uint32_t size)
{
    if (data == 0 && size != 0) {
        SetCommandError(handle, "data is required");
        return ESCPOS_ERROR_INVALID_ARGUMENT;
    }

    return ESCPOS_OK;
}

// Command runner
template <typename Action>
int32_t RunCommand(escpos_command_t command, Action action)
{
    CommandHandle* handle = reinterpret_cast<CommandHandle*>(command);

    if (handle == 0) {
        SetGlobalError("invalid command handle");
        return ESCPOS_ERROR_INVALID_ARGUMENT;
    }

    try {
        const int32_t result = action(*handle);

        if (result == ESCPOS_OK) {
            ClearCommandError(handle);
        }

        return result;
    } catch (...) {
        return FinishCommandException(handle);
    }
}

}

// Transport API
extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_open_serial(
    const char*        port_name,
    uint32_t           baud_rate,
    uint8_t            parity,
    uint8_t            stop_bits,
    uint32_t           timeout_ms,
    escpos_printer_t*  printer)
{
    return escpos_open_serial_ex(
        port_name,
        baud_rate,
        parity,
        stop_bits,
        timeout_ms,
        ESCPOS_SERIAL_OPEN_AUTO,
        1,
        0,
        printer);
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_open_serial_ex(
    const char*        port_name,
    uint32_t           baud_rate,
    uint8_t            parity,
    uint8_t            stop_bits,
    uint32_t           timeout_ms,
    uint8_t            open_mode,
    uint8_t            dtr_enabled,
    uint8_t            rts_enabled,
    escpos_printer_t*  printer)
{
    if (printer == 0) {
        SetGlobalError("printer output handle is required");
        return ESCPOS_ERROR_INVALID_ARGUMENT;
    }

    *printer = 0;

    if (port_name == 0 || port_name[0] == '\0' || baud_rate == 0 || !IsValidParity(parity) ||
        !IsValidStopBits(stop_bits) || !IsValidSerialOpenMode(open_mode)) {
        SetGlobalError("invalid serial options");
        return ESCPOS_ERROR_INVALID_ARGUMENT;
    }

    try {
        std::string error;
        escpos::SerialOpenOptions options;
        options.portName    = port_name;
        options.baudRate    = baud_rate;
        options.parity      = parity;
        options.stopBits    = stop_bits;
        options.timeoutMs   = timeout_ms;
        options.openMode    = static_cast<escpos::SerialOpenMode>(open_mode);
        options.dtrEnabled  = dtr_enabled != 0;
        options.rtsEnabled  = rts_enabled != 0;

        std::unique_ptr<escpos::ITransport> transport = escpos::OpenSerialTransportEx(options, error);

        if (!transport) {
            SetGlobalError(error);
            return IsNotSupported(error) ? ESCPOS_ERROR_NOT_SUPPORTED : ESCPOS_ERROR_OPEN_FAILED;
        }

        std::unique_ptr<PrinterHandle> handle(new PrinterHandle());
        handle->transport = std::move(transport);
        ClearPrinterError(handle.get());
        *printer = handle.release();
        return ESCPOS_OK;
    } catch (...) {
        return FinishPrinterException(0);
    }
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_open_tcp(
    const char*        host,
    uint16_t           port,
    uint32_t           timeout_ms,
    escpos_printer_t*  printer)
{
    if (printer == 0) {
        SetGlobalError("printer output handle is required");
        return ESCPOS_ERROR_INVALID_ARGUMENT;
    }

    *printer = 0;

    if (host == 0 || host[0] == '\0' || port == 0) {
        SetGlobalError("invalid tcp options");
        return ESCPOS_ERROR_INVALID_ARGUMENT;
    }

    try {
        std::string error;
        std::unique_ptr<escpos::ITransport> transport = escpos::OpenTcpTransport(host, port, timeout_ms, error);

        if (!transport) {
            SetGlobalError(error);
            return IsNotSupported(error) ? ESCPOS_ERROR_NOT_SUPPORTED : ESCPOS_ERROR_OPEN_FAILED;
        }

        std::unique_ptr<PrinterHandle> handle(new PrinterHandle());
        handle->transport = std::move(transport);
        ClearPrinterError(handle.get());
        *printer = handle.release();
        return ESCPOS_OK;
    } catch (...) {
        return FinishPrinterException(0);
    }
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_open_spooler(
    const char*        printer_name,
    const char*        document_name,
    escpos_printer_t*  printer)
{
    if (printer == 0) {
        SetGlobalError("printer output handle is required");
        return ESCPOS_ERROR_INVALID_ARGUMENT;
    }

    *printer = 0;

    if (printer_name == 0 || printer_name[0] == '\0') {
        SetGlobalError("printer name is required");
        return ESCPOS_ERROR_INVALID_ARGUMENT;
    }

    try {
        std::string error;
        std::unique_ptr<escpos::ITransport> transport = escpos::OpenSpoolerTransport(printer_name, document_name, error);

        if (!transport) {
            SetGlobalError(error);
            return IsNotSupported(error) ? ESCPOS_ERROR_NOT_SUPPORTED : ESCPOS_ERROR_OPEN_FAILED;
        }

        std::unique_ptr<PrinterHandle> handle(new PrinterHandle());
        handle->transport = std::move(transport);
        ClearPrinterError(handle.get());
        *printer = handle.release();
        return ESCPOS_OK;
    } catch (...) {
        return FinishPrinterException(0);
    }
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_write(
    escpos_printer_t   printer,
    const uint8_t*     data,
    uint32_t           size)
{
    PrinterHandle* handle = reinterpret_cast<PrinterHandle*>(printer);

    if (handle == 0 || !handle->transport) {
        SetGlobalError("invalid printer handle");
        return ESCPOS_ERROR_INVALID_ARGUMENT;
    }

    if (data == 0 && size != 0) {
        SetPrinterError(handle, "data is required");
        return ESCPOS_ERROR_INVALID_ARGUMENT;
    }

    try {
        std::string error;

        if (!handle->transport->Write(data, size, error)) {
            SetPrinterError(handle, error);
            return ESCPOS_ERROR_IO;
        }

        ClearPrinterError(handle);
        return ESCPOS_OK;
    } catch (...) {
        return FinishPrinterException(handle);
    }
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_flush(
    escpos_printer_t   printer)
{
    PrinterHandle* handle = reinterpret_cast<PrinterHandle*>(printer);

    if (handle == 0 || !handle->transport) {
        SetGlobalError("invalid printer handle");
        return ESCPOS_ERROR_INVALID_ARGUMENT;
    }

    try {
        std::string error;

        if (!handle->transport->Flush(error)) {
            SetPrinterError(handle, error);
            return ESCPOS_ERROR_IO;
        }

        ClearPrinterError(handle);
        return ESCPOS_OK;
    } catch (...) {
        return FinishPrinterException(handle);
    }
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_close(
    escpos_printer_t   printer)
{
    PrinterHandle* handle = reinterpret_cast<PrinterHandle*>(printer);

    if (handle == 0) {
        SetGlobalError("invalid printer handle");
        return ESCPOS_ERROR_INVALID_ARGUMENT;
    }

    try {
        std::string error;
        const bool ok = !handle->transport || handle->transport->Close(error);

        delete handle;

        if (!ok) {
            SetGlobalError(error);
            return ESCPOS_ERROR_IO;
        }

        SetGlobalError("");
        return ESCPOS_OK;
    } catch (...) {
        delete handle;
        return FinishPrinterException(0);
    }
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_get_last_error(
    escpos_printer_t   printer,
    char*              buffer,
    uint32_t           buffer_size,
    uint32_t*          required_size)
{
    PrinterHandle* handle = reinterpret_cast<PrinterHandle*>(printer);

    try {
        const std::string& error = handle != 0 ? handle->last_error : g_last_error;
        return CopyStringToBuffer(error, buffer, buffer_size, required_size);
    } catch (...) {
        return FinishPrinterException(handle);
    }
}

// Command handle API
extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_create(
    escpos_command_t*  command)
{
    if (command == 0) {
        SetGlobalError("command output handle is required");
        return ESCPOS_ERROR_INVALID_ARGUMENT;
    }

    *command = 0;

    try {
        std::unique_ptr<CommandHandle> handle(new CommandHandle());
        ClearCommandError(handle.get());
        *command = handle.release();
        return ESCPOS_OK;
    } catch (...) {
        return FinishCommandException(0);
    }
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_destroy(
    escpos_command_t   command)
{
    CommandHandle* handle = reinterpret_cast<CommandHandle*>(command);

    if (handle == 0) {
        SetGlobalError("invalid command handle");
        return ESCPOS_ERROR_INVALID_ARGUMENT;
    }

    delete handle;
    SetGlobalError("");
    return ESCPOS_OK;
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_clear(
    escpos_command_t   command)
{
    return RunCommand(command, [](CommandHandle& handle) -> int32_t {
        handle.command.Clear();
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_data_size(
    escpos_command_t   command,
    uint32_t*          size)
{
    CommandHandle* handle = reinterpret_cast<CommandHandle*>(command);

    if (handle == 0 || size == 0) {
        SetGlobalError("command handle and size output are required");
        return ESCPOS_ERROR_INVALID_ARGUMENT;
    }

    try {
        if (handle->command.Size() > std::numeric_limits<uint32_t>::max()) {
            SetCommandError(handle, "command data is too large");
            return ESCPOS_ERROR_BUFFER_TOO_SMALL;
        }

        *size = static_cast<uint32_t>(handle->command.Size());
        ClearCommandError(handle);
        return ESCPOS_OK;
    } catch (...) {
        return FinishCommandException(handle);
    }
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_copy_data(
    escpos_command_t   command,
    uint8_t*           buffer,
    uint32_t           buffer_size,
    uint32_t*          required_size)
{
    CommandHandle* handle = reinterpret_cast<CommandHandle*>(command);

    if (handle == 0) {
        SetGlobalError("invalid command handle");
        return ESCPOS_ERROR_INVALID_ARGUMENT;
    }

    try {
        uint32_t size  = 0;
        int32_t result = escpos_command_data_size(command, &size);

        if (result != ESCPOS_OK) {
            return result;
        }

        result = CopyBytesToBuffer(handle->command.Bytes(), size, buffer, buffer_size, required_size);

        if (result == ESCPOS_OK) {
            ClearCommandError(handle);
        } else {
            SetCommandError(handle, "buffer is too small");
        }

        return result;
    } catch (...) {
        return FinishCommandException(handle);
    }
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_get_last_error(
    escpos_command_t   command,
    char*              buffer,
    uint32_t           buffer_size,
    uint32_t*          required_size)
{
    CommandHandle* handle = reinterpret_cast<CommandHandle*>(command);

    try {
        const std::string& error = handle != 0 ? handle->last_error : g_last_error;
        return CopyStringToBuffer(error, buffer, buffer_size, required_size);
    } catch (...) {
        return FinishCommandException(handle);
    }
}

// Core commands
extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_initialize(
    escpos_command_t   command)
{
    return RunCommand(command, [](CommandHandle& handle) -> int32_t {
        handle.command.Initialize();
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_raw(
    escpos_command_t   command,
    const uint8_t*     data,
    uint32_t           size)
{
    return RunCommand(command, [data, size](CommandHandle& handle) -> int32_t {
        const int32_t result = ValidateByteInput(&handle, data, size);

        if (result != ESCPOS_OK) {
            return result;
        }

        handle.command.Raw(data, size);
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_line_feed(
    escpos_command_t   command)
{
    return RunCommand(command, [](CommandHandle& handle) -> int32_t {
        handle.command.LineFeed();
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_feed_lines(
    escpos_command_t   command,
    uint8_t            lines)
{
    return RunCommand(command, [lines](CommandHandle& handle) -> int32_t {
        handle.command.FeedLines(lines);
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_horizontal_tab(
    escpos_command_t   command)
{
    return RunCommand(command, [](CommandHandle& handle) -> int32_t {
        handle.command.HorizontalTab();
        return ESCPOS_OK;
    });
}

// Text and layout commands
extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_text_bytes(
    escpos_command_t   command,
    const uint8_t*     data,
    uint32_t           size)
{
    return RunCommand(command, [data, size](CommandHandle& handle) -> int32_t {
        const int32_t result = ValidateByteInput(&handle, data, size);

        if (result != ESCPOS_OK) {
            return result;
        }

        handle.command.TextBytes(data, size);
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_select_code_page(
    escpos_command_t   command,
    uint8_t            code_page)
{
    return RunCommand(command, [code_page](CommandHandle& handle) -> int32_t {
        handle.command.SelectCodePage(code_page);
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_select_international_set(
    escpos_command_t   command,
    uint8_t            set_id)
{
    return RunCommand(command, [set_id](CommandHandle& handle) -> int32_t {
        handle.command.SelectInternationalSet(set_id);
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_align(
    escpos_command_t   command,
    uint8_t            alignment)
{
    return RunCommand(command, [alignment](CommandHandle& handle) -> int32_t {
        if (!IsValidAlignment(alignment)) {
            SetCommandError(&handle, "invalid alignment");
            return ESCPOS_ERROR_INVALID_ARGUMENT;
        }

        handle.command.Align(static_cast<escpos::Alignment>(alignment));
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_bold(
    escpos_command_t   command,
    uint8_t            enabled)
{
    return RunCommand(command, [enabled](CommandHandle& handle) -> int32_t {
        handle.command.Bold(enabled != 0);
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_underline(
    escpos_command_t   command,
    uint8_t            mode)
{
    return RunCommand(command, [mode](CommandHandle& handle) -> int32_t {
        if (mode > 2) {
            SetCommandError(&handle, "invalid underline mode");
            return ESCPOS_ERROR_INVALID_ARGUMENT;
        }

        handle.command.Underline(mode);
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_double_strike(
    escpos_command_t   command,
    uint8_t            enabled)
{
    return RunCommand(command, [enabled](CommandHandle& handle) -> int32_t {
        handle.command.DoubleStrike(enabled != 0);
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_reverse(
    escpos_command_t   command,
    uint8_t            enabled)
{
    return RunCommand(command, [enabled](CommandHandle& handle) -> int32_t {
        handle.command.Reverse(enabled != 0);
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_upside_down(
    escpos_command_t   command,
    uint8_t            enabled)
{
    return RunCommand(command, [enabled](CommandHandle& handle) -> int32_t {
        handle.command.UpsideDown(enabled != 0);
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_select_font(
    escpos_command_t   command,
    uint8_t            font)
{
    return RunCommand(command, [font](CommandHandle& handle) -> int32_t {
        if (font > 1) {
            SetCommandError(&handle, "invalid font");
            return ESCPOS_ERROR_INVALID_ARGUMENT;
        }

        handle.command.SelectFont(font);
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_text_size(
    escpos_command_t   command,
    uint8_t            width,
    uint8_t            height)
{
    return RunCommand(command, [width, height](CommandHandle& handle) -> int32_t {
        if (width < 1 || width > 8 || height < 1 || height > 8) {
            SetCommandError(&handle, "invalid text size");
            return ESCPOS_ERROR_INVALID_ARGUMENT;
        }

        handle.command.TextSize(width, height);
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_character_spacing(
    escpos_command_t   command,
    uint8_t            spacing)
{
    return RunCommand(command, [spacing](CommandHandle& handle) -> int32_t {
        handle.command.CharacterSpacing(spacing);
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_line_spacing(
    escpos_command_t   command,
    uint8_t            spacing)
{
    return RunCommand(command, [spacing](CommandHandle& handle) -> int32_t {
        handle.command.LineSpacing(spacing);
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_default_line_spacing(
    escpos_command_t   command)
{
    return RunCommand(command, [](CommandHandle& handle) -> int32_t {
        handle.command.DefaultLineSpacing();
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_left_margin(
    escpos_command_t   command,
    uint16_t           dots)
{
    return RunCommand(command, [dots](CommandHandle& handle) -> int32_t {
        handle.command.LeftMargin(dots);
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_print_width(
    escpos_command_t   command,
    uint16_t           dots)
{
    return RunCommand(command, [dots](CommandHandle& handle) -> int32_t {
        handle.command.PrintWidth(dots);
        return ESCPOS_OK;
    });
}

// Cut and cash drawer commands
extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_cut(
    escpos_command_t   command,
    uint8_t            mode)
{
    return RunCommand(command, [mode](CommandHandle& handle) -> int32_t {
        if (!IsValidCutMode(mode)) {
            SetCommandError(&handle, "invalid cut mode");
            return ESCPOS_ERROR_INVALID_ARGUMENT;
        }

        handle.command.Cut(static_cast<escpos::CutMode>(mode));
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_cut_with_feed(
    escpos_command_t   command,
    uint8_t            mode,
    uint8_t            lines)
{
    return RunCommand(command, [mode, lines](CommandHandle& handle) -> int32_t {
        if (!IsValidCutMode(mode)) {
            SetCommandError(&handle, "invalid cut mode");
            return ESCPOS_ERROR_INVALID_ARGUMENT;
        }

        handle.command.CutWithFeed(static_cast<escpos::CutMode>(mode), lines);
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_pulse_drawer(
    escpos_command_t   command,
    uint8_t            pin,
    uint8_t            on_time,
    uint8_t            off_time)
{
    return RunCommand(command, [pin, on_time, off_time](CommandHandle& handle) -> int32_t {
        if (pin > 1) {
            SetCommandError(&handle, "invalid drawer pin");
            return ESCPOS_ERROR_INVALID_ARGUMENT;
        }

        handle.command.PulseDrawer(pin, on_time, off_time);
        return ESCPOS_OK;
    });
}

// Barcode and QR commands
extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_barcode_settings(
    escpos_command_t   command,
    uint8_t            hri_position,
    uint8_t            hri_font,
    uint8_t            width,
    uint8_t            height)
{
    return RunCommand(command, [hri_position, hri_font, width, height](CommandHandle& handle) -> int32_t {
        if (!IsValidHriPosition(hri_position) || hri_font > 1 || width < 2 || width > 6 || height == 0) {
            SetCommandError(&handle, "invalid barcode settings");
            return ESCPOS_ERROR_INVALID_ARGUMENT;
        }

        handle.command.BarcodeSettings(static_cast<escpos::HriPosition>(hri_position), hri_font, width, height);
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_barcode(
    escpos_command_t   command,
    uint8_t            type,
    const uint8_t*     data,
    uint32_t           size)
{
    return RunCommand(command, [type, data, size](CommandHandle& handle) -> int32_t {
        const int32_t result = ValidateByteInput(&handle, data, size);

        if (result != ESCPOS_OK) {
            return result;
        }

        if (!IsValidBarcodeType(type) || size > 255) {
            SetCommandError(&handle, "invalid barcode");
            return ESCPOS_ERROR_INVALID_ARGUMENT;
        }

        handle.command.Barcode(static_cast<escpos::BarcodeType>(type), data, size);
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_qr_code(
    escpos_command_t   command,
    const uint8_t*     data,
    uint32_t           size,
    uint8_t            model,
    uint8_t            cell_size,
    uint8_t            error_level)
{
    return RunCommand(command, [data, size, model, cell_size, error_level](CommandHandle& handle) -> int32_t {
        const int32_t result = ValidateByteInput(&handle, data, size);

        if (result != ESCPOS_OK) {
            return result;
        }

        if (size > 65532 || (model != 1 && model != 2) || cell_size < 1 || cell_size > 16 || !IsValidQrErrorLevel(error_level)) {
            SetCommandError(&handle, "invalid qr code");
            return ESCPOS_ERROR_INVALID_ARGUMENT;
        }

        handle.command.QrCode(data, size, model, cell_size, static_cast<escpos::QrErrorLevel>(error_level));
        return ESCPOS_OK;
    });
}

// Image commands
extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_raster_image(
    escpos_command_t   command,
    uint16_t           width_pixels,
    uint16_t           height_pixels,
    const uint8_t*     data,
    uint32_t           size)
{
    return RunCommand(command, [width_pixels, height_pixels, data, size](CommandHandle& handle) -> int32_t {
        const int32_t result = ValidateByteInput(&handle, data, size);

        if (result != ESCPOS_OK) {
            return result;
        }

        const uint32_t widthBytes = static_cast<uint32_t>((width_pixels + 7) / 8);
        const uint64_t expected   = static_cast<uint64_t>(widthBytes) * height_pixels;

        if (width_pixels == 0 || height_pixels == 0 || expected > std::numeric_limits<uint32_t>::max() || size != expected) {
            SetCommandError(&handle, "invalid raster image");
            return ESCPOS_ERROR_INVALID_ARGUMENT;
        }

        handle.command.RasterImage(width_pixels, height_pixels, data, size);
        return ESCPOS_OK;
    });
}

// Status commands
extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_transmit_status(
    escpos_command_t   command,
    uint8_t            status_type)
{
    return RunCommand(command, [status_type](CommandHandle& handle) -> int32_t {
        if (!IsValidTransmitStatus(status_type)) {
            SetCommandError(&handle, "invalid status type");
            return ESCPOS_ERROR_INVALID_ARGUMENT;
        }

        handle.command.TransmitStatus(status_type);
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_realtime_status(
    escpos_command_t   command,
    uint8_t            status_type)
{
    return RunCommand(command, [status_type](CommandHandle& handle) -> int32_t {
        if (status_type < 1 || status_type > 4) {
            SetCommandError(&handle, "invalid status type");
            return ESCPOS_ERROR_INVALID_ARGUMENT;
        }

        handle.command.RealtimeStatus(status_type);
        return ESCPOS_OK;
    });
}

// Page mode commands
extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_page_mode(
    escpos_command_t   command)
{
    return RunCommand(command, [](CommandHandle& handle) -> int32_t {
        handle.command.PageMode();
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_standard_mode(
    escpos_command_t   command)
{
    return RunCommand(command, [](CommandHandle& handle) -> int32_t {
        handle.command.StandardMode();
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_page_print(
    escpos_command_t   command)
{
    return RunCommand(command, [](CommandHandle& handle) -> int32_t {
        handle.command.PagePrint();
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_page_area(
    escpos_command_t   command,
    uint16_t           x,
    uint16_t           y,
    uint16_t           width,
    uint16_t           height)
{
    return RunCommand(command, [x, y, width, height](CommandHandle& handle) -> int32_t {
        if (width == 0 || height == 0) {
            SetCommandError(&handle, "invalid page area");
            return ESCPOS_ERROR_INVALID_ARGUMENT;
        }

        handle.command.PageArea(x, y, width, height);
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_page_direction(
    escpos_command_t   command,
    uint8_t            direction)
{
    return RunCommand(command, [direction](CommandHandle& handle) -> int32_t {
        if (direction > 3) {
            SetCommandError(&handle, "invalid page direction");
            return ESCPOS_ERROR_INVALID_ARGUMENT;
        }

        handle.command.PageDirection(direction);
        return ESCPOS_OK;
    });
}

extern "C" ESCPOS_API int32_t ESCPOS_CALL escpos_command_page_position(
    escpos_command_t   command,
    uint16_t           horizontal,
    uint16_t           vertical)
{
    return RunCommand(command, [horizontal, vertical](CommandHandle& handle) -> int32_t {
        handle.command.PagePosition(horizontal, vertical);
        return ESCPOS_OK;
    });
}
