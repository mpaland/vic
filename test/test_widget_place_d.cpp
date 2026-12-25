///////////////////////////////////////////////////////////////////////////////
// vic unit tests - place() and show() of the widgets arc, compass, gauge, led, spinner, textbox, vumeter and image
///////////////////////////////////////////////////////////////////////////////

#include "vic_test.h"
#include "helpers.h"
#include "io_stub.h"

// the same decoders of the image files as in test_widget.cpp: all test files must see the same vicpic::any
#include "vic_cfg.h"
#undef VICPIC_DISABLE_SUPPORT_JPEG
#undef VICPIC_DISABLE_SUPPORT_PNG
#undef VICPIC_DISABLE_SUPPORT_BMP
#undef VICPIC_DISABLE_SUPPORT_ICO
#undef VICPIC_DISABLE_SUPPORT_GIF

#include "widget_place.h"

#include "widget/arc.h"
#include "widget/compass.h"
#include "widget/gauge.h"
#include "widget/led.h"
#include "widget/spinner.h"
#include "widget/textbox.h"
#include "widget/vumeter.h"
#include "widget/image.h"
#include "font/LCD_6x8.h"
#include "head/memory.h"

using namespace vic;


namespace {

typedef head::memory<200U, 120U> place_head_type;
typedef widget::gauge<1024U>     place_gauge_type;

font::LCD_6x8 place_font;

const rect_type PLACE_LARGE = { 20, 30, 180, 100 };


// number of pixels of a color in a row, from x0 to x1 (exclusive)
std::size_t row_count(const place_head_type& h, std::int16_t y, std::int16_t x0, std::int16_t x1, color::value_type c)
{
  std::size_t cnt = 0U;
  for (std::int16_t x = x0; x < x1; ++x) {
    if (h.pixel({ x, y }) == c) {
      ++cnt;
    }
  }
  return cnt;
}


// what makes an arc draw: the delta and the full redraw, without and with anti aliasing
struct arc_exercise {
  void operator()(widget::arc& a) const
  {
    a.set_value(100);
    a.set_value(0);
    a.set_value(37);
    a.set_color(color::yellow);
    a.anti_aliasing_enable(true);
    a.set_value(90);
    a.set_value(10);
    a.set_range(0, 50);
    a.set_value(50);
    a.anti_aliasing_enable(false);
    a.set_range(0, 100);
    a.set_value(60);
    a.redraw();
  }
};


// what makes a spinner draw: more steps than a turn has
struct spinner_exercise {
  void operator()(widget::spinner& s) const
  {
    for (int i = 0; i < 20; ++i) {
      s.step();
    }
    s.set_pos(123);
    s.anti_aliasing_enable(true);
    for (int i = 0; i < 20; ++i) {
      s.step();
    }
    s.anti_aliasing_enable(false);
    s.redraw();
  }
};


struct led_exercise {
  void operator()(widget::led& l) const
  {
    l.set_state(true);
    l.toggle();
    l.set_color(color::red, color::brown);
    l.anti_aliasing_enable(true);
    l.toggle();
    l.anti_aliasing_enable(false);
    l.redraw();
  }
};


// the rose at many headings, without and with anti aliasing
struct compass_exercise {
  void operator()(widget::compass& c) const
  {
    for (std::int16_t a = 0; a < 360; a = static_cast<std::int16_t>(a + 23)) {
      c.set_heading(a);
    }
    c.anti_aliasing_enable(true);
    for (std::int16_t a = 0; a < 360; a = static_cast<std::int16_t>(a + 23)) {
      c.set_heading(a);
    }
    c.anti_aliasing_enable(false);
    c.set_heading(215);
    c.redraw();
  }
};


// the needle over the complete scale, without and with anti aliasing of the scale
struct gauge_exercise {
  void operator()(place_gauge_type& g) const
  {
    for (std::int16_t v = 0; v <= 3000; v = static_cast<std::int16_t>(v + 250)) {
      g.set_value(v);
    }
    g.anti_aliasing_enable(true);
    for (std::int16_t v = 3000; v >= 0; v = static_cast<std::int16_t>(v - 250)) {
      g.set_value(v);
    }
    g.set_range(0, 100);
    g.set_value(100);
    g.anti_aliasing_enable(false);
    g.set_range(0, 3000);
    g.set_value(2100);
    g.redraw();
  }
};


const char* const TEXTBOX_TEXT = "The quick brown fox jumps over the lazy dog.\nSecond \a40E0FFparagraph\aFFFFFF with a "
                                 "Donaudampfschifffahrtsgesellschaftskapitaen who is far too wide for a small place.";

struct textbox_exercise {
  void operator()(widget::textbox& t) const
  {
    (void)t.set_text(TEXTBOX_TEXT);
    t.scroll(1);
    t.scroll(3);
    t.set_first_line(1U);
    t.set_color(color::yellow);
    (void)t.set_text(nullptr);
    (void)t.set_text("Hi\nthere");
    t.redraw();
  }
};


struct vumeter_exercise {
  void operator()(widget::vumeter& v) const
  {
    v.set_value(100);
    v.set_value(0);
    v.set_value(55);
    v.set_range(-20, 20);
    v.set_value(20);
    v.set_range(0, 100);
    v.set_value(70);
    v.redraw();
  }
};

const color::value_type VU_COLORS[] = { color::green, color::yellow, color::red };


// BMP file, 4 x 2 pixel, 24 bit: "RGBW" over "WBGR", its rows are bottom up
const std::uint8_t IMAGE_BMP[] = {
  0x42U, 0x4DU, 0x4EU, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x36U, 0x00U, 0x00U, 0x00U, 0x28U, 0x00U, 0x00U, 0x00U, 0x04U, 0x00U,
  0x00U, 0x00U, 0x02U, 0x00U, 0x00U, 0x00U, 0x01U, 0x00U, 0x18U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x18U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
  0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0x00U, 0x00U,
  0x00U, 0xFFU, 0x00U, 0x00U, 0x00U, 0xFFU, 0x00U, 0x00U, 0xFFU, 0x00U, 0xFFU, 0x00U, 0xFFU, 0x00U, 0x00U, 0xFFU, 0xFFU, 0xFFU
};
// XPM3 array, 4 x 2 pixel: "RRGG" over "GGRR"
const char* IMAGE_XPM[] = { "4 2 2 1", "a c #FF0000", "b c #00FF00", "aabb", "bbaa" };
// raw pixels, 2 x 1 pixel, RGB565: red and green
const std::uint8_t IMAGE_RAW[] = { 0x00U, 0xF8U, 0xE0U, 0x07U };

// every picture and every scale mode, the last picture stays
struct image_exercise {
  void operator()(widget::image& i) const
  {
    i.set_xpm(IMAGE_XPM);
    i.set_xpm(IMAGE_XPM, vicpic::original);
    i.set_raw(2U, 1U, color::format_RGB565, IMAGE_RAW);
    i.set_raw(2U, 1U, color::format_RGB565, IMAGE_RAW, vicpic::fit_width);
    (void)i.set_image(IMAGE_BMP, sizeof(IMAGE_BMP), vicpic::original);
    (void)i.set_image(IMAGE_BMP, sizeof(IMAGE_BMP), vicpic::fit_height);
    (void)i.set_image(IMAGE_BMP, sizeof(IMAGE_BMP), vicpic::stretch);
    (void)i.set_image(IMAGE_BMP, sizeof(IMAGE_BMP));
  }
};

} // namespace


