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
// \brief MAX7219/MAX7221 head, 8 x 8 LED matrix driver
//
// Create a SPI device with the following characteristics to drive the MAX7219:
// mode = 0                 SCK idle low, data captured on rising edge
// lsb  = false             MSB is transmitted first
// tx_idle_value = 0xFF     output data value during data read (normally 0xFF)
// clock_speed = 10000000   clock speed of the bus in [Hz] (10 MHz maximum for MAX7219)
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_HEAD_MAX7219_H_
#define _VIC_HEAD_MAX7219_H_

#include "../drv.h"


// defines the head name and version
#define VIC_HEAD_MAX7219_VERSION   "MAX7219/21 head 2.10"

namespace vic {
namespace head {


/**
 * MAX7219 head is a monochrome LED / 7-segment driver, using 1 bit color depth
 * \param Screen_Size_X Screen (buffer) width, should be normally 8
 * \param Screen_Size_Y Screen (buffer) height, should be normally 8
 * \param Orientation Hardware orientation of the display
 * \param Density Pixels per inch of the display, see drv::screen_density(). 127 is one pixel per 0.2 mm
 */
template<std::uint16_t Screen_Size_X = 8U, std::uint16_t Screen_Size_Y = 8U,    // X, Y size, must match the orientation
         drv::orientation_type Orientation = drv::orientation_0,                // hardware orientation of the display
         std::uint16_t Density = 127U                                           // pixels per inch of the panel, 127: one layout unit (0.2 mm) is one pixel
>
class MAX7219 final : public drv
{
public:
  // register address map
  static const std::uint8_t REG_NOOP       = 0x00U;
  static const std::uint8_t REG_DIGIT0     = 0x01U;
  static const std::uint8_t REG_DECODE     = 0x09U;
  static const std::uint8_t REG_INTENSITY  = 0x0AU;
  static const std::uint8_t REG_SCANLIMIT  = 0x0BU;
  static const std::uint8_t REG_SHUTDOWN   = 0x0CU;
  static const std::uint8_t REG_TEST       = 0x0FU;

private:
  // vars
  const io::handle_type  device_handle_;           // (SPI) device handle
  std::uint8_t           digit_[Screen_Size_Y];    // display buffer, cause MAX7219 doesn't support reading data back


public:

  // the screen as constants, e.g. for a layout which the compiler works out (layout.h)
  static constexpr std::uint16_t width   = Screen_Size_X;    // screen width in pixels
  static constexpr std::uint16_t height  = Screen_Size_Y;    // screen height in pixels
  static constexpr std::uint16_t density = Density;          // pixels per inch

  /**
   * ctor
   * \param device_handle Logical SPI bus device handle
   */
  MAX7219(io::handle_type device_handle)
    : drv(Screen_Size_X, Screen_Size_Y,
          Screen_Size_X, Screen_Size_Y,     // no viewport support (screen = viewport)
          0, 0,                             // no viewport support
          Orientation,
          Density)
    , device_handle_(device_handle)
  {
    for (std::uint16_t i = 0U; i < Screen_Size_Y; ++i) {
      digit_[i] = 0U;
    }
  }


  /**
   * dtor
   * Shutdown the driver
   */
  ~MAX7219()
  {
    shutdown();
  }


  /////////////////////////////////////////////////////////////////////////////
  // M A N D A T O R Y   D R I V E R   F U N C T I O N S
  //

  virtual void init()
  {
    io::init(device_handle_);

    // set scan limit according to width or height
    write(REG_SCANLIMIT, (orientation_ == orientation_0)  || (orientation_ == orientation_180) ||
                         (orientation_ == orientation_0m) || (orientation_ == orientation_180m) ?
                         static_cast<std::uint8_t>(screen_height() - 1U) : static_cast<std::uint8_t>(screen_width() - 1U));

    // set no decode
    write(REG_DECODE, 0x00U);

    // start normal operation
    write(REG_SHUTDOWN, 0x01U);

    // no test mode
    write(REG_TEST, 0x00U);

    // clear buffer
    cls();

    // full brightness
    display_brightness(255U);
  }


  virtual void shutdown()
  {
    // clear buffer
    cls();

    // shutdown operation
    write(REG_SHUTDOWN, 0x00U);
  }


  inline virtual const char* version() const
  {
    return (const char*)VIC_HEAD_MAX7219_VERSION;
  }


  inline virtual bool is_graphic() const
  {
    // MAX7219 is a graphic display
    return true;
  }


  ///////////////////////////////////////////////////////////////////////////////
  // C O M M O N  F U N C T I O N S
  //

protected:

  virtual void cls(color::value_type bg_color = color::none)
  {
    (void)bg_color;
    // clear display
    for (std::uint_fast8_t i = 0U; i < screen_height(); ++i) {
      digit_[i] = 0U;
    }
    // data to MAX7219
    present();
  }


