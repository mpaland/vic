///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2014-2020, PALANDesign Hannover, Germany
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
// \brief SSD1306 / SSD1309 / SH1106 / SH1107 head, monochrome OLED controller (128 x 64 typical)
// The controller RAM is organized in pages of 8 vertical pixels. With the (default)
// framebuffer the pixels are rendered in RAM and the whole buffer is sent with
// present(), which is the fastest option on a serial bus; horizontal and vertical
// lines (and with them boxes and filled primitives) are written directly into the
// framebuffer. Without framebuffer every
// pixel is a read-modify-write of one page byte on the display. The GDDRAM can only
// be read on the parallel buses (not on SPI / I2C) and the controller needs a dummy
// read first, both is the job of the io layer.
// See doc/SSD1306.md for the programming summary of the controller.
//
// Interface option values of io::write(): 0 = command, 1 = data (D/C# line on SPI).
// The head emits plain 8 bit command/data bytes for all interfaces: in 3-wire SPI mode
// the io layer has to build the 9 bit frames (D/C# bit + byte), in I2C mode the control
// byte is part of the stream. Panels which are not mapped to RAM column 0 (SH1106 with
// 128 pixels at column 2, 64 x 48 SSD1306 panels at column 32) use Column_Offset.
// The SH1106 has no horizontal addressing mode, every page is addressed and sent
// separately (see doc/SSD1306.md).
// The SH1107 (128 x 128, 64 x 128 panels) has the same pages, but its columns are the COM lines and its pages the
// segments: the mux ratio and the display offset belong to the X axis (see doc/SH1107.md).
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_HEAD_SSD1306_H_
#define _VIC_HEAD_SSD1306_H_

#include "../drv.h"


// defines the head name and version
#define VIC_HEAD_SSD1306_VERSION   "SSD1306 head 1.01"

namespace vic {
namespace head {


// interface type
typedef enum tag_SSD1306_interface_type {
  SSD1306_SPI3,  // 3-wire SPI
  SSD1306_SPI4,  // 4-wire SPI (D/C# line is the io option)
  SSD1306_I2C,   // I²C
  SSD1306_MEM    // 8-bit memory interface
} SSD1306_interface_type;

// controller type
typedef enum tag_SSD1306_controller_type {
  SSD1306_CTRL_SSD1306,   // SSD1306: 128 columns, horizontal addressing mode, charge pump 8Dh
  SSD1306_CTRL_SSD1309,   // SSD1309: like the SSD1306 without charge pump
  SSD1306_CTRL_SH1106,    // SH1106: 132 columns (128 pixel panels at column 2), page addressing only, charge pump ADh
  SSD1306_CTRL_SH1107     // SH1107: 128 x 128, page addressing, COM lines along the columns, charge pump ADh
} SSD1306_controller_type;


/**
 * SSD1306 display controller
 * The screen size is the LOGICAL size and must match the orientation, e.g. the 64 x 128 panel of the 128 x 64 SH1107
 * modules is 128 x 64 with orientation_90 or 270.
 * \param Screen_Size_X Screen width in pixel, 128 typical
 * \param Screen_Size_Y Screen height in pixel, 64 or 32 typical; the physical height must be a multiple of 8
 * \param Orientation Orientation of the display; orientation_0 is the datasheet default, the reference drivers
 *                    (Adafruit_SSD1306, u8g2) use segment remap + COM scan remap (A1h, C8h) as their rotation 0, which
 *                    is orientation_180 here. 0, 0m, 180 and 180m are done by the controller, 90 and 270 (and all
 *                    orientations of the SH1107) in software
 * \param Interface_Mode Interface mode
 * \param Framebuffer True to render into a RAM framebuffer which is sent with present() (recommended)
 * \param Charge_Pump True to enable the internal charge pump (SSD1306 8Dh 14h, SH1106 / SH1107 ADh 8Bh), false for an
 *                    external VCC supply; the SSD1309 has no charge pump
 * \param Controller SSD1306 (default), SSD1309, SH1106 or SH1107
 * \param Column_Offset First RAM column of the panel: 2 for 128 pixel SH1106 panels (132 column RAM), 32 for 64 x 48 SSD1306 panels
 * \param Density Pixels per inch of the display, see drv::screen_density(). 127 is one pixel per 0.2 mm
 * \param Display_Offset Display offset (D3h), the COM line of the first row (SH1107: of the first column), 60h for the
 *                       64 x 128 and 68h for the 80 x 128 panels of the SH1107
 */
template<std::uint16_t Screen_Size_X = 128U, std::uint16_t Screen_Size_Y = 64U,   // X, Y size, must match the orientation
         drv::orientation_type Orientation = drv::orientation_0,                  // orientation of the display
         SSD1306_interface_type Interface_Mode = SSD1306_I2C,                     // interface mode
         bool Framebuffer = true,                                                 // use framebuffer for fast rendering and pixel read
         bool Charge_Pump = true,                                                 // enable the internal charge pump, false for external VCC
         SSD1306_controller_type Controller = SSD1306_CTRL_SSD1306,               // controller variant
         std::uint8_t Column_Offset = (Controller == SSD1306_CTRL_SH1106) ? 2U : 0U,  // first RAM column of the panel
         std::uint16_t Density = 127U,                                            // pixels per inch of the panel, 127: one layout unit (0.2 mm) is one pixel
         std::uint8_t Display_Offset = (Controller != SSD1306_CTRL_SH1107) ? 0x00U :
                                       ((((Orientation == drv::orientation_90)  || (Orientation == drv::orientation_270) ||
                                          (Orientation == drv::orientation_90m) || (Orientation == drv::orientation_270m)) ? Screen_Size_Y : Screen_Size_X) == 64U) ? 0x60U :
                                       ((((Orientation == drv::orientation_90)  || (Orientation == drv::orientation_270) ||
                                          (Orientation == drv::orientation_90m) || (Orientation == drv::orientation_270m)) ? Screen_Size_Y : Screen_Size_X) == 80U) ? 0x68U : 0x00U
>
class SSD1306 final : public drv
{
  static const bool SH1106 = (Controller == SSD1306_CTRL_SH1106);
  static const bool SH1107 = (Controller == SSD1306_CTRL_SH1107);