TEST_CASE(widget_place_arc)
{
  place_head_type h;
  {
    // continuous ring with a background: one pixel is left for the erased edge
    const widget::arc::config_type cfg = { { 0, 0 }, 10U, 4U, -135, 135, 0, 100, color::green, color::gray, color::black, 0U, 0U };
    widget::arc a(h, cfg);
    CHECK_PLACE(h, a, (rect_type{ 7, 5, 22, 18 }), PLACE_LARGE, arc_exercise());
    CHECK_PLACE_TINY(h, a, true, arc_exercise());

    // 61 x 41: the radius is 20 - 1 and the ring width 4 * 19 / 10 = 8, the center is { 40, 30 }
    vic_test::place_ground(h);
    a.place({ 10, 10, 71, 51 });
    a.init();
    a.set_value(0);
    CHECK_EQ(a.get_value(), 0);
    CHECK_EQ(row_count(h, 30, 40, 80, color::gray), 8U);
    CHECK_EQ(h.pixel({ 58, 30 }), color::gray);
    CHECK_EQ(h.pixel({ 59, 30 }), vic_test::PLACE_GROUND);
    CHECK_EQ(h.pixel({ 51, 30 }), color::gray);
    CHECK_EQ(h.pixel({ 50, 30 }), vic_test::PLACE_GROUND);
    // a place without room: nothing is drawn
    vic_test::place_ground(h);
    a.place({ 10, 10, 14, 14 });
    a.init();
    a.anti_aliasing_enable(true);
    a.anti_aliasing_enable(false);
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 0U);
  }
  {
    // segments, no background: the ring takes the complete place
    const widget::arc::config_type cfg = { { 0, 0 }, 10U, 4U, -150, 150, 0, 100, color::green, color::gray, color::none, 10U, 4U };
    widget::arc a(h, cfg);
    CHECK_PLACE(h, a, (rect_type{ 7, 5, 20, 20 }), PLACE_LARGE, arc_exercise());
    CHECK_PLACE_TINY(h, a, true, arc_exercise());

    // a value which is set while the widget is hidden is drawn when it is shown
    a.place({ 10, 10, 71, 51 });
    a.set_value(0);
    a.show(false);
    a.set_value(100);
    CHECK_EQ(a.get_value(), 100);
    vic_test::place_ground(h);
    a.show(true);
    a.init();
    CHECK(vic_test::count_pixels(h, color::yellow) > 0U);
    CHECK_EQ(vic_test::count_pixels(h, color::gray), 0U);
  }
}


