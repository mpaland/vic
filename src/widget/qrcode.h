///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2014-2026, PALANDesign Hannover, Germany
//
// \license The MIT License (MIT)
//
// This file is part of the vic library.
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
// \brief QR code widget: a text as QR code (model 2, ISO/IEC 18004), e.g. an URL, a WiFi login or a vCard
//
// Usage:
// vic::widget::qrcode<>::config_type _cfg = { { 10, 10, 110, 110 }, vic::widget::qrcode<>::ecc_medium, 2U,
//                                             vic::color::black, vic::color::white };
// vic::widget::qrcode<> qr(_head, _cfg);
// qr.init();
// qr.set_text("https://github.com/mpaland/vic");
//
// Configuration:
// - Max_Version (template parameter, 1 to 40) is the biggest QR version and sets the RAM of the widget: two module
//   matrices and a codeword buffer, 1160 byte for the default version 10 (57 x 57 modules), 11540 byte for version 40
// - rect is the widget area, the code is centered in it with the biggest module size (integer pixel per module)
//   which fits the code and its quiet zone into the rect
// - ecc is the error correction level, the part of the code which can be restored: ecc_low 7 %, ecc_medium 15 %,
//   ecc_quartile 25 %, ecc_high 30 %
// - quiet_zone is the light margin around the code in modules, 4 by the standard, most scanners read 2
// - color_fg is the color of the dark modules, color_bg the color of the light modules, the quiet zone and the rest
//   of the rect, scanners need a dark code on a light background. An e-paper head does not swap them (picture mode)
// - place() gives the widget a new rect, the module size follows it. show(false) hides it
//
// Behavior:
// - set_text() encodes the text in the smallest mode which holds all its chars: numeric (digits only), alphanumeric
//   (digits, upper case letters and " $%*+-./:") or byte (any text, UTF-8 as it is), in the smallest version which
//   holds it and with the mask of the lowest penalty (ISO/IEC 18004 rules)
// - a text which needs a bigger version than Max_Version is rejected: set_text() returns false, the code stays
// - a new text with the same version draws only the modules which changed, a new version redraws the widget
// - color_bg color::none leaves the light modules untouched (transparent), a new text needs a cleared area then
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_WIDGET_QRCODE_H_
#define _VIC_WIDGET_QRCODE_H_

#include "widget.h"


namespace vic {
namespace widget {


template<std::uint8_t Max_Version = 10U>
class qrcode : public base
{
  static_assert((Max_Version >= 1U) && (Max_Version <= 40U), "Max_Version must be 1 to 40");

public:
  // error correction level, the part of the code which can be restored
  typedef enum tag_ecc_type {
    ecc_low = 0,    // 7 %
    ecc_medium,     // 15 %
    ecc_quartile,   // 25 %
    ecc_high        // 30 %
  } ecc_type;

  // configuration
  typedef struct tag_config_type {
    rect_type         rect;         // widget area, the code is centered in it
    ecc_type          ecc;          // error correction level
    std::uint8_t      quiet_zone;   // light margin around the code in modules, 4 by the standard
    color::value_type color_fg;     // color of the dark modules
    color::value_type color_bg;     // color of the light modules and the rest of the rect, color::none to leave it untouched
  } config_type;

private:
  // modules per side of the biggest code
  static constexpr std::uint16_t MAX_SIZE     = static_cast<std::uint16_t>(17U + 4U * Max_Version);
  // bytes of a module matrix
  static constexpr std::uint16_t MATRIX_BYTES = static_cast<std::uint16_t>((MAX_SIZE * MAX_SIZE + 7U) / 8U);
  // data and ECC codewords of the biggest code: the modules without the function patterns, see raw_codewords()
  static constexpr std::uint16_t CODEWORDS    = static_cast<std::uint16_t>((((16U * Max_Version + 128U) * Max_Version + 64U)
                                                - (Max_Version >= 2U ? (25U * (Max_Version / 7U + 2U) - 10U) * (Max_Version / 7U + 2U) - 55U : 0U)
                                                - (Max_Version >= 7U ? 36U : 0U)) / 8U);

  // geometry of a code
  typedef struct tag_layout_type {
    std::uint8_t  version;    // version 1 to 40
    std::uint8_t  size;       // modules per side
    std::uint8_t  count;      // alignment pattern positions per axis
    std::uint8_t  pos[7];     // alignment pattern center positions
  } layout_type;

