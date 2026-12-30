///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2014-2026, PALANDesign Hannover, Germany
// \license The MIT License (MIT), see io_trace.cpp
// \brief SSD1327 gray scale OLED demo, 1.5" 128 x 128 module
// io layer: option 0 = command and parameters, 1 = data (D/C# line), 4 wire SPI, 10 MHz.
// The reference libraries show these modules upright with orientation_180. For I2C use
// head::SSD1327_I2C: every io::write() is one I2C transfer to address 3Ch or 3Dh, the
// control byte is the first byte of the block.
///////////////////////////////////////////////////////////////////////////////

#include "head/SSD1327.h"
#include "scene.h"


static vic::head::SSD1327<128, 128, vic::drv::orientation_180> oled(reinterpret_cast<vic::io::handle_type>(0));


int main()
{
  demo_banner(oled, "SSD1327 1.5\" SPI, 16 gray levels");
  oled.init();
  demo_scene(oled);
  // gray ramp along the bottom line, only the changed rows are sent
  vic::dc d(oled);
  d.present_lock();
  for (std::int16_t x = 0; x < 128; ++x) {
    const std::uint8_t gs = static_cast<std::uint8_t>(2 * x);
    d.plot({ x, 126 }, vic::color::argb(gs, gs, gs));
  }
  d.present_lock(false);
  return 0;
}
