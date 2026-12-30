///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2026, PALANDesign Hannover, Germany
//
// \license The MIT License (MIT)
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.
//
// \brief vicpic - streaming image decoders
// Decoders for JPEG, PNG, BMP, GIF, ICO and XPM images and raw pixels, designed for embedded systems.
// They use no heap, no floating point and no library function. The image comes
// as a stream of byte packets of any size, every decoder can stop at any byte
// and goes on with the next packet. The pixels are drawn by an output interface
// while the stream is decoded, scaled and positioned into a box. There's no
// image buffer, all working memory is one buffer given by the caller.
//
// usage:
// #include "vicpic.h"
// class display : public vicpic::output {
//   void pixel(std::int16_t x, std::int16_t y, vicpic::color_type color) override { ... }   // draw a pixel
//   void done(vicpic::result_type result) override { ... }                                  // optional: the image is finished
// } screen;
// static std::uint8_t ram[vicpic::jpeg::RAM_SIZE];
// vicpic::jpeg decoder(screen, ram, sizeof(ram));      // or vicpic::png, bmp, gif, ico, xpm
// decoder.begin({ 10, 10, 60, 60 }, vicpic::fit);      // render into the box (10,10) - (60,60)
// while (...) { decoder.write(packet, len); }          // vicpic::need_data until the image is complete
//
// A file of any format: one decoder object for all formats, which may be shared by all who draw images
// static std::uint8_t ram[8192];
// vicpic::any decoder(ram, sizeof(ram));               // the format is detected by the first bytes
// decoder.begin(screen, { 10, 10, 60, 60 });           // the output is given with the image
// while (...) { decoder.write(packet, len); }
//
// Raw pixels: vicpic::raw decoder(screen); decoder.set(width, height, vicpic::raw::RGB565); then begin() and write()
//
// RAM buffer, see ram_needed():
// JPEG  3.8 KB for any image, 1.8 KB without the Huffman lookup tables (vicpic::jpeg::RAM_SIZE)
// PNG   window + one row of the image + 2.3 KB + 4 byte per palette color. The window has 32 KB, or the
//       size of the uncompressed image if that is smaller (4.2 KB for 32 x 32 pixel of 32 bit)
// BMP   4 byte per palette color, nothing for 16, 24 and 32 bit images
// ICO   as PNG or BMP, a bitmap with less than 32 bit takes also its pixels (1 KB for 32 x 32 pixel of 8 bit)
// XPM   8 byte per color, the number of colors is rounded up to a power of two
// GIF   3 byte per color + 2.5 byte per code of the dictionary: up to 10.4 KB for 256 colors, but not more
//       codes than the image has pixels (2.6 KB for 32 x 32 pixel of 16 colors). A file which uses less
//       codes is decoded in a smaller buffer, ram_needed() of a complete image is what it has used
// RAW   nothing
// An image which is scaled smoothly, down or up, takes 4 byte per pixel of the width of its target in addition, if the
// RAM buffer has them left. If not, only the pixels of a row are averaged and the rows are taken by the nearest neighbor
// (JPEG: the rows of a pixel are averaged as far as they are in one row of MCUs), and an image which is scaled up
// takes the nearest neighbor
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VICPIC_H_
#define _VICPIC_H_

#include <cstddef>
#include <cstdint>


// define this globally (e.g. gcc -DVICPIC_INCLUDE_CONFIG_H ...) to include the
// vicpic_cfg.h header file
// default: undefined
#ifdef VICPIC_INCLUDE_CONFIG_H
#include "vicpic_cfg.h"
#endif


// index bits of the Huffman lookup table for the literals and lengths of a PNG image, 1 to 15.
// A code up to that length is decoded by one lookup, the table has 2 byte per entry in the RAM buffer
// default: 9 (1 KB)
#ifndef VICPIC_CFG_PNG_HUFF_LUT_BITS
#define VICPIC_CFG_PNG_HUFF_LUT_BITS    9
#endif


// index bits of the Huffman lookup tables of a JPEG image, 0 to 16.
// A code up to that length is decoded by one lookup, the 4 tables have 2 byte per entry in the RAM buffer.
// 0 is for no lookup tables: all codes are searched bit by bit, which is slow but needs 2 KB less
// default: 8 (2 KB)
#ifndef VICPIC_CFG_JPEG_HUFF_LUT_BITS
#define VICPIC_CFG_JPEG_HUFF_LUT_BITS   8
#endif


// support for JPEG images
// default: activated
#ifndef VICPIC_DISABLE_SUPPORT_JPEG
#define VICPIC_SUPPORT_JPEG
#endif

// support for PNG images
// default: activated
#ifndef VICPIC_DISABLE_SUPPORT_PNG
#define VICPIC_SUPPORT_PNG
#endif

// support for GIF images
// default: activated
#ifndef VICPIC_DISABLE_SUPPORT_GIF
#define VICPIC_SUPPORT_GIF
#endif

// support for raw pixels
// default: activated
#ifndef VICPIC_DISABLE_SUPPORT_RAW
#define VICPIC_SUPPORT_RAW
#endif

// support for smooth scaling: the source pixels of a target pixel are averaged if an image is scaled down,
// a target pixel is mixed out of the four source pixels around it if the image is scaled up
// default: activated
#ifndef VICPIC_DISABLE_SUPPORT_SMOOTH
#define VICPIC_SUPPORT_SMOOTH
#endif

// support for interlaced PNG and GIF images
// default: activated
#if !defined(VICPIC_DISABLE_SUPPORT_INTERLACE) && (defined(VICPIC_SUPPORT_PNG) || defined(VICPIC_SUPPORT_GIF))
#define VICPIC_SUPPORT_INTERLACE
#endif

// support for the checksums of a PNG image: CRC-32 of the chunks and Adler-32 of the image data.
// Without it a damaged image is drawn as it comes
// default: activated
#if !defined(VICPIC_DISABLE_SUPPORT_CRC) && defined(VICPIC_SUPPORT_PNG)
#define VICPIC_SUPPORT_CRC
#endif

// support for BMP images
// default: activated
#ifndef VICPIC_DISABLE_SUPPORT_BMP
#define VICPIC_SUPPORT_BMP
#endif

// support for run length encoded BMP images (RLE4 and RLE8)
// default: activated
#if !defined(VICPIC_DISABLE_SUPPORT_RLE) && defined(VICPIC_SUPPORT_BMP)
#define VICPIC_SUPPORT_RLE
#endif

// support for ICO and CUR images, their images are decoded by the BMP and the PNG decoder
// default: activated
#if !defined(VICPIC_DISABLE_SUPPORT_ICO) && (defined(VICPIC_SUPPORT_BMP) || defined(VICPIC_SUPPORT_PNG))
#define VICPIC_SUPPORT_ICO
#endif

// support for XPM images
// default: activated
#ifndef VICPIC_DISABLE_SUPPORT_XPM
#define VICPIC_SUPPORT_XPM
#endif


namespace vicpic {


///////////////////////////////////////////////////////////////////////////////
// T Y P E S

// color in ARGB format, alpha 255 is opaque
typedef std::uint32_t color_type;

// rectangle, right and bottom are outside of the rectangle
typedef struct tag_rect_type {
  std::int16_t left;
  std::int16_t top;
  std::int16_t right;
  std::int16_t bottom;
} rect_type;

// scale mode: how the image is fitted into the box. The image is centered in the box and clipped by it
typedef enum tag_scale_type {
  original = 0,   // no scaling
  fit,            // the complete image inside of the box, the aspect ratio is kept
  fit_width,      // the width of the box, the aspect ratio is kept
  fit_height,     // the height of the box, the aspect ratio is kept
  stretch         // the complete box, the aspect ratio is given up
} scale_type;

// result of a decoding
typedef enum tag_result_type {
  complete = 0,   // image is decoded completely
  need_data,      // image is not complete, more data is needed
  unsupported,    // decoding is stopped, the format or a feature of it is not supported
  corrupt,        // decoding is stopped, the data is not valid
  limit_ram       // decoding is stopped, the RAM buffer is too small, see ram_needed()
} result_type;

// image format
typedef enum tag_format_type {
  format_unknown = 0,
  format_jpeg,
  format_png,
  format_bmp,
  format_ico,
  format_xpm,
  format_gif
} format_type;

// image information
typedef struct tag_info_type {
  std::uint16_t width;    // width in pixel, 0 as long as the header is not decoded
  std::uint16_t height;   // height in pixel
  std::uint8_t  bpp;      // bits per pixel
  bool          alpha;    // image has transparent pixels
} info_type;


/**
 * Detect the format of an image
 * \param data First bytes of the image
 * \param len Number of bytes, 6 bytes are enough for all formats
 * \return Format, format_unknown if the bytes are too few or of no known format
 */
inline format_type detect(const std::uint8_t* data, std::size_t len)
{
  if (len >= 3U) {
    if ((data[0] == 0xFFU) && (data[1] == 0xD8U) && (data[2] == 0xFFU)) {
      return format_jpeg;
    }
    if ((data[0] == 0x89U) && (data[1] == 'P') && (data[2] == 'N')) {
      return format_png;
    }
    if ((data[0] == 'B') && (data[1] == 'M')) {
      return format_bmp;
    }
    if ((len >= 4U) && !data[0] && !data[1] && ((data[2] == 1U) || (data[2] == 2U)) && !data[3]) {
      return format_ico;
    }
    if ((len >= 6U) && (data[0] == '/') && (data[1] == '*') && (data[3] == 'X') && (data[4] == 'P') && (data[5] == 'M')) {
      return format_xpm;
    }
    if ((data[0] == 'G') && (data[1] == 'I') && (data[2] == 'F')) {
      return format_gif;
    }
  }
  return format_unknown;
}


///////////////////////////////////////////////////////////////////////////////
// O U T P U T
//
// The drawing interface of the decoders. Only pixel() is mandatory

class output
{
public:

  /**
   * Set a pixel
   * \param x X coordinate
   * \param y Y coordinate
   * \param color Color of the pixel in ARGB format, it needs to be blended with the background if it is
   *              not opaque. Pixels with an alpha of 0 are not drawn
   */
  virtual void pixel(std::int16_t x, std::int16_t y, color_type color) = 0;


  /**
   * Draw a box (filled rectangle), used when an image is scaled up
   * \param rect Box bounding, right and bottom are outside of the box
   * \param color Color of the box in ARGB format
   */
  virtual void box(const rect_type& rect, color_type color)
  {
    for (std::int32_t y = rect.top; y < rect.bottom; ++y) {
      for (std::int32_t x = rect.left; x < rect.right; ++x) {
        pixel(static_cast<std::int16_t>(x), static_cast<std::int16_t>(y), color);
      }
    }
  }


  /**
   * The image is finished, called once out of the write() which ends the image.
   * This is the place to present the image
   * \param result complete after the last pixel is drawn, else the reason why the decoding is stopped
   */
  virtual void done(result_type result)
  {
    (void)result;
  }

protected:

  // an output is never destroyed by a decoder
  ~output()
  { }
};


///////////////////////////////////////////////////////////////////////////////
// D E C O D E R
//
// Base of all decoders: the input, the RAM buffer and the scaler.
// The scaler takes the nearest neighbor: a target pixel gets the source pixel under its center. It is driven
// by the source: the source position s of an axis is at the target position (2 * s * dst + src - 1) / (2 * src)
// and the source pixel s covers the target pixels from its position up to the position of s + 1.
// So every target pixel is drawn once, in any order of the source pixels, and pixels which are not drawn
// are never converted.
// An image which is scaled down can be averaged instead, if its decoder gives the rows in their order and the
// pixels of a row from the left: a target pixel gets the mean of the source area which it covers, weighted by
// alpha. The source pixel s covers s * dst / src to (s + 1) * dst / src of the target, so one on a border is
// shared by two target pixels. The pixels of a row are summed up, the rows are averaged in a buffer of one
// target row which has the average of the rows so far. It is taken from the end of the RAM buffer. Without it
// the rows are taken by the nearest neighbor. Pixels and rows which the image leaves out are transparent.
// A JPEG comes in blocks, it is averaged by its decoder which takes the same row.
// An image which is scaled up goes the same way and is mixed instead: a target pixel gets the mix of the four
// source pixels around its center, by its distances to their centers and weighted by alpha. The buffer of the
// target row has the source row before, mixed to the columns of the target. A source pixel is mixed with the pixel
// to its left into the target columns between their centers, and each of these with the buffer into the target
// rows between the two source rows, see spread(). So a pixel is drawn as it comes and every target pixel once.
// Without the buffer the nearest neighbor is taken

class decoder
{
  friend class ico;   // the icon decoder feeds a bitmap and a PNG decoder
  friend class jpeg;  // the JPEG decoder averages its blocks itself

  output&               out_;         // output
  std::uint8_t*         ram_;         // RAM buffer, aligned to 4 byte
  std::size_t           ram_size_;    // size of the RAM buffer in bytes
  std::size_t           need_;        // bytes which are taken out of the RAM buffer
  bool                  done_;        // the output got the result
  std::uint8_t          fill_;        // bytes in the block buffer
  std::uint8_t          buf_[16];     // block buffer, for blocks which are split by a packet border

  // scaler
  std::uint32_t         sw_;          // width of the source
  std::uint32_t         sh_;          // height of the source
  std::uint32_t         dw_;          // width of the target
  std::uint32_t         dh_;          // height of the target
  std::int32_t          ox_;          // left of the target
  std::int32_t          oy_;          // top of the target
  std::int32_t          x0_;          // actual pixel: left, clipped
  std::int32_t          x1_;          // actual pixel: right, clipped and outside
  std::int32_t          y0_;          // actual row: top, clipped
  std::int32_t          y1_;          // actual row: bottom, clipped and outside
  std::int32_t          pos_;         // cursor: target position of the next source pixel
  std::uint32_t         rem_;         // cursor: remainder of the position
  std::uint32_t         den_;         // cursor: denominator of the remainder
  std::uint32_t         step_;        // cursor: source pixels of a step
  std::uint32_t         q_[2];        // cursor: quotient  of one source pixel and of a step
  std::uint32_t         r_[2];        // cursor: remainder of one source pixel and of a step

#ifdef VICPIC_SUPPORT_SMOOTH
  // averaging
  bool                  avg_;         // the image is averaged
  color_type*           avg_row_;     // target row with the average of the source rows so far, nullptr for none
  std::size_t           avg_top_;     // bytes which are taken from the end of the RAM buffer
  std::size_t           avg_want_;    // bytes which the target row needs
  std::uint32_t         avg_x_;       // target column in which the next source pixel begins
  std::uint32_t         avg_rem_;     // where it begins in that column, in 1 / sw_ of a column
  std::uint32_t         avg_w_;       // part of the actual source pixel in its column, in 1 / sw_ of a column
  color_type            avg_px_;      // color of the actual source pixel
  std::uint32_t         avg_col_;     // target column of the sums
  std::uint32_t         avg_sum_[4];  // sums of alpha and of red, green and blue weighted by alpha
  std::uint32_t         avg_y_;       // target row of the buffer
  std::uint32_t         avg_y2_;      // target row in which the actual source row ends
  std::uint32_t         avg_rows_;    // source rows in the buffer, in 1 / sh_ of a row
  std::uint32_t         avg_wy_[2];   // parts of the actual source row in avg_y_ and in avg_y2_, in 1 / sh_ of a row
  std::uint32_t         avg_src_;     // actual source row
  // scaling up, with the members of the averaging: see spread()
  std::uint8_t          big_;         // the image is scaled up: 1 its rows come from the top, 2 from the bottom. 0 if not
  std::uint32_t         big_inv_[2];  // 2^23 / width and height of the target, for the weights
#endif

protected:

  rect_type             box_;         // target box
  scale_type            scale_;       // scale mode
  info_type             info_;        // image information
  result_type           result_;      // result, need_data while the image is decoded
  const std::uint8_t*   in_;          // input: next byte of the packet
  const std::uint8_t*   end_;         // input: end of the packet
  std::uint32_t         skip_;        // input: bytes to skip


  /**
   * ctor
   * \param out Output which draws the image
   * \param ram RAM buffer
   * \param ram_size Size of the RAM buffer in bytes
   */
  decoder(output& out, void* ram, std::size_t ram_size)
    : out_(out)
    , ram_(static_cast<std::uint8_t*>(ram))
    , ram_size_(ram ? ram_size : 0U)
    , need_(0U)
    , done_(true)
    , fill_(0U)
    , result_(complete)
    , in_(nullptr)
    , end_(nullptr)
    , skip_(0U)
  {
    const std::size_t skew = static_cast<std::size_t>((4U - (reinterpret_cast<std::uintptr_t>(ram) & 3U)) & 3U);
    ram_size_ = ram_size_ > skew ? ram_size_ - skew : 0U;
    ram_     += ram_size_ ? skew : 0U;
    box_.left = box_.top = box_.right = box_.bottom = 0;
    scale_    = original;
    info_.width = info_.height = 0U;
    info_.bpp   = 0U;
    info_.alpha = false;
    setup(1U, 1U);
  }


  // a decoder is not destroyed by its base
  ~decoder()
  { }


  /**
   * Start a new image, reset the state of the format
   */
  virtual void start() = 0;


  /**
   * Decode the packet in_ to end_
   * \return need_data if the packet is used up, else the result of the image
   */
  virtual result_type parse() = 0;


  /**
   * Decode a packet
   * \param data Packet
   * \param len Length of the packet in bytes
   * \return need_data if the image is not complete, else the result of the image
   */
  inline result_type feed(const std::uint8_t* data, std::size_t len)
  {
    if (result_ == need_data) {
      in_     = data;
      end_    = data + len;
      result_ = parse();
#ifdef VICPIC_SUPPORT_SMOOTH
      if (result_ != need_data) {
        // the last pixel and the last row of an averaged image
        close();
        flush();
      }
#endif
    }
    return result_;
  }


  /**
   * Get the next bytes of the input as one block
   * The block is taken out of the packet, or collected in the block buffer if a packet border splits it
   * \param n Number of bytes, 1 to 16
   * \return Block, valid until the next call. nullptr if more input is needed
   */
  inline const std::uint8_t* get(std::uint32_t n)
  {
    if (!fill_ && (static_cast<std::size_t>(end_ - in_) >= n)) {
      in_ += n;
      return in_ - n;
    }
    while ((fill_ < n) && (in_ < end_)) {
      buf_[fill_++] = *in_++;
    }
    if (fill_ < n) {
      return nullptr;
    }
    fill_ = 0U;
    return buf_;
  }


  /**
   * Skip the skip_ bytes of the input
   * \return True if all bytes are skipped, false if more input is needed
   */
  inline bool skip()
  {
    const std::size_t left = static_cast<std::size_t>(end_ - in_);
    const std::size_t n    = skip_ < left ? skip_ : left;
    in_   += n;
    skip_ -= static_cast<std::uint32_t>(n);
    return !skip_;
  }


  /**
   * Take memory out of the RAM buffer, aligned to 4 byte
   * \param size Size in bytes
   * \return Memory, nullptr if the RAM buffer is too small. The size is counted for ram_needed() in any case
   */
  inline void* alloc(std::size_t size)
  {
    const std::size_t at = need_;
    need_ += (size + 3U) & ~static_cast<std::size_t>(3U);
    return need_ <= limit() ? ram_ + at : nullptr;
  }


  /**
   * Shrink the block which was taken out of the RAM buffer at last
   * \param from Size of the block in bytes
   * \param to New size of the block in bytes, not bigger
   */
  inline void shrink(std::size_t from, std::size_t to)
  {
    need_ -= ((from + 3U) & ~static_cast<std::size_t>(3U)) - ((to + 3U) & ~static_cast<std::size_t>(3U));
  }


  /**
   * Get the rest of the RAM buffer
   * \param size Size of the rest in bytes
   * \return Memory behind all what is taken by alloc()
   */
  inline std::uint8_t* rest(std::size_t& size) const
  {
    size = need_ <= limit() ? limit() - need_ : 0U;
    return ram_ + (size ? need_ : 0U);
  }


  /**
   * Get the size of the RAM buffer which alloc() and rest() can take
   * \return Size in bytes
   */
  inline std::size_t limit() const
  {
#ifdef VICPIC_SUPPORT_SMOOTH
    return ram_size_ - avg_top_;
#else
    return ram_size_;
#endif
  }


  /**
   * Get the target position of a source position
   * \param s Source position, 0 to src
   * \param src Size of the source, 1 to 65535
   * \param dst Size of the target, 1 to 32767, or the size of the source
   * \return Target position, 0 to dst
   */
  static inline std::uint32_t map(std::uint32_t s, std::uint32_t src, std::uint32_t dst)
  {
    return src == dst ? s : (2U * s * dst + src - 1U) / (2U * src);
  }


  /**
   * Set the size of the source, the target is fitted into the box by the scale mode
   * \param width Width of the source in pixel, 1 to 65535
   * \param height Height of the source in pixel, 1 to 65535
   */
  void setup(std::uint32_t width, std::uint32_t height)
  {
    const std::uint32_t bw = box_.right  > box_.left ? static_cast<std::uint32_t>(box_.right  - box_.left) : 0U;
    const std::uint32_t bh = box_.bottom > box_.top  ? static_cast<std::uint32_t>(box_.bottom - box_.top)  : 0U;
    const std::uint32_t lw = bw < 32767U ? bw : 32767U;
    const std::uint32_t lh = bh < 32767U ? bh : 32767U;
    scale_type          s  = scale_;
    if (s == fit) {
      s = (lw * height <= lh * width) ? fit_width : fit_height;
    }
    sw_ = dw_ = width;
    sh_ = dh_ = height;
    if ((s == fit_width) || (s == stretch)) {
      dw_ = lw;
      dh_ = s == stretch ? lh : (height * lw + width / 2U) / width;
    }
    else if (s == fit_height) {
      dh_ = lh;
      dw_ = (width * lh + height / 2U) / height;
    }
    // a target has at least one pixel and at most 32767, an unscaled image has no limit
    dw_ = (dw_ == sw_) ? dw_ : (dw_ > 32767U ? 32767U : (dw_ ? dw_ : 1U));
    dh_ = (dh_ == sh_) ? dh_ : (dh_ > 32767U ? 32767U : (dh_ ? dh_ : 1U));
    ox_ = box_.left + (static_cast<std::int32_t>(bw) - static_cast<std::int32_t>(dw_)) / 2;
    oy_ = box_.top  + (static_cast<std::int32_t>(bh) - static_cast<std::int32_t>(dh_)) / 2;
    x0_ = x1_ = y0_ = y1_ = pos_ = 0;
    rem_ = 0U;
    (void)reduce(0U);
#ifdef VICPIC_SUPPORT_SMOOTH
    avg_      = false;
    big_      = 0U;
    avg_row_  = nullptr;
    avg_top_  = avg_want_ = 0U;
    avg_rows_ = avg_y_ = avg_y2_ = avg_wy_[1] = 0U;
    avg_x_    = avg_rem_ = avg_w_ = avg_px_ = avg_col_ = 0U;
    avg_wy_[0] = 1U;
    avg_src_  = 0xFFFFFFFFU;
    avg_sum_[0] = avg_sum_[1] = avg_sum_[2] = avg_sum_[3] = 0U;
#endif
  }


