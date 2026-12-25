///////////////////////////////////////////////////////////////////////////////
// vic unit tests - place() and show() of the widgets bargauge, battery, checkbox, progress, signal, slider, svg
// and switch
///////////////////////////////////////////////////////////////////////////////

#include "vic_test.h"
#include "helpers.h"
#include "io_stub.h"
#include "widget_place.h"

#include "widget/bargauge.h"
#include "widget/battery.h"
#include "widget/checkbox.h"
#include "widget/progress.h"
#include "widget/signal.h"
#include "widget/slider.h"
#include "widget/svg.h"
#include "widget/switch.h"
#include "font/LCD_6x8.h"
#include "head/memory.h"

using namespace vic;


namespace {

typedef head::memory<200U, 120U> place_head_type;

font::LCD_6x8 place_font;

const rect_type PLACE_LARGE = { 20, 30, 180, 100 };

const char PLACE_SVG_SQUARE[] = "<svg viewBox=\"0 0 10 10\"><path d=\"M0 0H10V10H0z\"/></svg>";
const char PLACE_SVG_HALF[]   = "<svg viewBox=\"0 0 10 10\"><path d=\"M0 0H5V10H0z\"/></svg>";


// the first and the last vertex at which a widget is found: two corners of its hit area. False if it is hidden
bool hit_corners(widget::base& w, vertex_type& first, vertex_type& last)
{
  bool found = false;
  for (std::int16_t y = 0; y < 120; ++y) {
    for (std::int16_t x = 0; x < 200; ++x) {
      if (w.find({ x, y }) == &w) {
        if (!found) {
          first = { x, y };
          found = true;
        }
        last = { x, y };
      }
    }
  }
  return found;
}


// number of pixels of a color in a column
std::size_t column_pixels(const place_head_type& h, std::int16_t x, color::value_type c)
{
  std::size_t cnt = 0U;
  for (std::int16_t y = 0; y < 120; ++y) {
    cnt += (h.pixel({ x, y }) == c) ? 1U : 0U;
  }
  return cnt;
}


// number of pixels of a color in a row
std::size_t row_pixels(const place_head_type& h, std::int16_t y, color::value_type c)
{
  std::size_t cnt = 0U;
  for (std::int16_t x = 0; x < 200; ++x) {
    cnt += (h.pixel({ x, y }) == c) ? 1U : 0U;
  }
  return cnt;
}


// what makes a bar gauge draw. The markers are sprites, which restore what is below them: they end at the two ends
// of the scale, 'flip' swaps the ends
struct bargauge_exercise {
  bool flip;
  explicit bargauge_exercise(bool f) : flip(f) { }
  void operator()(widget::bargauge<>& b) const
  {
    b.set_value(0U, 1000);
    b.set_value(1U, 1000);
    b.set_value(0U, -1000);
    b.set_value(0U, 37);
    b.set_range(-50, 50);
    b.set_value(0U, 50);
    b.redraw();
    b.set_range(0, 100);
    b.set_value(0U, flip ? 100 : 0);
    b.set_value(1U, flip ? 0 : 100);
  }
};


// what makes a battery draw
struct battery_exercise {
  bool charging;
  explicit battery_exercise(bool c) : charging(c) { }
  void operator()(widget::battery& b) const
  {
    b.set_level(100U);
    b.set_charging(true);
    b.set_level(0U);
    b.set_level(10U);                 // low level color
    b.set_color(color::cyan);
    b.set_charging(false);
    b.set_level(55U);
    b.set_color(color::green);
    b.redraw();
    b.set_level(100U);
    b.set_charging(charging);
  }
};


// what makes a checkbox draw: the state, a tap at both ends of its hit area, the focus and ENTER
struct checkbox_exercise {
  void operator()(widget::checkbox& c) const
  {
    c.set_checked(false);
    c.set_checked(true);
    c.toggle();
    vertex_type first = { 0, 0 }, last = { 0, 0 };
    if (hit_corners(c, first, last)) {
      widget::base::event(first, widget::event_tap);
      widget::base::event(last,  widget::event_tap);
      widget::base::event(last,  widget::event_down);
    }
    widget::base::focus(widget::event_next);    // takes the focus: the ring
    widget::base::focus(widget::event_tap);     // ENTER toggles
    c.redraw();
    c.set_checked(true);
  }
};


// what makes a progress bar draw
struct progress_exercise {
  void operator()(widget::progress& p) const
  {
    p.set_pos(1000);
    p.set_pos(-1000);
    p.set_pos(40);
    p.set_step(25);
    p.step_it();
    p.set_range(-10, 10);
    p.set_pos(10);
    p.reset();
    p.set_color(color::yellow);
    p.set_range(0, 100);
    p.set_color(color::red);
    p.redraw();
    p.set_pos(100);
  }
};


// what makes a signal symbol draw, with and without anti aliasing
struct signal_exercise {
  bool aa;
  explicit signal_exercise(bool a) : aa(a) { }
  void operator()(widget::signal& s) const
  {
    s.anti_aliasing_enable(aa);
    s.set_level(100U);
    s.set_level(0U);
    s.set_level(30U);
    s.set_color(color::cyan);
    s.set_level(200U);
    s.set_color(color::white);
    s.redraw();
  }
};


// what makes a slider draw: values, events at both ends of its hit area, the focus and its steps
struct slider_exercise {
  bool upper;   // the knob ends at the upper end of the range
  bool aa;
  slider_exercise(bool u, bool a) : upper(u), aa(a) { }
  void operator()(widget::slider& s) const
  {
    s.anti_aliasing_enable(aa);
    s.set_value(1000);
    s.set_value(-1000);
    s.set_range(-20, 20);
    s.set_value(20);
    s.set_range(0, 100);
    vertex_type first = { 0, 0 }, last = { 0, 0 };
    if (hit_corners(s, first, last)) {
      widget::base::event(last,  widget::event_down);
      widget::base::event(first, widget::event_tap);
      widget::base::event(last,  widget::event_tap);
      widget::base::event(first, widget::event_down);
    }
    widget::base::focus(widget::event_next);    // takes the focus: the frame
    widget::base::focus(widget::event_next);    // a step up
    widget::base::focus(widget::event_prev);    // a step down
    s.redraw();
    s.set_value(upper ? 100 : 0);
  }
};


// what makes an SVG widget draw
struct svg_exercise {
  void operator()(widget::svg<>& s) const
  {
    s.set_color(color::green);
    s.set_document(PLACE_SVG_HALF, sizeof(PLACE_SVG_HALF) - 1U);
    s.set_color(color::none);
    s.set_document(nullptr, 0U);
    s.set_document(PLACE_SVG_SQUARE, sizeof(PLACE_SVG_SQUARE) - 1U);
    s.set_color(color::red);
    s.redraw();
  }
};


// what makes a switch draw: the state, a tap at both ends of its hit area, the focus and ENTER
struct toggle_exercise {
  bool on;
  bool aa;
  toggle_exercise(bool o, bool a) : on(o), aa(a) { }
  void operator()(widget::toggle& t) const
  {
    t.anti_aliasing_enable(aa);
    t.set_state(true);
    t.toggle_state();
    vertex_type first = { 0, 0 }, last = { 0, 0 };
    if (hit_corners(t, first, last)) {
      widget::base::event(first, widget::event_tap);
      widget::base::event(last,  widget::event_tap);
      widget::base::event(last,  widget::event_down);
    }
    widget::base::focus(widget::event_next);    // takes the focus: the border
    widget::base::focus(widget::event_tap);     // ENTER toggles
    t.redraw();
    t.set_state(on);
  }
};

} // namespace


