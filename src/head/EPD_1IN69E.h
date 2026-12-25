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
// \brief EPD_1IN69E head, 1.69" six color e-paper 400 x 400 (black, white, yellow, red, blue, green)
// The panel has two controllers: the primary one drives the odd pixel columns, the secondary one the
// even ones. Both share clock, data, D/C and reset and have their own chip select.
// The head renders into a RAM framebuffer of 80000 bytes, which is kept in the format of the
// controllers: one plane of 400 rows x 100 bytes per controller, 4 bit per pixel. present() sends the
// planes as they are and starts a full refresh, which takes about 18 s. It is skipped when nothing
// changed since the last refresh; use dc::present_lock() to batch primitives into one refresh.
// Lines, boxes and filled primitives are written directly into the planes.
// A color is mapped to the nearest of the six; set_dither(true) spreads the error with an ordered
// 8 x 8 pattern instead, for pictures.
// Black and white are swapped, a screen which is made for a dark display is black on white paper;
// picture_mode() leaves the colors of a picture as they are.
// All orientations are done in software. See doc/EPD_1IN69E.md for the programming summary.
//
// The controllers are not documented by the panel's datasheet: commands and sequence are those of the
// example of Waveshare (EPD_1in69e.cpp). init() reads VCOM and the supply voltages of the panel from
// the OTP memory of the primary controller. If they can not be read, or if a controller stays busy,
// ready() is false and the head does not refresh the panel.
//
// io layer convention
// io::write() option  bits 1:0 = 0 command, 1 data (the D/C line)
//                     bit 4    = select the primary controller, bit 5 = the secondary one; both may be set
//             option  2        = levels, one byte: bit 0 = the RST_N pin, bit 1 = the MS pin
// io::read()  option  bits 1:0 = 1 data, bit 4 = from the primary controller. The controllers have ONE
//                     data line, it changes its direction; the head reads single bytes
//             option  2        = one byte, bit 0 = 1 while a controller is busy (BUSY_N pin low)
// SPI mode 0, MSB first, writes with 5 MHz, reads with 1 MHz. The chip select goes off after EACH byte,
// also within the planes: in a longer block the controllers lose the write position.
// io::init() switches the supply of the panel on and sets the idle levels: RST_N high, MS low, chip
// selects off.
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_HEAD_EPD_1IN69E_H_
#define _VIC_HEAD_EPD_1IN69E_H_

#include <cstring>      // for memset

#include "../drv.h"


// defines the head name and version
#define VIC_HEAD_EPD_1IN69E_VERSION   "EPD_1IN69E head 1.00"

namespace vic {
namespace head {


/**
 * 1.69" six color e-paper, 400 x 400
 * The framebuffer is part of the object (80 KB).
 * \param Orientation Orientation of the display (done in software)
 * \param Density Pixels per inch of the display, see drv::screen_density(). 127 is one pixel per 0.2 mm
 */
template<drv::orientation_type Orientation = drv::orientation_0,    // orientation of the display
         std::uint16_t Density = 127U                               // pixels per inch of the panel, 127: one layout unit (0.2 mm) is one pixel
>
class EPD_1IN69E final : public drv
{
public:
  static const std::uint16_t Size_X  = 400U;                    // panel columns
  static const std::uint16_t Size_Y  = 400U;                    // panel rows
  static const std::size_t   Planes  = 2U;                      // 0 = primary controller, odd columns; 1 = secondary, even columns
  static const std::size_t   BYTES_X = Size_X / 4U;             // bytes of a row in a plane, bits 7:4 = left pixel
  static const std::size_t   PLANE_SIZE = BYTES_X * Size_Y;

  // pixel codes
  static const std::uint8_t PIXEL_BLACK             = 0x00U;
  static const std::uint8_t PIXEL_WHITE             = 0x01U;
  static const std::uint8_t PIXEL_YELLOW            = 0x02U;
  static const std::uint8_t PIXEL_RED               = 0x03U;
  static const std::uint8_t PIXEL_BLUE              = 0x05U;
  static const std::uint8_t PIXEL_GREEN             = 0x06U;

