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
// \brief Generic MIPI DCS head for the SPI / parallel TFT controllers which share
// the MIPI Display Command Set: ILI9341, ILI9342C / E, ILI9488, ST7735, ST7789, ST7796,
// GC9A01, GC9107, JD9853 and NV3007. The controllers differ only in their vendor init sequence, the panel
// size, the GRAM offset of the panel and the pixel format on SPI (the ILI9488
// takes 18 bit pixels only). The head writes directly into the GRAM through the
// column / row address window (2Ah / 2Bh / 2Ch) with native auto increment, the
// orientation is done with the MADCTL register (36h).
// The init tables follow the reference drivers (TFT_eSPI, Adafruit, M5GFX, Arduino_GFX), see
// doc/MIPI_DCS.md.
//
// io layer convention: io::write() option 0 = command, 1 = data (the D/C line),
// io::read() option 1 reads GRAM pixels (3 bytes per pixel, the io layer sends
// the dummy clock / byte of the controller). A write only io layer returns false
// from io::read(), pixel_get() then returns color::none.
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_HEAD_MIPI_DCS_H_
#define _VIC_HEAD_MIPI_DCS_H_

#include "../drv.h"


// defines the head name and version
#define VIC_HEAD_MIPI_DCS_VERSION   "MIPI DCS head 1.04"

namespace vic {
namespace head {


// supported controllers
typedef enum tag_MIPI_DCS_controller_type {
  MIPI_DCS_ILI9341,     // 240 x 320
  MIPI_DCS_ILI9488,     // 320 x 480, 18 bit pixels on SPI
  MIPI_DCS_ST7735,      // 128 x 160 (128 x 128, 80 x 160 with offsets)
  MIPI_DCS_ST7789,      // 240 x 320 (240 x 240, 135 x 240 with offsets)
  MIPI_DCS_ST7796,      // 320 x 480
  MIPI_DCS_GC9A01,      // 240 x 240 round
  MIPI_DCS_JD9853,      // 240 x 320 (172 x 320 with offset), init from the OTP
  MIPI_DCS_ILI9342C,    // 320 x 240 (landscape GRAM: orientation_0 is 320 wide)
  MIPI_DCS_ILI9342E,    // 320 x 240, the successor of the ILI9342C with another vendor command set
  MIPI_DCS_NV3007,      // 168 x 428, 2.79" 142 x 428 panel (with offset)
  MIPI_DCS_NV3007_165,  // 168 x 428, 1.65" / 1.68" 142 x 428 panel (with offset)
  MIPI_DCS_GC9107       // 128 x 160 or 128 x 128 (GM pins), 0.85" 128 x 128 panel, no memory read
} MIPI_DCS_controller_type;


// vendor init tables: cmd, arg count (bit 7 set: a delay in ms follows the args, FFh = 500 ms), args, [delay]
// MADCTL (36h) and the pixel format (3Ah) are not part of the tables, the head sets them
namespace MIPI_DCS_init {

  static const std::uint8_t ILI9341[] = {
    0xEF, 3, 0x03, 0x80, 0x02,
    0xCF, 3, 0x00, 0xC1, 0x30,                      // power control B
    0xED, 4, 0x64, 0x03, 0x12, 0x81,                // power on sequence control
    0xE8, 3, 0x85, 0x00, 0x78,                      // driver timing control A
    0xCB, 5, 0x39, 0x2C, 0x00, 0x34, 0x02,          // power control A
    0xF7, 1, 0x20,                                  // pump ratio control
    0xEA, 2, 0x00, 0x00,                            // driver timing control B
    0xC0, 1, 0x23,                                  // power control 1, VRH = 4.6 V
    0xC1, 1, 0x10,                                  // power control 2
    0xC5, 2, 0x3E, 0x28,                            // VCOM control 1
    0xC7, 1, 0x86,                                  // VCOM control 2
    0x37, 1, 0x00,                                  // vertical scroll start
    0xB1, 2, 0x00, 0x18,                            // frame rate control 79 Hz
    0xB6, 3, 0x08, 0x82, 0x27,                      // display function control
    0xF2, 1, 0x00,                                  // 3 gamma off
    0x26, 1, 0x01,                                  // gamma curve 1
    0xE0, 15, 0x0F, 0x31, 0x2B, 0x0C, 0x0E, 0x08, 0x4E, 0xF1, 0x37, 0x07, 0x10, 0x03, 0x0E, 0x09, 0x00,
    0xE1, 15, 0x00, 0x0E, 0x14, 0x03, 0x11, 0x07, 0x31, 0xC1, 0x48, 0x08, 0x0F, 0x0C, 0x31, 0x36, 0x0F,
    0x11, 0x80, 120,                                // sleep out
    0x29, 0x80, 20                                  // display on
  };

  static const std::uint8_t ILI9488[] = {
    0xE0, 15, 0x00, 0x03, 0x09, 0x08, 0x16, 0x0A, 0x3F, 0x78, 0x4C, 0x09, 0x0A, 0x08, 0x16, 0x1A, 0x0F,
    0xE1, 15, 0x00, 0x16, 0x19, 0x03, 0x0F, 0x05, 0x32, 0x45, 0x46, 0x04, 0x0E, 0x0D, 0x35, 0x37, 0x0F,
    0xC0, 2, 0x17, 0x15,                            // power control 1
    0xC1, 1, 0x41,                                  // power control 2
    0xC5, 3, 0x00, 0x12, 0x80,                      // VCOM control
    0xB0, 1, 0x00,                                  // interface mode control
    0xB1, 1, 0xA0,                                  // frame rate 60 Hz
    0xB4, 1, 0x02,                                  // display inversion control, 2 dot
    0xB6, 2, 0x02, 0x02,                            // display function control
    0xE9, 1, 0x00,                                  // set image function, 24 bit data bus off
    0xF7, 4, 0xA9, 0x51, 0x2C, 0x82,                // adjust control 3
    0x11, 0x80, 120,                                // sleep out
    0x29, 0x80, 25                                  // display on
  };

  static const std::uint8_t ST7735[] = {
    0x01, 0x80, 150,                                // software reset
    0x11, 0x80, 0xFF,                               // sleep out, 500 ms
    0xB1, 3, 0x01, 0x2C, 0x2D,                      // frame rate normal mode
    0xB2, 3, 0x01, 0x2C, 0x2D,                      // frame rate idle mode
    0xB3, 6, 0x01, 0x2C, 0x2D, 0x01, 0x2C, 0x2D,    // frame rate partial mode
    0xB4, 1, 0x07,                                  // display inversion control, line inversion drive in all modes
    0xC0, 3, 0xA2, 0x02, 0x84,                      // power control 1
    0xC1, 1, 0xC5,                                  // power control 2
    0xC2, 2, 0x0A, 0x00,                            // power control 3
    0xC3, 2, 0x8A, 0x2A,                            // power control 4
    0xC4, 2, 0x8A, 0xEE,                            // power control 5
    0xC5, 1, 0x0E,                                  // VCOM control 1
    0xE0, 16, 0x02, 0x1C, 0x07, 0x12, 0x37, 0x32, 0x29, 0x2D, 0x29, 0x25, 0x2B, 0x39, 0x00, 0x01, 0x03, 0x10,
    0xE1, 16, 0x03, 0x1D, 0x07, 0x06, 0x2E, 0x2C, 0x29, 0x2D, 0x2E, 0x2E, 0x37, 0x3F, 0x00, 0x00, 0x02, 0x10,
    0x13, 0x80, 10,                                 // normal display mode on
    0x29, 0x80, 100                                 // display on
  };

  static const std::uint8_t ST7789[] = {
    0x01, 0x80, 150,                                // software reset
    0x11, 0x80, 10,                                 // sleep out
    0x13, 0x80, 10,                                 // normal display mode on
    0x29, 0x80, 10                                  // display on
  };

