///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2014-2026, PALANDesign Hannover, Germany
//
// \license The MIT License (MIT), see io_trace.cpp
//
// \brief EPD_1IN69E e-paper demo, 1.69" 400 x 400 six color panel
// io layer: see the header comment of the head. init() reads the voltages of the panel, the trace layer
// answers zeros: ready() is false and the panel is not refreshed. On hardware the scene is one refresh
// (about 18 s).
//
///////////////////////////////////////////////////////////////////////////////

#include <cstdio>

#include "head/EPD_1IN69E.h"
#include "scene.h"


static vic::head::EPD_1IN69E<> epd(reinterpret_cast<vic::io::handle_type>(0));


int main()
{
  demo_banner(epd, "EPD_1IN69E six color e-paper");
  epd.init();
  if (!epd.ready()) {
    std::printf("no panel: nothing is sent\n");
  }

  // the six colors, a dithered area and text on white paper, one refresh at the end
  const vic::color::value_type colors[6] = { vic::color::black, vic::color::white, vic::color::yellow,
                                             vic::color::red,   vic::color::blue,  vic::color::green };
  vic::dc d(epd);
  d.present_lock();
  d.cls();                                  // white paper
  for (std::int16_t i = 0; i < 6; ++i) {
    d.set_color(colors[i]);
    d.box({ static_cast<std::int16_t>(i * 66 + 2), 40, static_cast<std::int16_t>(i * 66 + 68), 160 });
  }
  epd.set_dither(true);
  d.set_color(vic::color::argb(0xFFU, 0x8CU, 0x00U));
  d.disc({ 200, 260 }, 60U);
  epd.set_dither(false);
  d.set_color(vic::color::white);           // black on the paper
  vic::tc t(d);
  vic::font::LCD_6x8 lcd_6x8;
  t.set_font(lcd_6x8);
  t.set_pos({ 131, 350 });
  t.out(reinterpret_cast<const std::uint8_t*>("vic six color e-paper"));
  d.present_lock(false);                    // upload and refresh

  epd.shutdown();                           // deep sleep
  return 0;
}
