#ifndef ESCPOS_ESCPOS_H
#define ESCPOS_ESCPOS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Export macros
#if defined(_WIN32) && !defined(ESCPOS_NATIVE_STATIC)
#if defined(ESCPOS_NATIVE_EXPORTS)
#define ESCPOS_API __declspec(dllexport)
#else
#define ESCPOS_API __declspec(dllimport)
#endif
#define ESCPOS_CALL __stdcall
#else
#define ESCPOS_API
#define ESCPOS_CALL
#endif

// Opaque handles
typedef void* escpos_printer_t;
typedef void* escpos_command_t;

// Result codes
enum escpos_result_t {
    ESCPOS_OK                       = 0,
    ESCPOS_ERROR_INVALID_ARGUMENT   = 1,
    ESCPOS_ERROR_NOT_SUPPORTED      = 2,
    ESCPOS_ERROR_OPEN_FAILED        = 3,
    ESCPOS_ERROR_IO                 = 4,
    ESCPOS_ERROR_BUFFER_TOO_SMALL   = 5,
    ESCPOS_ERROR_OUT_OF_MEMORY      = 6,
    ESCPOS_ERROR_UNKNOWN            = 100
};

// Serial options
enum escpos_parity_t {
    ESCPOS_PARITY_NONE              = 0,
    ESCPOS_PARITY_ODD               = 1,
    ESCPOS_PARITY_EVEN              = 2,
    ESCPOS_PARITY_MARK              = 3,
    ESCPOS_PARITY_SPACE             = 4
};

enum escpos_stop_bits_t {
    ESCPOS_STOP_BITS_ONE            = 1,
    ESCPOS_STOP_BITS_TWO            = 2
};

enum escpos_serial_open_mode_t {
    ESCPOS_SERIAL_OPEN_CONFIGURED   = 0,
    ESCPOS_SERIAL_OPEN_DIRECT       = 1,
    ESCPOS_SERIAL_OPEN_AUTO         = 2
};

// Command options
enum escpos_alignment_t {
    ESCPOS_ALIGN_LEFT               = 0,
    ESCPOS_ALIGN_CENTER             = 1,
    ESCPOS_ALIGN_RIGHT              = 2
};

enum escpos_cut_mode_t {
    ESCPOS_CUT_FULL                 = 0,
    ESCPOS_CUT_PARTIAL              = 1
};

enum escpos_barcode_type_t {
    ESCPOS_BARCODE_UPC_A            = 65,
    ESCPOS_BARCODE_UPC_E            = 66,
    ESCPOS_BARCODE_EAN13            = 67,
    ESCPOS_BARCODE_EAN8             = 68,
    ESCPOS_BARCODE_CODE39           = 69,
    ESCPOS_BARCODE_ITF              = 70,
    ESCPOS_BARCODE_CODABAR          = 71,
    ESCPOS_BARCODE_CODE93           = 72,
    ESCPOS_BARCODE_CODE128          = 73
};

enum escpos_hri_position_t {
    ESCPOS_HRI_NONE                 = 0,
    ESCPOS_HRI_ABOVE                = 1,
    ESCPOS_HRI_BELOW                = 2,
    ESCPOS_HRI_BOTH                 = 3
};

enum escpos_qr_error_level_t {
    ESCPOS_QR_ERROR_L               = 48,
    ESCPOS_QR_ERROR_M               = 49,
    ESCPOS_QR_ERROR_Q               = 50,
    ESCPOS_QR_ERROR_H               = 51
};

// Transport API
ESCPOS_API int32_t ESCPOS_CALL escpos_open_serial(
    const char*        port_name,
    uint32_t           baud_rate,
    uint8_t            parity,
    uint8_t            stop_bits,
    uint32_t           timeout_ms,
    escpos_printer_t*  printer);

ESCPOS_API int32_t ESCPOS_CALL escpos_open_serial_ex(
    const char*        port_name,
    uint32_t           baud_rate,
    uint8_t            parity,
    uint8_t            stop_bits,
    uint32_t           timeout_ms,
    uint8_t            open_mode,
    uint8_t            dtr_enabled,
    uint8_t            rts_enabled,
    escpos_printer_t*  printer);

ESCPOS_API int32_t ESCPOS_CALL escpos_open_tcp(
    const char*        host,
    uint16_t           port,
    uint32_t           timeout_ms,
    escpos_printer_t*  printer);

ESCPOS_API int32_t ESCPOS_CALL escpos_open_spooler(
    const char*        printer_name,
    const char*        document_name,
    escpos_printer_t*  printer);

ESCPOS_API int32_t ESCPOS_CALL escpos_write(
    escpos_printer_t   printer,
    const uint8_t*     data,
    uint32_t           size);

ESCPOS_API int32_t ESCPOS_CALL escpos_flush(
    escpos_printer_t   printer);

