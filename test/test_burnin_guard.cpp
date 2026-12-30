///////////////////////////////////////////////////////////////////////////////
// \brief Tests for head/burnin_guard.h: drawing through the guard at every shift position and with all ways
// to shift the picture, the path, the stages, the handlers and the wear map
///////////////////////////////////////////////////////////////////////////////

#include <cstring>

#include "vic_test.h"
#include "helpers.h"
#include "io_stub.h"
#include "dc.h"
#include "tc.h"
#include "sprite.h"
#include "head/memory.h"
#include "head/framebuffer.h"
#include "head/multihead.h"
#include "head/burnin_guard.h"
#include "head/SSD1306.h"
#include "head/SSD1331.h"

using namespace vic;

namespace {

const std::int16_t W = 40, H = 30;      // display
typedef head::memory<40, 30> memory_type;

// the ways how a display can follow a shift
enum way_type { way_offset, way_offset_y, way_move, way_blind };

// display with the given abilities, records the control calls
template<way_type Way>
class display : public memory_type
{
public:
  display() : enable_(true), brightness_(0U), contrast_(0U), enable_calls_(0U), moves_(0U), reads_(0U) { }
  virtual bool set_offset(vertex_type position)
  {
    return ((Way == way_offset) || ((Way == way_offset_y) && (offset_modulo(position).x == 0))) && memory_type::set_offset(position);
  }
  virtual void display_enable(bool enable = true)     { enable_ = enable; ++enable_calls_; }
  virtual void display_brightness(std::uint8_t level) { brightness_ = level; }
  virtual void display_contrast(std::uint8_t level)   { contrast_ = level; }
  bool         enable_;
  std::uint8_t brightness_;
  std::uint8_t contrast_;
  unsigned     enable_calls_;
  unsigned     moves_;
  unsigned     reads_;
protected:
  virtual color::value_type pixel_get(vertex_type vertex)
  {
    ++reads_;
    return (Way == way_blind) ? color::value_type(color::none) : memory_type::pixel_get(vertex);
  }
  virtual void move(const rect_type& source, vertex_type destination)
  {
    ++moves_;
    memory_type::move(source, destination);
  }
};

// the picture of the test, with clipped primitives in all directions
void scene(dc& d, int step)
{
  const std::int16_t w = static_cast<std::int16_t>(d.screen_width()), h = static_cast<std::int16_t>(d.screen_height());
  const std::int16_t s = static_cast<std::int16_t>(step % 7);
  d.set_color(color::blue);
  d.rectangle({ 0, 0, w, h });
  d.set_color(color::red);
  d.line_horz({ -5, static_cast<std::int16_t>(3 + s) }, { static_cast<std::int16_t>(w + 5), static_cast<std::int16_t>(3 + s) });
  d.line_vert({ static_cast<std::int16_t>(4 + s), static_cast<std::int16_t>(h + 9) }, { static_cast<std::int16_t>(4 + s), -9 });
  d.line_horz({ 0, -1 }, { w, -1 });
  d.line_horz({ 0, h }, { w, h });
  d.line_vert({ -1, 0 }, { -1, h });
  d.line_vert({ w, 0 }, { w, h });
  d.set_color(color::green);
  d.box({ static_cast<std::int16_t>(w - 4 - s), static_cast<std::int16_t>(h - 5) , static_cast<std::int16_t>(w + 3), static_cast<std::int16_t>(h + 3) });
  d.box({ -3, -3, 2, static_cast<std::int16_t>(1 + s) });
  d.disc({ 0, h }, 5U);
  d.plot({ -1, 5 }, color::white);
  d.plot({ w, 5 }, color::white);
  d.plot({ static_cast<std::int16_t>(w - 1), static_cast<std::int16_t>(h - 1 - s) }, color::white);
}

const color::value_type* block()
{
  static color::value_type b[12 * 9];
  for (std::size_t i = 0U; i < 12U * 9U; ++i) { b[i] = color::argb(static_cast<std::uint8_t>(i), static_cast<std::uint8_t>(200U - i), 0x55U); }
  return b;
}

// count the pixels on the glass which differ from the picture of the application with border and shift
template<typename Display, typename Reference>
unsigned differences(const Display& display, const Reference& reference, vertex_type border, vertex_type shift, color::value_type bg)
{
  unsigned errors = 0U;
  for (std::int16_t y = 0; y < H; ++y) {
    for (std::int16_t x = 0; x < W; ++x) {
      const vertex_type v = vertex_type({ x, y }) - border - shift;
      color::value_type e = reference.screen_is_inside(v) ? reference.pixel(v) : bg;
      color::value_type p = display.visible({ x, y });
      if (e == color::none) { e = color::black; }
      if (p == color::none) { p = color::black; }
      errors += (e != p) ? 1U : 0U;
    }
  }
  return errors;
}

struct redraw_type {
  unsigned calls;
  int      step;
};

template<way_type Way, std::uint16_t BX, std::uint16_t BY>
void check_shift(color::value_type bg)
{
  typedef head::burnin_guard<40, 30, BX, BY> guard_type;
  static const int POSITIONS = (2 * BX + 1) * (2 * BY + 1);
  display<Way> lcd;
  typename guard_type::config_type cfg;
  cfg.shift_interval = 3U;
  cfg.dim_after      = 0U;
  guard_type guard(lcd, cfg);
  head::memory<guard_type::width, guard_type::height> ref;
  guard.init();
  dc d(guard), r(ref);
  CHECK_EQ(d.screen_width(), 40U - 2U * BX);
  CHECK_EQ(d.screen_height(), 30U - 2U * BY);
  d.cls(bg);
  r.cls(bg);

  // the display can't do anything: the application draws the complete picture
  static redraw_type redraw;
  redraw = redraw_type();
  if (Way == way_blind) {
    guard.set_redraw_handler([](guard_type& g, void* arg) {
      redraw_type& data = *static_cast<redraw_type*>(arg);
      ++data.calls;
      dc c(g);
      scene(c, data.step);
    }, &redraw);
  }

  unsigned visits[15][15] = { };
  unsigned moves = 0U;
  vertex_type last = guard.shift();
  CHECK((last.x == 0) && (last.y == 0));
  const vertex_type border = { static_cast<std::int16_t>(BX), static_cast<std::int16_t>(BY) };
  for (int i = 0; i < 2 * POSITIONS; ++i) {
    // new drawing at every position
    if (Way == way_blind) {
      redraw.step = i;
      r.cls(bg);
      d.cls(bg);
      scene(d, i);
      scene(r, i);
    }
    else {
      scene(d, i);
      scene(r, i);
      const std::int16_t p = static_cast<std::int16_t>(i % 11 - 6);
      d.blit({ p, p, static_cast<std::int16_t>(p + 12), static_cast<std::int16_t>(p + 9) }, block(), 12U);
      r.blit({ p, p, static_cast<std::int16_t>(p + 12), static_cast<std::int16_t>(p + 9) }, block(), 12U);
      d.move({ 3, 2, 15, 11 }, { static_cast<std::int16_t>(5 + i % 4), 6 });      // inside
      r.move({ 3, 2, 15, 11 }, { static_cast<std::int16_t>(5 + i % 4), 6 });
      d.move({ -2, 4, 8, 9 }, { static_cast<std::int16_t>(ref.screen_width() - 6U), 12 });    // source and destination are clipped
      r.move({ -2, 4, 8, 9 }, { static_cast<std::int16_t>(ref.screen_width() - 6U), 12 });
      d.alpha_blending_enable();
      r.alpha_blending_enable();
      d.set_color(color::argb(0xFFU, 0xFFU, 0xFFU, 0x80U));
      r.set_color(color::argb(0xFFU, 0xFFU, 0xFFU, 0x80U));
      d.box({ 2, 8, 20, 14 });
      r.box({ 2, 8, 20, 14 });
      d.alpha_blending_enable(false);
      r.alpha_blending_enable(false);
    }
    unsigned unequal = 0U;
    for (std::int16_t y = -1; (Way != way_blind) && (y <= static_cast<std::int16_t>(ref.screen_height())); ++y) {
      for (std::int16_t x = -1; x <= static_cast<std::int16_t>(ref.screen_width()); ++x) {
        unequal += (d.pixel_get({ x, y }) != r.pixel_get({ x, y })) ? 1U : 0U;
      }
    }
    CHECK_EQ(unequal, 0U);
    CHECK_EQ(differences(lcd, ref, border, guard.shift(), bg), 0U);

    // two steps without and one with a shift
    guard.step();
    guard.step();
    CHECK(!(guard.shift() != last));
    lcd.moves_ = 0U;
    guard.step();
    moves += lcd.moves_;
    const vertex_type s = guard.shift();
    CHECK(((s.x - last.x) * (s.x - last.x) + (s.y - last.y) * (s.y - last.y)) <= 1);     // never more than one pixel
    REQUIRE((s.x >= -border.x) && (s.x <= border.x) && (s.y >= -border.y) && (s.y <= border.y));
    ++visits[s.y + border.y][s.x + border.x];
    last = s;
    CHECK_EQ(differences(lcd, ref, border, s, bg), 0U);
  }
  // all positions are used equally
  for (int y = 0; y <= 2 * BY; ++y) {
    for (int x = 0; x <= 2 * BX; ++x) {
      CHECK_EQ(visits[y][x], 2U);
    }
  }
  CHECK_EQ(redraw.calls, (Way == way_blind) ? static_cast<unsigned>(2 * POSITIONS - 2) : 0U);
  CHECK_EQ(lcd.oob_count(), 0U);      // the display gets nothing outside of its screen
  // the picture is moved only in the directions which the display can't shift
  const unsigned all = static_cast<unsigned>(2 * POSITIONS - 2), horizontal = 2U * (2U * BY + 1U) * 2U * BX;
  CHECK_EQ(moves, (Way == way_move) ? all : (Way == way_offset_y) ? horizontal : 0U);
}

} // namespace


