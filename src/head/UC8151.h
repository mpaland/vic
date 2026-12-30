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
// \brief UC8151 / UC8176 / UC8179 / UC8253 head, black/white (/red) e-paper display controllers of UltraChip
// (2.13" 104 x 212, 2.9" 128 x 296, 3.7" 240 x 416, 4.2" 400 x 300, 5.83" 648 x 480 and 7.5" 800 x 480 panels). Many
// panels name the controller differently: IL0373 = UC8151, IL0398 and UC8276 = UC8176, GD7965 = UC8179.
// The head renders into a RAM framebuffer (1 bit per pixel, 1 = white, bit 7 = left pixel) and present() uploads it and
// starts a full refresh with the waveform LUT from the OTP, which takes 3 .. 5 s, on black/white/red panels up to 25 s.
// Panels without a waveform in the OTP are not supported. The supplies of the panel are on during the refresh only.
// present() is skipped when nothing changed since the last
// refresh; use dc::present_lock() to batch primitives into one refresh.
// Horizontal and vertical lines (and with them boxes and filled primitives) are written directly into the framebuffer.
// Black and white are swapped, a screen which is made for a dark display is black on white paper; picture_mode() leaves
// the colors of a picture as they are.
// All orientations are done in software. See doc/UC8151.md for the programming summary.
//
// io layer convention: io::write() option 0 = command, 1 = data (the D/C line);
// io::read() option 2 returns one byte with bit 0 = 1 while the controller is
// busy (BUSY_N pin low, so the inverted pin level), the head polls it after reset,
// power on / off and refresh. The hardware reset (RST_N low >= 50 us) is done by io::init().
// An io layer without BUSY read returns false, the head then waits a fixed time
// (Refresh_Delay ms after a refresh).
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_HEAD_UC8151_H_
#define _VIC_HEAD_UC8151_H_

#include "../drv.h"


// defines the head name and version
#define VIC_HEAD_UC8151_VERSION   "UC8151 head 1.00"

namespace vic {
namespace head {


// controller type
typedef enum tag_UC8151_controller_type {
  UC8151_UC8151,    // UC8151 / IL0373: 160 x 296
  UC8151_UC8176,    // UC8176 / UC8276 / IL0398: 400 x 300
  UC8151_UC8179,    // UC8179 / GD7965: 800 x 600
  UC8151_UC8253     // UC8253: 240 x 480
} UC8151_controller_type;


/**
 * UC8151 family e-paper display controller
 * The screen size is the LOGICAL size and must match the orientation. The physical panel is sources (X) x gates (Y), the
 * usual landscape use of the 2.9" panel is 296 x 128 with orientation_90 or 270. The 4.2", 5.83" and 7.5" panels are
 * landscape already, one plane takes 15000, 38880 and 48000 bytes.
 * \param Controller Controller type
 * \param Screen_Size_X Logical screen width in pixel
 * \param Screen_Size_Y Logical screen height in pixel
 * \param Orientation Orientation of the display (done in software)
 * \param Tri_Color True for black/white/red panels (second RAM plane), not for the UC8253
 * \param Refresh_Delay Delay in ms used instead of the BUSY poll when the io layer can't read the BUSY pin
 * \param Density Pixels per inch of the display, see drv::screen_density(). 127 is one pixel per 0.2 mm
 */
template<UC8151_controller_type Controller,
         std::uint16_t Screen_Size_X, std::uint16_t Screen_Size_Y,                  // X, Y size, must match the orientation
         drv::orientation_type Orientation = drv::orientation_0,                    // orientation of the display
         bool Tri_Color = false,                                                    // black/white/red panel
         std::uint16_t Refresh_Delay = (Tri_Color ? 25000U : 5000U),                // ms, fallback for the BUSY poll
         std::uint16_t Density = 127U                                               // pixels per inch of the panel, 127: one layout unit (0.2 mm) is one pixel
>
class UC8151 final : public drv
{
  // commands
  static const std::uint8_t CMD_PANEL_SETTING       = 0x00U;    // PSR: LUT source, black/white mode, scan directions, booster
  static const std::uint8_t CMD_POWER_SETTING       = 0x01U;    // PWR: internal / external supplies, gate and source voltages
  static const std::uint8_t CMD_POWER_OFF           = 0x02U;    // POF
  static const std::uint8_t CMD_POWER_ON            = 0x04U;    // PON
  static const std::uint8_t CMD_BOOSTER_SOFT_START  = 0x06U;    // BTST
  static const std::uint8_t CMD_DEEP_SLEEP          = 0x07U;    // DSLP, check code A5h, hardware reset to leave
  static const std::uint8_t CMD_DATA_START1         = 0x10U;    // DTM1: old frame, with red: black / white plane
  static const std::uint8_t CMD_DISPLAY_REFRESH     = 0x12U;    // DRF
  static const std::uint8_t CMD_DATA_START2         = 0x13U;    // DTM2: new frame, with red: red plane
  static const std::uint8_t CMD_DUAL_SPI            = 0x15U;    // DUSPI (UC8179)
  static const std::uint8_t CMD_VCOM_DATA_INTERVAL  = 0x50U;    // CDI: border, data polarity, VCOM to data interval
  static const std::uint8_t CMD_TCON                = 0x60U;    // TCON: gate / source non overlap
  static const std::uint8_t CMD_RESOLUTION          = 0x61U;    // TRES: sources, gates