  static const std::uint8_t ST7796[] = {
    0x01, 0x80, 120,                                // software reset
    0x11, 0x80, 120,                                // sleep out
    0xF0, 1, 0xC3,                                  // command set control, enable part 1
    0xF0, 1, 0x96,                                  // enable part 2
    0xB4, 1, 0x01,                                  // display inversion control, 1 dot
    0xB6, 3, 0x80, 0x02, 0x3B,                      // display function control
    0xE8, 8, 0x40, 0x8A, 0x00, 0x00, 0x29, 0x19, 0xA5, 0x33,   // display output ctrl adjust
    0xC1, 1, 0x06,                                  // power control 2
    0xC2, 1, 0xA7,                                  // power control 3
    0xC5, 0x81, 0x18, 120,                          // VCOM control
    0xE0, 14, 0xF0, 0x09, 0x0B, 0x06, 0x04, 0x15, 0x2F, 0x54, 0x42, 0x3C, 0x17, 0x14, 0x18, 0x1B,
    0xE1, 0x8E, 0xE0, 0x09, 0x0B, 0x06, 0x04, 0x03, 0x2B, 0x43, 0x42, 0x3B, 0x16, 0x14, 0x17, 0x1B, 120,
    0xF0, 1, 0x3C,                                  // disable part 1
    0xF0, 0x81, 0x69, 120,                          // disable part 2
    0x29, 0x80, 20                                  // display on
  };

  static const std::uint8_t GC9A01[] = {
    0xEF, 0,
    0xEB, 1, 0x14,
    0xFE, 0,                                        // inter register enable 1
    0xEF, 0,                                        // inter register enable 2
    0xEB, 1, 0x14,
    0x84, 1, 0x40,
    0x85, 1, 0xFF,
    0x86, 1, 0xFF,
    0x87, 1, 0xFF,
    0x88, 1, 0x0A,
    0x89, 1, 0x21,
    0x8A, 1, 0x00,
    0x8B, 1, 0x80,
    0x8C, 1, 0x01,
    0x8D, 1, 0x01,
    0x8E, 1, 0xFF,
    0x8F, 1, 0xFF,
    0xB6, 2, 0x00, 0x00,                            // display function control
    0x90, 4, 0x08, 0x08, 0x08, 0x08,
    0xBD, 1, 0x06,
    0xBC, 1, 0x00,
    0xFF, 3, 0x60, 0x01, 0x04,
    0xC3, 1, 0x13,                                  // power control 2
    0xC4, 1, 0x13,                                  // power control 3
    0xC9, 1, 0x22,                                  // power control 4
    0xBE, 1, 0x11,
    0xE1, 2, 0x10, 0x0E,
    0xDF, 3, 0x21, 0x0C, 0x02,
    0xF0, 6, 0x45, 0x09, 0x08, 0x08, 0x26, 0x2A,    // gamma 1
    0xF1, 6, 0x43, 0x70, 0x72, 0x36, 0x37, 0x6F,    // gamma 2
    0xF2, 6, 0x45, 0x09, 0x08, 0x08, 0x26, 0x2A,    // gamma 3
    0xF3, 6, 0x43, 0x70, 0x72, 0x36, 0x37, 0x6F,    // gamma 4
    0xED, 2, 0x1B, 0x0B,
    0xAE, 1, 0x77,
    0xCD, 1, 0x63,
    0x70, 9, 0x07, 0x07, 0x04, 0x0E, 0x0F, 0x09, 0x07, 0x08, 0x03,
    0xE8, 1, 0x34,                                  // frame rate
    0x62, 12, 0x18, 0x0D, 0x71, 0xED, 0x70, 0x70, 0x18, 0x0F, 0x71, 0xEF, 0x70, 0x70,
    0x63, 12, 0x18, 0x11, 0x71, 0xF1, 0x70, 0x70, 0x18, 0x13, 0x71, 0xF3, 0x70, 0x70,
    0x64, 7, 0x28, 0x29, 0xF1, 0x01, 0xF1, 0x00, 0x07,
    0x66, 10, 0x3C, 0x00, 0xCD, 0x67, 0x45, 0x45, 0x10, 0x00, 0x00, 0x00,
    0x67, 10, 0x00, 0x3C, 0x00, 0x00, 0x00, 0x01, 0x54, 0x10, 0x32, 0x98,
    0x74, 7, 0x10, 0x85, 0x80, 0x00, 0x00, 0x4E, 0x00,
    0x98, 2, 0x3E, 0x07,
    0x35, 0,                                        // tearing effect line on
    0x11, 0x80, 120,                                // sleep out
    0x29, 0x80, 20                                  // display on
  };

  // the JD9853 loads its vendor registers from the OTP, the datasheet power on sequence (8.7 option 2) needs
  // only sleep out and display on; the vendor registers are not documented in the preliminary datasheet
  static const std::uint8_t JD9853[] = {
    0x01, 0x80, 120,                                // software reset, 120 ms before sleep out
    0x11, 0x80, 120,                                // sleep out
    0x13, 0,                                        // normal display mode on
    0x29, 0x80, 20                                  // display on
  };

  // the 2" IPS panel of the M5Stack CoreS3 (values of the M5GFX panel driver)
  static const std::uint8_t ILI9342C[] = {
    0xC8, 3, 0xFF, 0x93, 0x42,                      // enable the extended command set
    0xC0, 2, 0x12, 0x12,                            // power control 1
    0xC1, 1, 0x03,                                  // power control 2
    0xC5, 1, 0xF2,                                  // VCOM control 1
    0xB0, 1, 0xE0,                                  // RGB interface signal control
    0xF6, 3, 0x01, 0x00, 0x00,                      // interface control
    0xE0, 15, 0x00, 0x0C, 0x11, 0x04, 0x11, 0x08, 0x37, 0x89, 0x4C, 0x06, 0x0C, 0x0A, 0x2E, 0x34, 0x0F,
    0xE1, 15, 0x00, 0x0B, 0x11, 0x05, 0x13, 0x09, 0x33, 0x67, 0x48, 0x07, 0x0E, 0x0B, 0x2E, 0x33, 0x0F,
    0xB6, 4, 0x08, 0x82, 0x1D, 0x04,                // display function control
    0x38, 0,                                        // idle mode off
    0x11, 0x80, 120,                                // sleep out
    0x29, 0x80, 20                                  // display on
  };

  // the same panel with the ILI9342E: the vendor registers and both gamma tables moved (DDh, E4h / E5h)
  static const std::uint8_t ILI9342E[] = {
    0xDD, 1, 0x01,                                  // enable the extended command set
    0xD5, 1, 0x00,
    0xB1, 1, 0x22,
    0xC8, 1, 0x38,                                  // power control 3 (VCOM)
    0xCB, 1, 0x1C,
    0xC9, 1, 0x1A,
    0xCA, 1, 0x1A,
    0xB7, 4, 0x5A, 0x41, 0x11, 0x19,
    0xE4, 15, 0x04, 0x08, 0x11, 0x06, 0x12, 0x07, 0x3A, 0x76, 0x47, 0x07, 0x0F, 0x0A, 0x11, 0x19, 0x05,
    0xE5, 15, 0x02, 0x03, 0x07, 0x06, 0x12, 0x07, 0x36, 0x5F, 0x48, 0x06, 0x10, 0x0C, 0x16, 0x14, 0x09,
    0x38, 0,                                        // idle mode off
    0x11, 0x80, 120,                                // sleep out
    0x29, 0x80, 20                                  // display on
  };