  /**
   * Average the pixels of the image if it is scaled down, mix them if it is scaled up, after setup()
   * Only for a decoder which gives the rows in their order, from the top or from the bottom, every row once and its
   * pixels from the left. The buffer of the target row is taken from the end of the RAM buffer if the decoder
   * keeps what it needs, so call it behind the last alloc() and before rest(). An image which is scaled up is
   * only mixed with that buffer
   * \param reserve Bytes of the RAM buffer which the decoder still needs
   * \param up True if the rows come from the bottom
   */
  void average(std::size_t reserve = 0U, bool up = false)
  {
#ifdef VICPIC_SUPPORT_SMOOTH
    const bool big = (dw_ > sw_) || (dh_ > sh_);
    if (big ? ((dw_ < sw_) || (dh_ < sh_)) : ((dw_ == sw_) && (dh_ == sh_))) {
      // scaled up in one direction and down in the other, or not scaled
      return;
    }
    avg_ = !big;
    if (big || (dh_ < sh_)) {
      // the end of the RAM buffer is aligned to 4 byte
      const std::size_t top = dw_ * sizeof(color_type) + (ram_size_ & 3U);
      avg_want_ = dw_ * sizeof(color_type);
      if (need_ + reserve + top <= ram_size_) {
        avg_top_   = top;
        avg_wy_[0] = 0U;
        avg_src_   = (up && !big) ? sh_ : avg_src_;
        avg_row_   = reinterpret_cast<color_type*>(static_cast<void*>(ram_ + ram_size_ - top));
        for (std::uint32_t i = 0U; i < dw_; ++i) {
          avg_row_[i] = 0U;
        }
        if (big) {
          avg_        = true;
          big_        = static_cast<std::uint8_t>(up ? 2U : 1U);
          big_inv_[0] = (1UL << 23U) / dw_;
          big_inv_[1] = (1UL << 23U) / dh_;
        }
      }
    }
#else
    (void)reserve;
    (void)up;
#endif
  }

#ifdef VICPIC_SUPPORT_SMOOTH
  /**
   * Draw a pixel of an averaged image if it is inside of the box and not transparent
   * \param column Column of the target
   * \param y Row of the device
   * \param color Color in ARGB format
   */
  void plot(std::uint32_t column, std::int32_t y, color_type color)
  {
    const std::int32_t x = ox_ + static_cast<std::int32_t>(column);
    if ((color >> 24U) && (x >= box_.left) && (x < box_.right) && (y >= box_.top) && (y < box_.bottom)) {
      out_.pixel(static_cast<std::int16_t>(x), static_cast<std::int16_t>(y), color);
    }
  }


  /**
   * Mix two colors, weighted by their alpha
   * \param a First color in ARGB format
   * \param b Second color
   * \param w Weight of the second color, 0 to 255 of 256
   * \return Mixed color
   */
  static inline color_type lerp(color_type a, color_type b, std::uint32_t w)
  {
    if (a == b) {
      return a;
    }
    if ((a & b) >= 0xFF000000U) {
      // both are opaque: red and blue are mixed in one product, green in another
      return 0xFF000000U | ((((a & 0x00FF00FFU) * (256U - w) + (b & 0x00FF00FFU) * w + 0x00800080U) >> 8U) & 0x00FF00FFU) |
                           ((((a & 0x0000FF00U) * (256U - w) + (b & 0x0000FF00U) * w + 0x00008000U) >> 8U) & 0x0000FF00U);
    }
    const std::uint32_t wa = (a >> 24U) * (256U - w), wb = (b >> 24U) * w, sum = wa + wb;
    color_type          c  = ((sum + 128U) >> 8U) << 24U;
    for (std::uint32_t shift = 0U; sum && (shift < 24U); shift += 8U) {
      c |= ((((a >> shift) & 0xFFU) * wa + ((b >> shift) & 0xFFU) * wb + sum / 2U) / sum) << shift;
    }
    return c;
  }


  /**
   * Draw the actual pixel of an image which is scaled up. A target pixel is mixed out of the four source pixels
   * around its center, in two steps: the target columns x0_ to x1_ of the pixel, from the center of the pixel to the
   * left to its own, get the mix of both pixels. In each of them the target rows avg_y_ to avg_y2_ of the row, from
   * the center of the row before to its own, get the mix of the row before and of that. The target row has the row
   * before, mixed to the columns of the target, and takes the actual one
   * \param color Color in ARGB format
   */
  void spread(color_type color)
  {
    std::uint32_t wx = avg_w_;
    for (std::int32_t x = x0_; x < x1_; ++x, wx += den_) {
      const color_type c   = wx < 2U * dw_ ? lerp(avg_px_, color, (wx * big_inv_[0]) >> 16U) : color;
      const color_type top = avg_row_[x];
      std::uint32_t    wy  = avg_wy_[1];
      for (std::uint32_t y = avg_y_; y < avg_y2_; ++y, wy += 2U * sh_) {
        plot(static_cast<std::uint32_t>(x), oy_ + static_cast<std::int32_t>(big_ == 2U ? dh_ - 1U - y : y),
             wy < 2U * dh_ ? lerp(top, c, (wy * big_inv_[1]) >> 16U) : c);
      }
      avg_row_[x] = c;
    }
    avg_px_ = color;
  }


  /**
   * Take the sums of the source pixels as their target pixel: it is drawn, or mixed into the target row.
   * All columns up to the one of the cursor are taken, the ones behind the first have no pixels: they are
   * transparent. The sums go on with the part of the actual source pixel which is in the next column
   * \param rest That part in 1 / sw_ of a column, 0 for none
   */
  void mix(std::uint32_t rest = 0U)
  {
    for (; avg_col_ < avg_x_; ++avg_col_) {
      // nothing to do for a column which is transparent so far
      if (avg_sum_[0] || (avg_row_ && avg_row_[avg_col_])) {
        const std::uint32_t a   = (avg_sum_[0] + sw_ / 2U) / sw_;
        // weights of the rows so far and of this row, a target row which is complete has sh_
        const std::uint32_t old = avg_row_ ? avg_row_[avg_col_] : 0U;
        const std::uint32_t w0  = (old >> 24U) * avg_rows_;
        const std::uint32_t w   = w0 + a * avg_wy_[0];
        const std::uint32_t n   = avg_wy_[1] ? sh_ : avg_rows_ + avg_wy_[0];
        color_type          c   = ((w + n / 2U) / n) << 24U;
        color_type          own = a << 24U;
        for (std::uint32_t i = 1U; i < 4U; ++i) {
          const std::uint32_t shift = 24U - 8U * i;
          const std::uint32_t v     = avg_sum_[0] ? (avg_sum_[i] + avg_sum_[0] / 2U) / avg_sum_[0] : 0U;
          own |= v << shift;
          c   |= (w ? (((old >> shift) & 0xFFU) * w0 + v * (w - w0) + w / 2U) / w : 0U) << shift;
        }
        if (!avg_row_) {
          plot(avg_col_, y0_, c);
        }
        else {
          if (avg_wy_[1]) {
            // the source row ends in the next target row: this one is complete, the buffer goes on with the row alone
            plot(avg_col_, oy_ + static_cast<std::int32_t>(avg_y_), c);
            c = own;
          }
          avg_row_[avg_col_] = c;
        }
      }
      const std::uint32_t a = (avg_px_ >> 24U) * rest;
      avg_sum_[0] = a;
      avg_sum_[1] = ((avg_px_ >> 16U) & 0xFFU) * a;
      avg_sum_[2] = ((avg_px_ >>  8U) & 0xFFU) * a;
      avg_sum_[3] = (avg_px_ & 0xFFU) * a;
      rest        = 0U;
    }
    avg_col_ = avg_x_;
  }


  /**
   * Take the last pixels of the actual row and the columns behind them
   */
  void close()
  {
    if (avg_wy_[0]) {
      jump(sw_);
    }
    avg_x_ = avg_rem_ = avg_col_ = 0U;
    if (big_) {
      // scaled up: the row is complete
      avg_wy_[0] = 0U;
    }
  }


  /**
   * The actual source row is done: the buffer has the target row in which it has ended
   */
  void settle()
  {
    if (avg_wy_[1]) {
      avg_y_    = avg_y2_;
      avg_rows_ = 0U;
    }
    avg_rows_ += avg_wy_[avg_wy_[1] ? 1U : 0U];
    avg_wy_[0] = avg_wy_[1] = 0U;
  }


  /**
   * Draw the target row of the buffer
   */
  void flush()
  {
    if (big_) {
      // scaled up: rows which are missing at the end are transparent, the first of them takes the last row to nothing
      const std::uint32_t last = big_ == 2U ? sh_ - 1U - avg_src_ : avg_src_;
      if ((avg_src_ != 0xFFFFFFFFU) && (last + 1U < sh_)) {
        (void)enter(big_ == 2U ? avg_src_ - 1U : avg_src_ + 1U);
        close();
      }
      avg_src_ = 0xFFFFFFFFU;
      return;
    }
    settle();
    if (avg_row_ && (avg_src_ != 0xFFFFFFFFU)) {
      for (std::uint32_t i = 0U; i < dw_; ++i) {
        color_type c = avg_row_[i];
        if (avg_rows_ < sh_) {
          // source rows which are left out are transparent
          c = (c & 0x00FFFFFFU) | ((((c >> 24U) * avg_rows_ + sh_ / 2U) / sh_) << 24U);
        }
        plot(i, oy_ + static_cast<std::int32_t>(avg_y_), c);
        avg_row_[i] = 0U;
      }
    }
    avg_rows_ = 0U;
  }


  /**
   * Set the actual row of an averaged image, or of one which is scaled up
   * \param y Row of the source
   * \return True if the rows are averaged or mixed in the target row: the rows y0_ to y1_ have a part of the row.
   *         False if they are taken by the nearest neighbor
   */
  bool enter(std::uint32_t y)
  {
    if (y != avg_src_) {
      close();
      if (big_) {
        // scaled up: the row n in the order of the rows
        const std::uint32_t n    = big_ == 2U ? sh_ - 1U - y : y;
        const std::uint32_t last = big_ == 2U ? sh_ - 1U - avg_src_ : avg_src_;
        if ((avg_src_ != 0xFFFFFFFFU) && (n > last + 1U)) {
          // rows which are left out are transparent: the first of them takes the row before to nothing
          (void)enter(big_ == 2U ? avg_src_ - 1U : avg_src_ + 1U);
          close();
        }
        // its target rows avg_y_ to avg_y2_ go from the center of the row before to its center, the first row begins
        // at the top and the last one ends at the bottom of the target. The weight of the row in its first target
        // row is avg_wy_[1] of 2 * dh_ and goes on by 2 * sh_ per row
        avg_y_     = n ? ((2U * n - 1U) * dh_ + sh_ - 1U) / (2U * sh_) : 0U;
        avg_y2_    = n + 1U < sh_ ? ((2U * n + 1U) * dh_ + sh_ - 1U) / (2U * sh_) : dh_;
        avg_wy_[1] = n ? (2U * avg_y_ + 1U) * sh_ - (2U * n - 1U) * dh_ : 2U * dh_;
        // the rows which have a part of the row: the ones up to the center of the next row too
        std::uint32_t end = avg_y2_ + dh_ / sh_ + 1U;
        end = end < dh_ ? end : dh_;
        y0_ = oy_ + static_cast<std::int32_t>(big_ == 2U ? dh_ - end : avg_y_);
        y1_ = oy_ + static_cast<std::int32_t>(big_ == 2U ? dh_ - avg_y_ : end);
        // a row which is not visible gets no pixels, so there is nothing to complete
        avg_wy_[0] = ((y0_ < box_.bottom) && (y1_ > box_.top)) ? 1U : 0U;
      }
      else if (avg_row_) {
        // the row is in the target rows t and t + 1, with w0 and w1 of sh_ parts of a row
        std::uint32_t       t  = y * dh_ / sh_;
        const std::uint32_t r  = (t + 1U) * sh_ - y * dh_;
        std::uint32_t       w0 = r < dh_ ? r : dh_;
        std::uint32_t       w1 = dh_ - w0;
        std::uint32_t       t2 = t + 1U;
        y0_ = oy_ + static_cast<std::int32_t>(t);
        y1_ = y0_ + (w1 ? 2 : 1);
        if (w1 && (y < avg_src_ + 1U)) {
          // rows from the bottom: the lower target row is the one of the buffer
          t2 = t++;
          w0 = w1;
          w1 = dh_ - w0;
        }
        settle();
        if (t != avg_y_) {
          flush();
          avg_y_ = t;
        }
        avg_y2_    = t2;
        avg_wy_[0] = w0;
        avg_wy_[1] = w1;
      }
      avg_src_ = y;
    }
    return avg_row_ != nullptr;
  }


  /**
   * Set the cursor of an averaged image to a pixel of the actual row
   * \param x Column of the source
   */
  void jump(std::uint32_t x)
  {
    if (big_) {
      // scaled up: the target columns of a pixel begin at the center of the pixel before it, the column
      // ((2 * x - 1) * dw_ + sw_ - 1) / (2 * sw_). The cursor gets it for the next pixel, k keeps the first one positive
      const std::uint32_t k = q_[0] + 1U;
      const std::uint32_t n = 2U * avg_x_ * dw_ + sw_ - 1U + k * den_ - dw_;
      avg_col_ = n / den_ - k;
      avg_rem_ = n % den_;
      // pixels which are left out are transparent
      while (avg_x_ < x) {
        (void)next();
        put(0U);
      }
      return;
    }
    // the last pixel, it may have ended in the next column, and the columns which are left out
    mix(avg_rem_);
    avg_x_   = x < sw_ ? x * dw_ / sw_ : dw_;
    avg_rem_ = x * dw_ - avg_x_ * sw_;
    mix();
  }
#endif


  /**
   * Reduce the source to a half, a quarter and so on of its size, as long as it is not smaller than the target.
   * For a decoder which can decode its image in a reduced size, the target is not changed
   * \param max Biggest reduction as a shift, 3 for an eighth
   * \return Reduction as a shift n, the source has the size (size + (1 << n) - 1) >> n
   */
  std::uint32_t reduce(std::uint32_t max)
  {
    std::uint32_t n = 0U;
    while ((n < max) && (((sw_ + (2U << n) - 1U) >> (n + 1U)) >= dw_) && (((sh_ + (2U << n) - 1U) >> (n + 1U)) >= dh_)) {
      ++n;
    }
    sw_ = (sw_ + (1U << n) - 1U) >> n;
    sh_ = (sh_ + (1U << n) - 1U) >> n;
    // cursor: one source pixel moves the target position by q_[0] + r_[0] / den_
    den_  = 2U * sw_;
    q_[0] = (2U * dw_) / den_;
    r_[0] = (2U * dw_) - q_[0] * den_;
    step_ = 0U;
    return n;
  }


  /**
   * Check if a part of the source is visible
   * \param left First column of the part
   * \param top First row of the part
   * \param right Column behind the part, may be outside of the source
   * \param bottom Row behind the part, may be outside of the source
   * \return False if all pixels of the part are scaled or clipped away
   */
  inline bool visible(std::uint32_t left, std::uint32_t top, std::uint32_t right, std::uint32_t bottom) const
  {
    const std::int32_t l = ox_ + static_cast<std::int32_t>(map(left, sw_, dw_));
    const std::int32_t r = ox_ + static_cast<std::int32_t>(map(right  < sw_ ? right  : sw_, sw_, dw_));
    const std::int32_t t = oy_ + static_cast<std::int32_t>(map(top, sh_, dh_));
    const std::int32_t b = oy_ + static_cast<std::int32_t>(map(bottom < sh_ ? bottom : sh_, sh_, dh_));
    return (l < r) && (t < b) && (l < box_.right) && (r > box_.left) && (t < box_.bottom) && (b > box_.top);
  }


  /**
   * Set the actual row
   * \param y Row of the source
   * \return True if the row is visible, false if it is scaled or clipped away
   */
  inline bool row(std::uint32_t y)
  {
#ifdef VICPIC_SUPPORT_SMOOTH
    if (avg_ && enter(y)) {
      return (y0_ < box_.bottom) && (y1_ > box_.top);
    }
#endif
    y0_ = oy_ + static_cast<std::int32_t>(map(y, sh_, dh_));
    y1_ = oy_ + static_cast<std::int32_t>(map(y + 1U, sh_, dh_));
    y0_ = y0_ > box_.top    ? y0_ : box_.top;
    y1_ = y1_ < box_.bottom ? y1_ : box_.bottom;
    return y0_ < y1_;
  }


  /**
   * Set the cursor to a pixel of the actual row, next() steps through the pixels from there
   * \param x Column of the source
   * \param step Columns of a step, 1 for adjacent pixels
   */
  inline void seek(std::uint32_t x, std::uint32_t step = 1U)
  {
#ifdef VICPIC_SUPPORT_SMOOTH
    if (avg_) {
      jump(x);
      return;
    }
#endif
    if (step != step_) {
      step_ = step;
      q_[1] = (2U * step * dw_) / den_;
      r_[1] = (2U * step * dw_) - q_[1] * den_;
    }
    if (sw_ == dw_) {
      pos_ = ox_ + static_cast<std::int32_t>(x);
      rem_ = sw_ - 1U;
    }
    else {
      const std::uint32_t n = 2U * x * dw_ + sw_ - 1U;
      const std::uint32_t q = n / den_;
      pos_ = ox_ + static_cast<std::int32_t>(q);
      rem_ = n - q * den_;
    }
  }


  /**
   * Take the pixel at the cursor as actual pixel and move the cursor one step
   * \return True if the pixel is visible, false if it is scaled or clipped away
   */
  inline bool next()
  {
#ifdef VICPIC_SUPPORT_SMOOTH
    if (avg_) {
      if (big_) {
        // scaled up: the target columns x0_ to x1_ of the pixel, the first pixel begins at the left and the last one
        // ends at the right of the target. The weight of the pixel in its first column is avg_w_ of 2 * dw_ and
        // goes on by den_ per column
        x0_       = avg_x_ ? static_cast<std::int32_t>(avg_col_) : 0;
        avg_w_    = avg_x_ ? den_ - 1U - avg_rem_ : 2U * dw_;
        avg_col_ += q_[0];
        avg_rem_ += r_[0];
        if (avg_rem_ >= den_) {
          avg_rem_ -= den_;
          ++avg_col_;
        }
        x1_ = static_cast<std::int32_t>(++avg_x_ < sw_ ? avg_col_ : dw_);
        // the pixel is mixed into the columns up to the center of the next pixel too
        return (ox_ + x0_ < box_.right) && (ox_ + x1_ + static_cast<std::int32_t>(q_[0]) >= box_.left);
      }
      if (avg_x_ != avg_col_) {
        // the last pixel has ended in this column
        mix(avg_rem_);
      }
      x0_       = ox_ + static_cast<std::int32_t>(avg_x_);
      avg_px_   = 0U;
      avg_w_    = sw_ - avg_rem_;
      avg_rem_ += dw_;
      if (avg_rem_ >= sw_) {
        avg_rem_ -= sw_;
        ++avg_x_;
      }
      else {
        avg_w_ = dw_;
      }
      // a pixel in the column left of the box may end in the box
      return (x0_ + 1 >= box_.left) && (x0_ < box_.right);
    }
#endif
    x0_   = pos_;
    x1_   = pos_ + static_cast<std::int32_t>(q_[0] + ((rem_ + r_[0]) >= den_ ? 1U : 0U));
    pos_ += static_cast<std::int32_t>(q_[1]);
    rem_ += r_[1];
    if (rem_ >= den_) {
      rem_ -= den_;
      ++pos_;
    }
    x0_ = x0_ > box_.left  ? x0_ : box_.left;
    x1_ = x1_ < box_.right ? x1_ : box_.right;
    return x0_ < x1_;
  }


  /**
   * Draw the actual pixel, it must be visible
   * \param color Color in ARGB format
   */
  inline void put(color_type color)
  {
#ifdef VICPIC_SUPPORT_SMOOTH
    if (avg_) {
      if (big_) {
        spread(color);
        return;
      }
      const std::uint32_t a = (color >> 24U) * avg_w_;
      avg_sum_[0] += a;
      avg_sum_[1] += ((color >> 16U) & 0xFFU) * a;
      avg_sum_[2] += ((color >>  8U) & 0xFFU) * a;
      avg_sum_[3] += (color & 0xFFU) * a;
      avg_px_      = color;
      return;
    }
#endif
    if (color >> 24U) {
      if ((x1_ - x0_ == 1) && (y1_ - y0_ == 1)) {
        out_.pixel(static_cast<std::int16_t>(x0_), static_cast<std::int16_t>(y0_), color);
      }
      else {
        const rect_type r = { static_cast<std::int16_t>(x0_), static_cast<std::int16_t>(y0_),
                              static_cast<std::int16_t>(x1_), static_cast<std::int16_t>(y1_) };
        out_.box(r, color);
      }
    }
  }

public:

  /**
   * Begin a new image
   * \param box Target box in device pixel, right and bottom are outside. Nothing is drawn outside of the box
   * \param scale Scale mode
   */
  void begin(const rect_type& box, scale_type scale = fit)
  {
    box_    = box;
    scale_  = scale;
    result_ = need_data;
    done_   = false;
    fill_   = 0U;
    need_   = 0U;
    skip_   = 0U;
#ifdef VICPIC_SUPPORT_SMOOTH
    avg_     = false;
    big_     = 0U;
    avg_top_ = avg_want_ = 0U;
#endif
    in_     = end_ = nullptr;
    info_.width = info_.height = 0U;
    info_.bpp   = 0U;
    info_.alpha = false;
    start();
  }


  /**
   * Decode the next packet of the image, the pixels are drawn as far as they are decoded
   * \param data Packet
   * \param len Length of the packet in bytes, any length
   * \return need_data if the image is not complete, complete if it is drawn, else the reason why the decoding
   *         is stopped. All data after the end of the image is ignored until the next begin()
   */
  result_type write(const std::uint8_t* data, std::size_t len)
  {
    if ((feed(data, len) != need_data) && !done_) {
      done_ = true;
      out_.done(result_);
    }
    return result_;
  }


  /**
   * Get the result of the image
   * \return Result like returned by write()
   */
  inline result_type result() const
  {
    return result_;
  }


  /**
   * Get the image information
   * \return Information, the width is 0 as long as the header of the image is not decoded
   */
  inline const info_type& info() const
  {
    return info_;
  }


  /**
   * Get the size of the RAM buffer which the image needs
   * \return Size in bytes for a buffer which is aligned to 4 byte, valid if the header of the image is decoded.
   *         With the row of an image which is scaled smoothly, which is not taken out of a smaller buffer
   */
  inline std::size_t ram_needed() const
  {
#ifdef VICPIC_SUPPORT_SMOOTH
    return need_ + avg_want_;
#else
    return need_;
#endif
  }
};


#ifdef VICPIC_SUPPORT_BMP

///////////////////////////////////////////////////////////////////////////////
// B M P
//
// Windows bitmap with 1, 2, 4, 8, 16, 24 or 32 bit per pixel, uncompressed, with bit fields or
// run length encoded, bottom up or top down. Also the bitmap of an icon, which has no file header
// but an AND mask behind the pixels.
// The pixels are drawn out of the stream, the RAM buffer takes the palette (4 byte per color)

class bmp : public decoder
{
  friend class ico;

  // states
  enum {
    st_header = 0,    // file header and information header
    st_palette,       // color table
    st_gap,           // bytes up to the pixels
    st_pixel,         // rows of pixels
    st_rle,           // run length encoded pixels
    st_store,         // icon: rows of pixels, they are stored until their mask is there
    st_mask           // icon: rows of the AND mask
  };

  // compressions
  enum {
    BI_RGB       = 0,
    BI_RLE8      = 1,
    BI_RLE4      = 2,
    BI_BITFIELDS = 3,
    BI_ALPHA     = 6
  };