  // physical panel
  static const bool          ROTATED = (Orientation == orientation_90)  || (Orientation == orientation_270) ||
                                       (Orientation == orientation_90m) || (Orientation == orientation_270m);
  static const bool          SOFT    = ROTATED || SH1107;                         // orientation done in software
  static const std::uint16_t PHYS_X  = ROTATED ? Screen_Size_Y : Screen_Size_X;   // columns
  static const std::uint16_t PHYS_Y  = ROTATED ? Screen_Size_X : Screen_Size_Y;   // rows, 8 per page

  static_assert(PHYS_Y % 8U == 0U, "SSD1306: the physical height must be a multiple of 8 (page height)");
  static_assert(!SH1107 || ((PHYS_X + Column_Offset <= 128U) && (PHYS_Y <= 128U)), "SSD1306: the panel exceeds the 128 x 128 RAM of the SH1107");

  // I²C control byte
  // bit 7 : Co : Continuation bit - 0: all following bytes are data/commands (stream), 1: single command
  // bit 6 : D/C# : Data/Command Selection bit, Data=1/Command=0
  static const std::uint8_t I2C_CONTROL_CMD_STREAM  = 0x00U;    // send a cmd stream
  static const std::uint8_t I2C_CONTROL_DATA_STREAM = 0x40U;    // send a data stream

  // Fundamental Commands
  static const std::uint8_t CMD_CONTRAST            = 0x81U;    // set contrast
  static const std::uint8_t CMD_TEST_OFF            = 0xA4U;    // test mode off, display RAM content
  static const std::uint8_t CMD_INVERSE_OFF         = 0xA6U;    // normal video mode
  static const std::uint8_t CMD_DISPLAY_OFF         = 0xAEU;    // sleep mode
  static const std::uint8_t CMD_DISPLAY_ON          = 0xAFU;    // normal mode

  // Addressing Setting Commands
  static const std::uint8_t CMD_MEMORY_ADDR_MODE    = 0x20U;    // memory addressing mode
  static const std::uint8_t CMD_COLUMN_ADDR         = 0x21U;    // column start and end address
  static const std::uint8_t CMD_PAGE_ADDR           = 0x22U;    // page start and end address

