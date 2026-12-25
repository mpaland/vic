///////////////////////////////////////////////////////////////////////////////
// vic unit tests - place() and show() of the widgets: menu, qrcode, roller, textinput, msgbox, editor
///////////////////////////////////////////////////////////////////////////////

#include "vic_test.h"
#include "helpers.h"
#include "io_stub.h"
#include "widget_place.h"

#include "widget/menu.h"
#include "widget/qrcode.h"
#include "widget/roller.h"
#include "widget/msgbox.h"
#include "widget/editfield.h"
#include "widget/keyboard.h"
#include "widget/editor.h"
#include "widget/textinput.h"
#include "font/LCD_6x8.h"
#include "head/memory.h"
#include <string.h>

using namespace vic;


namespace {

typedef head::memory<200U, 120U> b_head_type;

font::LCD_6x8 b_font;

const rect_type B_SCREEN = { 0, 0, 200, 120 };


// touch events all over the screen: taps and a finger which is dragged down every column
void touch_all()
{
  for (std::int16_t x = 2; x < 200; x = static_cast<std::int16_t>(x + 9)) {
    for (std::int16_t y = 1; y < 120; y = static_cast<std::int16_t>(y + 4)) {
      widget::base::event({ x, y }, widget::event_down);
    }
    widget::base::event({ x, 119 }, widget::event_up);
    for (std::int16_t y = 1; y < 120; y = static_cast<std::int16_t>(y + 7)) {
      widget::base::event({ x, y }, widget::event_tap);
    }
  }
}


// down, up and tap at a point
void tap_at(vertex_type v, widget::event_type ev = widget::event_tap)
{
  widget::base::event(v, widget::event_down);
  widget::base::event(v, widget::event_up);
  widget::base::event(v, ev);
}


// true if two heads show the same picture
bool same_picture(const b_head_type& a, const b_head_type& b)
{
  for (std::int16_t y = 0; y < 120; ++y) {
    for (std::int16_t x = 0; x < 200; ++x) {
      if (a.pixel({ x, y }) != b.pixel({ x, y })) {
        return false;
      }
    }
  }
  return true;
}


///////////////////////////////////////////////////////////////////////////////
// menu

bool         b_beep   = true;
std::int32_t b_volume = 40;
std::int32_t b_power  = 0;
const widget::menu::value_type b_volume_value = { &b_volume, 0, 100, 20, 0U, " %", nullptr };
const widget::menu::radio_type b_power_low    = { &b_power, 0 };
const widget::menu::radio_type b_power_high   = { &b_power, 1 };
const widget::menu::item_type  b_audio_items[] = {
  { "Beep",   widget::menu::ITEM_CHECK,  1U, &b_beep },
  { "Volume", widget::menu::ITEM_VALUE,  2U, &b_volume_value },
  { "OK",     widget::menu::ITEM_OK,     3U, nullptr },
  { "Cancel", widget::menu::ITEM_CANCEL, 4U, nullptr } };
const widget::menu::node_type  b_audio = { "Audio settings with a long title", b_audio_items, 4U };
const widget::menu::item_type  b_root_items[] = {
  { "Audio",                     widget::menu::ITEM_SUB,    0U, &b_audio },
  { "Low power",                 widget::menu::ITEM_RADIO,  5U, &b_power_low },
  { "High power",                widget::menu::ITEM_RADIO,  6U, &b_power_high },
  { "Name of the device",        widget::menu::ITEM_TEXT,   7U, "A long name" },
  { "Info",                      widget::menu::ITEM_ACTION, 8U, nullptr } };
const widget::menu::node_type  b_root = { "Settings", b_root_items, 5U };

// The menu itself is never hit: its list takes the events and the focus. With the probe the checks of the
// contract find the list where they look for the widget
struct menu_probe {
  widget::menu& m;

