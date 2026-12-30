///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2014-2026, PALANDesign Hannover, Germany
// \license The MIT License (MIT), see io_trace.cpp
// \brief AMOLED demo (CO5300, SH8601, RM67162, RM690B0)
// Shown: a 1.75" CO5300 466 x 466 round module. io layer (QSPI, mode 0, 40 MHz): every
// io::write() is one CS low period, option 0 = all bytes on one line, option 1 = the first
// four bytes on one line, the rest on four lines. The framebuffer belongs into the PSRAM.
///////////////////////////////////////////////////////////////////////////////

#include "head/AMOLED.h"
#include "scene.h"


// other common modules:
//   head::AMOLED<head::AMOLED_CO5300,  280, 456, drv::orientation_0, 20>     co5300_1_64;    // 1.64"
//   head::AMOLED<head::AMOLED_SH8601,  368, 448>                             sh8601_1_8;     // 1.8"
//   head::AMOLED<head::AMOLED_RM67162, 536, 240, drv::orientation_90>        rm67162_1_91;   // 1.91" in landscape
//   head::AMOLED<head::AMOLED_RM690B0, 600, 450, drv::orientation_90, 16>    rm690b0_2_41;   // 2.41" in landscape
typedef vic::head::AMOLED<vic::head::AMOLED_CO5300, 466, 466, vic::drv::orientation_0, 6> panel_type;

static std::uint16_t frame_buffer[static_cast<std::size_t>(panel_type::Native_X) * panel_type::Native_Y];
static panel_type    oled(reinterpret_cast<vic::io::handle_type>(0), frame_buffer);


int main()
{
  demo_banner(oled, "CO5300 1.75\" QSPI AMOLED, 466 x 466");
  oled.init();
  demo_scene(oled);
  oled.display_brightness(128U);
  return 0;
}
