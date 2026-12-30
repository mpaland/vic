---
title: Heads
description: Display drivers in vic, how they are instantiated and initialized, their native hooks, orientation, viewport and I/O layer.
sidebar:
  label: Overview
  order: 0
---

A display together with its controller is called a **head**. Every head is a class in the namespace `vic::head`,
derived from the driver base class `vic::drv` (`src/drv.h`). A head is platform independent: it talks to the
hardware only through the I/O functions declared in `src/io.h`, which your platform implements once.

## Available heads

| Head | Displays / controllers | Color format | Interface |
|---|---|---|---|
| [`AMOLED`](/vic/heads/amoled/) | CO5300, SH8601, RM67162, RM690B0 AMOLEDs, up to 480 x 600 | RGB565 | QSPI |
| [`BA6x`](/vic/heads/ba6x/) | Wincor Nixdorf BA60 (1 x 16), BA63 (2 x 20), BA66 (4 x 20) customer displays | alpha numeric | USB, RS232 |
| [`digole`](/vic/heads/digole/) | Digole serial graphic modules, up to 256 x 256 | RGB888 (`ESC` color command) | UART, SPI, I²C |
| [`EPD_1IN69E`](/vic/heads/epd-1in69e/) | 1.69" 400 x 400 black / white / yellow / red / blue / green e-paper | 4 bit (6 colors) | SPI (one data line) + BUSY |
| [`HD44780`](/vic/heads/hd44780/) | HD44780, ST7066, KS0066U, SED1278, SPLC780 character LCDs | alpha numeric | 4 or 8 bit parallel, I²C expander |
| [`ILI9325`](/vic/heads/ili9325/) | ILI9325 240 x 320 TFT | RGB565 / RGB666 | SPI, 8 / 9 / 16 / 18 bit memory mapped |
| [`IT8951`](/vic/heads/it8951/) | IT8951 e-paper timing controller, up to 2047 x 2047 (6" 800 x 600 .. 10.3" 1872 x 1404) | 4 bit (16 gray levels, 4096 colors on color filter panels) | SPI + HRDY |
| [`JD79667`](/vic/heads/jd79667/) | JD79667 black / white / yellow / red e-paper, up to 200 x 384 | 2 bit (4 colors) | SPI + BUSY |
| [`MAX7219`](/vic/heads/max7219/) | MAX7219 / MAX7221 8 x 8 LED matrix | 1 bit | SPI |
| [`MIPI_DCS`](/vic/heads/mipi-dcs/) | ILI9341, ILI9342C / E, ILI9488, ST7735, ST7789, ST7796, GC9A01, GC9107, JD9853, NV3007 TFTs | RGB565 / RGB666 | SPI, parallel |
| [`PCD8544`](/vic/heads/pcd8544/) | Nokia 5110 / 3310 84 x 48 LCD | 1 bit | SPI |
| [`seven_segment`](/vic/heads/seven-segment/) | 7 segment digits on any raw segment driver | segments | SPI, shift register |
| [`SSD1306`](/vic/heads/ssd1306/) | SSD1306, SSD1309, SH1106, SH1107 monochrome OLEDs | 1 bit | I²C, 3 / 4 wire SPI, 8 bit parallel |
| [`SSD1322`](/vic/heads/ssd1322/) | SSD1322 256 x 64 gray scale OLEDs | 4 bit gray | SPI, parallel |
| [`SSD1327`](/vic/heads/ssd1327/) | SSD1327 128 x 128 gray scale OLEDs | 4 bit gray | I²C, 3 / 4 wire SPI, 8 bit parallel |
| [`SSD1331`](/vic/heads/ssd1331/) | SSD1331 96 x 64 RGB OLED | RGB565 | SPI, 8 / 16 bit parallel |
| [`SSD1351`](/vic/heads/ssd1351/) | SSD1351 128 x 128 RGB OLED | RGB565 | SPI, parallel |
| [`SSD1680`](/vic/heads/ssd1680/) | SSD1680, SSD1681, SSD1683, SSD1677 black / white (/ red) e-paper, up to 960 x 680 | 1 bit (+ red plane) | SPI + BUSY |
| [`ST7565`](/vic/heads/st7565/) | ST7565, ST7567, UC1701 128 x 64 COG LCDs | 1 bit | SPI, parallel |
| [`ST7920`](/vic/heads/st7920/) | ST7920 128 x 64 graphic LCD | 1 bit | serial, 4 / 8 bit parallel |
| [`STPxxP05`](/vic/heads/stpxxp05/) | STP08xP05, STP16xP05, STP24DP05 LED drivers | 1 bit | SPI |
| [`UC8151`](/vic/heads/uc8151/) | UC8151, UC8176, UC8179, UC8253 black / white (/ red) e-paper, up to 800 x 600 | 1 bit (+ red plane) | SPI + BUSY |
| [`framebuffer`](/vic/heads/framebuffer/) | RAM framebuffer with dirty rect transfer in front of any head | ARGB8888, RGB565, RGB332, L1 | none (bound head) |
| [`RGB565`](/vic/heads/rgb565/) | frame buffer that the display controller of the MCU scans out (LTDC, parallel RGB, MIPI-DSI video mode) | RGB565 | none (the controller reads the buffer) |
| [`memory`](/vic/heads/memory/) | pure RAM head with statistics, unit tests and off screen rendering | ARGB8888 | none |
| [`multihead`](/vic/heads/multihead/) | combines several heads to one screen | of the heads | none (bound heads) |
| [`burnin_guard`](/vic/heads/burnin-guard/) | burn-in protection for OLEDs in front of any head: pixel shift, dimming in stages, wear map | of the bound head | none (bound head) |
| [`dummy`](/vic/heads/dummy/) | null head, swallows everything | none | none |
| [`windows`](/vic/heads/windows/), [`windows_text`](/vic/heads/windows/) | display emulation in a Win32 window | RGB888 | Win32 GDI |
| [`x11`](/vic/heads/x11/) | display emulation in an X11 window | RGB888 | Xlib |
| [`sdl`](/vic/heads/sdl/) | display emulation in an SDL window (Windows, Linux, macOS) | RGB888 | SDL3 |
| [`skeleton`](/vic/heads/skeleton/) | template for a new head |  |  |

