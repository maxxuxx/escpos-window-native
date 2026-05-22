#include "escpos/printer_command.hpp"

namespace escpos {

// Mode control
PrinterCommand& PrinterCommand::PageMode()
{
    AppendByte(0x1B);
    AppendByte(0x4C);
    return *this;
}

PrinterCommand& PrinterCommand::StandardMode()
{
    AppendByte(0x1B);
    AppendByte(0x53);
    return *this;
}

PrinterCommand& PrinterCommand::PagePrint()
{
    AppendByte(0x1B);
    AppendByte(0x0C);
    return *this;
}

// Page layout
PrinterCommand& PrinterCommand::PageArea(uint16_t x, uint16_t y, uint16_t width, uint16_t height)
{
    AppendByte(0x1B);
    AppendByte(0x57);
    AppendUInt16(x);
    AppendUInt16(y);
    AppendUInt16(width);
    AppendUInt16(height);
    return *this;
}

PrinterCommand& PrinterCommand::PageDirection(uint8_t direction)
{
    AppendByte(0x1B);
    AppendByte(0x54);
    AppendByte(direction);
    return *this;
}

PrinterCommand& PrinterCommand::PagePosition(uint16_t horizontal, uint16_t vertical)
{
    AppendByte(0x1B);
    AppendByte(0x24);
    AppendUInt16(horizontal);

    AppendByte(0x1D);
    AppendByte(0x24);
    AppendUInt16(vertical);
    return *this;
}

}
