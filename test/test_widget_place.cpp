///////////////////////////////////////////////////////////////////////////////
// vic unit tests - place() and show() of the widgets, and the text cut of label and button
///////////////////////////////////////////////////////////////////////////////

#include "vic_test.h"
#include "helpers.h"
#include "io_stub.h"
#include "widget_place.h"

#include "widget/label.h"
#include "widget/button.h"
#include "font/LCD_6x8.h"
#include "font/Montserrat_12_aa2.h"
#include "head/memory.h"

using namespace vic;


namespace {

typedef head::memory<200U, 120U> place_head_type;

font::LCD_6x8 place_font;

// what makes a label draw
struct label_exercise {
  void operator()(widget::label& l) const
  {
    l.set_text("A text which is far too long for the small place of this label");
    l.set_value(-1234, 2U, " V");
    l.set_color(color::yellow);
    l.set_text("");
    l.set_text("Hi");
    l.redraw();
  }
};

// what makes a button draw
struct button_exercise {
  void operator()(widget::button& b) const
  {
    // the button is the only widget: a press somewhere on the screen hits it wherever it is
    for (std::int16_t y = 1; y < 120; y = static_cast<std::int16_t>(y + 3)) {
      for (std::int16_t x = 1; x < 200; x = static_cast<std::int16_t>(x + 3)) {
        if (widget::base::event({ x, y }, widget::event_down) == &b) {
          CHECK(b.is_pressed());
          widget::base::event({ x, y }, widget::event_up);
          widget::base::event({ x, y }, widget::event_tap);
          x = 200;
          y = 120;
        }
      }
    }
    b.set_active(true);
    b.set_caption("A caption which is far too long for a small button");
    widget::base::focus(widget::event_next);
    widget::base::focus(widget::event_down);
    widget::base::focus(widget::event_up);
    b.set_active(false);
    b.set_caption("OK");
    b.redraw();
  }
};

// the same pixels on two heads
template<typename Head>
bool same_pixels(const Head& a, const Head& b)
{
  for (std::int16_t y = 0; y < static_cast<std::int16_t>(a.screen_height()); ++y) {
    for (std::int16_t x = 0; x < static_cast<std::int16_t>(a.screen_width()); ++x) {
      if (a.pixel({ x, y }) != b.pixel({ x, y })) {
        return false;
      }
    }
  }
  return true;
}

} // namespace


TEST_CASE(widget_place_label)
{
  place_head_type h;
  const widget::label::config_type cfg = { { 0, 0 }, 24U, 10U, &place_font, widget::label::align_center,
                                           color::white, color::black, color::gray };
  widget::label l(h, cfg);
  CHECK_PLACE(h, l, (rect_type{ 7, 5, 31, 15 }), (rect_type{ 20, 30, 180, 100 }), label_exercise());
  CHECK_PLACE_TINY(h, l, false, label_exercise());
}


TEST_CASE(widget_place_button)
{
  place_head_type h;
  const widget::button::config_type cfg = { { 0, 0, 40, 20 }, 9U, &place_font, "OK", color::white, color::gray04,
                                            color::gray08, color::gray10, nullptr, color::darkblue };
  widget::button b(h, cfg);
  CHECK_PLACE(h, b, (rect_type{ 7, 5, 31, 17 }), (rect_type{ 20, 30, 180, 100 }), button_exercise());
  CHECK_PLACE_TINY(h, b, false, button_exercise());
}


TEST_CASE(widget_place_label_cut)
{
  // 11 chars of 6 pixels do not fit a cell of 60 pixels: 7 chars and three dots do
  place_head_type h1, h2;
  vic_test::place_ground(h1);
  vic_test::place_ground(h2);
  const widget::label::config_type cfg = { { 10, 10 }, 60U, 10U, &place_font, widget::label::align_left,
                                           color::white, color::black, color::none };
  {
    widget::label cut(h1, cfg);
    cut.init();
    cut.set_text("Temperature");
  }
  {
    widget::label fits(h2, cfg);
    fits.init();
    fits.set_text("Tempera...");
  }
  CHECK(same_pixels(h1, h2));
  CHECK(vic_test::count_pixels(h1, color::white) > 0U);

  // a text which fits exactly is not cut
  vic_test::place_ground(h1);
  vic_test::place_ground(h2);
  {
    widget::label exact(h1, cfg);
    exact.init();
    exact.set_text("0123456789");
  }
  {
    dc d(h2);
    d.set_color(color::black);
    d.box({ 10, 10, 70, 20 });
    tc t(d);
    t.set_font(place_font);
    t.set_color(color::white);
    t.out({ 10, 11 }, reinterpret_cast<const std::uint8_t*>("0123456789"));
  }
  CHECK(same_pixels(h1, h2));
}