  void show(bool on)                { m.show(on); }
  bool visible() const              { return m.visible(); }
  void place(const rect_type& rect) { m.place(rect); }
  void init()                       { m.init(); }
  operator widget::base&()          { return m.get_list(); }
  widget::base* operator&()         { return &m.get_list(); }
};

// ENTER of a device with buttons
void enter(widget::event_type ev = widget::event_tap)
{
  widget::base::focus(widget::event_down);
  widget::base::focus(widget::event_up);
  widget::base::focus(ev);
}

struct menu_exercise {
  void operator()(menu_probe& p) const
  {
    widget::menu& m = p.m;
    b_beep = true; b_volume = 40; b_power = 0;
    m.set_root(b_root);
    widget::base::focus(widget::event_next);        // the list takes the focus at "Audio"
    enter();                                        // the Audio page
    enter();                                        // Beep off
    widget::base::focus(widget::event_next);
    enter();                                        // Volume: edit mode
    widget::base::focus(widget::event_next);
    widget::base::focus(widget::event_next);
    widget::base::focus(widget::event_prev);
    enter();                                        // accepted
    enter(widget::event_long_tap);                  // the page is cancelled: back to the root
    for (int i = 0; i < 4; ++i) {                   // all rows of the root, the rows scroll
      widget::base::focus(widget::event_next);
      enter();
    }
    b_power = 0;
    m.refresh();
    m.get_list().set_selected(0U);
    enter();                                        // the Audio page again
    m.back();
    touch_all();                                    // taps and dragging all over the menu
    m.set_root(b_root);
    m.redraw();
  }
};


///////////////////////////////////////////////////////////////////////////////
// qrcode

typedef widget::qrcode<3U> b_qr_type;

struct qrcode_exercise {
  void operator()(b_qr_type& q) const
  {
    q.set_text("12345");                            // version 1
    q.set_text("HELLO WORLD");                      // the same version: only the changed modules are drawn
    q.set_text("https://github.com/mpaland/vic");   // version 3: the widget is redrawn
    q.set_text("A");                                // version 1 again
    q.redraw();
    touch_all();
  }
};


///////////////////////////////////////////////////////////////////////////////
// roller

const char* const b_options[] = { "Mon", "Tue", "Wed", "Thu", "Fri" };

struct roller_exercise {
  void operator()(widget::roller& r) const
  {
    r.set_range(-100, 100, 5, 1U, 2U);              // "-10.0" is wider than the small place
    r.set_value(100);
    r.set_value(-100);
    r.set_options(b_options, 5U);
    r.set_selected(4U);
    r.set_selected(0U);
    r.refresh();
    widget::base::focus(widget::event_next);        // the focus frame
    widget::base::focus(widget::event_next);
    widget::base::focus(widget::event_prev);
    widget::base::focus(widget::event_prev);
    widget::base::focus(widget::event_tap);
    touch_all();                                    // dragging and taps on the outer slots
    r.set_selected(0U);
    r.redraw();
  }
};


///////////////////////////////////////////////////////////////////////////////
// msgbox

widget::msgbox::config_type msgbox_config()
{
  const widget::msgbox::config_type cfg = { 0U, 3U, 4U, &b_font, nullptr,
                                            color::white, color::gray, color::gray12,
                                            color::yellow, color::blue,
                                            color::darkgray, color::red, color::none };
  return cfg;
}


///////////////////////////////////////////////////////////////////////////////
// editor

struct b_count_type {
  int tap;
  int long_tap;
};

void b_count_event(widget::base& w, vertex_type v, widget::event_type ev, void* arg)
{
  (void)w; (void)v;
  b_count_type* c = static_cast<b_count_type*>(arg);
  c->tap      += (ev == widget::event_tap) ? 1 : 0;
  c->long_tap += (ev == widget::event_long_tap) ? 1 : 0;
}



///////////////////////////////////////////////////////////////////////////////
// textinput

// border 1, padding 2, LCD 6x8: a caption bar of 11 pixel, a field of 12 pixel, the keyboard takes the rest
widget::textinput::config_type textinput_config()
{
  const widget::textinput::config_type cfg = { { 0, 0, 0, 0 }, 3U, 2U, 1U, 0U, 0U, &b_font, nullptr, nullptr, 0U,
                                               color::white, color::gray, color::magenta,
                                               color::yellow, color::blue,
                                               color::black, color::cyan,
                                               color::darkgray, color::green, color::red, color::black };
  return cfg;
}

// everything which makes an open box draw; the box is open again at the end
void textinput_exercise(widget::textinput& in)
{
  in.show("A caption which is far too long for the caption bar of a small box", "A text which is too long for the field");
  touch_all();                                      // types, switches the layout, sooner or later enter or cancel
  in.show("Find", "ab");
  in.show_cursor(false);
  in.show_cursor(true);
  const rect_type k = in.get_keyboard_rect();
  tap_at({ static_cast<std::int16_t>(k.left + 3), static_cast<std::int16_t>(k.top + 3) });    // 'q' or the first key
  tap_at({ static_cast<std::int16_t>(k.left + 3), static_cast<std::int16_t>(k.bottom - 3) }); // the layout switch
  const rect_type f = in.get_field_rect();
  tap_at({ static_cast<std::int16_t>(f.left + 3), static_cast<std::int16_t>(f.top + 3) });    // the cursor
  widget::base::focus(widget::event_next);
  enter();
  in.close(true);
  in.show("Find", "ab");
  in.redraw();
}

} // namespace


