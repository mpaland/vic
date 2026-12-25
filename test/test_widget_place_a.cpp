///////////////////////////////////////////////////////////////////////////////
// vic unit tests - place() and show() of the widgets chart, keyboard, list, groupbox, editfield and spinbox
///////////////////////////////////////////////////////////////////////////////

#include "vic_test.h"
#include "helpers.h"
#include "io_stub.h"
#include "widget_place.h"

#include "widget/chart.h"
#include "widget/keyboard.h"
#include "widget/list.h"
#include "widget/groupbox.h"
#include "widget/editfield.h"
#include "widget/spinbox.h"
#include "font/LCD_6x8.h"
#include "head/memory.h"

using namespace vic;


namespace {

typedef head::memory<200U, 120U> place_head_type;
typedef head::memory<48U, 40U>   sizes_head_type;     // a small one: the places of all sizes take many drawings

font::LCD_6x8 place_font;


// the place of a widget, taken from find(): an exercise does not know where the widget is. Empty for a hidden widget
rect_type place_of(widget::base& w)
{
  rect_type r = { 32767, 32767, -32768, -32768 };
  for (std::int16_t y = 0; y < 120; ++y) {
    for (std::int16_t x = 0; x < 200; ++x) {
      if (w.find({ x, y }) == &w) {
        r.left   = x < r.left ? x : r.left;
        r.top    = y < r.top  ? y : r.top;
        r.right  = x >= r.right  ? static_cast<std::int16_t>(x + 1) : r.right;
        r.bottom = y >= r.bottom ? static_cast<std::int16_t>(y + 1) : r.bottom;
      }
    }
  }
  if (r.right < r.left) {
    r.clear();
  }
  return r;
}


// number of pixels of a color inside a rect
std::size_t count_color(const place_head_type& h, const rect_type& r, color::value_type c)
{
  std::size_t cnt = 0U;
  for (std::int16_t y = r.top; y < r.bottom; ++y) {
    for (std::int16_t x = r.left; x < r.right; ++x) {
      cnt += (h.pixel({ x, y }) == c) ? 1U : 0U;
    }
  }
  return cnt;
}


// a place of every size from an empty one up to max_w x max_h: the widget draws no pixel outside of it
template<typename Widget, typename Exercise>
void check_sizes(const char* file, int line, sizes_head_type& h, Widget& w, std::int16_t max_w, std::int16_t max_h, Exercise exercise)
{
  std::size_t outside = 0U;
  for (std::int16_t y = 0; y <= max_h; ++y) {
    for (std::int16_t x = 0; x <= max_w; ++x) {
      const rect_type r = { 9, 7, static_cast<std::int16_t>(9 + x), static_cast<std::int16_t>(7 + y) };
      vic_test::place_ground(h);
      w.show(true);
      w.place(r);
      w.init();
      exercise(w);
      const std::size_t o = vic_test::place_drawn(h, r, false);
      if ((o != 0U) && (outside == 0U)) {
        std::printf("    place of %d x %d: %u pixels outside\n", static_cast<int>(x), static_cast<int>(y), static_cast<unsigned>(o));
      }
      outside += o;
    }
  }
  vic_test::check(file, line, "no pixel outside of a place of any size", outside == 0U);
}

#define CHECK_SIZES(head, widget, max_w, max_h, exercise) \
  check_sizes(__FILE__, __LINE__, (head), (widget), (max_w), (max_h), (exercise))


// a hidden widget sets no pixel and presents nothing: a present may be a slow refresh of the display
template<typename Widget, typename Exercise>
void check_hidden(const char* file, int line, place_head_type& h, Widget& w, Exercise exercise)
{
  w.show(false);
  h.reset_counters();
  w.init();
  exercise(w);
  vic_test::check(file, line, "a hidden widget sets no pixel", h.pixel_set_count() == 0U);
  vic_test::check(file, line, "a hidden widget presents nothing", h.present_count() == 0U);
  w.show(true);
}

#define CHECK_HIDDEN(head, widget, exercise) \
  check_hidden(__FILE__, __LINE__, (head), (widget), (exercise))


///////////////////////////////////////////////////////////////////////////////
// chart

typedef widget::chart_base chart_t;

const chart_t::series_type chart_series[] = {
  { chart_t::LINE | chart_t::AREA,  color::cyan,   1U },
  { chart_t::POINT,                 color::yellow, 2U },
  { chart_t::LINE | chart_t::POINT, color::red,    3U }
};

const chart_t::series_type chart_bars[] = {
  { chart_t::BAR,                 color::cyan,   0U },
  { chart_t::BAR | chart_t::LINE, color::yellow, 1U },
  { chart_t::BAR,                 color::red,    0U }
};

const chart_t::threshold_type chart_limits[] = { { 300, color::magenta }, { 20, color::green } };

const char* const chart_x_labels[] = { "Mo", "Tu", "We" };

chart_t::config_type chart_config(chart_t::mode_type mode, const chart_t::series_type* series, bool stacked)
{
  const chart_t::config_type cfg = { { 0, 0, 100, 60 }, mode, 0, 400, 0, 400, series, 3U, stacked, 3U, 3U, chart_limits, 2U,
                                     &place_font, 1U, chart_x_labels, 3U,
                                     color::gray04, color::white, color::black, color::gray };
  return cfg;
}

// what makes a chart draw
struct chart_exercise {
  void operator()(chart_t& c) const
  {
    static const std::int16_t lo[3]   = { -500, -500, -500 };
    static const std::int16_t hi[3]   = { 900, 900, 900 };
    static const std::int16_t mid[3]  = { 100, 250, 380 };
    static const std::int16_t vals[8] = { 0, 400, 100, chart_t::NONE, 300, 50, 400, 0 };
    c.anti_aliasing_enable(false);
    c.clear();
    for (std::size_t i = 0U; i < 12U; ++i) {
      c.push((i & 1U) ? hi : lo, 3U);
    }
    c.push(mid, 3U);
    c.push(mid, 2U);
    c.push(123);
    c.set_values(0U, vals, 8U);
    c.set_values(1U, vals, 8U);
    c.set_values(2U, vals, 5U);
    c.set_value(1U, 3U, 200);
    c.set_value(0U, 0U, -32767);
    c.set_value(2U, 7U, 32767);
    c.anti_aliasing_enable(true);
    c.set_range(-100, 500);
    c.push(hi, 3U);
    c.set_value(0U, 2U, 333);
    c.redraw();
    c.anti_aliasing_enable(false);
    c.set_range(0, 400);
    c.set_values(0U, vals, 8U);
  }
};

// the short one for the sizes
struct chart_draw {
  void operator()(chart_t& c) const
  {
    static const std::int16_t vals[8] = { 0, 400, 100, chart_t::NONE, 300, 50, 400, 0 };
    c.set_values(0U, vals, 8U);
    c.set_values(1U, vals, 8U);
    c.set_values(2U, vals, 8U);
    c.push(-500);
    c.set_value(1U, 3U, 900);
  }
};


///////////////////////////////////////////////////////////////////////////////
// keyboard

typedef widget::keyboard kb_t;

const kb_t::layout_type* const kb_layouts[] = { &kb_t::layout_qwertz(), &kb_t::layout_symbols() };

// layouts of a single key, which takes the complete place: every symbol and a caption at all four edges
const char* const kb_single_rows[] = { "\x0E", "\x0F", "\x1B", "\x11", "\x12", "\b", "\r", "q" };
const kb_t::layout_type kb_single[] = {
  { "abc", &kb_single_rows[0], 1U }, { "abc", &kb_single_rows[1], 1U }, { "abc", &kb_single_rows[2], 1U }, { "abc", &kb_single_rows[3], 1U },
  { "abc", &kb_single_rows[4], 1U }, { "abc", &kb_single_rows[5], 1U }, { "abc", &kb_single_rows[6], 1U }, { "abc", &kb_single_rows[7], 1U }
};
const kb_t::layout_type* const kb_single_layouts[] = { &kb_single[0], &kb_single[1], &kb_single[2], &kb_single[3],
                                                       &kb_single[4], &kb_single[5], &kb_single[6], &kb_single[7] };

kb_t::config_type kb_config(std::uint8_t radius, std::uint8_t gap, color::value_type border)
{
  const kb_t::config_type cfg = { { 0, 0, 120, 60 }, radius, gap, &place_font, kb_layouts, 2U,
                                  color::white, color::yellow, color::gray04, color::gray02, color::gray08, color::black, border };
  return cfg;
}

// what makes a keyboard draw: every key is pressed, released and entered, by touch and with the focus
struct kb_exercise {
  void operator()(kb_t& k) const
  {
    k.set_layout(1U);
    k.set_layout(0U);
    k.set_shift(true);
    k.set_shift(true, true);
    k.set_shift(false);
    const rect_type r = place_of(k);
    for (std::int16_t pass = 0; pass < 2; ++pass) {
      for (std::int16_t row = 0; row < 4; ++row) {
        for (std::int16_t col = 0; col < 12; ++col) {
          const vertex_type v = { static_cast<std::int16_t>(r.left + (2 * col + 1) * r.width() / 24),
                                  static_cast<std::int16_t>(r.top  + (2 * row + 1) * r.height() / 8) };
          if (pass == 0) {
            widget::base::event(v, widget::event_down);
            widget::base::event(v, widget::event_down);
            widget::base::event(v, widget::event_up);
            widget::base::event(v, widget::event_tap);    // shift, layout switch and all the others
          }
          else {
            widget::base::event(v, widget::event_long_tap);
          }
        }
      }
    }
    k.set_layout(0U);
    k.keep_focus(true);
    for (std::size_t i = 0U; i < 50U; ++i) {
      widget::base::focus(widget::event_next);
    }
    for (std::size_t i = 0U; i < 5U; ++i) {
      widget::base::focus(widget::event_prev);
    }
    widget::base::focus(widget::event_down);
    widget::base::focus(widget::event_up);
    widget::base::focus(widget::event_tap);
    widget::base::focus(widget::event_long_tap);
    k.keep_focus(false);
    for (std::size_t i = 0U; i < 50U; ++i) {
      widget::base::focus(widget::event_next);      // past the last key the focus passes on and comes back
    }
    k.set_layout(0U);
    k.redraw();
  }
};

// the short one: the keys, the symbols of shift and caps lock, the focused key
struct kb_draw {
  void operator()(kb_t& k) const
  {
    k.set_shift(true);
    k.set_shift(true, true);
    widget::base::focus(widget::event_next);
    k.set_shift(false);
  }
};

// the one for the sizes: the single key of every layout
struct kb_single_draw {
  void operator()(kb_t& k) const
  {
    for (std::uint8_t i = 0U; i < 8U; ++i) {
      k.set_layout(i);
      k.set_shift(true);
      k.set_shift(true, true);
    }
  }
};


///////////////////////////////////////////////////////////////////////////////
// list

typedef widget::list list_t;

const list_t::row_type list_rows[] = {
  { "Red",                                   nullptr, list_t::MARK_NONE },
  { "A text which is too long for the list", "12",    list_t::MARK_CHECK_ON },
  { "Blue",                                  "off",   list_t::MARK_CHECK_OFF },
  { "Four",                                  nullptr, list_t::MARK_RADIO_ON },
  { "Five",                                  "5 %",   list_t::MARK_RADIO_OFF },
  { nullptr,                                 "six",   list_t::MARK_NONE },
  { "Seven",                                 nullptr, list_t::MARK_NONE },
  { "Eight",                                 "8",     list_t::MARK_NONE }
};

// a source whose rows change with 'arg'
void list_source(std::uint16_t index, list_t::row_type& row, void* arg)
{
  static const char* const text[3] = { "even", "odd", "a long value text" };
  const std::uint16_t gen = *static_cast<const std::uint16_t*>(arg);
  row.text  = text[(index + gen) % 2U];
  row.value = text[(index + gen) % 3U];
  row.mark  = static_cast<std::uint8_t>((index + gen) % 5U);
}

list_t::config_type list_config(color::value_type border)
{
  const list_t::config_type cfg = { { 0, 0, 64, 44 }, &place_font, 0U, 3U, color::white, color::black, color::yellow, color::blue, border };
  return cfg;
}

// what makes a list draw
struct list_exercise {
  void operator()(list_t& l) const
  {
    l.set_rows(list_rows, 8U);
    for (std::uint16_t i = 0U; i < 8U; ++i) {
      l.set_selected(i);
    }
    l.set_edit(true);
    l.refresh();
    l.set_edit(false);
    l.set_selected(4U);
    l.set_selected(0U);
    std::uint16_t gen = 0U;
    l.set_source(8U, list_source, &gen);
    gen = 1U;
    l.refresh();
    l.set_rows(list_rows, 8U);
    const rect_type r = place_of(l);
    if (!r.empty()) {
      const vertex_type center = { static_cast<std::int16_t>((r.left + r.right) / 2), static_cast<std::int16_t>((r.top + r.bottom) / 2) };
      const vertex_type top    = { center.x, static_cast<std::int16_t>(r.top + 3) };
      const vertex_type bottom = { center.x, static_cast<std::int16_t>(r.bottom - 4) };
      for (std::size_t i = 0U; i < 8U; ++i) {
        widget::base::event(bottom, widget::event_down);    // dragging over the last row scrolls
      }
      for (std::size_t i = 0U; i < 8U; ++i) {
        widget::base::event(top, widget::event_down);
      }
      widget::base::event(top, widget::event_up);
      widget::base::event(center, widget::event_tap);
      widget::base::event(bottom, widget::event_long_tap);
    }
    for (std::size_t i = 0U; i < 10U; ++i) {
      widget::base::focus(widget::event_next);      // past the last row the focus passes on and comes back
    }
    for (std::size_t i = 0U; i < 3U; ++i) {
      widget::base::focus(widget::event_prev);
    }
    widget::base::focus(widget::event_tap);
    l.set_selected(7U);
    l.redraw();
  }
};

// the short one for the sizes
struct list_draw {
  void operator()(list_t& l) const
  {
    l.set_rows(list_rows, 8U);
    l.set_selected(7U);
    l.set_edit(true);
    l.set_selected(1U);
    l.set_edit(false);
    widget::base::focus(widget::event_next);
  }
};


///////////////////////////////////////////////////////////////////////////////
// groupbox

// what makes a group box draw
struct groupbox_exercise {
  void operator()(widget::groupbox& g) const
  {
    g.set_title("A title which is far too long for the small place of this group box");
    g.set_title(nullptr);
    g.set_title("");
    g.set_title("FUEL");
    g.redraw();
  }
};

struct groupbox_draw {
  void operator()(widget::groupbox& g) const
  {
    g.set_title("A title which is far too long for the small place of this group box");
  }
};


///////////////////////////////////////////////////////////////////////////////
// editfield

typedef widget::editfield edit_t;

edit_t::config_type edit_config(std::uint16_t mask, color::value_type border)
{
  const edit_t::config_type cfg = { { 0, 0, 60, 12 }, &place_font, 0U, mask, color::white, color::black, color::cyan, border };
  return cfg;
}

// what makes an edit field draw
struct edit_exercise {
  void operator()(edit_t& e) const
  {
    e.show_cursor(true);
    e.set_text("A text which is far too long for the small place of this field");
    e.set_cursor(0U);
    e.set_cursor(5U);
    e.insert('x');
    e.insert(0xE4U);
    e.erase();
    e.show_cursor(false);
    e.show_cursor(true);
    e.set_cursor(1000U);
    e.erase();
    e.insert('y');
    e.clear();
    e.insert('4');
    e.insert('2');
    e.set_cursor(1U);
    e.redraw();
  }
};

struct edit_draw {
  void operator()(edit_t& e) const
  {
    e.set_text("0123456789");
    e.set_cursor(3U);
    e.insert('x');
  }
};


///////////////////////////////////////////////////////////////////////////////
// spinbox

typedef widget::spinbox spin_t;

spin_t::config_type spin_config(std::uint8_t radius, color::value_type border)
{
  const spin_t::config_type cfg = { { 0, 0, 80, 20 }, radius, &place_font, 0, 100, 5, 1,
                                    color::white, color::black, color::gray04, border };
  return cfg;
}

// what makes a spinbox draw
struct spin_exercise {
  void operator()(spin_t& s) const
  {
    s.set_range(-1000, 1000);
    s.set_value(-1000);
    s.set_value(1000);
    s.set_value(0);
    const rect_type r = place_of(s);
    if (!r.empty()) {
      const vertex_type minus = { r.left, static_cast<std::int16_t>((r.top + r.bottom) / 2) };
      const vertex_type plus  = { static_cast<std::int16_t>(r.right - 1), minus.y };
      widget::base::event(plus,  widget::event_tap);
      widget::base::event(plus,  widget::event_long_tap);
      widget::base::event(minus, widget::event_long_tap);
      widget::base::event(minus, widget::event_tap);
    }
    widget::base::focus(widget::event_next);        // takes the focus: the frame around the value
    widget::base::focus(widget::event_next);
    widget::base::focus(widget::event_prev);
    s.set_value(1000);
    widget::base::focus(widget::event_next);        // wraps to the lower end
    widget::base::focus(widget::event_tap);         // the focus passes on and comes back
    s.set_range(0, 100);
    s.set_value(50);
    s.redraw();
  }
};

struct spin_draw {
  void operator()(spin_t& s) const
  {
    s.set_value(100);
    widget::base::focus(widget::event_next);
    s.set_value(0);
  }
};

} // namespace