  // Hardware Configuration Commands
  static const std::uint8_t CMD_DISPLAY_START_LINE  = 0x40U;    // set RAM display start line
  static const std::uint8_t CMD_SEGMENT_REMAP_OFF   = 0xA0U;    // column address 0 is mapped to SEG0
  static const std::uint8_t CMD_SEGMENT_REMAP_ON    = 0xA1U;    // column address 127 is mapped to SEG0
  static const std::uint8_t CMD_MUX_RATIO           = 0xA8U;    // set MUX ratio to N+1 MUX
  static const std::uint8_t CMD_SCAN_DIR_REMAP_OFF  = 0xC0U;    // normal mode (RESET) Scan from COM0 to COM[N-1]
  static const std::uint8_t CMD_SCAN_DIR_REMAP_ON   = 0xC8U;    // remapped mode. Scan from COM[N-1] to COM0
  static const std::uint8_t CMD_DISPLAY_OFFSET      = 0xD3U;    // set vertical shift by COM from 0d~63d
  static const std::uint8_t CMD_COM_PIN_REMAP       = 0xDAU;    // COM pins hardware configuration

  // Timing & Driving Scheme Setting Commands
  static const std::uint8_t CMD_DISPLAY_CLK_DIV     = 0xD5U;    // define the divide ratio and set the Oscillator Frequency
  static const std::uint8_t CMD_PRECHARGE_PERIOD    = 0xD9U;    // Phase 1 period, Phase 2 period
  static const std::uint8_t CMD_VCOMH_DESELECT      = 0xDBU;    // VCOMH Deselect

  // Charge Pump Commands
  static const std::uint8_t CMD_CHARGE_PUMP         = 0x8DU;    // charge pump setting (SSD1306)
  static const std::uint8_t CMD_SH1106_DCDC         = 0xADU;    // DC-DC control mode set (SH1106, SH1107), 8Ah off, 8Bh on

  // SH1107
  static const std::uint8_t CMD_SH1107_PAGE_MODE    = 0x20U;    // page addressing mode, without parameter
  static const std::uint8_t CMD_SH1107_START_LINE   = 0xDCU;    // display start line (RAM column), 40h is not a command here

  // page addressing commands (SH1106, SH1107)
  static const std::uint8_t CMD_COLUMN_LOW          = 0x00U;    // lower nibble of the column address
  static const std::uint8_t CMD_COLUMN_HIGH         = 0x10U;    // upper nibble of the column address
  static const std::uint8_t CMD_PAGE_START          = 0xB0U;    // page start address

  // IO buffer for SPI and I²C: 32 data/cmd bytes + one control byte as max
  static const std::size_t IO_BUFFER_SIZE = 33U;
  static const std::size_t PAGES          = PHYS_Y / 8U;
  static const std::size_t FB_SIZE        = Framebuffer ? PAGES * PHYS_X : 1U;

  // vars
  const io::handle_type device_handle_;
  struct tag_framebuffer_type {
    std::uint8_t ctrl;              // control byte, needed for I²C data streams, so that ctrl and data are sent as one block
    std::uint8_t data[FB_SIZE];     // page organized pixel data (physical orientation): data[page * PHYS_X + x], bit (y & 7)
  } framebuffer_;
  std::uint8_t          io_buffer_[IO_BUFFER_SIZE];
  std::size_t           io_buffer_idx_;
  bool                  io_data_;     // true if the current sequence is a data sequence
  std::uint16_t         dirty_;       // SH1107: pages which changed since the last present(), one bit per page

public:

  // the screen as constants, e.g. for a layout which the compiler works out (layout.h)
  static constexpr std::uint16_t width   = Screen_Size_X;    // screen width in pixels
  static constexpr std::uint16_t height  = Screen_Size_Y;    // screen height in pixels
  static constexpr std::uint16_t density = Density;          // pixels per inch

  /////////////////////////////////////////////////////////////////////////////
  // M A N D A T O R Y   F U N C T I O N S

  /**
   * ctor
   * \param device_handle Device handle
   */
  SSD1306(io::handle_type device_handle)
    : drv(Screen_Size_X, Screen_Size_Y,
          Screen_Size_X, Screen_Size_Y,         // no viewport support (screen = viewport)
          0, 0,                                 // no viewport support
          Orientation,
          Density)
    , device_handle_(device_handle)
    , io_buffer_idx_(0U)
    , io_data_(false)
    , dirty_(0xFFFFU)
  {
    framebuffer_.ctrl = I2C_CONTROL_DATA_STREAM;
    for (std::size_t i = 0U; i < FB_SIZE; ++i) {
      framebuffer_.data[i] = 0U;
    }
  }


