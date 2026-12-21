---
title: bitmap
description: Renders raw bitmaps in several color formats, XPM3 images and image files.
sidebar:
  order: 4
---

`bitmap` renders raw bitmaps (L1, RGB332, RGB555, RGB565, RGB888 and ARGB8888) and XPM3 images. The raw data is read
byte wise with the least significant byte first, so there are no alignment requirements. `imagebutton` uses it to
render its icon. With a decoder switched on it renders [image files](#image-files) (JPEG, PNG, BMP, GIF, ICO and XPM) too.

## Header

```cpp
#include "widget/bitmap.h"
```

## Example

![bitmap example](/vic/widgets/bitmap.png)

```cpp
#include "widget/bitmap.h"

// 8 x 8 XPM3 icon: "width height colors chars_per_pixel", the color table, the rows
static const char* xpm_arrow[] = {
  "8 8 2 1", "  c None", "x c #40E0FF",
  "   xx   ", "  xxxx  ", " xxxxxx ", "xxxxxxxx",
  "   xx   ", "   xx   ", "   xx   ", "   xx   "
};

// 8 x 2 monochrome L1 pattern, LSB first, every row starts with a new byte
static const std::uint8_t l1_pattern[] = { 0x55U, 0xAAU };

vic::widget::bitmap bmp(_head);
bmp.init();                                                       // unused, does nothing
bmp.render_xpm({ 10, 10 }, xpm_arrow);
bmp.set_color(vic::color::yellow);                                // foreground color of L1 bitmaps
bmp.render_raw({ 30, 10 }, 8U, 2U, vic::color::format_L1, l1_pattern);
```

## Configuration

`bitmap` has no `config_type`, the position and the data are given with every render call. The XPM decoder is
configured in `widget/bitmap.h`:

| Define | Default | Meaning |
|---|---|---|
| `VIC_WIDGET_BITMAP_XPM_MAX_CHAR_ON_PIXEL` | `4U` | Maximum chars per XPM pixel stored in the color lookup table, one CLUT entry takes 8 byte. Images with more chars per pixel are decoded without the CLUT |
| `VIC_WIDGET_BITMAP_XPM_CLUT_SIZE` | `16U` | Entries of the XPM color lookup table, 16 entries take 128 byte |

## Member functions

### Constructor

```cpp
bitmap(drv& head);
```

| Parameter | Description |
|---|---|
| `head` | Reference to the head driver |

### init

```cpp
virtual void init() final;
```

Unused, does nothing. The bitmap is drawn by the render functions.

### set_color

```cpp
void set_color(color::value_type color);
```

Set the foreground color for monochrome (L1) bitmaps, default is gray.

| Parameter | Description |
|---|---|
| `color` | Foreground color |

### render_raw

```cpp
void render_raw(vertex_type origin, std::uint16_t width, std::uint16_t height, color::format_type format, const std::uint8_t* data_ptr);
```

Render the bitmap from the given raw color format.

| Parameter | Description |
|---|---|
| `origin` | Origin (left/top) where the bitmap is rendered |
| `width` | Width of the bitmap |
| `height` | Height of the bitmap |
| `format` | Data format, see below |
| `data_ptr` | Bitmap data in the given raw format |

| Format | Data |
|---|---|
| `color::format_L1` | Monochrome, XBM like, LSB first, rows are byte aligned. Set bits are drawn in the `set_color()` color, clear bits are transparent |
| `color::format_RGB332` | One byte per pixel |
| `color::format_RGB555` | Two bytes per pixel, LSB first |
| `color::format_RGB565` | Two bytes per pixel, LSB first |
| `color::format_RGB888` | Three bytes per pixel in the order B G R |
| `color::format_ARGB8888` | Four bytes per pixel in the order B G R A, transferred with `blit()` in row chunks of up to 32 pixel |

Other formats are not supported, rendering stops at the first pixel.

### render_xpm

```cpp
void render_xpm(vertex_type origin, const char* xpm3_image[]);
```

Render the bitmap from the XPM3 format. Colors are given as `#RRGGBB`, `None` is transparent. Named colors are not
supported and render transparent.

| Parameter | Description |
|---|---|
| `origin` | Origin (left/top) where the bitmap is rendered |
| `xpm3_image` | Image data in XPM3 format, like `{ "4 2 2 1", "a c #FF0000", "  c None", "aa  ", " aa " }` |

## Image files

`render_image()` and `render_stream()` render image files (JPEG, PNG, BMP, GIF, ICO and XPM) out of the memory or as a
stream of byte packets. The files are decoded by [vicpic](/vic/reference/vicpic/) (`lib/vicpic.h`, no heap, no float) and
scaled into a box, an image buffer is not needed.

All decoders are switched off in `vic_cfg.h` by default, so the widget has no code for image files and both functions
do not exist. Remove the define of a format to switch its decoder on, see
[image decoders](/vic/reference/config/#image-decoders).

A decoder is created with the output of the widget and a RAM buffer:

```cpp
// vic_cfg.h: the define VICPIC_DISABLE_SUPPORT_JPEG is removed
#include "widget/bitmap.h"

vic::widget::bitmap bmp(_head);
static std::uint8_t ram[vicpic::jpeg::RAM_SIZE];                          // RAM of the decoder
vicpic::jpeg decoder(bmp.output(), ram, sizeof(ram));                     // or vicpic::png, bmp, gif, ico, xpm

bmp.render_image({ 10, 10, 170, 130 }, decoder, photo, sizeof(photo));    // complete file, fitted into the box

bmp.render_stream({ 10, 10, 170, 130 }, decoder, vicpic::stretch);        // file which comes in packets
while (decoder.result() == vicpic::need_data) {
  decoder.write(packet, len);                                             // presented when the image is done
}
```

| Decoder | Files | RAM buffer |
|---|---|---|
| `vicpic::jpeg` | Baseline and extended sequential JPEG, progressive files are `unsupported` | `vicpic::jpeg::RAM_SIZE` (3.8 KB) for any image |
| `vicpic::png` | All color types and bit depths, interlaced files | Window + one row of the image + 2.3 KB + 4 byte per palette color. The window has 32 KB, or the size of the uncompressed image if that is smaller |
| `vicpic::bmp` | 1 to 32 bit, RLE, bit fields | 4 byte per palette color, nothing for 16, 24 and 32 bit images |
| `vicpic::gif` | GIF87a and GIF89a, transparent color, interlaced files, the first image of an animation | 3 byte per color + 2.5 byte per code of the dictionary, at most 10.4 KB and not more codes than the image has pixels |
| `vicpic::ico` | Icons and cursors, the entry which fits the box best is rendered | As PNG or BMP, a bitmap with less than 32 bit takes also its pixels |
| `vicpic::xpm` | The text of an XPM3 file, hex colors, `None` and basic color names | 8 byte per color, the number of colors is rounded up to a power of two |

`decoder.ram_needed()` returns the size which the image takes once its header is decoded, a buffer which is too small
ends with `vicpic::limit_ram`.

`demo/demo_slideshow.cpp` is a slide show of JPEG and PNG files which come in packets of 256 byte, with all scale
modes and thumbnails:

![slide show demo](/vic/media/demo_slideshow.gif)

### output

```cpp
vicpic::output& output();
```

Get the output of the image decoders. Every decoder which renders with this widget is created with it.

### render_image

```cpp
vicpic::result_type render_image(const rect_type& box, vicpic::decoder& decoder, const std::uint8_t* data, std::size_t len,
                                 vicpic::scale_type scale = vicpic::fit);
```

Render an image file which is complete in the memory. The image is presented when it is done.

| Parameter | Description |
|---|---|
| `box` | Box into which the image is rendered, right and bottom are outside. Nothing is drawn outside of the box |
| `decoder` | Decoder of the format of the file |
| `data` | Image file |
| `len` | Length of the image file in bytes |
| `scale` | Scale mode, see below |

| Scale mode | Meaning |
|---|---|
| `vicpic::original` | Original size |
| `vicpic::fit` | The whole image inside the box, the aspect ratio is kept (default) |
| `vicpic::fit_width` | The width of the box, the aspect ratio is kept |
| `vicpic::fit_height` | The height of the box, the aspect ratio is kept |
| `vicpic::stretch` | The box is filled |

The image is centered in the box, parts outside of the box are clipped. Scaling is done with the nearest neighbor,
JPEG files are decoded directly in 1/2, 1/4 or 1/8 of their size if the box is that small.

| Result | Meaning |
|---|---|
| `vicpic::complete` | The image is rendered |
| `vicpic::need_data` | The file is not complete, it is rendered as far as it goes |
| `vicpic::unsupported` | The file is of a kind which the decoder does not support |
| `vicpic::corrupt` | The file is damaged or of another format |
| `vicpic::limit_ram` | The RAM buffer of the decoder is too small |

### render_stream

```cpp
void render_stream(const rect_type& box, vicpic::decoder& decoder, vicpic::scale_type scale = vicpic::fit);
```

Begin an image file which comes as a stream of byte packets. The packets of any size are written to the decoder with
`decoder.write(data, len)`, which returns `vicpic::need_data` until the image is done. The image is presented when it
is done, `decoder.result()` gives the result as described at `render_image()`.

| Parameter | Description |
|---|---|
| `box` | Box into which the image is rendered, right and bottom are outside. Nothing is drawn outside of the box |
| `decoder` | Decoder of the format of the file |
| `scale` | Scale mode, see `render_image()` |

## Events

The hit area is the rect of the last rendered bitmap, the box of an image file. `bitmap` has no own event reaction, an event handler set with
`set_event_handler()` is called. See [input routing](/vic/reference/widgets/#input-routing).
