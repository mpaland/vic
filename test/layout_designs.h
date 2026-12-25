///////////////////////////////////////////////////////////////////////////////
// vic unit tests - two screen designs and the boards they are checked on,
// used by the run time tests (test_layout.cpp) and by the compile time tests (test_layout_constexpr.cpp)
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_TEST_LAYOUT_DESIGNS_H_
#define _VIC_TEST_LAYOUT_DESIGNS_H_

#include "layout.h"


namespace layout_designs {

// parts of the weather page
enum { PLACE, HOUR1, HOUR2, HOUR3, CLOCK, TEMP_DIAL, TEMP_TITLE, TEMP_VALUE, LIGHT_DIAL, LIGHT_TITLE, LIGHT_VALUE,
       BARO_DIAL, BARO_TITLE, BARO_VALUE, CREDIT, WEATHER_PARTS };

// parts of the player page
enum { COVER, TITLE, ARTIST, ALBUM, BARS, SEEK, PREV, PLAY, NEXT, TRACKS, PLAYER_PARTS };


// the weather page: three big gauges on a big screen, one on a small screen
VIC_LAYOUT_CONSTEXPR vic::layout::design<24> weather_design(std::int16_t width, std::int16_t height, std::uint16_t density)
{
  vic::layout::design<24> ui(width, height, density);
  ui.margin(4);
  ui.gap(4);

  ui.row().optional(1);                        // header
    ui.add(PLACE, 70, 12).grow(2);
    ui.add(HOUR1, 40, 34).optional(5);
    ui.add(HOUR2, 40, 34).optional(6);
    ui.add(HOUR3, 40, 34).optional(7);
    ui.add(CLOCK, 50, 16).grow();
  ui.end();
  ui.auto_row().grow();                        // the gauges: side by side, on a portrait screen stacked
    ui.column().grow();                        // temperature: always there
      ui.add(TEMP_DIAL,  120, 120).least(50, 50).grow();
      ui.add(TEMP_TITLE,  60,  10).optional(4);
      ui.add(TEMP_VALUE,  60,  12);
    ui.end();
    ui.column().optional(2).grow();            // lightning: only with room for a 24 mm dial
      ui.add(LIGHT_DIAL, 120, 120).grow();
      ui.add(LIGHT_TITLE, 60,  10).optional(4);
      ui.add(LIGHT_VALUE, 60,  12);
    ui.end();
    ui.column().optional(3).grow();            // barometer: the same
      ui.add(BARO_DIAL,  120, 120).grow();
      ui.add(BARO_TITLE,  60,  10).optional(4);
      ui.add(BARO_VALUE,  60,  12);
    ui.end();
  ui.end();
  ui.add(CREDIT, 80, 10);                      // required

  ui.apply();
  return ui;
}


// the player page
VIC_LAYOUT_CONSTEXPR vic::layout::design<20> player_design(std::int16_t width, std::int16_t height, std::uint16_t density, bool touch)
{
  vic::layout::design<20> ui(width, height, density);
  ui.margin(4);
  ui.gap(4);

  ui.auto_row().grow();                        // player beside the track list
    ui.column().grow();
      ui.auto_row().grow();                    // cover beside the texts
        ui.add(COVER, 60, 60).optional(4).grow();
        ui.column().grow(2);
          ui.add(TITLE,  80, 16);
          ui.add(ARTIST, 80, 13).optional(1);
          ui.add(ALBUM,  80, 13).optional(3);
          ui.add(BARS,   70, 20).optional(5).grow();
        ui.end();
      ui.end();
      ui.add(SEEK, 80, 12);
      ui.row().optional(2).when(touch);        // three buttons, only on a board with touch
        ui.add(PREV, 36, 24).grow();
        ui.add(PLAY, 36, 24).grow();
        ui.add(NEXT, 36, 24).grow();
      ui.end();
    ui.end();
    ui.add(TRACKS, 180, 130).optional(6).grow();
  ui.end();

  ui.apply();
  return ui;
}


// the smaller side of a rect
VIC_LAYOUT_CONSTEXPR std::int16_t side(const vic::rect_type& r)
{
  return static_cast<std::int16_t>((r.right - r.left) < (r.bottom - r.top) ? (r.right - r.left) : (r.bottom - r.top));
}


// which parts of the player page are shown, as a bit mask (bit = id of the part)
VIC_LAYOUT_CONSTEXPR std::uint32_t player_mask(const vic::layout::design<20>& page)
{
  std::uint32_t mask = 0U;
  for (std::uint8_t id = 0U; id < PLAYER_PARTS; ++id) {
    if (page.shown(id)) {
      mask |= static_cast<std::uint32_t>(1U) << id;
    }
  }
  return mask;
}


// which parts of the header of the weather page are shown: bit 0 place and clock, 1 - 3 the hours, 4 the titles
VIC_LAYOUT_CONSTEXPR std::uint32_t weather_mask(const vic::layout::design<24>& page)
{
  return (page.shown(PLACE) && page.shown(CLOCK) ? 1U : 0U) | (page.shown(HOUR1) ? 2U : 0U) | (page.shown(HOUR2) ? 4U : 0U) |
         (page.shown(HOUR3) ? 8U : 0U) | (page.shown(TEMP_TITLE) ? 16U : 0U);
}


// the boards: pixels, diagonal in hundredths of an inch, and what must come out
struct board_type {
  const char*   name;
  std::int16_t  width;
  std::int16_t  height;
  std::uint16_t diagonal;
  std::uint16_t density;        // pixels per inch
  std::int16_t  text;           // 12 units in pixels
  std::uint8_t  gauges;         // shown gauges of the weather page
  std::int16_t  dial[3];        // smaller side of the dials
  std::uint32_t weather;        // weather_mask()
  std::uint32_t player_gone;    // parts of the player page (with touch) which are not shown, bit = id
};

#define LAYOUT_BIT(id)  (static_cast<std::uint32_t>(1U) << (id))

#if VIC_LAYOUT_HAS_CONSTEXPR
constexpr
#else
const
#endif
board_type boards[9] = {
  { "ESP32-C6-LCD-1.3",   240, 240, 130U, 261U, 25, 1U, { 162,   0,   0 }, 0x00U, LAYOUT_BIT(COVER) | LAYOUT_BIT(PREV) | LAYOUT_BIT(PLAY) | LAYOUT_BIT(NEXT) | LAYOUT_BIT(TRACKS) },
  { "ESP32-C6-LCD-1.47",  172, 320, 147U, 247U, 23, 1U, { 156,   0,   0 }, 0x00U, LAYOUT_BIT(PREV) | LAYOUT_BIT(PLAY) | LAYOUT_BIT(NEXT) | LAYOUT_BIT(TRACKS) },
  { "the same, turned",   320, 172, 147U, 247U, 23, 1U, {  98,   0,   0 }, 0x00U, LAYOUT_BIT(COVER) | LAYOUT_BIT(ALBUM) | LAYOUT_BIT(BARS) | LAYOUT_BIT(TRACKS) },
  { "M5Stack CoreS3",     320, 240, 200U, 200U, 19, 1U, { 181,   0,   0 }, 0x00U, LAYOUT_BIT(TRACKS) },
  { "STM32F429I-DISCO",   240, 320, 240U, 167U, 16, 1U, { 203,   0,   0 }, 0x13U, LAYOUT_BIT(TRACKS) },
  { "Pico Display 2.8",   320, 240, 280U, 143U, 14, 2U, { 136, 136,   0 }, 0x1FU, LAYOUT_BIT(TRACKS) },
  { "STM32F746G-DISCO",   480, 272, 430U, 128U, 12, 3U, { 154, 155, 155 }, 0x1FU, 0U },
  { "ESP32-P4 4.3 inch",  480, 800, 430U, 217U, 21, 3U, { 210, 210, 210 }, 0x01U, 0U },
  { "7 inch panel",       800, 480, 700U, 133U, 13, 3U, { 261, 261, 262 }, 0x1FU, 0U }
};

} // namespace layout_designs

#endif  // _VIC_TEST_LAYOUT_DESIGNS_H_