TEST_CASE(widget_place_bargauge)
{
  static const widget::bargauge<>::marker_type markers[] = { { color::white,  widget::bargauge<>::side_before, 4U },
                                                             { color::yellow, widget::bargauge<>::side_after,  3U } };
  {
    // horizontal, the plain strip: 80 x 14, a strip of 4 pixel
    place_head_type h;
    const widget::bargauge<>::config_type cfg = { { 0, 0 }, 80U, 14U, widget::bargauge<>::left_to_right, 4U, 0, 100, nullptr, 0U, 0U,
                                                  markers, 2U, color::none, color::gray, color::red, color::black };
    widget::bargauge<> b(h, cfg);
    CHECK_PLACE(h, b, (rect_type{ 7, 5, 37, 12 }), PLACE_LARGE, bargauge_exercise(false));
    CHECK_PLACE(h, b, (rect_type{ 7, 5, 37, 12 }), PLACE_LARGE, bargauge_exercise(true));
    CHECK_PLACE_TINY(h, b, true, bargauge_exercise(false));
    CHECK_PLACE_TINY(h, b, true, bargauge_exercise(true));

    // 160 x 70 is 5 times the size across: a strip of 20 pixel. The markers are scaled to 20 and 15 pixel, their
    // sprites of 32 pixels limit them to 5. The strip is 4 pixel shorter at both ends, the reach of the markers
    vic_test::place_ground(h);
    b.place(PLACE_LARGE);
    b.init();
    b.set_value(0U, 0);
    b.set_value(1U, 100);
    CHECK_EQ(vic_test::count_pixels(h, color::gray), 152U * 20U);
    CHECK_EQ(h.pixel({ 24, 55 }), color::gray);
    CHECK_EQ(h.pixel({ 23, 55 }), color::black);
    CHECK_EQ(h.pixel({ 175, 74 }), color::gray);
    CHECK_EQ(h.pixel({ 176, 74 }), color::black);
    CHECK_EQ(vic_test::count_pixels(h, color::white), 25U);
    CHECK_EQ(vic_test::count_pixels(h, color::yellow), 25U);
    CHECK_EQ(h.pixel({ 24, 54 }), color::white);      // the tips, at the ends of the strip
    CHECK_EQ(h.pixel({ 20, 50 }), color::white);      // the base of the marker ends at the edge of the place
    CHECK_EQ(h.pixel({ 175, 75 }), color::yellow);
    CHECK_EQ(h.pixel({ 179, 79 }), color::yellow);

    // 30 x 7 is half the size across: a strip of 2 pixel, markers of 2 pixel, the strip is 1 pixel shorter at
    // both ends
    vic_test::place_ground(h);
    b.place({ 7, 5, 37, 12 });
    b.init();
    CHECK_EQ(vic_test::count_pixels(h, color::gray), 28U * 2U);
    CHECK_EQ(vic_test::count_pixels(h, color::white), 4U);
    CHECK_EQ(vic_test::count_pixels(h, color::yellow), 4U);

    // the same place again: nothing drifts
    vic_test::place_ground(h);
    b.place(PLACE_LARGE);
    b.place(PLACE_LARGE);
    b.init();
    CHECK_EQ(vic_test::count_pixels(h, color::gray), 152U * 20U);
    CHECK_EQ(vic_test::count_pixels(h, color::white), 25U);

    // a place which is short and high: the markers are limited to the length of the strip as well
    vic_test::place_ground(h);
    b.place({ 30, 10, 34, 60 });
    b.init();
    bargauge_exercise(false)(b);
    CHECK_EQ(vic_test::place_drawn(h, { 30, 10, 34, 60 }, false), 0U);
    CHECK_EQ(vic_test::count_pixels(h, color::white), 4U);
    CHECK_EQ(vic_test::count_pixels(h, color::yellow), 4U);
  }
  {
    // vertical with bands, ticks and the fill bar, no background color
    place_head_type h;
    static const widget::band_type bands[] = { { 0, 20, color::red }, { 20, 100, color::green } };
    const widget::bargauge<>::config_type cfg = { { 0, 0 }, 14U, 80U, widget::bargauge<>::bottom_to_top, 4U, 0, 100, bands, 2U, 6U,
                                                  markers, 2U, color::blue, color::gray, color::cyan, color::none };
    widget::bargauge<> b(h, cfg);
    CHECK_PLACE(h, b, (rect_type{ 7, 5, 14, 29 }), PLACE_LARGE, bargauge_exercise(false));
    CHECK_PLACE(h, b, (rect_type{ 7, 5, 14, 29 }), PLACE_LARGE, bargauge_exercise(true));
    CHECK_PLACE_TINY(h, b, true, bargauge_exercise(true));

    // the application draws over a hidden widget: when it is shown again, its markers restore nothing of the
    // background they were drawn on before
    vic_test::place_ground(h);
    b.place(PLACE_LARGE);
    b.init();
    b.show(false);
    b.init();
    dc d(h);
    d.set_color(color::magenta);
    d.box({ 0, 0, 200, 120 });
    b.show(true);
    b.init();
    bargauge_exercise(false)(b);
    CHECK_EQ(vic_test::count_pixels(h, vic_test::PLACE_GROUND), 0U);
  }
}