  dc            dc_;                        // drawing context
  config_type   config_;                    // configuration
  std::uint8_t  version_;                   // version of the shown code, 0 for none
  bool          front_;                     // index of the matrix of the shown code
  std::uint8_t  matrix_[2][MATRIX_BYTES];   // matrices of the shown and of the new code, bit y * size + x is a dark module
  std::uint8_t  codewords_[CODEWORDS];      // data and ECC codewords of the new code, interleaved


public:
  /**
   * ctor
   * \param head Reference to the head driver
   * \param config Configuration params
   */
  qrcode(drv& head, const config_type& config)
    : base(head)
    , dc_(head)
    , config_(config)
    , version_(0U)
    , front_(false)
  { }


  /**
   * Init: draw the widget, the background only as long as no text is set
   */
  virtual void init() final
  {
    redraw();
  }


  /**
   * Set the text of the code, only the changed modules are drawn
   * \param text Text, zero terminated, UTF-8 is encoded as it is
   * \return False if the text needs a bigger version than Max_Version, the shown code stays then
   */
  bool set_text(const char* text)
  {
    const std::uint8_t version = encode(text, matrix_[!front_]);
    if (!version) {
      return false;
    }
    front_ = !front_;
    if (version != version_) {
      version_ = version;
      redraw();
    }
    else if (visible()) {
      const std::uint16_t bytes = static_cast<std::uint16_t>((get_size() * get_size() + 7U) / 8U);
      for (std::uint16_t i = 0U; i < bytes; ++i) {
        if (matrix_[front_][i] != matrix_[!front_][i]) {
          dc_.present_lock();
          dc_.picture_mode();
          render(matrix_[!front_]);
          dc_.picture_mode(false);
          dc_.present_lock(false);
          break;
        }
      }
    }
    return true;
  }


  /**
   * Returns the version of the shown code
   * \return Version 1 to 40, 0 if no text is set
   */
  inline std::uint8_t get_version() const
  {
    return version_;
  }


  /**
   * Returns the size of the shown code
   * \return Modules per side (17 + 4 * version), 0 if no text is set
   */
  inline std::uint8_t get_size() const
  {
    return static_cast<std::uint8_t>(version_ ? 17U + 4U * version_ : 0U);
  }


  /**
   * Returns a module of the shown code
   * \param x Column, 0 is left
   * \param y Row, 0 is top
   * \return True for a dark module, false for a light one or outside of the code
   */
  bool get_module(std::uint8_t x, std::uint8_t y) const
  {
    return (x < get_size()) && (y < get_size()) && module(matrix_[front_], get_size(), x, y);
  }


  /**
   * Give the widget its place, e.g. the box of a layout part (layout.h). Nothing is drawn, init() draws it there.
   * The code is centered in the place with the biggest module size which fits
   * \param rect The new place of the widget
   */
  void place(const rect_type& rect)
  {
    config_.rect = rect;
  }


  /**
   * Redraw the control
   */
  void redraw()
  {
    if (!visible()) {
      return;
    }
    dc_.present_lock();
    dc_.picture_mode();
    if (config_.color_bg != color::none) {
      dc_.set_color(config_.color_bg);
      dc_.box(config_.rect);
    }
    render(nullptr);
    dc_.picture_mode(false);
    dc_.present_lock(false);
  }


protected:

  /**
   * Check if the vertex is inside the widget
   * \param vertex Vertex to check
   * \return true if vertex is inside
   */
  virtual bool is_inside(vertex_type vertex) const final
  {
    return config_.rect.contain(vertex);
  }


private:

  /**
   * Draw the modules of the shown code as horizontal runs
   * \param old Matrix of the previous code of the same version: only the changed modules are drawn,
   *            nullptr: the dark modules are drawn
   */
  void render(const std::uint8_t* old)
  {
    const std::uint8_t size = get_size();
    const std::int16_t side = config_.rect.width() < config_.rect.height() ? config_.rect.width() : config_.rect.height();
    const std::int16_t s    = static_cast<std::int16_t>(size ? side / (size + 2 * config_.quiet_zone) : 0);   // module size
    if (s <= 0) {
      return;   // no text or a rect too small for one pixel per module
    }
    const std::int16_t x0   = static_cast<std::int16_t>(config_.rect.left + (config_.rect.width()  - size * s) / 2);
    const std::int16_t y0   = static_cast<std::int16_t>(config_.rect.top  + (config_.rect.height() - size * s) / 2);
    const std::uint8_t* m   = matrix_[front_];
    for (std::uint8_t y = 0U; y < size; ++y) {
      for (std::uint8_t x = 0U; x < size; ) {
        const bool dark = module(m, size, x, y);
        std::uint8_t end = x;
        while ((end < size) && (module(m, size, end, y) == dark) && (old ? (module(old, size, end, y) != dark) : dark)) {
          ++end;
        }
        if (end == x) {
          ++x;
          continue;
        }
        const color::value_type c = dark ? config_.color_fg : config_.color_bg;
        if (c != color::none) {
          dc_.set_color(c);
          dc_.box({ static_cast<std::int16_t>(x0 + x * s),   static_cast<std::int16_t>(y0 + y * s),
                    static_cast<std::int16_t>(x0 + end * s), static_cast<std::int16_t>(y0 + (y + 1) * s) });
        }
        x = end;
      }
    }
  }