  std::uint8_t    state_;         // state
  bool            icon_;          // bitmap of an icon
  bool            flip_;          // rows are bottom up
  bool            fields_;        // pixels are bit fields
  bool            sync_;          // RLE: cursor is at the actual position
  bool            visible_;       // RLE: actual row is visible
  bool            delta_;         // RLE: offset of a delta follows
  std::uint8_t    bpp_;           // bits per pixel
  std::uint8_t    unit_;          // bytes per pixel, 1 if a byte has several pixels
  std::uint8_t    shift_[4];      // bit fields: lowest bit of red, green, blue and alpha
  std::uint8_t    bits_[4];       // bit fields: number of bits of red, green, blue and alpha
  std::uint32_t   mask_[4];       // bit fields: masks of red, green, blue and alpha
  std::uint32_t   pos_;           // header: position in the file
  std::uint32_t   val_;           // header: last 4 bytes
  std::uint32_t   size_;          // header: size of the information header
  std::uint32_t   offset_;        // header: position of the pixels in the file
  std::uint32_t   compression_;   // header: compression
  std::uint32_t   width_;         // header: width
  std::uint32_t   height_;        // header: height, negative for top down
  std::uint32_t   colors_;        // colors of the palette in the file
  std::uint32_t   opaque_;        // alpha of a pixel without bit fields
  std::uint32_t   stride_;        // bytes of a row
  std::uint32_t   idx_;           // actual palette color or stored byte
  std::uint32_t   x_;             // actual column
  std::uint32_t   y_;             // actual row in the order of the file
  std::uint32_t   run_;           // RLE: pixels of the absolute run which are left
  color_type*     palette_;       // palette
  std::uint8_t*   store_;         // icon: stored rows


  /**
   * Get the size of the headers
   * \return Position in the file behind the information header and its bit fields
   */
  inline std::uint32_t header_size() const
  {
    return 14U + size_ + ((size_ != 40U) ? 0U : (compression_ == BI_BITFIELDS ? 12U : (compression_ == BI_ALPHA ? 16U : 0U)));
  }


  /**
   * Check the header and set the image up
   * \return need_data if the image is accepted
   */
  result_type header()
  {
    const bool          rle = (compression_ == BI_RLE8) || (compression_ == BI_RLE4);
    const std::uint32_t w   = width_;
    std::uint32_t       h   = height_;
    flip_ = true;
    if ((size_ != 12U) && (h & 0x80000000U)) {
      flip_ = false;
      h     = 0U - h;
    }
    h = icon_ ? h / 2U : h;
    if (!w || !h) {
      return corrupt;
    }
    if ((w > 65535U) || (h > 65535U) ||
        ((bpp_ != 1U) && (bpp_ != 2U) && (bpp_ != 4U) && (bpp_ != 8U) && (bpp_ != 16U) && (bpp_ != 24U) && (bpp_ != 32U))) {
      return unsupported;
    }
    fields_ = (compression_ == BI_BITFIELDS) || (compression_ == BI_ALPHA);
    if (fields_ ? ((bpp_ != 16U) && (bpp_ != 32U))
                : (rle ? (icon_ || !flip_ || (bpp_ != (compression_ == BI_RLE8 ? 8U : 4U))) : (compression_ != BI_RGB))) {
      return unsupported;
    }
#ifndef VICPIC_SUPPORT_RLE
    if (rle) {
      return unsupported;
    }
#endif
    if (!fields_) {
      // 16 bit has 5 bits per color, 24 and 32 bit are taken as they are, only an icon has alpha
      mask_[0] = 0x7C00U;
      mask_[1] = 0x03E0U;
      mask_[2] = 0x001FU;
      mask_[3] = 0U;
      fields_  = bpp_ == 16U;
      opaque_  = (icon_ && (bpp_ == 32U)) ? 0U : 0xFF000000U;
    }
    for (std::uint32_t i = 0U; i < 4U; ++i) {
      std::uint32_t m = mask_[i];
      shift_[i] = bits_[i] = 0U;
      for (; m && !(m & 1U); m >>= 1U) {
        ++shift_[i];
      }
      for (; m & 1U; m >>= 1U) {
        ++bits_[i];
      }
    }
    info_.width  = static_cast<std::uint16_t>(w);
    info_.height = static_cast<std::uint16_t>(h);
    info_.bpp    = bpp_;
    info_.alpha  = icon_ || (fields_ && bits_[3]);
    setup(w, h);
    unit_   = static_cast<std::uint8_t>(bpp_ <= 8U ? 1U : bpp_ / 8U);
    stride_ = ((w * bpp_ + 31U) >> 5U) << 2U;
    x_ = y_ = idx_ = run_ = 0U;
    sync_   = visible_ = delta_ = false;
    state_  = st_gap;
    if (bpp_ <= 8U) {
      // the palette has all colors of the bit depth, the colors which are not in the file are black
      const std::uint32_t n = 1U << bpp_;
      colors_  = (colors_ && (colors_ < n)) ? colors_ : n;
      palette_ = static_cast<color_type*>(alloc(n * sizeof(color_type)));
      if (!palette_) {
        return limit_ram;
      }
      for (std::uint32_t i = 0U; i < n; ++i) {
        palette_[i] = 0xFF000000U;
      }
      state_ = st_palette;
    }
    else if (colors_ > 256U) {
      return corrupt;
    }
    if (icon_ && (bpp_ < 32U) && (h <= 0x7FFFFFFFU / stride_)) {
      // an icon is transparent by its mask, which comes behind the pixels: they are stored if the RAM buffer
      // has the room, else the icon is drawn opaque
      store_ = static_cast<std::uint8_t*>(alloc(stride_ * h));
    }
#ifdef VICPIC_SUPPORT_SMOOTH
    average(0U, flip_);
#endif
    return need_data;
  }


  /**
   * Get the value of a pixel out of a row
   * \param p Row
   * \param x Column in the row
   * \return Value: the palette index or the bytes of the pixel
   */
  inline std::uint32_t raw(const std::uint8_t* p, std::uint32_t x) const
  {
    if (bpp_ <= 8U) {
      const std::uint32_t bit = x * bpp_;
      return (static_cast<std::uint32_t>(p[bit >> 3U]) >> (8U - bpp_ - (bit & 7U))) & ((1U << bpp_) - 1U);
    }
    std::uint32_t v = 0U;
    p += x * unit_;
    for (std::uint32_t i = unit_; i--;) {
      v = (v << 8U) | p[i];
    }
    return v;
  }


  /**
   * Get a channel of a pixel with bit fields, scaled to 8 bit
   * \param v Value of the pixel
   * \param i Channel: 0 red, 1 green, 2 blue, 3 alpha
   * \return Channel value, 0 to 255
   */
  inline std::uint32_t channel(std::uint32_t v, std::uint32_t i) const
  {
    const std::uint32_t n = bits_[i];
    std::uint32_t       c = (v & mask_[i]) >> shift_[i];
    if (n >= 8U) {
      return c >> (n - 8U);
    }
    // the bits are repeated to fill the byte
    c <<= 8U - n;
    for (std::uint32_t s = n; n && (s < 8U); s += n) {
      c |= c >> s;
    }
    return c & 0xFFU;
  }


  /**
   * Get the color of a pixel
   * \param v Value of the pixel
   * \return Color in ARGB format
   */
  inline color_type color(std::uint32_t v) const
  {
    if (bpp_ <= 8U) {
      return palette_[v];
    }
    if (!fields_) {
      return v | opaque_;
    }
    return ((bits_[3] ? channel(v, 3U) : 255U) << 24U) | (channel(v, 0U) << 16U) | (channel(v, 1U) << 8U) | channel(v, 2U);
  }


  /**
   * Set the actual row and the cursor
   * \param y Row in the order of the file
   * \param x Column
   * \return True if the row is visible
   */
  inline bool line(std::uint32_t y, std::uint32_t x = 0U)
  {
    if ((y < info_.height) && row(flip_ ? info_.height - 1U - y : y)) {
      seek(x);
      return true;
    }
    return false;
  }


#ifdef VICPIC_SUPPORT_RLE
  /**
   * Draw the next pixel of a run length encoded bitmap
   * \param v Palette index
   */
  inline void dot(std::uint32_t v)
  {
    if (!sync_) {
      sync_    = true;
      visible_ = line(y_, x_);
    }
    if (visible_ && (x_ < info_.width) && next()) {
      put(color(v));
    }
    ++x_;
  }


  /**
   * Decode the run length encoded pixels
   * \return need_data if the packet is used up, else the result of the image
   */
  result_type rle()
  {
    const std::uint32_t nibble = bpp_ == 4U ? 1U : 0U;
    for (;;) {
      if (!skip()) {
        return need_data;
      }
      if (y_ >= info_.height) {
        return complete;
      }
      if (run_) {
        // absolute run: a byte has one or two pixels
        const std::uint8_t* p = get(1U);
        if (!p) {
          return need_data;
        }
        for (std::uint32_t i = 0U; run_ && (i <= nibble); ++i, --run_) {
          dot(raw(p, i));
        }
        skip_ = run_ ? 0U : idx_;
        continue;
      }
      const std::uint8_t* p = get(2U);
      if (!p) {
        return need_data;
      }
      if (delta_) {
        delta_ = sync_ = false;
        x_    += p[0];
        y_    += p[1];
      }
      else if (p[0]) {
        // encoded run: the pixels of the second byte are repeated
        for (std::uint32_t i = 0U; i < p[0]; ++i) {
          dot(raw(p + 1U, i & nibble));
        }
      }
      else if (p[1] == 0U) {
        // end of line
        sync_ = false;
        x_    = 0U;
        ++y_;
      }
      else if (p[1] == 1U) {
        // end of bitmap
        return complete;
      }
      else if (p[1] == 2U) {
        delta_ = true;
      }
      else {
        // absolute run, its bytes are padded to a word: the padding is skipped behind the run
        run_ = p[1];
        idx_ = (nibble ? (run_ + 1U) / 2U : run_) & 1U;
      }
    }
  }
#endif

public:

  /**
   * ctor
   * \param out Output which draws the image
   * \param ram RAM buffer for the palette, may be nullptr for images without palette
   * \param ram_size Size of the RAM buffer in bytes
   */
  bmp(output& out, void* ram, std::size_t ram_size)
    : decoder(out, ram, ram_size)
    , icon_(false)
  {
    start();
  }

protected:

  virtual void start() override
  {
    state_ = st_header;
    pos_   = icon_ ? 14U : 0U;
    val_   = size_ = offset_ = compression_ = width_ = height_ = colors_ = 0U;
    bpp_   = 0U;
    mask_[0] = mask_[1] = mask_[2] = mask_[3] = 0U;
    palette_ = nullptr;
    store_   = nullptr;
  }


  virtual result_type parse() override
  {
    for (;;) {
      switch (state_) {
        case st_header :
          // the bytes are shifted through val_, a little endian field is complete with its last byte
          for (;;) {
            if (in_ == end_) {
              return need_data;
            }
            val_ = (val_ >> 8U) | (static_cast<std::uint32_t>(*in_++) << 24U);
            const bool core = size_ == 12U;
            switch (++pos_) {
              case  2U : if ((val_ >> 16U) != 0x4D42U) { return corrupt; } break;
              case 14U : offset_ = val_; break;
              case 18U : size_   = val_; if ((size_ != 12U) && ((size_ < 40U) || (size_ > 255U))) { return unsupported; } break;
              case 20U : if (core) { width_  = val_ >> 16U; } break;
              case 22U : if (core) { height_ = val_ >> 16U; } else { width_  = val_; } break;
              case 26U : if (core) { bpp_ = static_cast<std::uint8_t>(val_ >> 16U); } else { height_ = val_; } break;
              case 30U : bpp_ = static_cast<std::uint8_t>((val_ >> 24U) ? 0U : (val_ >> 16U)); break;
              case 34U : compression_ = val_; break;
              case 50U : colors_      = val_; break;
              case 58U : mask_[0]     = val_; break;
              case 62U : mask_[1]     = val_; break;
              case 66U : mask_[2]     = val_; break;
              case 70U : mask_[3]     = val_; break;
              default  : break;
            }
            if ((pos_ >= 18U) && (pos_ == header_size())) {
              break;
            }
          }
          {
            const result_type r = header();
            if (r != need_data) {
              return r;
            }
          }
          break;

        case st_palette :
          // color table, blue green red and a reserved byte which the first bitmap version doesn't have
          for (const std::uint32_t n = size_ == 12U ? 3U : 4U; idx_ < colors_; ++idx_, pos_ += n) {
            const std::uint8_t* p = get(n);
            if (!p) {
              return need_data;
            }
            palette_[idx_] = 0xFF000000U | (static_cast<std::uint32_t>(p[2]) << 16U) | (static_cast<std::uint32_t>(p[1]) << 8U) | p[0];
          }
          idx_   = 0U;
          state_ = st_gap;
          break;

        case st_gap :
          if (!skip_ && !idx_) {
            // a file has the position of its pixels, an icon has them behind the palette
            idx_  = 1U;
            skip_ = icon_ ? (bpp_ > 8U ? colors_ * 4U : 0U) : (offset_ > pos_ ? offset_ - pos_ : 0U);
          }
          if (!skip()) {
            return need_data;
          }
          idx_   = 0U;
          state_ = static_cast<std::uint8_t>(store_ ? st_store : (((compression_ == BI_RLE8) || (compression_ == BI_RLE4)) ? st_rle : st_pixel));
          break;

        case st_store :
          for (const std::uint32_t n = stride_ * info_.height; idx_ < n; ++idx_) {
            if (in_ == end_) {
              return need_data;
            }
            store_[idx_] = *in_++;
          }
          state_ = st_mask;
          break;

        case st_rle :
#ifdef VICPIC_SUPPORT_RLE
          return rle();
#else
          return unsupported;
#endif

        default :
          // rows of pixels, or rows of the mask with one bit per pixel: a set bit is transparent
          {
            const bool          mask   = state_ == st_mask;
            const std::uint32_t bits   = mask ? 1U : bpp_;
            const std::uint32_t stride = ((info_.width * bits + 31U) >> 5U) << 2U;
            const std::uint32_t count  = bits <= 8U ? 8U / bits : 1U;
            for (;;) {
              if (!skip()) {
                return need_data;
              }
              if (y_ == info_.height) {
                return complete;
              }
              if (!x_ && !line(y_)) {
                // the row is not visible
                skip_ = stride;
                ++y_;
                continue;
              }
              const std::uint8_t* stored = store_ + (mask ? stride_ * y_ : 0U);
              while (x_ < info_.width) {
                const std::uint8_t* p = get(mask ? 1U : unit_);
                if (!p) {
                  return need_data;
                }
                for (std::uint32_t i = 0U; (i < count) && (x_ < info_.width); ++i, ++x_) {
                  if (next()) {
                    // a pixel which the mask takes away is a transparent one
                    put(!mask ? color(raw(p, i)) : (((static_cast<std::uint32_t>(p[0]) << i) & 0x80U) ? 0U : color(raw(stored, x_))));
                  }
                }
              }
              skip_ = stride - ((info_.width * bits + 7U) >> 3U);
              x_    = 0U;
              ++y_;
            }
          }
      }
    }
  }
};

#endif  // VICPIC_SUPPORT_BMP


#if defined(VICPIC_SUPPORT_PNG) || defined(VICPIC_SUPPORT_JPEG)

namespace detail {


/**
 * Read a big endian value of 16 bit
 * \param p Bytes
 * \return Value
 */
inline std::uint32_t be16(const std::uint8_t* p)
{
  return (static_cast<std::uint32_t>(p[0]) << 8U) | p[1];
}


/**
 * Read a big endian value of 32 bit
 * \param p Bytes
 * \return Value
 */
inline std::uint32_t be32(const std::uint8_t* p)
{
  return (be16(p) << 16U) | be16(p + 2U);
}

} // namespace detail

#endif


#ifdef VICPIC_SUPPORT_PNG

namespace detail {


///////////////////////////////////////////////////////////////////////////////
// I N F L A T E
//
// Decompressor for a zlib stream (RFC 1950 and 1951), which can stop at any byte of its input.
// The output is written into a window, which is a ring buffer as big as the longest distance that the
// stream can have: the window size of its header, or the size of the uncompressed data if that is smaller.
// A Huffman code is decoded by a lookup table for its first bits, longer codes are rare and decoded
// bit by bit out of the canonical order of the symbols (like puff of zlib does)

class inflate
{
public:

  enum {
    LIT_BITS   = VICPIC_CFG_PNG_HUFF_LUT_BITS,    // index bits of the lookup table for literals and lengths
    DIST_BITS  = 7,                               // index bits of the lookup table for distances and code lengths
    TABLE_SIZE = ((1 << LIT_BITS) + 288 + (1 << DIST_BITS) + 32) * 2 + 320    // RAM of the tables in bytes
  };

private:

  // states
  enum {
    st_header = 0,    // header of the zlib stream
    st_block,         // header of a block
    st_stored,        // length of a stored block
    st_copy,          // bytes of a stored block
    st_table,         // sizes of the dynamic tables
    st_codelen,       // code lengths of the code length code
    st_lens,          // code lengths of the literal / length and distance codes
    st_symbol,        // literal, length or end of block
    st_dist,          // distance code
    st_extra,         // extra bits of the distance
    st_match,         // bytes of a match
    st_check,         // checksum behind the last block
    st_done           // end of the stream
  };

  // Huffman table
  typedef struct tag_huff_type {
    std::uint16_t* fast;        // lookup by the next bits: (symbol << 4) | length, 0 for a longer code
    std::uint16_t* symbol;      // symbols in the order of their codes
    std::uint16_t  count[16];   // number of codes of every length
    std::uint8_t   bits;        // index bits of the lookup
  } huff_type;

  // bit reader, the first bit of the stream is the lowest bit
  typedef struct tag_reader_type {
    const std::uint8_t* in;     // next byte of the input
    const std::uint8_t* end;    // end of the input
    std::uint32_t       bits;   // bit buffer
    std::uint32_t       count;  // bits in the buffer

    // fill the buffer, it has more than 24 bits if the input has them
    inline void fill()
    {
      while ((count <= 24U) && (in < end)) {
        bits  |= static_cast<std::uint32_t>(*in++) << count;
        count += 8U;
      }
    }

    // fill the buffer and check for n bits
    inline bool need(std::uint32_t n)
    {
      fill();
      return count >= n;
    }

    // remove n bits, 0 to 31
    inline void drop(std::uint32_t n)
    {
      bits >>= n;
      count -= n;
    }

    // get and remove n bits, 0 to 16
    inline std::uint32_t take(std::uint32_t n)
    {
      const std::uint32_t v = bits & ((1U << n) - 1U);
      drop(n);
      return v;
    }
  } reader_type;

  huff_type       literal_;     // table of the literals and lengths
  huff_type       distance_;    // table of the distances, and of the code lengths while the tables are read
  std::uint8_t*   lens_;        // code lengths of the tables which are read
  std::uint8_t*   window_;      // window
  std::uint32_t   capacity_;    // room for the window in bytes
  std::uint32_t   limit_;       // size of the uncompressed data, or more
  std::uint32_t   size_;        // size of the window, 0 until the header is read
  std::uint32_t   pos_;         // write position in the window
  std::uint32_t   filled_;      // bytes of the window which are written
  std::uint32_t   bits_;        // bit buffer
  std::uint32_t   count_;       // bits in the bit buffer
  std::uint32_t   length_;      // bytes of the stored block or of the match which are left
  std::uint32_t   offset_;      // distance of the match
  std::uint32_t   idx_;         // index of the code length which is read
  std::uint32_t   nlen_;        // number of literal / length codes
  std::uint32_t   ndist_;       // number of distance codes
  std::uint32_t   ncode_;       // number of code length codes
  std::uint32_t   s1_;          // checksum: sum of the bytes
  std::uint32_t   s2_;          // checksum: sum of the sums
  std::uint32_t   check_;       // checksum of the stream
  std::uint8_t    state_;       // state
  std::uint8_t    sym_;         // distance code which waits for its extra bits
  bool            last_;        // actual block is the last


  /**
   * Build a Huffman table out of code lengths
   * \param h Table
   * \param len Code lengths of the symbols, 0 for a symbol without code
   * \param n Number of symbols
   * \return False if the lengths are no valid code
   */
  static bool build(huff_type& h, const std::uint8_t* len, std::uint32_t n)
  {
    std::uint16_t offs[16];
    for (std::uint32_t i = 0U; i < 16U; ++i) {
      h.count[i] = 0U;
    }
    for (std::uint32_t i = 0U; i < n; ++i) {
      ++h.count[len[i]];
    }
    h.count[0] = 0U;
    // more codes than a length has are not valid, less are accepted
    std::int32_t left = 1;
    offs[1] = 0U;
    for (std::uint32_t i = 1U; i < 16U; ++i) {
      left = left * 2 - h.count[i];
      if (left < 0) {
        return false;
      }
      if (i < 15U) {
        offs[i + 1U] = static_cast<std::uint16_t>(offs[i] + h.count[i]);
      }
    }
    for (std::uint32_t i = 0U; i < n; ++i) {
      if (len[i]) {
        h.symbol[offs[len[i]]++] = static_cast<std::uint16_t>(i);
      }
    }
    // lookup: a code is in the stream with its first bit at the lowest bit, so it is reversed
    const std::uint32_t size = 1U << h.bits;
    for (std::uint32_t i = 0U; i < size; ++i) {
      h.fast[i] = 0U;
    }
    std::uint32_t code = 0U, idx = 0U;
    for (std::uint32_t l = 1U; l <= h.bits; ++l, code <<= 1U) {
      for (std::uint32_t c = h.count[l]; c; --c, ++code, ++idx) {
        std::uint32_t rev = 0U;
        for (std::uint32_t i = 0U; i < l; ++i) {
          rev |= ((code >> i) & 1U) << (l - 1U - i);
        }
        for (; rev < size; rev += 1U << l) {
          h.fast[rev] = static_cast<std::uint16_t>((static_cast<std::uint32_t>(h.symbol[idx]) << 4U) | l);
        }
      }
    }
    return true;
  }


  /**
   * Decode the next symbol, its bits are not removed
   * \param h Table
   * \param br Bit reader
   * \param len Length of the code in bits. The symbol is valid only if the reader has that many bits
   * \return Symbol, -1 if there's no such code
   */
  static inline std::int32_t decode(const huff_type& h, const reader_type& br, std::uint32_t& len)
  {
    const std::uint32_t e = h.fast[br.bits & ((1U << h.bits) - 1U)];
    if (e) {
      len = e & 15U;
      return static_cast<std::int32_t>(e >> 4U);
    }
    std::int32_t  code = 0, first = 0, index = 0;
    std::uint32_t bits = br.bits;
    for (len = 1U; len <= 15U; ++len, bits >>= 1U) {
      const std::int32_t count = h.count[len];
      code |= static_cast<std::int32_t>(bits & 1U);
      if (code - count < first) {
        return h.symbol[index + (code - first)];
      }
      index += count;
      first  = (first + count) * 2;
      code  *= 2;
    }
    // no code: not valid if all bits were there, else the missing bits are needed
    return br.count >= 15U ? -1 : 0;
  }