  /**
   * dtor
   * Shutdown the driver
   */
  ~SSD1306()
  {
    shutdown();
  }


  virtual void init()
  {
    io::init(device_handle_);

    // start command sequence
    write_begin(false);

    // display off
    write_cmd(CMD_DISPLAY_OFF);

    // set mux ratio to the number of COM lines: the rows, the columns of the SH1107
    write_cmd(CMD_MUX_RATIO, static_cast<std::uint8_t>((SH1107 ? PHYS_X : PHYS_Y) - 1U));

    // set the display offset
    write_cmd(CMD_DISPLAY_OFFSET, Display_Offset);

    // set the display start line to 0
    if (SH1107) {
      write_cmd(CMD_SH1107_START_LINE, 0x00U);
    }
    else {
      write_cmd(CMD_DISPLAY_START_LINE);
    }

    // orientation
    switch (SOFT ? orientation_0 : Orientation) {
      case orientation_0 :
        write_cmd(CMD_SEGMENT_REMAP_OFF);   // x-axis: normal
        write_cmd(CMD_SCAN_DIR_REMAP_OFF);  // y-axis: normal
        break;
      case orientation_0m :
        write_cmd(CMD_SEGMENT_REMAP_OFF);   // x-axis: normal
        write_cmd(CMD_SCAN_DIR_REMAP_ON);   // y-axis: mirror
        break;
      case orientation_180m :
        write_cmd(CMD_SEGMENT_REMAP_ON);    // x-axis: mirror
        write_cmd(CMD_SCAN_DIR_REMAP_OFF);  // y-axis: normal
        break;
      case orientation_180 :
        write_cmd(CMD_SEGMENT_REMAP_ON);    // x-axis: mirror
        write_cmd(CMD_SCAN_DIR_REMAP_ON);   // y-axis: mirror
        break;
      default :
        write_cmd(CMD_SEGMENT_REMAP_OFF);
        write_cmd(CMD_SCAN_DIR_REMAP_OFF);
        break;
    }

    // set COM pin map: alternative configuration for 64 lines, sequential for 32 lines (the SH1107 has none)
    if (!SH1107) {
      write_cmd(CMD_COM_PIN_REMAP, PHYS_Y > 32U ? 0x12U : 0x02U);
    }

    // set default contrast
    write_cmd(CMD_CONTRAST, 0x7FU);

    // set display to enable rendering from GDDRAM, no test mode
    write_cmd(CMD_TEST_OFF);

    // use normal mode
    write_cmd(CMD_INVERSE_OFF);

    // default oscillator clock
    write_cmd(CMD_DISPLAY_CLK_DIV, SH1107 ? 0x50U : 0x80U);

    // enable the charge pump (must be set before display on), the SSD1309 has none;
    // the SH1106 and SH1107 power up with their DC-DC on, it is switched off for an external VPP
    if (SH1106 || SH1107) {
      write_cmd(CMD_SH1106_DCDC, static_cast<std::uint8_t>(Charge_Pump ? 0x8BU : 0x8AU));
    }
    else if (Charge_Pump && (Controller != SSD1306_CTRL_SSD1309)) {
      write_cmd(CMD_CHARGE_PUMP, 0x14U);
    }

    // set the precharge cycles to high cap type
    write_cmd(CMD_PRECHARGE_PERIOD, 0x22U);

    // set the V_COMH deselect voltage to max (SH1107: 0.77 x VPP, its reset value)
    write_cmd(CMD_VCOMH_DESELECT, SH1107 ? 0x35U : 0x30U);

    // use horizontal addressing mode as default (the SH1106 has page addressing only, the SH1107 has no horizontal mode)
    if (SH1107) {
      write_cmd(CMD_SH1107_PAGE_MODE);
    }
    else if (!SH1106) {
      write_cmd(CMD_MEMORY_ADDR_MODE, 0x00U);
    }

    // turn the display on, the SH1107 wants its RAM cleared before
    if (!SH1107) {
      write_cmd(CMD_DISPLAY_ON);
    }

    write_end();

    cls();
    present();
    if (SH1107) {
      display_enable(true);
    }
  }


