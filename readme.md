# Video Interface Controller library

[![Docs](https://img.shields.io/badge/docs-mpaland.github.io%2Fvic-38bdf8)](https://mpaland.github.io/vic/)
[![Release](https://img.shields.io/github/v/tag/mpaland/vic?label=release&sort=semver)](https://github.com/mpaland/vic/tags)
[![CI](https://github.com/mpaland/vic/actions/workflows/ci.yml/badge.svg?branch=master)](https://github.com/mpaland/vic/actions/workflows/ci.yml)
[![CodeQL](https://github.com/mpaland/vic/actions/workflows/codeql.yml/badge.svg?branch=master)](https://github.com/mpaland/vic/actions/workflows/codeql.yml)
[![C++11](https://img.shields.io/badge/C%2B%2B-11-blue.svg?logo=cplusplus)](https://en.cppreference.com/w/cpp/11)
[![Header only](https://img.shields.io/badge/header--only-yes-brightgreen.svg)](#highlights-and-design-goals)
[![No heap](https://img.shields.io/badge/heap-none-brightgreen.svg)](#highlights-and-design-goals)
[![Compilers](https://img.shields.io/badge/compilers-MSVC%20%7C%20GCC%20%7C%20Clang-informational.svg)](.github/workflows/ci.yml)
[![Last commit](https://img.shields.io/github/last-commit/mpaland/vic.svg)](https://github.com/mpaland/vic/commits/master)
[![Stars](https://img.shields.io/github/stars/mpaland/vic.svg?style=social)](https://github.com/mpaland/vic/stargazers)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)


### A universal, lightweight, extremely fast and powerful C++ library for driving graphic, dot, alpha numeric and seven-segment displays in embedded systems

**Website and documentation: [mpaland.github.io/vic](https://mpaland.github.io/vic/)** (command reference, head reference and examples)

## Highlights and Design Goals
- Designed for displays on **(slow) serial buses** like SPI, I²C or UART: primitives are rendered with a minimum of
  commands sent to the display, no framebuffer transfer is needed (but supported)
- Blazing fast primitive rendering of lines, circles, triangles, boxes, text etc.
- Sprite Engine (sheet and dynamic canvas) for moving objects with rotation, zoom and collision detection
- Vertex/pixel shader pipe with dynamic clipping, gradient, brush, zoom, rotate etc. shaders
- Support of all color formats from monochrome up to 32 bit alpha blending color displays
- Full transparency and alpha channel blending support out of the box
- Anti aliasing support for smooth edges of lines, circles, discs, sectors and triangles
- HEADER ONLY implementation, no module compilation
- Multi display support, as many displays as you may like in one system
- Multihead driver, combine any number of (different) single displays to one big display screen
- Burn-in protection for OLEDs: shifts the picture, dims the display in stages and counts the wear, in front of any head
- Platform and CPU independent code, NO dependencies, NO STL, NO new/delete, NO `float` - just clean and pure C++(11)
- Platform independent low level driver design with I/O abstraction, **the very same low level display driver runs everywhere**
- Streaming image decoders for JPEG, PNG, BMP, GIF, ICO and XPM files (`lib/vicpic.h`): the file comes in byte packets and is drawn scaled into a box
  while it is decoded, without heap and without an image buffer, a JPEG of any size takes 3.8 KB RAM
- Simple widgets like images (files, raw and XPM), SVG icons, QR codes, charts, gauges, checkboxes, progress bars, etc.
- Layout engine: one screen design for every display, sizes in physical units, worked out by the compiler (`layout.h`)
- Text entry, menus and message boxes: edit field, on-screen keyboard, a modal text input, list, roller, a `static const` menu tree and a modal message box, by touch or with NEXT / ENTER
- Support of scaling vector fonts
- Support of different font formats (proportional, monospace), ASCII/UTF-8 support and text/font rendering
- Framebuffer, viewport and blitter support
- **NO floating point math**, only fast integer operations
- VERY clean, mature and stable C++ code, LINT and L4 warning free, automotive ready
- Very easy to use and fast implementation of own/new display drivers
- Extensive unit test suite, built and run with MSVC, GCC, Clang and sanitizers on every commit
- Doxygen commented code
- MIT license

## What is VIC _not_?
VIC is not meant to be a fully loaded window manager, widgets, dialogs and theme rendering framework.
If you need an advanced windowed GUI, there are many other cool libraries around, like LVGL, µC/GUI, StWin etc.
But such a (high level) library may use VIC as its rendering and display driver layer via the `blit()` command.
  
**VIC or a GUI framework like LVGL?** VIC is a graphic/widget rendering and display driver layer, not a GUI. If your display is a
TFT, your controller has RAM for a framebuffer and you need advanced controls, themes, a GUI framework is the right tool. VIC is made
for the other cases: Write only or serial displays, controllers with their own GRAM and native fill commands,
monochrome and odd devices (OLEDs, LED matrices, VFD text displays, seven segment), heterogeneous multihead setups and
MCUs with a few KB of RAM. Both can be combined: a GUI framework's flush callback is exactly a `blit()`, so a VIC head
can serve as its display driver. For LVGL 9 the adapter `gui/lvgl.h` does it, `vic::gui::lvgl gui(head, buffer, size);`
makes any head LVGL's display.

## VIC compared to other libraries
How VIC compares to other popular embedded display libraries:

| | VIC | LVGL | emWin | LovyanGFX | TFT_eSPI | Adafruit GFX | U8g2 |
|---|---|---|---|---|---|---|---|
| Kind | Rendering, display driver and widget layer | GUI framework | GUI framework with window manager | Graphics and sprite library | TFT graphics and sprite library | Graphics core, one driver library per display | Monochrome graphics library |
| Language | C++11 | C99 | C99 | C++ | C++ (Arduino) | C++ (Arduino) | C, C++ wrapper for Arduino |
| License | MIT | MIT | commercial, royalty free (free licenses for some NXP, Renesas and Nuvoton MCUs) | BSD | BSD, MIT parts | BSD | BSD, each font with its own license |
| Header only | ✅ | ❌ | ❌ | ❌ | ❌ | ❌ | ❌ |
| Dependencies | none | none | none | Arduino, ESP-IDF or Pico SDK | Arduino core | Arduino core, Adafruit BusIO | none |
| Heap | none | required (own pool or malloc) | required (own pool) | for sprites | for sprites | for canvases | none |
| 8 bit MCUs | ✅ | ❌ (16 bit and up) | ❌ (16 bit and up) | ❌ | ❌ (targets 32 bit) | ✅ | ✅ |
| Runs without tick source and periodic handler | ✅ | ❌ | drawing ✅, the window manager needs GUI_Exec() | ✅ | ✅ | ✅ | ✅ |
| Draws without a framebuffer | ✅ (native display commands) | ❌ (draw buffer required) | ✅ (indirect drivers, cache for alpha / AA on write-only displays) | ✅ | ✅ | ✅ (driver dependent) | page or full buffer, none in U8x8 text mode |
| Display drivers | included, platform independent | flush callback, some MIPI drivers included | GUIDRV per controller family, one included in the license | included | included, one per build | separate library per display | included |
| Different displays in one system | ✅ | ✅ | ✅ (one layer per display) | ✅ | ❌ | ✅ | ✅ |
| Multihead (several displays as one screen) | ✅ | manual, in the flush callback | ✅ (GUIDRV_Dist, same color format) | ❌ | ❌ | ❌ | ❌ |
| Color depth | 1 bit up to ARGB8888 | 1 bit up to ARGB8888 | 1 bit up to ARGB8888 | 1 bit up to ARGB8888 | RGB565 | 1, 8 and 16 bit | 1 bit |
| Alpha blending | ✅ | ✅ | ✅ | ✅ | ✅ | ❌ | - |
| Burn-in protection for OLEDs | ✅ (shift, dimming in stages, wear map) | ❌ | ❌ | ❌ | ❌ | ❌ | ❌ |
| Character LCDs, VFDs, seven segment displays supported | ✅ | ❌ | ❌ | ❌ | ❌ | ❌ | ❌ |
| Anti aliased primitives | ✅ | ✅ | ✅ (PRO or add-on) | ✅ | ✅ | ❌ | - |
| Arcs and sectors | ✅ | ✅ | ✅ | ✅ | ✅ | ❌ | arcs |
| Gradients | ✅ | ✅ | ✅ | ✅ | ✅ | ❌ | - |
| Shader pipe (clipping, brush, zoom, free rotation) | ✅ | layers and transforms | clip rect, memory devices with rotation, zoom and blur | clip rect, affine image transforms | viewport, sprite rotation | ❌ | clip window |
| Sprites | engine with rotation, zoom, z-order, collision detection, background restore | ❌ (animated images) | legacy: animated bitmaps with z-order and background restore | off screen buffers with rotation and zoom | off screen buffers with rotation | off screen canvases | ❌ |
| Anti aliased fonts | ✅ | ✅ | ✅ | ✅ | ✅ | ❌ | - |
| Scalable vector fonts | ✅ | optional (Tiny TTF, FreeType) | ✅ (own vector format, TTF via FreeType) | ❌ | ❌ | ❌ | ❌ |
| SVG rendering | ✅ (SVG Tiny subset, no heap, no float) | optional (ThorVG) | optional (ThorVG, NanoVG, OpenVG, VGLite or NemaVG) | ❌ | ❌ | ❌ | ❌ |
| Image files | ✅ JPEG, PNG, BMP, GIF, ICO and XPM out of a byte stream, scaled into a box, no heap, no image buffer (JPEG in 3.8 KB RAM) | optional: BMP, JPEG (TJpgDec, libjpeg-turbo), PNG (LodePNG, libpng), GIF, WebP | BMP, JPEG, GIF, PNG (with a PNG library), out of the memory or by a read callback | BMP, JPEG, PNG, QOI | ❌ (separate libraries like TJpg_Decoder and PNGdec) | ❌ (BMP with the Adafruit ImageReader library) | ❌ (XBM arrays) |
| UTF-8 | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ (custom fonts) | ✅ |
| Widgets | 32 (charts, gauges, sliders, buttons, keyboard, menu, message box ...) | 30+ with layouts, styles, themes | 31 with dialogs and skinning | one button | one button | one button | menus and dialogs |
| Input | touch event routing, focus with NEXT / ENTER or a rotary knob | touch, keypad, encoder | touch, multi-touch, mouse, joystick, keyboard focus | touch drivers | touch driver (XPT2046) | ❌ | buttons, encoder |
| PC simulator | Windows, X11, SDL | SDL, X11, Wayland, Windows | Windows, web browser (emWin4Web) | SDL, OpenCV, Linux framebuffer | ❌ | ❌ | SDL |
| Unit tests on every commit | ✅ | ✅ | not public | build checks | ❌ | one host test | build tests |

Status December 2026: LVGL 9.6, emWin 7.2.1, LovyanGFX 1.3, TFT_eSPI 2.5.43, Adafruit GFX 2.0, U8g2 2.37.

## Design of VIC
Most display libraries render into a RAM framebuffer and transfer the complete buffer to the display afterwards.
This works fine for memory mapped displays, but embedded displays are often connected via SPI, I²C or UART with a
few MBit/s or even kBit/s. Transferring a complete framebuffer over such a link takes far too long for fast updates,
and small microcontrollers don't have the RAM for a big framebuffer anyway.

VIC therefore renders **directly to the display** and tries to send as few commands as possible:
- Every primitive is decomposed into the most powerful commands the display controller understands. If the controller
  can fill a box or draw a horizontal line natively, a disc is sent as a handful of line commands instead of thousands
  of pixels. A head driver simply overrides `line_horz`, `line_vert`, `box` or `move` to make use of such commands.
- Only what changes is drawn. Sprites restore just their background, the progress bar widget draws only the delta.
- Alpha blending and anti aliasing read the background pixel back from the display (or use a framebuffer head /
  a canvas sprite when the display is write only), everything else is write only traffic.
- If a display or an application really needs a framebuffer, the `framebuffer` and `memory` heads provide one in RAM
  and the display is updated with `present()`.

**Displays which can't read their pixels back** (most serial displays) return `color::none` from `pixel_get()`. The
drawing context then blends alpha and anti aliasing pixels against its background color once one is set with
`dc::set_bg_color()`, which is exact on uniform backgrounds and needs no RAM. If the real pixels are needed (sprites, fill, anti aliasing on
images), put the `framebuffer` head between the display driver and the drawing context. It keeps a RAM copy in the
format you choose (ARGB8888, RGB565, RGB332 or 1 bit L1), remembers the dirty rect and transfers only the changed
window on `present()`: as one block in its storage format if the head behind it takes that format (`blit_raw()`, e.g.
an RGB565 framebuffer in front of a MIPI DCS display: one address window, no conversion), else with `blit()`. This is also the "render in RAM, stream the changed window" model modern TFT
controllers with an autoincrementing GRAM window are made for, and it is the user's decision per display, the device
drivers themselves keep no buffers.

A 240 x 320 ST7789 over SPI can't read its GRAM back, so sprites and anti aliasing on a gradient won't blend. A
`framebuffer` head in front of the display driver fixes that, the drawing code stays the same:
```c++
vic::head::MIPI_DCS<vic::head::MIPI_DCS_ST7789, 240, 320> lcd(spi_handle);     // the write only display
vic::head::framebuffer<240, 320, 1, vic::color::format_RGB565> fb(lcd);         // 150 KB RAM copy, blits the dirty rect to lcd
vic::dc _dc(fb);                                                                // draw into the framebuffer, not into lcd
fb.init();                                                                      // initializes the lcd as well

_dc.anti_aliasing_enable();
_dc.alpha_blending_enable();
_dc.present_lock();                                   // collect a whole frame, don't transfer after every primitive
_dc.set_color(vic::color::blue);
_dc.disc({ 120, 160 }, 50);                           // the edge pixels are blended against the RAM copy
_dc.set_color(vic::color::argb(0xFF, 0xFF, 0xFF, 0x80));   // white, alpha 128
_dc.box({ 20, 20, 220, 60 });                         // half transparent box over the disc, needs the pixels below
_dc.present_lock(false);                              // transfers the dirty rect (one GRAM window) to the display
```
Without the `framebuffer` head and a uniform background `_dc.set_bg_color(vic::color::black)` gives the same
anti aliasing result for the disc without any RAM, only the transparent box can't be blended then.


## Class design

![](doc/viclib.svg)

The hardware graphic display driver is called _head_ here and only needs to implement `pixel_set` and `pixel_get` functions. But most modern display controllers can provide more sophisticated functions for native line/box rendering, block moving (blit) etc.
If a controller can provide such special functions, the according function is implemented in the driver by simply overriding the virtual function of the `drv` base class.
All graphic functions which the controller/driver can't provide natively are handled by the `gpr`.
Of course, native rendering on a specialized LCD controller is always faster and should be preferred.

The native hooks are deliberately limited to primitives which have exactly one correct pixel result: `line_horz`,
`line_vert`, `box`, `move`, `cls`, `blit` (a block of pixels), `blit_palette` (a block of color numbers) and `blit_raw` (a
block of pixels in a display format, the flush of a framebuffer). Everything else (diagonal lines, circles, discs,
sectors, triangles, text) is decomposed by the `gpr` into these hooks, so every head renders exactly the same pixels
and the anti aliasing stays deterministic: the interior of an anti aliased disc is still sent as native horizontal
runs, only the edge pixels are single alpha pixels. There are no hooks for native diagonal lines or circles on
purpose, a controller's own algorithm would make the result head dependent.

### gpr
The Graphic Primitive Renderer provides fast rendering functions for all basic primitives like lines, circles, triangles, discs, pies, pattern fill, etc.
The `gpr` doesn't use any floating point math, only fast integer operations.
Furthermore the `gpr` should be a collection of the fastest implementations of the most modern, fast and reliable primitive rendering algorithms.
So, if you find any errors, have speed improvements or even a better algorithm for some primitives - **please** share and contribute!

All rects (`rect_type`) are right/bottom **exclusive**, like `{ left, top, right, bottom }` covers the pixels
`left <= x < right` and `top <= y < bottom`. Angles are given in degrees, 0° is at 3 o'clock and angles run
counter clockwise. Angle intervals like in `sector()` are half open (`[start, end)`), so adjacent sectors tile without gaps
or double drawn pixels.

Outlines are one pixel wide by default, `set_pen_width()` makes `line()`, `polyline()`, `triangle()`, `rectangle()`
and `circle()` wider:
- A line is the rectangle around its segment with butt caps, an axis aligned line is a box (an even width has its
  extra pixel at the bottom / right). Every pixel is written once, so translucent pens work.
- Polylines and triangles get round joints. The joints overlap the lines, a translucent pen is blended twice there.
- A rectangle grows inwards, its outer size stays the rect. The pen width of a rounded rectangle is limited to its
  border radius.
- A circle is the ring around its radius, like `sector()` with the radii `radius - (width - 1) / 2` and
  `radius + width / 2`.
- `line_horz()` and `line_vert()` always stay one pixel wide, filled primitives and text are not affected.

### txr
The Text Renderer is responsible for rendering text fonts on graphic displays. It supports antialiasing, monospaced and proportional fonts.

Fonts are header files in `src/font/`, a font is a class with one `info()` method which returns the glyph data
(`font::font_type`, see `src/font.h`). Available fonts:
- `LCD_6x8`, `LCD_6x10`, `LCD_8x8`: monospaced 1 bit pixel fonts for small displays, ASCII + Latin-1
- `Montserrat_10_aa2`, `Montserrat_12_aa2`, `Montserrat_16_aa4`, `Montserrat_24_aa4`: proportional, anti aliased,
  ASCII + Latin-1, generated from the Montserrat TTF (OFL)
- `Montserrat_fixed_14_aa4`: monospaced Montserrat (9 pixel cell, wide glyphs condensed), anti aliased, ASCII + Latin-1
- `Michroma_10_aa2`, `Michroma_12_aa2`, `Michroma_16_aa4`, `Michroma_24_aa4`: same for the Michroma TTF (OFL)
- `Orbitron_10_aa2`, `Orbitron_12_aa2`, `Orbitron_16_aa4`, `Orbitron_24_aa4`: same for the Orbitron TTF (OFL), ASCII
  and most of Latin-1
- `DSEG7_16_aa4`, `DSEG7_24_aa4`, `DSEG7_32_aa4`, `DSEG14_16_aa4`, `DSEG14_24_aa4`, `DSEG14_32_aa4`: 7 and 14 segment
  LCD look, generated from the DSEG Classic TTFs (OFL). `!` is the blank digit, `.` has no width
- `Arial_std_12_aa2`, `Arial_num_16x24_aa4`: legacy fonts

Vector (outline) fonts scale to any size, one header serves all sizes: `set_font(font, size)`, size is the line
height in pixel. Stems, bars and dot rows are hinted to whole pixels, so they stay crisp at every size, the umlaut
dots keep a 1 pixel gap to the letter and to each other:
- `Montserrat_vec` (27 KB), `Michroma_vec` (32 KB): proportional, ASCII + Latin-1 (OFL)
- `Orbitron_vec` (23 KB): proportional, geometric, ASCII and most of Latin-1 (OFL)
- `Doto_vec` (30 KB, the dots are stored as moves of one dot): dot matrix with round dots, the look of an LED display, ASCII + Latin-1
  (OFL). The dot grid is exactly regular at line heights of multiples of 39 px (39 px: 3 px dots every 4 px)
- `DSEG7_vec` (11 KB), `DSEG14_vec` (21 KB): 7 and 14 segment LCD look (DSEG Classic, OFL), the digits fill the line height

They are generated with `tools/vecfontgen.py` from TrueType fonts with quadratic outlines, `--axes` selects the
instance of a variable font (`Doto_vec`: `--axes ROND=100,wght=700`).
`#define VIC_FONT_VECTOR_ASCII_ONLY 1` in the [`vic_config.h`](#settings-of-the-application) of your application keeps the ASCII chars only, that is less than half of the
data: `Montserrat_vec` 11 KB, `Michroma_vec` 13 KB, `Orbitron_vec` 12 KB, `Doto_vec` 15 KB.

The `demo/demo_vecfont.cpp` shows `Montserrat_vec`, `Michroma_vec` and `Orbitron_vec` from 9 to 44 px,
`DSEG7_vec` and `DSEG14_vec` as a stopwatch and a ticker over their unlit segments and zooms a word from 8 to 85 px,
one pixel size per frame (one cycle of the demo):

![](doc/demo_vecfont.gif)

New fonts are generated from any TTF/OTF file with `tools/fontgen.py` (Python 3 with `freetype-py`, Pillow for
the optional preview), the number is the line
height in pixel and `--bpp` the gray levels (1 = mono, 2 or 4 = anti aliased):
```
python tools/fontgen.py src/font/ttf/Montserrat-Regular.ttf --size 12 --bpp 2
python tools/fontgen.py myfont.ttf --size 20 --bpp 4 --ranges 20-7E --name MyFont_20 --preview myfont.png
```
The glyphs are hinted with the FreeType auto hinter and stems thinner than a pixel are darkened, so a stem is one
solid pixel column instead of two gray ones (`--darken`, automatic by default). The anti aliased glyphs are sharpened:
faint thin strokes get the full intensity, the gray pixels beside straight stems are rounded to whole pixels and the
umlauts get solid dots with a gap to the letter (`--no-sharpen`).
`tools/gen_fonts.cmd` regenerates all fonts above. Rule of thumb for the flash size: about
`glyphs * (height * width * bpp / 8 + 8)` byte with the size of the drawn part of the glyphs, e.g. 190 glyphs of a 12 px 2 bit
font take about 5 KB, a 24 px 4 bit font about 16 KB. Restrict the ranges (`--ranges 30-39` for digits) if a display only shows numbers.

### dc
To draw anything on the screen, at least one Drawing Context is necessary.
The `dc` stores information about the pen color, the anti aliasing setting and has an associated pipe of shaders.
Shaders are extremely fast and modify the rendered pixel (or its position) before it is sent to the head driver.
Several drawing contexts can share one head.

Available stock shaders are:
- alpha blender
- clipping
- zoom
- offset
- flip
- tint
- brush
- gradient (distance weighted, horizontal, vertical, solid)
- rotate

### tc
The Text Context is the counterpart of the `dc` for text only (Alpha Numeric) displays. It renders UTF-8 strings with the selected font, including control chars like `\n`, `\r` and the inline color escape `\aRRGGBB`.

### drv
The base class of the custom head driver which adds some mandatory driver routines.
All vic color calculations are done in ARGB 32 bit format. If a display has less colors, like 15 bit RGB, the specific driver
class is responsible for color reduction. Conversion routines provides the `color` class.

### head
The specific display driver. A display together with its controller is referenced here as `head`. And `head` is the namespace of all specific drivers. A head driver is platform independent can run on any system.  
Available heads are:  
| Head | Display |
|---|---|
| `AMOLED` | QSPI AMOLED controllers CO5300, SH8601, RM67162 and RM690B0, RGB565 framebuffer of the application (PSRAM) |
| `BA6x` | Wincor Nixdorf BA60 / BA63 / BA66 customer displays |
| `HD44780` | HD44780 / ST7066 / KS0066 Alphanumeric character LCDs, 4 or 8 bit bus |
| `MAX7219` | MAX7219 / MAX7221 8 x 8 LED matrices |
| `Digole` | Digole serial graphic modules |
| `EPD_1IN69E` | 1.69" 400 x 400 six color e-paper (black / white / yellow / red / blue / green) |
| `ILI9325` | ILI9325 TFT controller |
| `IT8951` | IT8951 16 gray level e-paper controller (6" .. 13.3" panels, color filter panels with 4096 colors), no framebuffer |
| `JD79667` | JD79667 black / white / yellow / red e-paper |
| `MIPI_DCS` | MIPI DCS TFT controllers (ILI9341, ILI9342C / E, ILI9488, ST7735, ST7789, ST7796, GC9A01, GC9107, JD9853, NV3007 ...) |
| `PCD8544` | Nokia 5110 / 3310 LCD |
| `SSD1306` | SSD1306 / SSD1309 / SH1106 / SH1107 monochrome OLEDs |
| `SSD1322` | SSD1322 4 bit grayscale OLEDs |
| `SSD1327` | SSD1327 128 x 128 4 bit grayscale OLEDs |
| `SSD1331`, `SSD1351` | 96 x 64 and 128 x 128 RGB565 OLEDs |
| `SSD1680` | SSD1680 / SSD1681 / SSD1683 / SSD1677 e-paper (1.54" .. 13.3") |
| `ST7565` | ST7565 / ST7567 / UC1701 monochrome COG LCDs |
| `ST7920` | ST7920 monochrome graphic LCD |
| `STPxxP05` | STP08xP05 / STP16xP05 / STP24DP05 LED array drivers |
| `UC8151` | UC8151 / UC8176 / UC8179 / UC8253 e-paper (2.13" .. 7.5") |
| `seven_segment` | Seven segment displays |
| `framebuffer` | RAM framebuffer with dirty rect transfer in front of any other head, dirty rect transfer |
| `RGB565` | RGB565 frame buffer that a display controller scans out on its own (LTDC, parallel RGB, MIPI-DSI video mode), any orientation, dirty lines to a flush hook |
| `multihead` | Combines several heads to one screen |
| `burnin_guard` | Burn-in protection in front of any other head: pixel shift, dimming in stages, optional wear map |
| `memory` | Pure RAM head with statistics, ideal for unit tests and off screen rendering |
| `dummy` | Null head |
| `windows` | Emulates a display in a Win32 window |
| `x11` | Emulates a display in an X11 window (Linux, only Xlib needed) |
| `sdl` | Emulates a display in an SDL window (Windows, Linux, macOS, needs SDL3) |
| `skeleton` | Template for new heads |

`skeleton.h` is the template for new heads. `src/head/doc/` holds a programming summary (`*.md`) of each
controller datasheet with the register / command tables, the orientation bits and what the head sends;
`RGB565.md` covers the scan-out frame buffer of `RGB565`. The vendor
datasheets (PDF) are not part of the repository.

### sprite
I have always been fascinated by hardware sprites that computers like the Commodore 64 or Amiga offered. When designing VIC, 
I wanted to create a simple but fast and flexible sprite rendering engine with collision detection, rotation and unlimited sprite layers.  
Sprites are moving objects which restore their background when they move.  
`sprite::sheet` renders frames out of a constant sprite sheet (RGB565, RGB888, ARGB8888, RGBA8888) and needs no RAM for the pattern,  
`sprite::canvas` is a sprite which can be drawn on with the normal `dc` functions and  
`sprite::canvas_sheet` loads sheet frames into a canvas. Canvas sprites can be rotated by any angle at zero cost when no rotation is used. Overlapping sprites are
rendered in z-order with alpha blending.  
Pixel exact collision detection comes for free: set a collision handler (`set_collision_handler()`) on a sprite and it is called once for every other sprite it overlaps with when it is
rendered, or poll `get_collision()` after `render()`. Without a handler the detection costs nothing.  
For fast background restoration without using an array due to memory constrains, I created an [avl_array](https://github.com/mpaland/avl_array) buffer, 
which is extremely fast and doesn't consume much memory. Where the frame size of a sprite is fixed, a plain two dimensional
array with x and y as keys (4 byte per pixel) is used instead: for the restore buffer of a sheet sprite and for both buffers
of `sprite::canvas_sheet_xy`, a canvas sheet which needs about half of the RAM.  
The `demo/demo_sprite.cpp` is completely rendered by VIC primitives and shows sheet sprites, a canvas sprite (the ball), rotation,
alpha blending, z-order and the collision detection (the ghosts turn red when they meet):

![](doc/demo_sprite.gif)

### widget
Simple widgets which are useful in nearly every embedded project:  
`widget::image` renders the arrays of a program, raw pixels (L1, RGB332, RGB555, RGB565, RGB888, ARGB8888) and XPM3 images, and JPEG, PNG, BMP, GIF, ICO and XPM files out of the memory or a stream of byte packets, scaled into a box without an image buffer. The format of a file is detected, its decoder object (`vicpic::any`) has the RAM buffer and is shared by all image widgets. All images are decoded by vicpic (`lib/vicpic.h`, no heap, no float), the decoders of the files are **switched off by default** in `vic_cfg.h`, so the widget has no code for them until a format is switched on.  
`widget::progress` is a progress bar with four orientations and delta drawing.  
For instrument style displays there are `widget::gauge` (round arc gauge with colored bands, ticks and a needle).  
`widget::bargauge` (linear band strip with up to two triangle markers and an optional fill bar).  
`widget::label` (text or fixed point numeric readout in a cell, redrawn only when the text changes).  
`widget::marquee` (a line of text which runs through a cell, e.g. on a LED matrix, once or in a loop, every step draws only the changed pixels).  
`widget::textbox` (multi line text with word wrap and line scrolling), `widget::groupbox` (titled frame).  
`widget::led` (round or square indicator), `widget::arc` (ring progress, continuous or segmented, delta drawn) and `widget::spinner`
(rotating ring segment as busy indicator). The needle and the markers are canvas sprites, so a value change
costs only their pixels and the background restores itself.  
`widget::compass` is a heading up compass rose with a fixed pointer.  
`widget::vumeter` is a segmented level meter in four orientations, its colors are an array used as hard zones or as gradient.
`widget::battery` is a battery symbol with a level from 0 to 100 %, a low level color, a charging symbol and an optional level in blocks.  
`widget::signal` is the signal strength as the WiFi fan or the bars of a cell phone, a level from 0 to 100 %, the elements which are not lit in a dark color.  
`widget::chart<>` draws line, area, bar (side by side or stacked) and point series over the point index or as xy plot, with grid, threshold lines, value labels and category labels. It holds its values (no heap), so a pushed sample or a changed value draws only the pixels which change; `push()` scrolls, sweeps like an oscilloscope or appends to an xy trail.  
`widget::svg<>` renders SVG icons out of the flash into a box, tinted with one color or in the colors of the document. The renderer is [SVGIN](https://github.com/mpaland/svgin) (`lib/svg.h`, no heap, no float), configured in `vic_cfg.h` with the **micro profile by default**: the smallest renderer (4 to 5 KB of code) for icons out of filled paths, which
renders icon sets like Bootstrap Icons or Material Icons as they come, see the [svgin readme](https://github.com/mpaland/svgin#icon-or-micro-profile). More sophisticated icons with strokes, basic shapes and transformations need another profile at a bigger code footprint: `SVG_PROFILE_ICON` (20 to 27 KB) or the complete renderer (28 to 38 KB, adds gradients, dashes and `use`).  
Multicolor icons work with the micro profile as long as every path has its own fill color: the weather icons of the demo are [Twemoji](https://github.com/jdecked/twemoji) (Copyright 2019 Twitter, Inc and other contributors, graphics licensed under [CC-BY 4.0](https://creativecommons.org/licenses/by/4.0/)), their circles converted into paths once. The other demo icons are [Bootstrap Icons](https://icons.getbootstrap.com) (MIT).  
`widget::qrcode<>` shows a text as QR code (model 2, versions 1 to 40, all four ECC levels, numeric, alphanumeric and byte mode) with its own encoder (no heap, no float), fitted into its rect with whole pixel modules, a new text of the same version draws only the changed modules.  
   
Input routing is one function: the application calls `widget::base::event({x, y}, widget::event_tap)` from
its touch, mouse or button driver with the position and the event (`event_down`, `event_up`, `event_tap`,
`event_long_tap`). The widget under the position reacts first (the one created last wins when widgets
overlap) and then calls the handler set with `set_event_handler()`.  
The input widgets build on it:
`widget::button` (caption and an optional icon, soft keys with an active state) shows a pressed
look between down and up, `widget::checkbox` and `widget::toggle` (a switch) toggle on a tap, `widget::slider`
takes its value from the tap position and `widget::spinbox` steps its value with its minus and plus cells
(a long tap is ten steps).  
Text entry: `widget::editfield` is a single line edit field (a text and a cursor, with a
mask for PINs),  
`widget::keyboard` an on-screen keyboard with backspace, enter, cancel, cursor keys, shift and numeric, decimal, hex, QWERTY, QWERTZ and symbol layouts, and `widget::editor` glues them together: the keys edit the text at the cursor, enter accepts, cancel or a long enter restores the text.  
`widget::textinput` puts the three into a modal box with a caption, drawn over the screen: `show(caption, text)` asks for a line of text, its `on_close` callback gets whether it was accepted and redraws the screen.  
Menus:  
`widget::list` is a scrollable list with a selection, check / radio marks, values and a scrollbar,  
`widget::menu` puts a menu tree on it which is completely `static const` (submenus, check, radio and value items, OK / Cancel pages which restore their values on cancel).  
`widget::roller` is a vertical value wheel with the selection in the center slot (texts, a numeric range with leading zeros or a source callback, an infinite wheel, faded outer slots), a few of them make a date or time picker.  
`widget::msgbox` is a modal message box centered on the screen and sized by its content: an icon (info, warning, error, question drawn with primitives, or an XPM), a caption, a wrapped text and up to four buttons given as one string (`"Yes\nNo"`). It keeps no background: its `on_close` callback gets the index of the button and redraws the screen.  
  
`demo/demo_input.cpp` is a settings page operated by a simulated touch.  
Displays without a touch are operated by buttons: `widget::base::focus(widget::event_next)` moves the focus from
widget to widget and inside a widget (the keys of the keyboard, the value of a slider or spinbox), ENTER events go to
the focused widget.  
Keyboard, editor, list and menu work with NEXT and ENTER alone, or with a rotary knob (turn =
NEXT / PREV, press = ENTER, long press = cancel / back).  
`demo/demo_focus.cpp` operates a menu on a 128 x 64 monochrome display with a rotary knob, on Windows the mouse wheel and button.  
There are no styles and no theme engine, full featured GUIs belong to a library on top of VIC.  
   
`demo/demo_widget.cpp` shows every widget with its specific features (orientations, border, image formats,
alignment, color escapes, bands, ticks, fill mode, dual markers, anti aliasing, the input widgets operated by
a simulated touch, the level meters and the batteries, SVG icons, a weather station with multicolor icons, QR codes, the on-screen keyboard, a menu, a list, a date / time picker out of rollers, charts, message boxes and marquees) on thirteen pages (130 s recording):  

![](doc/demo_widget.gif)

The tenth page shows the roller widget, a date picker operated by touch and a time picker operated by a knob:

![](doc/demo_widget_page10.png)

The eleventh page shows the chart widget: a sweep with area and alarm threshold, an xy plot, stacked bars with
day labels and a scrolling line:

![](doc/demo_widget_page11.png)

`demo/demo_gauges.cpp` shows the gauge widgets on an aircraft engine page:

![](doc/demo_gauges.gif)

`demo/demo_input.cpp` is a settings page with checkboxes, a switch, a slider, a spinbox, buttons, a compass and
a soft key bar, operated by a simulated touch through `widget::base::event()`:

![](doc/demo_input.gif)

`demo/demo_keyboard.cpp` enters a PIN with the numeric keypad and a name with the German keyboard and its symbols
layout, operated by a simulated touch:

![](doc/demo_keyboard.png)

`demo/demo_slideshow.cpp` is an image slide show with the image widget: JPEG and PNG files come in packets of 256 byte and are
drawn while they come in, in every scale mode, an interlaced PNG with an alpha channel and thumbnails which the decoder renders
directly in 1/4 and 1/8 size. The decoders share a RAM buffer of 8 KB, there is no buffer for the file or the image (25 s recording,
the photos are CC0 / public domain from Wikimedia Commons, see `demo/images/images.h`):

![](doc/demo_slideshow.gif)

`demo/demo_burnin.cpp` shows the burn-in protection head `burnin_guard` with a thermostat on an OLED: the shift over the border, the
dimmed stage with a screen saver, and the wear maps of two displays without and with the guard (fast motion):

![](doc/demo_burnin.gif)

### layout
The layout engine (`layout.h`) lets one screen design run on every display, from 172 x 172 to 800 x 480 pixels.
A screen is described once, as an outline of boxes and parts, with all sizes in units of 0.2 mm. The rules:
- the head states the pixels per inch of its panel (its last template parameter `Density`), the engine turns units into pixels
- every part has a minimum size
- a part marked `optional(n)` comes only if there is room, in the order of the numbers
- spare room goes to the parts marked `grow()`
- on a screen which is too tight, the parts with a `least()` size shrink, and a design which still does not fit stops the build

```cpp
constexpr vic::layout::design<16> player_design(std::int16_t width, std::int16_t height, std::uint16_t density)
{
  vic::layout::design<16> ui(width, height, density);
  ui.margin(4);
  ui.gap(4);
  ui.auto_row().grow();                          // a row on a landscape screen, a column on a portrait one
    ui.add(COVER, 60, 60).optional(2).grow();    // comes second, if there is room
    ui.column().grow(2);
      ui.add(TITLE,  80, 16);                    // required
      ui.add(ARTIST, 80, 13).optional(1);        // comes first, if there is room
    ui.end();
  ui.end();
  ui.add(SEEK, 80, 12);                          // required
  ui.apply();
  return ui;
}

static constexpr vic::layout::design<16> page = player_design(lcd_type::width, lcd_type::height, lcd_type::density);
static_assert(page.fits(), "the required parts do not fit this screen");

vic::layout::place(page, TITLE, title);          // places the widget if its part is shown, hides it if not
```

With C++14 the compiler works the layout out: `page` is a constant and no engine code gets into the program. Every
widget has `place(rect)` and `show(bool)`, `vic::font::sized` scales a vector font with the density, and a
`vic::layout::view` scales a drawing of the application into its box. `demo/demo_layout.cpp` shows a weather page and
a player page on the screens of nine boards:

![](doc/demo_layout.png)

See the [layout page](https://mpaland.github.io/vic/reference/layout/) of the documentation.


## Anti aliasing
Anti aliasing is switched on per drawing context with `dc.anti_aliasing_enable(true)` (and off again with `false`).
It is off by default and the normal rendering is not affected by it at all.

The principle is *pixel coverage*: every pixel which is only partly covered by the primitive gets the pen color with
an alpha channel of `pen alpha * coverage / 255`. This alpha pixel takes the normal alpha path of vic, so the output
shader blends it with the pixel the head reads back, and a canvas sprite blends it into its pattern. No floating point
math is used anywhere.

- **Lines** (and therefore polylines and triangle outlines) use the Xiaolin Wu algorithm: for every step along the major
  axis the two nearest pixels are drawn, their coverages always sum up to 255. The end points are drawn exactly, axis
  aligned lines are drawn as plain lines.
- **Circles, discs, disc sectors, sectors and solid triangles** test their edge pixels against the exact shape with a
  4 x 4 sub pixel grid, so an edge pixel has 17 coverage levels. The exact shapes are: a disc is a circle with radius
  `r + 0.5`, a circle outline is the one pixel wide ring from `r - 0.5` to `r + 0.5`, a sector is the ring from
  `inner - 0.5` to `outer + 0.5` (its outer edge is the edge of a disc with the outer radius, so an anti aliased pie
  equals a disc and a ring sits exactly on a disc with radius `inner - 1`), it keeps its half open angle interval
  `[start, end)`, and a triangle covers everything on or inside its edges. The result has the same visual size as the
  non anti aliased primitive. Fully covered pixels are drawn as solid horizontal runs, so the interior is
  still rendered with the native line functions of the head and only the edge pixels are single alpha pixels.
- **Wide lines** (pen width > 1) are sampled like the filled primitives against the rectangle of their stroke, their
  round joints against a disc, wide circles are ring sectors.
- Rounded boxes and rectangles get anti aliased corners, their straight parts stay as they are.
- Not affected: pixels, axis aligned lines, boxes, plain rectangles and text. Fonts bring their own anti aliasing with
  2, 4 or 8 bit per pixel glyphs, the text renderer maps the pixel intensity to the alpha channel in the same way.

Costs: the edge pixels cost CPU time (16 shape tests per edge pixel, 9 per interior pixel inside the bounding box) and
every edge pixel needs the background pixel for the alpha blending. On a write only serial display (no `pixel_get`
support) the output shader can't blend, so use anti aliasing there with the `framebuffer` head, with a head that keeps
its own framebuffer (like the SSD1306 head) or on canvas sprites which keep their own pixels anyway. Coordinates have to
stay within +/- 4000 pixels for the 32 bit sub pixel math.

```c++
vic::dc _dc(_head);
_dc.anti_aliasing_enable();                   // from now on edges are smooth
_dc.set_color(vic::color::white);
_dc.line({ 10, 10 }, { 100, 40 });            // Wu line
_dc.disc({ 60, 60 }, 25U);                    // disc with coverage sampled edge
_dc.sector({ 60, 60 }, 10U, 25U, 30U, 150U);  // ring piece, radial and angular edges are smooth
_dc.anti_aliasing_enable(false);              // back to plain pixels
```

`demo/demo_aa.cpp` renders the same scene twice, left without and right with anti aliasing, with a 3x magnifier
of the moving clock hand (30 s recording of the demo):

![](doc/demo_aa.gif)


## Usage
Using VIC is really easy and fun. Add the `src` folder to your include path (or link the `vic::vic` CMake interface
target) and provide the I/O functions declared in `io.h` for your platform (SPI/I²C/UART/memory access, delay).
In a single head design (just one display in the system) you create your head first by instancing the according driver.
E.g. on a Windows (emulation/test) platform this would be:
```c++
#include "head/Windows.h"

// Create a screen of 240 * 120 pixel with a viewport of the same size (240 * 120)
// The viewport has an offset of 0,0 and the window is placed at 100,100 on the windows desktop
// For development convinience a horizontal and vertical zoom factor of 4 is selected
vic::head::windows<240, 120, 240, 120> _head(0U, 0U, 100U, 100U, 4U, 4U);
_head.init();  // explicit head init
```
On Linux the `x11` head takes the same parameters, it only needs Xlib (link with `-lX11`):
```c++
#include "head/X11.h"

vic::head::x11<240, 120, 240, 120> _head(0U, 0U, 100U, 100U, 4U, 4U);
_head.init();
```
The `sdl` head takes the same parameters on Windows, Linux and macOS, it needs SDL3 (CMake: `SDL3::SDL3`):
```c++
#include "head/SDL.h"

vic::head::sdl<240, 120, 240, 120> _head(0U, 0U, 100U, 100U, 4U, 4U);
_head.init();
```

Drawing is done with a drawing context (`dc`) and text is written with a text context (`tc`) on the head:
```c++
#include "dc.h"
#include "tc.h"
#include "font/Arial_num_16x24_AA4.h"

vic::dc _dc(_head);
_dc.set_color(vic::color::blue);          // select blue drawing color
_dc.line({ 10, 10 }, { 40, 40 });         // draw a line from 10,10 to 40,40
_dc.box({ 50, 10, 90, 30 }, 4U);          // filled box with rounded corners, right/bottom exclusive
_dc.disc({ 120, 60 }, 20U);               // filled circle

// write some text
vic::tc _tc(_dc);
vic::font::Arial_num_16x24_aa4 _font;
_tc.set_font(_font);
_tc.set_color(vic::color::yellow);
_tc.out({ 10, 50 }, (const std::uint8_t*)"12,34.56-7890");
```

If you need multiple displays in your design, we are talking about a "multiple heads" scenario. All heads are independent.
Let's create two independent heads with their own drawing contexts:
```c++
vic::head::windows<240, 120, 240, 120> _head0(0U, 0U, 0U,   0U, 2U, 2U);
vic::head::windows<240, 120, 240, 120> _head1(0U, 0U, 0U, 200U, 2U, 2U);
_head0.init();  // explicit head 0 init
_head1.init();  // explicit head 1 init

vic::dc _dc0(_head0);
vic::dc _dc1(_head1);
_dc0.set_color(vic::color::blue);
_dc0.line({ 10, 10 }, { 40, 40 });
_dc1.set_color(vic::color::red);           // eg. for system debug, status etc.
_dc1.box({ 100, 100, 120, 120 });
```

Or you can combine multiple single displays to one big screen. It's a common way to create big screens out of single modules.
This is done by using the `multihead` driver.
```c++
#include "head/MAX7219.h"
#include "head/multihead.h"

// Create 3 MAX7219 heads of 8 * 8 pixels on the SPI device handles spi1, spi2 and spi3
vic::head::MAX7219<8U, 8U> _head0(spi1);
vic::head::MAX7219<8U, 8U> _head1(spi2);
vic::head::MAX7219<8U, 8U> _head2(spi3);
// Create the multihead out of the three heads with offsets of 0, 8 and 16 pixels
// So the multihead has a screen resolution of 24 * 8 pixels
vic::head::multihead<24U, 8U, 3U> _multihead = { { _head0, { 0, 0 } }, { _head1, { 8, 0 } }, { _head2, { 16, 0 } } };

// Now, use the multihead like a normal head
vic::dc _dc(_multihead);
_dc.line({ 0, 0 }, { 23, 7 });
```

Shaders are registered at a drawing context and transform every pixel on its way to the head:
```c++
#include "shader/base.h"
#include "shader/gradient.h"

vic::shader::clipping _clip({ 0, 0, 100, 50 });          // draw only inside this rect
vic::shader::gradient<2U> _gradient = { { { 10, 25 }, vic::color::red },   // color points, the pixel color is
                                        { { 90, 25 }, vic::color::blue } }; // interpolated by distance
_dc.shader_register(&_clip);
_dc.shader_register(&_gradient);
_dc.disc({ 50, 25 }, 40U);                               // clipped and gradient filled
_dc.shader_remove(&_gradient);
```


### Settings of the application
The compile time options (image decoders, SVG profile, vector font chars, buffer sizes) have their defaults in `vic_cfg.h`.
An application changes them in a file `vic_config.h` of its own with only what differs from the defaults. Define
`VIC_INCLUDE_CONFIG_H` globally (e.g. `gcc -DVIC_INCLUDE_CONFIG_H`) and have the file on the include path:
```C++
// vic_config.h
#undef  VICPIC_DISABLE_SUPPORT_PNG   // the decoder of PNG files on
#undef  SVG_PROFILE_MICRO            // the bigger SVG renderer
#define SVG_PROFILE_ICON
```
All options are in the [configuration reference](https://mpaland.github.io/vic/reference/config/).

## Command reference
A compact overview of the public API. All coordinates are `vertex_type { x, y }` (int16), rects are
`rect_type { left, top, right, bottom }` with exclusive right/bottom, colors are `color::value_type` (ARGB8888).
Angles of `circle()` / `sector()` are degree, 0° at 3 o'clock, counter clockwise, half open `[start, end)`.

### Drawing context `vic::dc` (`dc.h`, derived from `gpr`)
```cpp
dc(drv& head);                                            // drawing context on a head (or a sprite canvas)

// state
void set_color(color::value_type color);                  // pen color
color::value_type get_color() const;
void set_pen_width(std::uint16_t width);                  // line, polyline, triangle, rectangle, circle; default 1
std::uint16_t get_pen_width() const;
void set_bg_color(color::value_type bg);                  // blend background for write-only heads
void anti_aliasing_enable(bool enable = true);
void alpha_blending_enable(bool enable = true);

// pixels and lines
void pixel_set(vertex_type v);                            // without present()
void pixel_set(vertex_type v, color::value_type c);
color::value_type pixel_get(vertex_type v);
void plot(vertex_type v);                                 // pixel_set() + present()
void line(vertex_type v0, vertex_type v1);                // both end points included, Wu with AA
void line_horz(vertex_type v0, vertex_type v1);
void line_vert(vertex_type v0, vertex_type v1);
void polyline(const vertex_type* vertices, std::size_t count);

// shapes
void box(const rect_type& rect);                          // filled rectangle
void box(const rect_type& rect, std::uint16_t border_radius);
void box(vertex_type v0, vertex_type v1);
void rectangle(const rect_type& rect);                    // outline
void rectangle(const rect_type& rect, std::uint16_t border_radius);
void triangle(vertex_type v0, vertex_type v1, vertex_type v2);
void triangle_solid(vertex_type v0, vertex_type v1, vertex_type v2);
void circle(vertex_type center, std::uint16_t radius, std::uint16_t start_angle = 0, std::uint16_t end_angle = 360);
void disc(vertex_type center, std::uint16_t radius);
void disc_sector(vertex_type center, std::uint16_t radius, std::uint8_t quadrant);   // 0 TR, 1 TL, 2 BL, 3 BR
void sector(vertex_type center, std::uint16_t inner_radius, std::uint16_t outer_radius,
            std::uint16_t start_angle, std::uint16_t end_angle);                     // pie or ring segment
void fill(vertex_type start, color::value_type color, bool use_color_as_bounding = true);   // flood fill

// screen
void cls(color::value_type bg_color = color::none);
void move(const rect_type& source, vertex_type destination);
void blit(const rect_type& rect, const color::value_type* pixels, std::size_t stride);
void present();                                           // transfer to the display
void present_lock(bool lock = true);                      // nested, the last unlock calls present()
std::uint16_t screen_width() const;
std::uint16_t screen_height() const;

// shader pipe
void shader_register(shader::base* shader);               // inserted at the front of the pipe
bool shader_remove(const shader::base* shader);
void shader_init();                                       // remove all shaders
bool shader_is_active() const;
```

### Text context `vic::tc` (`tc.h`, derived from `txr`)
```cpp
tc(dc& _dc);                                              // text on a graphic head through a dc
tc(drv& head);                                            // text on an alpha numeric head
void set_font(const font::font_type& font, std::uint8_t size = 0U);  // size: vector fonts only
void set_color(color::value_type color);
void set_pos(vertex_type pos);                            // pixel (graphic) or character cell (alpha)
void set_inverse(bool inverse = true);
std::uint16_t out(const std::uint8_t* utf8);              // \n, \r and \aRRGGBB color escapes, returns the chars
std::uint16_t out(vertex_type pos, const std::uint8_t* utf8);
void out(std::uint16_t ch);                               // one character
std::uint16_t get_extend(rect_type& rect, const std::uint8_t* utf8) const;   // size of a line without rendering
std::uint8_t char_width() const;
std::uint8_t char_height() const;
void cls(color::value_type bg_color = color::none);
void clear_eol(); void clear_sol(); void clear_line();    // alpha numeric heads
void present(); void present_lock(bool lock = true);
```

### Driver base `vic::drv` (`drv.h`, every head)
```cpp
void init();  void shutdown();
const char* version() const;
bool is_graphic() const;
std::uint16_t screen_width() const;  std::uint16_t screen_height() const;
std::uint16_t screen_density() const;                    // pixels per inch, the template parameter Density of a head
std::uint16_t viewport_width() const;  std::uint16_t viewport_height() const;
void viewport_set(vertex_type v);  vertex_type viewport_get() const;
bool screen_is_inside(vertex_type v) const;  bool viewport_is_inside(vertex_type v) const;
void display_enable(bool enable = true);
void display_brightness(std::uint8_t level);
void display_contrast(std::uint8_t level);
bool set_offset(vertex_type position);                       // screen offset (hardware scrolling), false if not supported
std::size_t framebuffer_get_count() const;
bool framebuffer_set_access(std::size_t plane);
bool framebuffer_set_display(std::size_t plane, std::uint8_t alpha = 0);
```

### Sprites `vic::sprite` (`sprite.h`)
```cpp
canvas<Pixel, Frames>(drv& head, std::int16_t z_index = 0);   // dynamic sprite, drawn with the dc functions
sheet<Width, Height>(drv& head, const sheet_info_type* sheet, std::int16_t z_index = 0);   // frames from a sprite sheet
canvas_sheet<Pixel>(drv& head, const sheet_info_type* sheet, std::int16_t z_index = 0);   // sheet frames, rotatable
canvas_sheet_xy<Width, Height, Rotate = true>(drv& head, const sheet_info_type* sheet, std::int16_t z_index = 0);   // like canvas_sheet with array buffers, about half of the RAM, less without rotation

void render(vertex_type position, std::uint16_t frame = 0);   // move / show
void hide();                                              // hide the sprite, restore the background
vertex_type get_position() const;
std::int16_t get_z_index() const;
void set_rotation(std::int16_t angle, vertex_type center = { 0, 0 });   // canvas, degree, clockwise
void select_frame(std::uint16_t frame);                   // canvas: edit frame
void cls();                                               // canvas: clear the edit frame
std::uint16_t frame_count() const;  std::uint16_t pixel_count() const;
void set_collision_handler(collision_handler_type handler, void* arg = nullptr);
base* get_collision() const;
```

### Shaders `vic::shader` (`shader/*.h`)
| Shader | Function |
|---|---|
| `clipping(rect, inside = true)` | clip to or out of a rect |
| `zoom(x_level, y_level)` | integer zoom |
| `offset(vertex)` | move everything by an offset |
| `flip()` | mirror horizontally / vertically around an axis |
| `rotate(center, angle)` | rotation in degree |
| `tint(color, weight)` | tint every pixel |
| `alpha_blend()` | blend with the background |
| `brush()` | pen shapes (solid, dash, dot, dashdot) of 1 to 4 pixel |
| `gradient<N>`, `gradient_horizontal<N>`, `gradient_vertical<N>`, `gradient_solid<N>` | color gradients from N points |

### Widgets `vic::widget` (`widget/*.h`)
Every widget takes the head and a `config_type` struct, `init()` draws it.
| Widget | Main functions |
|---|---|
| `progress` | `set_pos()`, `set_range()`, `set_step()`, `step_it()`, `set_color()` |
| `image` | `image(head, decoder)`, `render_raw(origin, w, h, format, data)`, `render_xpm(origin, xpm)`, `render_image(box, data, len, scale)`, `render_stream(box, scale)`, `write(data, len)` |
| `label` | `set_text()`, `set_value(value, decimals, suffix)`, `set_color()` |
| `marquee` | `step()`, `set_text()`, `start()`, `set_step()`, `set_loop()`, `set_pos()`, `set_color()` |
| `textbox` | `set_text()`, `scroll()`, `set_first_line()`, `get_line_count()` |
| `groupbox` | `set_title()` |
| `led` | `set_state()`, `toggle()`, `set_color()` |
| `gauge<>` | `set_value()`, `set_range()`, `anti_aliasing_enable()` |
| `bargauge<>` | `set_value(marker, value)`, `set_range()` |
| `arc` | `set_value()`, `set_range()`, `set_color()`, `anti_aliasing_enable()` |
| `spinner` | `step()`, `set_pos()`, `anti_aliasing_enable()` |
| `compass` | `set_heading()`, `anti_aliasing_enable()` |
| `vumeter` | `set_value()`, `set_range()` |
| `battery` | `set_level()`, `set_color()`, `set_charging()` |
| `signal` | `set_level()`, `set_color()`, `anti_aliasing_enable()` |
| `chart<>` | `push()`, `set_value()`, `set_values()`, `clear()`, `set_range()`, `anti_aliasing_enable()` |
| `svg<>` | `set_document()`, `set_color()` (tint), `result()` |
| `qrcode<>` | `set_text()`, `get_version()`, `get_size()`, `get_module()` |
| `button` | pressed look on down / up, optional XPM icon, `set_caption()`, `set_active()` |
| `canvas` | area the application draws itself: `set_draw_handler()`, `view()` scales the drawing into it |
| `checkbox` | `set_checked()`, `toggle()`, toggles on tap |
| `toggle` (switch) | `set_state()`, `toggle_state()`, toggles on tap |
| `slider` | `set_value()`, `set_range()`, value follows the tap / down position |
| `spinbox` | `set_value()`, `set_range()`, `set_step()`, tap / long tap on the minus and plus cells |
| `editfield` | `insert()`, `erase()`, `set_text()`, `get_text()`, `clear()`, `set_cursor()`, `cursor_at()`, `show_cursor()` |
| `keyboard` | `get_key()`, `set_layout()`, `set_shift()`, `keep_focus()`, `layout_numeric()` / `_decimal()` / `_hex()` / `_qwerty()` / `_qwertz()` / `_symbols()` |
| `editor` | `set_field()`, `accept()`, `cancel()`, `get_key()`, handler: `event_tap` accepted, `event_long_tap` cancelled |
| `list` | `set_source()`, `set_rows()`, `set_selected()`, `refresh()`, `set_edit()`, `row_at()` |
| `menu` | `set_root()`, `get_node()`, `get_item()`, `back()`, `refresh()`, `event_enable()` |
| `roller` | `set_options()`, `set_range()`, `set_source()`, `set_selected()`, `set_value()`, `refresh()` |
| `msgbox` | `show(caption, text, icon, buttons, default_button)`, `close()`, `set_on_close()`, `get_result()`, `get_button_rect()` |
| `textinput` | `show(caption, text)`, `close(accept)`, `set_on_close()`, `get_text()`, `is_accepted()`, `show_cursor()` |

Input routing:
```cpp
widget::base::event(vertex_type pos, widget::event_type ev);   // event_down, event_up, event_tap, event_long_tap
void set_event_handler(event_handler_type handler, void* arg = nullptr);   // per widget callback
void event_enable(bool enable = true);                    // exclude a widget from the routing
widget::base* find(vertex_type pos);                      // hit test
```

Place and visibility, of every widget:
```cpp
void place(const rect_type& rect);                        // give the widget its box, init() draws it there
void show(bool on = true);  bool visible() const;         // a hidden widget draws nothing and gets no event
```

### Layout `vic::layout` (`layout.h`)
```cpp
design<N>(std::int16_t width, std::int16_t height, std::uint16_t density = 127);   // N: parts and boxes at most
design<N>(const rect_type& area, std::uint16_t density = 127);                     // a part of the screen
void  margin(std::int16_t units);  void gap(std::int16_t units);                   // one unit is 0.2 mm
part& add(std::uint8_t id, std::int16_t min_w, std::int16_t min_h);                // a part, minimum size in units
part& space();                                                                     // empty room
part& row();  part& column();  part& auto_row();  part& auto_column();             // boxes, up to end()
part& pick();                                                                      // shows the first child which fits
part& grid(std::uint8_t id, std::int16_t tile_w, std::int16_t tile_h, std::uint8_t columns = 1, std::uint8_t rows = 1);
void  end();  void apply();
// settings of a part, chained: ui.add(COVER, 60, 60).optional(2).grow();
part& optional(std::uint8_t number);  part& grow(std::uint8_t share = 1);  part& when(bool condition);
part& least(std::int16_t w, std::int16_t h);  part& most(std::int16_t w, std::int16_t h);
part& pixels();  part& pad(std::uint8_t units);
// the result, after apply()
bool  fits() const;  std::int16_t need_width() const;  std::int16_t need_height() const;
bool  shown(std::uint8_t id) const;  rect_type rect(std::uint8_t id) const;        // in pixels
std::int16_t px(std::int16_t units) const;                                         // units to pixels
view  view(std::uint8_t id, std::int16_t design_w, std::int16_t design_h) const;   // a drawing which scales
std::uint16_t tiles(std::uint8_t id) const;  std::uint16_t columns(std::uint8_t id) const;  std::uint16_t rows(std::uint8_t id) const;
rect_type tile(std::uint8_t id, std::uint16_t index) const;
// view: the coordinates of a drawing as pixels
std::int16_t x(std::int16_t v) const;  std::int16_t y(std::int16_t v) const;  std::int16_t len(std::int16_t v) const;
// free functions
vic::layout::place(page, id, widget);                     // bind a widget to a part
vic::layout::density(width, height, diagonal);            // pixels per inch, diagonal in 1/100 inch
vic::layout::outline(page, dc);                           // debug aid: the edges of all shown parts
```

### Image decoders `vicpic` (`lib/vicpic.h`)
Stand alone single header library, it needs no other VIC header. The image widget draws with it.
| Function | Description |
|---|---|
| `vicpic::jpeg`, `png`, `bmp`, `gif`, `ico`, `xpm` `(output, ram, ram_size)` | decoder of a format with its output and its RAM buffer |
| `vicpic::any(ram, ram_size)`, `begin(output, box, scale = fit)`, `format()` | decoder of all formats which detects the format of a file, the output is given with the image, so the object can be shared |
| `vicpic::raw(output)`, `set(width, height, format, color)` | pixels without a header: `L1`, `RGB332`, `RGB555`, `RGB565`, `RGB888`, `ARGB8888` |
| `begin(box, scale = fit)` | start an image, it is rendered into the box |
| `write(data, len)` | decode a packet of any size, returns `need_data` until the image is `complete` |
| `result()`, `info()`, `ram_needed()` | state of the decoding, size / depth / alpha of the image, bytes taken of the RAM buffer |
| `detect(data, len)` | format of a file by its first bytes |
| `output::pixel(x, y, color)`, `box(rect, color)`, `done(result)` | drawing interface, only `pixel()` has to be implemented |
| scale modes | `original`, `fit`, `fit_width`, `fit_height`, `stretch` |
| `VICPIC_DISABLE_SUPPORT_SMOOTH` | without it an image which is scaled down is averaged and one which is scaled up is mixed out of its neighbors, instead of taking the nearest neighbor, with 4 byte of the RAM buffer per pixel of the target width (switched off in `vic_cfg.h` by default) |
| results | `complete`, `need_data`, `unsupported`, `corrupt`, `limit_ram` |

### Colors and helpers (`color.h`, `util.h`)
```cpp
color::argb(r, g, b, a = 255);  color::hsv(hue, saturation, value, alpha = 255);
color::get_red() / get_green() / get_blue() / get_alpha();  color::set_alpha(color, alpha);
color::mix(fg, bg, lum);  color::dim(color, lum);  color::alpha_blend(front, back);
color::black, white, gray, gray01 .. gray15, red, green, blue, yellow, cyan, magenta, orange, ..., none
util::sin(degree);  util::cos(degree);                    // * 16384, integer
util::vertex_rotate(point, center, degree);               // clockwise on screen
util::isqrt(value);  util::distance_squared(v0, v1);  util::abs(value);  util::min2() / max2()
```

## Building and testing
VIC itself is header only and needs no build. The repository contains a CMake project which builds the unit tests
(`test/`) and, on Windows, Linux (X11) and with SDL3 on any platform, the demos (`demo/`): a clock (`demo_clock.cpp`), a sprite demo
(`demo_sprite.cpp` with sprite sheets, rotation and anti aliasing), the anti aliasing comparison (`demo_aa.cpp`), a font demo (`demo_font.cpp`, cycles
through all fonts with a pangram, digits and Latin-1 samples), the vector font demo (`demo_vecfont.cpp`, all sizes and a zooming word), the widget demo (`demo_widget.cpp`, every widget
with its features), the gauge demo (`demo_gauges.cpp`, an aircraft engine page), the input demo
(`demo_input.cpp`, a settings page operated by a simulated touch), the keyboard demo (`demo_keyboard.cpp`, text
entry with the on-screen keyboards), the focus demo (`demo_focus.cpp`, a menu on a 128 x 64 monochrome display
operated by a rotary knob), the fill demo (`demo_fill.cpp`, the flood fill
in slow motion on a RGB565 framebuffer), the slide show demo (`demo_slideshow.cpp`, JPEG and PNG files decoded out of a byte stream),
the layout demo (`demo_layout.cpp`, one screen design on nine boards) and the burn-in protection demo (`demo_burnin.cpp`, a thermostat on an OLED with the `burnin_guard` head).

`demo/heads/` holds one small portable program per head (`vic_head_<name>`): it instantiates the head for a common
module with the orientation the module needs, draws a test scene and runs with the tracing io layer
`demo/heads/io_trace.cpp`, which has no hardware behind it and dumps the command / data stream to stdout. Copy a
head demo and replace the four `vic::io` functions with your bus code to bring up a display.

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```
On Windows just run `build.cmd [Debug|Release]` from a normal shell, it locates Visual Studio and does the above.
On Linux the demos need the Xlib headers (`sudo apt install libx11-dev`) and `-DVIC_BUILD_DEMOS=ON`.
`-DVIC_DEMO_SDL=ON` builds the demos with the `sdl` head instead, on Windows, Linux and macOS (SDL3, e.g.
`sudo apt install libsdl3-dev`, `brew install sdl3` or the `SDL3-devel-<version>-VC.zip` release with
`CMAKE_PREFIX_PATH` set to its `cmake` folder).
The tests are compiled with `/W4 /WX /permissive-` (MSVC) resp. `-Wall -Wextra -Wpedantic -Wshadow -Werror` in strict
C++11 mode (GCC, Clang); `-DVIC_TEST_ASAN=ON` builds them with address and undefined behaviour sanitizers.
`-DVIC_LVGL_DIR=<path>/lvgl` (an LVGL 9 checkout) builds the test of the LVGL adapter `gui/lvgl.h` too (`vic_tests_lvgl`),
VIC itself never needs LVGL.
The test framework (`test/vic_test.h`) is self contained, the tests render on the `memory` head and compare the result
with ASCII art rasters, so new primitives and heads are easy to test.

### Using VIC in your project
VIC is header only, so the `src` folder on the include path is all it needs. With CMake there are three ways to get
the `vic::vic` interface target:
```cmake
# installed package: cmake --install build --prefix <prefix>, then
find_package(vic CONFIG REQUIRED)

# or fetched at configure time
include(FetchContent)
FetchContent_Declare(vic GIT_REPOSITORY https://github.com/mpaland/vic.git GIT_TAG v3.0.0)   # x-release-please-version
FetchContent_MakeAvailable(vic)

# or as a sub folder / git submodule
add_subdirectory(vic)

target_link_libraries(my_app PRIVATE vic::vic)
```
Tests, demos and install rules are only generated if VIC is the top level project (`-DVIC_INSTALL=ON` forces the
install rules). With PlatformIO add the repository to the `lib_deps` of your `platformio.ini` (`library.json` is the
manifest):
```ini
lib_deps = https://github.com/mpaland/vic.git
```


## Projects Using VIC
- [turnkeyboard](https://github.com/turnkeyboard/turnkeyboard) uses VIC as universal display library.
(Just create a PR to get your project listed here)


## Contributing
1. Give this project a :star:
2. Create an issue and describe your idea
3. [Fork it](https://github.com/mpaland/vic/fork)
4. Create your feature branch (`git checkout -b my-new-feature`)
5. Commit your changes (`git commit -am 'Add some feature'`)
6. Publish the branch (`git push origin my-new-feature`)
7. Create a new pull request
8. Profit! :heavy_check_mark:

The project website ([mpaland.github.io/vic](https://mpaland.github.io/vic/)) is built from `site/` with Astro Starlight
(`cd site && npm install && npm run dev`) and deployed by `.github/workflows/pages.yml`.  
The command and head reference pages are hand written: before every release they are compared with this readme and the headers and updated.  
`tools/check_docs.py` checks that every head and widget has a page.


## License
VIC is written under the MIT licence.