  // io options
  static const std::uint32_t OPT_COMMAND            = 0U;
  static const std::uint32_t OPT_DATA               = 1U;
  static const std::uint32_t OPT_BUSY               = 2U;

  static const std::uint32_t POWER_DELAY            = 200U;     // ms, fallback for the BUSY poll after reset, power on and power off

  // physical panel
  static const bool          ROTATED = (Orientation == orientation_90)  || (Orientation == orientation_270) ||
                                       (Orientation == orientation_90m) || (Orientation == orientation_270m);
  static const std::uint16_t PHYS_X  = ROTATED ? Screen_Size_Y : Screen_Size_X;   // sources
  static const std::uint16_t PHYS_Y  = ROTATED ? Screen_Size_X : Screen_Size_Y;   // gates
  static const std::size_t   BYTES_X = PHYS_X / 8U;
  static const std::size_t   FB_SIZE = BYTES_X * PHYS_Y;

  static const bool UC8179 = (Controller == UC8151_UC8179);
  static const bool WIDE   = UC8179 || (Controller == UC8151_UC8176);             // more than 255 sources: 16 bit in TRES

  static_assert((PHYS_X % 8U) == 0U, "UC8151: the horizontal resolution (sources) must be a multiple of 8");
  static_assert((Controller != UC8151_UC8151) || ((PHYS_X <= 160U) && (PHYS_Y <= 296U)), "UC8151: the panel exceeds the 160 x 296 RAM");
  static_assert((Controller != UC8151_UC8176) || ((PHYS_X <= 400U) && (PHYS_Y <= 300U)), "UC8151: the panel exceeds the 400 x 300 RAM of the UC8176");
  static_assert((Controller != UC8151_UC8179) || ((PHYS_X <= 800U) && (PHYS_Y <= 600U)), "UC8151: the panel exceeds the 800 x 600 RAM of the UC8179");
  static_assert((Controller != UC8151_UC8253) || ((PHYS_X <= 240U) && (PHYS_Y <= 480U)), "UC8151: the panel exceeds the 240 x 480 RAM of the UC8253");
  // the UC8253 exchanges its two frame memories with every refresh (undocumented, see doc/UC8151.md)
  static_assert((Controller != UC8151_UC8253) || !Tri_Color, "UC8151: black/white/red panels are not supported with the UC8253");

  // vars
  const io::handle_type device_handle_;
  std::uint8_t          bw_[FB_SIZE];                       // 1 = white, bit 7 = left pixel
  std::uint8_t          red_[Tri_Color ? FB_SIZE : 1U];     // 1 = red
  bool                  dirty_;                             // framebuffer changed since the last refresh
  bool                  picture_;                           // picture mode: black and white are not swapped

public:

  // the screen as constants, e.g. for a layout which the compiler works out (layout.h)
  static constexpr std::uint16_t width   = Screen_Size_X;    // screen width in pixels
  static constexpr std::uint16_t height  = Screen_Size_Y;    // screen height in pixels
  static constexpr std::uint16_t density = Density;          // pixels per inch

  /**
   * ctor
   * \param device_handle Device handle
   */
  UC8151(io::handle_type device_handle)
    : drv(Screen_Size_X, Screen_Size_Y,
          Screen_Size_X, Screen_Size_Y,         // no viewport support (screen = viewport)
          0, 0,                                 // no viewport support
          Orientation,
          Density)
    , device_handle_(device_handle)
    , dirty_(true)
    , picture_(false)
  {
    for (std::size_t i = 0U; i < FB_SIZE; ++i) {
      bw_[i] = 0xFFU;
    }
    for (std::size_t i = 0U; i < (Tri_Color ? FB_SIZE : 1U); ++i) {
      red_[i] = 0x00U;
    }
  }


  ~UC8151()
  {
    shutdown();
  }


  /////////////////////////////////////////////////////////////////////////////
  // M A N D A T O R Y   F U N C T I O N S

  /**
   * Init: supplies and booster, panel setting, resolution and data polarity (values of the GxEPD2, Waveshare and
   * Adafruit drivers, crosscheck in doc/UC8151.md). The screen is not refreshed, call present() after drawing.
   */
  virtual void init()
  {
    io::init(device_handle_);           // includes the hardware reset
    io::delay(10U);
    wait_busy(POWER_DELAY);

    if (UC8179) {
      const std::uint8_t pwr[4]  = { 0x07U, 0x07U, 0x3FU, 0x3FU };          // internal supplies, VGH / VGL +-20 V, VDH / VDL +-15 V
      const std::uint8_t btst[4] = { 0x17U, 0x17U, 0x28U, 0x17U };
      write_cmd(CMD_POWER_SETTING,      pwr,  4U);
      write_cmd(CMD_BOOSTER_SOFT_START, btst, 4U);
    }
    const std::uint8_t psr[2]   = { static_cast<std::uint8_t>(Tri_Color ? 0x0FU : 0x1FU), 0x0DU };      // LUT from the OTP, scan up, shift right, booster on
    const std::uint8_t tres8[3] = { static_cast<std::uint8_t>(PHYS_X), static_cast<std::uint8_t>(PHYS_Y >> 8U), static_cast<std::uint8_t>(PHYS_Y) };
    const std::uint8_t tres[4]  = { static_cast<std::uint8_t>(PHYS_X >> 8U), static_cast<std::uint8_t>(PHYS_X),
                                    static_cast<std::uint8_t>(PHYS_Y >> 8U), static_cast<std::uint8_t>(PHYS_Y) };
    write_cmd(CMD_PANEL_SETTING, psr, (Controller == UC8151_UC8253) ? 2U : 1U);
    if (WIDE) {
      write_cmd(CMD_RESOLUTION, tres, 4U);
    }
    else {
      write_cmd(CMD_RESOLUTION, tres8, 3U);
    }
    if (UC8179) {
      const std::uint8_t duspi[1] = { 0x00U };                              // single SPI
      const std::uint8_t tcon[1]  = { 0x22U };
      write_cmd(CMD_DUAL_SPI, duspi, 1U);
      write_cmd(CMD_TCON,     tcon,  1U);
    }
    set_data_interval(false);

    cls();
    dirty_ = true;
  }


  /**
   * Shutdown: border floating and deep sleep, a hardware reset (io::init) wakes the controller up. The supplies are off
   * already.
   */
  virtual void shutdown()
  {
    const std::uint8_t sleep[1] = { 0xA5U };
    set_data_interval(true);
    write_cmd(CMD_DEEP_SLEEP, sleep, 1U);
  }


