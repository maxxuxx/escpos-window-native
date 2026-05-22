#ifndef ESCPOS_PRINTER_COMMAND_HPP
#define ESCPOS_PRINTER_COMMAND_HPP

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

namespace escpos {

// Shared command options
enum class Alignment : uint8_t {
    Left     = 0,
    Center   = 1,
    Right    = 2
};

enum class CutMode : uint8_t {
    Full     = 0,
    Partial  = 1
};

enum class BarcodeType : uint8_t {
    UpcA     = 65,
    UpcE     = 66,
    Ean13    = 67,
    Ean8     = 68,
    Code39   = 69,
    Itf      = 70,
    Codabar  = 71,
    Code93   = 72,
    Code128  = 73
};

enum class HriPosition : uint8_t {
    None     = 0,
    Above    = 1,
    Below    = 2,
    Both     = 3
};

enum class QrErrorLevel : uint8_t {
    Low      = 48,
    Medium   = 49,
    Quartile = 50,
    High     = 51
};

class PrinterCommand {
public:
    // Data access
    PrinterCommand& Clear();

    const std::vector<uint8_t>& Data() const;
    const uint8_t*             Bytes() const;
    size_t                     Size() const;

    // Core commands
    PrinterCommand& Initialize();
    PrinterCommand& Raw(const uint8_t* data, size_t size);
    PrinterCommand& LineFeed();
    PrinterCommand& FeedLines(uint8_t lines);
    PrinterCommand& HorizontalTab();

    // Text commands
    PrinterCommand& Text(const std::string& text);
    PrinterCommand& TextBytes(const uint8_t* data, size_t size);
    PrinterCommand& SelectCodePage(uint8_t codePage);
    PrinterCommand& SelectInternationalSet(uint8_t setId);
    PrinterCommand& Bold(bool enabled);
    PrinterCommand& Underline(uint8_t mode);
    PrinterCommand& DoubleStrike(bool enabled);
    PrinterCommand& Reverse(bool enabled);
    PrinterCommand& UpsideDown(bool enabled);
    PrinterCommand& SelectFont(uint8_t font);
    PrinterCommand& TextSize(uint8_t width, uint8_t height);
    PrinterCommand& CharacterSpacing(uint8_t spacing);
    PrinterCommand& LineSpacing(uint8_t spacing);
    PrinterCommand& DefaultLineSpacing();

    // Layout commands
    PrinterCommand& Align(Alignment alignment);
    PrinterCommand& LeftMargin(uint16_t dots);
    PrinterCommand& PrintWidth(uint16_t dots);

    // Cut and cash drawer commands
    PrinterCommand& Cut(CutMode mode = CutMode::Full);
    PrinterCommand& CutWithFeed(CutMode mode, uint8_t lines);
    PrinterCommand& PulseDrawer(uint8_t pin = 0, uint8_t onTime = 25, uint8_t offTime = 250);

    // Barcode and QR commands
    PrinterCommand& BarcodeSettings(HriPosition hriPosition, uint8_t hriFont, uint8_t width, uint8_t height);
    PrinterCommand& Barcode(BarcodeType type, const uint8_t* data, size_t size);
    PrinterCommand& QrCode(const uint8_t* data, size_t size, uint8_t model = 2, uint8_t cellSize = 6, QrErrorLevel errorLevel = QrErrorLevel::Medium);

    // Image commands
    PrinterCommand& RasterImage(uint16_t widthPixels, uint16_t heightPixels, const uint8_t* data, size_t size);

    // Status commands
    PrinterCommand& TransmitStatus(uint8_t statusType);
    PrinterCommand& RealtimeStatus(uint8_t statusType);

    // Page mode commands
    PrinterCommand& PageMode();
    PrinterCommand& StandardMode();
    PrinterCommand& PagePrint();
    PrinterCommand& PageArea(uint16_t x, uint16_t y, uint16_t width, uint16_t height);
    PrinterCommand& PageDirection(uint8_t direction);
    PrinterCommand& PagePosition(uint16_t horizontal, uint16_t vertical);

private:
    std::vector<uint8_t> buffer_;

    void AppendByte(uint8_t value);
    void AppendUInt16(uint16_t value);
    void AppendBytes(const uint8_t* data, size_t size);
};

} 

#endif