TEST_CASE(widget_place_chart)
{
  place_head_type h;
  const rect_type small_rect = { 7, 5, 55, 37 };
  const rect_type large_rect = { 20, 10, 190, 110 };
  {
    // sweep: line with area, points, labels, thresholds
    widget::chart<8U, 3U> c(h, chart_config(chart_t::sweep, chart_series, false));
    CHECK_PLACE(h, c, small_rect, large_rect, chart_exercise());
    CHECK_PLACE_TINY(h, c, true, chart_exercise());
    CHECK_HIDDEN(h, c, chart_exercise());

    // plot and labels are laid out in the place: the frame of the plot starts right of the label column of 26 pixel
    // ("40.0" and 2 pixel) and ends above the label row of 9 pixel
    vic_test::place_ground(h);
    c.place(large_rect);
    c.clear();
    c.init();
    CHECK_EQ(h.pixel({ 46, 10 }), color::gray);
    CHECK_EQ(h.pixel({ 45, 10 }), color::black);
    CHECK_EQ(h.pixel({ 189, 100 }), color::gray);
    CHECK_EQ(h.pixel({ 189, 101 }), color::black);
    CHECK(count_color(h, { 20, 10, 46, 110 }, color::white) > 0U);      // value labels
    CHECK(count_color(h, { 46, 101, 190, 110 }, color::white) > 0U);    // x labels
    CHECK_EQ(count_color(h, { 46, 10, 190, 101 }, color::white), 0U);

    // a place with no room for the labels beside a plot shows the plot only
    vic_test::place_ground(h);
    c.place({ 20, 10, 46, 90 });
    c.init();
    CHECK_EQ(count_color(h, { 0, 0, 200, 120 }, color::white), 0U);
    CHECK_EQ(h.pixel({ 20, 10 }), color::gray);
    CHECK_EQ(h.pixel({ 45, 89 }), color::gray);
    vic_test::place_ground(h);
    c.place({ 20, 10, 190, 18 });         // one pixel too low for the label row
    c.init();
    CHECK_EQ(count_color(h, { 0, 0, 200, 120 }, color::white), 0U);
    CHECK_EQ(h.pixel({ 20, 17 }), color::gray);
    vic_test::place_ground(h);
    c.place({ 20, 10, 190, 19 });
    c.init();
    CHECK(count_color(h, { 20, 10, 190, 19 }, color::white) > 0U);
    CHECK_EQ(vic_test::place_drawn(h, { 20, 10, 190, 19 }, false), 0U);

    // values which are set while the chart is hidden are drawn when it is shown again
    static const std::int16_t vals[8] = { 0, 400, 100, 200, 300, 50, 400, 0 };
    c.place(large_rect);
    c.show(false);
    c.push(350);
    c.set_values(0U, vals, 8U);
    c.set_value(0U, 3U, 250);
    c.show(true);
    vic_test::place_ground(h);
    c.init();
    CHECK_EQ(c.get_value(0U, 1U), 400);
    CHECK_EQ(c.get_value(0U, 3U), 250);
    CHECK(count_color(h, large_rect, color::cyan) > 100U);
    CHECK_EQ(vic_test::place_drawn(h, large_rect, false), 0U);
  }
  {
    // shift: bars side by side
    widget::chart<8U, 3U> c(h, chart_config(chart_t::shift, chart_bars, false));
    CHECK_PLACE(h, c, small_rect, large_rect, chart_exercise());
    CHECK_PLACE_TINY(h, c, true, chart_exercise());
    CHECK_HIDDEN(h, c, chart_exercise());
  }
  {
    // sweep: stacked bars
    widget::chart<8U, 3U> c(h, chart_config(chart_t::sweep, chart_bars, true));
    CHECK_PLACE(h, c, small_rect, large_rect, chart_exercise());
    CHECK_PLACE_TINY(h, c, true, chart_exercise());
    CHECK_HIDDEN(h, c, chart_exercise());
  }
  {
    // xy plot
    widget::chart<8U, 3U> c(h, chart_config(chart_t::xy, chart_series, false));
    CHECK_PLACE(h, c, small_rect, large_rect, chart_exercise());
    CHECK_PLACE_TINY(h, c, true, chart_exercise());
    CHECK_HIDDEN(h, c, chart_exercise());
  }
  {
    // the label column takes 26 pixel, the label row 9 pixel
    sizes_head_type hs;
    widget::chart<8U, 3U> c(hs, chart_config(chart_t::sweep, chart_series, false));
    CHECK_SIZES(hs, c, 30, 20, chart_draw());
  }
}


