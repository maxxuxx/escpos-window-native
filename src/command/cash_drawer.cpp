#include "escpos/printer_command.hpp"

namespace escpos {

// Drawer pulse
PrinterCommand& PrinterCommand::PulseDrawer(uint8_t pin, uint8_t onTime, uint8_t offTime)
{
    AppendByte(0x1B);
    AppendByte(0x70);
    AppendByte(pin);
    AppendByte(onTime);
    AppendByte(offTime);
    return *this;
}

}