  /**
   * Encode a text into a module matrix
   * \param text Text, zero terminated
   * \param m Module matrix, used as data buffer on the way
   * \return Version of the code, 0 if the text needs a bigger version than Max_Version
   */
  std::uint8_t encode(const char* text, std::uint8_t* m)
  {
    // the smallest mode which holds all chars: 0 numeric, 1 alphanumeric, 2 byte
    std::uint32_t len  = 0U;
    std::uint8_t  mode = 0U;
    for (; text[len]; ++len) {
      if (len > 7089U) {
        return 0U;    // more than the numeric capacity of version 40
      }
      if ((mode == 0U) && ((text[len] < '0') || (text[len] > '9'))) {
        mode = 1U;
      }
      if ((mode == 1U) && (alnum_value(text[len]) < 0)) {
        mode = 2U;
      }
    }
    const std::uint32_t data_bits = mode == 0U ? len / 3U * 10U + (len % 3U ? len % 3U * 3U + 1U : 0U)
                                  : mode == 1U ? len / 2U * 11U + len % 2U * 6U
                                  : len * 8U;

    // the smallest version which holds the text
    std::uint8_t v = 1U;
    for (; v <= Max_Version; ++v) {
      if (!(len >> count_bits(mode, v)) && (4U + count_bits(mode, v) + data_bits <= data_codewords(v) * 8U)) {
        break;
      }
    }
    if (v > Max_Version) {
      return 0U;
    }

    // data: mode, char count, chars, terminator and pad bits, pad bytes
    const std::uint16_t data_len = data_codewords(v);
    const std::uint16_t capacity = static_cast<std::uint16_t>(data_len * 8U);
    std::uint16_t bit = 0U;
    for (std::uint16_t i = 0U; i < data_len; ++i) {
      m[i] = 0U;
    }
    put_bits(m, bit, 1U << mode, 4U);
    put_bits(m, bit, len, count_bits(mode, v));
    for (std::uint32_t i = 0U; i < len; ) {
      if (mode == 0U) {
        // three digits in 10 bit, the rest in 7 or 4 bit
        std::uint32_t value = 0U, n = 0U;
        for (; (n < 3U) && (i < len); ++n, ++i) {
          value = value * 10U + static_cast<std::uint32_t>(text[i] - '0');
        }
        put_bits(m, bit, value, static_cast<std::uint8_t>(n * 3U + 1U));
      }
      else if (mode == 1U) {
        // two chars in 11 bit, the rest in 6 bit
        if (i + 1U < len) {
          put_bits(m, bit, static_cast<std::uint32_t>(alnum_value(text[i]) * 45 + alnum_value(text[i + 1U])), 11U);
          i += 2U;
        }
        else {
          put_bits(m, bit, static_cast<std::uint32_t>(alnum_value(text[i++])), 6U);
        }
      }
      else {
        put_bits(m, bit, static_cast<std::uint8_t>(text[i++]), 8U);
      }
    }
    bit = static_cast<std::uint16_t>((bit + 4U < capacity ? bit + 4U : capacity) + 7U) & 0xFFF8U;
    for (std::uint8_t pad = 0xECU; bit < capacity; pad ^= 0xECU ^ 0x11U) {
      put_bits(m, bit, pad, 8U);
    }

    // split the data into blocks, add their ECC and interleave all of it
    const std::uint8_t  blocks  = ecc_blocks(v);
    const std::uint8_t  ecc_len = ecc_codewords(v);
    const std::uint16_t raw     = raw_codewords(v);
    const std::uint8_t  shorts  = static_cast<std::uint8_t>(blocks - raw % blocks);             // number of short blocks
    const std::uint16_t short_len = static_cast<std::uint16_t>(raw / blocks - ecc_len);         // data codewords of a short block
    std::uint8_t divisor[30], ecc[30];
    rs_divisor(divisor, ecc_len);
    const std::uint8_t* data = m;
    for (std::uint8_t b = 0U; b < blocks; ++b) {
      const std::uint16_t len_b = static_cast<std::uint16_t>(short_len + (b < shorts ? 0U : 1U));
      rs_remainder(data, len_b, divisor, ecc_len, ecc);
      for (std::uint16_t j = 0U, k = b; j < len_b; ++j, k = static_cast<std::uint16_t>(k + blocks)) {
        if (j == short_len) {
          k = static_cast<std::uint16_t>(k - shorts);
        }
        codewords_[k] = data[j];
      }
      for (std::uint16_t j = 0U, k = static_cast<std::uint16_t>(data_len + b); j < ecc_len; ++j, k = static_cast<std::uint16_t>(k + blocks)) {
        codewords_[k] = ecc[j];
      }
      data += len_b;
    }

    // the matrix: function patterns, codewords in the zig-zag columns from the right, the best mask
    const layout_type l = layout(v);
    for (std::uint16_t i = 0U; i < (l.size * l.size + 7U) / 8U; ++i) {
      m[i] = 0U;
    }
    function_patterns(m, l);
    bit = 0U;
    for (std::int16_t right = static_cast<std::int16_t>(l.size - 1U); right >= 1; right = static_cast<std::int16_t>(right - 2)) {
      if (right == 6) {
        right = 5;    // the vertical timing pattern
      }
      const bool up = ((right + 1) & 2) == 0;
      for (std::uint8_t vert = 0U; vert < l.size; ++vert) {
        const std::uint8_t y = up ? static_cast<std::uint8_t>(l.size - 1U - vert) : vert;
        for (std::int16_t j = 0; j < 2; ++j) {
          const std::uint8_t x = static_cast<std::uint8_t>(right - j);
          if (!is_function(l, x, y) && (bit < raw * 8U)) {
            if ((static_cast<unsigned>(codewords_[bit >> 3U]) >> (7U - (bit & 7U))) & 1U) {
              put(m, l.size, x, y, true);
            }
            ++bit;
          }
        }
      }
    }
    std::uint8_t  best = 0U;
    std::uint32_t best_penalty = 0xFFFFFFFFUL;
    for (std::uint8_t mask = 0U; mask < 8U; ++mask) {
      apply_mask(m, l, mask);
      format(m, l, mask);
      const std::uint32_t p = penalty(m, l.size);
      if (p < best_penalty) {
        best         = mask;
        best_penalty = p;
      }
      apply_mask(m, l, mask);   // undo
    }
    apply_mask(m, l, best);
    format(m, l, best);
    return v;
  }