TEST_CASE(widget_place_compass)
{
  place_head_type h;
  {
    // without letters: nothing but the letters may leave a place
    const widget::compass::config_type cfg = { { 0, 0 }, 40U, nullptr, color::black, color::gray, color::white, color::white, color::magenta };
    widget::compass c(h, cfg);
    CHECK_PLACE(h, c, (rect_type{ 7, 5, 18, 17 }), PLACE_LARGE, compass_exercise());
    CHECK_PLACE_TINY(h, c, true, compass_exercise());

    // 61 x 41: the radius is 20 - 1, the pointer begins one pixel above the ring, the center is { 40, 30 }
    vic_test::place_ground(h);
    c.place({ 10, 10, 71, 51 });
    c.init();
    CHECK_EQ(h.pixel({ 59, 30 }), color::gray);
    CHECK_EQ(h.pixel({ 60, 30 }), vic_test::PLACE_GROUND);
    CHECK_EQ(h.pixel({ 21, 30 }), color::gray);
    CHECK_EQ(h.pixel({ 40, 49 }), color::gray);
    CHECK_EQ(h.pixel({ 40, 10 }), color::magenta);
    // a place below 11 pixel has no room for the pointer: nothing is drawn
    vic_test::place_ground(h);
    c.place({ 10, 10, 40, 20 });
    c.init();
    c.set_heading(90);
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 0U);
  }
  {
    // with letters
    const widget::compass::config_type cfg = { { 0, 0 }, 40U, &place_font, color::black, color::gray, color::white, color::white, color::magenta };
    widget::compass c(h, cfg);
    CHECK_PLACE(h, c, (rect_type{ 7, 5, 40, 38 }), PLACE_LARGE, compass_exercise());
    CHECK_PLACE_TINY(h, c, false, compass_exercise());
    CHECK_EQ(c.get_heading(), 215);
  }
}