  // the vendor registers of the NV3007 are open between FFh A5h and FFh 00h, the gate timing and the gamma belong to
  // the glass: this is the table of the 2.79" 142 x 428 panel (values of Arduino_GFX). There is no software reset
  static const std::uint8_t NV3007[] = {
    0xFF, 1, 0xA5,                                  // vendor registers on
    0x9A, 1, 0x08,  0x9B, 1, 0x08,  0x9C, 1, 0xB0,  0x9D, 1, 0x16,  0x9E, 1, 0xC4,                // pump control: DDVDH / DDVDL / VGH / VGL level and clock
    0x8F, 2, 0x55, 0x04,
    0x84, 1, 0x90,  0x83, 1, 0x7B,  0x85, 1, 0x33,  // gamma supply GVDD / GVCL / GVSP
    0x60, 1, 0x00,  0x70, 1, 0x00,  0x61, 1, 0x02,  0x71, 1, 0x02,  0x62, 1, 0x04,                // gamma, 6xh positive, 7xh negative
    0x72, 1, 0x04,  0x6C, 1, 0x29,  0x7C, 1, 0x29,  0x6D, 1, 0x31,  0x7D, 1, 0x31,
    0x6E, 1, 0x0F,  0x7E, 1, 0x0F,  0x66, 1, 0x21,  0x76, 1, 0x21,  0x68, 1, 0x3A,
    0x78, 1, 0x3A,  0x63, 1, 0x07,  0x73, 1, 0x07,  0x64, 1, 0x05,  0x74, 1, 0x05,
    0x65, 1, 0x02,  0x75, 1, 0x02,  0x67, 1, 0x23,  0x77, 1, 0x23,  0x69, 1, 0x08,
    0x79, 1, 0x08,  0x6A, 1, 0x13,  0x7A, 1, 0x13,  0x6B, 1, 0x13,  0x7B, 1, 0x13,
    0x6F, 1, 0x00,  0x7F, 1, 0x00,
    0x50, 1, 0x00,  0x52, 1, 0xD6,                  // not in the datasheet
    0x53, 1, 0x08,  0x54, 1, 0x08,  0x55, 1, 0x1E,  0x56, 1, 0x1C,                                // vertical / horizontal porches
    0xA0, 3, 0x2B, 0x24, 0x00,                      // gate driver (GOA) control
    0xA1, 1, 0x87,  0xA2, 1, 0x86,  0xA5, 1, 0x00,  0xA6, 1, 0x00,  0xA7, 1, 0x00,                // gate start pulse VST
    0xA8, 1, 0x36,  0xA9, 1, 0x7E,  0xAA, 1, 0x7E,
    0xB9, 1, 0x85,  0xBA, 1, 0x84,  0xBB, 1, 0x83,  0xBC, 1, 0x82,  0xBD, 1, 0x81,                // gate clocks CLK1..8
    0xBE, 1, 0x80,  0xBF, 1, 0x01,  0xC0, 1, 0x02,  0xC1, 1, 0x00,  0xC2, 1, 0x00,
    0xC3, 1, 0x00,  0xC4, 1, 0x33,  0xC5, 1, 0x7E,  0xC6, 1, 0x7E,  0xC8, 2, 0x33, 0x33,
    0xC9, 1, 0x68,  0xCA, 1, 0x69,  0xCB, 1, 0x6A,  0xCC, 1, 0x6B,  0xCD, 2, 0x33, 0x33,
    0xCE, 1, 0x6C,  0xCF, 1, 0x6D,  0xD0, 1, 0x6E,  0xD1, 1, 0x6F,
    0xAB, 2, 0x03, 0x67,  0xAC, 2, 0x03, 0x6B,  0xAD, 2, 0x03, 0x68,  0xAE, 2, 0x03, 0x6C,        // gate frame end pulse VEND
    0xB3, 1, 0x00,  0xB4, 1, 0x00,  0xB5, 1, 0x00,  0xB6, 1, 0x32,  0xB7, 1, 0x7E,
    0xB8, 1, 0x7E,
    0xE0, 1, 0x00,  0xE1, 2, 0x03, 0x0F,  0xE2, 1, 0x04,  0xE3, 1, 0x01,  0xE4, 1, 0x0E,          // source driver
    0xE5, 1, 0x01,  0xE6, 1, 0x19,  0xE7, 1, 0x10,  0xE8, 1, 0x10,  0xEA, 1, 0x12,
    0xEB, 1, 0xD0,  0xEC, 1, 0x04,  0xED, 1, 0x07,  0xEE, 1, 0x07,  0xEF, 1, 0x09,
    0xF0, 1, 0xD0,  0xF1, 1, 0x0E,
    0xF9, 1, 0x17,                                  // state machine
    0xF2, 4, 0x2C, 0x1B, 0x0B, 0x20,  0xE9, 1, 0x29,                                              // source driver
    0x35, 1, 0x00,  0x44, 2, 0x00, 0x10,  0x46, 1, 0x10,                                          // tearing effect line on, scan line 16
    0xFF, 1, 0x00,                                  // vendor registers off
    0x11, 0x80, 120,                                // sleep out
    0x29, 0x80, 20                                  // display on
  };

  // the 1.65" / 1.68" 142 x 428 panel
  static const std::uint8_t NV3007_165[] = {
    0xFF, 1, 0xA5,                                  // vendor registers on
    0x9A, 1, 0x08,  0x9B, 1, 0x08,  0x9C, 1, 0xB0,  0x9D, 1, 0x17,  0x9E, 1, 0xC2,                // pump control: DDVDH / DDVDL / VGH / VGL level and clock
    0x8F, 2, 0x22, 0x04,
    0x84, 1, 0x90,  0x83, 1, 0x7B,  0x85, 1, 0x4F,  // gamma supply GVDD / GVCL / GVSP
    0x6E, 1, 0x0F,  0x7E, 1, 0x0F,  0x60, 1, 0x00,  0x70, 1, 0x00,  0x6D, 1, 0x39,                // gamma, 6xh positive, 7xh negative
    0x7D, 1, 0x31,  0x61, 1, 0x0A,  0x71, 1, 0x0A,  0x6C, 1, 0x35,  0x7C, 1, 0x29,
    0x62, 1, 0x0F,  0x72, 1, 0x0F,  0x68, 1, 0x4F,  0x78, 1, 0x45,  0x66, 1, 0x33,
    0x76, 1, 0x33,  0x6B, 1, 0x14,  0x7B, 1, 0x14,  0x63, 1, 0x09,  0x73, 1, 0x09,
    0x6A, 1, 0x13,  0x7A, 1, 0x16,  0x64, 1, 0x08,  0x74, 1, 0x08,  0x69, 1, 0x07,
    0x79, 1, 0x0D,  0x65, 1, 0x05,  0x75, 1, 0x05,  0x67, 1, 0x33,  0x77, 1, 0x33,
    0x6F, 1, 0x00,  0x7F, 1, 0x00,
    0x50, 1, 0x00,  0x52, 1, 0xD6,                  // not in the datasheet
    0x53, 1, 0x04,  0x54, 1, 0x04,  0x55, 1, 0x1B,  0x56, 1, 0x1B,                                // vertical / horizontal porches
    0xA0, 3, 0x2A, 0x24, 0x00,                      // gate driver (GOA) control
    0xA1, 1, 0x84,  0xA2, 1, 0x85,  0xA8, 1, 0x34,  0xA9, 1, 0x80,  0xAA, 1, 0x73,                // gate start pulse VST
    0xAB, 2, 0x03, 0x61,  0xAC, 2, 0x03, 0x65,  0xAD, 2, 0x03, 0x60,  0xAE, 2, 0x03, 0x64,        // gate frame end pulse VEND
    0xB9, 1, 0x82,  0xBA, 1, 0x83,  0xBB, 1, 0x80,  0xBC, 1, 0x81,  0xBD, 1, 0x02,                // gate clocks CLK1..8
    0xBE, 1, 0x01,  0xBF, 1, 0x04,  0xC0, 1, 0x03,  0xC4, 1, 0x33,  0xC5, 1, 0x80,
    0xC6, 1, 0x73,  0xC7, 1, 0x00,  0xC8, 2, 0x33, 0x33,  0xC9, 1, 0x5B,  0xCA, 1, 0x5A,
    0xCB, 1, 0x5D,  0xCC, 1, 0x5C,  0xCD, 2, 0x33, 0x33,  0xCE, 1, 0x5F,  0xCF, 1, 0x5E,
    0xD0, 1, 0x61,  0xD1, 1, 0x60,
    0xB0, 4, 0x3A, 0x3A, 0x00, 0x00,  0xB6, 1, 0x32,  0xB7, 1, 0x80,  0xB8, 1, 0x73,              // gate frame end pulse VEND
    0xE0, 1, 0x00,  0xE1, 2, 0x03, 0x0F,  0xE2, 1, 0x04,  0xE3, 1, 0x01,  0xE4, 1, 0x0E,          // source driver
    0xE5, 1, 0x01,  0xE6, 1, 0x19,  0xE7, 1, 0x10,  0xE8, 1, 0x10,  0xE9, 1, 0x21,
    0xEA, 1, 0x12,  0xEB, 1, 0xD0,  0xEC, 1, 0x04,  0xED, 1, 0x07,  0xEE, 1, 0x07,
    0xEF, 1, 0x09,  0xF0, 1, 0xD0,  0xF1, 1, 0x0E,
    0xF9, 1, 0x56,                                  // state machine
    0xF2, 4, 0x26, 0x1B, 0x0B, 0x20,                // source driver
    0x35, 1, 0x00,  0x44, 2, 0x00, 0x10,  0x46, 1, 0x10,                                          // tearing effect line on, scan line 16
    0xFF, 1, 0x00,                                  // vendor registers off
    0x11, 0x80, 120,                                // sleep out
    0x29, 0x80, 20                                  // display on
  };