TEST_CASE(widget_place_menu)
{
  b_head_type h;
  const widget::menu::config_type cfg = { { { 0, 0, 64, 54 }, &b_font, 0U, 3U, color::white, color::black, color::yellow, color::blue, color::gray }, true };
  widget::menu m(h, cfg);
  menu_probe probe = { m };
  // the title row and one row of the list, 10 pixel each, the border and the focus frame of the list around the row
  CHECK_PLACE(h, probe, (rect_type{ 7, 5, 71, 29 }), (rect_type{ 20, 30, 180, 100 }), menu_exercise());
  CHECK_PLACE_TINY(h, probe, true, menu_exercise());

  // the title row at the top of the place, the list below it
  vic_test::place_ground(h);
  m.place({ 20, 30, 180, 100 });
  m.init();
  CHECK_EQ(h.pixel({ 20, 30 }), color::blue);               // title row
  CHECK_EQ(h.pixel({ 179, 39 }), color::blue);
  CHECK_EQ(h.pixel({ 20, 40 }), color::gray);               // border of the list
  CHECK_EQ(h.pixel({ 179, 99 }), color::gray);
  CHECK(widget::base::event({ 100, 35 }, widget::event_tap) == nullptr);    // the title row takes no event
  CHECK(widget::base::event({ 100, 45 }, widget::event_tap) == &m.get_list());
  CHECK(m.get_node() == &b_audio);                          // the tap on the first row opened the page

  // a page opened while the menu is hidden is drawn when it is shown again, like by a menu which was never hidden
  m.show(false);
  CHECK(!m.visible());
  CHECK(!m.get_list().visible());
  vic_test::place_ground(h);
  CHECK(widget::base::focus(widget::event_next) != &m.get_list());    // it had the focus, a hidden widget loses it
  m.set_root(b_root);
  m.get_list().set_selected(2U);
  m.refresh();
  m.redraw();
  CHECK_EQ(vic_test::place_drawn(h, B_SCREEN, true), 0U);
  m.show(true);
  m.init();
  CHECK_EQ(vic_test::place_drawn(h, { 20, 30, 180, 100 }, false), 0U);
  b_head_type h2;
  widget::menu ref(h2, cfg);
  vic_test::place_ground(h2);
  ref.place({ 20, 30, 180, 100 });
  ref.set_root(b_root);
  ref.get_list().set_selected(2U);
  ref.init();
  CHECK(same_picture(h, h2));
}