  virtual void shutdown()
  {
    // switch off the display
    display_enable(false);
  }


  inline virtual const char* version() const
  {
    return (const char*)VIC_HEAD_SSD1306_VERSION;
  }


  inline virtual bool is_graphic() const
  {
    // SSD1306 is a true graphic display
    return true;
  }


  /**
   * Access the framebuffer (page organized, physical orientation), only meaningful with Framebuffer = true
   * \return Pointer to PAGES * PHYS_X bytes
   */
  inline const std::uint8_t* framebuffer() const
  {
    return framebuffer_.data;
  }


  ///////////////////////////////////////////////////////////////////////////////
  // C O M M O N  F U N C T I O N S
  //

protected:

  /**
   * Clear screen, set all pixels off
   * \param bg_color Background color, every color which is not black switches the pixels on
   */
  virtual void cls(color::value_type bg_color = color::none)
  {
    const std::uint8_t fill = color::color_to_L1(bg_color) ? 0xFFU : 0x00U;
    if (Framebuffer) {
      for (std::size_t i = 0U; i < FB_SIZE; ++i) {
        framebuffer_.data[i] = fill;
      }
      dirty_ = 0xFFFFU;
    }
    else {
      // stream the whole GDDRAM page by page
      for (std::uint8_t page = 0U; page < static_cast<std::uint8_t>(PAGES); ++page) {
        set_address(0U, static_cast<std::uint8_t>(PHYS_X - 1U), page, page);
        write_begin(true);
        for (std::size_t i = 0U; i < PHYS_X; ++i) {
          write_cmd(fill);
        }
        write_end();
      }
    }
  }


  /**
   * Primitive rendering is done, copy the framebuffer to the display (SH1107: the changed pages)
   */
  virtual void present()
  {
    if (Framebuffer) {
      if (SH1106 || SH1107) {
        // page addressing: every page is addressed and sent separately
        for (std::uint8_t page = 0U; page < static_cast<std::uint8_t>(PAGES); ++page) {
          if (SH1107 && !((static_cast<unsigned>(dirty_) >> page) & 1U)) {
            continue;
          }
          set_address(0U, static_cast<std::uint8_t>(PHYS_X - 1U), page, page);
          write_begin(true);
          for (std::size_t i = 0U; i < PHYS_X; ++i) {
            write_cmd(framebuffer_.data[page * PHYS_X + i]);
          }
          write_end();
        }
        dirty_ = 0U;
      }
      else {
        set_address(0U, static_cast<std::uint8_t>(PHYS_X - 1U), 0U, static_cast<std::uint8_t>(PAGES - 1U));
        write_framebuffer();
      }
    }
  }


  ///////////////////////////////////////////////////////////////////////////////
  // G R A P H I C   F U N C T I O N S
  //

  virtual void pixel_set(vertex_type vertex, color::value_type color)
  {
    // check limits
    if (!screen_is_inside(vertex)) {
      // out of bounds
      return;
    }

    vertex = to_phys(vertex);
    const std::uint8_t page = static_cast<std::uint8_t>(vertex.y >> 3U);
    const std::uint8_t mask = static_cast<std::uint8_t>(0x01U << (static_cast<unsigned>(vertex.y) & 0x07U));

    if (Framebuffer) {
      mark_page(page);
      std::uint8_t& data = framebuffer_.data[page * PHYS_X + vertex.x];
      data = static_cast<std::uint8_t>(color::color_to_L1(color) ? (data | mask) : (data & ~mask));
    }
    else {
      // read-modify-write of the page byte on the display
      set_address(static_cast<std::uint8_t>(vertex.x), static_cast<std::uint8_t>(vertex.x), page, page);
      std::uint8_t data = 0U;
      read_data(data);
      data = static_cast<std::uint8_t>(color::color_to_L1(color) ? (data | mask) : (data & ~mask));
      set_address(static_cast<std::uint8_t>(vertex.x), static_cast<std::uint8_t>(vertex.x), page, page);
      write_begin(true);
      write_cmd(data);
      write_end();
    }
  }