  /**
   * Decompress until the input is used up, the window is full or the stream ends
   * \param br Bit reader
   * \param pos Write position in the window
   * \return need_data, complete at the end of the stream, else the error
   */
  inline result_type work(reader_type& br, std::uint32_t& pos)
  {
    // base values and extra bits of the length and distance codes
    static const std::uint16_t LEN_BASE[29]   = { 3U, 4U, 5U, 6U, 7U, 8U, 9U, 10U, 11U, 13U, 15U, 17U, 19U, 23U, 27U, 31U, 35U, 43U, 51U, 59U,
                                                  67U, 83U, 99U, 115U, 131U, 163U, 195U, 227U, 258U };
    static const std::uint8_t  LEN_EXTRA[29]  = { 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 1U, 1U, 1U, 1U, 2U, 2U, 2U, 2U, 3U, 3U, 3U, 3U,
                                                  4U, 4U, 4U, 4U, 5U, 5U, 5U, 5U, 0U };
    static const std::uint16_t DIST_BASE[30]  = { 1U, 2U, 3U, 4U, 5U, 7U, 9U, 13U, 17U, 25U, 33U, 49U, 65U, 97U, 129U, 193U, 257U, 385U, 513U, 769U,
                                                  1025U, 1537U, 2049U, 3073U, 4097U, 6145U, 8193U, 12289U, 16385U, 24577U };
    static const std::uint8_t  DIST_EXTRA[30] = { 0U, 0U, 0U, 0U, 1U, 1U, 2U, 2U, 3U, 3U, 4U, 4U, 5U, 5U, 6U, 6U, 7U, 7U, 8U, 8U,
                                                  9U, 9U, 10U, 10U, 11U, 11U, 12U, 12U, 13U, 13U };
    // order of the code lengths of the code length code
    static const std::uint8_t  ORDER[19]      = { 16U, 17U, 18U, 0U, 8U, 7U, 9U, 6U, 10U, 5U, 11U, 4U, 12U, 3U, 13U, 2U, 14U, 1U, 15U };

    const std::uint32_t base = pos;
    std::uint32_t       len;
    std::int32_t        sym;
    for (;;) {
      switch (state_) {
        case st_header :
          if (!br.need(16U)) {
            return need_data;
          }
          {
            const std::uint32_t cmf = br.take(8U), flg = br.take(8U);
            if (((cmf & 15U) != 8U) || ((cmf >> 4U) > 7U) || (((cmf << 8U) | flg) % 31U) || (flg & 0x20U)) {
              return corrupt;
            }
            size_ = 1U << ((cmf >> 4U) + 8U);
            size_ = size_ < limit_ ? size_ : limit_;
            if (size_ > capacity_) {
              return limit_ram;
            }
          }
          state_ = st_block;
          break;

        case st_block :
          if (last_) {
            br.drop(br.count & 7U);
            state_ = st_check;
            break;
          }
          if (!br.need(3U)) {
            return need_data;
          }
          last_ = br.take(1U) != 0U;
          switch (br.take(2U)) {
            case 0U :
              br.drop(br.count & 7U);
              state_ = st_stored;
              break;
            case 1U :
              // fixed tables
              for (std::uint32_t i = 0U; i < 318U; ++i) {
                lens_[i] = static_cast<std::uint8_t>(i < 144U ? 8U : (i < 256U ? 9U : (i < 280U ? 7U : (i < 288U ? 8U : 5U))));
              }
              build(literal_, lens_, 288U);
              build(distance_, lens_ + 288U, 30U);
              state_ = st_symbol;
              break;
            case 2U :
              state_ = st_table;
              break;
            default :
              return corrupt;
          }
          break;

        case st_stored :
          if (!br.need(32U)) {
            return need_data;
          }
          length_ = br.take(16U);
          if (br.take(16U) != (length_ ^ 0xFFFFU)) {
            return corrupt;
          }
          state_ = st_copy;
          break;

        case st_copy :
          for (; length_; --length_) {
            if (pos == size_) {
              return need_data;
            }
            if (br.count) {
              window_[pos++] = static_cast<std::uint8_t>(br.take(8U));
            }
            else if (br.in < br.end) {
              window_[pos++] = *br.in++;
            }
            else {
              return need_data;
            }
          }
          state_ = st_block;
          break;

        case st_table :
          if (!br.need(14U)) {
            return need_data;
          }
          nlen_  = br.take(5U) + 257U;
          ndist_ = br.take(5U) + 1U;
          ncode_ = br.take(4U) + 4U;
          if ((nlen_ > 286U) || (ndist_ > 30U)) {
            return corrupt;
          }
          for (std::uint32_t i = 0U; i < 19U; ++i) {
            lens_[i] = 0U;
          }
          idx_   = 0U;
          state_ = st_codelen;
          break;

        case st_codelen :
          for (; idx_ < ncode_; ++idx_) {
            if (!br.need(3U)) {
              return need_data;
            }
            lens_[ORDER[idx_]] = static_cast<std::uint8_t>(br.take(3U));
          }
          // the code length code is built in the table of the distances, which is not in use now
          if (!build(distance_, lens_, 19U)) {
            return corrupt;
          }
          idx_   = 0U;
          state_ = st_lens;
          break;

        case st_lens :
          while (idx_ < nlen_ + ndist_) {
            br.fill();
            sym = decode(distance_, br, len);
            if (sym < 0) {
              return corrupt;
            }
            // 16 repeats the last length, 17 and 18 repeat a length of 0
            const std::uint32_t extra = sym < 16 ? 0U : (sym == 16 ? 2U : (sym == 17 ? 3U : 7U));
            if (len + extra > br.count) {
              return need_data;
            }
            br.drop(len);
            std::uint32_t n = 1U, v = static_cast<std::uint32_t>(sym);
            if (sym >= 16) {
              n = br.take(extra) + (sym == 18 ? 11U : 3U);
              v = 0U;
              if (sym == 16) {
                if (!idx_) {
                  return corrupt;
                }
                v = lens_[idx_ - 1U];
              }
              if (idx_ + n > nlen_ + ndist_) {
                return corrupt;
              }
            }
            for (; n; --n) {
              lens_[idx_++] = static_cast<std::uint8_t>(v);
            }
          }
          if (!lens_[256] || !build(literal_, lens_, nlen_) || !build(distance_, lens_ + nlen_, ndist_)) {
            return corrupt;
          }
          state_ = st_symbol;
          break;

        case st_symbol :
          for (;;) {
            br.fill();
            sym = decode(literal_, br, len);
            if (sym < 0) {
              return corrupt;
            }
            if (sym < 256) {
              // literal
              if ((len > br.count) || (pos == size_)) {
                return need_data;
              }
              br.drop(len);
              window_[pos++] = static_cast<std::uint8_t>(sym);
              continue;
            }
            if (sym > 285) {
              return corrupt;
            }
            const std::uint32_t extra = sym == 256 ? 0U : LEN_EXTRA[sym - 257];
            if (len + extra > br.count) {
              return need_data;
            }
            br.drop(len);
            if (sym == 256) {
              state_ = st_block;
            }
            else {
              length_ = LEN_BASE[sym - 257] + br.take(extra);
              state_  = st_dist;
            }
            break;
          }
          break;

        case st_dist :
          br.fill();
          sym = decode(distance_, br, len);
          if ((sym < 0) || (sym > 29)) {
            return corrupt;
          }
          if (len > br.count) {
            return need_data;
          }
          br.drop(len);
          sym_   = static_cast<std::uint8_t>(sym);
          state_ = st_extra;
          break;

        case st_extra :
          if (!br.need(DIST_EXTRA[sym_])) {
            return need_data;
          }
          offset_ = DIST_BASE[sym_] + br.take(DIST_EXTRA[sym_]);
          if ((offset_ > size_) || (offset_ > filled_ + (pos - base))) {
            return corrupt;
          }
          state_ = st_match;
          break;

        case st_match :
          for (std::uint32_t src = pos >= offset_ ? pos - offset_ : pos + size_ - offset_; length_; --length_) {
            if (pos == size_) {
              return need_data;
            }
            window_[pos++] = window_[src];
            src = (src + 1U == size_) ? 0U : src + 1U;
          }
          state_ = st_symbol;
          break;

        case st_check :
          if (!br.need(32U)) {
            return need_data;
          }
          check_  = br.take(8U) << 24U;
          check_ |= br.take(8U) << 16U;
          check_ |= br.take(8U) << 8U;
          check_ |= br.take(8U);
          state_  = st_done;
          break;

        default :
          return complete;
      }
    }
  }

public:

  /**
   * Start a new stream
   * \param tables RAM for the tables, TABLE_SIZE bytes which are aligned to 2 byte
   * \param window RAM for the window
   * \param capacity Size of the RAM for the window in bytes
   * \param limit Size of the uncompressed data in bytes, the window is not bigger than that
   */
  void init(void* tables, std::uint8_t* window, std::size_t capacity, std::uint32_t limit)
  {
    literal_.fast    = static_cast<std::uint16_t*>(tables);
    literal_.symbol  = literal_.fast + (1U << LIT_BITS);
    literal_.bits    = static_cast<std::uint8_t>(LIT_BITS);
    distance_.fast   = literal_.symbol + 288U;
    distance_.symbol = distance_.fast + (1U << DIST_BITS);
    distance_.bits   = static_cast<std::uint8_t>(DIST_BITS);
    lens_     = reinterpret_cast<std::uint8_t*>(distance_.symbol + 32U);
    window_   = window;
    capacity_ = capacity < 32768U ? static_cast<std::uint32_t>(capacity) : 32768U;
    limit_    = limit;
    size_     = pos_ = filled_ = bits_ = count_ = length_ = offset_ = idx_ = nlen_ = ndist_ = ncode_ = s2_ = check_ = 0U;
    s1_       = 1U;
    state_    = st_header;
    sym_      = 0U;
    last_     = false;
  }


  /**
   * Get the size of the window
   * \return Size in bytes, 0 as long as the header of the stream is not read
   */
  inline std::uint32_t size() const
  {
    return size_;
  }


  /**
   * Decompress the next input
   * \param in Input, moved behind the bytes which are used
   * \param end End of the input
   * \param from Offset of the first byte in the window which is written by this call
   * \param to Offset behind the last byte in the window which is written by this call
   * \return need_data if the stream goes on: the input is used up, or the window is full and the next call
   *         starts at its begin again. complete at the end of the stream, else the error
   */
  result_type run(const std::uint8_t*& in, const std::uint8_t* end, std::uint32_t& from, std::uint32_t& to)
  {
    // the reader and the position are local, so they are kept in registers
    reader_type   br  = { in, end, bits_, count_ };
    std::uint32_t pos = pos_ == size_ ? 0U : pos_;
    from = pos;
    result_type r = work(br, pos);
#ifdef VICPIC_SUPPORT_CRC
    // Adler-32 of the output, the sums need the modulo after 5552 bytes at the latest
    for (std::uint32_t i = from; i < pos;) {
      for (const std::uint32_t e = pos - i < 5552U ? pos : i + 5552U; i < e; ++i) {
        s1_ += window_[i];
        s2_ += s1_;
      }
      s1_ %= 65521U;
      s2_ %= 65521U;
    }
    if ((r == complete) && (check_ != ((s2_ << 16U) | s1_))) {
      r = corrupt;
    }
#endif
    filled_ = filled_ + (pos - from) < size_ ? filled_ + (pos - from) : size_;
    in      = br.in;
    bits_   = br.bits;
    count_  = br.count;
    pos_    = pos;
    to      = pos;
    return r;
  }
};


} // namespace detail


///////////////////////////////////////////////////////////////////////////////
// P N G
//
// Portable Network Graphics: all color types and bit depths, palette and color key transparency,
// Adam7 interlace. Samples of 16 bit are reduced to 8 bit, ancillary chunks but tRNS are skipped.
// An interlaced image is drawn pass by pass, every pixel at its final position.
// The RAM buffer takes the window of the decompressor, one row of the image, 2.3 KB of tables
// and the palette. The window has 32 KB, or the size of the uncompressed image if that is smaller

class png : public decoder
{
  friend class ico;

  // states
  enum {
    st_signature = 0,   // signature of the file
    st_chunk,           // length and type of a chunk
    st_ihdr,            // image header
    st_plte,            // palette
    st_trns,            // transparency
    st_idat,            // compressed image data
    st_skip,            // rest of a chunk
    st_crc              // checksum of a chunk
  };

  // chunk types
  enum {
    IHDR = 0x49484452,
    PLTE = 0x504C5445,
    TRNS = 0x74524E53,
    IDAT = 0x49444154,
    IEND = 0x49454E44
  };

  enum {
    PASS_NONE = 7,      // pass of an image which is not interlaced
    PASS_END  = 8,      // all passes are done
    NO_FILTER = 0xFF    // the filter type of the row is not read
  };

  detail::inflate inflate_;       // decompressor
  std::uint8_t    state_;         // state
  std::uint8_t    depth_;         // bits per sample
  std::uint8_t    type_;          // color type: 0 gray, 2 RGB, 3 palette, 4 gray with alpha, 6 RGB with alpha
  std::uint8_t    bpp_;           // bytes per pixel, at least 1
  std::uint8_t    pass_;          // actual pass
  std::uint8_t    filter_;        // filter type of the actual row
  std::uint8_t    ring_pos_;      // Paeth filter: position in the ring
  std::uint8_t    ring_[8];       // Paeth filter: the last bytes of the row above
  std::uint8_t    geo_[4];        // actual pass: first column, column step, first row, row step
  bool            interlace_;     // image is interlaced
  bool            header_;        // header is read
  bool            data_;          // image data has begun
  bool            ended_;         // image data is decompressed completely
  bool            sized_;         // size of the window is known
  bool            keyed_;         // image has a transparent color
  std::uint16_t   key_[3];        // transparent color
  std::uint32_t   chunk_;         // type of the actual chunk
  std::uint32_t   left_;          // bytes of the actual chunk which are left
  std::uint32_t   crc_;           // checksum of the actual chunk
  std::uint32_t   idx_;           // actual palette entry
  std::uint32_t   worst_;         // biggest size of the window
  std::uint32_t   pw_;            // actual pass: pixels of a row
  std::uint32_t   ph_;            // actual pass: rows
  std::uint32_t   py_;            // actual pass: row
  std::uint32_t   rowbytes_;      // actual pass: bytes of a row
  std::uint32_t   col_;           // actual row: bytes which are read
  std::uint8_t*   line_;          // actual row, it has the row above until it is read. 8 zero bytes are in front of it
  std::uint8_t*   window_;        // window of the decompressor
  color_type*     palette_;       // palette


  /**
   * Add bytes to the checksum of the chunk
   * \param p Bytes
   * \param n Number of bytes
   */
  inline void crc(const std::uint8_t* p, std::size_t n)
  {
#ifdef VICPIC_SUPPORT_CRC
    // CRC-32 with a table of 16 values, a nibble at a time
    static const std::uint32_t TABLE[16] = { 0x00000000U, 0x1DB71064U, 0x3B6E20C8U, 0x26D930ACU, 0x76DC4190U, 0x6B6B51F4U, 0x4DB26158U, 0x5005713CU,
                                             0xEDB88320U, 0xF00F9344U, 0xD6D6A3E8U, 0xCB61B38CU, 0x9B64C2B0U, 0x86D3D2D4U, 0xA00AE278U, 0xBDBDF21CU };
    std::uint32_t c = crc_;
    for (; n; --n) {
      c ^= *p++;
      c  = (c >> 4U) ^ TABLE[c & 15U];
      c  = (c >> 4U) ^ TABLE[c & 15U];
    }
    crc_ = c;
#else
    (void)p; (void)n;
#endif
  }


  /**
   * Get the geometry of a pass
   * \param pass Pass, 0 to 6 of an interlaced image or PASS_NONE
   * \return First column, column step, first row and row step
   */
  static inline const std::uint8_t* geometry(std::uint32_t pass)
  {
    static const std::uint8_t ADAM7[8][4] = { { 0U, 8U, 0U, 8U }, { 4U, 8U, 0U, 8U }, { 0U, 4U, 4U, 8U }, { 2U, 4U, 0U, 4U },
                                              { 0U, 2U, 2U, 4U }, { 1U, 2U, 0U, 2U }, { 0U, 1U, 1U, 2U }, { 0U, 1U, 0U, 1U } };
    return ADAM7[pass];
  }


  /**
   * Get the size of a pass in one direction
   * \param size Size of the image
   * \param first First column or row of the pass
   * \param step Column or row step of the pass
   * \return Columns or rows of the pass
   */
  static inline std::uint32_t pass_size(std::uint32_t size, std::uint32_t first, std::uint32_t step)
  {
    return size > first ? (size - first + step - 1U) / step : 0U;
  }


  /**
   * Get the bytes of a row
   * \param pixels Pixels of the row
   * \return Bytes
   */
  inline std::uint32_t row_size(std::uint32_t pixels) const
  {
    static const std::uint8_t CHANNELS[7] = { 1U, 0U, 3U, 1U, 2U, 0U, 4U };
    return (pixels * CHANNELS[type_] * depth_ + 7U) >> 3U;
  }


  /**
   * Get the pass which follows a pass
   * \param pass Pass
   * \return Next pass, PASS_END behind the last one
   */
  inline std::uint32_t next_pass(std::uint32_t pass) const
  {
    if (interlace_ && (pass < 6U)) {
      return pass + 1U;
    }
    return PASS_END;
  }


  /**
   * Start a pass, passes without pixels are left out
   * \param pass Pass
   */
  void start_pass(std::uint32_t pass)
  {
    for (; pass < PASS_END; pass = next_pass(pass)) {
      const std::uint8_t* g = geometry(pass);
      pw_ = pass_size(info_.width,  g[0], g[1]);
      ph_ = pass_size(info_.height, g[2], g[3]);
      if (pw_ && ph_) {
        // the row above the first row is zero
        rowbytes_ = row_size(pw_);
        for (std::uint32_t i = 0U; i < rowbytes_; ++i) {
          line_[i] = 0U;
        }
        geo_[0] = g[0];
        geo_[1] = g[1];
        geo_[2] = g[2];
        geo_[3] = g[3];
        py_     = 0U;
        filter_ = NO_FILTER;
        break;
      }
    }
    pass_ = static_cast<std::uint8_t>(pass);
  }


  /**
   * Check the image header and set the image up
   * \param p Data of the IHDR chunk
   * \return need_data if the image is accepted
   */
  result_type header(const std::uint8_t* p)
  {
    const std::uint32_t w = detail::be32(p), h = detail::be32(p + 4U);
    depth_     = p[8];
    type_      = p[9];
    interlace_ = p[12] != 0U;
    // 1, 2 and 4 bit are for gray and palette only, 16 bit is not for palette
    if (!w || !h || (w > 0x7FFFFFFFU) || (h > 0x7FFFFFFFU) || p[10] || p[11] || (p[12] > 1U) ||
        ((type_ != 0U) && (type_ != 2U) && (type_ != 3U) && (type_ != 4U) && (type_ != 6U)) ||
        ((depth_ != 1U) && (depth_ != 2U) && (depth_ != 4U) && (depth_ != 8U) && (depth_ != 16U)) ||
        ((depth_ < 8U) && (type_ != 0U) && (type_ != 3U)) || ((depth_ == 16U) && (type_ == 3U))) {
      return corrupt;
    }
    if ((w > 65535U) || (h > 65535U)) {
      return unsupported;
    }
#ifndef VICPIC_SUPPORT_INTERLACE
    if (interlace_) {
      return unsupported;
    }
#endif
    info_.width  = static_cast<std::uint16_t>(w);
    info_.height = static_cast<std::uint16_t>(h);
    info_.bpp    = static_cast<std::uint8_t>(row_size(8U));
    info_.alpha  = (type_ == 4U) || (type_ == 6U);
    bpp_         = static_cast<std::uint8_t>(info_.bpp < 8U ? 1U : info_.bpp / 8U);
    setup(w, h);

    // size of the uncompressed image: a filter byte and the pixels of every row, more than a window is not of interest
    const std::uint32_t first = interlace_ ? 0U : static_cast<std::uint32_t>(PASS_NONE);
    std::uint32_t       raw   = 0U;
    for (std::uint32_t i = first; i < PASS_END; i = next_pass(i)) {
      const std::uint8_t* g     = geometry(i);
      const std::uint32_t count = pass_size(h, g[2], g[3]), size = row_size(pass_size(w, g[0], g[1])) + 1U;
      raw = (size == 1U) ? raw : ((count > (32768U - raw) / size) ? 32768U : raw + count * size);
    }
    worst_ = raw;

    // RAM: the palette, the row behind 8 zero bytes, the tables and the window
    palette_ = nullptr;
    if (type_ == 3U) {
      palette_ = static_cast<color_type*>(alloc((static_cast<std::size_t>(1U) << depth_) * sizeof(color_type)));
      for (std::uint32_t i = 0U; palette_ && (i < (1U << depth_)); ++i) {
        palette_[i] = 0xFF000000U;
      }
    }
    line_ = static_cast<std::uint8_t*>(alloc(8U + row_size(w)));
    void* const tables = alloc(detail::inflate::TABLE_SIZE);
    if (!interlace_) {
      average(worst_);
    }
    std::size_t capacity;
    window_ = rest(capacity);
    (void)alloc(worst_);
    if (!line_ || !tables || ((type_ == 3U) && !palette_)) {
      return limit_ram;
    }
    for (std::uint32_t i = 0U; i < 8U; ++i) {
      *line_++ = 0U;
    }
    inflate_.init(tables, window_, capacity, raw);
    start_pass(first);
    return need_data;
  }


  /**
   * Remove the filter of the next bytes of the actual row
   * \param p Filtered bytes
   * \param n Number of bytes
   */
  inline void unfilter(const std::uint8_t* p, std::uint32_t n)
  {
    std::uint8_t*       d = line_ + col_;       // the bytes of the row above, they get the bytes of the actual row
    const std::uint8_t* a = d - bpp_;           // the bytes of the pixel to the left
    switch (filter_) {
      case 0U :
        for (std::uint32_t i = 0U; i < n; ++i) {
          d[i] = p[i];
        }
        break;
      case 1U :
        // sub
        for (std::uint32_t i = 0U; i < n; ++i) {
          d[i] = static_cast<std::uint8_t>(p[i] + a[i]);
        }
        break;
      case 2U :
        // up
        for (std::uint32_t i = 0U; i < n; ++i) {
          d[i] = static_cast<std::uint8_t>(p[i] + d[i]);
        }
        break;
      case 3U :
        // average
        for (std::uint32_t i = 0U; i < n; ++i) {
          d[i] = static_cast<std::uint8_t>(p[i] + ((static_cast<std::uint32_t>(a[i]) + d[i]) >> 1U));
        }
        break;
      default :
        // Paeth: the nearest of left, above and upper left. The byte upper left is overwritten yet, the ring has it
        for (std::uint32_t i = 0U; i < n; ++i) {
          const std::int32_t left = a[i], up = d[i], ul = ring_[ring_pos_];
          const std::int32_t pa = up > ul ? up - ul : ul - up, pb = left > ul ? left - ul : ul - left;
          const std::int32_t pc = left + up > 2 * ul ? left + up - 2 * ul : 2 * ul - left - up;
          ring_[ring_pos_] = d[i];
          ring_pos_ = static_cast<std::uint8_t>(ring_pos_ + 1U == bpp_ ? 0U : ring_pos_ + 1U);
          d[i] = static_cast<std::uint8_t>(p[i] + (((pa <= pb) && (pa <= pc)) ? left : (pb <= pc ? up : ul)));
        }
        break;
    }
  }