  virtual void present()
  {
    // copy memory bitmap to screen
    switch (Orientation) {
      case orientation_0 :
        for (std::int16_t y = 0; y < static_cast<std::int16_t>(viewport_height()); ++y) {
          write(static_cast<std::uint8_t>(REG_DIGIT0 + y), digit_[viewport_get().y + y]);
        }
        break;
      case orientation_90 :
        for (std::int16_t y = 0; y < static_cast<std::int16_t>(viewport_height()); ++y) {
          std::uint8_t data = 0U;
          for (std::int16_t x = 0; x < static_cast<std::int16_t>(viewport_width()); ++x) {
            data = static_cast<std::uint8_t>(data >> 1U);
            data = static_cast<std::uint8_t>(data | ((digit_[viewport_get().y + x] & (0x80U >> y)) ? 0x80U : 0x00U));
          }
          write(static_cast<std::uint8_t>(REG_DIGIT0 + y), data);
        }
        break;
      case orientation_180 :
        for (std::int16_t y = 0; y < static_cast<std::int16_t>(viewport_height()); ++y) {
          write(static_cast<std::uint8_t>(REG_DIGIT0 + y), util::byte_reverse(digit_[viewport_get().y + viewport_height() - y - 1]));
        }
        break;
      case orientation_270 :
        for (std::int16_t y = 0; y < static_cast<std::int16_t>(viewport_height()); ++y) {
          std::uint8_t data = 0U;
          for (std::int16_t x = 0; x < static_cast<std::int16_t>(viewport_width()); ++x) {
            data = static_cast<std::uint8_t>(data << 1U);
            data = static_cast<std::uint8_t>(data | ((digit_[viewport_get().y + x] & (0x01U << y)) ? 0x01U : 0x00U));
          }
          write(static_cast<std::uint8_t>(REG_DIGIT0 + y), data);
        }
        break;
      case orientation_0m :
        for (std::int16_t y = 0; y < static_cast<std::int16_t>(viewport_height()); ++y) {
          write(static_cast<std::uint8_t>(REG_DIGIT0 + y), digit_[viewport_get().y + viewport_height() - y - 1]);
        }
        break;
      case orientation_90m :
        for (std::int16_t y = 0; y < static_cast<std::int16_t>(viewport_height()); ++y) {
          std::uint8_t data = 0U;
          for (std::int16_t x = 0; x < static_cast<std::int16_t>(viewport_width()); ++x) {
            data = static_cast<std::uint8_t>(data >> 1U);
            data = static_cast<std::uint8_t>(data | ((digit_[viewport_get().y + x] & (0x01U << y)) ? 0x80U : 0x00U));
          }
          write(static_cast<std::uint8_t>(REG_DIGIT0 + y), data);
        }
        break;
      case orientation_180m :
        for (std::int16_t y = 0; y < static_cast<std::int16_t>(viewport_height()); ++y) {
          write(static_cast<std::uint8_t>(REG_DIGIT0 + y), util::byte_reverse(digit_[viewport_get().y + y]));
        }
        break;
      case orientation_270m :
        for (std::int16_t y = 0; y < static_cast<std::int16_t>(viewport_height()); ++y) {
          std::uint8_t data = 0U;
          for (std::int16_t x = 0; x < static_cast<std::int16_t>(viewport_width()); ++x) {
            data = static_cast<std::uint8_t>(data << 1U);
            data = static_cast<std::uint8_t>(data | ((digit_[viewport_get().y + x] & (0x80U >> y)) ? 0x01U : 0x00U));
          }
          write(static_cast<std::uint8_t>(REG_DIGIT0 + y), data);
        }
        break;
      default:
        break;
    }
  }


  ///////////////////////////////////////////////////////////////////////////////
  // G R A P H I C   F U N C T I O N S
  //

  virtual inline void pixel_set(vertex_type vertex, color::value_type color)
  {
    // check limits
    if (!screen_is_inside(vertex)) {
      // out of bounds
      return;
    }

    // set pixel in display buffer
    if (color::color_to_L1(color)) {
      digit_[vertex.y] |= static_cast<std::uint8_t>(0x01U << (static_cast<unsigned>(vertex.x) & 0x07U));     // set pixel
    }
    else {
      digit_[vertex.y] &= static_cast<std::uint8_t>(~(0x01U << (static_cast<unsigned>(vertex.x) & 0x07U)));  // clear pixel
    }
  }


  virtual inline color::value_type pixel_get(vertex_type vertex)
  {
    // check limits
    if (!screen_is_inside(vertex)) {
      // out of bounds
      return color::none;
    }
    return color::L1_to_color(static_cast<std::uint8_t>((static_cast<unsigned>(digit_[vertex.y]) >> (static_cast<unsigned>(vertex.x) & 0x07U)) & 0x01U));
  }


  ///////////////////////////////////////////////////////////////////////////////
  // D I S P L A Y   C O N T R O L
  //

public:

  /**
   * Enable/disable the display
   * \param enable True to switch the display on, false to switch it off (shutdown mode)
   */
  virtual void display_enable(bool enable = true)
  {
    write(REG_SHUTDOWN, enable ? 0x01U : 0x00U);
  }


  /**
   * Set display or backlight brightness
   * \param level 0: dark, backlight off; 255: maximum brightness, backlight full on
   */
  virtual void display_brightness(std::uint8_t level)
  {
    // set brightness, use upper nibble of level
    write(REG_INTENSITY, static_cast<std::uint8_t>(level >> 4U));
  }


private:

  /**
   * Write data to SPI
   * \param addr Register address
   * \param data Data
   * \return True if successful
   */
  inline bool write(std::uint8_t addr, std::uint8_t data)
  {
    const std::uint8_t data_out[2] = { addr, data };
    return io::write(device_handle_, 0U, data_out, 2U, nullptr, 0U);
  }

};

} // namespace head
} // namespace vic

#endif  // _VIC_HEAD_MAX7219_H_