  // draw the function patterns into a cleared matrix, the format bits are drawn by format()
  static void function_patterns(std::uint8_t* m, const layout_type& l)
  {
    // timing patterns
    for (std::uint8_t i = 0U; i < l.size; i = static_cast<std::uint8_t>(i + 2U)) {
      put(m, l.size, 6U, i, true);
      put(m, l.size, i, 6U, true);
    }
    // finder patterns with their separators, the rings 0, 1 and 3 around the center are dark,
    // alignment patterns (not on the finder patterns), the rings 0 and 2 are dark
    pattern(m, l.size, 3, 3, 4);
    pattern(m, l.size, static_cast<std::int16_t>(l.size - 4U), 3, 4);
    pattern(m, l.size, 3, static_cast<std::int16_t>(l.size - 4U), 4);
    for (std::uint8_t i = 0U; i < l.count; ++i) {
      for (std::uint8_t j = 0U; j < l.count; ++j) {
        if (!corner(l, i, j)) {
          pattern(m, l.size, l.pos[i], l.pos[j], 2);
        }
      }
    }
    // dark module
    put(m, l.size, 8U, static_cast<std::uint8_t>(l.size - 8U), true);
    // version information, 6 bit version and 12 bit BCH code, left of the top right and above the bottom left finder
    if (l.version >= 7U) {
      std::uint32_t rem = l.version;
      for (std::uint8_t i = 0U; i < 12U; ++i) {
        rem = (rem << 1U) ^ ((rem >> 11U) * 0x1F25U);
      }
      const std::uint32_t bits = (static_cast<std::uint32_t>(l.version) << 12U) | rem;
      for (std::uint8_t i = 0U; i < 18U; ++i) {
        const std::uint8_t a = static_cast<std::uint8_t>(l.size - 11U + i % 3U);
        const std::uint8_t b = static_cast<std::uint8_t>(i / 3U);
        put(m, l.size, a, b, (bits >> i) & 1U);
        put(m, l.size, b, a, (bits >> i) & 1U);
      }
    }
  }