  inline virtual const char* version() const
  {
    return (const char*)VIC_HEAD_UC8151_VERSION;
  }


  inline virtual bool is_graphic() const
  {
    return true;
  }


  /**
   * Access the black/white framebuffer (row organized, physical orientation, 1 = white)
   */
  inline const std::uint8_t* framebuffer() const
  {
    return bw_;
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
    const bool ink = is_ink(bg_color);
    const bool red = Tri_Color && is_red(bg_color);
    for (std::size_t i = 0U; i < FB_SIZE; ++i) {
      bw_[i] = (ink && !red) ? 0x00U : 0xFFU;
    }
    if (Tri_Color) {
      for (std::size_t i = 0U; i < FB_SIZE; ++i) {
        red_[i] = red ? 0xFFU : 0x00U;
      }
    }
    dirty_ = true;
  }


  /**
   * Upload the framebuffer and refresh the panel (full update, 3 .. 5 s, with red up to 25 s), only if something changed.
   * The supplies are switched on for the refresh and off again
   */
  virtual void present()
  {
    if (!dirty_) {
      return;
    }
    dirty_ = false;

    if (Tri_Color) {
      write_cmd(CMD_DATA_START1, bw_,  FB_SIZE);
      write_cmd(CMD_DATA_START2, red_, FB_SIZE);
    }
    else if (Controller == UC8151_UC8253) {
      // the same frame in both memories: the controller exchanges them with every refresh, so which one is the new frame
      // is not known. The full waveform drives all pixels
      write_cmd(CMD_DATA_START1, bw_, FB_SIZE);
      write_cmd(CMD_DATA_START2, bw_, FB_SIZE);
    }
    else {
      // the waveform is selected by the old and the new color of a pixel. The inverted frame as the old one gives every
      // pixel a complete transition, whatever was on the paper before, and needs no second framebuffer
      write_inverted(CMD_DATA_START1, bw_, FB_SIZE);
      write_cmd(CMD_DATA_START2, bw_, FB_SIZE);
    }
    write_cmd(CMD_POWER_ON, nullptr, 0U);
    if (!wait_busy(POWER_DELAY)) {
      return;                           // the controller hangs or the BUSY line is broken, don't wait for it three times
    }
    write_cmd(CMD_DISPLAY_REFRESH, nullptr, 0U);
    if (!wait_busy(Refresh_Delay)) {
      return;
    }
    write_cmd(CMD_POWER_OFF, nullptr, 0U);
    wait_busy(POWER_DELAY);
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
    const std::size_t  idx  = static_cast<std::size_t>(p.y) * BYTES_X + static_cast<std::size_t>(p.x >> 3U);
    const std::uint8_t mask = static_cast<std::uint8_t>(0x80U >> (static_cast<unsigned>(p.x) & 0x07U));
    const bool red = Tri_Color && is_red(color);
    const bool ink = is_ink(color) && !red;
    bw_[idx] = static_cast<std::uint8_t>(ink ? (bw_[idx] & ~mask) : (bw_[idx] | mask));
    if (Tri_Color) {
      red_[idx] = static_cast<std::uint8_t>(red ? (red_[idx] | mask) : (red_[idx] & ~mask));
    }
    dirty_ = true;
  }


  virtual color::value_type pixel_get(vertex_type vertex)
  {
    if (!screen_is_inside(vertex)) {
      return color::none;
    }
    const vertex_type p = to_phys(vertex);
    const std::size_t  idx  = static_cast<std::size_t>(p.y) * BYTES_X + static_cast<std::size_t>(p.x >> 3U);
    const std::uint8_t mask = static_cast<std::uint8_t>(0x80U >> (static_cast<unsigned>(p.x) & 0x07U));
    if (Tri_Color && (red_[idx] & mask)) {
      return color::red;
    }
    return (((bw_[idx] & mask) != 0U) == picture_) ? color::white : color::black;
  }


