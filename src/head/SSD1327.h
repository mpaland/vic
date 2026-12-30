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
// \brief SSD1327 head, 128 x 128 OLED controller with 16 gray levels
// The RAM holds 4 bits per pixel, two pixels per byte. The head renders into a RAM
// framebuffer (8 KB for 128 x 128) and sends the changed rows with present(). All orientations are
// done in software, the remap register keeps the nibble remap (high nibble = left
// pixel). See doc/SSD1327.md for the programming summary.
//
// Interface option values of io::write(): 0 = command, 1 = data (the D/C# line). The
// parameters of a command are commands too (D/C# low), unlike the SSD1322.
// The head emits plain 8 bit command / data bytes for all interfaces: in 3-wire SPI mode
// the io layer has to build the 9 bit frames (D/C# bit + byte), in I2C mode the control
// byte is part of the stream. The serial interfaces can't read back.
// io::init() has to pulse the reset line (RES# low >= 100 us).
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_HEAD_SSD1327_H_
#define _VIC_HEAD_SSD1327_H_

#include "../drv.h"


// defines the head name and version
#define VIC_HEAD_SSD1327_VERSION   "SSD1327 head 1.00"

namespace vic {
namespace head {


// interface type
typedef enum tag_SSD1327_interface_type {
  SSD1327_SPI3,  // 3-wire SPI
  SSD1327_SPI4,  // 4-wire SPI (D/C# line is the io option)
  SSD1327_I2C,   // I²C
  SSD1327_MEM    // 8-bit memory interface
} SSD1327_interface_type;


/**
 * SSD1327 display controller
 * The screen size is the LOGICAL size and must match the orientation. The common 1.5" 128 x 128 modules are upright
 * with orientation_180, their reference drivers use the remap 51h, which is the same picture turned by 180 degrees.
 * \param Screen_Size_X Logical screen width in pixel
 * \param Screen_Size_Y Logical screen height in pixel
 * \param Orientation Orientation of the display (done in software)
 * \param Interface_Mode Interface mode
 * \param Column_Offset First RAM column of the panel in units of 2 pixels (8 for the 96 x 96 panels)
 * \param Display_Offset Display offset (A2h), the COM line of the first row (60h for the 96 x 96 panels)
 * \param Contrast Contrast current 0 .. 255
 * \param Density Pixels per inch of the display, see drv::screen_density(). 127 is one pixel per 0.2 mm
 */
template<std::uint16_t Screen_Size_X = 128U, std::uint16_t Screen_Size_Y = 128U,  // X, Y size, must match the orientation
         drv::orientation_type Orientation = drv::orientation_0,                  // orientation of the display
         SSD1327_interface_type Interface_Mode = SSD1327_SPI4,                    // interface mode
         std::uint8_t Column_Offset  = 0U,                                        // first RAM column in 2 pixel units
         std::uint8_t Display_Offset = 0U,                                        // COM line of the first row
         std::uint8_t Contrast       = 0x7FU,                                     // contrast current
         std::uint16_t Density = 127U                                             // pixels per inch of the panel, 127: one layout unit (0.2 mm) is one pixel
>
class SSD1327 final : public drv
{
  // I²C control byte, see the SSD1306 head
  static const std::uint8_t I2C_CONTROL_CMD_STREAM  = 0x00U;    // send a cmd stream
  static const std::uint8_t I2C_CONTROL_DATA_STREAM = 0x40U;    // send a data stream

