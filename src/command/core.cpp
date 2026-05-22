#include "escpos/printer_command.hpp"

namespace escpos {

// Data access
PrinterCommand& PrinterCommand::Clear()
{
    buffer_.clear();
    return *this;
}

const std::vector<uint8_t>& PrinterCommand::Data() const
{
    return buffer_;
}

const uint8_t* PrinterCommand::Bytes() const
{
    return buffer_.empty() ? 0 : &buffer_[0];
}

size_t PrinterCommand::Size() const
{
    return buffer_.size();
}

// Core commands
PrinterCommand& PrinterCommand::Initialize()
{
    AppendByte(0x1B);
    AppendByte(0x40);
    return *this;
}

PrinterCommand& PrinterCommand::Raw(const uint8_t* data, size_t size)
{
    AppendBytes(data, size);
    return *this;
}

PrinterCommand& PrinterCommand::LineFeed()
{
    AppendByte(0x0A);
    return *this;
}

PrinterCommand& PrinterCommand::FeedLines(uint8_t lines)
{
    AppendByte(0x1B);
    AppendByte(0x64);
    AppendByte(lines);
    return *this;
}

PrinterCommand& PrinterCommand::HorizontalTab()
{
    AppendByte(0x09);
    return *this;
}

// Buffer helpers
void PrinterCommand::AppendByte(uint8_t value)
{
    buffer_.push_back(value);
}

void PrinterCommand::AppendUInt16(uint16_t value)
{
    AppendByte(static_cast<uint8_t>(value & 0xFF));
    AppendByte(static_cast<uint8_t>((value >> 8) & 0xFF));
}

void PrinterCommand::AppendBytes(const uint8_t* data, size_t size)
{
    if (data == 0 || size == 0) {
        return;
    }

    buffer_.insert(buffer_.end(), data, data + size);
}

}
