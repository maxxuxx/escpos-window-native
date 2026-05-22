#include "escpos/printer_command.hpp"

namespace escpos {

// Status requests
PrinterCommand& PrinterCommand::TransmitStatus(uint8_t statusType)
{
    AppendByte(0x1D);
    AppendByte(0x72);
    AppendByte(statusType);
    return *this;
}

PrinterCommand& PrinterCommand::RealtimeStatus(uint8_t statusType)
{
    AppendByte(0x10);
    AppendByte(0x04);
    AppendByte(statusType);
    return *this;
}

}
