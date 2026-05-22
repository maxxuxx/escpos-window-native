# Manual printer checklist

Use this checklist with a real ESC/POS printer after command tests pass

## Text

- Initialize printer
- Print ASCII text
- Select code page and print local encoded bytes
- Toggle bold underline reverse upside down
- Change font and text size
- Feed lines

## Layout

- Left align text
- Center align text
- Right align text
- Set left margin
- Set print width

## Cutting and drawer

- Full cut
- Partial cut
- Cut with feed
- Pulse drawer pin 0
- Pulse drawer pin 1

## Barcode and QR

- Print CODE128 barcode
- Print EAN13 barcode
- Print QR model 2
- Change QR cell size
- Change QR error correction level

## Image

- Print a small monochrome raster image
- Verify width byte alignment
- Verify image does not corrupt following text

## Status

- Request printer status
- Request real-time status
- Confirm the printer model supports the selected status command

## Connections

- Serial COM port
- TCP port 9100
- RAW Winspool printer queue