TEST_CASE(widget_place_button_cut)
{
  // a button of 50 pixels with a border has room for 48 pixels: 5 chars and three dots
  place_head_type h1, h2;
  vic_test::place_ground(h1);
  vic_test::place_ground(h2);
  widget::button::config_type cfg = { { 10, 10, 60, 30 }, 0U, &place_font, "Temperature", color::white, color::gray04,
                                      color::gray08, color::gray10, nullptr, color::darkblue };
  {
    widget::button cut(h1, cfg);
    cut.init();
  }
  cfg.caption = "Tempe...";
  {
    widget::button fits(h2, cfg);
    fits.init();
  }
  CHECK(same_pixels(h1, h2));
  CHECK(vic_test::count_pixels(h1, color::white) > 0U);
}


TEST_CASE(widget_place_fit_text)
{
  place_head_type h;
  dc d(h);
  tc t(d);
  char buf[32];
  rect_type ext;

  // a text which fits is returned as it is
  t.set_font(place_font);
  const char* const shorty = "Short";
  CHECK(widget::fit_text(t, shorty, 30, buf, sizeof(buf)) == shorty);

  // an UTF-8 char is never split: every cut ends with a complete char and the dots
  static const font::Montserrat_12_aa2 prop_font;
  t.set_font(prop_font);
  const char* const text = "Gr\xC3\xB6\xC3\x9F" "e \xC3\x84" "nderung \xC3\x96" "l";
  t.get_extend(ext, reinterpret_cast<const std::uint8_t*>(text));
  const std::int16_t full = ext.width();
  for (std::int16_t width = full; width >= 0; --width) {
    const char* const r = widget::fit_text(t, text, width, buf, sizeof(buf));
    t.get_extend(ext, reinterpret_cast<const std::uint8_t*>(r));
    if (width == full) {
      CHECK(r == text);
      continue;
    }
    CHECK(r == buf);
    const std::size_t len = std::strlen(r);
    // dots at the end, at most three, the text in front of them is a prefix of the text which ends at a char
    std::size_t dots = 0U;
    while ((dots < len) && (dots < 3U) && (r[len - 1U - dots] == '.')) {
      ++dots;
    }
    const std::size_t keep = len - dots;
    CHECK(std::strncmp(r, text, keep) == 0);
    CHECK((static_cast<std::uint8_t>(text[keep]) & 0xC0U) != 0x80U);
    // it fits, unless not even one dot does
    CHECK((ext.width() <= width) || (len == 0U));
    // fewer than three dots only when the text is gone
    CHECK((dots == 3U) || (keep == 0U));
  }

  // an inline color escape is not split, and it does not count as width
  t.set_font(place_font);
  CHECK(std::strcmp(widget::fit_text(t, "AB\aFF0000CDEFGH", 36, buf, sizeof(buf)), "AB\aFF0000C...") == 0);
  CHECK(std::strcmp(widget::fit_text(t, "AB\aFF0000CDEFGH", 30, buf, sizeof(buf)), "AB...") == 0);
  CHECK(std::strcmp(widget::fit_text(t, "\a00FF00ABCDEFGH", 24, buf, sizeof(buf)), "\a00FF00A...") == 0);

  // a buffer which is shorter than the text limits the cut
  char tiny[8];
  t.set_font(place_font);
  const char* const r = widget::fit_text(t, "ABCDEFGHIJKLMNOPQRSTUVWXYZ", 150, tiny, sizeof(tiny));
  CHECK(r == tiny);
  CHECK(std::strcmp(r, "ABCD...") == 0);
}
