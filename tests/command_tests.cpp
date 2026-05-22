#include "escpos/printer_command.hpp"

#include <cassert>
#include <iostream>
#include <string>
#include <vector>

using escpos::Alignment;
using escpos::BarcodeType;
using escpos::CutMode;
using escpos::HriPosition;
using escpos::PrinterCommand;
using escpos::QrErrorLevel;

// Test helpers
std::vector<uint8_t> Bytes(const PrinterCommand& command)
{
    return command.Data();
}

void ExpectBytes(const PrinterCommand& command, const std::vector<uint8_t>& expected)
{
    assert(Bytes(command) == expected);
    assert(command.Size() == expected.size());
    assert(expected.empty() || command.Bytes() != 0);
}

// Core commands
void TestCoreCommands()
{
    const uint8_t raw[] = {0x41, 0x42};

    PrinterCommand command;
    command.Initialize()
        .Raw(raw, sizeof(raw))
        .LineFeed()
        .FeedLines(3)
        .HorizontalTab();

    ExpectBytes(command, {
        0x1B, 0x40,
        0x41, 0x42,
        0x0A,
        0x1B, 0x64, 0x03,
        0x09
    });

    command.Clear();
    ExpectBytes(command, {});
}

// Text commands
void TestTextCommands()
{
    const uint8_t bytes[] = {0x80};

    PrinterCommand command;
    command.Text("Hi")
        .TextBytes(bytes, sizeof(bytes))
        .SelectCodePage(17)
        .SelectInternationalSet(8)
        .Bold(true)
        .Bold(false)
        .Underline(2)
        .DoubleStrike(true)
        .Reverse(true)
        .UpsideDown(true)
        .SelectFont(1)
        .TextSize(2, 3)
        .CharacterSpacing(5)
        .LineSpacing(30)
        .DefaultLineSpacing();

    ExpectBytes(command, {
        0x48, 0x69,
        0x80,
        0x1B, 0x74, 0x11,
        0x1B, 0x52, 0x08,
        0x1B, 0x45, 0x01,
        0x1B, 0x45, 0x00,
        0x1B, 0x2D, 0x02,
        0x1B, 0x47, 0x01,
        0x1D, 0x42, 0x01,
        0x1B, 0x7B, 0x01,
        0x1B, 0x4D, 0x01,
        0x1D, 0x21, 0x12,
        0x1B, 0x20, 0x05,
        0x1B, 0x33, 0x1E,
        0x1B, 0x32
    });
}

// Layout commands
void TestLayoutCommands()
{
    PrinterCommand command;
    command.Align(Alignment::Center)
        .LeftMargin(0x1234)
        .PrintWidth(0x5678);

    ExpectBytes(command, {
        0x1B, 0x61, 0x01,
        0x1D, 0x4C, 0x34, 0x12,
        0x1D, 0x57, 0x78, 0x56
    });
}

// Cut and drawer commands
void TestCutAndDrawerCommands()
{
    PrinterCommand command;
    command.Cut(CutMode::Full)
        .Cut(CutMode::Partial)
        .CutWithFeed(CutMode::Partial, 4)
        .PulseDrawer(1, 2, 3);

    ExpectBytes(command, {
        0x1D, 0x56, 0x00,
        0x1D, 0x56, 0x01,
        0x1D, 0x56, 0x42, 0x04,
        0x1B, 0x70, 0x01, 0x02, 0x03
    });
}

// Barcode commands
void TestBarcodeCommands()
{
    const uint8_t data[] = {'A', 'B'};

    PrinterCommand command;
    command.BarcodeSettings(HriPosition::Below, 1, 3, 64)
        .Barcode(BarcodeType::Code128, data, sizeof(data));

    ExpectBytes(command, {
        0x1D, 0x48, 0x02,
        0x1D, 0x66, 0x01,
        0x1D, 0x77, 0x03,
        0x1D, 0x68, 0x40,
        0x1D, 0x6B, 0x49, 0x02, 0x41, 0x42
    });
}

// QR commands
void TestQrCommands()
{
    const uint8_t data[] = {'O', 'K'};

    PrinterCommand command;
    command.QrCode(data, sizeof(data), 2, 6, QrErrorLevel::Medium);

    ExpectBytes(command, {
        0x1D, 0x28, 0x6B, 0x04, 0x00, 0x31, 0x41, 0x32, 0x00,
        0x1D, 0x28, 0x6B, 0x03, 0x00, 0x31, 0x43, 0x06,
        0x1D, 0x28, 0x6B, 0x03, 0x00, 0x31, 0x45, 0x31,
        0x1D, 0x28, 0x6B, 0x05, 0x00, 0x31, 0x50, 0x30, 0x4F, 0x4B,
        0x1D, 0x28, 0x6B, 0x03, 0x00, 0x31, 0x51, 0x30
    });
}

// Image commands
void TestImageCommands()
{
    const uint8_t data[] = {0xAA, 0x55, 0xF0, 0x0F};

    PrinterCommand command;
    command.RasterImage(9, 2, data, sizeof(data));

    ExpectBytes(command, {
        0x1D, 0x76, 0x30, 0x00,
        0x02, 0x00,
        0x02, 0x00,
        0xAA, 0x55, 0xF0, 0x0F
    });
}

// Status commands
void TestStatusCommands()
{
    PrinterCommand command;
    command.TransmitStatus(1)
        .RealtimeStatus(4);

    ExpectBytes(command, {
        0x1D, 0x72, 0x01,
        0x10, 0x04, 0x04
    });
}

// Page mode commands
void TestPageModeCommands()
{
    PrinterCommand command;
    command.PageMode()
        .StandardMode()
        .PagePrint()
        .PageArea(1, 2, 0x1234, 0x5678)
        .PageDirection(2)
        .PagePosition(0x0102, 0x0304);

    ExpectBytes(command, {
        0x1B, 0x4C,
        0x1B, 0x53,
        0x1B, 0x0C,
        0x1B, 0x57, 0x01, 0x00, 0x02, 0x00, 0x34, 0x12, 0x78, 0x56,
        0x1B, 0x54, 0x02,
        0x1B, 0x24, 0x02, 0x01,
        0x1D, 0x24, 0x04, 0x03
    });
}

int main()
{
    TestCoreCommands();
    TestTextCommands();
    TestLayoutCommands();
    TestCutAndDrawerCommands();
    TestBarcodeCommands();
    TestQrCommands();
    TestImageCommands();
    TestStatusCommands();
    TestPageModeCommands();

    std::cout << "All command tests passed\n";
    return 0;
}