  // draw a finder pattern with its separator (radius 4, the rings 2 and 4 are light) or an alignment pattern (radius 2, ring 1 is light)
  static void pattern(std::uint8_t* m, std::uint8_t size, std::int16_t cx, std::int16_t cy, std::int16_t radius)
  {
    for (std::int16_t dy = static_cast<std::int16_t>(-radius); dy <= radius; ++dy) {
      for (std::int16_t dx = static_cast<std::int16_t>(-radius); dx <= radius; ++dx) {
        const std::int16_t x = static_cast<std::int16_t>(cx + dx), y = static_cast<std::int16_t>(cy + dy);
        const std::int16_t ax = static_cast<std::int16_t>(dx < 0 ? -dx : dx), ay = static_cast<std::int16_t>(dy < 0 ? -dy : dy);
        const std::int16_t d  = ax > ay ? ax : ay;    // ring
        if ((x >= 0) && (y >= 0) && (x < size) && (y < size)) {
          put(m, size, static_cast<std::uint8_t>(x), static_cast<std::uint8_t>(y), radius == 4 ? (d != 2) && (d != 4) : d != 1);
        }
      }
    }
  }


  // draw the 15 format bits (ECC level, mask and BCH code) around the top left finder and split at the two others
  void format(std::uint8_t* m, const layout_type& l, std::uint8_t mask) const
  {
    const std::uint32_t data = ((static_cast<std::uint32_t>(config_.ecc) ^ 1U) << 3U) | mask;
    std::uint32_t rem = data;
    for (std::uint8_t i = 0U; i < 10U; ++i) {
      rem = (rem << 1U) ^ ((rem >> 9U) * 0x537U);
    }
    const std::uint32_t bits = ((data << 10U) | rem) ^ 0x5412U;
    for (std::uint8_t i = 0U; i < 15U; ++i) {
      const bool b = (bits >> i) & 1U;
      if (i < 8U) {
        put(m, l.size, 8U, static_cast<std::uint8_t>(i < 6U ? i : i + 1U), b);
        put(m, l.size, static_cast<std::uint8_t>(l.size - 1U - i), 8U, b);
      }
      else {
        put(m, l.size, static_cast<std::uint8_t>(i == 8U ? 7U : 14U - i), 8U, b);
        put(m, l.size, 8U, static_cast<std::uint8_t>(l.size - 15U + i), b);
      }
    }
  }


  // invert the data modules where the mask condition is true
  static void apply_mask(std::uint8_t* m, const layout_type& l, std::uint8_t mask)
  {
    for (std::uint8_t y = 0U; y < l.size; ++y) {
      for (std::uint8_t x = 0U; x < l.size; ++x) {
        const std::uint32_t xy = static_cast<std::uint32_t>(x) * y;
        bool invert;
        switch (mask) {
          case 0U : invert = (x + y) % 2U == 0U; break;
          case 1U : invert = y % 2U == 0U; break;
          case 2U : invert = x % 3U == 0U; break;
          case 3U : invert = (x + y) % 3U == 0U; break;
          case 4U : invert = (x / 3U + y / 2U) % 2U == 0U; break;
          case 5U : invert = xy % 2U + xy % 3U == 0U; break;
          case 6U : invert = (xy % 2U + xy % 3U) % 2U == 0U; break;
          default : invert = ((x + y) % 2U + xy % 3U) % 2U == 0U; break;
        }
        if (invert && !is_function(l, x, y)) {
          put(m, l.size, x, y, !module(m, l.size, x, y));
        }
      }
    }
  }