TEST_CASE(burnin_shift_offset)
{
  check_shift<way_offset, 2, 2>(color::none);
  check_shift<way_offset, 3, 1>(color::gray04);
}


TEST_CASE(burnin_shift_offset_y)
{
  check_shift<way_offset_y, 2, 2>(color::none);
  check_shift<way_offset_y, 1, 4>(color::gray04);
}


TEST_CASE(burnin_shift_move)
{
  check_shift<way_move, 2, 2>(color::none);
  check_shift<way_move, 3, 1>(color::gray04);
  check_shift<way_move, 0, 2>(color::none);
  check_shift<way_move, 2, 0>(color::none);
}


TEST_CASE(burnin_shift_redraw)
{
  check_shift<way_blind, 2, 2>(color::none);
  check_shift<way_blind, 1, 3>(color::gray04);
}


TEST_CASE(burnin_shift_impossible)
{
  // no way to shift and no redraw handler: the picture stays
  typedef head::burnin_guard<40, 30, 2, 2> guard_type;
  display<way_blind> lcd;
  guard_type::config_type cfg;
  cfg.shift_interval = 1U;
  guard_type guard(lcd, cfg);
  head::memory<36, 26> ref;
  guard.init();
  dc d(guard), r(ref);
  scene(d, 0);
  scene(r, 0);
  for (int i = 0; i < 100; ++i) {
    guard.step();
    CHECK(!(guard.shift() != vertex_type({ 0, 0 })));
  }
  CHECK_EQ(differences(lcd, ref, { 2, 2 }, { 0, 0 }, color::none), 0U);

  // no shift wanted
  display<way_offset> lcd2;
  cfg.shift_interval = 0U;
  guard_type guard2(lcd2, cfg);
  guard2.init();
  for (int i = 0; i < 100; ++i) { guard2.step(); }
  CHECK(!(guard2.shift() != vertex_type({ 0, 0 })));
}