TEST_CASE(widget_place_keyboard)
{
  place_head_type h;
  // 11 keys in a row and 4 rows: the small place has cells of 8 x 10 pixel, as small as the captions of the font
  const rect_type small_rect = { 7, 5, 95, 45 };
  const rect_type large_rect = { 4, 10, 196, 110 };
  {
    kb_t k(h, kb_config(3U, 1U, color::gray));
    CHECK_PLACE(h, k, small_rect, large_rect, kb_exercise());
    CHECK_PLACE_TINY(h, k, true, kb_exercise());
    CHECK_HIDDEN(h, k, kb_exercise());

    // the keys share the place: cells of 8 x 10 pixel in the small place
    vic_test::place_ground(h);
    k.set_layout(0U);
    k.place(small_rect);
    k.init();
    CHECK(vic_test::place_find(k, { 7, 5 }) == &k);
    CHECK(vic_test::place_find(k, { 94, 44 }) == &k);
    CHECK(vic_test::place_find(k, { 95, 44 }) == nullptr);
    CHECK_EQ(h.pixel({ 14, 10 }), color::black);                      // the gap right of the first key
    CHECK_EQ(h.pixel({ 15, 10 }), color::gray);                       // the border of the second key
    CHECK_EQ(h.pixel({ 10, 14 }), color::black);                      // the gap below the first key
    CHECK_EQ(h.pixel({ 10, 15 }), color::gray);                       // the border of the key below it
    widget::base::event({ 8, 6 }, widget::event_tap);
    CHECK_EQ(k.get_key(), 'q');
    widget::base::event({ 15, 6 }, widget::event_tap);
    CHECK_EQ(k.get_key(), 'w');

    // cells of 17 x 25 pixel in the large one
    vic_test::place_ground(h);
    k.place(large_rect);
    k.init();
    widget::base::event({ 20, 34 }, widget::event_tap);
    CHECK_EQ(k.get_key(), 'q');
    widget::base::event({ 21, 34 }, widget::event_tap);
    CHECK_EQ(k.get_key(), 'w');
    widget::base::event({ 20, 35 }, widget::event_tap);
    CHECK_EQ(k.get_key(), 'a');
    widget::base::event({ 195, 20 }, widget::event_tap);
    CHECK_EQ(k.get_key(), 0xFCU);                                     // u umlaut, the last key of the first row
    CHECK_EQ(vic_test::place_drawn(h, large_rect, false), 0U);

    // shift which is set while the keyboard is hidden is drawn when it is shown again
    const std::size_t normal = count_color(h, large_rect, color::white);
    k.show(false);
    k.set_shift(true, true);
    CHECK_EQ(count_color(h, large_rect, color::white), normal);
    vic_test::place_ground(h);
    k.show(true);
    k.init();
    CHECK(count_color(h, large_rect, color::white) > normal);       // upper case chars and a solid shift arrow
    widget::base::event({ 20, 34 }, widget::event_tap);
    CHECK_EQ(k.get_key(), 'Q');
  }
  {
    // no gap, no border, sharp corners: the symbols and captions reach the edges of the keys
    kb_t k(h, kb_config(0U, 0U, color::none));
    CHECK_PLACE(h, k, small_rect, large_rect, kb_exercise());
    CHECK_PLACE_TINY(h, k, true, kb_exercise());
    CHECK_HIDDEN(h, k, kb_exercise());
  }
  {
    kb_t k(h, kb_config(8U, 6U, color::gray));
    CHECK_PLACE(h, k, (rect_type{ 7, 5, 139, 69 }), large_rect, kb_draw());
    CHECK_PLACE_TINY(h, k, true, kb_draw());
    CHECK_HIDDEN(h, k, kb_draw());

    // a gap which is wider than the keys of a small place: no key, no caption, only the background
    vic_test::place_ground(h);
    k.place({ 7, 5, 73, 29 });
    k.init();
    kb_draw()(k);
    CHECK_EQ(count_color(h, { 7, 5, 73, 29 }, color::black), 66U * 24U);
    CHECK_EQ(vic_test::place_drawn(h, { 7, 5, 73, 29 }, false), 0U);
  }
  {
    // a single key from an empty place up to 14 x 14 pixel, without a gap: symbols and captions reach the edges
    sizes_head_type hs;
    kb_t::config_type cfg = kb_config(0U, 0U, color::none);
    cfg.layouts      = kb_single_layouts;
    cfg.layout_count = 8U;
    kb_t k(hs, cfg);
    CHECK_SIZES(hs, k, 14, 14, kb_single_draw());

    // a key of 5 pixel shows its symbol, the caption of 6 x 8 pixel is cut at the edge of the keyboard
    vic_test::place_ground(hs);
    k.place({ 9, 7, 14, 12 });
    k.set_layout(5U);
    CHECK(vic_test::place_drawn(hs, { 9, 7, 14, 12 }, true) == 25U);
    CHECK(vic_test::count_pixels(hs, color::white) > 0U);       // backspace arrow
    k.set_layout(7U);
    CHECK(vic_test::count_pixels(hs, color::white) > 0U);       // a part of the 'q'
    CHECK_EQ(vic_test::place_drawn(hs, { 9, 7, 14, 12 }, false), 0U);
  }
}


