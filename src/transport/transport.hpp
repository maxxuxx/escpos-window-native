#ifndef ESCPOS_TRANSPORT_HPP
#define ESCPOS_TRANSPORT_HPP

#include <stdint.h>

#include <memory>
#include <string>

namespace escpos {

class ITransport {
public:
    virtual ~ITransport() {}

    virtual bool Write(const uint8_t* data, uint32_t size, std::string& error) = 0;
    virtual bool Flush(std::string& error) = 0;
    virtual bool Close(std::string& error) = 0;
};

enum SerialOpenMode {
    SerialOpenConfigured = 0,
    SerialOpenDirect     = 1,
    SerialOpenAuto       = 2
};

struct SerialOpenOptions {
    const char*    portName;
    uint32_t       baudRate;
    uint8_t        parity;
    uint8_t        stopBits;
    uint32_t       timeoutMs;
    SerialOpenMode openMode;
    bool           dtrEnabled;
    bool           rtsEnabled;
};

std::unique_ptr<ITransport> OpenSerialTransport(
    const char*  portName,
    uint32_t     baudRate,
    uint8_t      parity,
    uint8_t      stopBits,
    uint32_t     timeoutMs,
    std::string& error);

std::unique_ptr<ITransport> OpenSerialTransportEx(
    const SerialOpenOptions& options,
    std::string&             error);

std::unique_ptr<ITransport> OpenTcpTransport(
    const char*  host,
    uint16_t     port,
    uint32_t     timeoutMs,
    std::string& error);

std::unique_ptr<ITransport> OpenSpoolerTransport(
    const char*  printerName,
    const char*  documentName,
    std::string& error);

}

#endif