TEST_CASE(burnin_shift_one_direction)
{
  // only the direction of the display, without a redraw handler for the other one: every row equally long
  class rows : public display<way_blind>
  {
  public:
    virtual bool set_offset(vertex_type position) { return (offset_modulo(position).x == 0) && memory_type::set_offset(position); }
  };
  typedef head::burnin_guard<40, 30, 2, 2> guard_type;
  rows lcd;
  guard_type::config_type cfg;
  cfg.shift_interval = 1U;
  guard_type guard(lcd, cfg);
  guard.init();
  unsigned visits[5] = { };
  for (int i = 0; i < 5 * 2 * 10; ++i) {
    guard.step();
    CHECK_EQ(guard.shift().x, 0);
    ++visits[guard.shift().y + 2];
  }
  for (int i = 0; i < 5; ++i) { CHECK_EQ(visits[i], 20U); }
}


TEST_CASE(burnin_framebuffer_behind)
{
  // the write only display behind a framebuffer needs no redraw handler, also after init() with a shift
  typedef head::burnin_guard<40, 30, 2, 2> guard_type;
  display<way_blind> lcd;
  head::framebuffer<40, 30> fb(lcd);
  guard_type::config_type cfg;
  cfg.shift_interval = 1U;
  guard_type guard(fb, cfg);
  head::memory<36, 26> ref;
  for (int round = 0; round < 2; ++round) {
    guard.init();
    CHECK(!(guard.shift() != vertex_type({ 0, 0 })));
    dc d(guard), r(ref);
    d.cls();
    r.cls();
    scene(d, 3);
    scene(r, 3);
    CHECK_EQ(differences(lcd, ref, { 2, 2 }, { 0, 0 }, color::none), 0U);     // the offset of the last round is gone
    for (int i = 0; i < 33; ++i) {
      scene(d, i);
      scene(r, i);
      guard.step();
      CHECK_EQ(differences(lcd, ref, { 2, 2 }, guard.shift(), color::none), 0U);
    }
  }
}


TEST_CASE(burnin_framebuffer_front)
{
  // the framebuffer sends its dirty rect through the guard, raw or as ARGB
  typedef head::burnin_guard<40, 30, 2, 2> guard_type;
  display<way_offset_y> lcd;
  guard_type::config_type cfg;
  cfg.shift_interval = 1U;
  guard_type guard(lcd, cfg);
  head::framebuffer<36, 26, 1, color::format_RGB565> fb(guard);
  head::memory<36, 26> ref;
  fb.init();
  dc d(fb), r(ref);
  for (int i = 0; i < 50; ++i) {
    scene(d, i);
    scene(r, i);
    guard.step();
    unsigned errors = 0U;
    for (std::int16_t y = 0; y < 26; ++y) {
      for (std::int16_t x = 0; x < 36; ++x) {
        errors += (color::color_to_RGB565(lcd.visible(vertex_type({ x, y }) + guard.shift() + vertex_type({ 2, 2 }))) != color::color_to_RGB565(ref.pixel({ x, y }))) ? 1U : 0U;
      }
    }
    CHECK_EQ(errors, 0U);
  }
}


TEST_CASE(burnin_blit_raw)
{
  // a raw block goes to the display at the position of the picture, a clipped one is refused
  class raw : public display<way_move>
  {
  public:
    raw() : calls_(0U), rect_({ 0, 0, 0, 0 }) { }
    unsigned  calls_;
    rect_type rect_;
  protected:
    virtual bool blit_raw(const rect_type& rect, const std::uint8_t*, std::size_t, color::format_type format)
    {
      if (format != color::format_RGB565) { return false; }
      ++calls_;
      rect_ = rect;
      return true;
    }
  };
  raw lcd;
  head::burnin_guard<40, 30, 2, 3> guard(lcd);
  head::framebuffer<36, 24, 1, color::format_RGB565> fb(guard);
  fb.init();
  dc d(fb);
  d.set_color(color::white);
  d.box({ 4, 5, 10, 9 });
  CHECK_EQ(lcd.calls_, 1U);
  CHECK((lcd.rect_.left == 6) && (lcd.rect_.top == 8) && (lcd.rect_.right == 12) && (lcd.rect_.bottom == 12));
  head::framebuffer<40, 30, 1, color::format_RGB565> large(guard);      // larger than the screen of the guard
  dc l(large);
  l.set_color(color::red);
  l.box({ 0, 0, 40, 30 });
  CHECK_EQ(lcd.calls_, 1U);
  CHECK_EQ(color::color_to_RGB565(lcd.pixel({ 2, 3 })), color::color_to_RGB565(color::red));
  CHECK_EQ(lcd.pixel({ 1, 3 }), color::none);
  CHECK_EQ(lcd.pixel({ 38, 26 }), color::none);
}


TEST_CASE(burnin_clipping)
{
  // the head functions without a dc, which clips itself: nothing goes to the border
  class access : public head::burnin_guard<40, 30, 2, 2>
  {
  public:
    explicit access(drv& head) : head::burnin_guard<40, 30, 2, 2>(head) { }
    void draw()
    {
      line_horz({ 50, 3 }, { -50, 3 }, color::white);
      line_vert({ 3, 50 }, { 3, -50 }, color::white);
      line_horz({ 0, -1 }, { 35, -1 }, color::red);
      line_horz({ 0, 26 }, { 35, 26 }, color::red);
      line_vert({ -1, 0 }, { -1, 25 }, color::red);
      line_vert({ 36, 0 }, { 36, 25 }, color::red);
      line_horz({ -9, 5 }, { -1, 5 }, color::red);
      line_horz({ 36, 5 }, { 44, 5 }, color::red);
      pixel_set({ -1, 5 }, color::red);
      pixel_set({ 36, 5 }, color::red);
      box({ -4, -4, 40, 0 }, color::red);
      const std::uint8_t raw[8] = { };
      CHECK(!blit_raw({ -1, 0, 1, 1 }, raw, 8U, color::format_ARGB8888));
      CHECK(!blit_raw({ 0, -1, 1, 1 }, raw, 8U, color::format_ARGB8888));
      CHECK(!blit_raw({ 35, 0, 37, 1 }, raw, 8U, color::format_ARGB8888));
      CHECK(!blit_raw({ 0, 25, 1, 27 }, raw, 8U, color::format_ARGB8888));
      CHECK(blit_raw({ 34, 25, 36, 26 }, raw, 8U, color::format_ARGB8888));
    }
  };
  class raw : public display<way_move>
  {
  protected:
    virtual bool blit_raw(const rect_type&, const std::uint8_t*, std::size_t, color::format_type) { return true; }
  };
  raw lcd;
  access guard(lcd);
  guard.init();
  guard.draw();
  CHECK_EQ(vic_test::count_pixels(lcd, color::white), 36U + 26U - 1U);
  CHECK_EQ(vic_test::count_pixels(lcd, color::red), 0U);
  CHECK_EQ(lcd.pixel({ 2, 5 }), color::white);
  CHECK_EQ(lcd.pixel({ 37, 5 }), color::white);
  CHECK_EQ(lcd.pixel({ 5, 2 }), color::white);
  CHECK_EQ(lcd.pixel({ 5, 27 }), color::white);
}