TEST_CASE(widget_place_list)
{
  place_head_type h;
  // two rows of 10 pixel inside the border and the focus frame
  const rect_type small_rect = { 7, 5, 47, 29 };
  const rect_type large_rect = { 20, 10, 180, 110 };
  {
    list_t l(h, list_config(color::gray));
    CHECK_PLACE(h, l, small_rect, large_rect, list_exercise());
    CHECK_PLACE_TINY(h, l, true, list_exercise());
    CHECK_HIDDEN(h, l, list_exercise());

    // the rows scroll to keep the selection visible in the place
    l.set_rows(list_rows, 8U);
    l.place(large_rect);
    l.init();
    l.set_selected(7U);
    CHECK_EQ(l.get_first(), 0U);                // 9 rows fit
    l.place(small_rect);
    CHECK_EQ(l.get_first(), 6U);                // 2 rows fit
    vic_test::place_ground(h);
    l.init();
    CHECK_EQ(l.row_at({ 20, 8 }), 6U);
    CHECK_EQ(l.row_at({ 20, 18 }), 7U);
    CHECK_EQ(l.row_at({ 20, 27 }), list_t::NONE);
    CHECK(count_color(h, { 9, 17, 42, 27 }, color::blue) > 200U);     // the selected row is the second one
    CHECK_EQ(count_color(h, { 9, 7, 42, 17 }, color::blue), 0U);
    CHECK(count_color(h, { 42, 7, 45, 27 }, color::white) > 0U);      // scrollbar
    l.place(large_rect);
    CHECK_EQ(l.get_first(), 0U);

    // a selection which is set while the list is hidden is drawn when it is shown again
    l.show(false);
    l.set_selected(2U);
    l.show(true);
    vic_test::place_ground(h);
    l.init();
    CHECK_EQ(l.get_selected(), 2U);
    CHECK(count_color(h, { 22, 32, 175, 42 }, color::blue) > 1000U);
    CHECK_EQ(count_color(h, { 22, 12, 175, 32 }, color::blue), 0U);
  }
  list_t::config_type cfg = list_config(color::none);
  cfg.scrollbar   = 12U;
  cfg.line_height = 1U;
  {
    // no border, rows which are lower than the font, a scrollbar which is wider than a small place
    list_t l(h, cfg);
    CHECK_PLACE(h, l, small_rect, large_rect, list_exercise());
    CHECK_PLACE_TINY(h, l, true, list_exercise());
    CHECK_HIDDEN(h, l, list_exercise());
  }
  {
    sizes_head_type hs;
    list_t l(hs, list_config(color::gray));
    CHECK_SIZES(hs, l, 24, 24, list_draw());
  }
  {
    // rows of one pixel: a scrollbar in a place which is lower than its thumb of 3 pixel
    sizes_head_type hs;
    list_t l(hs, cfg);
    CHECK_SIZES(hs, l, 16, 8, list_draw());
  }
}