  // io options
  static const std::uint32_t OPT_COMMAND            = 0x00U;
  static const std::uint32_t OPT_DATA               = 0x01U;
  static const std::uint32_t OPT_LEVELS             = 0x02U;    // write
  static const std::uint32_t OPT_BUSY               = 0x02U;    // read
  static const std::uint32_t OPT_PRIMARY            = 0x10U;
  static const std::uint32_t OPT_SECONDARY          = 0x20U;
  static const std::uint32_t OPT_BOTH               = 0x30U;

  // OPT_LEVELS
  static const std::uint8_t LEVEL_RST_N             = 0x01U;
  static const std::uint8_t LEVEL_MS                = 0x02U;

private:
  // commands
  static const std::uint8_t CMD_PANEL_SETTING       = 0x00U;
  static const std::uint8_t CMD_POWER_SETTING       = 0x01U;
  static const std::uint8_t CMD_POWER_OFF           = 0x02U;
  static const std::uint8_t CMD_POWER_ON            = 0x04U;
  static const std::uint8_t CMD_BOOSTER_SOFT_START  = 0x06U;
  static const std::uint8_t CMD_DEEP_SLEEP          = 0x07U;    // check code A5h, hardware reset to leave
  static const std::uint8_t CMD_DATA_START          = 0x10U;    // frame data, 4 bit per pixel
  static const std::uint8_t CMD_DISPLAY_REFRESH     = 0x12U;
  static const std::uint8_t CMD_TEMPERATURE         = 0x40U;
  static const std::uint8_t CMD_RESOLUTION          = 0x61U;
  static const std::uint8_t CMD_VCOM                = 0x82U;
  static const std::uint8_t CMD_OTP_POWER           = 0x94U;    // only after F5h A5h
  static const std::uint8_t CMD_CASCADE             = 0xE0U;
  static const std::uint8_t CMD_POWER_SAVING        = 0xE3U;
  static const std::uint8_t CMD_FORCE_TEMPERATURE   = 0xE5U;
  static const std::uint8_t CMD_OTP_READ            = 0xF0U;
  static const std::uint8_t CMD_OTP_UNLOCK          = 0xF5U;

  static const std::size_t   OTP_VCOM_POS           = 207U;     // place of VCOM behind the dummy byte
  static const std::size_t   OTP_POWER_SIZE         = 5U;

  static const std::uint32_t BUSY_POLL              = 10U;      // ms
  static const std::uint32_t BUSY_INIT              = 5000U;    // ms, limit of a wait during the setup
  static const std::uint32_t BUSY_REFRESH           = 45000U;   // ms, limit of a refresh (typical 18 s, slower in the cold)

  static const bool          ROTATED = (Orientation == orientation_90)  || (Orientation == orientation_270) ||
                                       (Orientation == orientation_90m) || (Orientation == orientation_270m);

  // vars
  const io::handle_type device_handle_;
  bool                  ready_;                             // controllers set up with the panel's own values
  bool                  dirty_;                             // framebuffer changed since the last refresh
  bool                  dither_;                            // ordered dither instead of the nearest color
  bool                  picture_;                           // picture mode: black and white are not swapped
  std::uint8_t          vcom_;                              // values of the OTP memory
  std::uint8_t          power_[OTP_POWER_SIZE];
  std::uint8_t          fb_[Planes][PLANE_SIZE];

public:

  // the screen as constants, e.g. for a layout which the compiler works out (layout.h)
  static constexpr std::uint16_t width   = Size_X;           // screen width in pixels
  static constexpr std::uint16_t height  = Size_Y;           // screen height in pixels
  static constexpr std::uint16_t density = Density;          // pixels per inch

  /**
   * ctor
   * \param device_handle Device handle
   */
  explicit EPD_1IN69E(io::handle_type device_handle)
    : drv(Size_X, Size_Y,
          Size_X, Size_Y,                       // no viewport support (screen = viewport)
          0, 0,                                 // no viewport support
          Orientation,
          Density)
    , device_handle_(device_handle)
    , ready_(false)
    , dirty_(true)
    , dither_(false)
    , picture_(false)
    , vcom_(0U)
    , power_()
  {
    std::memset(fb_, PIXEL_WHITE * 0x11, sizeof(fb_));
  }