TEST_CASE(burnin_multihead)
{
  typedef head::burnin_guard<40, 30, 2, 2> guard_type;
  guard_type::config_type cfg;
  cfg.shift_interval = 1U;
  // two guarded displays side by side
  {
    display<way_offset> left, right;
    guard_type g1(left, cfg), g2(right, cfg);
    head::multihead<72, 26, 2> wall = { { g1, { 0, 0 } }, { g2, { 36, 0 } } };
    wall.init();
    dc d(wall);
    d.set_color(color::red);
    g1.step();
    d.box({ 30, 5, 45, 9 });
    CHECK_EQ(left.visible(vertex_type({ 32, 7 }) + g1.shift()), color::red);
    CHECK_EQ(left.visible(vertex_type({ 37, 10 }) + g1.shift()), color::red);
    CHECK_EQ(left.visible(vertex_type({ 38, 7 }) + g1.shift()), color::none);
    CHECK_EQ(right.visible({ 2, 7 }), color::red);
    CHECK_EQ(right.visible({ 10, 7 }), color::red);
    CHECK_EQ(right.visible({ 11, 7 }), color::none);
  }
  // one guard in front of two displays, the picture moves over the gap
  {
    head::memory<20, 30> left, right;
    head::multihead<40, 30, 2> wall = { { left, { 0, 0 } }, { right, { 20, 0 } } };
    guard_type guard(wall, cfg);
    guard.init();
    dc d(guard);
    d.set_color(color::red);
    d.cls(color::black);
    d.box({ 10, 5, 25, 9 });
    for (int i = 0; i < 25; ++i) {
      guard.step();
      const vertex_type s = guard.shift();
      CHECK_EQ(left.pixel(vertex_type({ 12, 7 }) + s), color::red);
      CHECK_EQ(left.pixel(vertex_type({ 11, 7 }) + s), color::black);
      CHECK_EQ(right.pixel(vertex_type({ 6, 10 }) + s), color::red);
      CHECK_EQ(right.pixel(vertex_type({ 7, 10 }) + s), color::black);
    }
  }
}


namespace {

// one guard in front of a readable and a write only display
template<typename Left, typename Right>
void mixed_wall(bool handler)
{
  typedef head::burnin_guard<40, 30, 2, 2> guard_type;
  guard_type::config_type cfg;
  cfg.shift_interval = 1U;
  Left  left;
  Right right;
  head::multihead<40, 30, 2> wall = { { left, { 0, 0 } }, { right, { 20, 0 } } };
  guard_type guard(wall, cfg);
  guard.init();
  if (handler) {
    guard.set_redraw_handler([](guard_type& g, void*) {
      dc c(g);
      c.set_color(color::white);
      c.box({ 0, 0, 36, 26 });
    });
  }
  dc d(guard);
  d.set_color(color::white);
  d.box({ 0, 0, 36, 26 });
  for (int i = 0; i < 60; ++i) {
    guard.step();
    // the picture is complete at every position
    unsigned errors = 0U;
    for (std::int16_t y = 0; y < 30; ++y) {
      for (std::int16_t x = 0; x < 40; ++x) {
        const vertex_type v = vertex_type({ x, y }) - guard.shift();
        const bool lit = (x < 20 ? left.pixel({ x, y }) : right.pixel({ static_cast<std::int16_t>(x - 20), y })) == color::white;
        errors += (lit != ((v.x >= 2) && (v.x < 38) && (v.y >= 2) && (v.y < 28))) ? 1U : 0U;
      }
    }
    CHECK_EQ(errors, 0U);
  }
  CHECK_EQ(guard.shift() != vertex_type({ 0, 0 }), handler);
}

class half_blind : public head::memory<20, 30>
{
public:
  virtual bool set_offset(vertex_type) { return false; }
protected:
  virtual color::value_type pixel_get(vertex_type) { return color::none; }
};

} // namespace


TEST_CASE(burnin_multihead_mixed)
{
  mixed_wall<head::memory<20, 30>, half_blind>(false);
  mixed_wall<head::memory<20, 30>, half_blind>(true);
  mixed_wall<half_blind, head::memory<20, 30> >(false);
  mixed_wall<half_blind, head::memory<20, 30> >(true);
}


TEST_CASE(burnin_init_state)
{
  // the check for reading in init() leaves nothing on the display, and a write only display gets no traffic by steps without a shift
  typedef head::burnin_guard<40, 30, 2, 2, 8> guard_type;
  guard_type::config_type cfg;
  cfg.shift_interval = 1U;
  cfg.dim_after      = 0U;
  display<way_move> lcd;
  guard_type guard(lcd, cfg);
  guard.init();
  CHECK_EQ(vic_test::count_pixels(lcd, color::none), 40U * 30U);
  display<way_blind> blind;
  guard_type guard2(blind, cfg);
  guard2.init();
  blind.reset_counters();
  blind.reads_ = 0U;
  for (int i = 0; i < 100; ++i) { guard2.step(); }
  CHECK_EQ(blind.pixel_set_count() + blind.cls_count() + blind.present_count() + blind.reads_, 0U);
  // the pixel density is that of the display
  head::memory<40, 30, 40, 30, 200> dense;
  guard_type guard3(dense);
  CHECK_EQ(guard3.screen_density(), 200U);
}