TEST_CASE(widget_place_groupbox)
{
  place_head_type h;
  // the title of 24 pixel fits right of the corner
  const rect_type small_rect = { 7, 5, 47, 25 };
  const rect_type large_rect = { 20, 30, 180, 100 };
  const widget::groupbox::config_type cfg      = { { 0, 0, 60, 40 }, 4U, &place_font, "FUEL", color::gray, color::white, color::black };
  const widget::groupbox::config_type cfg_bare = { { 0, 0, 60, 40 }, 40U, nullptr, "FUEL", color::gray, color::white, color::none };
  const widget::groupbox::config_type cfg_round = { { 0, 0, 200, 120 }, 40U, &place_font, "FUEL", color::gray, color::white, color::black };
  {
    widget::groupbox g(h, cfg);
    CHECK_PLACE(h, g, small_rect, large_rect, groupbox_exercise());
    CHECK_PLACE_TINY(h, g, true, groupbox_exercise());
    CHECK_HIDDEN(h, g, groupbox_exercise());

    // frame and title are inside the place: the frame starts half the font height below its top
    vic_test::place_ground(h);
    g.place(large_rect);
    g.init();
    CHECK_EQ(h.pixel({ 100, 34 }), color::gray);                          // top border
    CHECK_EQ(count_color(h, { 60, 30, 180, 34 }, vic_test::PLACE_GROUND), 120U * 4U);
    CHECK(count_color(h, { 28, 30, 52, 38 }, color::white) > 0U);         // title, 4 pixel right of the corner
    CHECK_EQ(count_color(h, { 26, 30, 54, 38 }, color::gray), 0U);        // cut into the border
    CHECK_EQ(h.pixel({ 25, 34 }), color::gray);
    CHECK_EQ(h.pixel({ 54, 34 }), color::gray);
    CHECK_EQ(h.pixel({ 179, 60 }), color::gray);
    CHECK_EQ(h.pixel({ 100, 99 }), color::gray);
    CHECK(vic_test::place_find(g, { 100, 34 }) == &g);
    CHECK(vic_test::place_find(g, { 100, 33 }) == nullptr);

    // a title which reaches over the right edge of the frame is cut and ends with three dots: "FU..." in the
    // room of 30 pixel, 2 pixel are left for the background of the title
    vic_test::place_ground(h);
    g.place(small_rect);
    g.set_title("FUEL PUMP");
    g.init();
    const std::size_t dot = count_color(h, { 27, 5, 33, 13 }, color::white);
    CHECK(dot > 0U);
    CHECK_EQ(count_color(h, { 33, 5, 39, 13 }, color::white), dot);
    CHECK_EQ(count_color(h, { 39, 5, 45, 13 }, color::white), dot);
    CHECK(count_color(h, { 15, 5, 21, 13 }, color::white) > dot);         // 'F'
    CHECK(count_color(h, { 21, 5, 27, 13 }, color::white) > dot);         // 'U'
    CHECK_EQ(count_color(h, { 45, 5, 47, 25 }, color::white), 0U);
    CHECK_EQ(count_color(h, { 13, 5, 47, 13 }, color::gray), 0U);         // the title is cut into the border
    CHECK_EQ(vic_test::place_drawn(h, small_rect, false), 0U);

    // a title which is set while the group box is hidden is drawn when it is shown again
    g.show(false);
    g.set_title("OIL");
    CHECK_EQ(count_color(h, { 27, 5, 33, 13 }, color::white), dot);
    vic_test::place_ground(h);
    g.show(true);
    g.init();
    CHECK(count_color(h, { 15, 5, 33, 13 }, color::white) > 3U * dot);
    CHECK_EQ(count_color(h, { 33, 5, 47, 25 }, color::white), 0U);
  }
  {
    // no font and no background: the frame takes the complete place
    widget::groupbox g(h, cfg_bare);
    CHECK_PLACE(h, g, small_rect, large_rect, groupbox_exercise());
    CHECK_PLACE_TINY(h, g, true, groupbox_exercise());
    CHECK_HIDDEN(h, g, groupbox_exercise());
    vic_test::place_ground(h);
    g.place(large_rect);
    g.init();
    CHECK_EQ(h.pixel({ 100, 30 }), color::gray);
    CHECK_EQ(h.pixel({ 20, 65 }), color::gray);
  }
  {
    // the corner radius of 40 pixel is limited to half of the smaller side of the frame: 8 pixel in the small place,
    // the title starts 4 pixel right of the corner and fits
    widget::groupbox g(h, cfg_round);
    CHECK_PLACE(h, g, small_rect, large_rect, groupbox_exercise());
    CHECK_PLACE_TINY(h, g, true, groupbox_exercise());
    CHECK_HIDDEN(h, g, groupbox_exercise());
    vic_test::place_ground(h);
    g.place(small_rect);
    g.init();
    CHECK(count_color(h, { 19, 5, 43, 13 }, color::white) > 0U);
    CHECK_EQ(count_color(h, { 7, 5, 19, 13 }, color::white), 0U);
    CHECK_EQ(count_color(h, { 43, 5, 47, 13 }, color::white), 0U);
    CHECK_EQ(h.pixel({ 16, 9 }), color::gray);                            // top border between the corner and the title
    CHECK_EQ(h.pixel({ 7, 9 }), vic_test::PLACE_GROUND);                  // round corner
  }
  {
    sizes_head_type hs;
    widget::groupbox g(hs, cfg);
    CHECK_SIZES(hs, g, 30, 14, groupbox_draw());
  }
}


