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
// \brief AMOLED head for the QSPI controllers CO5300, SH8601, RM67162 and RM690B0
// (e.g. 1.43" / 1.75" 466 x 466 round, 1.64" 280 x 456, 1.8" 368 x 448, 1.91" 240 x 536, 2.41" 450 x 600 panels).
// The controllers share the MIPI Display Command Set, but not the abilities of the TFT controllers behind the MIPI_DCS
// head: an address window has to start at an even column and row and to have an even width and height, so single pixels
// can't be written, and most of them can't exchange rows and columns.
// The head is an RGB565 head: it draws into an RGB565 framebuffer of the application (e.g. in the PSRAM), in any
// orientation, with alpha blending and pixel_get(). present() sends the changed panel lines, extended to even numbers.
// See doc/AMOLED.md for the programming summary.
//
// io layer convention (QSPI, mode 0): every io::write() is one packet = one CS low period, the head builds the complete
// packet with instruction and address:
// option 0 = command:  02h 00h cmd 00h, parameters; all bytes on one line (SIO0)
// option 1 = pixels:   32h 00h 2Ch 00h (3Ch for the following packets), pixels, high byte first; the first four bytes on
//                      one line, the pixels on four lines
// The controllers signal the vertical blanking on their TE pin. An io layer can wait for it before a pixel packet with
// 2Ch (the first one of a present()) to avoid tearing.
// The hardware reset (RESX low >= 30 us, then wait 120 ms, the time until a sleep out is allowed) and the power enable of the panel are the job of io::init().
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_HEAD_AMOLED_H_
#define _VIC_HEAD_AMOLED_H_

#include "RGB565.h"


// defines the head name and version
#define VIC_HEAD_AMOLED_VERSION   "AMOLED head 1.00"

namespace vic {
namespace head {


// supported controllers
typedef enum tag_AMOLED_controller_type {
  AMOLED_CO5300,      // 480 x 480
  AMOLED_SH8601,      // 368 x 448
  AMOLED_RM67162,     // 240 x 536
  AMOLED_RM690B0      // 480 x 600
} AMOLED_controller_type;


// vendor init tables: cmd, arg count (bit 7 set: a delay in ms follows the args), args, [delay]
// MADCTL (36h), the pixel format (3Ah), display on (29h) and the brightness (51h) are sent by the head
namespace AMOLED_init {

  static const std::uint8_t CO5300[] = {
    0x11, 0x80, 120,                                // sleep out
    0xFE, 1, 0x00,                                  // command page 0
    0xC4, 1, 0x80,                                  // SPI writes into the RAM
    0x53, 1, 0x20,                                  // brightness control on, dimming off
    0x35, 1, 0x00,                                  // tearing effect line on
    0x63, 1, 0xFF,                                  // brightness of the high brightness mode
    0x58, 1, 0x00                                   // sunlight readability enhancement off
  };

  static const std::uint8_t SH8601[] = {
    0x11, 0x80, 120,                                // sleep out
    0x13, 0,                                        // normal display mode
    0x35, 1, 0x00,                                  // tearing effect line on
    0x53, 1, 0x20,                                  // brightness control on, dimming off
    0x58, 1, 0x00                                   // sunlight readability enhancement off
  };

  static const std::uint8_t RM67162[] = {
    0xFE, 1, 0x00,                                  // command page 0
    0x11, 0x80, 120,                                // sleep out
    0xFE, 1, 0x05,  0x05, 1, 0x05,                  // page 5: OVSS control, ELVSS -3.95 V
    0xFE, 1, 0x01,  0x73, 1, 0x25,                  // page 1: OVSS level -4.0 V
    0xFE, 1, 0x00,
    0xC4, 1, 0x80,                                  // SPI writes into the RAM
    0x35, 1, 0x00,                                  // tearing effect line on
    0x53, 1, 0x20                                   // brightness control on, dimming off
  };