TEST_CASE(burnin_planes)
{
  // the planes of a framebuffer behind the guard
  display<way_offset> lcd;
  head::framebuffer<40, 30, 2> fb(lcd);
  head::burnin_guard<40, 30, 2, 2> guard(fb);
  guard.init();
  CHECK_EQ(guard.framebuffer_get_count(), 2U);
  dc d(guard);
  CHECK(guard.framebuffer_set_access(1U));
  CHECK(!guard.framebuffer_set_access(2U));
  d.plot({ 0, 0 }, color::red);
  CHECK_EQ(lcd.pixel({ 2, 2 }), color::none);
  CHECK(guard.framebuffer_set_display(1U));
  CHECK_EQ(lcd.pixel({ 2, 2 }), color::red);
}


TEST_CASE(burnin_sprite)
{
  // the background of a sprite is restored at the right place after a shift
  typedef head::burnin_guard<40, 30, 2, 2> guard_type;
  guard_type::config_type cfg;
  cfg.shift_interval = 1U;
  display<way_move> lcd;
  guard_type guard(lcd, cfg);
  guard.init();
  dc d(guard);
  d.cls(color::black);
  d.set_color(color::blue);
  d.box({ 5, 5, 20, 20 });
  {
    sprite::canvas<64, 1> s(guard, 0);
    s.set_color(color::red);
    s.box({ 0, 0, 6, 6 });
    s.render({ 8, 8 });
    for (int i = 0; i < 30; ++i) {
      guard.step();
      s.render({ static_cast<std::int16_t>(6 + i % 8), static_cast<std::int16_t>(7 + i % 5) });
      CHECK_EQ(vic_test::count_pixels(lcd, color::red), 36U);
    }
    guard.step();
    s.hide();
  }
  unsigned errors = 0U;
  for (std::int16_t y = 0; y < 26; ++y) {
    for (std::int16_t x = 0; x < 36; ++x) {
      const color::value_type e = ((x >= 5) && (x < 20) && (y >= 5) && (y < 20)) ? color::blue : color::black;
      errors += (d.pixel_get({ x, y }) != e) ? 1U : 0U;
    }
  }
  CHECK_EQ(errors, 0U);
}


///////////////////////////////////////////////////////////////////////////////
// stages

namespace {

typedef head::burnin_guard<40, 30, 1, 1> stage_guard;

struct stage_log {
  unsigned                calls;
  stage_guard::stage_type stage;
  bool                    enabled;      // state of the display at the call
  std::uint8_t            brightness;
  display<way_offset>*    lcd;
};

void on_stage(stage_guard& guard, stage_guard::stage_type stage, void* arg)
{
  stage_log& log = *static_cast<stage_log*>(arg);
  ++log.calls;
  log.stage      = stage;
  log.enabled    = log.lcd->enable_;
  log.brightness = log.lcd->brightness_;
  CHECK_EQ(guard.stage(), stage);
  dc d(guard);
  d.set_color(color::white);
  d.box({ 0, 0, 5, 5 });      // drawing of the handler
}

} // namespace


TEST_CASE(burnin_stages)
{
  display<way_offset> lcd;
  stage_guard::config_type cfg;
  cfg.dim_after      = 5U;
  cfg.off_after      = 8U;
  cfg.brightness     = 200U;
  cfg.brightness_dim = 20U;
  stage_guard guard(lcd, cfg);
  stage_log   log = { 0U, stage_guard::stage_normal, false, 0U, &lcd };
  guard.set_stage_handler(on_stage, &log);
  guard.init();
  CHECK_EQ(lcd.brightness_, 200U);
  dc d(guard);

  // times, drawing doesn't matter
  for (int i = 1; i <= 20; ++i) {
    d.plot({ 1, 1 }, color::white);
    guard.step();
    CHECK_EQ(guard.stage(), i < 5 ? stage_guard::stage_normal : i < 8 ? stage_guard::stage_dim : stage_guard::stage_off);
    CHECK_EQ(lcd.brightness_, i < 5 ? 200U : 20U);
    CHECK_EQ(lcd.enable_, i < 8);
  }
  CHECK_EQ(log.calls, 2U);
  CHECK_EQ(log.stage, stage_guard::stage_off);
  CHECK(!log.enabled);

  // wake up: the handler draws with the normal brightness before the display is switched on
  guard.wake();
  CHECK_EQ(log.calls, 3U);
  CHECK_EQ(log.stage, stage_guard::stage_normal);
  CHECK(!log.enabled);
  CHECK_EQ(log.brightness, 200U);
  CHECK(lcd.enable_);
  CHECK_EQ(lcd.brightness_, 200U);

  // wake() in time restarts the time
  for (int i = 0; i < 30; ++i) {
    guard.step();
    if (i % 4 == 3) { guard.wake(); }
  }
  CHECK_EQ(guard.stage(), stage_guard::stage_normal);
  CHECK_EQ(log.calls, 3U);

  // brightness set by the application: at once in the normal stage, later in the others
  guard.display_brightness(100U);
  CHECK_EQ(lcd.brightness_, 100U);
  for (int i = 0; i < 5; ++i) { guard.step(); }
  CHECK_EQ(lcd.brightness_, 20U);
  guard.display_brightness(150U);
  CHECK_EQ(lcd.brightness_, 20U);
  guard.display_brightness(10U);
  CHECK_EQ(lcd.brightness_, 10U);       // dimmed is never brighter than normal
  guard.wake();
  CHECK_EQ(lcd.brightness_, 10U);
  guard.display_contrast(33U);
  CHECK_EQ(lcd.contrast_, 33U);

  // init() starts again
  for (int i = 0; i < 10; ++i) { guard.step(); }
  CHECK_EQ(guard.stage(), stage_guard::stage_off);
  guard.init();
  CHECK_EQ(guard.stage(), stage_guard::stage_normal);
}