TEST_CASE(widget_place_editfield)
{
  place_head_type h;
  // as high as the font inside the border, 4 chars wide
  const rect_type small_rect = { 7, 5, 37, 15 };
  const rect_type large_rect = { 20, 30, 180, 100 };
  {
    edit_t e(h, edit_config(0U, color::gray));
    CHECK_PLACE(h, e, small_rect, large_rect, edit_exercise());
    CHECK_PLACE_TINY(h, e, true, edit_exercise());
    CHECK_HIDDEN(h, e, edit_exercise());

    // the text is scrolled anew in the place, so the cursor is visible
    e.place(large_rect);
    e.set_text("0123456789");                                       // 60 pixel, the cursor is at its end
    CHECK_EQ(count_color(h, { 83, 30, 84, 100 }, color::cyan), 8U);
    vic_test::place_ground(h);
    e.place(small_rect);
    e.init();
    CHECK_EQ(count_color(h, small_rect, color::cyan), 8U);
    CHECK_EQ(count_color(h, { 33, 5, 34, 15 }, color::cyan), 8U);   // at the right end of the text area
    vic_test::place_ground(h);
    e.place(large_rect);
    e.init();
    CHECK_EQ(count_color(h, { 83, 30, 84, 100 }, color::cyan), 8U);
    CHECK_EQ(e.cursor_at({ 23, 60 }), 0U);
    CHECK_EQ(e.cursor_at({ 60, 60 }), 6U);

    // a text which is set while the field is hidden is drawn when it is shown again
    e.show(false);
    e.set_text("42");
    e.insert('1');
    CHECK_EQ(count_color(h, { 83, 30, 84, 100 }, color::cyan), 8U);
    e.show(true);
    vic_test::place_ground(h);
    e.init();
    CHECK_EQ(count_color(h, large_rect, color::cyan), 8U);
    CHECK_EQ(count_color(h, { 41, 30, 42, 100 }, color::cyan), 8U);
    CHECK(count_color(h, { 23, 30, 41, 100 }, color::white) > 0U);
  }
  {
    // mask char, no border
    edit_t e(h, edit_config('*', color::none));
    CHECK_PLACE(h, e, small_rect, large_rect, edit_exercise());
    CHECK_PLACE_TINY(h, e, true, edit_exercise());
    CHECK_HIDDEN(h, e, edit_exercise());
  }
  {
    // drawn dots
    edit_t e(h, edit_config(edit_t::MASK_DOT, color::gray));
    CHECK_PLACE(h, e, small_rect, large_rect, edit_exercise());
    CHECK_PLACE_TINY(h, e, true, edit_exercise());
    CHECK_HIDDEN(h, e, edit_exercise());
  }
  {
    sizes_head_type hs;
    edit_t e(hs, edit_config(0U, color::gray));
    CHECK_SIZES(hs, e, 20, 12, edit_draw());
  }
}


