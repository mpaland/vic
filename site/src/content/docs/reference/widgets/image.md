---
title: image
description: Renders the arrays of a program (raw pixels and XPM3 images) and image files of any format.
sidebar:
  order: 9.5
---

`image` renders the arrays of a program, raw pixels (L1, RGB332, RGB555, RGB565, RGB888 and ARGB8888) and XPM3 images,
and [image files](#image-files) (JPEG, PNG, BMP, GIF, ICO and XPM) out of the memory or a stream of byte packets.
All images are decoded by [vicpic](/vic/reference/vicpic/) (`lib/vicpic.h`, no heap, no float), the widget has no image
buffer. `button` and `msgbox` use it to render their icons.

## Header

```cpp
#include "widget/image.h"
```

## Example

![image example](/vic/widgets/image.png)

```cpp
#include "widget/image.h"

// 8 x 8 XPM3 icon: "width height colors chars_per_pixel", the color table, the rows
static const char* xpm_arrow[] = {
  "8 8 2 1", "  c None", "x c #40E0FF",
  "   xx   ", "  xxxx  ", " xxxxxx ", "xxxxxxxx",
  "   xx   ", "   xx   ", "   xx   ", "   xx   "
};

// 8 x 2 monochrome L1 pattern, LSB first, every row starts with a new byte
static const std::uint8_t l1_pattern[] = { 0x55U, 0xAAU };

vic::widget::image img(_head);
img.init();                                                       // nothing to draw, the widget keeps no picture
img.render_xpm({ 10, 10 }, xpm_arrow);
img.set_color(vic::color::yellow);                                // foreground color of L1 images
img.render_raw({ 30, 10 }, 8U, 2U, vic::color::format_L1, l1_pattern);
```

## Configuration

`image` has no `config_type`, the position and the data are given with every render call. A widget which gets its
box from a layout keeps its picture instead, see [image in a place](#image-in-a-place).

The arrays are decoded by two decoders (`vicpic::raw` and `vicpic::xpm`) which exist once for all image widgets of a
program, a widget itself has none. Both are switched on in `vic_cfg.h` by default, see
[image decoders](/vic/reference/config/#image-decoders).

| Define | Default | Meaning |
|---|---|---|
| `VIC_WIDGET_IMAGE_XPM_COLORS` | `16U` | Colors of an XPM array, rounded up to a power of two. The color table takes 8 byte per color once for all image widgets, an array with more colors is not rendered. Defined before the include or on the command line |

## Member functions

### Constructor

```cpp
image(drv& head);
image(drv& head, vicpic::any& decoder);
```

| Parameter | Description |
|---|---|
| `head` | Reference to the head driver |
| `decoder` | Decoder of the [image files](#image-files), it may be shared by all image widgets. Without it the widget renders arrays only |

### init

```cpp
virtual void init() final;
```

Draw the picture of `set_image()`, `set_xpm()` or `set_raw()` in the place of the widget, see
[image in a place](#image-in-a-place). It does nothing for the render functions, which draw once and keep nothing.

### set_color

```cpp
void set_color(color::value_type color);
```

Set the foreground color for monochrome (L1) images, default is gray.

| Parameter | Description |
|---|---|
| `color` | Foreground color |

### render_raw

```cpp
void render_raw(vertex_type origin, std::uint16_t width, std::uint16_t height, color::format_type format, const std::uint8_t* data);
```

Render an array of raw pixels. The data is read byte wise with the least significant byte first, so there are no
alignment requirements. The function does not exist if `VICPIC_DISABLE_SUPPORT_RAW` is defined.

| Parameter | Description |
|---|---|
| `origin` | Origin (left/top) where the image is rendered |
| `width` | Width of the image |
| `height` | Height of the image |
| `format` | Pixel format, see below |
| `data` | Pixels in the given format |

| Format | Data |
|---|---|
| `color::format_L1` | Monochrome, XBM like, LSB first, rows are byte aligned. Set bits are drawn in the `set_color()` color, clear bits are transparent |
| `color::format_RGB332` | One byte per pixel |
| `color::format_RGB555` | Two bytes per pixel, LSB first |
| `color::format_RGB565` | Two bytes per pixel, LSB first |
| `color::format_RGB888` | Three bytes per pixel in the order B G R |
| `color::format_ARGB8888` | Four bytes per pixel in the order B G R A, blended with the background |

Other formats are not supported and render nothing.

### render_xpm

```cpp
void render_xpm(vertex_type origin, const char* xpm3_image[]);
```

Render an image in the XPM3 format. Colors are given as `#RRGGBB` or by a basic color name, `None` is transparent.
The function does not exist if `VICPIC_DISABLE_SUPPORT_XPM` is defined.

| Parameter | Description |
|---|---|
| `origin` | Origin (left/top) where the image is rendered |
| `xpm3_image` | Image as array of strings, like `{ "4 2 2 1", "a c #FF0000", "  c None", "aa  ", " aa " }` |

## Image files

`render_image()` and `render_stream()` render image files (JPEG, PNG, BMP, GIF, ICO and XPM) out of the memory or as a
stream of byte packets, scaled into a box. The format is detected by the first bytes of the file.

The files are decoded by a `vicpic::any`, which has the RAM buffer and a decoder of every format which is switched
on. It is created once and given to the widgets which render files, so **all image widgets can share one decoder**. It
decodes one image at a time: an image which is begun ends the image before, also the one of another widget.

The decoders of the image files are switched off in `vic_cfg.h` by default, so the widget has no code for them.
`#undef` the define of a format in the `vic_config.h` of your application to switch its decoder on, see [image decoders](/vic/reference/config/#image-decoders).

```cpp
// vic_config.h: #undef VICPIC_DISABLE_SUPPORT_JPEG and #undef VICPIC_DISABLE_SUPPORT_PNG
#include "widget/image.h"

static std::uint8_t ram[8192];                                            // RAM of the decoders
vicpic::any decoder(ram, sizeof(ram));                                    // one decoder for all formats and widgets

vic::widget::image photo(_head, decoder);
vic::widget::image logo(_head, decoder);

photo.render_image({ 10, 10, 170, 130 }, file, sizeof(file));             // complete file, fitted into the box

logo.render_stream({ 180, 10, 240, 70 }, vicpic::stretch);                // file which comes in packets
while (logo.write(packet, len) == vicpic::need_data) {                    // presented when the image is done
  // get the next packet
}
```

| Format | Files | RAM buffer |
|---|---|---|
| JPEG | Baseline and extended sequential JPEG, progressive files are `unsupported` | `vicpic::jpeg::RAM_SIZE` (3.8 KB) for any image |
| PNG | All color types and bit depths, interlaced files | Window + one row of the image + 2.3 KB + 4 byte per palette color. The window has 32 KB, or the size of the uncompressed image if that is smaller |
| BMP | 1 to 32 bit, RLE, bit fields | 4 byte per palette color, nothing for 16, 24 and 32 bit images |
| GIF | GIF87a and GIF89a, transparent color, interlaced files, the first image of an animation | 3 byte per color + 2.5 byte per code of the dictionary, at most 10.4 KB and not more codes than the image has pixels |
| ICO | Icons and cursors, the entry which fits the box best is rendered | As PNG or BMP, a bitmap with less than 32 bit takes also its pixels |
| XPM | The text of an XPM3 file, hex colors, `None` and basic color names | 8 byte per color, the number of colors is rounded up to a power of two |

The RAM buffer has to be big enough for the biggest image which may come. `decoder()->ram_needed()` returns the size
which the image takes once its header is decoded, a buffer which is too small ends with `vicpic::limit_ram`.

`demo/demo_slideshow.cpp` is a slide show of JPEG and PNG files which come in packets of 256 byte, with all scale
modes and thumbnails:

![slide show demo](/vic/media/demo_slideshow.gif)

### render_image

```cpp
vicpic::result_type render_image(const rect_type& box, const std::uint8_t* data, std::size_t len, vicpic::scale_type scale = vicpic::fit);
```

Render an image file which is complete in the memory. The image is presented when it is done.

| Parameter | Description |
|---|---|
| `box` | Box into which the image is rendered, right and bottom are outside. Nothing is drawn outside of the box |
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
JPEG files are decoded directly in 1/2, 1/4 or 1/8 of their size if the box is that small. An image which is scaled
down looks pixelated that way, also a JPEG which does not fit by one of these steps. It can be averaged instead, see
[smooth scaling down](/vic/reference/vicpic/#smooth-scaling-down): `#undef VICPIC_DISABLE_SUPPORT_SMOOTH` in `vic_config.h`
and give the decoder 4 byte more RAM per pixel of the width of the box.

| Result | Meaning |
|---|---|
| `vicpic::complete` | The image is rendered |
| `vicpic::need_data` | The file is not complete, it is rendered as far as it goes |
| `vicpic::unsupported` | The format is unknown or switched off, or the file is of a kind which the decoder does not support |
| `vicpic::corrupt` | The file is damaged |
| `vicpic::limit_ram` | The RAM buffer of the decoder is too small, or the widget has no decoder |

### render_stream

```cpp
void render_stream(const rect_type& box, vicpic::scale_type scale = vicpic::fit);
```

Begin an image file which comes as a stream of byte packets. The packets are written by `write()`, the image is
presented when it is done.

| Parameter | Description |
|---|---|
| `box` | Box into which the image is rendered, right and bottom are outside. Nothing is drawn outside of the box |
| `scale` | Scale mode, see `render_image()` |

### write

```cpp
vicpic::result_type write(const std::uint8_t* data, std::size_t len);
```

Write the next packet of the image file which is begun by `render_stream()`. Returns `vicpic::need_data` until the
image is done, then the result as described at `render_image()`.

| Parameter | Description |
|---|---|
| `data` | Packet |
| `len` | Length of the packet in bytes, any length |

### decoder

```cpp
vicpic::any* decoder();
```

Get the decoder of the image files with `result()`, `info()` (width, height, bit depth and alpha), `format()` and
`ram_needed()` of its image, `nullptr` if the widget has none.

## Image in a place

The render functions draw once at the position they get, the widget keeps nothing of the image. A widget which has a
place keeps its picture instead: `place()` gives it the box, `set_image()`, `set_xpm()` or `set_raw()` the picture.
The picture is fitted into the box by its scale mode, centered and clipped, like an image file in the box of
`render_image()`. The data is not copied, it must stay valid. `init()` draws the picture again, for example after the
widget got a new place or was shown again.

```cpp
vic::widget::image logo(_head);
logo.place({ 10, 10, 74, 42 });           // or vic::layout::place(page, LOGO, logo)
logo.set_xpm(xpm_arrow);                  // as big as the box takes it, the aspect ratio is kept

logo.place({ 100, 10, 132, 26 });         // a new place: nothing is drawn
logo.init();                              // the picture is drawn there
```

A render function with a position gives the widget this position as its place.

### place

```cpp
void place(const rect_type& rect);
```

Give the widget its place, e.g. the box of a [layout](/vic/reference/layout/#widgets) part. The picture of the widget
is fitted into it by its scale mode. An image file of `render_stream()` which is not complete is ended: its rest is
not drawn. Nothing is drawn, `init()` draws the picture there.

| Parameter | Description |
|---|---|
| `rect` | The new place of the widget, right and bottom are outside. Nothing is drawn outside of it |

### set_image

```cpp
vicpic::result_type set_image(const std::uint8_t* data, std::size_t len, vicpic::scale_type scale = vicpic::fit);
```

Set an image file of any format as picture of the widget and draw it in its place. The widget needs a decoder, see
[image files](#image-files). Returns the result of the drawing as described at `render_image()`.

| Parameter | Description |
|---|---|
| `data` | Image file which is complete in the memory. It is not copied, it must stay valid |
| `len` | Length of the image file in bytes |
| `scale` | Scale mode, see `render_image()` |

### set_xpm

```cpp
void set_xpm(const char* xpm3_image[], vicpic::scale_type scale = vicpic::fit);
```

Set an image in the XPM3 format as picture of the widget and draw it in its place. The function does not exist if
`VICPIC_DISABLE_SUPPORT_XPM` is defined.

| Parameter | Description |
|---|---|
| `xpm3_image` | Image as array of strings, see `render_xpm()`. It is not copied, it must stay valid |
| `scale` | Scale mode, see `render_image()`. `vicpic::original` draws the image in its size in the center of the place |

### set_raw

```cpp
void set_raw(std::uint16_t width, std::uint16_t height, color::format_type format, const std::uint8_t* data,
             vicpic::scale_type scale = vicpic::fit);
```

Set an array of raw pixels as picture of the widget and draw it in its place. The function does not exist if
`VICPIC_DISABLE_SUPPORT_RAW` is defined.

| Parameter | Description |
|---|---|
| `width` | Width of the image |
| `height` | Height of the image |
| `format` | Pixel format, see `render_raw()` |
| `data` | Pixels in the given format. They are not copied, they must stay valid |
| `scale` | Scale mode, see `render_image()`. `vicpic::original` draws the image in its size in the center of the place |

## Events

The hit area is the place of the widget: the rect of the last rendered image, the box of an image file or the rect
of `place()`. `image` has no own event reaction, an event handler set with `set_event_handler()` is called. See
[input routing](/vic/reference/widgets/#input-routing).
