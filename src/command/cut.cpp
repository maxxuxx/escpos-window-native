#include "escpos/printer_command.hpp"

namespace {

uint8_t CutModeByte(escpos::CutMode mode)
{
    return mode == escpos::CutMode::Partial ? 1 : 0;
}

uint8_t CutFeedModeByte(escpos::CutMode mode)
{
    return mode == escpos::CutMode::Partial ? 66 : 65;
}

}

namespace escpos {

// Paper cut
PrinterCommand& PrinterCommand::Cut(CutMode mode)
{
    AppendByte(0x1D);
    AppendByte(0x56);
    AppendByte(CutModeByte(mode));
    return *this;
}

PrinterCommand& PrinterCommand::CutWithFeed(CutMode mode, uint8_t lines)
{
    AppendByte(0x1D);
    AppendByte(0x56);
    AppendByte(CutFeedModeByte(mode));
    AppendByte(lines);
    return *this;
}

}