TEST_CASE(widget_place_spinbox)
{
  place_head_type h;
  // two cells of 10 x 10 pixel and a value cell for "-100.0"
  const rect_type small_rect = { 7, 5, 67, 15 };
  const rect_type large_rect = { 20, 30, 180, 100 };
  {
    spin_t s(h, spin_config(3U, color::gray));
    CHECK_PLACE(h, s, small_rect, large_rect, spin_exercise());
    CHECK_PLACE_TINY(h, s, true, spin_exercise());
    CHECK_HIDDEN(h, s, spin_exercise());
  }
  {
    spin_t s(h, spin_config(0U, color::none));
    CHECK_PLACE(h, s, small_rect, large_rect, spin_exercise());
    CHECK_PLACE_TINY(h, s, true, spin_exercise());
    CHECK_HIDDEN(h, s, spin_exercise());

    // the minus and plus cells follow the height of the place: squares of 70 pixel, the value with its focus
    // frame between them
    s.place(large_rect);
    if (!s.has_focus()) {
      widget::base::focus(widget::event_next);
    }
    vic_test::place_ground(h);
    s.init();
    CHECK_EQ(count_color(h, { 20, 30, 90, 100 }, vic_test::PLACE_GROUND), 0U);
    CHECK_EQ(h.pixel({ 89, 31 }), color::gray04);
    CHECK_EQ(h.pixel({ 90, 31 }), vic_test::PLACE_GROUND);      // one pixel between the cells
    CHECK_EQ(h.pixel({ 91, 31 }), color::white);
    CHECK_EQ(h.pixel({ 92, 31 }), color::black);
    CHECK_EQ(h.pixel({ 110, 31 }), color::gray04);
    CHECK_EQ(h.pixel({ 55, 65 }), color::white);                // minus sign
    CHECK_EQ(h.pixel({ 145, 56 }), color::white);               // plus sign
    widget::base::event({ 179, 99 }, widget::event_tap);
    CHECK_EQ(s.get_value(), 55);
    widget::base::event({ 89, 31 }, widget::event_tap);
    CHECK_EQ(s.get_value(), 50);
    widget::base::event({ 91, 31 }, widget::event_tap);         // the value cell
    CHECK_EQ(s.get_value(), 50);

    // a place which is less than two squares wide is shared by the cells
    vic_test::place_ground(h);
    s.place({ 20, 30, 50, 100 });
    s.init();
    CHECK_EQ(count_color(h, { 20, 30, 50, 100 }, color::gray04) + count_color(h, { 20, 30, 50, 100 }, color::white), 30U * 70U);
    CHECK_EQ(vic_test::place_drawn(h, { 20, 30, 50, 100 }, false), 0U);
    widget::base::event({ 34, 60 }, widget::event_tap);
    CHECK_EQ(s.get_value(), 45);
    widget::base::event({ 35, 60 }, widget::event_tap);
    CHECK_EQ(s.get_value(), 50);

    // a value which is set while the spinbox is hidden is drawn when it is shown again
    vic_test::place_ground(h);
    s.place({ 20, 30, 180, 50 });
    s.init();
    const std::size_t before = count_color(h, { 42, 31, 138, 49 }, color::white);     // "5.0"
    s.show(false);
    s.set_value(100);
    CHECK_EQ(count_color(h, { 42, 31, 138, 49 }, color::white), before);
    vic_test::place_ground(h);
    s.show(true);
    s.init();
    CHECK_EQ(s.get_value(), 100);
    CHECK(count_color(h, { 42, 31, 138, 49 }, color::white) > before);                // "10.0"
    CHECK_EQ(count_color(h, { 42, 31, 78, 49 }, color::black), 36U * 18U);
  }
  {
    sizes_head_type hs;
    spin_t s(hs, spin_config(3U, color::gray));
    CHECK_SIZES(hs, s, 36, 12, spin_draw());
  }
}