TEST_CASE(widget_place_textinput)
{
  b_head_type h;
  widget::textinput in(h, textinput_config());
  CHECK((in.get_field_rect() == rect_type{ 3, 13, 197, 25 }));         // the whole screen

  // a modal box: the contract of place() without the hit checks, an open box takes the events of the whole screen.
  // The small place: a QWERTY keyboard with keys of 10 x 9 pixel
  const rect_type rects[3] = { { 5, 4, 111, 72 }, { 20, 10, 190, 115 }, { 5, 4, 111, 72 } };
  for (std::size_t i = 0U; i < 3U; ++i) {
    const rect_type& r = rects[i];
    vic_test::place_ground(h);
    in.show(true);
    in.place(r);
    in.init();
    textinput_exercise(in);
    CHECK_EQ(vic_test::place_drawn(h, r, false), 0U);
    CHECK(vic_test::place_drawn(h, r, true) > 0U);
    CHECK(in.is_open());
    // the field and the keyboard are inside the box
    const rect_type f = in.get_field_rect(), k = in.get_keyboard_rect();
    CHECK((f.left == r.left + 3) && (f.top == r.top + 13) && (f.right == r.right - 3) && (f.bottom == r.top + 25));
    CHECK((k.left == r.left + 3) && (k.top == r.top + 27) && (k.right == r.right - 3) && (k.bottom == r.bottom - 3));
    CHECK(widget::base::event({ static_cast<std::int16_t>(r.left - 1), r.top }, widget::event_down) == &in);    // modal
    CHECK(widget::base::event({ static_cast<std::int16_t>(k.left + 3), static_cast<std::int16_t>(k.top + 3) }, widget::event_down) != &in);
    widget::base::event({ static_cast<std::int16_t>(k.left + 3), static_cast<std::int16_t>(k.top + 3) }, widget::event_up);
  }

  // hidden: no pixel, no event, no focus
  const rect_type& r = rects[2];
  const vertex_type center = { static_cast<std::int16_t>((r.left + r.right) / 2), static_cast<std::int16_t>((r.top + r.bottom) / 2) };
  in.show(false);
  CHECK(!in.visible());
  vic_test::place_ground(h);
  in.init();
  textinput_exercise(in);
  CHECK_EQ(vic_test::place_drawn(h, B_SCREEN, true), 0U);
  CHECK(widget::base::event(center, widget::event_tap) == nullptr);
  CHECK(widget::base::event({ 0, 0 }, widget::event_tap) == nullptr);
  CHECK(widget::base::focus(widget::event_next) == nullptr);
  CHECK(in.is_open());                                                 // opened by show("Find") while it was hidden
  CHECK(strcmp(in.get_text(), "ab") == 0);

  // shown again: init() draws the open box, like a box which was never hidden
  in.show(true);
  CHECK(in.visible());
  in.init();
  CHECK(vic_test::place_drawn(h, r, true) > 0U);
  CHECK_EQ(vic_test::place_drawn(h, r, false), 0U);
  {
    b_head_type h2;
    widget::textinput ref(h2, textinput_config());
    vic_test::place_ground(h2);
    ref.place(r);
    ref.show("Find", "ab");
    CHECK(same_picture(h, h2));
    ref.close();
  }
  CHECK(widget::base::event({ 0, 0 }, widget::event_tap) == &in);
  in.close();

  // a closed box draws nothing
  vic_test::place_ground(h);
  in.init();
  in.redraw();
  CHECK_EQ(vic_test::place_drawn(h, B_SCREEN, true), 0U);

  // a place which is too small, down to an empty one (not the whole screen): nothing outside of it
  const rect_type tiny[5] = { { 21, 17, 61, 47 }, { 21, 17, 29, 23 }, { 21, 17, 24, 19 }, { 21, 17, 22, 18 }, { 21, 17, 21, 17 } };
  for (std::size_t i = 0U; i < 5U; ++i) {
    vic_test::place_ground(h);
    in.place(tiny[i]);
    in.init();
    textinput_exercise(in);
    CHECK_EQ(vic_test::place_drawn(h, tiny[i], false), 0U);
    in.close();
  }
  in.place({ 0, 0, 0, 0 });
  in.show("Find");
  CHECK_EQ(vic_test::place_drawn(h, B_SCREEN, true), 0U);
  in.close();
}