  virtual color::value_type pixel_get(vertex_type vertex)
  {
    // check limits
    if (!screen_is_inside(vertex)) {
      // out of bounds
      return color::none;
    }

    vertex = to_phys(vertex);
    const std::uint8_t page = static_cast<std::uint8_t>(vertex.y >> 3U);
    std::uint8_t data = 0U;
    if (Framebuffer) {
      data = framebuffer_.data[page * PHYS_X + vertex.x];
    }
    else {
      set_address(static_cast<std::uint8_t>(vertex.x), static_cast<std::uint8_t>(vertex.x), page, page);
      read_data(data);
    }
    return color::L1_to_color(static_cast<std::uint8_t>((static_cast<unsigned>(data) >> (static_cast<unsigned>(vertex.y) & 0x07U)) & 0x01U));
  }


  /**
   * Horizontal line, written directly into the framebuffer
   */
  virtual void line_horz(vertex_type v0, vertex_type v1, color::value_type color)
  {
    if (!Framebuffer) {
      drv::line_horz(v0, v1, color);
      return;
    }
    util::min_max_swap(v0.x, v1.x);
    if ((v0.y < 0) || (v0.y >= static_cast<std::int16_t>(Screen_Size_Y)) || (v1.x < 0) || (v0.x >= static_cast<std::int16_t>(Screen_Size_X))) {
      return;
    }
    if (v0.x < 0) { v0.x = 0; }
    if (v1.x >= static_cast<std::int16_t>(Screen_Size_X)) { v1.x = static_cast<std::int16_t>(Screen_Size_X - 1U); }
    v1.y = v0.y;
    if (ROTATED) {
      fill_column(to_phys(v0), to_phys(v1), color);
    }
    else {
      fill_row(to_phys(v0), to_phys(v1), color);
    }
  }


  /**
   * Vertical line, written directly into the framebuffer
   */
  virtual void line_vert(vertex_type v0, vertex_type v1, color::value_type color)
  {
    if (!Framebuffer) {
      drv::line_vert(v0, v1, color);
      return;
    }
    util::min_max_swap(v0.y, v1.y);
    if ((v0.x < 0) || (v0.x >= static_cast<std::int16_t>(Screen_Size_X)) || (v1.y < 0) || (v0.y >= static_cast<std::int16_t>(Screen_Size_Y))) {
      return;
    }
    if (v0.y < 0) { v0.y = 0; }
    if (v1.y >= static_cast<std::int16_t>(Screen_Size_Y)) { v1.y = static_cast<std::int16_t>(Screen_Size_Y - 1U); }
    v1.x = v0.x;
    if (ROTATED) {
      fill_row(to_phys(v0), to_phys(v1), color);
    }
    else {
      fill_column(to_phys(v0), to_phys(v1), color);
    }
  }


private:

  /**
   * A page of the framebuffer is changed
   */
  inline void mark_page(std::size_t page)
  {
    if (SH1107) {
      dirty_ = static_cast<std::uint16_t>(dirty_ | (1U << page));
    }
  }


  /**
   * Run of pixels in one physical row (inside the panel): one bit per column byte
   */
  void fill_row(vertex_type v0, vertex_type v1, color::value_type color)
  {
    if (SOFT) {
      util::min_max_swap(v0.x, v1.x);
    }
    const bool         on   = color::color_to_L1(color) != 0U;
    const std::uint8_t mask = static_cast<std::uint8_t>(0x01U << (static_cast<unsigned>(v0.y) & 0x07U));
    mark_page(static_cast<std::size_t>(v0.y >> 3U));
    std::uint8_t* p = &framebuffer_.data[static_cast<std::size_t>(v0.y >> 3U) * PHYS_X + static_cast<std::size_t>(v0.x)];
    for (std::int_fast16_t x = v0.x; x <= v1.x; ++x, ++p) {
      *p = static_cast<std::uint8_t>(on ? (*p | mask) : (*p & ~mask));
    }
  }