  /**
   * Get the color of a pixel of the actual row
   * \param x Pixel in the row
   * \return Color in ARGB format
   */
  inline color_type pixel(std::uint32_t x) const
  {
    if (depth_ < 8U) {
      // gray or palette with several pixels in a byte
      static const std::uint8_t GRAY[5] = { 0U, 255U, 85U, 0U, 17U };
      const std::uint32_t bit = x * depth_;
      const std::uint32_t v   = (static_cast<std::uint32_t>(line_[bit >> 3U]) >> (8U - depth_ - (bit & 7U))) & ((1U << depth_) - 1U);
      return type_ == 3U ? palette_[v] : ((keyed_ && (v == key_[0])) ? 0U : (0xFF000000U | (v * GRAY[depth_] * 0x010101U)));
    }
    // samples of 16 bit have the high byte first, which is taken
    const std::uint8_t* p    = line_ + x * bpp_;
    const std::uint32_t wide = depth_ >> 4U;
    const std::uint32_t step = 1U + wide;
    if (type_ == 3U) {
      return palette_[p[0]];
    }
    if (keyed_) {
      const std::uint32_t n = type_ ? 3U : 1U;
      std::uint32_t       i = 0U;
      while ((i < n) && ((wide ? detail::be16(p + 2U * i) : p[i]) == key_[i])) {
        ++i;
      }
      if (i == n) {
        return 0U;
      }
    }
    if (type_ & 2U) {
      return ((type_ == 6U ? static_cast<std::uint32_t>(p[3U * step]) : 255U) << 24U) | (static_cast<std::uint32_t>(p[0]) << 16U) |
             (static_cast<std::uint32_t>(p[step]) << 8U) | p[2U * step];
    }
    return ((type_ == 4U ? static_cast<std::uint32_t>(p[step]) : 255U) << 24U) | (p[0] * 0x010101U);
  }


  /**
   * Take the next bytes of the uncompressed image: remove the filter and draw every row which is complete
   * \param p Bytes
   * \param end End of the bytes
   * \return False if a filter type is not valid
   */
  bool rows(const std::uint8_t* p, const std::uint8_t* end)
  {
    while ((p < end) && (pass_ < PASS_END)) {
      if (filter_ == NO_FILTER) {
        // a row begins with its filter type
        filter_ = *p++;
        if (filter_ > 4U) {
          return false;
        }
        col_ = ring_pos_ = 0U;
        for (std::uint32_t i = 0U; i < 8U; ++i) {
          ring_[i] = 0U;
        }
        continue;
      }
      const std::uint32_t left = rowbytes_ - col_;
      const std::uint32_t n    = static_cast<std::size_t>(end - p) < left ? static_cast<std::uint32_t>(end - p) : left;
      unfilter(p, n);
      p    += n;
      col_ += n;
      if (col_ == rowbytes_) {
        if (row(geo_[2] + py_ * geo_[3])) {
          seek(geo_[0], geo_[1]);
          for (std::uint32_t x = 0U; x < pw_; ++x) {
            if (next()) {
              put(pixel(x));
            }
          }
        }
        filter_ = NO_FILTER;
        if (++py_ == ph_) {
          start_pass(next_pass(pass_));
        }
      }
    }
    return true;
  }

public:

  /**
   * ctor
   * \param out Output which draws the image
   * \param ram RAM buffer
   * \param ram_size Size of the RAM buffer in bytes
   */
  png(output& out, void* ram, std::size_t ram_size)
    : decoder(out, ram, ram_size)
  {
    start();
  }

protected:

  virtual void start() override
  {
    state_  = st_signature;
    header_ = data_ = ended_ = sized_ = keyed_ = false;
    type_   = depth_ = 0U;
    pass_   = PASS_END;
    left_   = idx_ = 0U;
  }


  virtual result_type parse() override
  {
    for (;;) {
      const std::uint8_t* p;
      switch (state_) {
        case st_signature :
          p = get(8U);
          if (!p) {
            return need_data;
          }
          if ((detail::be32(p) != 0x89504E47U) || (detail::be32(p + 4U) != 0x0D0A1A0AU)) {
            return corrupt;
          }
          state_ = st_chunk;
          break;

        case st_chunk :
          p = get(8U);
          if (!p) {
            return need_data;
          }
          left_  = detail::be32(p);
          chunk_ = detail::be32(p + 4U);
          crc_   = 0xFFFFFFFFU;
          crc(p + 4U, 4U);
          // the header is the first chunk and comes once
          if ((left_ > 0x7FFFFFFFU) || (header_ == (chunk_ == IHDR)) || ((chunk_ == IHDR) && (left_ != 13U))) {
            return corrupt;
          }
          idx_   = 0U;
          state_ = st_skip;
          if (chunk_ == IHDR) {
            state_ = st_ihdr;
          }
          else if ((chunk_ == PLTE) && (type_ == 3U) && !data_) {
            state_ = st_plte;
          }
          else if ((chunk_ == TRNS) && !(type_ & 4U) && !data_) {
            state_ = st_trns;
          }
          else if (chunk_ == IDAT) {
            data_  = true;
            state_ = static_cast<std::uint8_t>(ended_ ? st_skip : st_idat);
          }
          else if (chunk_ == IEND) {
            return pass_ == PASS_END ? complete : corrupt;
          }
          break;

        case st_ihdr :
          p = get(13U);
          if (!p) {
            return need_data;
          }
          crc(p, 13U);
          {
            const result_type r = header(p);
            if (r != need_data) {
              return r;
            }
          }
          header_ = true;
          left_   = 0U;
          state_  = st_crc;
          break;

        case st_plte :
          for (; left_ >= 3U; left_ -= 3U, ++idx_) {
            p = get(3U);
            if (!p) {
              return need_data;
            }
            crc(p, 3U);
            if (idx_ < (1U << depth_)) {
              palette_[idx_] = 0xFF000000U | (static_cast<std::uint32_t>(p[0]) << 16U) | (static_cast<std::uint32_t>(p[1]) << 8U) | p[2];
            }
          }
          state_ = st_skip;
          break;

        case st_trns :
          if (type_ == 3U) {
            // alpha of the palette colors
            for (; left_; --left_, ++idx_) {
              p = get(1U);
              if (!p) {
                return need_data;
              }
              crc(p, 1U);
              if (idx_ < (1U << depth_)) {
                palette_[idx_] = (palette_[idx_] & 0x00FFFFFFU) | (static_cast<std::uint32_t>(p[0]) << 24U);
              }
            }
            info_.alpha = true;
          }
          else if (left_ >= (type_ ? 6U : 2U)) {
            // transparent color
            const std::uint32_t n = type_ ? 6U : 2U;
            p = get(n);
            if (!p) {
              return need_data;
            }
            crc(p, n);
            left_ -= n;
            for (std::uint32_t i = 0U; i < n / 2U; ++i) {
              key_[i] = static_cast<std::uint16_t>(detail::be16(p + 2U * i));
            }
            keyed_ = info_.alpha = true;
          }
          state_ = st_skip;
          break;

        case st_idat :
          while (left_) {
            if (in_ == end_) {
              return need_data;
            }
            const std::size_t   avail = static_cast<std::size_t>(end_ - in_);
            const std::uint8_t* q     = in_;
            std::uint32_t       from, to;
            const result_type   r     = inflate_.run(q, in_ + (avail < left_ ? avail : left_), from, to);
            crc(in_, static_cast<std::size_t>(q - in_));
            left_ -= static_cast<std::uint32_t>(q - in_);
            in_    = q;
            if (!sized_ && inflate_.size()) {
              // the window is smaller than expected if the stream says so
              sized_ = true;
              shrink(worst_, inflate_.size());
            }
            if (!rows(window_ + from, window_ + to)) {
              return corrupt;
            }
            if (r == complete) {
              ended_ = true;
              break;
            }
            if (r != need_data) {
              return r;
            }
          }
          state_ = st_skip;
          break;

        case st_skip :
          {
            const std::size_t avail = static_cast<std::size_t>(end_ - in_);
            const std::size_t n     = avail < left_ ? avail : left_;
            crc(in_, n);
            in_   += n;
            left_ -= static_cast<std::uint32_t>(n);
            if (left_) {
              return need_data;
            }
          }
          state_ = st_crc;
          break;

        default :
          p = get(4U);
          if (!p) {
            return need_data;
          }
#ifdef VICPIC_SUPPORT_CRC
          if (detail::be32(p) != (crc_ ^ 0xFFFFFFFFU)) {
            return corrupt;
          }
#endif
          state_ = st_chunk;
          break;
      }
    }
  }
};

#endif  // VICPIC_SUPPORT_PNG


#ifdef VICPIC_SUPPORT_ICO

///////////////////////////////////////////////////////////////////////////////
// I C O
//
// Windows icon or cursor: a directory of images in several sizes, each one a bitmap or a PNG.
// One image is drawn, the one which fits best to the target box: if the icon is scaled the smallest image
// which is not smaller than the box, without scaling the biggest image which fits into the box.
// The directory is at the begin of the file, so the image is chosen before the first image arrives and
// all others are skipped.
// The RAM buffer is the one of the image: PNG as for a PNG file, a bitmap takes its palette and, with less
// than 32 bit per pixel, its rows (they are drawn when their transparency mask has arrived behind them)

class ico : public decoder
{
  // states
  enum {
    st_header = 0,    // header of the directory
    st_entry,         // entries of the directory
    st_gap,           // bytes up to the image
    st_image          // image
  };

  std::uint8_t    state_;     // state
  std::uint8_t    bpp_;       // best image: bits per pixel
  std::uint16_t   size_;      // best image: width
  std::uint16_t   count_;     // entries of the directory which are left
  std::uint32_t   offset_;    // best image: position in the file
  std::uint32_t   dir_;       // size of the directory in bytes
  decoder*        image_;     // decoder of the image
#ifdef VICPIC_SUPPORT_BMP
  bmp             bmp_;       // bitmap decoder
#endif
#ifdef VICPIC_SUPPORT_PNG
  png             png_;       // PNG decoder
#endif


  /**
   * Take an entry of the directory if its image fits better than the best one so far
   * \param p Entry
   */
  inline void select(const std::uint8_t* p)
  {
    // the size which is wanted: the side of the box that the scale mode fills
    const std::uint32_t bw   = box_.right  > box_.left ? static_cast<std::uint32_t>(box_.right  - box_.left) : 0U;
    const std::uint32_t bh   = box_.bottom > box_.top  ? static_cast<std::uint32_t>(box_.bottom - box_.top)  : 0U;
    const std::uint32_t want = scale_ == fit_width ? bw : (scale_ == fit_height ? bh : (((scale_ == stretch) == (bw > bh)) ? bw : bh));
    // a scaled image should not be smaller than wanted, an unscaled not bigger. Then the nearest size and the most colors win
    const bool          up   = scale_ != original;
    const std::uint32_t a    = p[0] ? p[0] : 256U, b = size_;
    const std::uint32_t bpp  = p[7] ? 255U : p[6];
    const bool          oa   = up ? a >= want : a <= want, ob = up ? b >= want : b <= want;
    if (!size_ || (oa != ob ? oa : (a != b ? (a > want ? a - want : want - a) < (b > want ? b - want : want - b) : bpp > bpp_))) {
      size_   = static_cast<std::uint16_t>(a);
      bpp_    = static_cast<std::uint8_t>(bpp);
      offset_ = static_cast<std::uint32_t>(p[12]) | (static_cast<std::uint32_t>(p[13]) << 8U) |
                (static_cast<std::uint32_t>(p[14]) << 16U) | (static_cast<std::uint32_t>(p[15]) << 24U);
    }
  }

public:

  /**
   * ctor
   * \param out Output which draws the image
   * \param ram RAM buffer
   * \param ram_size Size of the RAM buffer in bytes
   */
  ico(output& out, void* ram, std::size_t ram_size)
    : decoder(out, ram, ram_size)
    , image_(nullptr)
#ifdef VICPIC_SUPPORT_BMP
    , bmp_(out, ram, ram_size)
#endif
#ifdef VICPIC_SUPPORT_PNG
    , png_(out, ram, ram_size)
#endif
  {
#ifdef VICPIC_SUPPORT_BMP
    bmp_.icon_ = true;
#endif
    start();
  }

protected:

  virtual void start() override
  {
    state_ = st_header;
    size_  = 0U;
    bpp_   = 0U;
    image_ = nullptr;
  }


  virtual result_type parse() override
  {
    for (;;) {
      const std::uint8_t* p;
      switch (state_) {
        case st_header :
          // reserved, type (1 icon, 2 cursor) and number of images
          p = get(6U);
          if (!p) {
            return need_data;
          }
          count_ = static_cast<std::uint16_t>(p[4] | (static_cast<std::uint32_t>(p[5]) << 8U));
          if (p[0] || p[1] || ((p[2] != 1U) && (p[2] != 2U)) || p[3] || !count_) {
            return corrupt;
          }
          dir_   = 6U + 16U * count_;
          state_ = st_entry;
          break;

        case st_entry :
          for (; count_; --count_) {
            p = get(16U);
            if (!p) {
              return need_data;
            }
            select(p);
          }
          if (offset_ < dir_) {
            return corrupt;
          }
          skip_  = offset_ - dir_;
          state_ = st_gap;
          break;

        case st_gap :
          if (!skip() || (in_ == end_)) {
            return need_data;
          }
          // an image is a PNG file, or a bitmap without file header
#ifdef VICPIC_SUPPORT_PNG
          image_ = (*in_ == 0x89U) ? &png_ : image_;
#endif
#ifdef VICPIC_SUPPORT_BMP
          image_ = (*in_ != 0x89U) ? &bmp_ : image_;
#endif
          if (!image_) {
            return unsupported;
          }
          image_->begin(box_, scale_);
          state_ = st_image;
          break;

        default :
          {
            const result_type r = image_->feed(in_, static_cast<std::size_t>(end_ - in_));
            info_ = image_->info_;
            need_ = image_->ram_needed();
            return r;
          }
      }
    }
  }
};

#endif  // VICPIC_SUPPORT_ICO


#ifdef VICPIC_SUPPORT_JPEG

///////////////////////////////////////////////////////////////////////////////
// J P E G
//
// JPEG with sequential Huffman coding and samples of 8 bit (baseline and extended sequential), gray or
// YCbCr with any subsampling of the factors 1, 2 and 4. Progressive, arithmetic coded and lossless files
// are not supported: they need the coefficients of the complete image in memory.
// The image is decoded and drawn MCU by MCU, only the pixels of one MCU are kept.
// Scaling down is done by the IDCT: an image which is drawn with half, a quarter or an eighth of its size
// or less is decoded in that size out of the low frequencies of its blocks (4 x 4, 2 x 2 or 1 pixel per
// block). This has the quality of an averaged image and is several times faster than the full decoding,
// the rest of the scaling takes the nearest neighbor. A subsampled component is reduced less, so it is not
// scaled up again and keeps its details. An MCU which is not visible is not transformed at all.
// With VICPIC_SUPPORT_SMOOTH the rest of scaling down is averaged: a target pixel gets the mean of the area
// which it covers of the decoded image, weighted in 1/64 pixel. Its part in the actual MCU is summed up, a
// pixel which goes on in the next MCU is carried as its mean so far: to the right in the decoder, to the MCU
// row below in a row of the target (4 byte per pixel of its width) at the end of the RAM buffer. Without that
// row a pixel takes only the rows of the MCU row which has its center.
// An image which is scaled up is mixed as the other images, by draw(): a row goes on from MCU to MCU with the last
// pixel of the MCU to the left, the row above an MCU is in the same row of the target.
// The RAM buffer takes RAM_SIZE bytes for any image

class jpeg : public decoder
{
public:

  enum {
    LUT_BITS = VICPIC_CFG_JPEG_HUFF_LUT_BITS,     // index bits of the Huffman lookup tables
    LUT_SIZE = LUT_BITS ? (2 << LUT_BITS) : 0,    // bytes of a Huffman lookup table
    RAM_SIZE = 4 * 64 * 2 + 64 * 4 + 10 * 64 + 4 * LUT_SIZE + 2 * 16 + 2 * 164    // quantization tables, coefficients,
                                                  // pixels of the MCU and the Huffman tables
  };

private:

  // states
  enum {
    st_soi = 0,       // start of image
    st_marker,        // search for the next marker
    st_length,        // length of a segment
    st_dqt,           // quantization tables
    st_sof,           // frame header
    st_dht,           // Huffman tables
    st_dri,           // restart interval
    st_sos,           // scan header
    st_skip,          // rest of a segment
    st_scan           // entropy coded data
  };

  enum {
    NO_SYMBOL = 0xFFFF,   // no symbol waits for its extra bits
    AVG_BITS  = 6,        // averaging: fraction bits of a source position
    AVG_ONE   = 1 << AVG_BITS
  };

  // component of the image
  typedef struct tag_comp_type {
    std::uint8_t  id;         // identifier
    std::uint8_t  h;          // horizontal blocks in the MCU
    std::uint8_t  v;          // vertical blocks in the MCU
    std::uint8_t  size;       // pixels of a block in one direction: 8, or 4, 2 or 1 if the image is reduced
    std::uint8_t  sx;         // shift from a column of the MCU to the column of the component
    std::uint8_t  sy;         // shift from a row of the MCU to the row of the component
    std::uint8_t  tq;         // quantization table
    std::uint8_t  td;         // Huffman table of the DC coefficient
    std::uint8_t  ta;         // Huffman table of the AC coefficients
    std::int16_t  pred;       // DC coefficient of the last block
    std::uint16_t offset;     // pixels of the component in the MCU buffer
  } comp_type;

  // Huffman table
  typedef struct tag_huff_type {
    std::uint16_t* fast;        // lookup by the next bits: (length << 8) | symbol, 0 for a longer code
    std::uint8_t*  symbol;      // symbols in the order of their codes
    std::uint8_t   count[17];   // number of codes of every length
  } huff_type;

  // bit reader of the entropy coded data, the first bit of the stream is the highest bit of the buffer
  typedef struct tag_reader_type {
    const std::uint8_t* in;     // next byte of the input
    const std::uint8_t* end;    // end of the input
    std::uint32_t       bits;   // bit buffer
    std::uint32_t       count;  // bits in the buffer
    std::uint8_t        mark;   // marker which is found in the data, 0 for none
    bool                ff;     // the last byte was 0xFF, the lead of a marker

    // fill the buffer: it has more than 24 bits then, or the input is used up, or a marker is reached.
    // A data byte 0xFF is followed by a zero, which is removed
    inline void fill()
    {
      while ((count <= 24U) && !mark && (in != end)) {
        std::uint32_t b = *in++;
        if (ff || (b == 0xFFU)) {
          if (!ff || (b == 0xFFU)) {
            ff = true;
            continue;
          }
          ff = false;
          if (b) {
            mark = static_cast<std::uint8_t>(b);
            continue;
          }
          b = 0xFFU;
        }
        bits  |= b << (24U - count);
        count += 8U;
      }
    }

    // remove n bits, 0 to 16
    inline void drop(std::uint32_t n)
    {
      bits <<= n;
      count -= n;
    }

    // search for the next marker: 0xFF and a code which is not zero
    inline bool find()
    {
      while (!mark) {
        if (in == end) {
          return false;
        }
        const std::uint8_t b = *in++;
        mark = (ff && (b != 0xFFU)) ? b : static_cast<std::uint8_t>(0U);
        ff   = b == 0xFFU;
      }
      return true;
    }
  } reader_type;

  std::uint8_t    state_;       // state
  std::uint8_t    marker_;      // marker of the actual segment
  std::uint8_t    tables_;      // tables which are defined: bit 0 to 3 Huffman tables, bit 4 to 7 quantization tables
  std::uint8_t    table_;       // table which is read
  std::uint8_t    wide_;        // quantization table which is read has values of 16 bit
  std::uint8_t    ncomp_;       // number of components
  std::uint8_t    hmax_;        // horizontal blocks of the MCU
  std::uint8_t    vmax_;        // vertical blocks of the MCU
  std::uint8_t    size_;        // pixels of a block of a component which is not subsampled, in one direction
  std::uint8_t    ci_;          // scan: actual component
  std::uint8_t    bi_;          // scan: actual block of the component
  std::uint8_t    k_;           // scan: actual coefficient
  bool            frame_;       // frame header is read
  bool            show_;        // scan: actual MCU is visible
  bool            ac_;          // scan: actual block has AC coefficients
  bool            resync_;      // scan: a restart marker is expected
  std::uint16_t   sym_;         // scan: symbol which waits for its extra bits
  std::uint16_t   ri_;          // restart interval in MCUs, 0 for none
  std::uint16_t   mcus_;        // scan: MCUs up to the next restart
  std::uint32_t   left_;        // bytes of the actual segment which are left
  std::uint32_t   idx_;         // index of the value which is read
  std::uint32_t   total_;       // symbols of the Huffman table which is read
  std::uint32_t   rw_;          // width of the image in decoded pixels
  std::uint32_t   rh_;          // height of the image in decoded pixels
  std::uint32_t   mcux_;        // MCUs of a row
  std::uint32_t   mcuy_;        // rows of MCUs
  std::uint32_t   mx_;          // scan: column of the actual MCU
  std::uint32_t   my_;          // scan: row of the actual MCU
  std::uint16_t*  qt_;          // 4 quantization tables in zigzag order
  std::int32_t*   coef_;        // coefficients of the actual block
  std::uint8_t*   mcu_;         // pixels of the MCU, component by component
  comp_type       comp_[3];     // components
  huff_type       huff_[4];     // Huffman tables: DC 0, DC 1, AC 0, AC 1
  reader_type     br_;          // bit reader
#ifdef VICPIC_SUPPORT_SMOOTH
  std::uint32_t   edge_[33];    // averaging: pixels of the target rows which go on in the next MCU,
                                // scaling up: last pixels of the rows of the MCU to the left
#endif


  /**
   * Limit a value to the range of a pixel
   * \param v Value
   * \return 0 to 255
   */
  static inline std::uint8_t clamp(std::int32_t v)
  {
    return static_cast<std::uint8_t>(v < 0 ? 0 : (v > 255 ? 255 : v));
  }


  /**
   * Limit a coefficient to the range which samples of 8 bit can have, so the IDCT has no overflow with any data
   * \param v Coefficient
   * \return -2047 to 2047
   */
  static inline std::int32_t limit(std::int32_t v)
  {
    return v < -2047 ? -2047 : (v > 2047 ? 2047 : v);
  }


  /**
   * Take the RAM buffer
   * \return False if the buffer is too small
   */
  bool memory()
  {
    qt_   = static_cast<std::uint16_t*>(alloc(4U * 64U * sizeof(std::uint16_t)));
    coef_ = static_cast<std::int32_t*>(alloc(64U * sizeof(std::int32_t)));
    mcu_  = static_cast<std::uint8_t*>(alloc(10U * 64U));
    for (std::uint32_t i = 0U; i < 4U; ++i) {
      huff_[i].fast   = static_cast<std::uint16_t*>(alloc(LUT_SIZE));
      huff_[i].symbol = static_cast<std::uint8_t*>(alloc(i < 2U ? 16U : 164U));
    }
    // the last block is there if all blocks are there
    return huff_[3].symbol != nullptr;
  }


  /**
   * Build the lookup of a Huffman table
   * \param h Table with its counts and symbols
   */
  static void build(huff_type& h)
  {
#if VICPIC_CFG_JPEG_HUFF_LUT_BITS > 0
    for (std::uint32_t i = 0U; i < (1U << LUT_BITS); ++i) {
      h.fast[i] = 0U;
    }
    // the codes of a length are consecutive numbers, the first code of the next length is the next number with a 0 bit added
    std::uint32_t code = 0U, idx = 0U;
    for (std::uint32_t l = 1U; l <= LUT_BITS; ++l, code <<= 1U) {
      for (std::uint32_t c = h.count[l]; c; --c, ++code, ++idx) {
        for (std::uint32_t i = code << (LUT_BITS - l); i < ((code + 1U) << (LUT_BITS - l)); ++i) {
          h.fast[i] = static_cast<std::uint16_t>((l << 8U) | h.symbol[idx]);
        }
      }
    }
#else
    (void)h;
#endif
  }