TEST_CASE(widget_place_qrcode)
{
  b_head_type h;
  const b_qr_type::config_type cfg = { { 0, 0, 30, 30 }, b_qr_type::ecc_medium, 2U, color::black, color::white };
  b_qr_type q(h, cfg);
  // version 1 with its quiet zone is 25 modules: one pixel per module in the small place
  CHECK_PLACE(h, q, (rect_type{ 7, 5, 34, 31 }), (rect_type{ 20, 30, 180, 100 }), qrcode_exercise());
  CHECK_PLACE_TINY(h, q, true, qrcode_exercise());

  // the module size follows the place: 70 / 25 = 2 pixel, the 42 pixel of the code are centered
  vic_test::place_ground(h);
  q.place({ 20, 30, 180, 100 });
  q.init();
  CHECK_EQ(q.get_version(), 1U);
  CHECK_EQ(h.pixel({ 78, 44 }), color::white);        // quiet zone
  CHECK_EQ(h.pixel({ 79, 44 }), color::black);        // the top left finder pattern: a dark ring, a light ring
  CHECK_EQ(h.pixel({ 80, 45 }), color::black);
  CHECK_EQ(h.pixel({ 81, 46 }), color::white);
  CHECK_EQ(h.pixel({ 82, 47 }), color::white);
  CHECK_EQ(h.pixel({ 83, 48 }), color::black);
  CHECK_EQ(h.pixel({ 120, 44 }), color::black);       // the right end of the top right finder pattern
  CHECK_EQ(h.pixel({ 121, 44 }), color::white);
  CHECK_EQ(h.pixel({ 79, 85 }), color::black);        // the bottom end of the bottom left finder pattern
  CHECK_EQ(h.pixel({ 79, 86 }), color::white);

  // a text set while the widget is hidden is drawn when it is shown again
  q.show(false);
  CHECK(q.set_text("https://github.com/mpaland/vic"));
  CHECK_EQ(q.get_version(), 3U);
  CHECK_EQ(h.pixel({ 71, 36 }), color::white);        // the old code is still there
  q.show(true);
  q.init();
  CHECK_EQ(h.pixel({ 71, 36 }), color::black);        // version 3: 29 modules of 2 pixel, from 71 to 129
  CHECK_EQ(h.pixel({ 128, 36 }), color::black);
  CHECK_EQ(h.pixel({ 129, 36 }), color::white);
}


