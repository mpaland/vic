---
title: EPD_1IN69E
description: Head for the 1.69 inch 400 x 400 six color e-paper with two controllers, RAM framebuffer and full refresh on present().
sidebar:
  label: "EPD_1IN69E six color e-paper"
  order: 11.5
---

Head for the 1.69" 400 x 400 e-paper in black / white / yellow / red / blue / green (Waveshare 1.69inch e-Paper (E)). The panel
has two controllers: the primary one drives the odd pixel columns, the secondary one the even ones. The head renders into a
RAM framebuffer of 80000 bytes, one plane per controller in its own format. `present()` sends the planes as they are and
starts a full refresh of about 18 s.

```cpp
#include "head/EPD_1IN69E.h"
```

## Template parameters

```cpp
template<drv::orientation_type Orientation = drv::orientation_0,
         std::uint16_t Density = 127U>
class EPD_1IN69E;
```

| Parameter | Type | Default | Meaning |
|---|---|---|---|
| `Orientation` | `drv::orientation_type` | `orientation_0` | orientation, done in software |
| `Density` | `std::uint16_t` | 127 | pixels per inch of the panel, for the [layout](/vic/reference/layout/#density-and-fonts). 127: one layout unit (0.2 mm) is one pixel |

## Constructor

```cpp
EPD_1IN69E(io::handle_type device_handle);
```

| Parameter | Type | Meaning |
|---|---|---|
| `device_handle` | `io::handle_type` | logical device handle of the SPI bus |

The framebuffer is part of the object: place the head where 80 KB are free.

## Color format

4 bit per pixel: black 0, white 1, yellow 2, red 3, blue 5, green 6. A color is mapped to the nearest of the six, cyan
and magenta to blue, `color::none` is white paper. Black and white are swapped, so a screen which is made for a dark
display is black on white paper; in the [picture mode](/vic/reference/drv/#picture_mode) they are not swapped. With
`set_dither(true)` a color is mixed from the six with an ordered 8 x 8 pattern instead: for pictures. `pixel_get()`
returns the color of the panel.

## Interface

| Call | Option | Meaning |
|---|---|---|
| `io::init()` | - | supply on, RST_N high, MS low, chip selects off |
| `io::write()` | bits 1:0 = 0 | command byte (D/C low) |
| `io::write()` | bits 1:0 = 1 | parameters and frame data (D/C high), a plane of 40000 bytes in one call |
| | bit 4, bit 5 | chip select of the primary / secondary controller, both may be set |
| `io::write()` | 2 | one byte of levels: bit 0 = the RST_N pin, bit 1 = the MS pin |
| `io::read()` | 11h | one data byte of the primary controller |
| `io::read()` | 2 | one byte, bit 0 = 1 while a controller is busy (BUSY_N pin low) |

The controllers have one data line for both directions: the io layer turns it around for a read. Write with 5 MHz,
read with 1 MHz. The chip select goes off after each byte, also within the frame data: in a longer block the controllers
lose the write position and parts of the picture land in a wrong place. The BUSY_N read is necessary, there are no fallback delays.

## Orientation

All eight orientations, mapped in software into the framebuffer.

## Native hooks and read back

`pixel_set()`, `pixel_get()`, `line_horz()`, `line_vert()`, `box()`, `cls()` and `present()`. Lines and boxes are written
directly into the planes, whole bytes at once. `pixel_get()` reads the framebuffer.

:::caution
The drawing context calls `present()` after every primitive, and every `present()` of a changed framebuffer is a
full refresh of about 18 s. Always draw a screen inside `dc.present_lock()` / `dc.present_lock(false)`.
`present()` is skipped when nothing changed since the last refresh.
:::

## Head specific functions

| Function | Meaning |
|---|---|
| `ready()` | the panel answers and its voltages are known; if false, `present()` does nothing until the next `init()` |
| `set_dither(bool)`, `dither()` | ordered dither on / off, off after construction |
| `otp_vcom()`, `otp_power()` | VCOM and the five supply values, read from the panel by `init()` |
| `framebuffer(plane)` | pointer to a plane: 0 = odd columns, 1 = even columns |

## Init sequence

`init()` reads the temperature, VCOM and the supply voltages from the primary controller, resets both and sends the
settings of the refresh. `shutdown()` puts both controllers into deep sleep, `init()` wakes them. Every wait for BUSY has a
limit: 5 s in the init, 45 s for a refresh. The sequence is that of the example of Waveshare, the data sheet of the panel does
not describe the controllers.

## Example

`demo/heads/EPD_1IN69E.cpp`.

## Controller notes

[EPD_1IN69E.md](https://github.com/mpaland/vic/blob/master/src/head/doc/EPD_1IN69E.md): frame data, the commands with
their values and the sequences.
