#include "escpos/printer_command.hpp"

namespace escpos {

// Raster image
PrinterCommand& PrinterCommand::RasterImage(
    uint16_t       widthPixels,
    uint16_t       heightPixels,
    const uint8_t* data,
    size_t         size)
{
    const uint16_t widthBytes = static_cast<uint16_t>((widthPixels + 7) / 8);

    AppendByte(0x1D);
    AppendByte(0x76);
    AppendByte(0x30);
    AppendByte(0x00);
    AppendUInt16(widthBytes);
    AppendUInt16(heightPixels);
    AppendBytes(data, size);
    return *this;
}

}