  ~EPD_1IN69E()
  {
    shutdown();
  }


  /////////////////////////////////////////////////////////////////////////////
  // M A N D A T O R Y   F U N C T I O N S

  /**
   * Init: read the temperature and the panel's own voltages, then set both controllers up (about 1 s)
   * The panel is not refreshed, call present() after drawing. Check ready() for the result.
   */
  virtual void init()
  {
    ready_ = false;
    io::init(device_handle_);           // supply on, idle levels
    io::delay(100U);
    ready_ = setup();
    cls();
  }


  /**
   * Shutdown: deep sleep of both controllers, init() wakes them up. The picture stays on the panel
   */
  virtual void shutdown()
  {
    ready_ = false;
    levels(0U);
    io::delay(1U);
    levels(LEVEL_RST_N);
    io::delay(10U);
    const std::uint8_t code[1] = { 0xA5U };
    (void)write_cmd(OPT_SECONDARY, CMD_DEEP_SLEEP, code, 1U);
    io::delay(50U);
    (void)write_cmd(OPT_PRIMARY, CMD_DEEP_SLEEP, code, 1U);
    io::delay(100U);
  }


  inline virtual const char* version() const
  {
    return (const char*)VIC_HEAD_EPD_1IN69E_VERSION;
  }


  inline virtual bool is_graphic() const
  {
    return true;
  }


  /////////////////////////////////////////////////////////////////////////////
  // H E A D   F U N C T I O N S

  /**
   * Result of init() and of the last refresh
   * \return true if the controllers are set up with the values of the panel and answer
   */
  inline bool ready() const
  {
    return ready_;
  }


  /**
   * Mapping of the colors drawn from now on
   * \param enable true = ordered dither for pictures, false = nearest of the six colors (default)
   */
  inline void set_dither(bool enable)
  {
    dither_ = enable;
  }


  inline bool dither() const
  {
    return dither_;
  }


  /**
   * Values init() read from the OTP memory of the panel, for a diagnosis
   */
  inline std::uint8_t otp_vcom() const
  {
    return vcom_;
  }


  inline const std::uint8_t* otp_power() const
  {
    return power_;
  }


  /**
   * Access the framebuffer
   * \param plane 0 = odd panel columns (primary controller), 1 = even ones (secondary controller)
   * \return PLANE_SIZE bytes: row organized, physical orientation, 4 bit per pixel, bits 7:4 = left pixel
   */
  inline const std::uint8_t* framebuffer(std::size_t plane) const
  {
    return fb_[plane];
  }


  ///////////////////////////////////////////////////////////////////////////////
  // C O M M O N  F U N C T I O N S
  //

protected:

  /**
   * Clear the framebuffer, color::none (the default) is white paper
   */
  virtual void cls(color::value_type bg_color = color::none)
  {
    fill({ 0, 0 }, { static_cast<std::int16_t>(Size_X - 1U), static_cast<std::int16_t>(Size_Y - 1U) }, bg_color);
  }


  /**
   * Send the framebuffer and refresh the panel (about 18 s), only if something changed
   */
  virtual void present()
  {
    if (!dirty_ || !ready_) {
      return;
    }
    ready_ = refresh();
    dirty_ = !ready_;
  }


  ///////////////////////////////////////////////////////////////////////////////
  // G R A P H I C   F U N C T I O N S
  //

  /**
   * Picture mode: the colors are meant as they are, black and white are not swapped
   * \param enable True for a picture, false for normal drawing (default)
   */
  virtual void picture_mode(bool enable = true)
  {
    picture_ = enable;
  }