TEST_CASE(widget_place_gauge)
{
  static const widget::band_type bands[] = { { 800, 2500, color::green }, { 2500, 2700, color::yellow }, { 2700, 3000, color::red } };
  place_head_type h;
  {
    // scale with bands and ticks on a background
    const place_gauge_type::config_type cfg = { { 0, 0 }, 34U, 6U, -120, 120, 0, 3000, bands, 3U, 7U, 28U, 5U,
                                                color::gray, color::white, color::white, color::gray12, color::black };
    place_gauge_type g(h, cfg);
    CHECK_PLACE(h, g, (rect_type{ 7, 5, 28, 24 }), PLACE_LARGE, gauge_exercise());
    CHECK_PLACE_TINY(h, g, true, gauge_exercise());
    CHECK_EQ(g.get_value(), 2100);
  }
  {
    // full circle without a background, the needle is longer than the radius
    const place_gauge_type::config_type cfg = { { 0, 0 }, 34U, 6U, -180, 180, 0, 3000, bands, 3U, 36U, 60U, 8U,
                                                color::gray, color::white, color::white, color::none, color::none };
    place_gauge_type g(h, cfg);
    CHECK_PLACE(h, g, (rect_type{ 7, 5, 16, 14 }), PLACE_LARGE, gauge_exercise());
    CHECK_PLACE_TINY(h, g, true, gauge_exercise());

    // hidden: the application draws another background. The needle does not restore the old one when the widget
    // is shown again
    vic_test::place_ground(h);
    g.place({ 100, 10, 141, 51 });
    g.init();
    g.set_value(3000);
    g.show(false);
    g.set_value(1500);
    CHECK_EQ(g.get_value(), 1500);
    dc d(h);
    d.cls(color::blue);
    g.show(true);
    g.init();
    CHECK_EQ(vic_test::count_pixels(h, vic_test::PLACE_GROUND), 0U);
    CHECK(vic_test::count_pixels_not(h, color::blue) > 0U);
  }
  {
    // no bands, no ticks, no hub: the scaled values
    const place_gauge_type::config_type cfg = { { 0, 0 }, 34U, 6U, -120, 120, 0, 3000, nullptr, 0U, 0U, 20U, 5U,
                                                color::gray, color::white, color::white, color::none, color::black };
    place_gauge_type g(h, cfg);
    // some places before: the values are scaled from the ones of the constructor, they do not drift
    g.place({ 0, 0, 13, 13 });
    g.place({ 0, 0, 190, 110 });
    // 81 x 81: the radius is 40 - 1, the ring width 6 * 39 / 34 = 7, the needle length 20 * 39 / 34 = 23,
    // the center is { 50, 50 }
    vic_test::place_ground(h);
    g.place({ 10, 10, 91, 91 });
    g.init();
    CHECK_EQ(row_count(h, 50, 60, 100, color::gray), 7U);
    CHECK_EQ(h.pixel({ 88, 50 }), color::gray);
    CHECK_EQ(h.pixel({ 89, 50 }), color::black);
    CHECK_EQ(h.pixel({ 90, 50 }), vic_test::PLACE_GROUND);
    CHECK_EQ(h.pixel({ 81, 50 }), color::black);
    // the needle straight up
    g.set_value(1500);
    CHECK(h.pixel({ 50, 29 }) != color::black);
    CHECK_EQ(h.pixel({ 50, 25 }), color::black);

    // a move leaves nothing behind: the needle does not restore its background at the old place
    vic_test::place_ground(h);
    g.place({ 100, 10, 141, 51 });
    g.init();
    g.set_value(0);
    g.set_value(3000);
    CHECK_EQ(vic_test::place_drawn(h, (rect_type{ 100, 10, 141, 51 }), false), 0U);
    CHECK(vic_test::place_drawn(h, (rect_type{ 100, 10, 141, 51 }), true) > 0U);

    // a place below 9 pixel has no room for the needle: nothing is drawn
    vic_test::place_ground(h);
    g.place({ 10, 10, 18, 40 });
    g.init();
    g.set_value(700);
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 0U);
  }
}


