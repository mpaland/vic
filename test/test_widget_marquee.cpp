///////////////////////////////////////////////////////////////////////////////
// \brief Tests for the marquee widget
///////////////////////////////////////////////////////////////////////////////

#include "vic_test.h"
#include "helpers.h"

#include "widget/marquee.h"
#include "widget/label.h"
#include "font/LCD_6x8.h"
#include "font/LCD_6x10.h"
#include "font/Montserrat_12_aa2.h"
#include "font/Montserrat_16_aa4.h"
#include "font/Orbitron_24_aa4.h"
#include "font/Montserrat_vec.h"
#include "head/memory.h"

using namespace vic;

namespace {

typedef head::memory<32, 8>  matrix_type;     // four 8 x 8 modules
typedef head::memory<90, 34> screen_type;

font::LCD_6x8           mq_font_6x8;
font::LCD_6x10          mq_font_6x10;
font::Montserrat_12_aa2 mq_font_12;
font::Montserrat_16_aa4 mq_font_16;
font::Orbitron_24_aa4   mq_font_24;
font::Montserrat_vec    mq_font_vec;

const vic_test::palette PAL_MQ = { { { 'X', color::white } }, 1U, color::black };

widget::marquee::config_type matrix_config(std::int16_t step, bool loop, std::uint16_t gap)
{
  const widget::marquee::config_type cfg = { { 0, 0 }, 32U, 8U, &mq_font_6x8, step, loop, gap, color::white, color::black };
  return cfg;
}

// number of pixels which differ
template<typename Head>
std::size_t count_diff(const Head& a, const Head& b)
{
  std::size_t n = 0U;
  for (std::int16_t y = 0; y < static_cast<std::int16_t>(a.screen_height()); ++y) {
    for (std::int16_t x = 0; x < static_cast<std::int16_t>(a.screen_width()); ++x) {
      n += (a.pixel({ x, y }) != b.pixel({ x, y })) ? 1U : 0U;
    }
  }
  return n;
}

} // namespace


TEST_CASE(widget_marquee_enters_and_leaves)
{
  matrix_type h;
  widget::marquee mq(h, matrix_config(1, true, 0U));
  mq.init();
  mq.set_text("L");                     // 6 pixel wide
  CHECK_EQ(mq.get_width(), 6U);
  // it starts outside of the right edge
  CHECK_EQ(mq.get_pos(), -32);
  CHECK_EQ(vic_test::count_pixels(h, color::black), 32U * 8U);
  CHECK(!mq.step());
  CHECK_EQ(mq.get_pos(), -31);
  for (int i = 0; i < 31; ++i) {
    CHECK(!mq.step());
  }
  CHECK_EQ(mq.get_pos(), 0);
  CHECK_RASTER(h, PAL_MQ,
    ".X..............................",
    ".X..............................",
    ".X..............................",
    ".X..............................",
    ".X..............................",
    ".X..............................",
    ".XXXXX..........................",
    "................................");
  mq.step();
  mq.step();
  CHECK_RASTER(h, PAL_MQ,
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
    "XXXX............................",
    "................................");
}


TEST_CASE(widget_marquee_loop)
{
  // the text restarts when it has left the cell: a pass is the cell and the text
  const std::int16_t steps[] = { 1, -1 };
  for (const std::int16_t s : steps) {
    matrix_type h;
    widget::marquee mq(h, matrix_config(s, true, 0U));
    mq.init();
    mq.set_text("AB");
    for (int pass = 0; pass < 3; ++pass) {
      for (int i = 0; i < 32 + 12 - 1; ++i) {
        CHECK(!mq.step());
        CHECK_EQ(vic_test::count_pixels(h, color::white) + vic_test::count_pixels(h, color::black), 32U * 8U);
      }
      CHECK(mq.step());
      CHECK_EQ(vic_test::count_pixels(h, color::white), 0U);
      CHECK_EQ(mq.get_pos(), s > 0 ? -32 : 12);
    }
  }
}