  static const std::uint8_t GC9107[] = {
    0xFE, 0,  0xEF, 0,                              // vendor registers on, locked again by a reset only
    0xB0, 1, 0xC0,  0xB2, 1, 0x2F,  0xB3, 1, 0x03,  0xB6, 1, 0x19,  0xB7, 1, 0x01,    // access to the vendor registers
    0xAC, 1, 0xCB,                                  // complement principle of RGB565
    0xAB, 1, 0x0E,  0xB4, 1, 0x04,
    0xA8, 1, 0x19,                                  // frame rate
    0xB8, 1, 0x08,
    0xE8, 1, 0x24,  0xE9, 1, 0x48,                  // VGH, VGL
    0xEA, 1, 0x22,                                  // clock of the VGH / VGL charge pumps
    0xC6, 1, 0x30,  0xC7, 1, 0x18,
    0xF0, 14, 0x1F, 0x28, 0x04, 0x3E, 0x2A, 0x2E, 0x20, 0x00, 0x0C, 0x06, 0x00, 0x1C, 0x1F, 0x0F,     // gamma
    0xF1, 14, 0x00, 0x2D, 0x2F, 0x3C, 0x6F, 0x1C, 0x0B, 0x00, 0x00, 0x00, 0x07, 0x0D, 0x11, 0x0F,
    0x11, 0x80, 120,                                // sleep out
    0x29, 0x80, 20                                  // display on
  };

} // namespace MIPI_DCS_init


/**
 * Generic MIPI DCS display controller
 * The screen size is the LOGICAL size and must match the orientation (e.g. ILI9341: 240 x 320 for
 * orientation_0 / 180, 320 x 240 for orientation_90 / 270). orientation_0 is the datasheet default of
 * MADCTL (no MX / MY / MV), the reference drivers use MX as their rotation 0 on most modules, which is
 * orientation_180m here.
 * \param Controller Controller type, selects the init table and the defaults
 * \param Screen_Size_X Logical screen width in pixel
 * \param Screen_Size_Y Logical screen height in pixel
 * \param Orientation Hardware orientation of the display
 * \param RGB_to_BGR MADCTL BGR bit, most modules need it with RGB565 data (default: all but ST7789 and NV3007)
 * \param Invert Display inversion (21h), the ST7789, GC9A01, GC9107 and ILI9342 (IPS) modules need it
 * \param Color_18bit 18 bit pixels (3 bytes, 3Ah = 66h) instead of RGB565 (3Ah = 55h), mandatory for the ILI9488 on SPI
 * \param Offset_X Column offset of the panel in the GRAM, in the orientation the window commands see (after MADCTL),
 *                 e.g. ST7789 240 x 240: 0 / 0 for orientation_0 and orientation_90, 0 / 80 for orientation_0m and
 *                 orientation_180, 80 / 0 for orientation_270 and orientation_90m (MV puts the row offset into X);
 *                 ST7735 128 x 160 "green tab": 2 / 1, 128 x 128: 2 / 3 (TFT_eSPI colstart / rowstart, swapped for MV);
 *                 JD9853 1.47" 172 x 320: 34 / 0 (the panel is centred on the 240 GRAM columns);
 *                 GC9107 0.85" 128 x 128: 2 / 1 with the GM pins at 01b (most modules), 0 / 0 at 00b, see doc/GC9107.md;
 *                 NV3007 142 x 428: 12 / 0 for orientation_0 / 0m, 14 / 0 for orientation_180 / 180m,
 *                 0 / 14 for orientation_90 / 90m, 0 / 12 for orientation_270 / 270m
 * \param Offset_Y Row offset of the panel in the GRAM
 * \param Density Pixels per inch of the display, see drv::screen_density(). 127 is one pixel per 0.2 mm
 */
template<MIPI_DCS_controller_type Controller,
         std::uint16_t Screen_Size_X, std::uint16_t Screen_Size_Y,                 // X, Y size, must match the orientation
         drv::orientation_type Orientation = drv::orientation_0,                   // hardware orientation of the display
         bool RGB_to_BGR  = (Controller != MIPI_DCS_ST7789) &&
                            (Controller != MIPI_DCS_NV3007) && (Controller != MIPI_DCS_NV3007_165),       // MADCTL BGR bit
         bool Invert      = (Controller == MIPI_DCS_ST7789) || (Controller == MIPI_DCS_GC9A01) ||
                            (Controller == MIPI_DCS_ILI9342C) || (Controller == MIPI_DCS_ILI9342E) ||
                            (Controller == MIPI_DCS_GC9107),                      // display inversion on
         bool Color_18bit = (Controller == MIPI_DCS_ILI9488),                      // 18 bit pixels
         std::uint16_t Offset_X = 0U, std::uint16_t Offset_Y = 0U,                 // panel offset in the GRAM
         std::uint16_t Density = 127U                                              // pixels per inch of the panel, 127: one layout unit (0.2 mm) is one pixel
>
class MIPI_DCS final : public drv
{
  // MIPI DCS commands
  static const std::uint8_t CMD_NOP                 = 0x00U;
  static const std::uint8_t CMD_SWRESET             = 0x01U;    // software reset
  static const std::uint8_t CMD_SLPIN               = 0x10U;    // sleep in
  static const std::uint8_t CMD_SLPOUT              = 0x11U;    // sleep out
  static const std::uint8_t CMD_NORON               = 0x13U;    // normal display mode
  static const std::uint8_t CMD_INVOFF              = 0x20U;    // display inversion off
  static const std::uint8_t CMD_INVON               = 0x21U;    // display inversion on
  static const std::uint8_t CMD_DISPOFF             = 0x28U;    // display off
  static const std::uint8_t CMD_DISPON              = 0x29U;    // display on
  static const std::uint8_t CMD_CASET               = 0x2AU;    // column address set
  static const std::uint8_t CMD_RASET               = 0x2BU;    // row address set
  static const std::uint8_t CMD_RAMWR               = 0x2CU;    // memory write
  static const std::uint8_t CMD_RAMRD               = 0x2EU;    // memory read
  static const std::uint8_t CMD_VSCRDEF             = 0x33U;    // vertical scrolling definition
  static const std::uint8_t CMD_MADCTL              = 0x36U;    // memory access control
  static const std::uint8_t CMD_VSCRSADD            = 0x37U;    // vertical scrolling start address
  static const std::uint8_t CMD_COLMOD              = 0x3AU;    // pixel format
  static const std::uint8_t CMD_WRDISBV             = 0x51U;    // write display brightness
  static const std::uint8_t CMD_WRCTRLD             = 0x53U;    // write control display (brightness control on)