  virtual void pixel_set(vertex_type vertex, color::value_type color)
  {
    if (!screen_is_inside(vertex)) {
      return;
    }
    const vertex_type p = to_phys(vertex);
    std::uint8_t& b = fb_[plane_of(p.x)][index_of(p)];
    const std::uint8_t code = dither_ ? to_pixel_dithered(color, p.x, p.y) : to_pixel(color);
    b = static_cast<std::uint8_t>(is_left(p.x) ? ((b & 0x0FU) | (static_cast<unsigned>(code) << 4U)) : ((b & 0xF0U) | code));
    dirty_ = true;
  }


  virtual color::value_type pixel_get(vertex_type vertex)
  {
    if (!screen_is_inside(vertex)) {
      return color::none;
    }
    const vertex_type p = to_phys(vertex);
    const std::uint8_t b = fb_[plane_of(p.x)][index_of(p)];
    switch (swap(static_cast<std::uint8_t>(is_left(p.x) ? (b >> 4U) : (b & 0x0FU)))) {
      case PIXEL_BLACK  : return color::argb(0x00U, 0x00U, 0x00U);
      case PIXEL_YELLOW : return color::argb(0xFFU, 0xFFU, 0x00U);
      case PIXEL_RED    : return color::argb(0xFFU, 0x00U, 0x00U);
      case PIXEL_BLUE   : return color::argb(0x00U, 0x00U, 0xFFU);
      case PIXEL_GREEN  : return color::argb(0x00U, 0xFFU, 0x00U);
      default           : return color::argb(0xFFU, 0xFFU, 0xFFU);
    }
  }


  virtual void line_horz(vertex_type v0, vertex_type v1, color::value_type color)
  {
    util::min_max_swap(v0.x, v1.x);
    v1.y = v0.y;
    fill(v0, v1, color);
  }


  virtual void line_vert(vertex_type v0, vertex_type v1, color::value_type color)
  {
    util::min_max_swap(v0.y, v1.y);
    v1.x = v0.x;
    fill(v0, v1, color);
  }


  virtual void box(const rect_type& rect, color::value_type color)
  {
    // right and bottom are outside the rect
    fill({ rect.left, rect.top }, { static_cast<std::int16_t>(rect.right - 1), static_cast<std::int16_t>(rect.bottom - 1) }, color);
  }


private:

  ///////////////////////////////////////////////////////////////////////////////
  // F R A M E B U F F E R

  static inline std::size_t plane_of(std::int16_t x)
  {
    return ((x & 1) != 0) ? 0U : 1U;
  }


  static inline bool is_left(std::int16_t x)
  {
    return (x & 2) == 0;
  }


  static inline std::size_t index_of(vertex_type p)
  {
    return static_cast<std::size_t>(p.y) * BYTES_X + static_cast<std::size_t>(p.x >> 2);
  }


  /**
   * Fill an area
   * \param a Left top vertex on the screen
   * \param b Right bottom vertex, included; nothing is drawn if it is left of or above a
   * \param c Color
   */
  void fill(vertex_type a, vertex_type b, color::value_type c)
  {
    if (a.x < 0) { a.x = 0; }
    if (a.y < 0) { a.y = 0; }
    if (b.x >= static_cast<std::int16_t>(Size_X)) { b.x = static_cast<std::int16_t>(Size_X - 1U); }
    if (b.y >= static_cast<std::int16_t>(Size_Y)) { b.y = static_cast<std::int16_t>(Size_Y - 1U); }
    if ((b.x < a.x) || (b.y < a.y)) {
      return;
    }
    vertex_type p = to_phys(a);
    vertex_type q = to_phys(b);
    util::min_max_swap(p.x, q.x);
    util::min_max_swap(p.y, q.y);

    // the colors of eight columns: all the same, or a row of the dither pattern
    std::uint8_t codes[8];
    std::memset(codes, to_pixel(c), sizeof(codes));
    const bool pattern = dither_ && (c != color::none);
    for (std::int16_t y = p.y; y <= q.y; ++y) {
      if (pattern) {
        for (std::int16_t x = 0; x < 8; ++x) {
          codes[x] = to_pixel_dithered(c, x, y);
        }
      }
      fill_row(0U, y, static_cast<unsigned>(p.x) >> 1U,         (static_cast<unsigned>(q.x) + 1U) >> 1U, &codes[1]);
      fill_row(1U, y, (static_cast<unsigned>(p.x) + 1U) >> 1U,  (static_cast<unsigned>(q.x) + 2U) >> 1U, &codes[0]);
    }
    dirty_ = true;
  }