  static const std::uint8_t RM690B0[] = {
    0xFE, 1, 0x20,                                  // page 20h
    0x26, 1, 0x0A,                                  // MIPI off
    0x24, 1, 0x80,                                  // SPI writes into the RAM
    0x5A, 1, 0x51,  0x5B, 1, 0x2E,                  // SWIRE setting for the power supply (BV6804)
    0xFE, 1, 0x00,                                  // command page 0
    0xC2, 0x81, 0x00, 10,                           // internal timing
    0xC4, 1, 0x80,                                  // SPI writes into the RAM
    0x35, 1, 0x00,                                  // tearing effect line on
    0x53, 1, 0x20,                                  // brightness control on, dimming off
    0x11, 0x80, 120                                 // sleep out
  };

} // namespace AMOLED_init


/**
 * QSPI AMOLED display controller
 * The screen size is the LOGICAL size and must match the orientation. The framebuffer has the native size of the panel,
 * Native_X * Native_Y pixels, e.g. 434312 bytes for 466 x 466.
 * \param Controller Controller type, selects the init table
 * \param Screen_Size_X Logical screen width in pixel
 * \param Screen_Size_Y Logical screen height in pixel
 * \param Orientation Orientation of the display (done in software)
 * \param Offset_X First RAM column of the panel, must be even: 6 for 466 x 466, 20 for 280 x 456 and 22 for 410 x 502
 *                 (CO5300), 16 for 450 x 600 (RM690B0). The offset belongs to the panel, not to the orientation
 * \param Offset_Y First RAM row of the panel, must be even
 * \param Density Pixels per inch of the display, see drv::screen_density(). 127 is one pixel per 0.2 mm
 */
template<AMOLED_controller_type Controller,
         std::uint16_t Screen_Size_X, std::uint16_t Screen_Size_Y,                 // X, Y size, must match the orientation
         drv::orientation_type Orientation = drv::orientation_0,                   // orientation of the display
         std::uint16_t Offset_X = 0U, std::uint16_t Offset_Y = 0U,                 // panel offset in the RAM
         std::uint16_t Density = 127U                                              // pixels per inch of the panel, 127: one layout unit (0.2 mm) is one pixel
>
class AMOLED final : public RGB565<Screen_Size_X, Screen_Size_Y, Orientation, Density>
{
  typedef RGB565<Screen_Size_X, Screen_Size_Y, Orientation, Density> base_type;

  // MIPI DCS commands
  static const std::uint8_t CMD_SLPIN               = 0x10U;    // sleep in
  static const std::uint8_t CMD_INVOFF              = 0x20U;    // display inversion off
  static const std::uint8_t CMD_INVON               = 0x21U;    // display inversion on
  static const std::uint8_t CMD_DISPOFF             = 0x28U;    // display off
  static const std::uint8_t CMD_DISPON              = 0x29U;    // display on
  static const std::uint8_t CMD_CASET               = 0x2AU;    // column address set
  static const std::uint8_t CMD_RASET               = 0x2BU;    // row address set
  static const std::uint8_t CMD_RAMWR               = 0x2CU;    // memory write
  static const std::uint8_t CMD_MADCTL              = 0x36U;    // memory access control
  static const std::uint8_t CMD_COLMOD              = 0x3AU;    // pixel format
  static const std::uint8_t CMD_RAMWRC              = 0x3CU;    // memory write continue
  static const std::uint8_t CMD_WRDISBV             = 0x51U;    // write display brightness

  // QSPI instructions
  static const std::uint8_t INSTR_COMMAND           = 0x02U;    // command and parameters on one line
  static const std::uint8_t INSTR_PIXELS            = 0x32U;    // address on one line, pixels on four lines

  // io options
  static const std::uint32_t OPT_COMMAND            = 0U;
  static const std::uint32_t OPT_PIXELS             = 1U;

  static const std::size_t HEADER_BYTES             = 4U;       // instruction and 24 bit address
  static const std::size_t STREAM_PIXELS            = 256U;     // pixels per packet
  static const std::uint8_t BRIGHTNESS              = 0xD0U;    // after init()

  static_assert(((base_type::Native_X % 2U) == 0U) && ((base_type::Native_Y % 2U) == 0U), "AMOLED: the panel size must be even");
  static_assert(((Offset_X % 2U) == 0U) && ((Offset_Y % 2U) == 0U), "AMOLED: the panel offset must be even");

  // vars
  const io::handle_type device_handle_;
  std::uint8_t          packet_[HEADER_BYTES + STREAM_PIXELS * 2U];

public:

  /**
   * ctor
   * \param device_handle Device handle
   * \param buffer The framebuffer, Native_X * Native_Y pixels; nullptr: set it with set_buffer() before init()
   */
  AMOLED(io::handle_type device_handle, std::uint16_t* buffer = nullptr)
    : base_type(buffer)
    , device_handle_(device_handle)
  { }


  /**
   * dtor
   * Shutdown the driver
   */
  ~AMOLED()
  {
    shutdown();
  }


  /////////////////////////////////////////////////////////////////////////////
  // M A N D A T O R Y   F U N C T I O N S

  virtual void init()
  {
    io::init(device_handle_);

    // vendor init table
    std::size_t length = 0U;
    const std::uint8_t* table = init_table(length);
    std::size_t i = 0U;
    while (i < length) {
      const std::uint8_t cmd   = table[i++];
      const std::uint8_t count = table[i++];
      const std::uint8_t args  = static_cast<std::uint8_t>(count & 0x7FU);
      write_cmd(cmd, &table[i], args);
      i += args;
      if (count & 0x80U) {
        io::delay(table[i++]);
      }
    }

    const std::uint8_t madctl = 0x00U;                          // no mirror, RGB
    const std::uint8_t colmod = 0x55U;                          // RGB565
    write_cmd(CMD_MADCTL, &madctl, 1U);
    write_cmd(CMD_COLMOD, &colmod, 1U);

    // clear the framebuffer and the RAM of the controller before the display is switched on
    base_type::init();
    display_enable(true);
    display_brightness(BRIGHTNESS);
  }