TEST_CASE(burnin_stages_off_only)
{
  display<way_offset> lcd;
  stage_guard::config_type cfg;
  cfg.dim_after = 0U;
  cfg.off_after = 3U;
  stage_guard guard(lcd, cfg);
  guard.init();
  guard.step();
  guard.step();
  CHECK_EQ(guard.stage(), stage_guard::stage_normal);
  guard.step();
  CHECK_EQ(guard.stage(), stage_guard::stage_off);
  // no shift while it is off
  const vertex_type s = guard.shift();
  for (int i = 0; i < 500; ++i) { guard.step(); }
  CHECK(!(guard.shift() != s));
  // never
  cfg.off_after = 0U;
  stage_guard always(lcd, cfg);
  always.init();
  for (int i = 0; i < 1000; ++i) { always.step(); }
  CHECK_EQ(always.stage(), stage_guard::stage_normal);
}


TEST_CASE(burnin_display_enable)
{
  // off by the application has priority over the stages
  display<way_offset> lcd;
  stage_guard::config_type cfg;
  cfg.dim_after = 2U;
  cfg.off_after = 4U;
  stage_guard guard(lcd, cfg);
  guard.init();
  guard.display_enable(false);
  CHECK(!lcd.enable_);
  for (int i = 0; i < 6; ++i) { guard.step(); CHECK(!lcd.enable_); }
  guard.wake();
  CHECK(!lcd.enable_);
  guard.display_enable(true);
  CHECK(lcd.enable_);
  // off by the stage: the application can't switch it on, but wake()
  for (int i = 0; i < 6; ++i) { guard.step(); }
  guard.display_enable(true);
  CHECK(!lcd.enable_);
  guard.wake();
  CHECK(lcd.enable_);
}


TEST_CASE(burnin_wake_on_draw)
{
  display<way_offset> lcd;
  stage_guard::config_type cfg;
  cfg.dim_after    = 3U;
  cfg.off_after    = 6U;
  cfg.wake_on_draw = true;
  stage_guard guard(lcd, cfg);
  stage_log   log = { 0U, stage_guard::stage_normal, false, 0U, &lcd };
  guard.set_stage_handler(on_stage, &log);
  guard.init();
  dc d(guard);

  // the drawing of the handler is no wake up, a present() without drawing neither
  for (int i = 0; i < 10; ++i) { guard.step(); }
  CHECK_EQ(guard.stage(), stage_guard::stage_off);
  d.present();
  d.plot({ -1, 0 }, color::white);      // nothing visible
  CHECK_EQ(guard.stage(), stage_guard::stage_off);
  CHECK_EQ(log.calls, 2U);

  d.plot({ 1, 1 }, color::white);
  CHECK_EQ(guard.stage(), stage_guard::stage_normal);
  CHECK(lcd.enable_);
  CHECK_EQ(log.calls, 3U);

  // a present lock wakes at its end
  for (int i = 0; i < 4; ++i) { guard.step(); }
  CHECK_EQ(guard.stage(), stage_guard::stage_dim);
  d.present_lock();
  d.plot({ 1, 1 }, color::white);
  CHECK_EQ(guard.stage(), stage_guard::stage_dim);
  d.present_lock(false);
  CHECK_EQ(guard.stage(), stage_guard::stage_normal);

  // one drawing in the normal stage is one wake up, not one for every following step
  guard.step();
  guard.step();
  d.plot({ 1, 1 }, color::white);
  guard.step();
  guard.step();
  CHECK_EQ(guard.stage(), stage_guard::stage_normal);
  guard.step();
  CHECK_EQ(guard.stage(), stage_guard::stage_dim);

  // drawing which is not presented wakes with the next step
  d.present_lock();
  d.plot({ 1, 1 }, color::white);
  guard.step();
  CHECK_EQ(guard.stage(), stage_guard::stage_normal);
  guard.step();
  CHECK_EQ(guard.stage(), stage_guard::stage_normal);
  guard.step();
  CHECK_EQ(guard.stage(), stage_guard::stage_dim);
  d.present_lock(false);
}


TEST_CASE(burnin_wake_on_draw_redraw)
{
  // the redraw handler draws in the dimmed stage, this is no wake up
  typedef head::burnin_guard<40, 30, 2, 2> guard_type;
  display<way_blind> lcd;
  guard_type::config_type cfg;
  cfg.shift_interval = 2U;
  cfg.dim_after      = 5U;
  cfg.wake_on_draw   = true;
  guard_type guard(lcd, cfg);
  static unsigned calls;
  calls = 0U;
  guard.set_redraw_handler([](guard_type& g, void*) {
    ++calls;
    dc c(g);
    c.plot({ 1, 1 }, color::white);
    c.present_lock();
    c.plot({ 2, 2 }, color::white);     // not presented when the handler ends
  });
  guard.init();
  for (int i = 0; i < 30; ++i) {
    guard.step();
    CHECK_EQ(guard.stage(), i < 4 ? guard_type::stage_normal : guard_type::stage_dim);
  }
  CHECK(calls > 10U);
}