Every device head has a small demo program in `demo/heads/<head>.cpp` (CMake target `vic_head_<head>`), linked
with `io_trace.cpp`, which prints the command and data stream the head sends. The programming summaries of the
controller datasheets are in
[`src/head/doc/`](https://github.com/mpaland/vic/tree/master/src/head/doc).

## Instantiate and initialize

Everything that is fixed by the hardware (screen size, orientation, bus mode, controller variant) is a template
parameter, so unused code is optimized away. The constructor takes the logical device handle of the bus (and
nothing else for most heads). Heads are normally static objects:

```cpp
#include "head/SSD1306.h"
#include "dc.h"

static vic::head::SSD1306<128, 64, vic::drv::orientation_180> oled(reinterpret_cast<vic::io::handle_type>(0x3C));

int main()
{
  oled.init();                  // io::init(), controller init sequence, clear screen
  vic::dc dc(oled);             // drawing context on the head
  dc.set_color(vic::color::white);
  dc.disc({ 64, 32 }, 20U);
  oled.display_contrast(0x40U); // display control is public
  return 0;
}
```

The public interface of every head is small:

| Function | Meaning |
|---|---|
| `init()` | init the interface (`io::init()`), send the controller init sequence, clear the screen |
| `shutdown()` | display off / sleep / power down, also called by the destructor |
| `version()` | head name and version string |
| `is_graphic()` | `true` for graphic heads, `false` for alpha numeric (text) heads |
| `screen_width()`, `screen_height()` | screen size in pixel (graphic) or characters (alpha numeric) |
| `viewport_width()`, `viewport_height()`, `viewport_set()`, `viewport_get()` | viewport, see below |
| `display_enable()`, `display_brightness()`, `display_contrast()` | display control, no-op if the head doesn't support it |
| `set_offset()` | screen offset, the scrolling of the display controller, `false` if the head doesn't support it, see [drv](/vic/reference/drv/#set_offset) |
| `framebuffer_set_display()`, `framebuffer_set_access()`, `framebuffer_get_count()` | framebuffer planes, see [`framebuffer`](/vic/heads/framebuffer/) |

Some heads add their own public functions (`display_inverse()`, `cursor_set()`, `char_define()`, ...), listed on
their pages. All drawing functions are protected: you draw with a drawing context `vic::dc` on graphic heads or a
text context `vic::tc` on alpha numeric heads, see [dc](/vic/reference/dc/) and [drv](/vic/reference/drv/).

## Native hooks and the gpr fallback

The graphic primitive renderer (gpr) decomposes every primitive (lines, circles, discs, triangles, text, ...) into
a few basic operations. `drv` declares them as virtual functions with a slow generic fallback, so a head only
has to implement `pixel_set()` and `pixel_get()`. A head overrides the others when its controller can do them
faster, typically with one address window setup and a pixel stream or a native command:

| Hook | Fallback in `drv` | Overridden by heads with |
|---|---|---|
| `pixel_set(vertex, color)` | none (no-op), mandatory for graphic heads | every graphic head |
| `pixel_get(vertex)` | returns `color::none` | heads which can read back (RAM buffer or bus read) |
| `line_horz(v0, v1, color)` | `pixel_set()` per pixel | an auto incrementing GRAM window or a line command |
| `line_vert(v0, v1, color)` | `pixel_set()` per pixel | a one column window or a line command |
| `box(rect, color)` | one `line_horz()` per row | a window fill or a rectangle command |
| `move(source, destination)` | `pixel_get()` / `pixel_set()` per pixel | a copy command or a RAM buffer |
| `blit(rect, pixels, stride)` | clipped `pixel_set()` per pixel | an auto incrementing GRAM window |
| `blit_raw(rect, data, stride, format)` | takes no format (returns false), the caller uses `blit()` | a display which takes the format as it is (the flush of a `framebuffer`) |
| `cls(bg_color)` | no-op | every head |
| `present()` | no-op | heads with a RAM buffer (sends it to the display) |

The drawing context hands `line_horz()`, `line_vert()`, `box()` and `blit()` directly to the head when no shader
is active and the color is opaque, otherwise every pixel goes through the shader pipe and `pixel_set()`. A disc is
therefore a handful of `line_horz()` calls, which a TFT head sends as a few window streams. See
[Architecture](/vic/design/architecture/).

### pixel_get and read back

`pixel_get()` returns `color::none` when the head can't read its pixels back (serial buses without read, write only
controllers). Alpha blending and anti aliasing then blend against the background color of the drawing context;
put a [`framebuffer`](/vic/heads/framebuffer/) head in front of the display if the real pixels are needed. See
[Write only displays](/vic/design/write-only-displays/) and [Anti aliasing](/vic/design/anti-aliasing/).