  /**
   * Decode the next symbol, its bits are not removed
   * \param h Table
   * \param br Bit reader
   * \param len Length of the code in bits, 17 if there's no such code. The symbol is valid if the reader has that many bits
   * \return Symbol
   */
  static inline std::uint32_t decode(const huff_type& h, const reader_type& br, std::uint32_t& len)
  {
    const std::uint32_t peek = br.bits >> 16U;
#if VICPIC_CFG_JPEG_HUFF_LUT_BITS > 0
    const std::uint32_t e = h.fast[peek >> (16U - LUT_BITS)];
    if (e) {
      len = e >> 8U;
      return e & 0xFFU;
    }
#endif
    // a longer code is searched length by length in the order of the codes
    std::int32_t first = 0, index = 0;
    for (len = 1U; len <= 16U; ++len) {
      const std::int32_t code = static_cast<std::int32_t>(peek >> (16U - len)), codes = h.count[len];
      if (code - codes < first) {
        return h.symbol[index + (code - first)];
      }
      index += codes;
      first  = (first + codes) * 2;
    }
    return 0U;
  }


  /**
   * Decode the coefficients of the actual block as far as the input goes
   * \param br Bit reader
   * \return complete if the block is decoded, need_data if the input is used up, corrupt for data which is not valid
   */
  inline result_type block(reader_type& br)
  {
    // natural order of the coefficients which come in zigzag order
    static const std::uint8_t ZIGZAG[64] = {  0U,  1U,  8U, 16U,  9U,  2U,  3U, 10U, 17U, 24U, 32U, 25U, 18U, 11U,  4U,  5U,
                                             12U, 19U, 26U, 33U, 40U, 48U, 41U, 34U, 27U, 20U, 13U,  6U,  7U, 14U, 21U, 28U,
                                             35U, 42U, 49U, 56U, 57U, 50U, 43U, 36U, 29U, 22U, 15U, 23U, 30U, 37U, 44U, 51U,
                                             58U, 59U, 52U, 45U, 38U, 31U, 39U, 46U, 53U, 60U, 61U, 54U, 47U, 55U, 62U, 63U };
    comp_type&           c   = comp_[ci_];
    const huff_type&     dc  = huff_[c.td];
    const huff_type&     ac  = huff_[2U + c.ta];
    const std::uint16_t* q   = qt_ + 64U * c.tq;
    std::uint32_t        k   = k_, sym = sym_;
    result_type          r   = complete;
    while (k < 64U) {
      br.fill();
      if (sym == NO_SYMBOL) {
        std::uint32_t len;
        sym = decode(k ? ac : dc, br, len);
        if ((len > br.count) || (len > 16U)) {
          // the code is not complete: more input is needed. But there's no more in front of a marker, and 16 bits have any code
          sym = NO_SYMBOL;
          r   = ((br.count >= 16U) || br.mark) ? corrupt : need_data;
          break;
        }
        br.drop(len);
        br.fill();
      }
      // the symbol has the number of bits of the value, the one of an AC coefficient has also the run of zeros in front of it
      const std::uint32_t size = k ? (sym & 15U) : sym;
      if ((size > br.count) || (size > 15U)) {
        r = ((size > 15U) || br.mark) ? corrupt : need_data;
        break;
      }
      std::int32_t v = 0;
      if (size) {
        // a value with a leading 0 bit is negative
        v = static_cast<std::int32_t>(br.bits >> (32U - size));
        v = v < (1 << (size - 1U)) ? v - (1 << size) + 1 : v;
        br.drop(size);
      }
      if (!k) {
        // the DC coefficient is the difference to the one of the last block
        c.pred = static_cast<std::int16_t>(c.pred + v);
        if (show_) {
          coef_[0] = limit(c.pred * q[0]);
        }
        k = 1U;
      }
      else if (size) {
        k += sym >> 4U;
        if (k > 63U) {
          r = corrupt;
          break;
        }
        // a reduced image needs the low frequencies only
        const std::uint32_t n = ZIGZAG[k];
        if (show_ && (((n & 7U) | (n >> 3U)) < c.size)) {
          coef_[n] = limit(v * q[k]);
          ac_      = true;
        }
        ++k;
      }
      else {
        // 16 zeros, or the end of the block
        k = (sym == 0xF0U) ? k + 16U : 64U;
      }
      sym = NO_SYMBOL;
    }
    k_   = static_cast<std::uint8_t>(k < 64U ? k : 0U);
    sym_ = static_cast<std::uint16_t>(sym);
    return r;
  }


  /**
   * IDCT of 8 values in one dimension, the accurate integer method of the Independent JPEG Group (jidctint)
   * with constants of 12 bit
   * \param d First value
   * \param step Offset of the next value
   * \param round Value which is added to the result
   * \param shift Bits by which the result is shifted down
   */
  static inline void idct8(std::int32_t* d, std::uint32_t step, std::int32_t round, std::uint32_t shift)
  {
    // even part
    std::int32_t       p1 = (d[2U * step] + d[6U * step]) * 2217;
    const std::int32_t t2 = p1 - d[6U * step] * 7568, t3 = p1 + d[2U * step] * 3135;
    const std::int32_t t0 = (d[0] + d[4U * step]) * 4096 + round, t1 = (d[0] - d[4U * step]) * 4096 + round;
    const std::int32_t x0 = t0 + t3, x1 = t1 + t2, x2 = t1 - t2, x3 = t0 - t3;
    // odd part
    std::int32_t       o0 = d[7U * step], o1 = d[5U * step], o2 = d[3U * step], o3 = d[step];
    std::int32_t       p2 = o1 + o2, p3 = o0 + o2, p4 = o1 + o3;
    const std::int32_t p5 = (p3 + p4) * 4816;
    p1 = p5 - (o0 + o3) * 3686;
    p2 = p5 - p2 * 10498;
    p3 = p3 * -8035;
    p4 = p4 * -1598;
    o0 = o0 * 1223  + p1 + p3;
    o1 = o1 * 8410  + p2 + p4;
    o2 = o2 * 12586 + p2 + p3;
    o3 = o3 * 6149  + p1 + p4;
    d[0]         = (x0 + o3) >> shift;
    d[step]      = (x1 + o2) >> shift;
    d[2U * step] = (x2 + o1) >> shift;
    d[3U * step] = (x3 + o0) >> shift;
    d[4U * step] = (x3 - o0) >> shift;
    d[5U * step] = (x2 - o1) >> shift;
    d[6U * step] = (x1 - o2) >> shift;
    d[7U * step] = (x0 - o3) >> shift;
  }


  /**
   * IDCT of 4 values in one dimension: the low frequencies of a block give it in half of the size
   * \param d First value
   * \param step Offset of the next value
   * \param round Value which is added to the result
   * \param shift Bits by which the result is shifted down
   */
  static inline void idct4(std::int32_t* d, std::uint32_t step, std::int32_t round, std::uint32_t shift)
  {
    // 2676 and 1108 are sqrt(2) * cos(pi / 8) and sqrt(2) * cos(3 * pi / 8) with 11 bit
    const std::int32_t e0 = (d[0] + d[2U * step]) * 2048 + round, e1 = (d[0] - d[2U * step]) * 2048 + round;
    const std::int32_t o0 = d[step] * 2676 + d[3U * step] * 1108, o1 = d[step] * 1108 - d[3U * step] * 2676;
    d[0]         = (e0 + o0) >> shift;
    d[step]      = (e1 + o1) >> shift;
    d[2U * step] = (e1 - o1) >> shift;
    d[3U * step] = (e0 - o0) >> shift;
  }


  /**
   * Transform the coefficients of the actual block into pixels and clear the coefficients
   * \param out Pixels of the block
   * \param stride Offset of the next row of pixels
   * \param n Pixels of the block in one direction: 8, 4, 2 or 1
   */
  void idct(std::uint8_t* out, std::uint32_t stride, std::uint32_t n)
  {
    std::int32_t* d = coef_;
    if (!ac_) {
      // only the DC coefficient: all pixels are the same
      d[0] = ((d[0] + 4) >> 3) + 128;
      for (std::uint32_t i = 1U; i < 8U * n; ++i) {
        d[i] = d[0];
      }
    }
    else if (n == 8U) {
      // columns, the result has 2 bits more. A column without AC coefficients has one value
      for (std::uint32_t i = 0U; i < 8U; ++i) {
        if (!(d[i + 8U] | d[i + 16U] | d[i + 24U] | d[i + 32U] | d[i + 40U] | d[i + 48U] | d[i + 56U])) {
          d[i] *= 4;
          d[i + 8U] = d[i + 16U] = d[i + 24U] = d[i + 32U] = d[i + 40U] = d[i + 48U] = d[i + 56U] = d[i];
        }
        else {
          idct8(d + i, 8U, 512, 10U);
        }
      }
      // rows, and the level shift to pixels
      for (std::uint32_t i = 0U; i < 8U; ++i) {
        idct8(d + 8U * i, 1U, 65536 + 128 * 131072, 17U);
      }
    }
    else if (n == 4U) {
      for (std::uint32_t i = 0U; i < 4U; ++i) {
        idct4(d + i, 8U, 512, 10U);
      }
      for (std::uint32_t i = 0U; i < 4U; ++i) {
        idct4(d + 8U * i, 1U, 16384 + 128 * 32768, 15U);
      }
    }
    else {
      // the IDCT of 2 x 2 coefficients is their sums and differences
      const std::int32_t a = d[0] + 4 + 128 * 8, b = d[1], c = d[8], e = d[9];
      d[0] = (a + b + c + e) >> 3;
      d[1] = (a - b + c - e) >> 3;
      d[8] = (a + b - c - e) >> 3;
      d[9] = (a - b - c + e) >> 3;
    }
    for (std::uint32_t y = 0U; y < n; ++y, out += stride) {
      for (std::uint32_t x = 0U; x < n; ++x) {
        out[x] = clamp(d[8U * y + x]);
      }
    }
    for (std::uint32_t i = 0U; i < 8U * n; ++i) {
      d[i] = 0;
    }
    ac_ = false;
  }


  /**
   * Check if the actual MCU is visible
   * \return False if all of its pixels are scaled or clipped away
   */
  inline bool shown() const
  {
    const std::uint32_t w = static_cast<std::uint32_t>(hmax_) * size_, h = static_cast<std::uint32_t>(vmax_) * size_;
    std::uint32_t       l = mx_ * w, t = my_ * h, ex = 0U, ey = 0U;
#ifdef VICPIC_SUPPORT_SMOOTH
    if (avg_) {
      // a target pixel covers a part of the MCU if its center is at most half of its size beside the MCU,
      // one of an image which is scaled up is mixed with the pixel beside the MCU
      ex = sw_ / dw_ + (big_ ? 1U : 0U);
      ey = sh_ / dh_ + (big_ ? 1U : 0U);
    }
#endif
    return visible(l > ex ? l - ex : 0U, t > ey ? t - ey : 0U, l + w + ex, t + h + ey);
  }


  /**
   * Convert a pixel to RGB with factors of 16 bit
   * \param l Luminance
   * \param cb Blue difference, -128 to 127
   * \param cr Red difference, -128 to 127
   * \return Opaque color
   */
  static inline color_type rgb(std::int32_t l, std::int32_t cb, std::int32_t cr)
  {
    return 0xFF000000U | (static_cast<std::uint32_t>(clamp(l + ((91881 * cr + 32768) >> 16))) << 16U) |
                         (static_cast<std::uint32_t>(clamp(l - ((22554 * cb + 46802 * cr + 32768) >> 16))) << 8U) |
                          static_cast<std::uint32_t>(clamp(l + ((116130 * cb + 32768) >> 16)));
  }

#ifdef VICPIC_SUPPORT_SMOOTH
  /**
   * Get the target pixels of an axis which cover a part of the source: the pixel t covers the source
   * from t * src / dst to (t + 1) * src / dst
   * \param src Size of the source
   * \param dst Size of the target, not bigger than the source
   * \param lo Begin of the part in 1/64 source pixels
   * \param hi End of the part, not more than 32 source pixels
   * \param carry True for all pixels which cover the part, they may go on in the parts beside. False for the pixels
   *              which have their center in the part, they are limited to it
   * \param edge Edges of the pixels in 1/64 source pixels, one more than there are pixels
   * \param n Number of the pixels, 0 to 33
   * \return First pixel
   */
  static std::uint32_t cover(std::uint32_t src, std::uint32_t dst, std::uint32_t lo, std::uint32_t hi, bool carry,
                             std::uint32_t* edge, std::uint32_t& n)
  {
    // the edge of t is t * q + t * r / dst, so nothing is bigger than 32 bit. It goes on by q and the remainder
    const std::uint32_t q = (src << AVG_BITS) / dst, r = (src << AVG_BITS) - q * dst;
    std::uint32_t       t = ((lo >> AVG_BITS) * dst) / src, first = t;
    std::uint32_t       a = t * q + (t * r) / dst, rem = (t * r) % dst;
    for (n = 0U; (t < dst) && (a < hi); ++t) {
      rem += r;
      const std::uint32_t b = a + q + (rem >= dst ? 1U : 0U), center = (a + b) / 2U;
      rem -= rem >= dst ? dst : 0U;
      if (carry ? (b > lo) : ((center >= lo) && (center < hi))) {
        if (!n) {
          first   = t;
          edge[0] = (carry || (a > lo)) ? a : lo;
        }
        edge[++n] = (carry || (b < hi)) ? b : hi;
      }
      a = b;
    }
    return first;
  }


  /**
   * Mix two means of a pixel
   * \param a First mean: the three components with 10 bit each
   * \param wa Weight of the first mean
   * \param b Second mean
   * \param wb Weight of the second mean, the sum of the weights is at most 64 * 65535 + 1
   * \return Mean of both
   */
  static inline std::uint32_t blend(std::uint32_t a, std::uint32_t wa, std::uint32_t b, std::uint32_t wb)
  {
    const std::uint32_t w = wa + wb;
    std::uint32_t       v = 0U;
    for (std::uint32_t s = 0U; s < 30U; s += 10U) {
      v |= ((((a >> s) & 0x3FFU) * wa + ((b >> s) & 0x3FFU) * wb + w / 2U) / w) << s;
    }
    return v;
  }


  /**
   * Draw the actual MCU of an image which is averaged: a target pixel gets the mean of the area which it covers.
   * The part of the area in this MCU is summed up, the parts in the MCUs before are mixed in out of the carries
   */
  void smooth()
  {
    const std::uint32_t w    = static_cast<std::uint32_t>(hmax_) * size_, h = static_cast<std::uint32_t>(vmax_) * size_;
    const std::uint32_t left = mx_ * w, top = my_ * h;
    const std::uint32_t l    = left << AVG_BITS, r = (left + w < rw_ ? left + w : rw_) << AVG_BITS;
    const std::uint32_t t    = top  << AVG_BITS, b = (top  + h < rh_ ? top  + h : rh_) << AVG_BITS;
    std::uint32_t       xe[34], ye[34], nx, ny;
    const std::uint32_t tx   = cover(sw_, dw_, l, r, true, xe, nx);
    const std::uint32_t ty   = cover(sh_, dh_, t, b, avg_row_ != nullptr, ye, ny);
    for (std::uint32_t j = 0U; j < ny; ++j) {
      const std::int32_t  y  = oy_ + static_cast<std::int32_t>(ty + j);
      const std::uint32_t ya = ye[j] > t ? ye[j] : t, yb = ye[j + 1U] < b ? ye[j + 1U] : b;
      if ((y < box_.top) || (y >= box_.bottom)) {
        continue;
      }
      for (std::uint32_t i = 0U; i < nx; ++i) {
        const std::int32_t  x  = ox_ + static_cast<std::int32_t>(tx + i);
        const std::uint32_t xa = xe[i] > l ? xe[i] : l, xb = xe[i + 1U] < r ? xe[i + 1U] : r;
        if ((x < box_.left) || (x >= box_.right)) {
          continue;
        }
        // sums of the components, every source pixel is weighted by the part of it which the target pixel covers
        std::uint32_t sum[3] = { 0U, 0U, 0U };
        for (std::uint32_t sy = ya >> AVG_BITS; (sy << AVG_BITS) < yb; ++sy) {
          const std::uint32_t y0 = sy << AVG_BITS, y1 = y0 + AVG_ONE;
          const std::uint32_t wy = (y1 < yb ? y1 : yb) - (y0 > ya ? y0 : ya);
          const std::uint8_t* p[3];
          for (std::uint32_t c = 0U; c < ncomp_; ++c) {
            p[c] = mcu_ + comp_[c].offset + ((sy - top) >> comp_[c].sy) * comp_[c].h * comp_[c].size;
          }
          for (std::uint32_t sx = xa >> AVG_BITS; (sx << AVG_BITS) < xb; ++sx) {
            const std::uint32_t x0 = sx << AVG_BITS, x1 = x0 + AVG_ONE;
            const std::uint32_t ws = wy * ((x1 < xb ? x1 : xb) - (x0 > xa ? x0 : xa));
            for (std::uint32_t c = 0U; c < ncomp_; ++c) {
              sum[c] += ws * p[c][(sx - left) >> comp_[c].sx];
            }
          }
        }
        // mean of the part with 2 bits more, the three components in one value
        const std::uint32_t wx = xb - xa, wy = yb - ya, area = wx * wy;
        std::uint32_t       v  = 0U;
        for (std::uint32_t c = 0U; c < 3U; ++c) {
          v = (v << 10U) | ((4U * sum[c] + area / 2U) / area);
        }
        // the MCUs to the left, then the MCU rows above: the weights are the parts which they have of the pixel
        if (xe[i] < l) {
          v = blend(edge_[j], l - xe[i], v, wx);
        }
        if (xe[i + 1U] > r) {
          edge_[j] = v;
          continue;
        }
        if (ye[j] < t) {
          v = blend(avg_row_[tx + i], t - ye[j], v, wy);
        }
        if (ye[j + 1U] > b) {
          avg_row_[tx + i] = v;
          continue;
        }
        const std::int32_t lum = static_cast<std::int32_t>(((v >> 20U) + 2U) >> 2U);
        out_.pixel(static_cast<std::int16_t>(x), static_cast<std::int16_t>(y), ncomp_ == 1U ? 0xFF000000U | (static_cast<std::uint32_t>(lum) * 0x010101U) :
                   rgb(lum, static_cast<std::int32_t>((((v >> 10U) & 0x3FFU) + 2U) >> 2U) - 128, static_cast<std::int32_t>(((v & 0x3FFU) + 2U) >> 2U) - 128));
      }
    }
  }
#endif


  /**
   * Draw the actual MCU: the components are scaled to the size of the MCU and converted to RGB
   */
  void draw()
  {
    const std::uint32_t w    = static_cast<std::uint32_t>(hmax_) * size_, h = static_cast<std::uint32_t>(vmax_) * size_;
    const std::uint32_t left = mx_ * w, top = my_ * h;
    const std::uint32_t cols = rw_ - left < w ? rw_ - left : w;
    for (std::uint32_t y = 0U; (y < h) && (top + y < rh_); ++y) {
      if (!row(top + y)) {
        continue;
      }
      const std::uint8_t* p[3];
      for (std::uint32_t i = 0U; i < ncomp_; ++i) {
        p[i] = mcu_ + comp_[i].offset + (y >> comp_[i].sy) * comp_[i].h * comp_[i].size;
      }
#ifdef VICPIC_SUPPORT_SMOOTH
      if (big_) {
        // scaled up: the row goes on behind the MCU to the left, whose last pixel is mixed with the first one
        avg_x_  = left;
        avg_px_ = edge_[y];
      }
#endif
      seek(left);
      for (std::uint32_t x = 0U; x < cols; ++x) {
        if (!next()) {
          continue;
        }
        const std::int32_t l = p[0][x >> comp_[0].sx];
        if (ncomp_ == 1U) {
          put(0xFF000000U | (static_cast<std::uint32_t>(l) * 0x010101U));
        }
        else {
          // YCbCr to RGB with factors of 16 bit
          put(rgb(l, p[1][x >> comp_[1].sx] - 128, p[2][x >> comp_[2].sx] - 128));
        }
      }
#ifdef VICPIC_SUPPORT_SMOOTH
      if (big_) {
        // and it goes on in the MCU to the right: no pixel of the row is left out
        edge_[y] = avg_px_;
        avg_x_   = sw_;
      }
#endif
    }
  }


  /**
   * Check the frame header and set the image up
   * \return need_data if the image is accepted
   */
  result_type frame()
  {
    std::uint32_t blocks = 0U;
    hmax_ = vmax_ = 1U;
    for (std::uint32_t i = 0U; i < ncomp_; ++i) {
      comp_type& c = comp_[i];
      if (ncomp_ == 1U) {
        // one component alone is not subsampled
        c.h = c.v = 1U;
      }
      if (((c.h != 1U) && (c.h != 2U) && (c.h != 4U)) || ((c.v != 1U) && (c.v != 2U) && (c.v != 4U))) {
        return unsupported;
      }
      hmax_   = c.h > hmax_ ? c.h : hmax_;
      vmax_   = c.v > vmax_ ? c.v : vmax_;
      blocks += static_cast<std::uint32_t>(c.h) * c.v;
    }
    if (blocks > 10U) {
      return unsupported;
    }
    // the image is decoded in a reduced size if it is drawn that small
    setup(info_.width, info_.height);
    const std::uint32_t n = reduce(3U);
    average();
    size_ = static_cast<std::uint8_t>(8U >> n);
    rw_   = (info_.width  + (1U << n) - 1U) >> n;
    rh_   = (info_.height + (1U << n) - 1U) >> n;
    mcux_ = (info_.width  + 8U * hmax_ - 1U) / (8U * hmax_);
    mcuy_ = (info_.height + 8U * vmax_ - 1U) / (8U * vmax_);
    std::uint32_t offset = 0U;
    for (std::uint32_t i = 0U; i < ncomp_; ++i) {
      // a component which is subsampled in both directions is reduced less, so it is not scaled up again
      comp_type&    c  = comp_[i];
      std::uint32_t fx = hmax_ / c.h, fy = vmax_ / c.v, s = size_;
      for (; (s < 8U) && (fx > 1U) && (fy > 1U); s *= 2U, fx /= 2U, fy /= 2U) { }
      c.size   = static_cast<std::uint8_t>(s);
      c.sx     = static_cast<std::uint8_t>(fx >> 1U);
      c.sy     = static_cast<std::uint8_t>(fy >> 1U);
      c.offset = static_cast<std::uint16_t>(offset);
      offset  += static_cast<std::uint32_t>(c.h) * c.v * s * s;
    }
    frame_ = true;
    return need_data;
  }


