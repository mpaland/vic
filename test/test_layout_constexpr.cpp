///////////////////////////////////////////////////////////////////////////////
// vic unit tests - layout engine (layout.h), worked out by the compiler
//
// This file is compiled as C++14. Every check is a static_assert: if the engine is not a constant expression, or
// if a design comes out different from the tables of the documentation, the build stops here.
///////////////////////////////////////////////////////////////////////////////

#include "vic_test.h"
#include "layout.h"
#include "layout_designs.h"
#include "head/memory.h"
#include "head/framebuffer.h"

#if !VIC_LAYOUT_HAS_CONSTEXPR
#error "test_layout_constexpr.cpp must be compiled as C++14 or later"
#endif

using namespace vic;
using namespace layout_designs;


namespace {

// one board of the table, all checks in one constant expression
constexpr bool weather_ok(const board_type& b)
{
  const layout::design<24> page = weather_design(b.width, b.height, b.density);
  return page.fits() &&
         (layout::density(static_cast<std::uint16_t>(b.width), static_cast<std::uint16_t>(b.height), b.diagonal) == b.density) &&
         (page.px(12) == b.text) &&
         page.shown(TEMP_DIAL) && (page.shown(LIGHT_DIAL) == (b.gauges >= 2U)) && (page.shown(BARO_DIAL) == (b.gauges >= 3U)) &&
         (side(page.rect(TEMP_DIAL)) == b.dial[0]) && (side(page.rect(LIGHT_DIAL)) == b.dial[1]) && (side(page.rect(BARO_DIAL)) == b.dial[2]) &&
         (weather_mask(page) == b.weather) &&
         page.shown(CREDIT) && page.shown(TEMP_VALUE);
}

constexpr bool player_ok(const board_type& b)
{
  const layout::design<20> page = player_design(b.width, b.height, b.density, true);
  return page.fits() && (player_mask(page) == (((static_cast<std::uint32_t>(1U) << PLAYER_PARTS) - 1U) & ~b.player_gone));
}

// the weather page on the boards
static_assert(weather_ok(boards[0]), "weather page, ESP32-C6-LCD-1.3: one gauge of 162 px, tight");
static_assert(weather_ok(boards[1]), "weather page, ESP32-C6-LCD-1.47: one gauge of 156 px, tight");
static_assert(weather_ok(boards[2]), "weather page, ESP32-C6-LCD-1.47 turned: one gauge of 98 px, tight");
static_assert(weather_ok(boards[3]), "weather page, M5Stack CoreS3: one gauge of 181 px, tight");
static_assert(weather_ok(boards[4]), "weather page, STM32F429I-DISCO: one gauge of 203 px, header, one hour, title");
static_assert(weather_ok(boards[5]), "weather page, Pico Display 2.8: two gauges of 136 px, header, three hours, titles");
static_assert(weather_ok(boards[6]), "weather page, STM32F746G-DISCO: three gauges, header, three hours, titles");
static_assert(weather_ok(boards[7]), "weather page, ESP32-P4 4.3 inch: three gauges of 210 px stacked, header");
static_assert(weather_ok(boards[8]), "weather page, 7 inch panel: three gauges, header, three hours, titles");

// the player page on the boards
static_assert(player_ok(boards[0]), "player page, ESP32-C6-LCD-1.3: cover, buttons and list go");
static_assert(player_ok(boards[1]), "player page, ESP32-C6-LCD-1.47: buttons and list go");
static_assert(player_ok(boards[2]), "player page, ESP32-C6-LCD-1.47 turned: cover, album, bars and list go");
static_assert(player_ok(boards[3]), "player page, M5Stack CoreS3: the list goes");
static_assert(player_ok(boards[4]), "player page, STM32F429I-DISCO: the list goes");
static_assert(player_ok(boards[5]), "player page, Pico Display 2.8: the list goes");
static_assert(player_ok(boards[6]), "player page, STM32F746G-DISCO: nothing goes");
static_assert(player_ok(boards[7]), "player page, ESP32-P4 4.3 inch: nothing goes");
static_assert(player_ok(boards[8]), "player page, 7 inch panel: nothing goes");


// a page as an application has it: the screen facts are constants of the head
typedef head::memory<240U, 240U, 240U, 240U, 261U> lcd_type;

constexpr layout::design<24> page = weather_design(lcd_type::width, lcd_type::height, lcd_type::density);
static_assert(page.fits(), "weather page: the required parts do not fit this screen");
static_assert(page.shown(TEMP_DIAL) && !page.shown(LIGHT_DIAL) && !page.shown(BARO_DIAL), "one gauge on this board");
static_assert(page.rect(TEMP_DIAL).left == 8, "the margin of 4 units is 8 pixels at 261 pixels per inch");
static_assert(page.rect(TEMP_DIAL).top == 8, "");
static_assert(page.rect(TEMP_DIAL).right == 232, "");
static_assert(page.rect(TEMP_DIAL).bottom - page.rect(TEMP_DIAL).top == 162, "");
static_assert(page.px(12) == 25, "12 units are 2.4 mm: 25 pixels on this panel");

// a board whose screen is too small stops the build with this value
constexpr layout::design<24> stamp = weather_design(96, 64, 127U);
static_assert(!stamp.fits(), "the weather page does not fit a 96 x 64 screen");
static_assert(stamp.need_width() == 88, "it needs 88 x 88 pixels: the dial at its least size, the value and the credit");
static_assert(stamp.need_height() == 88, "");

// a drawing which scales
constexpr layout::view record = page.view(TEMP_DIAL, 128, 128);
static_assert(record.len(128) == 162, "the view takes the smaller side of the part");
static_assert(record.x(64) == 120, "the center of the drawing is the center of the part");
static_assert(record.len(48) == 61, "");

// pick() and grid()
enum { DATE_LONG, DATE_SHORT, GENRES };

constexpr layout::design<8> menu_design(std::int16_t width, std::int16_t height, std::uint16_t density)
{
  layout::design<8> ui(width, height, density);
  ui.gap(4);
  ui.pick();
    ui.add(DATE_LONG,  200, 14);
    ui.add(DATE_SHORT,  60, 14);
  ui.end();
  ui.grid(GENRES, 60, 40).grow();
  ui.apply();
  return ui;
}

constexpr layout::design<8> menu_wide  = menu_design(480, 272, 127U);
constexpr layout::design<8> menu_small = menu_design(172, 320, 127U);
static_assert(menu_wide.shown(DATE_LONG) && !menu_wide.shown(DATE_SHORT), "the long date on the wide screen");
static_assert(menu_small.shown(DATE_SHORT) && !menu_small.shown(DATE_LONG), "the short date on the small screen");
static_assert(menu_wide.columns(GENRES) == 7U, "7 columns of 60 units and a gap of 4 in 480 pixels");
static_assert(menu_wide.tiles(GENRES) == 35U, "");
static_assert(menu_small.columns(GENRES) == 2U, "");
static_assert(menu_wide.tile(GENRES, 0U).left == 0, "");
static_assert(menu_wide.tile(GENRES, 6U).right == 480, "");

// the constants of the heads
static_assert(lcd_type::width == 240U, "");
static_assert(lcd_type::height == 240U, "");
static_assert(lcd_type::density == 261U, "");
static_assert((head::memory<320U, 200U>::density == 127U), "the default: one unit is one pixel");
static_assert((head::framebuffer<320U, 200U>::width == 320U) && (head::framebuffer<320U, 200U>::height == 200U), "");

} // namespace


// the same page at run time gives the same result
TEST_CASE(layout_constexpr_same_at_run_time)
{
  volatile std::int16_t  w = 240;
  volatile std::int16_t  h = 240;
  volatile std::uint16_t d = 261U;
  const layout::design<24> run = weather_design(w, h, d);
  CHECK(run.fits());
  for (std::uint8_t id = 0U; id < WEATHER_PARTS; ++id) {
    CHECK_EQ(run.shown(id), page.shown(id));
    CHECK_EQ(run.rect(id).left,   page.rect(id).left);
    CHECK_EQ(run.rect(id).top,    page.rect(id).top);
    CHECK_EQ(run.rect(id).right,  page.rect(id).right);
    CHECK_EQ(run.rect(id).bottom, page.rect(id).bottom);
  }
  // the head knows its density at run time too
  lcd_type lcd;
  CHECK_EQ(lcd.screen_density(), 261U);
  CHECK_EQ(lcd.screen_width(), 240U);
}