TEST_CASE(widget_marquee_no_loop)
{
  const std::int16_t steps[] = { 1, -1, 5, -5 };
  for (const std::int16_t s : steps) {
    matrix_type h;
    widget::marquee mq(h, matrix_config(s, false, 0U));
    mq.init();
    mq.set_text("AB");
    int n = 1;
    while (!mq.step() && (n < 100)) {
      ++n;
    }
    CHECK_EQ(n, s == 1 || s == -1 ? 44 : 9);
    // it stays outside, nothing is drawn any more
    CHECK_EQ(mq.get_pos(), s > 0 ? 12 : -32);
    CHECK_EQ(vic_test::count_pixels(h, color::black), 32U * 8U);
    h.reset_counters();
    CHECK(mq.step());
    CHECK_EQ(mq.get_pos(), s > 0 ? 12 : -32);
    CHECK_EQ(h.pixel_set_count(), 0U);
    CHECK_EQ(h.blit_count(), 0U);
    // once more
    mq.start();
    CHECK_EQ(mq.get_pos(), s > 0 ? -32 : 12);
    CHECK(!mq.step());
    // the loop switched on later
    while (!mq.step()) { }
    mq.set_loop(true);
    CHECK(mq.step());
    CHECK(!mq.step());
  }
}


TEST_CASE(widget_marquee_gap)
{
  // a gap which is smaller than the cell: the next copy follows
  matrix_type h;
  widget::marquee mq(h, matrix_config(1, true, 4U));
  mq.init();
  mq.set_text("L");
  mq.set_pos(0);
  CHECK_RASTER(h, PAL_MQ,
    ".X.........X.........X.........X",
    ".X.........X.........X.........X",
    ".X.........X.........X.........X",
    ".X.........X.........X.........X",
    ".X.........X.........X.........X",
    ".X.........X.........X.........X",
    ".XXXXX.....XXXXX.....XXXXX.....X",
    "................................");
  // without a loop there is only the text
  mq.set_loop(false);
  CHECK_EQ(vic_test::count_pixels(h, color::white), 11U);
  mq.set_loop(true);
  // the text comes in alone, no copy in front of it
  mq.start();
  for (int i = 0; i < 6; ++i) { mq.step(); }
  CHECK_EQ(vic_test::count_pixels(h, color::white), 11U);
  // to the right the copies follow on the left
  mq.set_step(-1);
  mq.start();
  CHECK_EQ(mq.get_pos(), 6);
  for (int i = 0; i < 6; ++i) { mq.step(); }
  CHECK_EQ(vic_test::count_pixels(h, color::white), 11U);
  for (int i = 0; i < 10; ++i) { mq.step(); }
  CHECK_EQ(vic_test::count_pixels(h, color::white), 22U);
}


TEST_CASE(widget_marquee_step_equals_redraw)
{
  // a step draws exactly the pixels which change, and the result is the one of a complete redraw
  const font::font_type* const fonts[] = { &mq_font_6x10, &mq_font_12, &mq_font_16, &mq_font_24, &mq_font_vec };
  const std::int16_t  steps[] = { 1, -1, 3, -4, 8, -8, 13 };
  const std::uint16_t gaps[]  = { 0U, 5U, 100U };
  for (const font::font_type* const f : fonts) {
    for (const std::int16_t s : steps) {
      for (const std::uint16_t g : gaps) {
        for (int loop = 0; loop < 2; ++loop) {
          const widget::marquee::config_type cfg = { { 3, 2 }, 70U, 28U, f, s, loop != 0, g, color::yellow, color::blue };
          screen_type a, b, old;
          widget::marquee ma(a, cfg);
          widget::marquee mb(b, cfg);
          widget::marquee mo(old, cfg);
          const char* const text = "jAVf \aFF0000W/\xC3\x84y";
          ma.init(); mb.init(); mo.init();
          ma.set_text(text); mb.set_text(text); mo.set_text(text);
          std::size_t bad = 0U, too_much = 0U;
          for (int i = 0; i < 300; ++i) {
            a.reset_counters();
            const bool left = ma.step();
            mb.set_pos(ma.get_pos());
            bad += count_diff(a, b);
            if (!left && (s <= 8)) {
              too_much += (a.pixel_set_count() != count_diff(a, old)) ? 1U : 0U;
              too_much += a.blit_count();
            }
            mo.set_pos(ma.get_pos());
          }
          CHECK_EQ(bad, 0U);
          CHECK_EQ(too_much, 0U);
          // nothing is drawn outside of the cell
          CHECK_EQ(vic_test::count_pixels(a, color::none), 90U * 34U - 70U * 28U);
        }
      }
    }
  }
}


