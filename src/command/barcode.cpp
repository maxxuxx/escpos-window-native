#include "escpos/printer_command.hpp"

namespace escpos {

// Barcode settings
PrinterCommand& PrinterCommand::BarcodeSettings(
    HriPosition hriPosition,
    uint8_t     hriFont,
    uint8_t     width,
    uint8_t     height)
{
    AppendByte(0x1D);
    AppendByte(0x48);
    AppendByte(static_cast<uint8_t>(hriPosition));

    AppendByte(0x1D);
    AppendByte(0x66);
    AppendByte(hriFont);

    AppendByte(0x1D);
    AppendByte(0x77);
    AppendByte(width);

    AppendByte(0x1D);
    AppendByte(0x68);
    AppendByte(height);
    return *this;
}

// Barcode data
PrinterCommand& PrinterCommand::Barcode(BarcodeType type, const uint8_t* data, size_t size)
{
    const uint8_t dataSize = static_cast<uint8_t>(size);

    AppendByte(0x1D);
    AppendByte(0x6B);
    AppendByte(static_cast<uint8_t>(type));
    AppendByte(dataSize);
    AppendBytes(data, size);
    return *this;
}

}
