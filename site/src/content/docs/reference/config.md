---
title: Configuration
description: The global compile time options of vic, set by the application in vic_config.h.
sidebar:
  order: 9
---

The global options of vic are plain preprocessor defines in `src/vic_cfg.h`. They size stack buffers, select
font data and switch the image decoders at compile time, there is no runtime configuration and no heap.

## Settings of the application

`vic_cfg.h` has the defaults. An application changes them in a file `vic_config.h` of its own with only what differs from
the defaults, `vic_cfg.h` in the copy of vic stays as it is. Define `VIC_INCLUDE_CONFIG_H` globally (e.g.
`gcc -DVIC_INCLUDE_CONFIG_H`), then `vic_cfg.h` includes the file at its end:

```cpp
// vic_config.h, in a folder on the include path of the application
#undef  VIC_FONT_VECTOR_ASCII_ONLY
#define VIC_FONT_VECTOR_ASCII_ONLY  1     // vector fonts with ASCII chars only, less than half the flash

#undef  VICPIC_DISABLE_SUPPORT_PNG        // the decoder of PNG files on

#undef  SVG_PROFILE_MICRO                 // the bigger SVG renderer
#define SVG_PROFILE_ICON
```

- All source files of a program need the same settings, so the define and the include path are set for all of them.
- Without `VIC_INCLUDE_CONFIG_H` the defaults are taken.
- The options themselves are not guarded with `#ifndef`, so defining them on the compiler command line leads to a
  redefinition.
- `lib/vicpic.h` and `lib/svg.h` can be used without vic, they don't include `vic_cfg.h` themselves.

## Options

| Option | Default | Used by | Meaning |
|---|---|---|---|
| `VIC_GPR_FILL_STACK_SIZE` | `64` | [`dc::fill()`](/vic/reference/dc/#fill) | Size in byte of the segment stack of the flood fill. The stack is allocated on the CPU stack for the runtime of `fill()`, one segment takes 8 byte, so the default holds 8 segments. If the fill of complex regions is incomplete, increase this value. |
| `VIC_TXR_VECTOR_MAX_WIDTH` | `128` | [`tc`](/vic/reference/tc/) with a vector font | Maximum width in pixel of a rendered vector font glyph, wider glyphs are clipped. The text renderer allocates a row buffer of `(VIC_TXR_VECTOR_MAX_WIDTH + 1) * 2` byte on the CPU stack. |
| `VIC_FONT_VECTOR_ASCII_ONLY` | `0` | [Vector fonts](/vic/reference/fonts/#vector-fonts) `src/font/*_vec.h` | `1` keeps only the ASCII chars (`0x20` - `0x7E`) of the vector fonts, without the chars beyond ASCII (Latin-1: umlauts, accents, symbols). That is less than half of the font data, e.g. 11 KB instead of 27 KB for `Montserrat_vec`. |

## Image decoders

The [`image`](/vic/reference/widgets/image/) widget renders all images by the decoders of [vicpic](/vic/reference/vicpic/)
(`lib/vicpic.h`). The decoders of the arrays of a program, raw pixels and XPM, are switched on: the icons of
`button` and `msgbox` are XPM arrays. The decoders of the [image files](/vic/reference/widgets/image/#image-files)
are switched off in `vic_cfg.h` by default, so the widget has no code for them. `#undef` the define of a format in
`vic_config.h` to switch its decoder on, add a define to switch one off:

| Option | Default | Decoder | Code size |
|---|---|---|---|
| `VICPIC_DISABLE_SUPPORT_JPEG` | defined | `vicpic::jpeg` | about 9 KB |
| `VICPIC_DISABLE_SUPPORT_PNG` | defined | `vicpic::png` | about 10 KB |
| `VICPIC_DISABLE_SUPPORT_BMP` | defined | `vicpic::bmp` | about 6 KB |
| `VICPIC_DISABLE_SUPPORT_ICO` | defined | `vicpic::ico`, it takes the decoder of PNG and / or BMP, one of them has to be on with it | |
| `VICPIC_DISABLE_SUPPORT_RAW` | not defined | `vicpic::raw`, the pixel arrays of `render_raw()` | about 2 KB |
| `VICPIC_DISABLE_SUPPORT_XPM` | not defined | `vicpic::xpm`, the XPM arrays of `render_xpm()` and XPM files | about 4 KB |
| `VICPIC_DISABLE_SUPPORT_GIF` | defined | `vicpic::gif` | about 4.5 KB |

| `VICPIC_DISABLE_SUPPORT_SMOOTH` | defined | [Smooth scaling](/vic/reference/vicpic/#smooth-scaling): the source area of a target pixel is averaged if an image is scaled down, a target pixel is mixed out of the four pixels around it if the image is scaled up. It takes 4 byte per pixel of the target width out of the RAM buffer of the decoder | about 3 KB, 1.7 KB more with JPEG |

The code sizes are measured on x86-64 with `-Os`. A decoder which is switched on takes its code only when it is used.

## SVG renderer

The [`svg`](/vic/reference/widgets/svg/) widget renders with [SVGIN](https://github.com/mpaland/svgin) (`lib/svg.h`), its
options are set in `vic_config.h` too:

| Define | Default | Effect |
|---|---|---|
| `SVG_PROFILE_MICRO` | defined | The smallest renderer (4 to 5 KB of code) for icons out of filled paths |
| `SVG_PROFILE_ICON` | not defined | Adds basic shapes, strokes and transformations (20 to 27 KB), instead of the micro profile |

Without a profile SVGIN is the complete renderer (28 to 38 KB), see [Profiles](/vic/reference/widgets/svg/#profiles).

## Widget limits

Some widgets have their own size limits, defined in their headers and documented with the
[widgets](/vic/reference/widgets/). `VIC_WIDGET_LABEL_MAX_LEN` (`widget/label.h`) and `VIC_WIDGET_TEXTBOX_LINE_LEN`
(`widget/textbox.h`) are guarded with `#ifndef` and can be defined before the include or on the command line.