  /**
   * Penalty of a masked matrix by the rules of ISO/IEC 18004, the lowest one is the best mask
   * N1: runs of five or more modules of the same color in a row or column
   * N2: 2 x 2 blocks of the same color
   * N3: finder like patterns 1:1:3:1:1 with four light modules at one side
   * N4: deviation of the dark modules from 50 % in steps of 5 %
   */
  static std::uint32_t penalty(const std::uint8_t* m, std::uint8_t size)
  {
    std::uint32_t result = 0U;
    for (std::uint8_t pass = 0U; pass < 2U; ++pass) {
      for (std::uint8_t a = 0U; a < size; ++a) {
        bool          color = false;              // color of the actual run, the light quiet zone in front
        std::uint16_t run   = 0U;                 // length of the actual run
        std::uint16_t history[7] = { 0U, 0U, 0U, 0U, 0U, 0U, 0U };   // lengths of the last runs, [0] is the newest
        for (std::uint8_t b = 0U; b < size; ++b) {
          if ((pass ? module(m, size, a, b) : module(m, size, b, a)) == color) {
            if (++run == 5U) {
              result += 3U;
            }
            else if (run > 5U) {
              ++result;
            }
          }
          else {
            add_history(history, run, size);
            if (!color) {
              result += finder_count(history) * 40U;
            }
            color = !color;
            run   = 1U;
          }
        }
        // the end of the line and the light quiet zone behind it
        if (color) {
          add_history(history, run, size);
          run = 0U;
        }
        add_history(history, static_cast<std::uint16_t>(run + size), size);
        result += finder_count(history) * 40U;
      }
    }
    std::uint32_t dark = 0U;
    for (std::uint8_t y = 0U; y < size; ++y) {
      for (std::uint8_t x = 0U; x < size; ++x) {
        const bool c = module(m, size, x, y);
        dark += c ? 1U : 0U;
        if ((x + 1U < size) && (y + 1U < size) && (c == module(m, size, static_cast<std::uint8_t>(x + 1U), y)) &&
            (c == module(m, size, x, static_cast<std::uint8_t>(y + 1U))) && (c == module(m, size, static_cast<std::uint8_t>(x + 1U), static_cast<std::uint8_t>(y + 1U)))) {
          result += 3U;
        }
      }
    }
    // the smallest k with (45 - 5k) % <= dark <= (55 + 5k) %, the total is odd, so dark is never 50 %
    const std::uint32_t total = static_cast<std::uint32_t>(size) * size;
    const std::uint32_t diff  = dark * 20U > total * 10U ? dark * 20U - total * 10U : total * 10U - dark * 20U;
    return result + ((diff + total - 1U) / total - 1U) * 10U;
  }


  // add a run to the history of the finder like pattern detection, the first run gets the light quiet zone in front
  static void add_history(std::uint16_t* history, std::uint16_t run, std::uint8_t size)
  {
    if (!history[0]) {
      run = static_cast<std::uint16_t>(run + size);
    }
    for (std::uint8_t i = 6U; i > 0U; --i) {
      history[i] = history[i - 1U];
    }
    history[0] = run;
  }


  // number of finder like patterns (dark 1:1:3:1:1) in the history, ending with a light run, with four light modules at one side
  static std::uint32_t finder_count(const std::uint16_t* history)
  {
    const std::uint16_t n = history[1];
    const bool core = (n > 0U) && (history[2] == n) && (history[3] == n * 3U) && (history[4] == n) && (history[5] == n);
    return (core && (history[0] >= n * 4U) && (history[6] >= n) ? 1U : 0U) + (core && (history[6] >= n * 4U) && (history[0] >= n) ? 1U : 0U);
  }


  // true if the module is part of a function pattern, the format or the version information
  static bool is_function(const layout_type& l, std::uint8_t x, std::uint8_t y)
  {
    if ((x == 6U) || (y == 6U) ||                                     // timing patterns
        (((x < 9U) || (x + 8U >= l.size)) && (y < 9U)) ||             // top finders, separators and format
        ((x < 9U) && (y + 8U >= l.size))) {                           // bottom left finder, separator, format and dark module
      return true;
    }
    if ((l.version >= 7U) && (((x + 11U >= l.size) && (x + 8U < l.size) && (y < 6U)) || ((y + 11U >= l.size) && (y + 8U < l.size) && (x < 6U)))) {
      return true;                                                    // version information
    }
    std::uint8_t i = 0U, j = 0U;
    while ((i < l.count) && ((x + 2U < l.pos[i]) || (x > l.pos[i] + 2U))) {
      ++i;
    }
    while ((j < l.count) && ((y + 2U < l.pos[j]) || (y > l.pos[j] + 2U))) {
      ++j;
    }
    return (i < l.count) && (j < l.count) && !corner(l, i, j);       // alignment patterns
  }


  // true if the alignment pattern position is at a finder pattern
  static inline bool corner(const layout_type& l, std::uint8_t i, std::uint8_t j)
  {
    return (!i && !j) || (!i && (j + 1U == l.count)) || ((i + 1U == l.count) && !j);
  }


