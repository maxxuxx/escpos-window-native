#include "transport/transport.hpp"

#if defined(_WIN32)
#include "transport/windows_error.hpp"

#include <winspool.h>

#include <string>

namespace escpos {
namespace {

// Transport
class SpoolerTransport : public ITransport {
public:
    SpoolerTransport(HANDLE printer, bool documentStarted, bool pageStarted)
        : printer_(printer),
          documentStarted_(documentStarted),
          pageStarted_(pageStarted)
    {
    }

    ~SpoolerTransport()
    {
        std::string error;
        Close(error);
    }

    bool Write(const uint8_t* data, uint32_t size, std::string& error)
    {
        if (printer_ == 0) {
            error = "Spooler printer is closed";
            return false;
        }
        if (data == 0 && size != 0) {
            error = "Spooler write data is required";
            return false;
        }

        uint32_t sent = 0;
        while (sent < size) {
            DWORD written   = 0;
            DWORD remaining = static_cast<DWORD>(size - sent);
            void* buffer    = const_cast<void*>(static_cast<const void*>(data + sent));

            if (!WritePrinter(printer_, buffer, remaining, &written)) {
                error = BuildWindowsError("Spooler write failed");
                return false;
            }
            if (written == 0) {
                error = "Spooler write wrote zero bytes";
                return false;
            }

            sent += written;
        }

        return true;
    }

    bool Flush(std::string&)
    {
        return true;
    }

    bool Close(std::string& error)
    {
        if (printer_ == 0) {
            return true;
        }

        bool ok        = true;
        HANDLE printer = printer_;
        printer_       = 0;

        if (pageStarted_) {
            pageStarted_ = false;
            if (!EndPagePrinter(printer)) {
                error = BuildWindowsError("EndPagePrinter failed");
                ok    = false;
            }
        }

        if (documentStarted_) {
            documentStarted_ = false;
            if (!EndDocPrinter(printer)) {
                if (ok) {
                    error = BuildWindowsError("EndDocPrinter failed");
                }
                ok = false;
            }
        }

        if (!ClosePrinter(printer)) {
            if (ok) {
                error = BuildWindowsError("ClosePrinter failed");
            }
            ok = false;
        }

        return ok;
    }

private:
    HANDLE printer_;
    bool   documentStarted_;
    bool   pageStarted_;
};

}

// Factory
std::unique_ptr<ITransport> OpenSpoolerTransport(
    const char*  printerName,
    const char*  documentName,
    std::string& error)
{
    if (printerName == 0 || printerName[0] == '\0') {
        error = "Spooler printer name is required";
        return std::unique_ptr<ITransport>();
    }

    HANDLE printer = 0;
    if (!OpenPrinterA(const_cast<char*>(printerName), &printer, 0)) {
        error = BuildWindowsError("OpenPrinterA failed");
        return std::unique_ptr<ITransport>();
    }

    DOC_INFO_1A document;
    document.pDocName    = const_cast<char*>((documentName != 0 && documentName[0] != '\0') ? documentName : "ESC/POS Document");
    document.pOutputFile = 0;
    document.pDatatype   = const_cast<char*>("RAW");

    DWORD job = StartDocPrinterA(printer, 1, reinterpret_cast<LPBYTE>(&document));
    if (job == 0) {
        error = BuildWindowsError("StartDocPrinterA failed");
        ClosePrinter(printer);
        return std::unique_ptr<ITransport>();
    }

    if (!StartPagePrinter(printer)) {
        error = BuildWindowsError("StartPagePrinter failed");
        EndDocPrinter(printer);
        ClosePrinter(printer);
        return std::unique_ptr<ITransport>();
    }

    return std::unique_ptr<ITransport>(new SpoolerTransport(printer, true, true));
}

}

#else

namespace escpos {

// Factory
std::unique_ptr<ITransport> OpenSpoolerTransport(
    const char*,
    const char*,
    std::string& error)
{
    error = "Spooler transport is not supported on non Windows builds";
    return std::unique_ptr<ITransport>();
}

}

#endif