  /**
   * Horizontal line, written directly into the framebuffer (box() and the filled primitives use it)
   */
  virtual void line_horz(vertex_type v0, vertex_type v1, color::value_type color)
  {
    util::min_max_swap(v0.x, v1.x);
    if ((v0.y < 0) || (v0.y >= static_cast<std::int16_t>(Screen_Size_Y)) || (v1.x < 0) || (v0.x >= static_cast<std::int16_t>(Screen_Size_X))) {
      return;
    }
    if (v0.x < 0) { v0.x = 0; }
    if (v1.x >= static_cast<std::int16_t>(Screen_Size_X)) { v1.x = static_cast<std::int16_t>(Screen_Size_X - 1U); }
    v1.y = v0.y;
    fill(to_phys(v0), to_phys(v1), color);
  }


  /**
   * Vertical line, written directly into the framebuffer
   */
  virtual void line_vert(vertex_type v0, vertex_type v1, color::value_type color)
  {
    util::min_max_swap(v0.y, v1.y);
    if ((v0.x < 0) || (v0.x >= static_cast<std::int16_t>(Screen_Size_X)) || (v1.y < 0) || (v0.y >= static_cast<std::int16_t>(Screen_Size_Y))) {
      return;
    }
    if (v0.y < 0) { v0.y = 0; }
    if (v1.y >= static_cast<std::int16_t>(Screen_Size_Y)) { v1.y = static_cast<std::int16_t>(Screen_Size_Y - 1U); }
    v1.x = v0.x;
    fill(to_phys(v0), to_phys(v1), color);
  }


private:

  /**
   * Fill an axis aligned run of pixels between two physical vertices (both included, inside the panel)
   * \param a First physical vertex
   * \param b Second physical vertex, same x or same y as a
   * \param color Color of the run
   */
  void fill(vertex_type a, vertex_type b, color::value_type color)
  {
    const bool red = Tri_Color && is_red(color);
    fill_plane(bw_, a, b, !is_ink(color) || red);
    if (Tri_Color) {
      fill_plane(red_, a, b, red);
    }
    dirty_ = true;
  }


  /**
   * Set or clear a run of bits in one plane: a run along the sources is written as whole bytes, a run along
   * the gates is one bit per row
   */
  static void fill_plane(std::uint8_t* plane, vertex_type a, vertex_type b, bool set)
  {
    if (a.y != b.y) {
      // along the gates
      util::min_max_swap(a.y, b.y);
      const std::uint8_t mask = static_cast<std::uint8_t>(0x80U >> (static_cast<unsigned>(a.x) & 0x07U));
      std::uint8_t* p = &plane[static_cast<std::size_t>(a.y) * BYTES_X + static_cast<std::size_t>(a.x >> 3U)];
      for (std::int_fast16_t y = a.y; y <= b.y; ++y, p += BYTES_X) {
        *p = static_cast<std::uint8_t>(set ? (*p | mask) : (*p & ~mask));
      }
      return;
    }
    // along the sources: partial first and last byte, whole bytes in between
    util::min_max_swap(a.x, b.x);
    std::uint8_t* const row    = &plane[static_cast<std::size_t>(a.y) * BYTES_X];
    const std::uint8_t  value  = set ? 0xFFU : 0x00U;
    const std::size_t   first  = static_cast<std::size_t>(a.x >> 3U);
    const std::size_t   last   = static_cast<std::size_t>(b.x >> 3U);
    const std::uint8_t  mask_f = static_cast<std::uint8_t>(0xFFU >> (static_cast<unsigned>(a.x) & 0x07U));           // a.x to the end of its byte
    const std::uint8_t  mask_l = static_cast<std::uint8_t>(0xFFU << (7U - (static_cast<unsigned>(b.x) & 0x07U)));    // start of its byte to b.x
    if (first == last) {
      const std::uint8_t mask = static_cast<std::uint8_t>(mask_f & mask_l);
      row[first] = static_cast<std::uint8_t>((row[first] & ~mask) | (value & mask));
      return;
    }
    row[first] = static_cast<std::uint8_t>((row[first] & ~mask_f) | (value & mask_f));
    for (std::size_t i = first + 1U; i < last; ++i) {
      row[i] = value;
    }
    row[last] = static_cast<std::uint8_t>((row[last] & ~mask_l) | (value & mask_l));
  }


