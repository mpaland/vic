---
title: Comparison
description: vic compared to LVGL, emWin, LovyanGFX, TFT_eSPI, Adafruit GFX and U8g2.
sidebar:
  order: 4
tableOfContents: false
---

How vic compares to other popular embedded display libraries:

| | vic | LVGL | emWin | LovyanGFX | TFT_eSPI | Adafruit GFX | U8g2 |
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
| [Multihead](/vic/heads/multihead/) (several displays as one screen) | ✅ | manual, in the flush callback | ✅ (GUIDRV_Dist, same color format) | ❌ | ❌ | ❌ | ❌ |
| Color depth | 1 bit up to ARGB8888 | 1 bit up to ARGB8888 | 1 bit up to ARGB8888 | 1 bit up to ARGB8888 | RGB565 | 1, 8 and 16 bit | 1 bit |
| Alpha blending | ✅ | ✅ | ✅ | ✅ | ✅ | ❌ | - |
| [Burn-in protection](/vic/heads/burnin-guard/) for OLEDs | ✅ (shift, dimming in stages, wear map) | ❌ | ❌ | ❌ | ❌ | ❌ | ❌ |
| Character LCDs, VFDs, seven segment displays supported | ✅ | ❌ | ❌ | ❌ | ❌ | ❌ | ❌ |
| [Anti aliased](/vic/design/anti-aliasing/) primitives | ✅ | ✅ | ✅ (PRO or add-on) | ✅ | ✅ | ❌ | - |
| Arcs and sectors | ✅ | ✅ | ✅ | ✅ | ✅ | ❌ | arcs |
| Gradients | ✅ | ✅ | ✅ | ✅ | ✅ | ❌ | - |
| [Shader pipe](/vic/reference/shader/) (clipping, brush, zoom, free rotation) | ✅ | layers and transforms | clip rect, memory devices with rotation, zoom and blur | clip rect, affine image transforms | viewport, sprite rotation | ❌ | clip window |
| [Sprites](/vic/reference/sprite/) | engine with rotation, zoom, z-order, collision detection, background restore | ❌ (animated images) | legacy: animated bitmaps with z-order and background restore | off screen buffers with rotation and zoom | off screen buffers with rotation | off screen canvases | ❌ |
| Anti aliased fonts | ✅ | ✅ | ✅ | ✅ | ✅ | ❌ | - |
| Scalable [vector fonts](/vic/reference/fonts/) | ✅ | optional (Tiny TTF, FreeType) | ✅ (own vector format, TTF via FreeType) | ❌ | ❌ | ❌ | ❌ |
| [SVG](/vic/reference/widgets/svg/) rendering | ✅ (SVG Tiny subset, no heap, no float) | optional (ThorVG) | optional (ThorVG, NanoVG, OpenVG, VGLite or NemaVG) | ❌ | ❌ | ❌ | ❌ |
| [Image files](/vic/reference/vicpic/) | ✅ JPEG, PNG, BMP, GIF, ICO and XPM out of a byte stream, scaled into a box, no heap, no image buffer (JPEG in 3.8 KB RAM) | optional: BMP, JPEG (TJpgDec, libjpeg-turbo), PNG (LodePNG, libpng), GIF, WebP | BMP, JPEG, GIF, PNG (with a PNG library), out of the memory or by a read callback | BMP, JPEG, PNG, QOI | ❌ (separate libraries like TJpg_Decoder and PNGdec) | ❌ (BMP with the Adafruit ImageReader library) | ❌ (XBM arrays) |
| UTF-8 | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ (custom fonts) | ✅ |
| [Widgets](/vic/reference/widgets/) | 32 (charts, gauges, sliders, buttons, keyboard, menu, message box ...) | 30+ with layouts, styles, themes | 31 with dialogs and skinning | one button | one button | one button | menus and dialogs |
| Input | touch event routing, focus with NEXT / ENTER or a rotary knob | touch, keypad, encoder | touch, multi-touch, mouse, joystick, keyboard focus | touch drivers | touch driver (XPT2046) | ❌ | buttons, encoder |
| PC simulator | Windows, X11, SDL | SDL, X11, Wayland, Windows | Windows, web browser (emWin4Web) | SDL, OpenCV, Linux framebuffer | ❌ | ❌ | SDL |
| Unit tests on every commit | ✅ | ✅ | not public | build checks | ❌ | one host test | build tests |

Status December 2026: LVGL 9.6, emWin 7.2.1, LovyanGFX 1.3, TFT_eSPI 2.5.43, Adafruit GFX 2.0, U8g2 2.37

vic is a rendering and display driver layer, not a GUI framework: see
[What vic is not](/vic/getting-started/introduction/#what-vic-is-not).