TEST_CASE(burnin_text_display)
{
  // a text display gets its text unchanged, there is no shift
  class text : public drv
  {
  public:
    text() : drv(20, 4, 20, 4), chars_(0U), pos_({ -1, -1 }), offsets_(0U), inverse_(false), picture_(false), clears_(0U) { }
    virtual void init() { }
    virtual void shutdown() { }
    virtual const char* version() const { return "text"; }
    virtual bool is_graphic() const { return false; }
    virtual bool set_offset(vertex_type p) { offsets_ += ((p.x != 0) || (p.y != 0)) ? 1U : 0U; return true; }
    unsigned    chars_;
    vertex_type pos_;
    unsigned    offsets_;
    bool        inverse_;
    bool        picture_;
    unsigned    clears_;
  protected:
    virtual void text_set_inverse(bool inverse) { inverse_ = inverse; }
    virtual void picture_mode(bool enable = true) { picture_ = enable; }
    virtual void text_clear_eol()  { clears_ += 1U; }
    virtual void text_clear_sol()  { clears_ += 10U; }
    virtual void text_clear_line() { clears_ += 100U; }
    virtual std::uint16_t text_out(const std::uint8_t* string) { const std::size_t n = std::strlen(reinterpret_cast<const char*>(string)); chars_ += static_cast<unsigned>(n); return static_cast<std::uint16_t>(n); }
    virtual void text_out(std::uint16_t) { ++chars_; }
    virtual void text_set_pos(vertex_type pos) { pos_ = pos; }
  };
  text vfd;
  typedef head::burnin_guard<20, 4, 0, 0> guard_type;
  guard_type::config_type cfg;
  cfg.shift_interval = 1U;
  guard_type guard(vfd, cfg);
  CHECK(!guard.is_graphic());
  guard.init();
  tc t(guard);
  t.set_pos({ 3, 1 });
  t.out(reinterpret_cast<const std::uint8_t*>("abc"));
  CHECK_EQ(vfd.chars_, 3U);
  CHECK((vfd.pos_.x == 3) && (vfd.pos_.y == 1));
  t.out('x');
  CHECK_EQ(vfd.chars_, 4U);
  t.set_inverse();
  CHECK(vfd.inverse_);
  t.clear_eol();
  t.clear_sol();
  t.clear_line();
  CHECK_EQ(vfd.clears_, 111U);
  for (int i = 0; i < 10; ++i) { guard.step(); }
  CHECK_EQ(vfd.offsets_, 0U);
  class access : public guard_type
  {
  public:
    explicit access(drv& head) : guard_type(head) { }
    void picture() { picture_mode(true); }
  };
  access guard3(vfd);
  guard3.picture();
  CHECK(vfd.picture_);
  // also with a border, which makes no sense here
  head::burnin_guard<20, 4, 1, 1>::config_type cfg2;
  cfg2.shift_interval = 1U;
  cfg2.dim_after    = 30U;
  cfg2.wake_on_draw = true;
  head::burnin_guard<20, 4, 1, 1> guard2(vfd, cfg2);
  guard2.init();
  for (int i = 0; i < 40; ++i) { guard2.step(); }
  CHECK_EQ(vfd.offsets_, 0U);
  // text wakes as well
  CHECK_EQ(guard2.stage(), (head::burnin_guard<20, 4, 1, 1>::stage_dim));
  tc t2(guard2);
  t2.out(reinterpret_cast<const std::uint8_t*>("abc"));
  guard2.step();
  CHECK_EQ(guard2.stage(), (head::burnin_guard<20, 4, 1, 1>::stage_normal));
}


///////////////////////////////////////////////////////////////////////////////
// wear map

