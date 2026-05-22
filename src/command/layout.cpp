#include "escpos/printer_command.hpp"

namespace escpos {

// Print position
PrinterCommand& PrinterCommand::Align(Alignment alignment)
{
    AppendByte(0x1B);
    AppendByte(0x61);
    AppendByte(static_cast<uint8_t>(alignment));
    return *this;
}

PrinterCommand& PrinterCommand::LeftMargin(uint16_t dots)
{
    AppendByte(0x1D);
    AppendByte(0x4C);
    AppendUInt16(dots);
    return *this;
}

PrinterCommand& PrinterCommand::PrintWidth(uint16_t dots)
{
    AppendByte(0x1D);
    AppendByte(0x57);
    AppendUInt16(dots);
    return *this;
}

}