  // commands
  static const std::uint8_t CMD_COLUMN_ADDR         = 0x15U;    // start, end in 2 pixel units 0 .. 63
  static const std::uint8_t CMD_ROW_ADDR            = 0x75U;    // start, end 0 .. 127
  static const std::uint8_t CMD_CONTRAST            = 0x81U;
  static const std::uint8_t CMD_REMAP               = 0xA0U;    // column remap, nibble remap, increment, COM remap, COM split
  static const std::uint8_t CMD_START_LINE          = 0xA1U;
  static const std::uint8_t CMD_DISPLAY_OFFSET      = 0xA2U;
  static const std::uint8_t CMD_DISPLAY_NORMAL      = 0xA4U;
  static const std::uint8_t CMD_DISPLAY_ALL_ON      = 0xA5U;
  static const std::uint8_t CMD_DISPLAY_ALL_OFF     = 0xA6U;
  static const std::uint8_t CMD_DISPLAY_INVERSE     = 0xA7U;
  static const std::uint8_t CMD_MUX_RATIO           = 0xA8U;    // rows - 1, 15 .. 127
  static const std::uint8_t CMD_FUNCTION_SELECT_A   = 0xABU;    // 01h internal VDD regulator
  static const std::uint8_t CMD_DISPLAY_OFF         = 0xAEU;
  static const std::uint8_t CMD_DISPLAY_ON          = 0xAFU;
  static const std::uint8_t CMD_PHASE_LENGTH        = 0xB1U;
  static const std::uint8_t CMD_CLOCK_DIV           = 0xB3U;
  static const std::uint8_t CMD_GPIO                = 0xB5U;
  static const std::uint8_t CMD_PRECHARGE2          = 0xB6U;
  static const std::uint8_t CMD_GRAY_TABLE          = 0xB8U;
  static const std::uint8_t CMD_GRAY_LINEAR         = 0xB9U;
  static const std::uint8_t CMD_PRECHARGE_VOLTAGE   = 0xBCU;
  static const std::uint8_t CMD_VCOMH               = 0xBEU;
  static const std::uint8_t CMD_FUNCTION_SELECT_B   = 0xD5U;    // second precharge, VSL
  static const std::uint8_t CMD_COMMAND_LOCK        = 0xFDU;    // 12h unlock, 16h lock

  // remap bits
  static const std::uint8_t REMAP_COLUMN            = 0x01U;
  static const std::uint8_t REMAP_NIBBLE            = 0x02U;    // high nibble = left pixel
  static const std::uint8_t REMAP_VERTICAL_INC      = 0x04U;
  static const std::uint8_t REMAP_COM_SCAN          = 0x10U;
  static const std::uint8_t REMAP_COM_SPLIT         = 0x40U;

  // physical panel
  static const bool          ROTATED = (Orientation == orientation_90)  || (Orientation == orientation_270) ||
                                       (Orientation == orientation_90m) || (Orientation == orientation_270m);
  static const std::uint16_t PHYS_X  = ROTATED ? Screen_Size_Y : Screen_Size_X;   // columns
  static const std::uint16_t PHYS_Y  = ROTATED ? Screen_Size_X : Screen_Size_Y;   // rows
  static const std::size_t   BYTES_X = PHYS_X / 2U;                               // two pixels per byte
  static const std::size_t   FB_SIZE = BYTES_X * PHYS_Y;
  static const std::size_t   MAX_CMDS = 32U;                                      // longest command sequence

  static_assert(PHYS_X % 2U == 0U, "SSD1327: the physical width must be even");
  static_assert((PHYS_X / 2U + Column_Offset <= 64U) && (PHYS_Y <= 128U), "SSD1327: the panel exceeds the 128 x 128 RAM");
  static_assert(PHYS_Y >= 16U, "SSD1327: the mux ratio is at least 16 rows");

  // vars
  const io::handle_type device_handle_;
  struct tag_framebuffer_type {
    std::uint8_t ctrl;              // control byte, needed for I²C data streams, so that ctrl and data are sent as one block
    std::uint8_t data[FB_SIZE];     // row organized, high nibble = left pixel
  } framebuffer_;
  std::uint8_t          first_;     // first row which changed since the last present()
  std::uint8_t          end_;       // last changed row + 1 (first_ >= end_: none)

public:

  // the screen as constants, e.g. for a layout which the compiler works out (layout.h)
  static constexpr std::uint16_t width   = Screen_Size_X;    // screen width in pixels
  static constexpr std::uint16_t height  = Screen_Size_Y;    // screen height in pixels
  static constexpr std::uint16_t density = Density;          // pixels per inch

  /**
   * ctor
   * \param device_handle Device handle
   */
  SSD1327(io::handle_type device_handle)
    : drv(Screen_Size_X, Screen_Size_Y,
          Screen_Size_X, Screen_Size_Y,         // no viewport support (screen = viewport)
          0, 0,                                 // no viewport support
          Orientation,
          Density)
    , device_handle_(device_handle)
    , first_(0U)
    , end_(static_cast<std::uint8_t>(PHYS_Y))
  {
    framebuffer_.ctrl = I2C_CONTROL_DATA_STREAM;
    for (std::size_t i = 0U; i < FB_SIZE; ++i) {
      framebuffer_.data[i] = 0U;
    }
  }


  ~SSD1327()
  {
    shutdown();
  }


  /////////////////////////////////////////////////////////////////////////////
  // M A N D A T O R Y   F U N C T I O N S

  virtual void init()
  {
    io::init(device_handle_);           // includes the hardware reset

    // values of the u8g2 / Adafruit / Waveshare sequences, see doc/SSD1327.md
    const std::uint8_t sequence[] = {
      CMD_COMMAND_LOCK,      0x12U,                                                // unlock
      CMD_DISPLAY_OFF,
      CMD_MUX_RATIO,         static_cast<std::uint8_t>(PHYS_Y - 1U),
      CMD_START_LINE,        0x00U,
      CMD_DISPLAY_OFFSET,    Display_Offset,
      CMD_REMAP,             REMAP_COM_SPLIT | REMAP_NIBBLE,                       // horizontal increment, no column / COM remap
      CMD_FUNCTION_SELECT_A, 0x01U,                                                // internal VDD regulator
      CMD_CONTRAST,          Contrast,
      CMD_PHASE_LENGTH,      0x51U,                                                // phase 1 = 1, phase 2 = 5 DCLK
      CMD_CLOCK_DIV,         0x00U,                                                // divide by 1, lowest oscillator frequency
      CMD_GPIO,              0x03U,                                                // GPIO high, enables the VCC converter of some modules
      CMD_GRAY_LINEAR,
      CMD_PRECHARGE_VOLTAGE, 0x08U,                                                // VCOMH
      CMD_VCOMH,             0x07U,                                                // 0.86 x VCC
      CMD_PRECHARGE2,        0x04U,                                                // 4 DCLK
      CMD_FUNCTION_SELECT_B, 0x62U,                                                // second precharge on, internal VSL
      CMD_DISPLAY_NORMAL
    };
    static_assert(sizeof(sequence) <= MAX_CMDS, "SSD1327: init sequence too long");
    write_cmds(sequence, sizeof(sequence));

    // the RAM is undefined after power on: clear it before the display is switched on
    cls();
    present();
    display_enable(true);
  }


  virtual void shutdown()
  {
    display_enable(false);
  }


  inline virtual const char* version() const
  {
    return (const char*)VIC_HEAD_SSD1327_VERSION;
  }


  inline virtual bool is_graphic() const
  {
    return true;
  }


  /**
   * Access the framebuffer (row organized nibbles, physical orientation)
   */
  inline const std::uint8_t* framebuffer() const
  {
    return framebuffer_.data;
  }


  ///////////////////////////////////////////////////////////////////////////////
  // C O M M O N  F U N C T I O N S
  //

protected:

  virtual void cls(color::value_type bg_color = color::none)
  {
    const std::uint8_t fill = static_cast<std::uint8_t>(color::color_to_L4(bg_color) * 0x11U);
    for (std::size_t i = 0U; i < FB_SIZE; ++i) {
      framebuffer_.data[i] = fill;
    }
    first_ = 0U;
    end_   = static_cast<std::uint8_t>(PHYS_Y);
  }