TEST_CASE(widget_place_battery)
{
  {
    place_head_type h;
    const widget::battery::config_type cfg = { { 0, 0 }, 24U, 11U, widget::battery::left_to_right, 0U, 20U,
                                               color::green, color::red, color::white, color::yellow, color::black };
    widget::battery b(h, cfg);
    CHECK_PLACE(h, b, (rect_type{ 7, 5, 21, 12 }), PLACE_LARGE, battery_exercise(true));
    CHECK_PLACE(h, b, (rect_type{ 7, 5, 21, 12 }), PLACE_LARGE, battery_exercise(false));
    CHECK_PLACE_TINY(h, b, true, battery_exercise(true));

    // the battery takes the complete place: 160 x 70, the terminal is 14 pixel long (a fifth of 70)
    vic_test::place_ground(h);
    b.place(PLACE_LARGE);
    b.init();
    b.set_charging(false);
    b.set_level(100U);
    CHECK_EQ(h.pixel({ 20, 65 }), color::white);      // outline
    CHECK_EQ(h.pixel({ 165, 65 }), color::white);
    CHECK_EQ(h.pixel({ 179, 65 }), color::white);     // terminal
    CHECK_EQ(h.pixel({ 100, 30 }), color::white);
    CHECK_EQ(h.pixel({ 100, 99 }), color::white);
    CHECK_EQ(vic_test::count_pixels(h, color::green), 142U * 66U);

    // a level which is set while the widget is hidden is drawn when it is shown again
    b.show(false);
    b.set_level(0U);
    CHECK_EQ(vic_test::count_pixels(h, color::green), 142U * 66U);
    b.show(true);
    b.init();
    CHECK_EQ(vic_test::count_pixels(h, color::green), 0U);

    // a place which is shorter than the terminal of its height
    vic_test::place_ground(h);
    b.place({ 30, 10, 33, 110 });
    b.init();
    battery_exercise(true)(b);
    CHECK_EQ(vic_test::place_drawn(h, { 30, 10, 33, 110 }, false), 0U);
    CHECK(vic_test::place_drawn(h, { 30, 10, 33, 110 }, true) > 0U);
  }
  {
    // upright, with blocks, no background color
    place_head_type h;
    const widget::battery::config_type cfg = { { 0, 0 }, 11U, 24U, widget::battery::bottom_to_top, 4U, 0U,
                                               color::green, color::red, color::white, color::yellow, color::none };
    widget::battery b(h, cfg);
    CHECK_PLACE(h, b, (rect_type{ 7, 5, 14, 19 }), PLACE_LARGE, battery_exercise(true));
    CHECK_PLACE_TINY(h, b, true, battery_exercise(false));
  }
}