### present

The drawing context calls `present()` after every primitive. Heads which write directly into the display RAM
ignore it, heads with a RAM buffer (SSD1306, ST7565, PCD8544, e-paper, ...) transfer the buffer. Use
`dc.present_lock()` / `dc.present_lock(false)` to collect a whole frame and present it once.

## Orientation

`drv::orientation_type` has eight values: `orientation_0`, `orientation_90`, `orientation_180`, `orientation_270`
(clockwise) and the vertically mirrored `orientation_0m`, `orientation_90m`, `orientation_180m`,
`orientation_270m`. The head takes care of the rotation so that `(0, 0)` is always the top left pixel. The screen
size template parameters are the **logical** size and must match the orientation, e.g. a 240 x 320 panel is
`320, 240` in `orientation_90`.

How a head rotates depends on the controller:

- TFT and RGB OLED controllers (MIPI DCS, ILI9325, SSD1331, SSD1351) use their address mode / remap registers, all
  eight orientations at full speed.
- Heads with a RAM framebuffer (EPD_1IN69E, JD79667, PCD8544, SSD1322, SSD1327, SSD1680, ST7565, ST7920, UC8151), the IT8951, the RGB565 and
  the AMOLED head map the pixels in software, all eight orientations.
- The SSD1306 head does `orientation_0`, `0m`, `180` and `180m` with the controller mirror bits, the others (and all of the
  SH1107) in software.
- Alpha numeric heads and the virtual heads have no orientation.