  /**
   * Ink (black) if the color is light, in the picture mode if it is dark; color::none is always white paper
   */
  inline bool is_ink(color::value_type c) const
  {
    return (c != color::none) && ((color::color_to_L8(c) < 128U) == picture_);
  }

  /**
   * Red if the color is clearly red
   */
  static inline bool is_red(color::value_type c)
  {
    return (color::get_red(c) >= 128U) && (color::get_green(c) < 96U) && (color::get_blue(c) < 96U);
  }


  /**
   * Map a logical screen vertex to the physical panel (sources x gates), the 'm' orientations mirror the panel
   * top/bottom after the rotation
   */
  static inline vertex_type to_phys(vertex_type v)
  {
    const std::int16_t mx = static_cast<std::int16_t>(PHYS_X - 1U);
    const std::int16_t my = static_cast<std::int16_t>(PHYS_Y - 1U);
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


  /**
   * Set the border and the data polarity: 1 = white, 1 = red (DDX = 01), 10 hsync VCOM to data interval
   * \param floating True for a floating border (power off), false for a white border
   */
  void set_data_interval(bool floating) const
  {
    if (UC8179) {
      // BDZ (border Hi-Z), BDV, N2OCP = 0, DDX and a second byte with CDI
      const std::uint8_t cdi[2] = { static_cast<std::uint8_t>((floating ? 0x80U : 0x00U) | (Tri_Color ? 0x11U : 0x21U)), 0x07U };
      write_cmd(CMD_VCOM_DATA_INTERVAL, cdi, 2U);
    }
    else {
      // VBD, DDX, CDI
      const std::uint8_t cdi[1] = { static_cast<std::uint8_t>((floating ? 0xC0U : (Tri_Color ? 0x40U : 0x80U)) | 0x17U) };
      write_cmd(CMD_VCOM_DATA_INTERVAL, cdi, 1U);
    }
  }


  /**
   * Wait until the controller is not busy (at most 40 s), with a fixed delay as fallback
   * \param fallback Delay in ms if the io layer can't read the BUSY_N pin
   * \return False if the controller is still busy
   */
  bool wait_busy(std::uint32_t fallback) const
  {
    io::delay(1U);                      // the reference drivers wait at least 200 us before they look at BUSY_N
    for (std::uint_fast16_t n = 0U; n < 4000U; ++n) {
      std::uint8_t busy = 0U;
      std::size_t  len  = 1U;
      if (!io::read(device_handle_, OPT_BUSY, &busy, len, 0U) || (len != 1U)) {
        io::delay(fallback);
        return true;
      }
      if ((busy & 0x01U) == 0U) {
        return true;
      }
      io::delay(10U);
    }
    return false;
  }


  /**
   * Send a command with its parameters / data: command byte with io option 0, the rest with option 1
   */
  inline void write_cmd(std::uint8_t cmd, const std::uint8_t* data, std::size_t length) const
  {
    io::write(device_handle_, OPT_COMMAND, &cmd, 1U, nullptr, 0U);
    if (length != 0U) {
      io::write(device_handle_, OPT_DATA, data, length, nullptr, 0U);
    }
  }


  /**
   * Send a command with inverted data, in blocks of 64 bytes
   */
  void write_inverted(std::uint8_t cmd, const std::uint8_t* data, std::size_t length) const
  {
    std::uint8_t block[64];
    write_cmd(cmd, nullptr, 0U);
    while (length != 0U) {
      const std::size_t n = length < sizeof(block) ? length : sizeof(block);
      for (std::size_t i = 0U; i < n; ++i) {
        block[i] = static_cast<std::uint8_t>(~data[i]);
      }
      io::write(device_handle_, OPT_DATA, block, n, nullptr, 0U);
      data   += n;
      length -= n;
    }
  }

};

} // namespace head
} // namespace vic

#endif  // _VIC_HEAD_UC8151_H_