  // MADCTL bits
  static const std::uint8_t MADCTL_MY               = 0x80U;    // row address order
  static const std::uint8_t MADCTL_MX               = 0x40U;    // column address order
  static const std::uint8_t MADCTL_MV               = 0x20U;    // row / column exchange
  static const std::uint8_t MADCTL_ML               = 0x10U;    // vertical refresh order
  static const std::uint8_t MADCTL_BGR              = 0x08U;    // BGR color order
  static const std::uint8_t MADCTL_MH               = 0x04U;    // horizontal refresh order

  // orientation: MV exchanges the axes, MX / MY mirror the panel. orientation_0 = datasheet default, 90 = MX | MV,
  // 180 = MX | MY, 270 = MY | MV (the rotation sequence of the reference drivers), the 'm' orientations toggle MY
  static const std::uint8_t MADCTL = (RGB_to_BGR ? MADCTL_BGR : 0U) |
                                     ((Orientation == orientation_0)    ? 0U :
                                      (Orientation == orientation_0m)   ? MADCTL_MY :
                                      (Orientation == orientation_180)  ? (MADCTL_MX | MADCTL_MY) :
                                      (Orientation == orientation_180m) ? MADCTL_MX :
                                      (Orientation == orientation_90)   ? (MADCTL_MX | MADCTL_MV) :
                                      (Orientation == orientation_90m)  ? (MADCTL_MX | MADCTL_MY | MADCTL_MV) :
                                      (Orientation == orientation_270)  ? (MADCTL_MY | MADCTL_MV) :
                                                                          MADCTL_MV);

  // pixels per io::write() in a data stream: the data of a window is sent in blocks of this size, so a larger
  // block means fewer io jobs per line (512 bytes with RGB565 pixels, 768 bytes with 18 bit pixels)
  static const std::size_t STREAM_PIXELS = 256U;
  static const std::size_t PIXEL_BYTES   = Color_18bit ? 3U : 2U;

  // a palette up to this size is converted at once by blit_palette(), two bytes per color on the stack
  static const std::size_t PALETTE_COLORS = 64U;

  // the ST7735 / ST7789 read the GRAM in the 18 bit pixel format only, an RGB565 head switches 3Ah for the read
  static const bool READ_COLMOD_18BIT = !Color_18bit && ((Controller == MIPI_DCS_ST7735) || (Controller == MIPI_DCS_ST7789));
  static const bool IS_NV3007 = (Controller == MIPI_DCS_NV3007) || (Controller == MIPI_DCS_NV3007_165);

  static const bool IS_GC9107 = (Controller == MIPI_DCS_GC9107);

  // the NV3007 spoils pixels if a command comes before the address window is filled: every window has the size of its data
  static const bool EXACT_WINDOW = IS_NV3007;

  // pixel format (3Ah), the NV3007 and GC9107 define the lower three bits only
  static const std::uint8_t COLMOD = (Color_18bit ? 0x66U : 0x55U) & ((IS_NV3007 || IS_GC9107) ? 0x07U : 0xFFU);

  // the ST7735, JD9853, NV3007 and GC9107 have no brightness commands (51h / 53h), 53h is a timing register of the NV3007
  static const bool HAS_BRIGHTNESS = (Controller != MIPI_DCS_ST7735) && (Controller != MIPI_DCS_JD9853) && !IS_NV3007 && !IS_GC9107;

  // screen offset (33h / 37h): it moves the lines of the GRAM, these are the logical columns if MV exchanges the axes. The
  // panel can be smaller than the GRAM, the lines beside it are the fixed areas. The ST7735 has no scrolling
  static const std::uint16_t GRAM_LINES = (Controller == MIPI_DCS_ST7735) ? 0U :
                                          (Controller == MIPI_DCS_GC9A01) ? 240U :
                                          (Controller == MIPI_DCS_GC9107) ? 160U :
                                          ((Controller == MIPI_DCS_ILI9342C) || (Controller == MIPI_DCS_ILI9342E)) ? 240U :
                                          ((Controller == MIPI_DCS_ILI9488)  || (Controller == MIPI_DCS_ST7796))   ? 480U :
                                          IS_NV3007 ? 428U : 320U;
  static const bool          LINES_X      = (MADCTL & MADCTL_MV) != 0U;                     // the lines are the logical columns
  static const bool          LINES_MIRROR = (MADCTL & MADCTL_MY) != 0U;                     // logical 0 is the last line
  static const std::uint16_t PANEL_LINES  = LINES_X ? Screen_Size_X : Screen_Size_Y;
  // the scrolling area of the GC9107 is the panel, 128 or 160 lines (GM pins), wherever it starts in the address range
  static const std::uint16_t PANEL_START  = IS_GC9107 ? 0U : (LINES_X ? Offset_X : Offset_Y);
  static const bool          HAS_OFFSET   = IS_GC9107 ? ((PANEL_LINES == 128U) || (PANEL_LINES == 160U)) : (PANEL_LINES + PANEL_START <= GRAM_LINES);
  static const std::uint16_t FIXED_BOTTOM = (!HAS_OFFSET || IS_GC9107) ? 0U : (LINES_MIRROR ? PANEL_START : static_cast<std::uint16_t>(GRAM_LINES - PANEL_START - PANEL_LINES));
  static const std::uint16_t FIXED_TOP    = (!HAS_OFFSET || IS_GC9107) ? 0U : static_cast<std::uint16_t>(GRAM_LINES - PANEL_LINES - FIXED_BOTTOM);

  // vars
  const io::handle_type device_handle_;
  std::uint8_t          stream_[STREAM_PIXELS * PIXEL_BYTES];   // data stream buffer
  std::size_t           stream_idx_;
  struct tag_window_type {
    std::int16_t x0, x1, y0, y1;                      // logical address window, inclusive
  } win_;
  vertex_type           pos_;                         // logical position the controller writes next, x < 0 if unknown
  bool                  scroll_area_;                 // the scrolling area (33h) is set since the last init()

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
  MIPI_DCS(io::handle_type device_handle)
    : drv(Screen_Size_X, Screen_Size_Y,
          Screen_Size_X, Screen_Size_Y,         // no viewport support (screen = viewport)
          0, 0,                                 // no viewport support
          Orientation,
          Density)
    , device_handle_(device_handle)
    , stream_idx_(0U)
    , win_({ 0, 0, 0, 0 })
    , pos_({ -1, -1 })
    , scroll_area_(false)
  { }


  /**
   * dtor
   * Shutdown the driver
   */
  ~MIPI_DCS()
  {
    shutdown();
  }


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
        const std::uint8_t ms = table[i++];
        io::delay(ms == 0xFFU ? 500U : ms);
      }
    }

    // orientation, color order and pixel format
    const std::uint8_t madctl = MADCTL;
    write_cmd(CMD_MADCTL, &madctl, 1U);
    const std::uint8_t colmod = COLMOD;
    write_cmd(CMD_COLMOD, &colmod, 1U);
    write_cmd(Invert ? CMD_INVON : CMD_INVOFF, nullptr, 0U);
    pos_ = { -1, -1 };
    scroll_area_ = false;