TEST_CASE(burnin_wear_counts)
{
  // 8 x 8 cells on 40 x 30: the last row has only 6 lines
  typedef head::burnin_guard<40, 30, 0, 0, 8> guard_type;
  CHECK_EQ(guard_type::wear_columns(), 5U);
  CHECK_EQ(guard_type::wear_rows(), 4U);
  CHECK_EQ(guard_type::wear_size(), 80U);
  display<way_move> lcd;
  guard_type::config_type cfg;
  cfg.dim_after  = 0U;
  cfg.brightness = 255U;
  guard_type guard(lcd, cfg);
  guard.init();
  dc d(guard);
  d.cls(color::black);
  d.set_color(color::white);
  d.box({ 0, 0, 8, 8 });                    // cell 0/0 full
  d.box({ 8, 0, 12, 8 });                   // cell 1/0 half
  d.plot({ 16, 0 }, color::white);          // cell 2/0 one pixel
  d.set_color(color::argb(0U, 0U, 0xFFU));
  d.box({ 24, 0, 32, 8 });                  // cell 3/0 blue: worn like white
  d.set_color(color::argb(0x80U, 0x80U, 0x80U));
  d.box({ 32, 0, 40, 8 });                  // cell 4/0 half gray: a quarter of the light
  d.set_color(color::white);
  d.box({ 0, 24, 8, 30 });                  // cell 0/3 full, 6 lines
  d.set_color(color::argb(0x10U, 0x10U, 0x10U));
  d.box({ 8, 24, 16, 30 });                 // cell 1/3 very dark
  const unsigned steps = 64U * 64U;
  lcd.reset_counters();
  for (unsigned i = 0U; i < steps; ++i) { guard.step(); }
  // expected: light * brightness * steps / 2^20
  const double full = 255.0 * 255.0 * 255.0 * steps / 1048576.0;
  const double expected[7] = { full, full / 2.0, full / 64.0, full, full * (128.0 * 128.0) / (255.0 * 255.0), full, full * (16.0 * 16.0) / (255.0 * 255.0) };
  const std::uint32_t measured[7] = { guard.wear(0U, 0U), guard.wear(1U, 0U), guard.wear(2U, 0U), guard.wear(3U, 0U), guard.wear(4U, 0U), guard.wear(0U, 3U), guard.wear(1U, 3U) };
  for (int i = 0; i < 7; ++i) {
    CHECK_MSG((measured[i] > expected[i] * 0.97 - 3.0) && (measured[i] < expected[i] * 1.03 + 3.0), "wear");
  }
  CHECK_EQ(guard.wear(2U, 2U), 0U);
  CHECK_EQ(guard.wear(5U, 0U), 0U);
  CHECK_EQ(guard.wear(0U, 4U), 0U);
  CHECK_EQ(guard.wear_max(), guard.wear(0U, 0U) > guard.wear(3U, 0U) ? guard.wear(0U, 0U) : guard.wear(3U, 0U));
  CHECK_EQ(lcd.pixel_set_count(), 0U);      // only reading

  // a cursor which blinks with the step rate counts half
  std::memset(guard.wear_data(), 0, guard.wear_size());
  for (unsigned i = 0U; i < steps; ++i) {
    d.set_color((i & 1U) ? color::white : color::black);
    d.box({ 0, 0, 8, 8 });
    guard.step();
  }
  CHECK((guard.wear(0U, 0U) > full * 0.48) && (guard.wear(0U, 0U) < full * 0.52));

  // also if it is only one pixel wide
  std::memset(guard.wear_data(), 0, guard.wear_size());
  d.set_color(color::black);
  d.box({ 0, 0, 8, 8 });
  for (unsigned i = 0U; i < steps; ++i) {
    d.set_color((i & 1U) ? color::white : color::black);
    d.box({ 0, 0, 1, 8 });
    guard.step();
  }
  CHECK((guard.wear(0U, 0U) > full * 0.055) && (guard.wear(0U, 0U) < full * 0.07));

  // brightness
  std::memset(guard.wear_data(), 0, guard.wear_size());
  d.set_color(color::white);
  d.box({ 0, 0, 8, 8 });
  guard.display_brightness(51U);
  for (unsigned i = 0U; i < steps; ++i) { guard.step(); }
  CHECK((guard.wear(0U, 0U) > full * 0.195) && (guard.wear(0U, 0U) < full * 0.205));

  // no wear while the display is off
  std::uint32_t store[20];
  std::memcpy(store, guard.wear_data(), sizeof(store));
  guard.display_enable(false);
  for (unsigned i = 0U; i < 100U; ++i) { guard.step(); }
  CHECK(std::memcmp(store, guard.wear_data(), sizeof(store)) == 0);
  guard.display_enable(true);

  // dimmed less, off none
  {
    guard_type::config_type cfg2;
    cfg2.shift_interval = 0U;
    cfg2.dim_after      = 1U;
    cfg2.off_after      = steps + 1U;
    cfg2.brightness     = 255U;
    cfg2.brightness_dim = 51U;
    display<way_move> lcd2;
    guard_type guard2(lcd2, cfg2);
    guard2.init();
    dc d2(guard2);
    d2.cls(color::white);
    for (unsigned i = 0U; i < steps; ++i) { guard2.step(); }
    CHECK_EQ(guard2.stage(), guard_type::stage_dim);
    const std::uint32_t dimmed = guard2.wear(0U, 0U);
    CHECK((dimmed > full * 0.195) && (dimmed < full * 0.205));
    for (unsigned i = 0U; i < 200U; ++i) { guard2.step(); }
    CHECK_EQ(guard2.stage(), guard_type::stage_off);
    CHECK_EQ(guard2.wear(0U, 0U), dimmed);
  }

  // store and restore, the counters stop at the end
  store[0] = 0xFFFFFFFFUL - 20U;
  std::memcpy(guard.wear_data(), store, guard.wear_size());
  CHECK_EQ(guard.wear(0U, 0U), 0xFFFFFFFFUL - 20U);
  guard.display_brightness(255U);
  for (unsigned i = 0U; i < 10U; ++i) { guard.step(); }
  CHECK_EQ(guard.wear(0U, 0U), 0xFFFFFFFFUL);
}


namespace {

// the wear is counted at the position on the glass: all positions of a shifted line get their part
template<way_type Way>
void wear_shifted()
{
  typedef head::burnin_guard<40, 30, 2, 2, 1> guard_type;     // one counter per pixel
  display<Way> lcd;
  typename guard_type::config_type cfg;
  cfg.shift_interval = 1U;
  cfg.dim_after      = 0U;
  cfg.brightness     = 255U;
  guard_type guard(lcd, cfg);
  guard.init();
  dc d(guard);
  d.cls(color::black);
  d.plot({ 0, 0 }, color::white);
  d.plot({ 35, 25 }, color::white);
  for (int i = 0; i < 50 * 8; ++i) {
    std::uint32_t old[25];
    for (std::uint16_t k = 0U; k < 25U; ++k) { old[k] = guard.wear(k % 5U, k / 5U); }
    guard.step();
    const std::uint16_t now = static_cast<std::uint16_t>((guard.shift().y + 2) * 5 + guard.shift().x + 2);
    for (std::uint16_t k = 0U; k < 25U; ++k) { CHECK_EQ(guard.wear(k % 5U, k / 5U) != old[k], k == now); }
  }
  // 25 positions, each one 16 times, every step counts 15 or 16
  for (std::uint16_t y = 0U; y < 30U; ++y) {
    for (std::uint16_t x = 0U; x < 40U; ++x) {
      const bool hit = ((x < 5U) && (y < 5U)) || ((x >= 35U) && (y >= 25U));
      CHECK_MSG(hit ? ((guard.wear(x, y) >= 16U * 15U) && (guard.wear(x, y) <= 16U * 16U)) : (guard.wear(x, y) == 0U), "wear position");
    }
  }
}

} // namespace


TEST_CASE(burnin_wear_shifted)
{
  wear_shifted<way_offset>();
  wear_shifted<way_offset_y>();
  wear_shifted<way_move>();
}


TEST_CASE(burnin_wear_off)
{
  // no wear map: no RAM. With one: exactly its counters
  typedef head::burnin_guard<128, 64, 2, 2>    without_type;
  typedef head::burnin_guard<128, 64, 2, 2, 8> with_type;
  CHECK_EQ(with_type::wear_size(), 512U);
  CHECK_EQ(sizeof(with_type) - sizeof(without_type), 512U);
  std::printf("burnin_guard: %u bytes\n", static_cast<unsigned>(sizeof(without_type)));
  // a write only display has no wear map
  display<way_blind> lcd;
  head::burnin_guard<40, 30, 0, 0, 8> guard(lcd);
  guard.init();
  dc d(guard);
  d.cls(color::white);
  for (int i = 0; i < 100; ++i) { guard.step(); }
  CHECK_EQ(guard.wear_max(), 0U);
}