  /**
   * Run of pixels in one physical column (inside the panel): partial first and last page byte, whole bytes in between
   */
  void fill_column(vertex_type v0, vertex_type v1, color::value_type color)
  {
    if (SOFT) {
      util::min_max_swap(v0.y, v1.y);
    }
    const bool         on     = color::color_to_L1(color) != 0U;
    const std::size_t  first  = static_cast<std::size_t>(v0.y >> 3U);
    const std::size_t  last   = static_cast<std::size_t>(v1.y >> 3U);
    const std::uint8_t mask_f = static_cast<std::uint8_t>(0xFFU << (static_cast<unsigned>(v0.y) & 0x07U));           // v0.y to the end of its page
    const std::uint8_t mask_l = static_cast<std::uint8_t>(0xFFU >> (7U - (static_cast<unsigned>(v1.y) & 0x07U)));    // start of its page to v1.y
    if (SH1107) {
      for (std::size_t page = first; page <= last; ++page) {
        mark_page(page);
      }
    }
    std::uint8_t* p = &framebuffer_.data[first * PHYS_X + static_cast<std::size_t>(v0.x)];
    if (first == last) {
      const std::uint8_t mask = static_cast<std::uint8_t>(mask_f & mask_l);
      *p = static_cast<std::uint8_t>(on ? (*p | mask) : (*p & ~mask));
      return;
    }
    *p = static_cast<std::uint8_t>(on ? (*p | mask_f) : (*p & ~mask_f));
    p += PHYS_X;
    for (std::size_t page = first + 1U; page < last; ++page, p += PHYS_X) {
      *p = on ? 0xFFU : 0x00U;
    }
    *p = static_cast<std::uint8_t>(on ? (*p | mask_l) : (*p & ~mask_l));
  }


  ///////////////////////////////////////////////////////////////////////////////
  // D I S P L A Y   C O N T R O L
  //

public:

  /**
   * Enable/disable the display
   * \param enable True to switch the display on, false to switch it off (standby, powersave)
   */
  virtual void display_enable(bool enable = true)
  {
    write_begin(false);
    write_cmd(enable ? CMD_DISPLAY_ON : CMD_DISPLAY_OFF);
    write_end();
  }