TEST_CASE(widget_place_led)
{
  place_head_type h;
  {
    const widget::led::config_type cfg = { { 0, 0 }, 6U, widget::led::shape_round, color::green, color::darkgreen, color::gray };
    widget::led l(h, cfg);
    CHECK_PLACE(h, l, (rect_type{ 7, 5, 14, 10 }), PLACE_LARGE, led_exercise());
    CHECK_PLACE_TINY(h, l, true, led_exercise());

    // 21 x 15: the radius is 7, the center is { 20, 17 }
    vic_test::place_ground(h);
    l.place({ 10, 10, 31, 25 });
    l.init();
    l.set_state(false);
    CHECK_EQ(h.pixel({ 20, 10 }), color::gray);
    CHECK_EQ(h.pixel({ 20, 24 }), color::gray);
    CHECK_EQ(h.pixel({ 13, 17 }), color::gray);
    CHECK_EQ(h.pixel({ 12, 17 }), vic_test::PLACE_GROUND);
    CHECK_EQ(h.pixel({ 20, 17 }), color::brown);
    // one pixel is a LED of one pixel, an empty place has none
    vic_test::place_ground(h);
    l.place({ 10, 10, 11, 11 });
    l.init();
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 1U);
    vic_test::place_ground(h);
    l.place({ 10, 10, 10, 30 });
    l.init();
    l.toggle();
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 0U);
  }
  {
    const widget::led::config_type cfg = { { 0, 0 }, 6U, widget::led::shape_square, color::green, color::darkgreen, color::gray };
    widget::led l(h, cfg);
    CHECK_PLACE(h, l, (rect_type{ 7, 5, 12, 12 }), PLACE_LARGE, led_exercise());
    CHECK_PLACE_TINY(h, l, true, led_exercise());

    // a state which is set while the widget is hidden is drawn when it is shown
    l.place({ 10, 10, 31, 25 });
    l.set_color(color::green, color::darkgreen);
    l.set_state(false);
    l.show(false);
    l.set_state(true);
    CHECK(l.is_on());
    vic_test::place_ground(h);
    l.show(true);
    l.init();
    CHECK_EQ(h.pixel({ 20, 17 }), color::green);
  }
}


TEST_CASE(widget_place_spinner)
{
  place_head_type h;
  {
    // clockwise with a background: one pixel is left for the erased edge
    const widget::spinner::config_type cfg = { { 0, 0 }, 16U, 4U, 90U, 25, color::white, color::gray, color::black };
    widget::spinner s(h, cfg);
    CHECK_PLACE(h, s, (rect_type{ 7, 5, 22, 18 }), PLACE_LARGE, spinner_exercise());
    CHECK_PLACE_TINY(h, s, true, spinner_exercise());

    // 61 x 41: the radius is 20 - 1 and the ring width 4 * 19 / 16 = 5, the center is { 40, 30 }
    vic_test::place_ground(h);
    s.place({ 10, 10, 71, 51 });
    s.init();
    s.set_pos(180);
    CHECK_EQ(row_count(h, 30, 40, 80, color::gray), 5U);
    CHECK_EQ(h.pixel({ 58, 30 }), color::gray);
    CHECK_EQ(h.pixel({ 59, 30 }), vic_test::PLACE_GROUND);
    CHECK_EQ(h.pixel({ 53, 30 }), vic_test::PLACE_GROUND);

    // the steps of a hidden widget are taken, they are drawn when it is shown
    s.show(false);
    s.step();
    s.step();
    CHECK_EQ(s.get_pos(), 230);
    vic_test::place_ground(h);
    s.show(true);
    s.init();
    CHECK_EQ(h.pixel({ 26, 30 }), color::white);
    // a place without room: nothing is drawn
    vic_test::place_ground(h);
    s.place({ 10, 10, 14, 14 });
    s.init();
    s.step();
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 0U);
  }
  {
    // counter clockwise, a step which is longer than the segment, no background
    const widget::spinner::config_type cfg = { { 0, 0 }, 16U, 4U, 30U, -45, color::white, color::gray, color::none };
    widget::spinner s(h, cfg);
    CHECK_PLACE(h, s, (rect_type{ 7, 5, 20, 20 }), PLACE_LARGE, spinner_exercise());
    CHECK_PLACE_TINY(h, s, true, spinner_exercise());
  }
}