  /**
   * Fill a run of one row in one plane
   * \param plane Plane
   * \param y Panel row
   * \param first First pixel of the plane's row
   * \param end Pixel behind the last one
   * \param codes Pixel codes of the pixels 0, 1, 2, 3 (every second entry), repeated every four pixels
   */
  void fill_row(std::size_t plane, std::int16_t y, std::size_t first, std::size_t end, const std::uint8_t* codes)
  {
    if (first >= end) {
      return;
    }
    std::uint8_t* const row = &fb_[plane][static_cast<std::size_t>(y) * BYTES_X];
    const std::uint8_t value[2] = { static_cast<std::uint8_t>((codes[0] << 4U) | codes[2]),
                                    static_cast<std::uint8_t>((codes[4] << 4U) | codes[6]) };
    if ((first & 1U) != 0U) {
      std::uint8_t& b = row[first >> 1U];
      b = static_cast<std::uint8_t>((b & 0xF0U) | (value[(first >> 1U) & 1U] & 0x0FU));
      ++first;
    }
    if ((end & 1U) != 0U) {
      std::uint8_t& b = row[end >> 1U];
      b = static_cast<std::uint8_t>((b & 0x0FU) | (value[(end >> 1U) & 1U] & 0xF0U));
      --end;
    }
    if (first >= end) {
      return;
    }
    if (value[0] == value[1]) {
      std::memset(&row[first >> 1U], value[0], (end - first) >> 1U);
      return;
    }
    for (std::size_t i = first >> 1U; i < (end >> 1U); ++i) {
      row[i] = value[i & 1U];
    }
  }


  ///////////////////////////////////////////////////////////////////////////////
  // C O L O R S

  /**
   * The nearest of the six colors
   * Colors as far from white as from a pigment (cyan, magenta) take the pigment, so they stay visible on paper
   */
  static std::uint8_t nearest(std::int32_t r, std::int32_t g, std::int32_t b)
  {
    static const struct { std::uint8_t code, r, g, b; } palette[6] = {
      { PIXEL_BLUE,   0x00U, 0x00U, 0xFFU },
      { PIXEL_GREEN,  0x00U, 0xFFU, 0x00U },
      { PIXEL_RED,    0xFFU, 0x00U, 0x00U },
      { PIXEL_YELLOW, 0xFFU, 0xFFU, 0x00U },
      { PIXEL_BLACK,  0x00U, 0x00U, 0x00U },
      { PIXEL_WHITE,  0xFFU, 0xFFU, 0xFFU }
    };
    std::uint8_t code = PIXEL_WHITE;
    std::int32_t best = 0x7FFFFFFFL;
    for (std::size_t i = 0U; i < 6U; ++i) {
      const std::int32_t dr = r - static_cast<std::int32_t>(palette[i].r);
      const std::int32_t dg = g - static_cast<std::int32_t>(palette[i].g);
      const std::int32_t db = b - static_cast<std::int32_t>(palette[i].b);
      const std::int32_t distance = dr * dr + dg * dg + db * db;
      if (distance < best) {
        best = distance;
        code = palette[i].code;
      }
    }
    return code;
  }


  /**
   * Swap black and white, the other colors stay as they are; nothing is swapped in the picture mode
   */
  inline std::uint8_t swap(std::uint8_t code) const
  {
    if (!picture_) {
      if (code == PIXEL_BLACK) { return PIXEL_WHITE; }
      if (code == PIXEL_WHITE) { return PIXEL_BLACK; }
    }
    return code;
  }