  /**
   * Set the screen offset (display start line)
   * The start line moves the 64 rows of the panel, on the SH1107 its 128 columns
   * \param position Memory position shown at the left / top edge. Only y is possible, only x in the 90 / 270 orientations,
   *                 on the SH1107 it is the other way round
   * \return False for the other direction and for panels with less than 64 rows (SH1107: 128 columns): the controller wraps
   *         around at the end of its RAM
   */
  virtual bool set_offset(vertex_type position)
  {
    // an orientation of the controller mirrors the COM outputs, so the start line is always the first row. An orientation in
    // software mirrors the RAM address
    const bool mirror_x = (Orientation == orientation_180) || (Orientation == orientation_180m) || (Orientation == orientation_90)  || (Orientation == orientation_90m);
    const bool mirror_y = (Orientation == orientation_0m)  || (Orientation == orientation_180)  || (Orientation == orientation_270) || (Orientation == orientation_90m);
    std::uint16_t line = 0U;
    if (SH1107) {
      if ((PHYS_X != 128U) || !offset_line(position, !ROTATED, mirror_x, line)) {
        return false;
      }
    }
    else if ((PHYS_Y != 64U) || !offset_line(position, ROTATED, SOFT && mirror_y, line)) {
      return false;
    }
    write_begin(false);
    if (SH1107) {
      write_cmd(CMD_SH1107_START_LINE, static_cast<std::uint8_t>(line));
    }
    else {
      write_cmd(static_cast<std::uint8_t>(CMD_DISPLAY_START_LINE | line));
    }
    write_end();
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
   * Set display contrast brightness
   * \param level 0: minimum; 255: maximum
   */
  virtual void display_contrast(std::uint8_t level)
  {
    write_begin(false);
    write_cmd(CMD_CONTRAST, level);
    write_end();
  }


  ///////////////////////////////////////////////////////////////////////////////

private:

  /**
   * Map a logical screen vertex to the physical panel if the orientation is done in software, the 'm' orientations mirror
   * the panel top/bottom after the rotation
   */
  static inline vertex_type to_phys(vertex_type v)
  {
    const std::int16_t mx = static_cast<std::int16_t>(PHYS_X - 1U);
    const std::int16_t my = static_cast<std::int16_t>(PHYS_Y - 1U);
    switch (SOFT ? Orientation : orientation_0) {
      case orientation_0m   : return { v.x, static_cast<std::int16_t>(my - v.y) };
      case orientation_180  : return { static_cast<std::int16_t>(mx - v.x), static_cast<std::int16_t>(my - v.y) };
      case orientation_180m : return { static_cast<std::int16_t>(mx - v.x), v.y };
      case orientation_90   : return { static_cast<std::int16_t>(mx - v.y), v.x };
      case orientation_90m  : return { static_cast<std::int16_t>(mx - v.y), static_cast<std::int16_t>(my - v.x) };
      case orientation_270  : return { v.y, static_cast<std::int16_t>(my - v.x) };
      case orientation_270m : return { v.y, v.x };
      case orientation_0 :
      default               : return v;
    }
  }


  /**
   * Set the GDDRAM address window (horizontal addressing mode) or the page and column (SH1106 / SH1107, page addressing),
   * the columns are panel columns, the RAM column offset of the panel is added
   */
  void set_address(std::uint8_t col_start, std::uint8_t col_end, std::uint8_t page_start, std::uint8_t page_end)
  {
    write_begin(false);
    if (SH1106 || SH1107) {
      (void)col_end; (void)page_end;
      const std::uint8_t col = static_cast<std::uint8_t>(col_start + Column_Offset);
      write_cmd(static_cast<std::uint8_t>(CMD_PAGE_START  | (page_start & 0x0FU)));
      write_cmd(static_cast<std::uint8_t>(CMD_COLUMN_LOW  | (col & 0x0FU)));
      write_cmd(static_cast<std::uint8_t>(CMD_COLUMN_HIGH | (col >> 4U)));
    }
    else {
      write_cmd(CMD_MEMORY_ADDR_MODE, 0x00U);
      write_cmd(CMD_COLUMN_ADDR, static_cast<std::uint8_t>(col_start + Column_Offset), static_cast<std::uint8_t>(col_end + Column_Offset));
      write_cmd(CMD_PAGE_ADDR, page_start, page_end);
    }
    write_end();
  }


  /**
   * Start a command or data sequence
   * \param data True for data, false for commands
   */
  inline void write_begin(bool data)
  {
    io_data_       = data;
    io_buffer_idx_ = 0U;
    if (Interface_Mode == SSD1306_I2C) {
      io_buffer_[io_buffer_idx_++] = data ? I2C_CONTROL_DATA_STREAM : I2C_CONTROL_CMD_STREAM;
    }
  }


  /**
   * Finish the sequence and send it, the io option is 0 for commands and 1 for data
   */
  inline void write_end()
  {
    const std::size_t header = (Interface_Mode == SSD1306_I2C) ? 1U : 0U;
    if (io_buffer_idx_ > header) {
      io::write(device_handle_, io_data_ ? 1U : 0U, io_buffer_, io_buffer_idx_, nullptr, 0U);
    }
    io_buffer_idx_ = 0U;
  }


  // write one byte to the sequence, the sequence is flushed and continued if the buffer is full
  inline void write_cmd(std::uint8_t cmd)
  {
    if (io_buffer_idx_ >= IO_BUFFER_SIZE) {
      write_end();
      write_begin(io_data_);
    }
    io_buffer_[io_buffer_idx_++] = cmd;
  }

  inline void write_cmd(std::uint8_t cmd, std::uint8_t param1)
  {
    write_cmd(cmd);
    write_cmd(param1);
  }

  inline void write_cmd(std::uint8_t cmd, std::uint8_t param1, std::uint8_t param2)
  {
    write_cmd(cmd);
    write_cmd(param1);
    write_cmd(param2);
  }


  /**
   * Write the whole framebuffer as one data block
   */
  inline void write_framebuffer()
  {
    if (Interface_Mode == SSD1306_I2C) {
      // control byte and data in one block
      io::write(device_handle_, 1U, &framebuffer_.ctrl, 1U + FB_SIZE, nullptr, 0U);
    }
    else {
      io::write(device_handle_, 1U, framebuffer_.data, FB_SIZE, nullptr, 0U);
    }
  }


  /**
   * Read one data byte from the GDDRAM at the actual address
   * \param data Receives the byte, unchanged if the interface can't read
   * \return True if successful
   */
  inline bool read_data(std::uint8_t& data)
  {
    std::size_t length = 1U;
    std::uint8_t byte = 0U;
    if (io::read(device_handle_, 1U, &byte, length, 0U) && (length == 1U)) {
      data = byte;
      return true;
    }
    return false;
  }

};

} // namespace head
} // namespace vic

#endif  // _VIC_HEAD_SSD1306_H_