TEST_CASE(widget_place_roller)
{
  b_head_type h;
  const widget::roller::config_type cfg = { { 0, 0, 24, 16 }, &b_font, 0U, 0U, true, true,
                                            color::white, color::black, color::black, color::white, color::gray };
  widget::roller r(h, cfg);
  // one slot of 12 pixel with the border and the focus frame around it, like the rect of the configuration
  CHECK_PLACE(h, r, (rect_type{ 7, 5, 31, 21 }), (rect_type{ 20, 30, 180, 100 }), roller_exercise());
  CHECK_PLACE_TINY(h, r, true, roller_exercise());

  // the number of slots follows the place: 66 pixel are 5 slots from 35 to 95, a tap on the top one goes 2 back
  r.place({ 20, 30, 180, 100 });
  r.init();
  r.set_options(b_options, 5U);
  widget::base::event({ 100, 36 }, widget::event_tap);
  CHECK_EQ(r.get_selected(), 3U);
  widget::base::event({ 100, 94 }, widget::event_tap);
  CHECK_EQ(r.get_selected(), 0U);
  // a single slot: there is no outer slot to tap
  r.place({ 7, 5, 31, 21 });
  r.init();
  widget::base::event({ 19, 8 }, widget::event_tap);
  widget::base::event({ 19, 18 }, widget::event_tap);
  CHECK_EQ(r.get_selected(), 0U);
  // 3 slots of 12 pixel in 40 pixel, the 4 pixel which are left are cleared: 2 above and 2 below the slots
  vic_test::place_ground(h);
  r.place({ 50, 10, 90, 54 });
  r.init();
  CHECK_EQ(vic_test::place_drawn(h, { 50, 10, 90, 54 }, false), 0U);
  CHECK_EQ(h.pixel({ 60, 12 }), color::black);        // the space above the slots
  CHECK_EQ(h.pixel({ 53, 27 }), color::white);        // the center slot in the sel color
  CHECK_EQ(h.pixel({ 53, 37 }), color::white);
  CHECK_EQ(h.pixel({ 53, 38 }), color::black);
  widget::base::event({ 70, 40 }, widget::event_tap); // the slot below the center
  CHECK_EQ(r.get_selected(), 1U);

  // an option selected while the widget is hidden is drawn when it is shown again
  r.show(false);
  vic_test::place_ground(h);
  r.set_selected(3U);
  r.refresh();
  CHECK(widget::base::focus(widget::event_next) != &r);     // it had the focus, a hidden widget loses it
  CHECK_EQ(vic_test::place_drawn(h, B_SCREEN, true), 0U);
  CHECK_EQ(r.get_selected(), 3U);
  r.show(true);
  r.init();
  b_head_type h2;                                     // a roller which was never hidden draws the same picture
  widget::roller ref2(h2, cfg);
  vic_test::place_ground(h2);
  ref2.place({ 50, 10, 90, 54 });
  ref2.set_options(b_options, 5U);
  ref2.set_selected(3U);
  ref2.init();
  CHECK(same_picture(h, h2));
}


TEST_CASE(widget_place_msgbox)
{
  b_head_type h;
  widget::msgbox mb(h, msgbox_config());
  vic_test::place_ground(h);
  mb.show("Delete", "Delete the log file?", widget::msgbox::ICON_QUESTION, "Yes\nNo", 1U);
  CHECK(vic_test::place_drawn(h, B_SCREEN, true) > 0U);
  const vertex_type yes = { static_cast<std::int16_t>(mb.get_button_rect(0U).left + 3), static_cast<std::int16_t>(mb.get_button_rect(0U).top + 3) };
  CHECK(widget::base::event(yes, widget::event_down) == &mb);
  widget::base::event(yes, widget::event_up);

  // hidden: no pixel, no event, no focus, whatever is done with the box
  mb.show(false);
  CHECK(!mb.visible());
  vic_test::place_ground(h);
  mb.init();
  mb.redraw();
  mb.anti_aliasing_enable(true);
  mb.anti_aliasing_enable(false);
  CHECK(widget::base::event(yes, widget::event_down) != &mb);
  CHECK(widget::base::event(yes, widget::event_up) != &mb);
  CHECK(widget::base::event(yes, widget::event_tap) != &mb);
  CHECK(widget::base::focus(widget::event_next) != &mb);
  CHECK(widget::base::focus(widget::event_down) != &mb);
  CHECK(widget::base::focus(widget::event_tap) != &mb);
  CHECK(mb.is_open());                                // the hidden box was not closed by the tap
  CHECK_EQ(mb.get_selected(), 1U);
  // a message shown while the box is hidden
  mb.show("Battery", "The battery is low", widget::msgbox::ICON_WARNING, "OK\nOff");
  CHECK(mb.is_open());
  CHECK_EQ(vic_test::place_drawn(h, B_SCREEN, true), 0U);

  // shown again: init() draws the open box, like a box which was never hidden
  mb.show(true);
  CHECK(mb.visible());
  mb.init();
  CHECK(vic_test::place_drawn(h, B_SCREEN, true) > 0U);
  {
    b_head_type h2;
    widget::msgbox ref(h2, msgbox_config());
    vic_test::place_ground(h2);
    ref.show("Battery", "The battery is low", widget::msgbox::ICON_WARNING, "OK\nOff");
    CHECK(same_picture(h, h2));
    ref.close();
  }
  // it takes the events again
  const vertex_type off = { static_cast<std::int16_t>(mb.get_button_rect(1U).left + 3), static_cast<std::int16_t>(mb.get_button_rect(1U).top + 3) };
  CHECK(widget::base::event(off, widget::event_down) == &mb);
  CHECK_EQ(h.pixel(off), color::red);                 // pressed
  widget::base::event(off, widget::event_up);
  CHECK(widget::base::event(off, widget::event_tap) == &mb);
  CHECK(!mb.is_open());
  CHECK_EQ(mb.get_result(), 1U);

  // a closed box draws nothing, hidden or not
  vic_test::place_ground(h);
  mb.init();
  CHECK_EQ(vic_test::place_drawn(h, B_SCREEN, true), 0U);
}