  /**
   * Copy the changed rows of the framebuffer to the display: window over the rows, then all of them in one block
   */
  virtual void present()
  {
    if (first_ >= end_) {
      return;
    }
    const std::uint8_t window[6] = { CMD_COLUMN_ADDR, Column_Offset, static_cast<std::uint8_t>(Column_Offset + BYTES_X - 1U),
                                     CMD_ROW_ADDR,    first_,        static_cast<std::uint8_t>(end_ - 1U) };
    write_cmds(window, sizeof(window));
    const std::size_t offset = first_ * BYTES_X;
    const std::size_t length = static_cast<std::size_t>(end_ - first_) * BYTES_X;
    if (Interface_Mode == SSD1327_I2C) {
      // control byte and data in one block: the control byte takes the place of the byte in front of the rows for the transfer
      std::uint8_t* const block = (offset != 0U) ? &framebuffer_.data[offset - 1U] : &framebuffer_.ctrl;
      const std::uint8_t  saved = *block;
      *block = I2C_CONTROL_DATA_STREAM;
      io::write(device_handle_, 1U, block, 1U + length, nullptr, 0U);
      *block = saved;
    }
    else {
      io::write(device_handle_, 1U, &framebuffer_.data[offset], length, nullptr, 0U);
    }
    first_ = static_cast<std::uint8_t>(PHYS_Y);
    end_   = 0U;
  }


  ///////////////////////////////////////////////////////////////////////////////
  // G R A P H I C   F U N C T I O N S
  //

  virtual void pixel_set(vertex_type vertex, color::value_type color)
  {
    if (!screen_is_inside(vertex)) {
      return;
    }
    const vertex_type p = to_phys(vertex);
    std::uint8_t& data = framebuffer_.data[static_cast<std::size_t>(p.y) * BYTES_X + static_cast<std::size_t>(p.x >> 1U)];
    const std::uint8_t gs = color::color_to_L4(color);
    mark_rows(p.y, p.y);
    data = static_cast<std::uint8_t>((p.x & 1) ? ((data & 0xF0U) | gs) : ((data & 0x0FU) | (static_cast<unsigned>(gs) << 4U)));
  }


