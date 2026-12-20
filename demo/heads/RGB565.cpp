///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2014-2026, PALANDesign Hannover, Germany
//
// \license The MIT License (MIT), see io_trace.cpp
//
// \brief RGB565 head demo: a frame buffer that a display controller scans out
// The head needs no io layer, it draws into the frame buffer of the panel. Here the
// panel is 16 x 48 (portrait) and the screen 48 x 16 in orientation_90: the frame
// buffer is printed as the controller scans it, line by line, so the picture
// appears turned clockwise. flush() reports the panel lines of each present(),
// the place for the data cache write-back on a real controller.
//
///////////////////////////////////////////////////////////////////////////////

#include "head/RGB565.h"
#include "scene.h"


class panel_type final : public vic::head::RGB565<48, 16, vic::drv::orientation_90>
{
public:
  explicit panel_type(std::uint16_t* buffer)
    : vic::head::RGB565<48, 16, vic::drv::orientation_90>(buffer)
  { }

protected:
  virtual void flush(std::uint16_t first, std::uint16_t end)
  {
    std::printf("flush: panel lines %u .. %u\n", static_cast<unsigned>(first), static_cast<unsigned>(end - 1U));
  }
};


static std::uint16_t frame_buffer[16 * 48];       // Native_X * Native_Y pixels, the controller reads it
static panel_type    lcd(frame_buffer);


int main()
{
  demo_banner(lcd, "RGB565 scan-out frame buffer, 16 x 48 panel, screen in orientation_90");
  lcd.init();
  demo_scene(lcd);
  for (std::uint16_t y = 0U; y < lcd.Native_Y; ++y) {
    for (std::uint16_t x = 0U; x < lcd.Native_X; ++x) {
      std::putchar(frame_buffer[y * lcd.Native_X + x] != 0U ? '#' : '.');
    }
    std::putchar('\n');
  }
  return 0;
}
