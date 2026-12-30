---
title: Image decoders
description: vicpic, the streaming decoders for JPEG, PNG, BMP, GIF, ICO and XPM files and raw pixels with their functions, scale modes and RAM needs.
sidebar:
  order: 6
---

vicpic (`lib/vicpic.h`, namespace `vicpic`) decodes JPEG, PNG, BMP, GIF, ICO and XPM files and raw pixels. It is made for embedded systems:

- The file comes as a **stream of byte packets** of any size, like over a serial line, a network connection or out
  of a file system. Every decoder can stop at any byte and goes on with the next packet.
- The pixels are drawn **while the stream is decoded**, scaled and positioned into a box. There is no buffer for the
  file and none for the image.
- No heap, no floating point, no library function. All working memory is one RAM buffer given by the caller.
- It is a stand alone single header library which needs no other vic header.

The [`image`](/vic/reference/widgets/image/) widget draws all its images with these decoders. Inside of vic the
decoders of the image files are switched off by default, see [image decoders](/vic/reference/config/#image-decoders)
of the configuration.

![slide show demo](/vic/media/demo_slideshow.gif)

## Header

```cpp
#include "lib/vicpic.h"
```

## Example

```cpp
#include "dc.h"
#include "lib/vicpic.h"

// the output draws the pixels, here to a vic drawing context
class display : public vicpic::output
{
  vic::dc& dc_;
public:
  display(vic::dc& dc) : dc_(dc) { }
  void pixel(std::int16_t x, std::int16_t y, vicpic::color_type color) override { dc_.pixel_set({ x, y }, color); }
  void done(vicpic::result_type) override { dc_.present(); }     // optional: the image is finished
};

display screen(_dc);
static std::uint8_t ram[vicpic::jpeg::RAM_SIZE];                 // RAM of the decoder
vicpic::jpeg decoder(screen, ram, sizeof(ram));                  // or vicpic::png, bmp, gif, ico, xpm

decoder.begin({ 10, 10, 170, 130 }, vicpic::fit);                // render into the box (10,10) - (170,130)
while (decoder.result() == vicpic::need_data) {
  decoder.write(packet, len);                                    // a packet of any size
}
```

## Decoders

All decoders have the same functions, they are created with the output and the RAM buffer:
`vicpic::jpeg decoder(output, ram, ram_size);`

| Decoder | Files | RAM buffer |
|---|---|---|
| `vicpic::jpeg` | Baseline and extended sequential JPEG, gray and color. Progressive files are `unsupported` | `vicpic::jpeg::RAM_SIZE` (3.8 KB) for any image, 1.8 KB without the Huffman lookup tables |
| `vicpic::png` | All color types and bit depths, palette and color key transparency, interlaced files | Window + one row of the image + 2.3 KB + 4 byte per palette color. The window has 32 KB, or the size of the uncompressed image if that is smaller (4.2 KB for 32 x 32 pixel of 32 bit) |
| `vicpic::bmp` | 1 to 32 bit, RLE4 and RLE8, bit fields, bottom up and top down | 4 byte per palette color, nothing for 16, 24 and 32 bit images |
| `vicpic::gif` | GIF87a and GIF89a, global and local color table, transparent color, interlaced files. Of an animation the first image is rendered | 3 byte per color + 2.5 byte per code of the dictionary: at most 10.4 KB, but an image has not more codes than pixels (2.6 KB for 32 x 32 pixel of 16 colors). A file which uses less codes is decoded in a smaller buffer |
| `vicpic::ico` | Icons and cursors with bitmap or PNG entries, the entry which fits the box best is rendered | As PNG or BMP, a bitmap with less than 32 bit takes also its pixels (1 KB for 32 x 32 pixel of 8 bit) |
| `vicpic::xpm` | The text of an XPM3 file, hex colors, `None` and basic color names | 8 byte per color, the number of colors is rounded up to a power of two |

A JPEG which is at least two, four or eight times bigger than its target is decoded directly in 1/2, 1/4 or 1/8 of its
size, which is much faster than decoding and scaling it. All other scaling is nearest neighbor, or smooth:

### Smooth scaling

With `VICPIC_SUPPORT_SMOOTH` an image which is scaled down is averaged, and one which is scaled up is mixed out of
its neighbors. Both take one row of the target out of the RAM buffer of the decoder.

**Scaling down.**
An image which is scaled down a lot looks pixelated with the nearest neighbor, because most of its pixels are
dropped: at 512 to 60 pixel one of 73 is drawn. With `VICPIC_SUPPORT_SMOOTH` a target pixel gets the mean of the
source area which it covers, weighted by alpha. Left the nearest neighbor, right the average of the same 512 x 512
image in 60 x 60 pixel (shown enlarged):

![nearest neighbor and averaged](/vic/media/demo_vicpic_smooth.png)

- A source pixel on the border of two target pixels is shared by them with its parts, and so is a source row. So
  the result is even for any factor, also for a little one like 180 to 160 pixel.
- The pixels of a row are summed up exactly. The rows are averaged in a buffer of one target row, which holds the
  average of the rows so far: **4 byte per pixel of the target width**, 240 byte for 60 pixel. The rounding of the
  running average is at most a few steps of 255.
- Pixels and rows which an image leaves out, like a GIF frame with an offset or the gaps of a run length encoded
  bitmap, are transparent parts of the area.
- The buffer is taken from the end of the RAM buffer of the decoder, and only if the decoder keeps what it needs
  itself. Without it only the pixels of a row are averaged and the rows are taken by the nearest neighbor, the
  image is never refused. `ram_needed()` includes the buffer, so a RAM buffer of that size scales smoothly.
  `vicpic::raw` takes an optional RAM buffer for it: `vicpic::raw decoder(output, ram, ram_size);`
- A target row is drawn when its last source row is decoded, every target pixel is drawn once.
- A JPEG comes in blocks (MCUs) and is averaged by its decoder: what is left to scale after the decoding in 1/2, 1/4
  or 1/8 gets the mean of the area which a target pixel covers of the decoded image, weighted in 1/64 pixel, so
  it is even for any factor. A pixel which goes on in the next block is carried on, to the block row below in the
  same buffer of one target row. Without that buffer a pixel takes only the rows of the block row which has its
  center. `vicpic::jpeg::RAM_SIZE + 4 * width` scales any JPEG smoothly into a box of that width.

**Scaling up.**
An image which is scaled up shows its pixels as blocks with the nearest neighbor. Smoothly, a target pixel is mixed
out of the four source pixels around its center, by its distances to their centers and weighted by alpha
(bilinear).

- It goes the way of the averaging and takes the same buffer of one target row, **4 byte per pixel of the target
  width**. Here the buffer has the source row before, mixed to the columns of the target. A source pixel is mixed
  with the pixel to its left into the target columns between their centers, and each of these with the buffer into
  the target rows between the two source rows.
- So a pixel is drawn as it comes, nothing waits for a later one, and every target pixel is drawn once.
- The first and the last pixel of a row and the first and the last row go on to the edges of the target. An image
  fades to the pixels and rows which it leaves out.
- A JPEG is mixed across its blocks by the same code: a row goes on in the next block with the last pixel of the
  block to the left, the row above a block is in the buffer. `vicpic::jpeg::RAM_SIZE + 4 * width` is right for both
  directions.
- Without the buffer an image which is scaled up takes the nearest neighbor.
- It adds no detail: an icon of 32 pixel which fills 150 pixel has no blocks any more, but it is soft. Pixel art
  which shall keep its blocks is drawn by a decoder whose RAM buffer has no room for the row.

**Both directions.**

- Not smooth are images which are scaled up in one direction and down in the other (`stretch`), and interlaced PNG
  and GIF files.
- It is slower, because every source pixel is converted, takes about 3 KB of code (1 KB of it for scaling up) and
  96 byte in the object of a decoder (64 bit). The JPEG decoder takes about 1.7 KB and 136 byte more, a JPEG which
  is averaged takes up to twice the time.

Inside of vic it is switched off by default, see [image decoders](/vic/reference/config/#image-decoders).

### Any format

`vicpic::any` decodes a file of any format: it has a decoder of every format which is switched on and takes the one
which it detects by the first 6 bytes of the file. All of them use the same RAM buffer, which has to be big enough
for the formats that may come. The output is given with the image, so one object can be shared by all which draw
images, like the [`image`](/vic/reference/widgets/image/#image-files) widgets do. It decodes one image at a time, a
`begin()` ends the image before.

```cpp
static std::uint8_t ram[8192];
vicpic::any decoder(ram, sizeof(ram));

decoder.begin(screen, { 10, 10, 170, 130 }, vicpic::fit);        // the output and the box of this image
while (decoder.write(packet, len) == vicpic::need_data) { }      // unsupported: unknown format or switched off
```

It has `write()`, `result()`, `info()` and `ram_needed()` like every decoder and `format()`, which returns the
detected `format_type` (`format_unknown` as long as the first 6 bytes are not there). Its object has the size of all
its decoders together, about 2.8 KB with all formats on a 64 bit system, and its own code is below 1 KB.

### Raw pixels

`vicpic::raw` draws pixels without a header, like an array of the program or a part of a frame buffer. It needs no RAM
buffer. Size and format are set before the image is begun, then it is scaled and fed in packets like a file:

```cpp
vicpic::raw decoder(screen);
decoder.set(64U, 48U, vicpic::raw::RGB565);                      // width, height, format
decoder.begin({ 10, 10, 138, 106 }, vicpic::stretch);
decoder.write(pixels, 64U * 48U * 2U);
```

| Format | Data |
|---|---|
| `vicpic::raw::L1` | 1 bit per pixel, the lowest bit first, a row begins with a new byte. A set bit is drawn in the color which is the fourth parameter of `set()` (default white), a clear bit is transparent |
| `vicpic::raw::RGB332` | 1 byte |
| `vicpic::raw::RGB555`, `RGB565` | 2 byte, the low byte first |
| `vicpic::raw::RGB888` | 3 byte: blue, green, red |
| `vicpic::raw::ARGB8888` | 4 byte: blue, green, red, alpha |

### RAM of a GIF

The GIF decoder is made for a small RAM buffer and a small code, not for speed: its dictionary is packed to 2.5 byte
per code and the strings are drawn without a stack. The dictionary takes what is left of the RAM buffer behind the
color table, and the decoding stops with `limit_ram` only if the file uses a code which has no room. So the buffer
can be smaller than the worst case:

- `ram_needed()` is the worst case of the image once its header is decoded: 4094 codes less the colors, but not more
  codes than the image has pixels. A buffer of that size decodes any file of that size.
- After `complete` it is what the file has really used. For a file which is known in advance, decode it once and
  take that size.
- A file whose encoder clears the dictionary early needs only that many codes: 1024 codes are 2.6 KB.

## Member functions

### begin

```cpp
void begin(const rect_type& box, scale_type scale = fit);
```

Starts a new image. `box` is the target `{ left, top, right, bottom }`, right and bottom are outside of it. The image
is centered in the box and clipped by it, nothing is drawn outside.

| Scale mode | Meaning |
|---|---|
| `vicpic::original` | No scaling |
| `vicpic::fit` | The complete image inside of the box, the aspect ratio is kept |
| `vicpic::fit_width` | The width of the box, the aspect ratio is kept |
| `vicpic::fit_height` | The height of the box, the aspect ratio is kept |
| `vicpic::stretch` | The complete box, the aspect ratio is given up |

### write

```cpp
result_type write(const std::uint8_t* data, std::size_t len);
```

Decodes a packet and draws its pixels. Returns `need_data` until the image is finished, data after the end of the
image is ignored.

| Result | Meaning |
|---|---|
| `vicpic::complete` | The image is decoded completely |
| `vicpic::need_data` | The image is not complete, more data is needed |
| `vicpic::unsupported` | The format or a feature of it is not supported |
| `vicpic::corrupt` | The data is not valid |
| `vicpic::limit_ram` | The RAM buffer is too small, see `ram_needed()` |

### result

```cpp
result_type result() const;
```

Returns the result of the last `write()`.

### info

```cpp
const info_type& info() const;
```

Returns `width`, `height`, `bpp` and `alpha` of the image. The width is 0 as long as the header is not decoded.

### ram_needed

```cpp
std::size_t ram_needed() const;
```

Returns the bytes which the image takes of the RAM buffer, valid once the header is decoded. For a GIF this is the
worst case of the image size, and after `complete` what the file has used, see [RAM of a GIF](#ram-of-a-gif).

### detect

```cpp
format_type detect(const std::uint8_t* data, std::size_t len);
```

A free function, it returns the format of a file by its first bytes: `format_jpeg`, `format_png`, `format_bmp`,
`format_ico`, `format_xpm`, `format_gif` or `format_unknown`.

## Output

The decoders draw through `vicpic::output`, only `pixel()` has to be implemented:

| Function | Description |
|---|---|
| `pixel(x, y, color)` | Draw a pixel. The color is ARGB, alpha 255 is opaque |
| `box(rect, color)` | Fill a rectangle, used when an image is scaled up. The default draws it with `pixel()` |
| `done(result)` | Called once when the image is finished or the decoding is stopped, e.g. to present the screen |

## Options

Defined before the include, or in `vicpic_cfg.h` if `VICPIC_INCLUDE_CONFIG_H` is defined:

| Option | Default | Meaning |
|---|---|---|
| `VICPIC_DISABLE_SUPPORT_JPEG`, `_PNG`, `_BMP`, `_GIF`, `_ICO`, `_XPM`, `_RAW` | undefined | Remove the decoder of a format. Inside of vic they are defined in `vic_cfg.h` |
| `VICPIC_DISABLE_SUPPORT_INTERLACE` | undefined | No interlaced PNG and GIF files |
| `VICPIC_DISABLE_SUPPORT_SMOOTH` | undefined | No [smooth scaling](#smooth-scaling), all scaling is nearest neighbor. Inside of vic it is defined in `vic_cfg.h` |
| `VICPIC_DISABLE_SUPPORT_CRC` | undefined | No check of the PNG checksums, a damaged image is drawn as it comes |
| `VICPIC_DISABLE_SUPPORT_RLE` | undefined | No run length encoded BMP files |
| `VICPIC_CFG_JPEG_HUFF_LUT_BITS` | 8 | Index bits of the JPEG Huffman lookup tables, 0 is for no tables: slower, but 2 KB less RAM |
| `VICPIC_CFG_PNG_HUFF_LUT_BITS` | 9 | Index bits of the PNG Huffman lookup table (1 KB) |