The datasheet default is `orientation_0`; many modules are upright in another orientation, the head pages and the
demos name it.

## Screen and viewport

`drv` distinguishes the screen (the drawing buffer) from the viewport (the visible window of the physical
display). `viewport_set()` moves the viewport over a larger screen and calls `present()`. Only heads with their
own buffer support a viewport larger than the display: [`memory`](/vic/heads/memory/),
[`dummy`](/vic/heads/dummy/), [`windows`](/vic/heads/windows/), [`x11`](/vic/heads/x11/), [`sdl`](/vic/heads/sdl/) and the
[skeleton](/vic/heads/skeleton/) template take viewport sizes and offsets. The device heads have screen = viewport.

## I/O abstraction

The heads access the hardware through `src/io.h`:

```cpp
namespace vic { namespace io {
  void delay(std::uint32_t time_to_delay);                                  // ms
  typedef const void* handle_type;                                          // logical device handle
  void init(handle_type device_handle);                                     // bus setup, display reset
  bool write(handle_type device_handle, std::uint32_t option,
             const std::uint8_t* data_out, std::size_t data_out_length,
             std::uint8_t* data_in, std::size_t data_in_length,
             std::uint32_t timeout = 0U);
  bool read(handle_type device_handle, std::uint32_t option,
            std::uint8_t* data_in, std::size_t& data_in_length,
            std::uint32_t timeout = 0U);
  namespace mem {                                                           // memory mapped buses
    template <typename VALUE_TYPE> void write(volatile void* const address, VALUE_TYPE value);
    template <typename VALUE_TYPE> VALUE_TYPE read(volatile void* const address);
  }
} }
```

The `option` parameter tells the I/O layer what the bytes are. Most heads use `0` = command and `1` = data, i.e.
the level of the D/C (A0, RS) line. A few heads add more values:

| Head | `io::write()` option | `io::read()` option |
|---|---|---|
| `MIPI_DCS`, `SSD1331`, `SSD1351` | 0 command, 1 parameters / pixels | 1 GRAM pixel bytes after the read command |
| `ILI9325` (SPI mode) | 0 index register, 1 data | 1 GRAM pixel |
| `SSD1306` | 0 command, 1 data (I²C: the control byte is the first byte of the block) | 1 one GDDRAM byte |
| `SSD1327` | 0 commands and parameters, 1 data (I²C: the control byte is the first byte of the block) | not used |
| `AMOLED` | 0 command packet on one line, 1 pixel packet: four bytes on one line, the rest on four lines | not used |
| `SSD1322`, `PCD8544`, `ST7565`, `ST7920` | 0 command / instruction, 1 data | not used |
| `SSD1680` | 0 command, 1 data | 2 BUSY pin in bit 0 |
| `IT8951` | 0 command packet, 1 data packet (the head sends the preamble word) | 1 data words (the io layer sends the read preamble and drops the dummy word), 2 busy flag in bit 0 (inverted HRDY pin) |
| `JD79667`, `UC8151` | 0 command, 1 data | 2 busy flag in bit 0 (inverted BUSY_N pin) |
| `EPD_1IN69E` | bits 1:0: 0 command, 1 data; bit 4 / 5: chip select of the primary / secondary controller; 2 levels of RST_N (bit 0) and MS (bit 1) | 11h one data byte of the primary controller, 2 busy flag in bit 0 (inverted BUSY_N pin) |
| `HD44780` | low byte: 0 instruction, 1 data, 2 init nibble; bits 8..23: execution time in µs | 0 busy flag and address counter |
| `MAX7219`, `STPxxP05`, `seven_segment`, `digole` | 0 | not used |
| `BA6x` | 0 framed command | 0 status answer |

A read which the bus can't do returns `false`, the head then falls back (`pixel_get()` returns `color::none`, the
HD44780, SSD1680, JD79667 and UC8151 heads wait a fixed time). `demo/heads/io_trace.cpp` implements the four functions as a hex
dump to stdout and is the template for a real I/O layer. Every function is described in
[Write your own head: Platform I/O](/vic/heads/skeleton/#platform-io), installation in
[Installation](/vic/getting-started/installation/).