TEST_CASE(widget_place_checkbox)
{
  {
    place_head_type h;
    const widget::checkbox::config_type cfg = { { 0, 0 }, 12U, &place_font, "A caption which is far too long for the place of this checkbox",
                                                color::white, color::green, color::gray, color::blue };
    widget::checkbox c(h, cfg);
    CHECK_PLACE(h, c, (rect_type{ 7, 5, 47, 15 }), PLACE_LARGE, checkbox_exercise());
    CHECK_PLACE_TINY(h, c, false, checkbox_exercise());

    // the box takes the height of the place, the caption the room at its right
    vic_test::place_ground(h);
    c.place(PLACE_LARGE);
    c.init();
    CHECK_EQ(h.pixel({ 20, 30 }), color::blue);       // the border of the box, 70 x 70
    CHECK_EQ(h.pixel({ 89, 99 }), color::blue);
    CHECK_EQ(vic_test::count_pixels(h, color::blue), 4U * 69U);
    CHECK_EQ(h.pixel({ 90, 65 }), vic_test::PLACE_GROUND);
    CHECK(vic_test::count_pixels(h, color::white) > 0U);          // the caption, cut
    CHECK(vic_test::place_drawn(h, { 94, 30, 180, 100 }, true) > 0U);
    CHECK(c.find({ 179, 65 }) == &c);                 // the hit area is the place
    CHECK(c.find({ 180, 65 }) == nullptr);

    // a place which is higher than wide: the box is centered in the height
    vic_test::place_ground(h);
    c.place({ 30, 10, 50, 110 });
    c.init();
    CHECK_EQ(h.pixel({ 30, 50 }), color::blue);
    CHECK_EQ(h.pixel({ 49, 69 }), color::blue);
    CHECK_EQ(vic_test::place_drawn(h, { 30, 50, 50, 70 }, false), 0U);
  }
  {
    // no caption
    place_head_type h;
    const widget::checkbox::config_type cfg = { { 0, 0 }, 12U, &place_font, nullptr, color::white, color::green, color::gray, color::none };
    widget::checkbox c(h, cfg);
    CHECK_PLACE(h, c, (rect_type{ 7, 5, 15, 13 }), PLACE_LARGE, checkbox_exercise());
    CHECK_PLACE_TINY(h, c, true, checkbox_exercise());
  }
}