  /**
   * Pixel code of a color, color::none is white paper
   */
  inline std::uint8_t to_pixel(color::value_type c) const
  {
    if (c == color::none) {
      return PIXEL_WHITE;
    }
    return swap(nearest(static_cast<std::int32_t>(color::get_red(c)), static_cast<std::int32_t>(color::get_green(c)),
                        static_cast<std::int32_t>(color::get_blue(c))));
  }


  /**
   * Pixel code of a color with the ordered 8 x 8 dither pattern
   * \param c Color, color::none is white paper
   * \param x Panel column
   * \param y Panel row
   */
  std::uint8_t to_pixel_dithered(color::value_type c, std::int16_t x, std::int16_t y) const
  {
    if (c == color::none) {
      return PIXEL_WHITE;
    }
    // the Bayer matrix: the bits of x ^ y and y interleaved, lowest bit first, 0 .. 63
    const unsigned v = static_cast<unsigned>(y);
    const unsigned u = static_cast<unsigned>(x) ^ v;
    const unsigned m = ((u & 1U) << 5U) | ((v & 1U) << 4U) | ((u & 2U) << 2U) | ((v & 2U) << 1U) | ((u & 4U) >> 1U) | ((v & 4U) >> 2U);
    const std::int32_t offset = static_cast<std::int32_t>(m) * 4 - 126;       // -126 .. 126
    return swap(nearest(static_cast<std::int32_t>(color::get_red(c)) + offset, static_cast<std::int32_t>(color::get_green(c)) + offset,
                        static_cast<std::int32_t>(color::get_blue(c)) + offset));
  }


  /**
   * Map a logical screen vertex to the panel (columns x rows), the 'm' orientations mirror the panel
   * top/bottom after the rotation
   */
  static inline vertex_type to_phys(vertex_type v)
  {
    const std::int16_t mx = static_cast<std::int16_t>(Size_X - 1U);
    const std::int16_t my = static_cast<std::int16_t>(Size_Y - 1U);
    switch (Orientation) {
      case orientation_0    : return { v.x, v.y };
      case orientation_0m   : return { v.x, static_cast<std::int16_t>(my - v.y) };
      case orientation_180  : return { static_cast<std::int16_t>(mx - v.x), static_cast<std::int16_t>(my - v.y) };
      case orientation_180m : return { static_cast<std::int16_t>(mx - v.x), v.y };
      case orientation_90   : return { static_cast<std::int16_t>(mx - v.y), v.x };
      case orientation_90m  : return { static_cast<std::int16_t>(mx - v.y), static_cast<std::int16_t>(my - v.x) };
      case orientation_270  : return { v.y, static_cast<std::int16_t>(my - v.x) };
      case orientation_270m :
      default               : return { v.y, v.x };
    }
  }


  ///////////////////////////////////////////////////////////////////////////////
  // C O N T R O L L E R S

