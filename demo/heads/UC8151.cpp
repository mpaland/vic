///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2014-2026, PALANDesign Hannover, Germany
// \license The MIT License (MIT), see io_trace.cpp
// \brief UC8151 e-paper demo, 2.9" 128 x 296 black / white module in landscape
// io layer: option 0 = command, 1 = data (D/C line), io::read() option 2 = BUSY_N pin
// inverted in bit 0. SPI mode 0, max. 10 MHz (UC8253: 5 MHz).
///////////////////////////////////////////////////////////////////////////////

#include "head/UC8151.h"
#include "scene.h"


// other common modules:
//   head::UC8151<head::UC8151_UC8151, 212, 104, drv::orientation_90, true>   epd_2_13;   // 2.13" black / white / red
//   head::UC8151<head::UC8151_UC8176, 400, 300>                              epd_4_2;    // 4.2", also UC8276 and IL0398
//   head::UC8151<head::UC8151_UC8179, 648, 480>                              epd_5_83;   // 5.83", also GD7965
//   head::UC8151<head::UC8151_UC8179, 800, 480>                              epd_7_5;    // 7.5"
//   head::UC8151<head::UC8151_UC8253, 240, 416>                              epd_3_7;    // 3.7"
static vic::head::UC8151<vic::head::UC8151_UC8151, 296, 128, vic::drv::orientation_90> epd(reinterpret_cast<vic::io::handle_type>(0));


int main()
{
  demo_banner(epd, "UC8151 2.9\" e-paper, landscape");
  epd.init();

  // black frame and text on white paper, one refresh at the end
  vic::dc d(epd);
  d.present_lock();
  d.cls();                                  // white paper
  d.set_color(vic::color::white);           // black on the paper
  d.rectangle({ 0, 0, 296, 128 });
  d.disc({ 60, 64 }, 40U);
  vic::tc t(d);
  vic::font::LCD_6x8 lcd_6x8;
  t.set_font(lcd_6x8);
  t.set_pos({ 140, 60 });
  t.out(reinterpret_cast<const std::uint8_t*>("vic e-paper"));
  d.present_lock(false);                    // upload and refresh

  epd.shutdown();                           // deep sleep
  return 0;
}