TEST_CASE(widget_place_textbox)
{
  place_head_type h;
  {
    const widget::textbox::config_type cfg = { { 0, 0 }, 120U, 60U, &place_font, widget::textbox::align_left, 1U,
                                               color::white, color::black, color::gray };
    widget::textbox t(h, cfg);
    // nothing leaves the place: lines which do not fit are not drawn, a word which is too wide is cut
    CHECK_PLACE(h, t, (rect_type{ 7, 5, 39, 25 }), PLACE_LARGE, textbox_exercise());
    CHECK_PLACE_TINY(h, t, true, textbox_exercise());

    // a place with another width shows the text from its first line, the same width keeps the line
    t.place({ 10, 10, 110, 60 });
    const std::uint16_t lines = t.set_text(TEXTBOX_TEXT);
    CHECK(lines > 4U);
    t.scroll(2);
    CHECK_EQ(t.get_first_line(), 2U);
    t.place({ 20, 20, 120, 50 });
    CHECK_EQ(t.get_first_line(), 2U);
    t.place({ 20, 20, 80, 50 });
    CHECK_EQ(t.get_first_line(), 0U);
    t.init();
    CHECK(t.get_line_count() > lines);

    // a hidden widget wraps its text: the line count and the scroll limit are right
    t.show(false);
    vic_test::place_ground(h);
    CHECK_EQ(t.set_text("one\ntwo\nthree"), 3U);
    t.scroll(7);
    CHECK_EQ(t.get_first_line(), 2U);
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 0U);
    t.show(true);
    t.init();
    CHECK(vic_test::count_pixels(h, color::yellow) > 0U);
  }
  {
    // centered and right aligned, no border, no background
    const widget::textbox::config_type cfg = { { 0, 0 }, 120U, 60U, &place_font, widget::textbox::align_center, 0U,
                                               color::white, color::none, color::none };
    widget::textbox t(h, cfg);
    CHECK_PLACE(h, t, (rect_type{ 7, 5, 31, 21 }), PLACE_LARGE, textbox_exercise());
    CHECK_PLACE_TINY(h, t, true, textbox_exercise());
  }
  {
    const widget::textbox::config_type cfg = { { 0, 0 }, 120U, 60U, &place_font, widget::textbox::align_right, 0U,
                                               color::white, color::black, color::none };
    widget::textbox t(h, cfg);
    CHECK_PLACE(h, t, (rect_type{ 7, 5, 31, 21 }), PLACE_LARGE, textbox_exercise());
    CHECK_PLACE_TINY(h, t, true, textbox_exercise());

    // a word which is wider than the cell ends with three dots: 5 chars of 6 pixel fit into 33 pixel, "Do..."
    vic_test::place_ground(h);
    t.place({ 10, 10, 43, 20 });
    t.init();
    (void)t.set_text("Donaudampfschiff");
    CHECK_EQ(vic_test::place_drawn(h, (rect_type{ 10, 10, 43, 20 }), false), 0U);
    CHECK_EQ(h.pixel({ 14, 10 }), color::yellow);
    CHECK_EQ(row_count(h, 16, 25, 43, color::yellow), 6U);
    CHECK_EQ(row_count(h, 12, 25, 43, color::yellow), 0U);
  }
}