  /**
   * Set both controllers up
   * \return false if a controller stays busy or the values of the OTP memory are not plausible
   */
  bool setup()
  {
    // temperature of the primary controller, then the panel's voltages are read with it
    reset(0U);
    if (!wait_busy(BUSY_INIT)) {
      return false;
    }
    reset(LEVEL_MS);
    levels(LEVEL_RST_N);
    const std::uint8_t psr_read[2] = { 0x0FU, 0x69U };
    if (!wait_busy(BUSY_INIT) || !write_cmd(OPT_BOTH, CMD_PANEL_SETTING, psr_read, 2U) ||
        !write_cmd(OPT_PRIMARY, CMD_TEMPERATURE, nullptr, 0U)) {
      return false;
    }
    io::delay(100U);
    std::uint8_t temperature[2] = { 0U, 0U };         // degree, fraction
    if (!wait_busy(BUSY_INIT) || !read_data(temperature, 2U)) {
      return false;
    }

    levels(LEVEL_RST_N | LEVEL_MS);
    const std::uint8_t zero[1]    = { 0x00U };
    const std::uint8_t force[1]   = { 0x03U };
    if (!write_cmd(OPT_BOTH, CMD_PANEL_SETTING, psr_read, 2U) || !write_cmd(OPT_BOTH, CMD_POWER_SETTING, zero, 1U) ||
        !write_cmd(OPT_BOTH, CMD_CASCADE, force, 1U) || !write_cmd(OPT_BOTH, CMD_FORCE_TEMPERATURE, temperature, 1U) ||
        !wait_busy(BUSY_INIT) || !power_on() || !power_off()) {
      return false;
    }
    levels(LEVEL_RST_N);
    if (!read_otp()) {
      return false;
    }

    // the settings of the refresh
    reset(LEVEL_MS);
    levels(LEVEL_RST_N);
    const std::uint8_t r66[6]  = { 0x49U, 0x55U, 0x13U, 0x5DU, 0x05U, 0x10U };
    const std::uint8_t r13[2]  = { 0x00U, 0x00U };
    const std::uint8_t one[1]  = { 0x01U };
    const std::uint8_t psr[2]  = { 0x13U, 0xE9U };
    const std::uint8_t pwr[6]  = { 0x0FU, power_[0], power_[1], power_[2], power_[3], power_[4] };
    const std::uint8_t pwr2[2] = { 0x00U, 0x00U };              // the primary controller supplies both
    const std::uint8_t btst[3] = { 0xD7U, 0xDEU, 0x12U };
    const std::uint8_t tres[4] = { 0x00U, 0xC8U, 0x01U, 0x90U }; // 200 x 400 per controller
    return write_cmd(OPT_BOTH,      0x66U,                  r66,    6U) &&
           write_cmd(OPT_BOTH,      0x13U,                  r13,    2U) &&
           write_cmd(OPT_BOTH,      CMD_CASCADE,            one,    1U) &&
           write_cmd(OPT_BOTH,      CMD_PANEL_SETTING,      psr,    2U) &&
           write_cmd(OPT_PRIMARY,   CMD_POWER_SETTING,      pwr,    6U) &&
           write_cmd(OPT_SECONDARY, CMD_POWER_SETTING,      pwr2,   2U) &&
           write_cmd(OPT_BOTH,      CMD_BOOSTER_SOFT_START, btst,   3U) &&
           write_cmd(OPT_BOTH,      CMD_RESOLUTION,         tres,   4U) &&
           write_cmd(OPT_BOTH,      CMD_VCOM,               &vcom_, 1U) &&
           write_cmd(OPT_BOTH,      CMD_POWER_SAVING,       one,    1U) &&
           write_cmd(OPT_BOTH,      0xE9U,                  one,    1U);
  }


  /**
   * Read VCOM and the supply voltages of the panel
   * \return false if a transfer failed or a line stuck at one level answered
   */
  bool read_otp()
  {
    const std::uint8_t unlock[1] = { 0xA5U };
    const std::uint8_t lock[1]   = { 0x00U };
    std::uint8_t b = 0U;
    if (!write_cmd(OPT_BOTH, CMD_OTP_READ, nullptr, 0U)) {
      return false;
    }
    for (std::size_t i = 0U; i < (1U + OTP_VCOM_POS); ++i) {    // a dummy byte, then the bytes before VCOM
      if (!read_data(&b, 1U)) {
        return false;
      }
    }
    if (!read_data(&vcom_, 1U) ||
        !write_cmd(OPT_BOTH, CMD_OTP_UNLOCK, unlock, 1U) || !write_cmd(OPT_BOTH, CMD_OTP_POWER, nullptr, 0U) ||
        !read_data(&b, 1U) || !read_data(power_, OTP_POWER_SIZE) ||
        !write_cmd(OPT_BOTH, CMD_OTP_UNLOCK, lock, 1U)) {
      return false;
    }
    bool stuck = true;
    for (std::size_t i = 1U; i < OTP_POWER_SIZE; ++i) {
      stuck = stuck && (power_[i] == power_[0]);
    }
    return !stuck && (vcom_ != 0x00U) && (vcom_ != 0xFFU);
  }


