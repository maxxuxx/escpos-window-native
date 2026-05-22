#include "escpos/printer_command.hpp"

namespace {

uint8_t QrModelByte(uint8_t model)
{
    return model <= 3 ? static_cast<uint8_t>(model + 48) : model;
}

}

namespace escpos {

// QR Code
PrinterCommand& PrinterCommand::QrCode(
    const uint8_t* data,
    size_t         size,
    uint8_t        model,
    uint8_t        cellSize,
    QrErrorLevel   errorLevel)
{
    const uint16_t storeSize = static_cast<uint16_t>(size + 3);

    AppendByte(0x1D);
    AppendByte(0x28);
    AppendByte(0x6B);
    AppendByte(0x04);
    AppendByte(0x00);
    AppendByte(0x31);
    AppendByte(0x41);
    AppendByte(QrModelByte(model));
    AppendByte(0x00);

    AppendByte(0x1D);
    AppendByte(0x28);
    AppendByte(0x6B);
    AppendByte(0x03);
    AppendByte(0x00);
    AppendByte(0x31);
    AppendByte(0x43);
    AppendByte(cellSize);

    AppendByte(0x1D);
    AppendByte(0x28);
    AppendByte(0x6B);
    AppendByte(0x03);
    AppendByte(0x00);
    AppendByte(0x31);
    AppendByte(0x45);
    AppendByte(static_cast<uint8_t>(errorLevel));

    AppendByte(0x1D);
    AppendByte(0x28);
    AppendByte(0x6B);
    AppendUInt16(storeSize);
    AppendByte(0x31);
    AppendByte(0x50);
    AppendByte(0x30);
    AppendBytes(data, size);

    AppendByte(0x1D);
    AppendByte(0x28);
    AppendByte(0x6B);
    AppendByte(0x03);
    AppendByte(0x00);
    AppendByte(0x31);
    AppendByte(0x51);
    AppendByte(0x30);
    return *this;
}

}