  virtual color::value_type pixel_get(vertex_type vertex)
  {
    if (!screen_is_inside(vertex)) {
      return color::none;
    }
    const vertex_type p = to_phys(vertex);
    const std::uint8_t data = framebuffer_.data[static_cast<std::size_t>(p.y) * BYTES_X + static_cast<std::size_t>(p.x >> 1U)];
    return color::L4_to_color(static_cast<std::uint8_t>((p.x & 1) ? (data & 0x0FU) : (data >> 4U)));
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
   * The physical rows from .. to (included) are changed
   */
  inline void mark_rows(std::int16_t from, std::int16_t to)
  {
    if (from < first_) { first_ = static_cast<std::uint8_t>(from); }
    if (to   >= end_)  { end_   = static_cast<std::uint8_t>(to + 1); }
  }


  /**
   * Fill an axis aligned run of pixels between two physical vertices (both included, inside the panel)
   * \param a First physical vertex
   * \param b Second physical vertex, same x or same y as a
   * \param color Color of the run
   */
  void fill(vertex_type a, vertex_type b, color::value_type color)
  {
    const std::uint8_t gs = color::color_to_L4(color);
    if (a.y != b.y) {
      // along the rows: one nibble per row
      util::min_max_swap(a.y, b.y);
      mark_rows(a.y, b.y);
      const bool low = (a.x & 1) != 0;
      std::uint8_t* p = &framebuffer_.data[static_cast<std::size_t>(a.y) * BYTES_X + static_cast<std::size_t>(a.x >> 1U)];
      for (std::int_fast16_t y = a.y; y <= b.y; ++y, p += BYTES_X) {
        *p = static_cast<std::uint8_t>(low ? ((*p & 0xF0U) | gs) : ((*p & 0x0FU) | (static_cast<unsigned>(gs) << 4U)));
      }
      return;
    }
    // along the columns: single nibbles at the ends, whole bytes (two pixels) in between
    util::min_max_swap(a.x, b.x);
    mark_rows(a.y, a.y);
    std::uint8_t* p = &framebuffer_.data[static_cast<std::size_t>(a.y) * BYTES_X + static_cast<std::size_t>(a.x >> 1U)];
    std::int_fast16_t x = a.x;
    if (x & 1) {
      *p = static_cast<std::uint8_t>((*p & 0xF0U) | gs);
      ++p;
      ++x;
    }
    for (; x < b.x; x += 2) {
      *p++ = static_cast<std::uint8_t>(gs * 0x11U);
    }
    if (x == b.x) {
      *p = static_cast<std::uint8_t>((*p & 0x0FU) | (static_cast<unsigned>(gs) << 4U));
    }
  }


  ///////////////////////////////////////////////////////////////////////////////
  // D I S P L A Y   C O N T R O L
  //

public:

  /**
   * Enable/disable the display (sleep mode), the RAM is retained
   */
  virtual void display_enable(bool enable = true)
  {
    const std::uint8_t cmd = enable ? CMD_DISPLAY_ON : CMD_DISPLAY_OFF;
    write_cmds(&cmd, 1U);
  }


  /**
   * Set the screen offset (display start line), along the 128 rows of the panel
   * \param position Memory position shown at the left / top edge, only y is possible, only x in the 90 / 270 orientations
   * \return False for the other direction and for panels with less than 128 rows: the controller wraps around at the end of its RAM
   */
  virtual bool set_offset(vertex_type position)
  {
    const bool mirror_y = (Orientation == orientation_0m)  || (Orientation == orientation_180) ||     // see to_phys()
                          (Orientation == orientation_270) || (Orientation == orientation_90m);
    std::uint16_t line = 0U;
    if ((PHYS_Y != 128U) || !offset_line(position, ROTATED, mirror_y, line)) {
      return false;
    }
    const std::uint8_t cmds[] = { CMD_START_LINE, static_cast<std::uint8_t>(line) };
    write_cmds(cmds, sizeof(cmds));
    return true;
  }


  /**
   * Set the display brightness. The controller has one register for it, the contrast current
   * \param level 0: minimum; 255: maximum
   */
  virtual void display_brightness(std::uint8_t level)
  {
    display_contrast(level);
  }


  /**
   * Set the contrast current
   * \param level 0: minimum; 255: maximum
   */
  virtual void display_contrast(std::uint8_t level)
  {
    const std::uint8_t cmds[2] = { CMD_CONTRAST, level };
    write_cmds(cmds, 2U);
  }


  /**
   * Inverse display (GS0 <-> GS15)
   */
  void display_inverse(bool inverse)
  {
    const std::uint8_t cmd = inverse ? CMD_DISPLAY_INVERSE : CMD_DISPLAY_NORMAL;
    write_cmds(&cmd, 1U);
  }


private:

  /**
   * Map a logical screen vertex to the physical panel, the 'm' orientations mirror the panel top/bottom after the rotation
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
   * Send commands with their parameters in one block, all with the io option 0
   * \param cmds Command bytes, MAX_CMDS as maximum
   */
  void write_cmds(const std::uint8_t* cmds, std::size_t length) const
  {
    if (Interface_Mode != SSD1327_I2C) {
      io::write(device_handle_, 0U, cmds, length, nullptr, 0U);
      return;
    }
    std::uint8_t buffer[MAX_CMDS + 1U];
    buffer[0] = I2C_CONTROL_CMD_STREAM;
    for (std::size_t i = 0U; i < length; ++i) {
      buffer[i + 1U] = cmds[i];
    }
    io::write(device_handle_, 0U, buffer, length + 1U, nullptr, 0U);
  }

};

} // namespace head
} // namespace vic

#endif  // _VIC_HEAD_SSD1327_H_
