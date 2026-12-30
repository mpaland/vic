---
title: AMOLED
description: Head for the QSPI AMOLED controllers CO5300, SH8601, RM67162 and RM690B0 with an RGB565 framebuffer of the application.
sidebar:
  label: "AMOLED (CO5300, SH8601, ...)"
  order: 10.5
---

Head for the AMOLED displays of wearables and ESP32-S3 boards with a quad SPI interface. Their controllers understand the MIPI
commands of the [`MIPI_DCS`](/vic/heads/mipi-dcs/) head, but an address window has to start at an even column and row and to
have an even size, and most of them can't exchange rows and columns. So the head draws into an RGB565 framebuffer which the
application provides (usually in the PSRAM), and `present()` sends the changed lines.

```cpp
#include "head/AMOLED.h"
```

| Controller | `AMOLED_controller_type` | Panels | `Offset_X` |
|---|---|---|---|
| CO5300 | `AMOLED_CO5300` | 1.43" / 1.75" 466 x 466 round, 1.64" 280 x 456, 410 x 502, 2.16" 480 x 480 | 6, 20, 22, 0 |
| SH8601 | `AMOLED_SH8601` | 1.8" 368 x 448 | 0 |
| RM67162 | `AMOLED_RM67162` | 1.91" 240 x 536 | 0 |
| RM690B0 | `AMOLED_RM690B0` | 2.41" 450 x 600 | 16 |

## Template parameters

```cpp
template<AMOLED_controller_type Controller,
         std::uint16_t Screen_Size_X, std::uint16_t Screen_Size_Y,
         drv::orientation_type Orientation = drv::orientation_0,
         std::uint16_t Offset_X = 0U, std::uint16_t Offset_Y = 0U,
         std::uint16_t Density = 127U>
class AMOLED : public RGB565<Screen_Size_X, Screen_Size_Y, Orientation, Density>;
```

| Parameter | Type | Default | Meaning |
|---|---|---|---|
| `Controller` | `AMOLED_controller_type` | | controller, selects the init table |
| `Screen_Size_X` | `std::uint16_t` | | logical width, must match the orientation |
| `Screen_Size_Y` | `std::uint16_t` | | logical height |
| `Orientation` | `drv::orientation_type` | `orientation_0` | orientation, done in software |
| `Offset_X` | `std::uint16_t` | 0 | first RAM column of the panel, see the table. It belongs to the panel and is the same for all orientations |
| `Offset_Y` | `std::uint16_t` | 0 | first RAM row of the panel |
| `Density` | `std::uint16_t` | 127 | pixels per inch of the panel, for the [layout](/vic/reference/layout/#density-and-fonts). 127: one layout unit (0.2 mm) is one pixel |

The panel size and the offsets must be even (`static_assert`).

## Constructor

```cpp
AMOLED(io::handle_type device_handle, std::uint16_t* buffer = nullptr);
```

| Parameter | Type | Meaning |
|---|---|---|
| `device_handle` | `io::handle_type` | logical device handle of the QSPI bus |
| `buffer` | `std::uint16_t*` | framebuffer with `Native_X * Native_Y` pixels, the size of the panel in its native orientation; `nullptr`: set it later with `set_buffer()`, but before `init()` |

| Panel | Framebuffer |
|---|---|
| 240 x 536 | 257280 bytes |
| 368 x 448 | 329728 bytes |
| 466 x 466 | 434312 bytes |
| 450 x 600 | 540000 bytes |

## Color format and interface

RGB565, in the framebuffer as `std::uint16_t`, on the bus with the high byte first. Every `io::write()` is one packet, that is one
period with CS low. The head builds the complete packet:

| Call | Option | Meaning |
|---|---|---|
| `io::write()` | 0 | command packet `02h 00h cmd 00h` and parameters, all bytes on **one** line |
| `io::write()` | 1 | pixel packet `32h 00h 2Ch 00h` (3Ch for the following packets) and up to 512 bytes; the first four bytes on **one** line, the rest on **four** lines |

The head never reads. The hardware reset (RESX low for 30 µs, then 120 ms, before that a sleep out is not allowed) and the power enable pin of the panel are part of
`io::init()`.

To avoid tearing the I/O layer can wait for the TE pin of the panel when it gets a pixel packet with 2Ch in the third byte: this is the
first one of a `present()`.

## Orientation

All eight orientations, mapped in software into the framebuffer, at the same speed.

## Native hooks and read back

Drawing is that of the [`RGB565`](/vic/heads/rgb565/) head: `pixel_set()`, `pixel_get()`, `line_horz()`, `line_vert()`,
`box()`, `blit()` and `cls()` work in the framebuffer, so alpha blending, anti aliasing and sprites need no `framebuffer` head in
front.

`present()` sends the panel lines which changed since the last one, in full width and extended to an even number. A complete 466 x 466
frame takes about 22 ms with 40 MHz, 40 lines take 2 ms. Collect a frame with `dc.present_lock()`.

## Head specific functions

| Function | Meaning |
|---|---|
| `set_buffer(buffer)`, `get_buffer()` | the framebuffer |
| `display_enable(bool)` | 29h / 28h, the RAM is retained |
| `display_brightness(level)` | 51h, D0h after `init()` |
| `display_inverse(bool)` | 21h / 20h |

An AMOLED burns in: the [`burnin_guard`](/vic/heads/burnin-guard/) head in front shifts the picture and dims the display.

## Init sequence

`io::init()`, the vendor init table of the controller (sleep out with 120 ms, SPI write enable, tearing effect line on, brightness control
on), MADCTL 00h, COLMOD 55h, then the framebuffer and the RAM are cleared, display on and brightness. `shutdown()` switches the
display off, enters the sleep mode and waits 120 ms.

## Example

From `demo/heads/AMOLED.cpp` (1.75" 466 x 466 round module with CO5300):

```cpp
#include "head/AMOLED.h"
#include "scene.h"

// other common modules:
//   head::AMOLED<head::AMOLED_CO5300,  280, 456, drv::orientation_0, 20>     co5300_1_64;    // 1.64"
//   head::AMOLED<head::AMOLED_SH8601,  368, 448>                             sh8601_1_8;     // 1.8"
//   head::AMOLED<head::AMOLED_RM67162, 536, 240, drv::orientation_90>        rm67162_1_91;   // 1.91" in landscape
//   head::AMOLED<head::AMOLED_RM690B0, 600, 450, drv::orientation_90, 16>    rm690b0_2_41;   // 2.41" in landscape
typedef vic::head::AMOLED<vic::head::AMOLED_CO5300, 466, 466, vic::drv::orientation_0, 6> panel_type;

static std::uint16_t frame_buffer[static_cast<std::size_t>(panel_type::Native_X) * panel_type::Native_Y];
static panel_type    oled(reinterpret_cast<vic::io::handle_type>(0), frame_buffer);

int main()
{
  oled.init();
  demo_scene(oled);
  oled.display_brightness(128U);
  return 0;
}
```

## Controller notes

[AMOLED.md](https://github.com/mpaland/vic/blob/master/src/head/doc/AMOLED.md) describes the QSPI protocol, the commands and the init tables
and compares the head with other drivers. There is no public datasheet of the SH8601. 1.91" modules with 4 wire SPI instead of
QSPI are not supported. Not tested with a real display yet.