TEST_CASE(widget_marquee_equals_label)
{
  // the text at position 0 is the text of a label, also over the borders of the tiles
  const font::font_type* const fonts[] = { &mq_font_6x8, &mq_font_12, &mq_font_16, &mq_font_24, &mq_font_vec };
  const char* const texts[] = { "Afj", "gW\a00FF00/x", "\xC3\x84yT" };
  for (const font::font_type* const f : fonts) {
    for (const char* const text : texts) {
      screen_type a, b;
      const widget::marquee::config_type mc = { { 1, 1 }, 88U, 32U, f, 1, true, 0U, color::white, color::black };
      const widget::label::config_type   lc = { { 1, 1 }, 88U, 32U, f, widget::label::align_left, color::white, color::black, color::none };
      widget::marquee mq(a, mc);
      widget::label   lb(b, lc);
      mq.init();
      lb.init();
      mq.set_text(text);
      mq.set_pos(0);
      lb.set_text(text);
      CHECK(vic_test::count_pixels(a, color::white) > 0U);
      CHECK_EQ(count_diff(a, b), 0U);
    }
  }
}


TEST_CASE(widget_marquee_clipped_rows)
{
  // a font which is higher than the cell is clipped to it
  head::memory<40, 20> h;
  const widget::marquee::config_type cfg = { { 4, 6 }, 20U, 5U, &mq_font_16, 1, true, 0U, color::white, color::black };
  widget::marquee mq(h, cfg);
  mq.init();
  mq.set_text("HHHH");
  for (int i = 0; i < 90; ++i) {
    mq.step();
    CHECK_EQ(vic_test::count_pixels(h, color::none), 40U * 20U - 20U * 5U);
  }
}


TEST_CASE(widget_marquee_text_and_color)
{
  matrix_type h;
  widget::marquee mq(h, matrix_config(1, true, 0U));
  // nothing to show: no text, an empty text
  mq.init();
  CHECK_EQ(vic_test::count_pixels(h, color::black), 32U * 8U);
  mq.set_text("");
  for (int i = 0; i < 31; ++i) { CHECK(!mq.step()); }
  CHECK(mq.step());
  mq.set_text(nullptr);
  CHECK_EQ(mq.get_width(), 0U);

  // the text is not copied, redraw() takes the new content
  char text[] = "LL";
  mq.set_text(text);
  mq.set_pos(0);
  CHECK_EQ(vic_test::count_pixels(h, color::white), 22U);
  text[1] = 0;
  mq.redraw();
  CHECK_EQ(mq.get_pos(), 0);
  CHECK_EQ(mq.get_width(), 6U);
  CHECK_EQ(vic_test::count_pixels(h, color::white), 11U);
  mq.set_color(color::red);
  CHECK_EQ(vic_test::count_pixels(h, color::red), 11U);
  CHECK_EQ(vic_test::count_pixels(h, color::white), 0U);

  // step 0 stands still
  mq.set_step(0);
  h.reset_counters();
  CHECK(!mq.step());
  CHECK_EQ(mq.get_pos(), 0);
  CHECK_EQ(h.pixel_set_count() + h.blit_count(), 0U);

  // no font draws the background only
  widget::marquee::config_type cfg = matrix_config(1, true, 0U);
  cfg.font = nullptr;
  widget::marquee none(h, cfg);
  none.init();
  none.set_text("A");
  none.step();
  CHECK_EQ(vic_test::count_pixels(h, color::black), 32U * 8U);
}


TEST_CASE(widget_marquee_place_and_show)
{
  screen_type h;
  widget::marquee mq(h, matrix_config(1, true, 0U));
  mq.set_text("LLLL");
  dc(h).cls(color::none);
  h.reset_counters();
  mq.place({ 10, 12, 30, 24 });
  CHECK_EQ(h.pixel_set_count() + h.blit_count(), 0U);
  CHECK_EQ(mq.get_pos(), -20);
  mq.init();
  for (int i = 0; i < 20; ++i) { mq.step(); }
  CHECK_EQ(mq.get_pos(), 0);
  CHECK_EQ(vic_test::count_pixels(h, color::none), 90U * 34U - 20U * 12U);
  CHECK(vic_test::count_pixels(h, color::white) > 0U);
  CHECK(mq.find({ 10, 12 }) == &mq);
  CHECK(mq.find({ 30, 12 }) == nullptr);

  // hidden: it moves on, but nothing is drawn
  mq.show(false);
  h.reset_counters();
  mq.step();
  mq.redraw();
  mq.set_color(color::red);
  CHECK_EQ(mq.get_pos(), 1);
  CHECK_EQ(h.pixel_set_count() + h.blit_count(), 0U);
  mq.show();
  mq.init();
  CHECK(vic_test::count_pixels(h, color::red) > 0U);

  // no room
  mq.place({ 10, 12, 10, 12 });
  dc(h).cls(color::none);
  mq.init();
  for (int i = 0; i < 50; ++i) { mq.step(); }
  CHECK_EQ(vic_test::count_pixels(h, color::none), 90U * 34U);
}