  // geometry of a version
  static layout_type layout(std::uint8_t v)
  {
    layout_type l;
    l.version = v;
    l.size    = static_cast<std::uint8_t>(17U + 4U * v);
    l.count   = static_cast<std::uint8_t>(v > 1U ? v / 7U + 2U : 0U);
    if (l.count) {
      // evenly spaced from the last position (6 modules from the edge) back, the first one is 6
      const std::uint8_t step = static_cast<std::uint8_t>((v * 8U + l.count * 3U + 5U) / (l.count * 4U - 4U) * 2U);
      l.pos[0] = 6U;
      for (std::uint8_t i = 1U; i < l.count; ++i) {
        l.pos[i] = static_cast<std::uint8_t>(l.size - 7U - (l.count - 1U - i) * step);
      }
    }
    return l;
  }


  // modules for data and ECC codewords of a version in bytes, the modules without the function patterns
  static std::uint16_t raw_codewords(std::uint8_t v)
  {
    const std::uint32_t align = v > 1U ? v / 7U + 2U : 0U;
    return static_cast<std::uint16_t>((((16U * v + 128U) * v + 64U) - (align ? (25U * align - 10U) * align - 55U : 0U) - (v >= 7U ? 36U : 0U)) / 8U);
  }


  // data codewords of a version at the configured ECC level
  inline std::uint16_t data_codewords(std::uint8_t v) const
  {
    return static_cast<std::uint16_t>(raw_codewords(v) - ecc_codewords(v) * ecc_blocks(v));
  }


  // ECC codewords per block of a version at the configured ECC level
  std::uint8_t ecc_codewords(std::uint8_t v) const
  {
    static const std::uint8_t table[4][40] = {
      {  7U, 10U, 15U, 20U, 26U, 18U, 20U, 24U, 30U, 18U, 20U, 24U, 26U, 30U, 22U, 24U, 28U, 30U, 28U, 28U, 28U, 28U, 30U, 30U, 26U, 28U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U },
      { 10U, 16U, 26U, 18U, 24U, 16U, 18U, 22U, 22U, 26U, 30U, 22U, 22U, 24U, 24U, 28U, 28U, 26U, 26U, 26U, 26U, 28U, 28U, 28U, 28U, 28U, 28U, 28U, 28U, 28U, 28U, 28U, 28U, 28U, 28U, 28U, 28U, 28U, 28U, 28U },
      { 13U, 22U, 18U, 26U, 18U, 24U, 18U, 22U, 20U, 24U, 28U, 26U, 24U, 20U, 30U, 24U, 28U, 28U, 26U, 30U, 28U, 30U, 30U, 30U, 30U, 28U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U },
      { 17U, 28U, 22U, 16U, 22U, 28U, 26U, 26U, 24U, 28U, 24U, 28U, 22U, 24U, 24U, 30U, 28U, 28U, 26U, 28U, 30U, 24U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U, 30U }
    };
    return table[config_.ecc][v - 1U];
  }


  // ECC blocks of a version at the configured ECC level
  std::uint8_t ecc_blocks(std::uint8_t v) const
  {
    static const std::uint8_t table[4][40] = {
      { 1U, 1U, 1U, 1U, 1U, 2U, 2U, 2U, 2U, 4U,  4U,  4U,  4U,  4U,  6U,  6U,  6U,  6U,  7U,  8U,  8U,  9U,  9U, 10U, 12U, 12U, 12U, 13U, 14U, 15U, 16U, 17U, 18U, 19U, 19U, 20U, 21U, 22U, 24U, 25U },
      { 1U, 1U, 1U, 2U, 2U, 4U, 4U, 4U, 5U, 5U,  5U,  8U,  9U,  9U, 10U, 10U, 11U, 13U, 14U, 16U, 17U, 17U, 18U, 20U, 21U, 23U, 25U, 26U, 28U, 29U, 31U, 33U, 35U, 37U, 38U, 40U, 43U, 45U, 47U, 49U },
      { 1U, 1U, 2U, 2U, 4U, 4U, 6U, 6U, 8U, 8U,  8U, 10U, 12U, 16U, 12U, 17U, 16U, 18U, 21U, 20U, 23U, 23U, 25U, 27U, 29U, 34U, 34U, 35U, 38U, 40U, 43U, 45U, 48U, 51U, 53U, 56U, 59U, 62U, 65U, 68U },
      { 1U, 1U, 2U, 4U, 4U, 4U, 5U, 6U, 8U, 8U, 11U, 11U, 16U, 16U, 18U, 16U, 19U, 21U, 25U, 25U, 25U, 34U, 30U, 32U, 35U, 37U, 40U, 42U, 45U, 48U, 51U, 54U, 57U, 60U, 63U, 66U, 70U, 74U, 77U, 81U }
    };
    return table[config_.ecc][v - 1U];
  }