ESCPOS_API int32_t ESCPOS_CALL escpos_close(
    escpos_printer_t   printer);

ESCPOS_API int32_t ESCPOS_CALL escpos_get_last_error(
    escpos_printer_t   printer,
    char*              buffer,
    uint32_t           buffer_size,
    uint32_t*          required_size);

// Command handle API
ESCPOS_API int32_t ESCPOS_CALL escpos_command_create(
    escpos_command_t*  command);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_destroy(
    escpos_command_t   command);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_clear(
    escpos_command_t   command);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_data_size(
    escpos_command_t   command,
    uint32_t*          size);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_copy_data(
    escpos_command_t   command,
    uint8_t*           buffer,
    uint32_t           buffer_size,
    uint32_t*          required_size);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_get_last_error(
    escpos_command_t   command,
    char*              buffer,
    uint32_t           buffer_size,
    uint32_t*          required_size);

// Core commands
ESCPOS_API int32_t ESCPOS_CALL escpos_command_initialize(
    escpos_command_t   command);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_raw(
    escpos_command_t   command,
    const uint8_t*     data,
    uint32_t           size);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_line_feed(
    escpos_command_t   command);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_feed_lines(
    escpos_command_t   command,
    uint8_t            lines);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_horizontal_tab(
    escpos_command_t   command);

// Text and layout commands
ESCPOS_API int32_t ESCPOS_CALL escpos_command_text_bytes(
    escpos_command_t   command,
    const uint8_t*     data,
    uint32_t           size);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_select_code_page(
    escpos_command_t   command,
    uint8_t            code_page);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_select_international_set(
    escpos_command_t   command,
    uint8_t            set_id);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_align(
    escpos_command_t   command,
    uint8_t            alignment);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_bold(
    escpos_command_t   command,
    uint8_t            enabled);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_underline(
    escpos_command_t   command,
    uint8_t            mode);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_double_strike(
    escpos_command_t   command,
    uint8_t            enabled);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_reverse(
    escpos_command_t   command,
    uint8_t            enabled);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_upside_down(
    escpos_command_t   command,
    uint8_t            enabled);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_select_font(
    escpos_command_t   command,
    uint8_t            font);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_text_size(
    escpos_command_t   command,
    uint8_t            width,
    uint8_t            height);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_character_spacing(
    escpos_command_t   command,
    uint8_t            spacing);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_line_spacing(
    escpos_command_t   command,
    uint8_t            spacing);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_default_line_spacing(
    escpos_command_t   command);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_left_margin(
    escpos_command_t   command,
    uint16_t           dots);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_print_width(
    escpos_command_t   command,
    uint16_t           dots);

// Cut and cash drawer commands
ESCPOS_API int32_t ESCPOS_CALL escpos_command_cut(
    escpos_command_t   command,
    uint8_t            mode);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_cut_with_feed(
    escpos_command_t   command,
    uint8_t            mode,
    uint8_t            lines);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_pulse_drawer(
    escpos_command_t   command,
    uint8_t            pin,
    uint8_t            on_time,
    uint8_t            off_time);

// Barcode and QR commands
ESCPOS_API int32_t ESCPOS_CALL escpos_command_barcode_settings(
    escpos_command_t   command,
    uint8_t            hri_position,
    uint8_t            hri_font,
    uint8_t            width,
    uint8_t            height);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_barcode(
    escpos_command_t   command,
    uint8_t            type,
    const uint8_t*     data,
    uint32_t           size);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_qr_code(
    escpos_command_t   command,
    const uint8_t*     data,
    uint32_t           size,
    uint8_t            model,
    uint8_t            cell_size,
    uint8_t            error_level);

// Image commands
ESCPOS_API int32_t ESCPOS_CALL escpos_command_raster_image(
    escpos_command_t   command,
    uint16_t           width_pixels,
    uint16_t           height_pixels,
    const uint8_t*     data,
    uint32_t           size);

// Status commands
ESCPOS_API int32_t ESCPOS_CALL escpos_command_transmit_status(
    escpos_command_t   command,
    uint8_t            status_type);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_realtime_status(
    escpos_command_t   command,
    uint8_t            status_type);

// Page mode commands
ESCPOS_API int32_t ESCPOS_CALL escpos_command_page_mode(
    escpos_command_t   command);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_standard_mode(
    escpos_command_t   command);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_page_print(
    escpos_command_t   command);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_page_area(
    escpos_command_t   command,
    uint16_t           x,
    uint16_t           y,
    uint16_t           width,
    uint16_t           height);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_page_direction(
    escpos_command_t   command,
    uint8_t            direction);

ESCPOS_API int32_t ESCPOS_CALL escpos_command_page_position(
    escpos_command_t   command,
    uint16_t           horizontal,
    uint16_t           vertical);

#ifdef __cplusplus
}
#endif

#endif
