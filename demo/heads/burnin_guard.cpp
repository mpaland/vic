///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2014-2026, PALANDesign Hannover, Germany
//
// \license The MIT License (MIT), see io_trace.cpp
//
// \brief Burn-in protection head demo: an SSD1306 OLED with a border of 2 pixels
// The trace shows what the guard sends: the display start line for a vertical shift, the moved framebuffer for a horizontal
// one, the contrast for the dimmed stage and display off / on. This head sends its framebuffer with every present(), so
// also after a vertical shift.
//
///////////////////////////////////////////////////////////////////////////////

#include "head/SSD1306.h"
#include "head/burnin_guard.h"
#include "scene.h"


typedef vic::head::burnin_guard<128, 64, 2, 2> guard_type;

static vic::head::SSD1306<128, 64, vic::drv::orientation_180> oled(reinterpret_cast<vic::io::handle_type>(0));


int main()
{
  guard_type::config_type cfg;
  cfg.shift_interval = 1U;                  // very fast for the demo, the default is 60
  cfg.dim_after      = 4U;
  cfg.off_after      = 5U;
  guard_type guard(oled, cfg);

  demo_banner(guard, "burnin_guard in front of an SSD1306, the application gets 124 x 60");
  guard.init();                             // also inits the display
  demo_scene(guard);
  for (int i = 0; i < 5; ++i) {
    guard.step();                           // normally called once per second
  }
  guard.wake();                             // a touch or key
  return 0;
}