    cls();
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
    return (const char*)VIC_HEAD_MIPI_DCS_VERSION;
  }


  inline virtual bool is_graphic() const
  {
    return true;
  }


  ///////////////////////////////////////////////////////////////////////////////
  // C O M M O N  F U N C T I O N S
  //

protected:

  /**
   * Clear screen: one stream over the whole screen
   * \param bg_color Background color
   */
  virtual void cls(color::value_type bg_color = color::none)
  {
    set_window(0, static_cast<std::int16_t>(Screen_Size_X - 1U), 0, static_cast<std::int16_t>(Screen_Size_Y - 1U));
    stream_solid(bg_color, static_cast<std::uint32_t>(Screen_Size_X) * Screen_Size_Y);
    pos_ = { -1, -1 };    // the pointer wrapped to the window start, don't rely on it
  }


  // unused - data is written directly to the display
  virtual void present()
  { }


  ///////////////////////////////////////////////////////////////////////////////
  // G R A P H I C   F U N C T I O N S
  //

  virtual void pixel_set(vertex_type vertex, color::value_type color)
  {
    // check limits
    if (!screen_is_inside(vertex)) {
      return;
    }

    set_run(vertex, vertex.x);
    stream_begin();
    stream_pixel(color);
    stream_end();
    advance(1U);
  }


  virtual color::value_type pixel_get(vertex_type vertex)
  {
    // check limits, the GC9107 has no memory read command, the NV3007 returns only 0
    if (IS_GC9107 || IS_NV3007 || !screen_is_inside(vertex)) {
      return color::none;
    }

    // set the window to the pixel and read it (the io layer handles the dummy byte of the controller),
    // the ST7735 / ST7789 need the 18 bit pixel format (3Ah = 66h) for a GRAM read
    set_window(vertex.x, vertex.x, vertex.y, vertex.y);
    if (READ_COLMOD_18BIT) {
      const std::uint8_t colmod = 0x66U;
      write_cmd(CMD_COLMOD, &colmod, 1U);
    }
    write_cmd(CMD_RAMRD, nullptr, 0U);
    pos_ = { -1, -1 };
    std::uint8_t data[3] = { 0U, 0U, 0U };
    std::size_t  length  = 3U;
    const bool   read_ok = io::read(device_handle_, 1U, data, length, 0U) && (length == 3U);
    if (READ_COLMOD_18BIT) {
      const std::uint8_t colmod = 0x55U;
      write_cmd(CMD_COLMOD, &colmod, 1U);
    }
    if (!read_ok) {
      // reading is not supported by the interface, the pixel is unknown
      return color::none;
    }
    // the GRAM read returns 18 bit pixels, 6 bits per byte left aligned
    return color::argb(static_cast<std::uint8_t>(data[0] & 0xFCU), static_cast<std::uint8_t>(data[1] & 0xFCU), static_cast<std::uint8_t>(data[2] & 0xFCU));
  }


  ///////////////////////////////////////////////////////////////////////////////
  // overwritten drv functions for faster rendering
  //

  /**
   * Draw a horizontal line: one address setup and a pixel stream
   */
  virtual void line_horz(vertex_type v0, vertex_type v1, color::value_type color)
  {
    // clip to the screen
    util::min_max_swap(v0.x, v1.x);
    if ((v0.y < 0) || (v0.y >= static_cast<std::int16_t>(Screen_Size_Y)) || (v1.x < 0) || (v0.x >= static_cast<std::int16_t>(Screen_Size_X))) {
      return;
    }
    if (v0.x < 0) {
      v0.x = 0;
    }
    if (v1.x >= static_cast<std::int16_t>(Screen_Size_X)) {
      v1.x = static_cast<std::int16_t>(Screen_Size_X - 1U);
    }

    set_run(v0, v1.x);
    stream_begin();
    for (std::int_fast16_t x = v0.x; x <= v1.x; ++x) {
      stream_pixel(color);
    }
    stream_end();
    advance(static_cast<std::size_t>(v1.x - v0.x + 1));
  }


  /**
   * Draw a vertical line: a one column wide window wraps along the line
   */
  virtual void line_vert(vertex_type v0, vertex_type v1, color::value_type color)
  {
    // clip to the screen
    util::min_max_swap(v0.y, v1.y);
    if ((v0.x < 0) || (v0.x >= static_cast<std::int16_t>(Screen_Size_X)) || (v1.y < 0) || (v0.y >= static_cast<std::int16_t>(Screen_Size_Y))) {
      return;
    }
    if (v0.y < 0) {
      v0.y = 0;
    }
    if (v1.y >= static_cast<std::int16_t>(Screen_Size_Y)) {
      v1.y = static_cast<std::int16_t>(Screen_Size_Y - 1U);
    }

    set_window(v0.x, v0.x, v0.y, EXACT_WINDOW ? v1.y : static_cast<std::int16_t>(Screen_Size_Y - 1U));
    stream_begin();
    for (std::int_fast16_t y = v0.y; y <= v1.y; ++y) {
      stream_pixel(color);
    }
    stream_end();
    advance(static_cast<std::size_t>(v1.y - v0.y + 1));
  }


  /**
   * Draw a box (filled rectangle): window and pixel stream
   * \param rect Box bounding, left/top is inside, right/bottom is outside the box
   */
  virtual void box(const rect_type& rect, color::value_type color)
  {
    rect_type r = rect;
    if (!clip(r)) {
      return;
    }
    set_window(r.left, static_cast<std::int16_t>(r.right - 1), r.top, static_cast<std::int16_t>(r.bottom - 1));
    stream_solid(color, static_cast<std::uint32_t>(r.width()) * static_cast<std::uint32_t>(r.height()));
    advance(static_cast<std::size_t>(r.width()) * static_cast<std::size_t>(r.height()));
  }


  /**
   * Write a block of pixels: the address window is set to the (clipped) block and the pixels are streamed
   */
  virtual void blit(const rect_type& rect, const color::value_type* pixels, std::size_t stride)
  {
    rect_type r = rect;
    std::size_t skip_x = 0U, skip_y = 0U;
    if (r.left < 0) { skip_x = static_cast<std::size_t>(-r.left); r.left = 0; }
    if (r.top  < 0) { skip_y = static_cast<std::size_t>(-r.top);  r.top  = 0; }
    if (!clip(r)) {
      return;
    }
    set_window(r.left, static_cast<std::int16_t>(r.right - 1), r.top, static_cast<std::int16_t>(r.bottom - 1));
    const color::value_type* row = pixels + skip_y * stride + skip_x;
    stream_begin();
    for (std::int16_t y = r.top; y < r.bottom; ++y, row += stride) {
      stream_row(row, static_cast<std::size_t>(r.width()));
    }
    stream_end();
    advance(static_cast<std::size_t>(r.width()) * static_cast<std::size_t>(r.height()));
  }


  /**
   * Write a block of pixels which are numbers of colors: one address window and a pixel stream
   */
  virtual void blit_palette(const rect_type& rect, const std::uint8_t* pixels, std::size_t stride, const color::value_type* palette, std::size_t colors)
  {
    rect_type r = rect;
    std::size_t skip_x = 0U, skip_y = 0U;
    if (r.left < 0) { skip_x = static_cast<std::size_t>(-r.left); r.left = 0; }
    if (r.top  < 0) { skip_y = static_cast<std::size_t>(-r.top);  r.top  = 0; }
    if (!clip(r)) {
      return;
    }
    // the colors in the format of the display, so a pixel is only looked up
    std::uint16_t table[PALETTE_COLORS];
    const bool    ready = !Color_18bit && (colors <= PALETTE_COLORS);
    for (std::size_t i = 0U; ready && (i < colors); ++i) {
      table[i] = color::color_to_RGB565(palette[i]);
    }
    set_window(r.left, static_cast<std::int16_t>(r.right - 1), r.top, static_cast<std::int16_t>(r.bottom - 1));
    const std::uint8_t* row = pixels + skip_y * stride + skip_x;
    stream_begin();
    for (std::int16_t y = r.top; y < r.bottom; ++y, row += stride) {
      const std::uint8_t* p = row;
      for (std::int16_t x = r.left; x < r.right; ) {
        if (!ready) {
          stream_pixel(palette[*p++]);
          ++x;
          continue;
        }
        const std::size_t left = static_cast<std::size_t>(r.right - x);
        const std::size_t room = (STREAM_PIXELS * PIXEL_BYTES - stream_idx_) / PIXEL_BYTES;
        const std::size_t n    = (left < room) ? left : room;
        std::uint8_t*     d    = &stream_[stream_idx_];
        for (const std::uint8_t* const end = p + n; p != end; d += 2) {
          const std::uint16_t pixel = table[*p++];
          d[0] = static_cast<std::uint8_t>(pixel >> 8U);
          d[1] = static_cast<std::uint8_t>(pixel);
        }
        x = static_cast<std::int16_t>(x + static_cast<std::int16_t>(n));
        stream_idx_ += n * PIXEL_BYTES;
        if (n == room) {
          stream_end();
        }
      }
    }
    stream_end();
    advance(static_cast<std::size_t>(r.width()) * static_cast<std::size_t>(r.height()));
  }


  /**
   * Write a block of RGB565 pixels as it is stored (the flush of an RGB565 framebuffer): one address window, the
   * pixels are streamed with their bytes in the order of the display, without a conversion
   * \return false for any other format and for a head with 18 bit pixels
   */
  virtual bool blit_raw(const rect_type& rect, const std::uint8_t* data, std::size_t stride, color::format_type format)
  {
    if (Color_18bit || (format != color::format_RGB565)) {
      return false;
    }
    rect_type r = rect;
    std::size_t skip_x = 0U, skip_y = 0U;
    if (r.left < 0) { skip_x = static_cast<std::size_t>(-r.left); r.left = 0; }
    if (r.top  < 0) { skip_y = static_cast<std::size_t>(-r.top);  r.top  = 0; }
    if (!clip(r)) {
      return true;    // nothing of the block is on the screen
    }
    set_window(r.left, static_cast<std::int16_t>(r.right - 1), r.top, static_cast<std::int16_t>(r.bottom - 1));
    const std::uint8_t* row = data + skip_y * stride + skip_x * 2U;
    stream_begin();
    for (std::int16_t y = r.top; y < r.bottom; ++y, row += stride) {
      const std::uint8_t* p = row;
      for (std::int16_t x = r.left; x < r.right; ++x, p += 2) {
        // the block has the low byte first, the display takes the high byte first
        stream_[stream_idx_++] = p[1];
        stream_[stream_idx_++] = p[0];
        if (stream_idx_ >= STREAM_PIXELS * PIXEL_BYTES) {
          stream_end();
        }
      }
    }
    stream_end();
    advance(static_cast<std::size_t>(r.width()) * static_cast<std::size_t>(r.height()));
    return true;
  }


  ///////////////////////////////////////////////////////////////////////////////
  // D I S P L A Y   C O N T R O L
  //