TEST_CASE(widget_place_vumeter)
{
  static const widget::vumeter::orientation_type orientations[4] = { widget::vumeter::left_to_right, widget::vumeter::right_to_left,
                                                                     widget::vumeter::bottom_to_top, widget::vumeter::top_to_bottom };
  place_head_type h;
  for (std::size_t n = 0U; n < 4U; ++n) {
    const bool horizontal = n < 2U;
    const widget::vumeter::config_type cfg = { { 0, 0 }, static_cast<std::uint16_t>(horizontal ? 120U : 8U), static_cast<std::uint16_t>(horizontal ? 8U : 120U),
                                               orientations[n], 20U, 1U, 0, 100, VU_COLORS, 3U, n != 1U, 64U, n == 3U ? color::none : color::black };
    widget::vumeter v(h, cfg);
    CHECK_PLACE(h, v, (horizontal ? rect_type{ 7, 5, 47, 8 } : rect_type{ 7, 5, 10, 45 }), PLACE_LARGE, vumeter_exercise());
    CHECK_PLACE_TINY(h, v, true, vumeter_exercise());
    CHECK_EQ(v.get_value(), 70);
  }
  {
    // 60 pixel, 10 segments, 2 pixel gap, one color
    const widget::vumeter::config_type cfg = { { 0, 0 }, 60U, 6U, widget::vumeter::left_to_right, 10U, 2U, 0, 100, VU_COLORS, 1U, false, 0U, color::blue };
    widget::vumeter v(h, cfg);
    // some places before: the gap is scaled from the one of the constructor, it does not drift
    v.place({ 0, 0, 7, 3 });
    v.place({ 0, 0, 200, 3 });
    // twice the length: the gap is 4 pixel, 9 gaps have 36 pixel
    vic_test::place_ground(h);
    v.place({ 10, 10, 130, 16 });
    v.init();
    v.set_value(100);
    CHECK_EQ(row_count(h, 12, 10, 130, color::green), 84U);
    CHECK_EQ(row_count(h, 12, 10, 130, color::blue),  36U);
    CHECK_EQ(h.pixel({ 17, 12 }), color::green);
    CHECK_EQ(h.pixel({ 18, 12 }), color::blue);
    CHECK_EQ(h.pixel({ 21, 12 }), color::blue);
    CHECK_EQ(h.pixel({ 22, 12 }), color::green);
    CHECK_EQ(h.pixel({ 129, 12 }), color::green);
    // half the length: the gap is 1 pixel
    vic_test::place_ground(h);
    v.place({ 10, 10, 40, 16 });
    v.init();
    CHECK_EQ(row_count(h, 12, 10, 40, color::blue), 9U);
    // too short for the gaps: every segment has its pixel
    vic_test::place_ground(h);
    v.place({ 10, 10, 25, 16 });
    v.init();
    CHECK_EQ(row_count(h, 12, 10, 25, color::green), 15U);

    // a value which is set while the widget is hidden is drawn when it is shown
    v.place({ 10, 10, 130, 16 });
    v.show(false);
    v.set_value(50);
    CHECK_EQ(v.get_value(), 50);
    vic_test::place_ground(h);
    v.show(true);
    v.init();
    CHECK_EQ(row_count(h, 12, 10, 130, color::green), 42U);
  }
}