  /**
   * Decode the entropy coded data
   * \return need_data if the packet is used up, else the result of the image
   */
  result_type scan()
  {
    // the reader is local, so it is kept in registers
    reader_type br = br_;
    br.in  = in_;
    br.end = end_;
    result_type r;
    for (;;) {
      if (resync_) {
        // restart: the marker follows the bits of the last MCU, the DC coefficients begin again
        if (!br.find()) {
          r = need_data;
          break;
        }
        if ((br.mark & 0xF8U) != 0xD0U) {
          r = corrupt;
          break;
        }
        br.mark = 0U;
        comp_[0].pred = comp_[1].pred = comp_[2].pred = 0;
        mcus_   = ri_;
        resync_ = false;
      }
      r = block(br);
      if (r != complete) {
        break;
      }
      // the block is decoded, its pixels go into the MCU buffer
      const comp_type& c = comp_[ci_];
      if (show_) {
        const std::uint32_t h = c.h, n = c.size, w = h * n;
        idct(mcu_ + c.offset + (bi_ / h) * n * w + (bi_ % h) * n, w, n);
      }
      if (++bi_ < c.h * c.v) {
        continue;
      }
      bi_ = 0U;
      if (++ci_ < ncomp_) {
        continue;
      }
      ci_ = 0U;
      if (show_) {
#ifdef VICPIC_SUPPORT_SMOOTH
        if (avg_ && !big_) {
          smooth();
        }
        else
#endif
        {
          draw();
        }
      }
      if (++mx_ == mcux_) {
        mx_ = 0U;
        if (++my_ == mcuy_) {
          break;
        }
      }
      show_ = shown();
      if (ri_ && !--mcus_) {
        resync_ = true;
        br.bits = br.count = 0U;
      }
    }
    in_ = br.in;
    br_ = br;
    return r;
  }

public:

  /**
   * ctor
   * \param out Output which draws the image
   * \param ram RAM buffer of RAM_SIZE bytes
   * \param ram_size Size of the RAM buffer in bytes
   */
  jpeg(output& out, void* ram, std::size_t ram_size)
    : decoder(out, ram, ram_size)
  {
    start();
  }

protected:

  virtual void start() override
  {
    state_   = st_soi;
    marker_  = tables_ = ncomp_ = 0U;
    frame_   = false;
    ri_      = 0U;
    idx_     = 0U;
    br_.in   = br_.end = nullptr;
    br_.bits = br_.count = 0U;
    br_.mark = 0U;
    br_.ff   = false;
  }


  virtual result_type parse() override
  {
    for (;;) {
      const std::uint8_t* p;
      switch (state_) {
        case st_soi :
          // the file begins with the start of image marker
          p = get(2U);
          if (!p) {
            return need_data;
          }
          if ((p[0] != 0xFFU) || (p[1] != 0xD8U)) {
            return corrupt;
          }
          if (!memory()) {
            return limit_ram;
          }
          state_ = st_marker;
          break;

        case st_marker :
          {
            reader_type br = br_;
            br.in  = in_;
            br.end = end_;
            const bool found = br.find();
            in_ = br.in;
            br_ = br;
            if (!found) {
              return need_data;
            }
          }
          marker_  = br_.mark;
          br_.mark = 0U;
          if (marker_ == 0xD9U) {
            // end of image without a scan
            return corrupt;
          }
          if ((marker_ != 0x01U) && ((marker_ < 0xD0U) || (marker_ > 0xD8U))) {
            // all other markers have a segment
            state_ = st_length;
          }
          break;

        case st_length :
          p = get(2U);
          if (!p) {
            return need_data;
          }
          left_ = detail::be16(p);
          if (left_ < 2U) {
            return corrupt;
          }
          left_ -= 2U;
          idx_   = 0U;
          skip_  = left_;
          state_ = st_skip;
          if (marker_ == 0xDBU) {
            state_ = st_dqt;
          }
          else if (marker_ == 0xC4U) {
            state_ = st_dht;
          }
          else if (marker_ == 0xDDU) {
            state_ = st_dri;
          }
          else if (marker_ == 0xDAU) {
            state_ = st_sos;
          }
          else if ((marker_ == 0xC0U) || (marker_ == 0xC1U)) {
            state_ = st_sof;
          }
          else if (((marker_ & 0xF0U) == 0xC0U) && (marker_ != 0xC8U)) {
            // frame of another coding: progressive, lossless or arithmetic
            return unsupported;
          }
          break;

        case st_dqt :
          // tables of 64 values, each one with its precision and number in front of it
          while (left_) {
            if (!idx_) {
              p = get(1U);
              if (!p) {
                return need_data;
              }
              wide_  = static_cast<std::uint8_t>(p[0] >> 4U);
              table_ = p[0] & 15U;
              if ((wide_ > 1U) || (table_ > 3U) || (left_ < 65U + 64U * wide_)) {
                return corrupt;
              }
              --left_;
              idx_ = 1U;
            }
            for (; idx_ <= 64U; ++idx_, left_ -= 1U + wide_) {
              p = get(1U + wide_);
              if (!p) {
                return need_data;
              }
              qt_[64U * table_ + idx_ - 1U] = static_cast<std::uint16_t>(wide_ ? detail::be16(p) : p[0]);
            }
            tables_ = static_cast<std::uint8_t>(tables_ | (16U << table_));
            idx_    = 0U;
          }
          state_ = st_marker;
          break;

        case st_sof :
          if (!idx_) {
            // precision, height, width and number of components
            p = get(6U);
            if (!p) {
              return need_data;
            }
            ncomp_ = p[5];
            if (frame_ || !detail::be16(p + 3U) || (left_ != 6U + 3U * ncomp_)) {
              return corrupt;
            }
            if ((p[0] != 8U) || !detail::be16(p + 1U) || ((ncomp_ != 1U) && (ncomp_ != 3U))) {
              // samples of 12 bit, a height which follows behind the scan, CMYK
              return unsupported;
            }
            info_.height = static_cast<std::uint16_t>(detail::be16(p + 1U));
            info_.width  = static_cast<std::uint16_t>(detail::be16(p + 3U));
            info_.bpp    = static_cast<std::uint8_t>(8U * ncomp_);
            idx_         = 1U;
          }
          for (; idx_ <= ncomp_; ++idx_) {
            // identifier, sampling factors and quantization table of a component
            p = get(3U);
            if (!p) {
              return need_data;
            }
            comp_type& c = comp_[idx_ - 1U];
            c.id = p[0];
            c.h  = static_cast<std::uint8_t>(p[1] >> 4U);
            c.v  = p[1] & 15U;
            c.tq = p[2];
            if (c.tq > 3U) {
              return corrupt;
            }
          }
          {
            const result_type r = frame();
            if (r != need_data) {
              return r;
            }
          }
          state_ = st_marker;
          break;

        case st_dht :
          // tables, each one with its class and number, the number of codes of every length and the symbols
          while (left_) {
            if (!idx_) {
              p = get(1U);
              if (!p) {
                return need_data;
              }
              if (((p[0] >> 4U) > 1U) || ((p[0] & 15U) > 3U) || (left_ < 17U)) {
                return corrupt;
              }
              if ((p[0] & 15U) > 1U) {
                // more than two tables of a class
                return unsupported;
              }
              table_ = static_cast<std::uint8_t>(2U * (p[0] >> 4U) + (p[0] & 15U));
              --left_;
              idx_ = 1U;
            }
            huff_type& h = huff_[table_];
            if (idx_ == 1U) {
              p = get(16U);
              if (!p) {
                return need_data;
              }
              // a length can't have more codes than are left by the shorter ones
              std::int32_t space = 1;
              total_ = 0U;
              for (std::uint32_t i = 0U; i < 16U; ++i) {
                h.count[i + 1U] = p[i];
                total_ += p[i];
                space   = space * 2 - p[i];
                if (space < 0) {
                  return corrupt;
                }
              }
              left_ -= 16U;
              if ((total_ > (table_ < 2U ? 16U : 162U)) || (total_ > left_)) {
                return corrupt;
              }
              idx_ = 2U;
            }
            for (; idx_ < 2U + total_; ++idx_, --left_) {
              p = get(1U);
              if (!p) {
                return need_data;
              }
              h.symbol[idx_ - 2U] = p[0];
            }
            build(h);
            tables_ = static_cast<std::uint8_t>(tables_ | (1U << table_));
            idx_    = 0U;
          }
          state_ = st_marker;
          break;

        case st_dri :
          if (left_ < 2U) {
            return corrupt;
          }
          p = get(2U);
          if (!p) {
            return need_data;
          }
          ri_    = static_cast<std::uint16_t>(detail::be16(p));
          skip_  = left_ - 2U;
          state_ = st_skip;
          break;

        case st_sos :
          if (!idx_) {
            p = get(1U);
            if (!p) {
              return need_data;
            }
            if (!frame_ || (left_ != 4U + 2U * p[0])) {
              return corrupt;
            }
            if (p[0] != ncomp_) {
              // the components come in scans of their own, so they are not complete for a pixel
              return unsupported;
            }
            idx_ = 1U;
          }
          for (; idx_ <= ncomp_; ++idx_) {
            // identifier and Huffman tables of a component
            p = get(2U);
            if (!p) {
              return need_data;
            }
            comp_type& c = comp_[idx_ - 1U];
            c.td   = static_cast<std::uint8_t>(p[1] >> 4U);
            c.ta   = p[1] & 15U;
            c.pred = 0;
            if ((p[0] != c.id) || (c.td > 1U) || (c.ta > 1U)) {
              return unsupported;
            }
            if (!(tables_ & (1U << c.td)) || !(tables_ & (4U << c.ta)) || !(tables_ & (16U << c.tq))) {
              return corrupt;
            }
          }
          // the spectral selection and the approximation are fixed for sequential coding
          p = get(3U);
          if (!p) {
            return need_data;
          }
          for (std::uint32_t i = 0U; i < 64U; ++i) {
            coef_[i] = 0;
          }
          ci_     = bi_ = k_ = 0U;
          mx_     = my_ = 0U;
          ac_     = false;
          resync_ = false;
          sym_    = NO_SYMBOL;
          mcus_   = ri_;
          show_   = shown();
          state_  = st_scan;
          break;

        case st_skip :
          if (!skip()) {
            return need_data;
          }
          state_ = st_marker;
          break;

        default :
          return scan();
      }
    }
  }
};

#endif  // VICPIC_SUPPORT_JPEG


#ifdef VICPIC_SUPPORT_XPM

///////////////////////////////////////////////////////////////////////////////
// X P M
//
// X pixmap in the XPM3 format, which is the text of a C source. Its strings have the values of the image
// (width, height, number of colors, characters per pixel), then every color, then every row of pixels.
// All text around the strings and all comments are skipped. A pixel has 1 to 4 characters, pixels of more
// characters are compared by their hash value.
// A color is taken from its key c, without that from g, g4 or m. It is #RGB, #RRGGBB or #RRRRGGGGBBBB,
// None for a transparent pixel or the name of a basic color, any other color is not drawn.
// The pixels are drawn out of the stream, the RAM buffer takes the color table: 8 byte per color,
// with the number of colors rounded up to a power of two

class xpm : public decoder
{
  // states
  enum {
    st_text = 0,      // text between the strings
    st_slash,         // text: a comment may begin
    st_comment,       // comment
    st_star,          // comment: it may end
    st_values,        // string of the values
    st_rest,          // rest of a string, which is not used
    st_key,           // string of a color: characters of its pixels
    st_color,         // string of a color: keys and their colors
    st_pixel          // string of a row of pixels
  };

  // parts of the image
  enum {
    PART_VALUES = 0,
    PART_COLORS,
    PART_PIXELS
  };

  // keys of a color in the order of their use, the best one is the last
  enum {
    KEY_NONE = 0,
    KEY_MONO,         // m
    KEY_GRAY4,        // g4
    KEY_GRAY,         // g
    KEY_COLOR,        // c
    KEY_SYMBOL        // s: symbolic name, not used
  };

  // color of the color table, which is a hash table with open addressing
  typedef struct tag_entry_type {
    std::uint32_t key;          // characters of the pixel or their hash value, 0 for an empty entry
    color_type    color;        // color
  } entry_type;

  std::uint8_t    state_;       // state
  std::uint8_t    part_;        // part of the image which the next string has
  std::uint8_t    cpp_;         // characters per pixel
  std::uint8_t    n_;           // characters of the actual pixel, or the actual value has digits
  std::uint8_t    kind_;        // color: actual key
  std::uint8_t    rank_;        // color: key of the color which is taken
  std::uint8_t    len_;         // color: length of the actual word
  bool            first_;       // color: actual word is the first one of its key
  bool            show_;        // pixel: actual row is visible
  char            word_[16];    // color: actual word in lower case
  std::uint32_t   num_[4];      // values: width, height, number of colors, characters per pixel
  std::uint32_t   idx_;         // values: actual value
  std::uint32_t   left_;        // colors which are left
  std::uint32_t   key_;         // characters of the actual pixel, the hash value of more than 4 characters
  color_type      color_;       // color: color which is taken
  std::uint32_t   x_;           // actual column
  std::uint32_t   y_;           // actual row
  std::uint32_t   mask_;        // color table: number of entries - 1
  std::uint32_t   shift_;       // color table: shift of the hash value
  std::uint32_t   last_key_;    // color table: pixel which was searched at last
  color_type      last_color_;  // color table: its color
  entry_type*     table_;       // color table


  /**
   * Get the first entry of a pixel in the color table
   * \param key Characters of the pixel
   * \return Index
   */
  inline std::uint32_t hash(std::uint32_t key) const
  {
    return (key * 0x9E3779B1U) >> shift_;
  }


  /**
   * Get the color of a pixel
   * \param key Characters of the pixel
   * \return Color in ARGB format, 0 if there's no such color
   */
  inline color_type lookup(std::uint32_t key)
  {
    // the pixel is the same as the last one in most cases
    if (key != last_key_) {
      last_key_   = key;
      last_color_ = 0U;
      std::uint32_t i = hash(key);
      for (std::uint32_t n = mask_ + 1U; n && table_[i].key; --n, i = (i + 1U) & mask_) {
        if (table_[i].key == key) {
          last_color_ = table_[i].color;
          break;
        }
      }
    }
    return last_color_;
  }


  /**
   * Get the color of a color value
   * \param s Value in lower case: #RGB, #RRGGBB, #RRRRGGGGBBBB, none or the name of a basic color
   * \param len Length of the value
   * \param color Color in ARGB format, 0 for none
   * \return False if the value is not known
   */
  static bool value(const char* s, std::uint32_t len, color_type& color)
  {
    // colors of the X11 color names
    static const struct {
      char       name[8];
      color_type color;
    } NAME[] = {
      { "none",   0x00000000U }, { "black", 0xFF000000U }, { "white",   0xFFFFFFFFU }, { "red",  0xFFFF0000U },
      { "green",  0xFF00FF00U }, { "blue",  0xFF0000FFU }, { "yellow",  0xFFFFFF00U }, { "cyan", 0xFF00FFFFU },
      { "magenta", 0xFFFF00FFU }, { "gray", 0xFFBEBEBEU }, { "grey",    0xFFBEBEBEU }
    };
    if (s[0] == '#') {
      // 1 to 4 digits per channel, its highest 8 bit are taken
      const std::uint32_t n = (len - 1U) / 3U;
      if (!n || (n > 4U) || (len != 1U + 3U * n)) {
        return false;
      }
      color = 0xFFU;
      for (std::uint32_t i = 0U; i < 3U; ++i) {
        for (std::uint32_t d = 0U; d < 2U; ++d) {
          const char          ch = s[1U + i * n + (n > 1U ? d : 0U)];
          const std::uint32_t v  = static_cast<std::uint32_t>(((ch >= '0') && (ch <= '9')) ? ch - '0' : (((ch >= 'a') && (ch <= 'f')) ? ch - 'a' + 10 : 16));
          if (v > 15U) {
            return false;
          }
          color = (color << 4U) | v;
        }
      }
      return true;
    }
    for (std::uint32_t i = 0U; (len < 8U) && (i < sizeof(NAME) / sizeof(NAME[0])); ++i) {
      std::uint32_t n = 0U;
      for (; (n < len) && (NAME[i].name[n] == s[n]); ++n) { }
      if ((n == len) && !NAME[i].name[n]) {
        color = NAME[i].color;
        return true;
      }
    }
    return false;
  }


  /**
   * Take the actual word of a color: it is a key, or the color of the last key
   */
  void word()
  {
    std::uint8_t kind = KEY_NONE;
    if (len_ == 1U) {
      kind = static_cast<std::uint8_t>((word_[0] == 'c') ? KEY_COLOR : ((word_[0] == 'g') ? KEY_GRAY : ((word_[0] == 'm') ? KEY_MONO :
                                       ((word_[0] == 's') ? KEY_SYMBOL : KEY_NONE))));
    }
    else if ((len_ == 2U) && (word_[0] == 'g') && (word_[1] == '4')) {
      kind = KEY_GRAY4;
    }
    if (kind != KEY_NONE) {
      kind_  = kind;
      first_ = true;
    }
    else if (len_) {
      // the color of a better key than the one which is taken. A name of several words is not known
      color_type color;
      if (first_ && (kind_ != KEY_SYMBOL) && (kind_ > rank_) && value(word_, len_, color)) {
        color_ = color;
        rank_  = kind_;
      }
      first_ = false;
    }
    len_ = 0U;
  }


  /**
   * Add the actual color to the color table
   */
  void add()
  {
    // the table has an entry for every color of the image, so there's an empty one
    std::uint32_t i = hash(key_);
    for (; table_[i].key && (table_[i].key != key_); i = (i + 1U) & mask_) { }
    if (key_ && !table_[i].key) {
      table_[i].key   = key_;
      table_[i].color = color_;
      info_.alpha     = info_.alpha || !(color_ >> 24U);
    }
  }


  /**
   * Take the values of the image and set it up
   * \return need_data if the image is accepted
   */
  result_type header()
  {
    if (!num_[0] || !num_[1] || !num_[2] || !num_[3]) {
      return corrupt;
    }
    if ((num_[0] > 65535U) || (num_[1] > 65535U) || (num_[3] > 255U)) {
      return unsupported;
    }
    std::uint32_t bits = 1U;
    for (; (1U << bits) < num_[2]; ++bits) { }
    table_ = static_cast<entry_type*>(alloc(sizeof(entry_type) << bits));
    if (!table_) {
      return limit_ram;
    }
    mask_  = (1U << bits) - 1U;
    shift_ = 32U - bits;
    for (std::uint32_t i = 0U; i <= mask_; ++i) {
      table_[i].key = 0U;
    }
    info_.width  = static_cast<std::uint16_t>(num_[0]);
    info_.height = static_cast<std::uint16_t>(num_[1]);
    info_.bpp    = 24U;
    setup(num_[0], num_[1]);
    average();
    left_ = num_[2];
    cpp_  = static_cast<std::uint8_t>(num_[3]);
    part_ = PART_COLORS;
    return need_data;
  }


  /**
   * Begin the next string
   */
  void open()
  {
    key_ = 0U;
    n_   = 0U;
    if (part_ == PART_VALUES) {
      idx_    = 0U;
      num_[0] = num_[1] = num_[2] = num_[3] = 0U;
      state_  = st_values;
    }
    else if (part_ == PART_COLORS) {
      state_ = st_key;
    }
    else {
      x_    = 0U;
      show_ = row(y_);
      if (show_) {
        seek(0U);
      }
      state_ = st_pixel;
    }
  }

public:

  /**
   * ctor
   * \param out Output which draws the image
   * \param ram RAM buffer
   * \param ram_size Size of the RAM buffer in bytes
   */
  xpm(output& out, void* ram, std::size_t ram_size)
    : decoder(out, ram, ram_size)
  {
    start();
  }

protected:

  virtual void start() override
  {
    state_    = st_text;
    part_     = PART_VALUES;
    y_        = 0U;
    last_key_ = last_color_ = 0U;
  }


  virtual result_type parse() override
  {
    while (in_ < end_) {
      const std::uint8_t ch = *in_++;
      switch (state_) {
        case st_text :
        case st_slash :
          if (ch == '"') {
            open();
          }
          else {
            state_ = static_cast<std::uint8_t>(((state_ == st_slash) && (ch == '*')) ? st_comment : ((ch == '/') ? st_slash : st_text));
          }
          break;

        case st_comment :
        case st_star :
          state_ = static_cast<std::uint8_t>(((state_ == st_star) && (ch == '/')) ? st_text : ((ch == '*') ? st_star : st_comment));
          break;

        case st_values :
          if ((ch >= '0') && (ch <= '9')) {
            // a value which is too big stays too big
            num_[idx_] = num_[idx_] < 100000U ? num_[idx_] * 10U + ch - '0' : num_[idx_];
            n_         = 1U;
          }
          else if ((ch == ' ') || (ch == '\t') || (ch == '"')) {
            idx_ += n_;
            n_    = 0U;
            if ((idx_ == 4U) || (ch == '"')) {
              // all values are there, further ones are not used
              const result_type r = (idx_ == 4U) ? header() : corrupt;
              if (r != need_data) {
                return r;
              }
              state_ = static_cast<std::uint8_t>((ch == '"') ? st_text : st_rest);
            }
          }
          else {
            return corrupt;
          }
          break;

        case st_rest :
          state_ = static_cast<std::uint8_t>((ch == '"') ? st_text : st_rest);
          break;

        case st_key :
          if (ch == '"') {
            return corrupt;
          }
          key_ = (n_ < 4U) ? ((key_ << 8U) | ch) : ((key_ * 0x01000193U) ^ ch);
          if (++n_ == cpp_) {
            kind_  = rank_ = KEY_NONE;
            len_   = 0U;
            color_ = 0U;
            state_ = st_color;
          }
          break;

        case st_color :
          if ((ch == ' ') || (ch == '\t') || (ch == '"')) {
            word();
            if (ch == '"') {
              add();
              part_  = static_cast<std::uint8_t>(--left_ ? PART_COLORS : PART_PIXELS);
              state_ = st_text;
            }
          }
          else if (len_ < sizeof(word_)) {
            word_[len_++] = static_cast<char>(((ch >= 'A') && (ch <= 'Z')) ? ch + 32U : ch);
          }
          else {
            // a word which is too long is no key and no known color
            word_[0] = '?';
          }
          break;

        default :
          if (ch == '"') {
            if (++y_ == info_.height) {
              return complete;
            }
            state_ = st_text;
          }
          else {
            key_ = (n_ < 4U) ? ((key_ << 8U) | ch) : ((key_ * 0x01000193U) ^ ch);
            if (++n_ == cpp_) {
              // pixels behind the width are not used
              if (show_ && (x_ < info_.width) && next()) {
                put(lookup(key_));
              }
              ++x_;
              key_ = 0U;
              n_   = 0U;
            }
          }
          break;
      }
    }
    return need_data;
  }
};

#endif  // VICPIC_SUPPORT_XPM


#ifdef VICPIC_SUPPORT_GIF

///////////////////////////////////////////////////////////////////////////////
// G I F
//
// Graphics Interchange Format (GIF87a and GIF89a) with a global or local color table, a transparent
// color and interlace. The size of the image is the logical screen, the first image of the file is drawn
// at its position in it. All further images of an animation and all other extensions are not used.
// The dictionary of the decompressor has a pixel and the code of its prefix per code. The string of a code
// is drawn from its begin without a stack: the links to the prefixes are turned around, followed and
// turned back.
// The RAM buffer takes the color table (3 byte per color) and the dictionary (2.5 byte per code, up to
// 9.6 KB). The dictionary takes what the RAM buffer has, the decoding is stopped only if the file uses a
// code which has no room. ram_needed() is the worst case of the image size, which has not more codes
// than pixels, and if the image is complete what the file has really used

class gif : public decoder
{
  // states
  enum {
    st_header = 0,    // signature and logical screen
    st_table,         // color table
    st_block,         // begin of a block
    st_extension,     // extension: label
    st_sub,           // extension: sub blocks
    st_control,       // extension: graphic control
    st_image,         // image descriptor
    st_code,          // code size of the image data
    st_data           // image data
  };