public:

  /**
   * Enable/disable the display (28h / 29h), the GRAM is retained
   */
  virtual void display_enable(bool enable = true)
  {
    write_cmd(enable ? CMD_DISPON : CMD_DISPOFF, nullptr, 0U);
  }


  /**
   * Set the display brightness (51h / 53h), only effective on modules with the backlight connected to the controller,
   * the ST7735, JD9853, NV3007 and GC9107 have no brightness commands. The level is lost in sleep in (shutdown()).
   * \param level 0: dark; 255: maximum
   */
  virtual void display_brightness(std::uint8_t level)
  {
    if (HAS_BRIGHTNESS) {
      const std::uint8_t ctrl = 0x24U;    // brightness control block on, display dimming off
      write_cmd(CMD_WRCTRLD, &ctrl, 1U);
      write_cmd(CMD_WRDISBV, &level, 1U);
    }
  }


  /**
   * Display inversion (20h / 21h) relative to the Invert default of the panel
   */
  void display_inverse(bool inverse)
  {
    write_cmd((inverse != Invert) ? CMD_INVON : CMD_INVOFF, nullptr, 0U);
  }


  /**
   * Set the screen offset (vertical scrolling 33h / 37h), along the lines of the GRAM: that is left / right in the landscape
   * orientations of the portrait panels, up / down in portrait. On the landscape GRAM of the ILI9342 it is the other way round
   * The datasheets of the GC9107, ILI9488, ST7789 and ST7796 recommend no landscape orientation (MV) for writes while scrolling
   * \param position Memory position shown at the left / top edge, only the direction of the GRAM lines is possible
   * \return False for the other direction and for the ST7735, which has no scrolling
   */
  virtual bool set_offset(vertex_type position)
  {
    std::uint16_t line = 0U;
    if (!HAS_OFFSET || !offset_line(position, LINES_X, LINES_MIRROR, line)) {
      return false;
    }
    if (!scroll_area_) {
      // top fixed area, scrolling area and bottom fixed area, the sum has to be the number of GRAM lines (the GC9A01 has no
      // parameter for the bottom area)
      const std::uint8_t area[6] = { static_cast<std::uint8_t>(FIXED_TOP    >> 8U), static_cast<std::uint8_t>(FIXED_TOP    & 0xFFU),
                                     static_cast<std::uint8_t>(PANEL_LINES  >> 8U), static_cast<std::uint8_t>(PANEL_LINES  & 0xFFU),
                                     static_cast<std::uint8_t>(FIXED_BOTTOM >> 8U), static_cast<std::uint8_t>(FIXED_BOTTOM & 0xFFU) };
      write_cmd(CMD_VSCRDEF, area, (Controller == MIPI_DCS_GC9A01) ? 4U : 6U);
      scroll_area_ = true;
    }
    line = static_cast<std::uint16_t>(line + FIXED_TOP);
    const std::uint8_t start[2] = { static_cast<std::uint8_t>(line >> 8U), static_cast<std::uint8_t>(line & 0xFFU) };
    write_cmd(CMD_VSCRSADD, start, 2U);
    return true;
  }


  ///////////////////////////////////////////////////////////////////////////////