TEST_CASE(widget_place_progress)
{
  {
    place_head_type h;
    const widget::progress::config_type cfg = { { 0, 0 }, 20U, 5U, widget::progress::left_to_right, 0, 100,
                                                color::red, color::darkgray, color::white };
    widget::progress p(h, cfg);
    CHECK_PLACE(h, p, (rect_type{ 7, 5, 15, 9 }), PLACE_LARGE, progress_exercise());
    CHECK_PLACE_TINY(h, p, true, progress_exercise());

    // the bar takes the complete place inside the border
    vic_test::place_ground(h);
    p.place(PLACE_LARGE);
    p.init();
    p.set_pos(100);
    CHECK_EQ(vic_test::count_pixels(h, color::red), 158U * 68U);
    CHECK_EQ(vic_test::count_pixels(h, color::white), 2U * 160U + 2U * 68U);
    p.set_pos(50);
    CHECK_EQ(vic_test::count_pixels(h, color::red), 79U * 68U);

    // a position which is set while the widget is hidden is drawn when it is shown again
    p.show(false);
    p.set_pos(0);
    p.set_step(1);
    p.step_it();
    CHECK_EQ(p.get_pos(), 1);
    p.set_pos(100);
    CHECK_EQ(vic_test::count_pixels(h, color::red), 79U * 68U);
    p.show(true);
    p.init();
    CHECK_EQ(vic_test::count_pixels(h, color::red), 158U * 68U);
  }
  {
    // vertical, no border, no background color
    place_head_type h;
    const widget::progress::config_type cfg = { { 0, 0 }, 5U, 20U, widget::progress::top_to_bottom, 0, 100,
                                                color::red, color::none, color::none };
    widget::progress p(h, cfg);
    CHECK_PLACE(h, p, (rect_type{ 7, 5, 9, 13 }), PLACE_LARGE, progress_exercise());
    CHECK_PLACE_TINY(h, p, true, progress_exercise());
  }
}


TEST_CASE(widget_place_signal)
{
  {
    // the fan
    place_head_type h;
    const widget::signal::config_type cfg = { { 0, 0 }, 22U, 16U, widget::signal::wifi, 4U, color::white, color::gray, color::black };
    widget::signal s(h, cfg);
    CHECK_PLACE(h, s, (rect_type{ 7, 5, 18, 13 }), PLACE_LARGE, signal_exercise(false));
    CHECK_PLACE(h, s, (rect_type{ 7, 5, 18, 13 }), PLACE_LARGE, signal_exercise(true));
    CHECK_PLACE(h, s, (rect_type{ 7, 5, 14, 25 }), (rect_type{ 20, 10, 180, 110 }), signal_exercise(true));
    CHECK_PLACE_TINY(h, s, true, signal_exercise(false));
    CHECK_PLACE_TINY(h, s, true, signal_exercise(true));

    // the fan takes its size from the place: 160 x 70 gives a radius of 60 and a dot of 9, its center is at y = 90
    s.anti_aliasing_enable(false);
    vic_test::place_ground(h);
    s.place(PLACE_LARGE);
    s.init();
    s.set_level(100U);
    CHECK_EQ(h.pixel({ 99, 31 }), color::white);      // the top of the outer arc
    CHECK_EQ(h.pixel({ 99, 99 }), color::white);      // the bottom of the dot
    CHECK_EQ(h.pixel({ 99, 90 }), color::white);      // its center
    CHECK_EQ(h.pixel({ 99, 80 }), color::black);      // the gap above the dot
  }
  {
    // the bars, no background color, the elements which are not lit are not drawn
    place_head_type h;
    const widget::signal::config_type cfg = { { 0, 0 }, 22U, 16U, widget::signal::cell, 4U, color::white, color::none, color::none };
    widget::signal s(h, cfg);
    CHECK_PLACE(h, s, (rect_type{ 7, 5, 15, 11 }), PLACE_LARGE, signal_exercise(false));
    CHECK_PLACE_TINY(h, s, true, signal_exercise(false));

    // the bars take the complete place: the last one is as high as the place and ends at its right edge
    vic_test::place_ground(h);
    s.place(PLACE_LARGE);
    s.init();
    s.set_level(100U);
    CHECK_EQ(h.pixel({ 179, 30 }), color::white);
    CHECK_EQ(h.pixel({ 20, 99 }), color::white);
    CHECK_EQ(column_pixels(h, 179, color::white), 70U);
    CHECK_EQ(column_pixels(h, 20, color::white), 18U);
  }
}