  /**
   * Send both planes and run a full refresh
   * \return false if a transfer failed or a controller stays busy
   */
  bool refresh()
  {
    const std::uint8_t psr[Planes][2] = { { 0x13U, 0xE9U }, { 0x17U, 0xE9U } };
    for (std::size_t i = 0U; i < Planes; ++i) {
      const std::uint32_t chip = (i == 0U) ? OPT_PRIMARY : OPT_SECONDARY;
      if (!write_cmd(chip, CMD_PANEL_SETTING, psr[i], 2U) || !write_cmd(chip, CMD_DATA_START, nullptr, 0U)) {
        return false;
      }
      io::delay(10U);
      if (!io::write(device_handle_, chip | OPT_DATA, fb_[i], PLANE_SIZE, nullptr, 0U)) {
        return false;
      }
    }
    if (!power_on()) {
      return false;
    }
    const std::uint8_t zero[1] = { 0x00U };
    const bool started = write_cmd(OPT_BOTH, CMD_DISPLAY_REFRESH, zero, 1U);
    io::delay(10U);
    const bool done = started && wait_busy(BUSY_REFRESH);
    // the supplies go off in any case
    return power_off() && done;
  }


  bool power_on()
  {
    const bool ok = write_cmd(OPT_BOTH, CMD_POWER_ON, nullptr, 0U) && wait_busy(BUSY_INIT);
    io::delay(10U);
    if (!ok) {
      (void)power_off();                    // the supplies do not stay on
    }
    return ok;
  }


  bool power_off()
  {
    const std::uint8_t zero[1] = { 0x00U };
    const bool ok = write_cmd(OPT_BOTH, CMD_POWER_OFF, zero, 1U) && wait_busy(BUSY_INIT);
    io::delay(20U);
    return ok;
  }


  /**
   * Set the RST_N and MS pins
   */
  inline void levels(std::uint8_t value) const
  {
    (void)io::write(device_handle_, OPT_LEVELS, &value, 1U, nullptr, 0U);
  }


  /**
   * Hardware reset of both controllers
   * \param ms LEVEL_MS or 0, the level of the MS pin
   */
  void reset(std::uint8_t ms) const
  {
    levels(static_cast<std::uint8_t>(LEVEL_RST_N | ms));
    io::delay(30U);
    levels(ms);
    io::delay(30U);
    levels(static_cast<std::uint8_t>(LEVEL_RST_N | ms));
    io::delay(10U);
  }


  /**
   * Wait until no controller is busy any more
   * \param limit Longest wait in ms
   * \return false if the limit is over or the io layer can't read the BUSY_N pin
   */
  bool wait_busy(std::uint32_t limit) const
  {
    for (std::uint32_t t = 0U; t < limit; t += BUSY_POLL) {
      std::uint8_t busy = 0U;
      std::size_t  len  = 1U;
      if (!io::read(device_handle_, OPT_BUSY, &busy, len, 0U) || (len != 1U)) {
        return false;
      }
      io::delay(BUSY_POLL);     // also after the end of BUSY
      if ((busy & 0x01U) == 0U) {
        return true;
      }
    }
    return false;
  }


  /**
   * Send a command with its parameters
   * \param chip OPT_PRIMARY, OPT_SECONDARY or OPT_BOTH
   */
  bool write_cmd(std::uint32_t chip, std::uint8_t cmd, const std::uint8_t* data, std::size_t length) const
  {
    return io::write(device_handle_, chip | OPT_COMMAND, &cmd, 1U, nullptr, 0U) &&
           ((length == 0U) || io::write(device_handle_, chip | OPT_DATA, data, length, nullptr, 0U));
  }


  /**
   * Read data of the primary controller, one chip select per byte
   */
  bool read_data(std::uint8_t* data, std::size_t length) const
  {
    for (std::size_t i = 0U; i < length; ++i) {
      std::size_t len = 1U;
      if (!io::read(device_handle_, OPT_PRIMARY | OPT_DATA, &data[i], len, 0U) || (len != 1U)) {
        return false;
      }
    }
    return true;
  }

};

} // namespace head
} // namespace vic

#endif  // _VIC_HEAD_EPD_1IN69E_H_