private:

  /**
   * Select the vendor init table of the controller
   */
  static const std::uint8_t* init_table(std::size_t& length)
  {
    switch (Controller) {
      case MIPI_DCS_ILI9341 : length = sizeof(MIPI_DCS_init::ILI9341); return MIPI_DCS_init::ILI9341;
      case MIPI_DCS_ILI9488 : length = sizeof(MIPI_DCS_init::ILI9488); return MIPI_DCS_init::ILI9488;
      case MIPI_DCS_ST7735  : length = sizeof(MIPI_DCS_init::ST7735);  return MIPI_DCS_init::ST7735;
      case MIPI_DCS_ST7789  : length = sizeof(MIPI_DCS_init::ST7789);  return MIPI_DCS_init::ST7789;
      case MIPI_DCS_ST7796  : length = sizeof(MIPI_DCS_init::ST7796);  return MIPI_DCS_init::ST7796;
      case MIPI_DCS_JD9853  : length = sizeof(MIPI_DCS_init::JD9853);  return MIPI_DCS_init::JD9853;
      case MIPI_DCS_ILI9342C : length = sizeof(MIPI_DCS_init::ILI9342C); return MIPI_DCS_init::ILI9342C;
      case MIPI_DCS_ILI9342E : length = sizeof(MIPI_DCS_init::ILI9342E); return MIPI_DCS_init::ILI9342E;
      case MIPI_DCS_NV3007   : length = sizeof(MIPI_DCS_init::NV3007);   return MIPI_DCS_init::NV3007;
      case MIPI_DCS_NV3007_165 : length = sizeof(MIPI_DCS_init::NV3007_165); return MIPI_DCS_init::NV3007_165;
      case MIPI_DCS_GC9107  : length = sizeof(MIPI_DCS_init::GC9107);  return MIPI_DCS_init::GC9107;
      case MIPI_DCS_GC9A01  :
      default               : length = sizeof(MIPI_DCS_init::GC9A01);  return MIPI_DCS_init::GC9A01;
    }
  }


  /**
   * Clip a rect to the screen
   */
  static inline bool clip(rect_type& r)
  {
    if (r.left < 0) { r.left = 0; }
    if (r.top  < 0) { r.top  = 0; }
    if (r.right  > static_cast<std::int16_t>(Screen_Size_X)) { r.right  = static_cast<std::int16_t>(Screen_Size_X); }
    if (r.bottom > static_cast<std::int16_t>(Screen_Size_Y)) { r.bottom = static_cast<std::int16_t>(Screen_Size_Y); }
    return (r.left < r.right) && (r.top < r.bottom);
  }


  /**
   * Set the address window (logical coordinates, inclusive) and start the memory write
   * With MV set the controller exchanges the axes itself, so the window is always given in logical coordinates
   */
  void set_window(std::int16_t x0, std::int16_t x1, std::int16_t y0, std::int16_t y1)
  {
    const std::uint16_t c0 = static_cast<std::uint16_t>(x0 + Offset_X);
    const std::uint16_t c1 = static_cast<std::uint16_t>(x1 + Offset_X);
    const std::uint16_t r0 = static_cast<std::uint16_t>(y0 + Offset_Y);
    const std::uint16_t r1 = static_cast<std::uint16_t>(y1 + Offset_Y);
    const std::uint8_t caset[4] = { static_cast<std::uint8_t>(c0 >> 8U), static_cast<std::uint8_t>(c0), static_cast<std::uint8_t>(c1 >> 8U), static_cast<std::uint8_t>(c1) };
    const std::uint8_t raset[4] = { static_cast<std::uint8_t>(r0 >> 8U), static_cast<std::uint8_t>(r0), static_cast<std::uint8_t>(r1 >> 8U), static_cast<std::uint8_t>(r1) };
    write_cmd(CMD_CASET, caset, 4U);
    write_cmd(CMD_RASET, raset, 4U);
    write_cmd(CMD_RAMWR, nullptr, 0U);
    win_ = { x0, x1, y0, y1 };
    pos_ = { x0, y0 };
  }


  /**
   * Set the address pointer for a run of pixels along x
   * The window is open to the end of the screen, so a run which starts where the last one ended needs no new window
   * \param v First pixel of the run
   * \param x1 Last column of the run
   */
  inline void set_run(vertex_type v, std::int16_t x1)
  {
    if (EXACT_WINDOW) {
      set_window(v.x, x1, v.y, v.y);
    }
    else if ((pos_ != v) || (win_.x1 < x1)) {
      set_window(v.x, static_cast<std::int16_t>(Screen_Size_X - 1U), v.y, static_cast<std::int16_t>(Screen_Size_Y - 1U));
    }
  }


  /**
   * Advance the tracked address pointer like the controller does after n written pixels
   */
  inline void advance(std::size_t n)
  {
    if (pos_.x < 0) {
      return;
    }
    const std::int32_t w = static_cast<std::int32_t>(win_.x1 - win_.x0 + 1);
    const std::int32_t h = static_cast<std::int32_t>(win_.y1 - win_.y0 + 1);
    const std::int32_t x = static_cast<std::int32_t>(pos_.x - win_.x0) + static_cast<std::int32_t>(n);
    pos_.x = static_cast<std::int16_t>(win_.x0 + (x % w));
    pos_.y = static_cast<std::int16_t>(win_.y0 + ((static_cast<std::int32_t>(pos_.y - win_.y0) + (x / w)) % h));
  }


  /**
   * Send a command with its parameters: command byte with io option 0, parameters with option 1
   * Every command ends a memory write, so the controller has no write position any more
   */
  inline void write_cmd(std::uint8_t cmd, const std::uint8_t* args, std::size_t length)
  {
    pos_ = { -1, -1 };
    io::write(device_handle_, 0U, &cmd, 1U, nullptr, 0U);
    if (length != 0U) {
      io::write(device_handle_, 1U, args, length, nullptr, 0U);
    }
  }


  /**
   * Pixel data stream, io option 1, sent in blocks of STREAM_PIXELS
   */
  inline void stream_begin()
  {
    stream_idx_ = 0U;
  }

  inline void stream_pixel(color::value_type color)
  {
    if (Color_18bit) {
      // 18 bit: three bytes, 6 bits left aligned
      stream_[stream_idx_++] = static_cast<std::uint8_t>(color::get_red(color)   & 0xFCU);
      stream_[stream_idx_++] = static_cast<std::uint8_t>(color::get_green(color) & 0xFCU);
      stream_[stream_idx_++] = static_cast<std::uint8_t>(color::get_blue(color)  & 0xFCU);
    }
    else {
      const std::uint16_t pixel = color::color_to_RGB565(color);
      stream_[stream_idx_++] = static_cast<std::uint8_t>(pixel >> 8U);
      stream_[stream_idx_++] = static_cast<std::uint8_t>(pixel);
    }
    if (stream_idx_ >= STREAM_PIXELS * PIXEL_BYTES) {
      stream_end();
    }
  }

  // pixels in a row, without a call per pixel in a build for size
  void stream_row(const color::value_type* pixels, std::size_t count)
  {
    while (count != 0U) {
      const std::size_t room = (STREAM_PIXELS * PIXEL_BYTES - stream_idx_) / PIXEL_BYTES;
      const std::size_t n    = (count < room) ? count : room;
      std::uint8_t*     d    = &stream_[stream_idx_];
      for (std::size_t i = n; i != 0U; --i) {
        const color::value_type color = *pixels++;
        if (Color_18bit) {
          *d++ = static_cast<std::uint8_t>(color::get_red(color)   & 0xFCU);
          *d++ = static_cast<std::uint8_t>(color::get_green(color) & 0xFCU);
          *d++ = static_cast<std::uint8_t>(color::get_blue(color)  & 0xFCU);
        }
        else {
          const std::uint16_t pixel = color::color_to_RGB565(color);
          *d++ = static_cast<std::uint8_t>(pixel >> 8U);
          *d++ = static_cast<std::uint8_t>(pixel);
        }
      }
      count       -= n;
      stream_idx_ += n * PIXEL_BYTES;
      if (n == room) {
        stream_end();
      }
    }
  }

  // Encode the first block once. stream_end() leaves its bytes in stream_.
  void stream_solid(color::value_type color, std::uint32_t count)
  {
    stream_begin();
    for (std::size_t i = 0U; (i < STREAM_PIXELS) && (count != 0U); ++i, --count) {
      stream_pixel(color);
    }
    stream_end();
    while (count != 0U) {
      const std::size_t n = count < STREAM_PIXELS ? static_cast<std::size_t>(count) : STREAM_PIXELS;
      stream_idx_ = n * PIXEL_BYTES;
      stream_end();
      count -= static_cast<std::uint32_t>(n);
    }
  }

  inline void stream_end()
  {
    if (stream_idx_ != 0U) {
      io::write(device_handle_, 1U, stream_, stream_idx_, nullptr, 0U);
      stream_idx_ = 0U;
    }
  }

};

} // namespace head
} // namespace vic

#endif  // _VIC_HEAD_MIPI_DCS_H_
