#include "escpos/printer_command.hpp"

namespace {

uint8_t TextScale(uint8_t value)
{
    return value == 0 ? 0 : static_cast<uint8_t>(value - 1);
}

}

namespace escpos {

// Text data
PrinterCommand& PrinterCommand::Text(const std::string& text)
{
    return TextBytes(
        reinterpret_cast<const uint8_t*>(text.data()),
        text.size());
}

PrinterCommand& PrinterCommand::TextBytes(const uint8_t* data, size_t size)
{
    AppendBytes(data, size);
    return *this;
}

// Character sets
PrinterCommand& PrinterCommand::SelectCodePage(uint8_t codePage)
{
    AppendByte(0x1B);
    AppendByte(0x74);
    AppendByte(codePage);
    return *this;
}

PrinterCommand& PrinterCommand::SelectInternationalSet(uint8_t setId)
{
    AppendByte(0x1B);
    AppendByte(0x52);
    AppendByte(setId);
    return *this;
}

// Text effects
PrinterCommand& PrinterCommand::Bold(bool enabled)
{
    AppendByte(0x1B);
    AppendByte(0x45);
    AppendByte(enabled ? 1 : 0);
    return *this;
}

PrinterCommand& PrinterCommand::Underline(uint8_t mode)
{
    AppendByte(0x1B);
    AppendByte(0x2D);
    AppendByte(mode);
    return *this;
}

PrinterCommand& PrinterCommand::DoubleStrike(bool enabled)
{
    AppendByte(0x1B);
    AppendByte(0x47);
    AppendByte(enabled ? 1 : 0);
    return *this;
}

PrinterCommand& PrinterCommand::Reverse(bool enabled)
{
    AppendByte(0x1D);
    AppendByte(0x42);
    AppendByte(enabled ? 1 : 0);
    return *this;
}

PrinterCommand& PrinterCommand::UpsideDown(bool enabled)
{
    AppendByte(0x1B);
    AppendByte(0x7B);
    AppendByte(enabled ? 1 : 0);
    return *this;
}

// Text shape
PrinterCommand& PrinterCommand::SelectFont(uint8_t font)
{
    AppendByte(0x1B);
    AppendByte(0x4D);
    AppendByte(font);
    return *this;
}

PrinterCommand& PrinterCommand::TextSize(uint8_t width, uint8_t height)
{
    const uint8_t widthScale  = TextScale(width);
    const uint8_t heightScale = TextScale(height);
    const uint8_t sizeByte    = static_cast<uint8_t>((widthScale << 4) | heightScale);

    AppendByte(0x1D);
    AppendByte(0x21);
    AppendByte(sizeByte);
    return *this;
}

PrinterCommand& PrinterCommand::CharacterSpacing(uint8_t spacing)
{
    AppendByte(0x1B);
    AppendByte(0x20);
    AppendByte(spacing);
    return *this;
}

PrinterCommand& PrinterCommand::LineSpacing(uint8_t spacing)
{
    AppendByte(0x1B);
    AppendByte(0x33);
    AppendByte(spacing);
    return *this;
}

PrinterCommand& PrinterCommand::DefaultLineSpacing()
{
    AppendByte(0x1B);
    AppendByte(0x32);
    return *this;
}

}