  virtual void shutdown()
  {
    // display off and sleep in, the controllers need 120 ms to enter the sleep mode (before power off or sleep out)
    write_cmd(CMD_DISPOFF, nullptr, 0U);
    write_cmd(CMD_SLPIN, nullptr, 0U);
    io::delay(120U);
  }


  inline virtual const char* version() const
  {
    return (const char*)VIC_HEAD_AMOLED_VERSION;
  }


  ///////////////////////////////////////////////////////////////////////////////
  // D I S P L A Y   C O N T R O L
  //

  /**
   * Enable/disable the display (28h / 29h), the RAM is retained
   */
  virtual void display_enable(bool enable = true)
  {
    write_cmd(enable ? CMD_DISPON : CMD_DISPOFF, nullptr, 0U);
  }


  /**
   * Set the display brightness (51h)
   * \param level 0: dark; 255: maximum
   */
  virtual void display_brightness(std::uint8_t level)
  {
    write_cmd(CMD_WRDISBV, &level, 1U);
  }


  /**
   * Display inversion (20h / 21h)
   */
  void display_inverse(bool inverse)
  {
    write_cmd(inverse ? CMD_INVON : CMD_INVOFF, nullptr, 0U);
  }


protected:

  /**
   * Send the panel lines first .. end - 1, extended to an even first line and an even number of lines
   */
  virtual void flush(std::uint16_t first, std::uint16_t end)
  {
    if (this->get_buffer() == nullptr) {
      return;     // the buffer was taken away after the drawing
    }
    first = static_cast<std::uint16_t>(first & ~1U);
    end   = static_cast<std::uint16_t>((end + 1U) & ~1U);
    set_window(CMD_CASET, Offset_X, static_cast<std::uint16_t>(Offset_X + base_type::Native_X - 1U));
    set_window(CMD_RASET, static_cast<std::uint16_t>(Offset_Y + first), static_cast<std::uint16_t>(Offset_Y + end - 1U));

    const std::uint16_t* p = this->get_buffer() + static_cast<std::size_t>(first) * base_type::Native_X;
    std::size_t      count = static_cast<std::size_t>(end - first) * base_type::Native_X;
    std::uint8_t       cmd = CMD_RAMWR;
    while (count != 0U) {
      const std::size_t n = count < STREAM_PIXELS ? count : STREAM_PIXELS;
      packet_[0] = INSTR_PIXELS;
      packet_[1] = 0x00U;
      packet_[2] = cmd;
      packet_[3] = 0x00U;
      std::uint8_t* d = &packet_[HEADER_BYTES];
      for (std::size_t i = 0U; i < n; ++i) {
        const std::uint16_t pixel = *p++;
        *d++ = static_cast<std::uint8_t>(pixel >> 8U);
        *d++ = static_cast<std::uint8_t>(pixel);
      }
      io::write(device_handle_, OPT_PIXELS, packet_, HEADER_BYTES + n * 2U, nullptr, 0U);
      cmd    = CMD_RAMWRC;
      count -= n;
    }
  }


private:

  /**
   * Select the vendor init table of the controller
   */
  static const std::uint8_t* init_table(std::size_t& length)
  {
    switch (Controller) {
      case AMOLED_SH8601  : length = sizeof(AMOLED_init::SH8601);  return AMOLED_init::SH8601;
      case AMOLED_RM67162 : length = sizeof(AMOLED_init::RM67162); return AMOLED_init::RM67162;
      case AMOLED_RM690B0 : length = sizeof(AMOLED_init::RM690B0); return AMOLED_init::RM690B0;
      case AMOLED_CO5300  :
      default             : length = sizeof(AMOLED_init::CO5300);  return AMOLED_init::CO5300;
    }
  }


  /**
   * Set the start and end address (inclusive) of the columns or rows
   */
  void set_window(std::uint8_t cmd, std::uint16_t start, std::uint16_t end) const
  {
    const std::uint8_t args[4] = { static_cast<std::uint8_t>(start >> 8U), static_cast<std::uint8_t>(start), static_cast<std::uint8_t>(end >> 8U), static_cast<std::uint8_t>(end) };
    write_cmd(cmd, args, 4U);
  }


  /**
   * Send a command packet: instruction, address with the command, up to four parameters
   */
  void write_cmd(std::uint8_t cmd, const std::uint8_t* args, std::size_t length) const
  {
    std::uint8_t packet[HEADER_BYTES + 4U] = { INSTR_COMMAND, 0x00U, cmd, 0x00U, 0U, 0U, 0U, 0U };
    for (std::size_t i = 0U; i < length; ++i) {
      packet[HEADER_BYTES + i] = args[i];
    }
    io::write(device_handle_, OPT_COMMAND, packet, HEADER_BYTES + length, nullptr, 0U);
  }

};

} // namespace head
} // namespace vic

#endif  // _VIC_HEAD_AMOLED_H_