TEST_CASE(widget_place_editor)
{
  // an edit field above a QWERTY keyboard with keys of 10 x 10 pixel
  b_head_type h;
  const rect_type field_rect = { 10, 5, 110, 21 };
  const widget::editfield::config_type field_cfg = { field_rect, &b_font, 0U, 0U, color::white, color::black, color::red, color::gray };
  widget::editfield field(h, field_cfg);
  const widget::keyboard::layout_type* layouts[] = { &widget::keyboard::layout_qwerty() };
  const widget::keyboard::config_type kb_cfg = { { 0, 30, 100, 70 }, 0U, 0U, &b_font, layouts, 1U,
                                                 color::white, color::white, color::gray, color::darkgray, color::red, color::black, color::none };
  widget::keyboard kb(h, kb_cfg);
  const widget::editor::config_type cfg = { &kb, &field };
  widget::editor ed(h, cfg);
  field.init(); kb.init(); ed.init();
  b_count_type cnt = { 0, 0 };
  ed.set_event_handler(b_count_event, &cnt);
  const vertex_type key_q = { 5, 35 }, key_bs = { 90, 55 }, key_cancel = { 25, 65 }, key_enter = { 90, 65 };
  tap_at(key_q);
  CHECK(strcmp(field.get_text(), "q") == 0);

  // hidden: the keys and the taps on the field do nothing, the field is not drawn
  ed.show(false);
  CHECK(!ed.visible());
  vic_test::place_ground(h);
  ed.init();
  tap_at(key_q);
  tap_at(key_bs);
  tap_at(key_bs, widget::event_long_tap);
  tap_at({ 12, 12 });                                 // a tap on the field would place the cursor
  tap_at(key_cancel);
  tap_at(key_enter);
  CHECK(strcmp(field.get_text(), "q") == 0);
  CHECK_EQ(field.get_cursor(), 1U);
  CHECK_EQ(cnt.tap + cnt.long_tap, 0);
  CHECK_EQ(vic_test::place_drawn(h, field_rect, true), 0U);
  CHECK(widget::base::focus(widget::event_next) != &ed);

  // shown again: the keys go to the field, which draws its text
  ed.show(true);
  CHECK(ed.visible());
  ed.init();
  tap_at(key_q);
  CHECK(strcmp(field.get_text(), "qq") == 0);
  CHECK(vic_test::place_drawn(h, field_rect, true) > 0U);
  tap_at(key_enter);
  CHECK_EQ(cnt.tap, 1);
  tap_at(key_q);
  tap_at(key_cancel);
  CHECK(strcmp(field.get_text(), "qq") == 0);
  CHECK_EQ(cnt.long_tap, 1);
}