TEST_CASE(widget_place_image)
{
  place_head_type h;
  std::uint8_t    ram[vicpic::jpeg::RAM_SIZE];
  vicpic::any     decoder(ram, sizeof(ram));
  {
    widget::image img(h, decoder);
    // a widget without a picture draws nothing
    vic_test::place_ground(h);
    img.place({ 10, 10, 34, 20 });
    img.init();
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 0U);

    CHECK_PLACE(h, img, (rect_type{ 7, 5, 13, 9 }), PLACE_LARGE, image_exercise());
    CHECK_PLACE_TINY(h, img, true, image_exercise());

    // 24 x 10, the file stretched: every pixel takes 6 x 5 pixel
    vic_test::place_ground(h);
    img.place({ 10, 10, 34, 20 });
    CHECK(img.set_image(IMAGE_BMP, sizeof(IMAGE_BMP), vicpic::stretch) == vicpic::complete);
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 240U);
    CHECK_EQ(h.pixel({ 10, 10 }), color::red);
    CHECK_EQ(h.pixel({ 33, 10 }), color::white);
    CHECK_EQ(h.pixel({ 10, 19 }), color::white);
    CHECK_EQ(h.pixel({ 33, 19 }), color::red);
    // fitted: 20 x 10 pixel in the center of the place
    vic_test::place_ground(h);
    CHECK(img.set_image(IMAGE_BMP, sizeof(IMAGE_BMP)) == vicpic::complete);
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 200U);
    CHECK_EQ(h.pixel({ 11, 10 }), vic_test::PLACE_GROUND);
    CHECK_EQ(h.pixel({ 12, 10 }), color::red);
    CHECK_EQ(h.pixel({ 31, 19 }), color::red);
    // init() draws the picture again, at a new place: 8 x 4 pixel
    vic_test::place_ground(h);
    img.place({ 50, 40, 58, 50 });
    img.init();
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 32U);
    CHECK_EQ(h.pixel({ 50, 43 }), color::red);
    CHECK_EQ(h.pixel({ 57, 46 }), color::red);

    // the arrays: 4 x 2 and 2 x 1 pixel fitted into 24 x 10 pixel, and in their size in its center
    vic_test::place_ground(h);
    img.place({ 10, 10, 34, 20 });
    img.set_xpm(IMAGE_XPM);
    CHECK_EQ(vic_test::count_pixels(h, color::red),   100U);
    CHECK_EQ(vic_test::count_pixels(h, color::green), 100U);
    CHECK_EQ(h.pixel({ 12, 10 }), color::red);
    vic_test::place_ground(h);
    img.set_raw(2U, 1U, color::format_RGB565, IMAGE_RAW);
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 200U);
    CHECK_EQ(h.pixel({ 12, 10 }), 0xFFF80000UL);
    CHECK_EQ(h.pixel({ 31, 19 }), 0xFF00FC00UL);
    vic_test::place_ground(h);
    img.set_raw(2U, 1U, color::format_RGB565, IMAGE_RAW, vicpic::original);
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 2U);
    CHECK_EQ(h.pixel({ 21, 14 }), 0xFFF80000UL);
    vic_test::place_ground(h);
    img.init();
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 2U);

    // a file which comes in packets and is not complete when the widget gets its place: its rest is not drawn
    vic_test::place_ground(h);
    img.render_stream({ 10, 10, 34, 20 }, vicpic::stretch);
    CHECK(img.write(IMAGE_BMP, sizeof(IMAGE_BMP) - 12U) == vicpic::need_data);
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 120U);
    vic_test::place_ground(h);
    img.place({ 50, 40, 58, 50 });
    CHECK(img.write(IMAGE_BMP + sizeof(IMAGE_BMP) - 12U, 12U) == vicpic::complete);
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 0U);
    // the next file is drawn
    img.render_stream({ 10, 10, 34, 20 }, vicpic::stretch);
    CHECK(img.write(IMAGE_BMP, sizeof(IMAGE_BMP)) == vicpic::complete);
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 240U);

    // hidden: the render functions draw nothing, a file is decoded and has its result
    img.show(false);
    vic_test::place_ground(h);
    const std::size_t presented = h.present_count();
    img.render_raw({ 2, 2 }, 2U, 1U, color::format_RGB565, IMAGE_RAW);
    img.render_xpm({ 2, 4 }, IMAGE_XPM);
    CHECK(img.render_image({ 10, 10, 34, 20 }, IMAGE_BMP, sizeof(IMAGE_BMP)) == vicpic::complete);
    CHECK(img.render_image({ 10, 10, 34, 20 }, IMAGE_BMP, sizeof(IMAGE_BMP) - 12U) == vicpic::need_data);
    img.render_stream({ 10, 10, 34, 20 });
    CHECK(img.write(IMAGE_BMP, sizeof(IMAGE_BMP)) == vicpic::complete);
    CHECK(img.set_image(IMAGE_BMP, sizeof(IMAGE_BMP)) == vicpic::complete);
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 0U);
    CHECK_EQ(h.present_count(), presented);
    // shown: the picture which was set while the widget was hidden, at the place of the last render function
    img.show(true);
    img.init();
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 200U);
    CHECK_EQ(h.present_count(), presented + 1U);
    // and the render functions draw at their positions
    vic_test::place_ground(h);
    img.render_xpm({ 2, 4 }, IMAGE_XPM);
    img.render_raw({ 2, 2 }, 2U, 1U, color::format_RGB565, IMAGE_RAW);
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 10U);
    CHECK_EQ(h.pixel({ 2, 4 }), color::red);
    CHECK_EQ(h.pixel({ 3, 2 }), 0xFF00FC00UL);
  }
  {
    // a widget without a decoder: the arrays, an image file is not drawn
    widget::image img(h);
    vic_test::place_ground(h);
    img.place({ 10, 10, 34, 20 });
    CHECK(img.set_image(IMAGE_BMP, sizeof(IMAGE_BMP)) == vicpic::limit_ram);
    img.init();
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 0U);
    img.set_xpm(IMAGE_XPM, vicpic::stretch);
    CHECK_EQ(vic_test::count_pixels_not(h, vic_test::PLACE_GROUND), 240U);
  }
}
