---
title: qrcode
description: A text as QR code, model 2 with versions 1 to 40, all four error correction levels and numeric, alphanumeric and byte mode, with an own encoder.
sidebar:
  order: 13.5
---

`qrcode` shows a text as QR code which a phone camera reads, for example a link, a WiFi login or a vCard. The encoder
is part of the widget: QR code model 2 (ISO/IEC 18004), versions 1 to 40 (21 x 21 up to 177 x 177 modules), the four
error correction levels and the numeric, alphanumeric and byte mode, without heap, floating point or library
functions. The code is fitted into the widget rect with whole pixel modules, a new text of the same version draws only
the modules which changed.

![qrcode widget: a link, a WiFi login and a live clock](/vic/media/demo_widget_page7.png)

## Header

```cpp
#include "widget/qrcode.h"
```

## Example

![qrcode example](/vic/widgets/qrcode.png)

```cpp
#include "widget/qrcode.h"

vic::widget::qrcode<>::config_type cfg = { { 10, 10, 109, 109 },               // rect
                                          vic::widget::qrcode<>::ecc_medium,  // 15 % of the code restorable
                                          2U,                                 // quiet zone in modules
                                          vic::color::black,                  // dark modules
                                          vic::color::white };                // light modules and background
vic::widget::qrcode<> qr(_head, cfg);
qr.init();
qr.set_text("https://github.com/mpaland/vic");
qr.set_text("WIFI:S:my-network;T:WPA;P:my-password;;");   // a WiFi login, a phone offers to join the network
```

## Template parameter

| Parameter | Default | Meaning |
|---|---|---|
| `Max_Version` | `10` | Biggest QR version, 1 to 40. It sets the RAM of the widget: two module matrices and a codeword buffer |

| `Max_Version` | Modules | Buffers | Bytes of text with ECC L / M / Q / H |
|---|---|---|---|
| 4 | 33 x 33 | 374 byte | 78 / 62 / 46 / 34 |
| 10 | 57 x 57 | 1160 byte | 271 / 213 / 151 / 119 |
| 20 | 97 x 97 | 3439 byte | 858 / 666 / 482 / 382 |
| 40 | 177 x 177 | 11540 byte | 2953 / 2331 / 1663 / 1273 |

Digits only and alphanumeric texts take less room, see [encoding](#encoding).

## Configuration

| Member | Type | Meaning |
|---|---|---|
| `rect` | `rect_type` | Widget area, the code is centered in it |
| `ecc` | `ecc_type` | Error correction level, the part of the code which can be restored: `ecc_low` 7 %, `ecc_medium` 15 %, `ecc_quartile` 25 %, `ecc_high` 30 % |
| `quiet_zone` | `std::uint8_t` | Light margin around the code in modules, 4 by the standard, most scanners read 2 |
| `color_fg` | `color::value_type` | Color of the dark modules |
| `color_bg` | `color::value_type` | Color of the light modules, the quiet zone and the rest of the rect, `color::none` leaves them untouched |

The module size is the biggest whole number of pixels with which the code and its quiet zone fit into the smaller side
of the rect, the code is centered and the rest of the rect is filled with `color_bg`. If the rect is too small for one
pixel per module, only the background is drawn. A higher ECC level needs a bigger version for the same text, the code
stays readable with a damaged or covered part then.

Scanners need a dark code on a light background with a good contrast, inverted codes are not read by every scanner.
With `color_bg` set to `color::none` the light modules are not drawn and a new text leaves the dark modules of the old
code, use it only for a code which is drawn once on a cleared area.

## Encoding

`set_text()` encodes the whole text in the smallest mode which holds all its chars:

| Mode | Chars | Bits per char |
|---|---|---|
| numeric | `0` to `9` | 3 digits in 10 bit |
| alphanumeric | `0` to `9`, `A` to `Z` (upper case only), space and `$ % * + - . / :` | 2 chars in 11 bit |
| byte | any other text, UTF-8 is encoded as it is | 8 bit |

The version is the smallest one which holds the text, the mask is the one with the lowest penalty of the eight masks
(ISO/IEC 18004 rules N1 to N4, scored on the complete symbol with its format and version information). Not supported
are mixed mode segments, the Kanji mode, ECI (character set designators), structured append, Micro QR and rMQR codes.

The encoder was verified against [segno](https://github.com/heuer/segno) for every version, ECC level and mode (equal
modules for the same mask) and all codes are read by [zxing-cpp](https://github.com/zxing-cpp/zxing-cpp).

## Member functions

### Constructor

```cpp
qrcode(drv& head, const config_type& config);
```

| Parameter | Description |
|---|---|
| `head` | Reference to the head driver |
| `config` | Configuration params |

### init

```cpp
virtual void init() final;
```

Draw the widget: the background, and the code if a text is set already.

### set_text

```cpp
bool set_text(const char* text);
```

Encode the text and draw the code. If the text needs the same version as the shown code, only the modules which
changed are drawn, a new version redraws the widget (its module size changes). Nothing is drawn for the same text.
The text is encoded on every call (the mask selection scores all eight masks), so call it when the text changed.

| Parameter | Description |
|---|---|
| `text` | Text, zero terminated, it is not stored |

Returns false if the text needs a bigger version than `Max_Version`, the shown code stays then.

### get_version

```cpp
std::uint8_t get_version() const;
```

Returns the version of the shown code, 1 to 40, 0 if no text is set.

### get_size

```cpp
std::uint8_t get_size() const;
```

Returns the modules per side of the shown code (17 + 4 * version), 0 if no text is set.

### get_module

```cpp
bool get_module(std::uint8_t x, std::uint8_t y) const;
```

Returns true for a dark module of the shown code, false for a light one or a position outside of the code.

| Parameter | Description |
|---|---|
| `x` | Column, 0 is left |
| `y` | Row, 0 is top |

### place

```cpp
void place(const rect_type& rect);
```

Give the widget its place, e.g. the box of a [layout](/vic/reference/layout/#widgets) part. It sets `rect`, the module
size follows the new rect like at the construction. Nothing is drawn, `init()` draws the widget there.

| Parameter | Description |
|---|---|
| `rect` | The new place of the widget |

### redraw

```cpp
void redraw();
```

Redraw the control (background and code).

## Events

The hit area is the rect. `qrcode` has no own event reaction, an event handler set with `set_event_handler()` is
called. See [input routing](/vic/reference/widgets/#input-routing).