  // bits of the char count of a mode and version
  static inline std::uint8_t count_bits(std::uint8_t mode, std::uint8_t v)
  {
    static const std::uint8_t table[3][3] = { { 10U, 12U, 14U }, { 9U, 11U, 13U }, { 8U, 16U, 16U } };
    return table[mode][v < 10U ? 0U : v < 27U ? 1U : 2U];
  }


  // value of an alphanumeric char, -1 if the char is not alphanumeric
  static std::int16_t alnum_value(char c)
  {
    if ((c >= '0') && (c <= '9')) {
      return static_cast<std::int16_t>(c - '0');
    }
    if ((c >= 'A') && (c <= 'Z')) {
      return static_cast<std::int16_t>(c - 'A' + 10);
    }
    const char symbols[] = " $%*+-./:";
    for (std::int16_t i = 0; symbols[i]; ++i) {
      if (symbols[i] == c) {
        return static_cast<std::int16_t>(36 + i);
      }
    }
    return -1;
  }


  // Reed-Solomon generator polynomial of the given degree, without the leading 1, the highest coefficient first
  static void rs_divisor(std::uint8_t* divisor, std::uint8_t degree)
  {
    for (std::uint8_t i = 0U; i < degree; ++i) {
      divisor[i] = 0U;
    }
    divisor[degree - 1U] = 1U;
    // the product (x - r^0)(x - r^1)...(x - r^(degree-1)), r = 2 is the generator of GF(256)
    std::uint8_t root = 1U;
    for (std::uint8_t i = 0U; i < degree; ++i) {
      for (std::uint8_t j = 0U; j < degree; ++j) {
        divisor[j] = gf_mul(divisor[j], root);
        if (j + 1U < degree) {
          divisor[j] = static_cast<std::uint8_t>(divisor[j] ^ divisor[j + 1U]);
        }
      }
      root = gf_mul(root, 2U);
    }
  }


  // Reed-Solomon ECC of the data: the remainder of the polynomial division by the generator
  static void rs_remainder(const std::uint8_t* data, std::uint16_t len, const std::uint8_t* divisor, std::uint8_t degree, std::uint8_t* ecc)
  {
    for (std::uint8_t i = 0U; i < degree; ++i) {
      ecc[i] = 0U;
    }
    for (std::uint16_t i = 0U; i < len; ++i) {
      const std::uint8_t factor = static_cast<std::uint8_t>(data[i] ^ ecc[0]);
      for (std::uint8_t j = 0U; j + 1U < degree; ++j) {
        ecc[j] = static_cast<std::uint8_t>(ecc[j + 1U] ^ gf_mul(divisor[j], factor));
      }
      ecc[degree - 1U] = gf_mul(divisor[degree - 1U], factor);
    }
  }


  // multiplication in GF(256) with the QR code polynomial x^8 + x^4 + x^3 + x^2 + 1
  static std::uint8_t gf_mul(std::uint8_t x, std::uint8_t y)
  {
    std::uint32_t z = 0U;
    for (std::uint8_t i = 8U; i > 0U; --i) {
      z = (z << 1U) ^ ((z >> 7U) * 0x11DU);
      if ((static_cast<unsigned>(y) >> (i - 1U)) & 1U) {
        z ^= x;
      }
    }
    return static_cast<std::uint8_t>(z);
  }


  // append the lowest count bits of value to the bit stream, the highest bit first
  static void put_bits(std::uint8_t* buf, std::uint16_t& bit, std::uint32_t value, std::uint8_t count)
  {
    for (; count > 0U; --count, ++bit) {
      if ((value >> (count - 1U)) & 1U) {
        buf[bit >> 3U] = static_cast<std::uint8_t>(buf[bit >> 3U] | (0x80U >> (bit & 7U)));
      }
    }
  }


  // module of a matrix, true is dark
  static inline bool module(const std::uint8_t* m, std::uint8_t size, std::uint8_t x, std::uint8_t y)
  {
    const std::uint16_t i = static_cast<std::uint16_t>(y * size + x);
    return (m[i >> 3U] >> (i & 7U)) & 1U;
  }


  // set a module of a matrix
  static inline void put(std::uint8_t* m, std::uint8_t size, std::uint8_t x, std::uint8_t y, bool dark)
  {
    const std::uint16_t i = static_cast<std::uint16_t>(y * size + x);
    m[i >> 3U] = static_cast<std::uint8_t>(dark ? m[i >> 3U] | (1U << (i & 7U)) : m[i >> 3U] & ~(1U << (i & 7U)));
  }
};

} // namespace widget
} // namespace vic

#endif  // _VIC_WIDGET_QRCODE_H_