TEST_CASE(widget_place_slider)
{
  {
    // horizontal: 100 x 16, a track of 4 pixel and a knob with a radius of 6
    place_head_type h;
    const widget::slider::config_type cfg = { { 0, 0 }, 100U, 16U, widget::slider::horizontal, 0, 100, 4U, 6U,
                                              color::gray, color::green, color::white, color::black };
    widget::slider s(h, cfg);
    CHECK_PLACE(h, s, (rect_type{ 7, 5, 31, 12 }), PLACE_LARGE, slider_exercise(false, false));
    CHECK_PLACE(h, s, (rect_type{ 7, 5, 31, 12 }), PLACE_LARGE, slider_exercise(true, true));
    CHECK_PLACE_TINY(h, s, true, slider_exercise(false, true));
    CHECK_PLACE_TINY(h, s, true, slider_exercise(true, false));
  }
  {
    place_head_type h;
    const widget::slider::config_type cfg = { { 0, 0 }, 100U, 16U, widget::slider::horizontal, 0, 100, 4U, 6U,
                                              color::gray, color::green, color::white, color::black };
    widget::slider s(h, cfg);

    // 160 x 70: the track is scaled to 18 pixel (4 * 70 / 16), the radius of the knob to 26 (6 * 70 / 16)
    vic_test::place_ground(h);
    s.place(PLACE_LARGE);
    s.init();
    CHECK_EQ(column_pixels(h, 100, color::gray), 18U);
    CHECK_EQ(column_pixels(h, 46, color::white), 53U);      // the knob at the lower end, its center
    CHECK_EQ(row_pixels(h, 65, color::white), 53U);
    CHECK_EQ(h.pixel({ 20, 65 }), color::white);
    s.set_value(100);
    CHECK_EQ(column_pixels(h, 100, color::green), 18U);     // the filled track
    CHECK_EQ(column_pixels(h, 153, color::white), 53U);     // the knob at the upper end
    CHECK_EQ(h.pixel({ 179, 65 }), color::white);

    // back at the size of the configuration: the values of the configuration, nothing drifts
    vic_test::place_ground(h);
    s.place({ 10, 10, 110, 26 });
    s.init();
    CHECK_EQ(column_pixels(h, 60, color::green), 4U);
    CHECK_EQ(column_pixels(h, 103, color::white), 13U);

    // a place which is too flat for the knob: the knob is limited to the height
    vic_test::place_ground(h);
    s.place({ 10, 10, 110, 15 });
    s.init();
    CHECK_EQ(column_pixels(h, 60, color::green), 1U);
    CHECK_EQ(column_pixels(h, 107, color::white), 5U);
  }
  {
    // vertical, no fill color
    place_head_type h;
    const widget::slider::config_type cfg = { { 0, 0 }, 16U, 100U, widget::slider::vertical, 0, 100, 4U, 6U,
                                              color::gray, color::none, color::white, color::black };
    widget::slider s(h, cfg);
    CHECK_PLACE(h, s, (rect_type{ 7, 5, 14, 29 }), PLACE_LARGE, slider_exercise(false, false));
    CHECK_PLACE(h, s, (rect_type{ 7, 5, 14, 29 }), PLACE_LARGE, slider_exercise(true, true));
    CHECK_PLACE_TINY(h, s, true, slider_exercise(true, true));
  }
}