  enum {
    CODES   = 4096,   // codes of a full dictionary
    NONE    = 0xFFFF, // no code, no transparent color
    CONTROL = 0xF9    // label of the graphic control extension
  };

  std::uint8_t    state_;         // state
  std::uint8_t    label_;         // label of the extension
  std::uint8_t    block_;         // bytes which are left of the sub block
  std::uint8_t    width_;         // bits of a code
  std::uint8_t    nbits_;         // bits in the bit buffer
  std::uint8_t    pass_;          // pass of an interlaced image
  bool            interlace_;     // image is interlaced
  bool            visible_;       // actual row is visible
  std::uint16_t   colors_;        // colors of the color table
  std::uint16_t   trans_;         // transparent color
  std::uint16_t   clear_;         // clear code, the codes below are the colors
  std::uint16_t   free_;          // next code of the dictionary
  std::uint16_t   prev_;          // previous code
  std::uint16_t   size_;          // codes which the dictionary can take
  std::uint16_t   worst_;         // codes of the worst case
  std::uint16_t   used_;          // codes which are used
  std::uint16_t   left_;          // left of the image in the logical screen
  std::uint16_t   top_;           // top of the image in the logical screen
  std::uint16_t   w_;             // width of the image
  std::uint16_t   h_;             // height of the image
  std::uint16_t   x_;             // actual column of the image
  std::uint32_t   y_;             // actual row of the image
  std::uint32_t   idx_;           // actual byte of the color table
  std::uint32_t   left_px_;       // pixels which are left
  std::uint32_t   acc_;           // bit buffer
  std::uint8_t*   palette_;       // color table: red, green and blue
  std::uint8_t*   dict_;          // dictionary: the pixels, the low bytes of the links and their high nibbles


  /**
   * Get the size of a dictionary
   * \param n Number of codes
   * \return Size in bytes
   */
  static inline std::size_t bytes(std::size_t n)
  {
    return 2U * n + (n + 1U) / 2U;
  }


  /**
   * Get the link of a code
   * \param i Index of the code in the dictionary
   * \return Code of its prefix
   */
  inline std::uint32_t link(std::uint32_t i) const
  {
    return dict_[size_ + i] | ((static_cast<std::uint32_t>(dict_[2U * size_ + (i >> 1U)] >> ((i & 1U) << 2U)) & 0x0FU) << 8U);
  }


  /**
   * Set the link of a code
   * \param i Index of the code in the dictionary
   * \param code Code of its prefix
   */
  inline void link(std::uint32_t i, std::uint32_t code)
  {
    std::uint8_t& high = dict_[2U * size_ + (i >> 1U)];
    dict_[size_ + i]   = static_cast<std::uint8_t>(code);
    high = static_cast<std::uint8_t>((i & 1U) ? ((high & 0x0FU) | ((code >> 4U) & 0xF0U)) : ((high & 0xF0U) | (code >> 8U)));
  }


  /**
   * Take the RAM of a color table, it replaces the one which is there
   * \param flags Flags of the logical screen or of the image, the lowest 3 bit are the size of the table
   * \return False if the RAM buffer is too small
   */
  bool table(std::uint32_t flags)
  {
    shrink(3U * colors_, 0U);
    colors_   = static_cast<std::uint16_t>(2U << (flags & 7U));
    info_.bpp = static_cast<std::uint8_t>((flags & 7U) + 1U);
    palette_  = static_cast<std::uint8_t*>(alloc(3U * colors_));
    idx_      = 0U;
    state_    = st_table;
    return palette_ != nullptr;
  }


  /**
   * Draw the next pixel of the image
   * \param v Pixel, the index of its color
   */
  void draw(std::uint32_t v)
  {
    if (!left_px_) {
      // pixels behind the image are not used
      return;
    }
    if (!x_) {
      // the image is clipped by the logical screen
      visible_ = (top_ + y_ < info_.height) && row(top_ + y_);
      if (visible_) {
        seek(left_);
      }
    }
    if (visible_ && (static_cast<std::uint32_t>(left_) + x_ < info_.width) && next()) {
      color_type c = 0U;
      if ((v != trans_) && (v < colors_)) {
        const std::uint8_t* p = palette_ + 3U * v;
        c = 0xFF000000U | (static_cast<std::uint32_t>(p[0]) << 16U) | (static_cast<std::uint32_t>(p[1]) << 8U) | p[2];
      }
      put(c);
    }
    --left_px_;
    if (++x_ == w_) {
      x_ = 0U;
#ifdef VICPIC_SUPPORT_INTERLACE
      if (interlace_) {
        // the passes have the rows 0, 8, 16 .. then 4, 12 .. then 2, 6 .. then 1, 3 ..
        y_ += pass_ ? (16U >> pass_) : 8U;
        while ((y_ >= h_) && (pass_ < 3U)) {
          y_ = 8U >> ++pass_;
        }
        return;
      }
#endif
      ++y_;
    }
  }


  /**
   * Draw the string of a code
   * \param code Code
   * \return First pixel of the string
   */
  std::uint32_t string(std::uint32_t code)
  {
    const std::uint32_t first = clear_ + 2U;
    std::uint32_t       to    = 0U;
    // turn the links around, a code below the dictionary is the first pixel and ends the chain
    while (code >= first) {
      const std::uint32_t prefix = link(code - first);
      link(code - first, to);
      to   = code;
      code = prefix;
    }
    const std::uint32_t pixel = code;
    draw(pixel);
    // follow the links to the end of the string and turn them back
    while (to >= first) {
      const std::uint32_t next = link(to - first);
      link(to - first, code);
      draw(dict_[to - first]);
      code = to;
      to   = next;
    }
    return pixel;
  }


  /**
   * Decode a code
   * \param code Code
   * \return need_data if the image goes on
   */
  result_type decode(std::uint32_t code)
  {
    const std::uint32_t first = clear_ + 2U;
    if (code == clear_) {
      free_  = static_cast<std::uint16_t>(first);
      prev_  = NONE;
      width_ = 0U;
      for (std::uint32_t n = clear_; n; n >>= 1U) {
        ++width_;
      }
      return need_data;
    }
    if (prev_ == NONE) {
      // the first code is a pixel
      if (code > clear_) {
        return corrupt;
      }
      draw(code);
    }
    else {
      // a code which is not in the dictionary by now is the previous string and its first pixel
      const std::uint32_t known = code < free_ ? code : prev_;
      if ((code > free_) || (code == clear_ + 1U)) {
        // also the end code: the image has pixels left
        return corrupt;
      }
      if (known >= size_ + first) {
        return limit_ram;
      }
      used_ = static_cast<std::uint16_t>(((known >= first) && (known - first >= used_)) ? known - first + 1U : used_);
      const std::uint32_t pixel = string(known);
      if (known != code) {
        draw(pixel);
      }
      if (free_ < CODES) {
        // the new code is the previous string and the first pixel of this one. Without room it is not kept
        if (free_ < size_ + first) {
          dict_[free_ - first] = static_cast<std::uint8_t>(pixel);
          link(free_ - first, prev_);
        }
        if ((++free_ == (1U << width_)) && (width_ < 12U)) {
          ++width_;
        }
      }
    }
    prev_ = static_cast<std::uint16_t>(code);
    if (!left_px_) {
      shrink(bytes(worst_), bytes(used_));
      return complete;
    }
    return need_data;
  }

public:

  /**
   * ctor
   * \param out Output which draws the image
   * \param ram RAM buffer for the color table and the dictionary
   * \param ram_size Size of the RAM buffer in bytes
   */
  gif(output& out, void* ram, std::size_t ram_size)
    : decoder(out, ram, ram_size)
  {
    start();
  }

protected:

  virtual void start() override
  {
    state_   = st_header;
    colors_  = 0U;
    trans_   = NONE;
    w_       = 0U;
    palette_ = nullptr;
    dict_    = nullptr;
  }


  virtual result_type parse() override
  {
    for (;;) {
      const std::uint8_t* p = nullptr;
      switch (state_) {
        case st_header :
          // signature, version and logical screen: width, height, flags, background color and aspect ratio
          p = get(13U);
          if (!p) {
            return need_data;
          }
          if ((p[0] != 'G') || (p[1] != 'I') || (p[2] != 'F') || !(p[6] | p[7]) || !(p[8] | p[9])) {
            return corrupt;
          }
          info_.width  = static_cast<std::uint16_t>(p[6] | (p[7] << 8U));
          info_.height = static_cast<std::uint16_t>(p[8] | (p[9] << 8U));
          setup(info_.width, info_.height);
          state_ = st_block;
          if ((p[10] & 0x80U) && !table(p[10])) {
            return limit_ram;
          }
          break;

        case st_table :
          for (; idx_ < 3U * colors_; ++idx_) {
            if (in_ == end_) {
              return need_data;
            }
            palette_[idx_] = *in_++;
          }
          // the global table is in front of the blocks, the local one in front of the image data
          state_ = static_cast<std::uint8_t>(w_ ? st_code : st_block);
          break;

        case st_block :
        case st_extension :
          p = get(1U);
          if (!p) {
            return need_data;
          }
          if (state_ == st_extension) {
            label_ = p[0];
            state_ = st_sub;
          }
          else if ((p[0] != ',') && (p[0] != '!')) {
            // also the trailer: the file has no image
            return corrupt;
          }
          else {
            state_ = static_cast<std::uint8_t>(p[0] == ',' ? st_image : st_extension);
          }
          break;

        case st_sub :
          if (!skip()) {
            return need_data;
          }
          p = get(1U);
          if (!p) {
            return need_data;
          }
          skip_ = p[0];
          if (!skip_) {
            state_ = st_block;
          }
          else if ((label_ == CONTROL) && (skip_ == 4U)) {
            skip_  = 0U;
            state_ = st_control;
          }
          break;

        case st_control :
          // flags, delay time and transparent color
          p = get(4U);
          if (!p) {
            return need_data;
          }
          info_.alpha = (p[0] & 1U) != 0U;
          trans_      = info_.alpha ? p[3] : static_cast<std::uint16_t>(NONE);
          state_      = st_sub;
          break;

        case st_image :
          // left, top, width, height and flags
          p = get(9U);
          if (!p) {
            return need_data;
          }
          left_ = static_cast<std::uint16_t>(p[0] | (p[1] << 8U));
          top_  = static_cast<std::uint16_t>(p[2] | (p[3] << 8U));
          w_    = static_cast<std::uint16_t>(p[4] | (p[5] << 8U));
          h_    = static_cast<std::uint16_t>(p[6] | (p[7] << 8U));
          if (!w_ || !h_) {
            return corrupt;
          }
          interlace_ = (p[8] & 0x40U) != 0U;
#ifndef VICPIC_SUPPORT_INTERLACE
          if (interlace_) {
            return unsupported;
          }
#endif
          state_ = st_code;
          if (p[8] & 0x80U) {
            if (!table(p[8])) {
              return limit_ram;
            }
          }
          else if (!colors_) {
            return corrupt;
          }
          break;

        case st_code :
          // code size: the bits of a pixel, at least 2
          p = get(1U);
          if (!p) {
            return need_data;
          }
          if ((p[0] < 2U) || (p[0] > 8U)) {
            return corrupt;
          }
          {
            std::size_t size;
            clear_   = static_cast<std::uint16_t>(1U << p[0]);
            left_px_ = static_cast<std::uint32_t>(w_) * h_;
            worst_   = static_cast<std::uint16_t>(left_px_ < CODES - 2U - clear_ ? left_px_ : CODES - 2U - clear_);
            if (!interlace_) {
              average(bytes(worst_));
            }
            dict_    = rest(size);
            size     = size * 2U / 5U;
            size_    = static_cast<std::uint16_t>(size < worst_ ? size : worst_);
            (void)alloc(bytes(worst_));
          }
          used_  = x_ = 0U;
          y_     = acc_ = 0U;
          pass_  = nbits_ = block_ = 0U;
          (void)decode(clear_);
          state_ = st_data;
          break;

        default :
          // image data: sub blocks of codes, the lowest bit first
          for (;;) {
            if (in_ == end_) {
              return need_data;
            }
            if (!block_) {
              block_ = *in_++;
              if (!block_) {
                // end of the image data, pixels are left
                return corrupt;
              }
              continue;
            }
            acc_   |= static_cast<std::uint32_t>(*in_++) << nbits_;
            nbits_  = static_cast<std::uint8_t>(nbits_ + 8U);
            --block_;
            while (nbits_ >= width_) {
              // a code may change the bits of the next one
              const std::uint32_t code = acc_ & ((1U << width_) - 1U);
              acc_  >>= width_;
              nbits_  = static_cast<std::uint8_t>(nbits_ - width_);
              const result_type r = decode(code);
              if (r != need_data) {
                return r;
              }
            }
          }
      }
    }
  }
};

#endif  // VICPIC_SUPPORT_GIF


#ifdef VICPIC_SUPPORT_RAW

///////////////////////////////////////////////////////////////////////////////
// R A W
//
// Pixels without a header, like an array in the source or a part of a frame buffer. Size and format
// are set by set() before the image is begun. The rows come from the top, the pixels from the left:
// L1        1 bit per pixel, the lowest bit first, a row begins with a new byte. A set bit is drawn in the color of set()
// RGB332    1 byte:  RRRGGGBB
// RGB555    2 byte:  0RRRRRGG GGGBBBBB, the low byte first
// RGB565    2 byte:  RRRRRGGG GGGBBBBB, the low byte first
// RGB888    3 byte:  blue, green, red
// ARGB8888  4 byte:  blue, green, red, alpha
// The lower bits of a color with less than 8 bit are 0. A RAM buffer is only taken to scale down smoothly

class raw : public decoder
{
public:

  // pixel format
  typedef enum tag_pixel_type {
    L1 = 0,
    RGB332,
    RGB555,
    RGB565,
    RGB888,
    ARGB8888
  } pixel_type;

private:

  std::uint8_t    format_;    // pixel format
  std::uint16_t   w_;         // width
  std::uint16_t   h_;         // height
  std::uint16_t   x_;         // actual column
  std::uint16_t   y_;         // actual row
  bool            visible_;   // actual row is visible
  color_type      color_;     // color of a set bit

public:

  /**
   * ctor
   * \param out Output which draws the image
   * \param ram RAM buffer, nullptr for none
   * \param ram_size Size of the RAM buffer in bytes
   */
  raw(output& out, void* ram = nullptr, std::size_t ram_size = 0U)
    : decoder(out, ram, ram_size)
    , format_(L1)
    , w_(0U)
    , h_(0U)
    , color_(0xFFFFFFFFU)
  {
    start();
  }


  /**
   * Set size and format of the image, before it is begun
   * \param width Width in pixel
   * \param height Height in pixel
   * \param format Pixel format
   * \param color Color of the set bits of the format L1, in ARGB format
   */
  void set(std::uint16_t width, std::uint16_t height, pixel_type format, color_type color = 0xFFFFFFFFU)
  {
    w_      = width;
    h_      = height;
    format_ = static_cast<std::uint8_t>(format);
    color_  = color;
  }

protected:

  virtual void start() override
  {
    info_.width  = w_;
    info_.height = h_;
    info_.bpp    = static_cast<std::uint8_t>(format_ == L1 ? 1U : (format_ == RGB332 ? 8U : (format_ <= RGB565 ? 16U : (format_ == RGB888 ? 24U : 32U))));
    info_.alpha  = (format_ == L1) || (format_ == ARGB8888);
    x_ = y_ = 0U;
    if (w_ && h_) {
      setup(w_, h_);
      average();
    }
  }


  virtual result_type parse() override
  {
    if (!w_ || !h_ || (format_ > ARGB8888)) {
      return corrupt;
    }
    const std::uint32_t unit = format_ == L1 ? 1U : info_.bpp / 8U;
    while (y_ < h_) {
      if (!x_) {
        visible_ = row(y_);
        if (visible_) {
          seek(0U);
        }
      }
      const std::uint8_t* p = get(unit);
      if (!p) {
        return need_data;
      }
      // a byte of the format L1 has up to 8 pixels
      for (std::uint32_t bit = 0U; (bit < (format_ == L1 ? 8U : 1U)) && (x_ < w_); ++bit, ++x_) {
        if (!visible_ || !next()) {
          continue;
        }
        const std::uint32_t v = p[0] | (unit > 1U ? static_cast<std::uint32_t>(p[1]) << 8U : 0U);
        switch (format_) {
          case L1 :
            put(((v >> bit) & 1U) ? color_ : 0U);
            break;
          case RGB332 :
            put(0xFF000000U | ((v & 0xE0U) << 16U) | ((v & 0x1CU) << 11U) | ((v & 0x03U) << 6U));
            break;
          case RGB555 :
            put(0xFF000000U | ((v & 0x7C00U) << 9U) | ((v & 0x03E0U) << 6U) | ((v & 0x001FU) << 3U));
            break;
          case RGB565 :
            put(0xFF000000U | ((v & 0xF800U) << 8U) | ((v & 0x07E0U) << 5U) | ((v & 0x001FU) << 3U));
            break;
          default :
            put((format_ == RGB888 ? 0xFF000000U : static_cast<std::uint32_t>(p[3]) << 24U) | (static_cast<std::uint32_t>(p[2]) << 16U) | v);
            break;
        }
      }
      if (x_ == w_) {
        x_ = 0U;
        ++y_;
      }
    }
    return complete;
  }
};

#endif  // VICPIC_SUPPORT_RAW


///////////////////////////////////////////////////////////////////////////////
// A N Y
//
// Decoder for an image file of any format: it has a decoder of every format which is switched on and
// takes the one of the format which it detects by the first bytes of the file. All decoders use the same
// RAM buffer, which has to be big enough for the formats that may come.
// The output is given with the image, so one object can be shared by all which draw images, one image at a
// time: a begin() ends the image before. Raw pixels have no signature and are not detected

class any
{
  // output of the decoders, it draws to the output of the actual image
  class forward : public output
  {
  public:
    output* target;

    forward()
      : target(nullptr)
    { }

    virtual void pixel(std::int16_t x, std::int16_t y, color_type color) override
    {
      target->pixel(x, y, color);
    }

    virtual void box(const rect_type& rect, color_type color) override
    {
      target->box(rect, color);
    }

    virtual void done(result_type result) override
    {
      target->done(result);
    }
  };

  forward         out_;         // output of the decoders
#ifdef VICPIC_SUPPORT_JPEG
  jpeg            jpeg_;
#endif
#ifdef VICPIC_SUPPORT_PNG
  png             png_;
#endif
#ifdef VICPIC_SUPPORT_BMP
  bmp             bmp_;
#endif
#ifdef VICPIC_SUPPORT_ICO
  ico             ico_;
#endif
#ifdef VICPIC_SUPPORT_XPM
  xpm             xpm_;
#endif
#ifdef VICPIC_SUPPORT_GIF
  gif             gif_;
#endif
  decoder*        decoder_;     // decoder of the detected format
  rect_type       box_;         // target box
  scale_type      scale_;       // scale mode
  result_type     result_;      // result as long as there is no decoder
  format_type     format_;      // detected format
  info_type       info_;        // image information as long as there is no decoder
  std::uint8_t    start_[6];    // first bytes of the file
  std::uint8_t    fill_;        // number of the first bytes

public:

  /**
   * ctor
   * \param ram RAM buffer of the decoders
   * \param ram_size Size of the RAM buffer in bytes
   */
  any(void* ram, std::size_t ram_size)
    : out_()
#ifdef VICPIC_SUPPORT_JPEG
    , jpeg_(out_, ram, ram_size)
#endif
#ifdef VICPIC_SUPPORT_PNG
    , png_(out_, ram, ram_size)
#endif
#ifdef VICPIC_SUPPORT_BMP
    , bmp_(out_, ram, ram_size)
#endif
#ifdef VICPIC_SUPPORT_ICO
    , ico_(out_, ram, ram_size)
#endif
#ifdef VICPIC_SUPPORT_XPM
    , xpm_(out_, ram, ram_size)
#endif
#ifdef VICPIC_SUPPORT_GIF
    , gif_(out_, ram, ram_size)
#endif
    , decoder_(nullptr)
    , scale_(fit)
    , result_(complete)
    , format_(format_unknown)
    , fill_(0U)
  {
    (void)ram;
    (void)ram_size;
    box_.left   = box_.top = box_.right = box_.bottom = 0;
    info_.width = info_.height = 0U;
    info_.bpp   = 0U;
    info_.alpha = false;
  }


  /**
   * Begin a new image
   * \param out Output which draws the image
   * \param box Target box in device pixel, right and bottom are outside. Nothing is drawn outside of the box
   * \param scale Scale mode
   */
  void begin(output& out, const rect_type& box, scale_type scale = fit)
  {
    out_.target = &out;
    decoder_    = nullptr;
    box_        = box;
    scale_      = scale;
    result_     = need_data;
    format_     = format_unknown;
    fill_       = 0U;
  }


  /**
   * Decode the next packet of the image, the format is detected by the first 6 bytes
   * \param data Packet
   * \param len Length of the packet in bytes, any length
   * \return need_data if the image is not complete, complete if it is drawn, else the reason why the decoding
   *         is stopped: unsupported also for an unknown format and for one which is switched off
   */
  result_type write(const std::uint8_t* data, std::size_t len)
  {
    if (!decoder_) {
      if (result_ != need_data) {
        return result_;
      }
      for (; (fill_ < sizeof(start_)) && len; --len) {
        start_[fill_++] = *data++;
      }
      if (fill_ < sizeof(start_)) {
        return need_data;
      }
      format_ = detect(start_, sizeof(start_));
      switch (format_) {
#ifdef VICPIC_SUPPORT_JPEG
        case format_jpeg : decoder_ = &jpeg_; break;
#endif
#ifdef VICPIC_SUPPORT_PNG
        case format_png  : decoder_ = &png_;  break;
#endif
#ifdef VICPIC_SUPPORT_BMP
        case format_bmp  : decoder_ = &bmp_;  break;
#endif
#ifdef VICPIC_SUPPORT_ICO
        case format_ico  : decoder_ = &ico_;  break;
#endif
#ifdef VICPIC_SUPPORT_XPM
        case format_xpm  : decoder_ = &xpm_;  break;
#endif
#ifdef VICPIC_SUPPORT_GIF
        case format_gif  : decoder_ = &gif_;  break;
#endif
        default          : break;
      }
      if (!decoder_) {
        result_ = unsupported;
        out_.done(result_);
        return result_;
      }
      decoder_->begin(box_, scale_);
      (void)decoder_->write(start_, sizeof(start_));
    }
    return decoder_->write(data, len);
  }


  /**
   * Get the result of the image
   * \return Result like returned by write()
   */
  inline result_type result() const
  {
    return decoder_ ? decoder_->result() : result_;
  }


  /**
   * Get the image information
   * \return Information, the width is 0 as long as the header of the image is not decoded
   */
  inline const info_type& info() const
  {
    return decoder_ ? decoder_->info() : info_;
  }


  /**
   * Get the size of the RAM buffer which the image needs
   * \return Size in bytes for a buffer which is aligned to 4 byte, valid if the header of the image is decoded
   */
  inline std::size_t ram_needed() const
  {
    return decoder_ ? decoder_->ram_needed() : 0U;
  }


  /**
   * Get the format of the image
   * \return Format, format_unknown as long as the first 6 bytes are not there
   */
  inline format_type format() const
  {
    return format_;
  }
};


} // namespace vicpic

#endif  // _VICPIC_H_