TEST_CASE(widget_place_svg)
{
  {
    place_head_type h;
    const widget::svg<>::config_type cfg = { { 0, 0 }, 10U, 10U, PLACE_SVG_SQUARE, sizeof(PLACE_SVG_SQUARE) - 1U, color::red, color::black };
    widget::svg<> s(h, cfg);
    CHECK_PLACE(h, s, (rect_type{ 7, 5, 15, 13 }), PLACE_LARGE, svg_exercise());
    CHECK_PLACE_TINY(h, s, true, svg_exercise());

    // the document is fitted and centered into the place: a square of 70 x 70 in 160 x 70
    vic_test::place_ground(h);
    s.place(PLACE_LARGE);
    s.init();
    CHECK_EQ(s.result(), ::svg::complete);
    CHECK_EQ(vic_test::count_pixels(h, color::red), 70U * 70U);
    CHECK_EQ(h.pixel({ 65, 30 }), color::red);
    CHECK_EQ(h.pixel({ 134, 99 }), color::red);
    CHECK_EQ(h.pixel({ 64, 30 }), color::black);
    CHECK_EQ(h.pixel({ 135, 99 }), color::black);
  }
  {
    // no background color
    place_head_type h;
    const widget::svg<>::config_type cfg = { { 0, 0 }, 10U, 10U, PLACE_SVG_SQUARE, sizeof(PLACE_SVG_SQUARE) - 1U, color::red, color::none };
    widget::svg<> s(h, cfg);
    CHECK_PLACE(h, s, (rect_type{ 7, 5, 12, 21 }), PLACE_LARGE, svg_exercise());
    CHECK_PLACE_TINY(h, s, true, svg_exercise());
  }
}


TEST_CASE(widget_place_switch)
{
  place_head_type h;
  const widget::toggle::config_type cfg = { { 0, 0 }, 30U, 14U, color::green, color::gray, color::white, color::blue };
  widget::toggle t(h, cfg);
  CHECK_PLACE(h, t, (rect_type{ 7, 5, 19, 11 }), PLACE_LARGE, toggle_exercise(false, false));
  CHECK_PLACE(h, t, (rect_type{ 7, 5, 19, 11 }), PLACE_LARGE, toggle_exercise(true, true));
  // a place which is higher than wide
  CHECK_PLACE(h, t, (rect_type{ 7, 5, 13, 17 }), (rect_type{ 20, 10, 60, 110 }), toggle_exercise(true, false));
  CHECK_PLACE(h, t, (rect_type{ 7, 5, 13, 17 }), (rect_type{ 20, 10, 60, 110 }), toggle_exercise(false, true));
  CHECK_PLACE_TINY(h, t, true, toggle_exercise(false, false));
  CHECK_PLACE_TINY(h, t, true, toggle_exercise(true, true));

  // the knob takes its size from the height of the place: 160 x 70 gives a radius of 33 (70 / 2 - 2)
  t.anti_aliasing_enable(false);
  t.show(false);          // drops the focus of the exercise
  widget::base::focus(widget::event_next);
  t.show(true);
  t.set_state(false);
  vic_test::place_ground(h);
  t.place(PLACE_LARGE);
  t.init();
  CHECK_EQ(column_pixels(h, 55, color::white), 67U);      // the knob at the left, its center
  CHECK_EQ(row_pixels(h, 65, color::white), 67U);
  CHECK_EQ(h.pixel({ 22, 65 }), color::white);
  CHECK_EQ(h.pixel({ 21, 65 }), color::gray);
  CHECK_EQ(h.pixel({ 20, 65 }), color::blue);             // the border
  t.set_state(true);
  CHECK_EQ(column_pixels(h, 144, color::white), 67U);     // the knob at the right
  CHECK_EQ(h.pixel({ 177, 65 }), color::white);
  CHECK_EQ(h.pixel({ 178, 65 }), color::green);
  CHECK_EQ(h.pixel({ 179, 65 }), color::blue);

  // a state which is set while the widget is hidden is drawn when it is shown again
  t.show(false);
  t.set_state(false);
  CHECK_EQ(h.pixel({ 178, 65 }), color::green);
  t.show(true);
  t.init();
  CHECK_EQ(h.pixel({ 178, 65 }), color::gray);
}
