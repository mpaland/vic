///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2014-2026, PALANDesign Hannover, Germany
//
// \license The MIT License (MIT)
//
// This file is part of the vic library.
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.
// \brief Focus demo: a menu on a 128 x 64 monochrome display, operated by a rotary knob (or NEXT and ENTER)
//
// The widgets draw on a 1 bit framebuffer (format_L1) in front of the window, so they look like on a
// SSD1306 class OLED. The menu tree is static const, its items point to the variables below. The text
// items open an editor page (edit field, keyboard, editor) over the menu, the PIN page has OK / Cancel buttons.
// "Reset" asks with a message box (Yes / No), "Info" shows one, the box redraws the menu when it closes.
//
// Rotary knob of the window (see windows/main.cpp): mouse wheel = turn (NEXT / PREV), click = press (ENTER),
// held >= 500 ms = long press. Without knob input the demo plays its own script.
//
// Link this file together with windows/main.cpp (see demo/CMakeLists.txt)
//
///////////////////////////////////////////////////////////////////////////////

#include <cstdint>

#include "dc.h"
#include "head/framebuffer.h"
#include "widget/label.h"
#include "widget/button.h"
#include "widget/editfield.h"
#include "widget/keyboard.h"
#include "widget/editor.h"
#include "widget/menu.h"
#include "widget/msgbox.h"

// fonts
#include "font/LCD_6x8.h"
#include "font/LCD_6x10.h"


// the head and the knob are in main.cpp
extern vic::drv& get_singlehead(void);
extern bool get_knob(vic::widget::event_type& ev);
extern bool get_knob_pressed(void);

// output head
static vic::drv& head()
{
  return get_singlehead();
}


namespace {

typedef vic::widget::menu     menu_type;
typedef vic::widget::keyboard kb_type;

const std::uint32_t FRAME_MS = 40U;     // 25 frames per second

const vic::color::value_type ON  = vic::color::white;   // the two colors of the monochrome display
const vic::color::value_type OFF = vic::color::black;
const vic::color::value_type COL_INFO = vic::color::argb(0x40U, 0xE0U, 0xFFU);

vic::font::LCD_6x8  font_6x8;
vic::font::LCD_6x10 font_6x10;


///////////////////////////////////////////////////////////////////////////////
// M E N U   T R E E  -  static const, the items point to these variables

bool          beep     = true;
std::int32_t  volume   = 40;
std::int32_t  language = 0;
std::int32_t  contrast = 80;
char          name[13] = "Pet";
char          pin[7]   = "";
char          pin_shown[7] = "-";     // the PIN item shows stars

enum : std::uint16_t { ID_BEEP = 1U, ID_VOLUME, ID_AUDIO_OK, ID_AUDIO_CANCEL, ID_LANGUAGE, ID_CONTRAST, ID_NAME, ID_PIN, ID_RESET, ID_INFO };

const char* const LANGUAGES[] = { "English", "Deutsch", "Espanol" };
const menu_type::value_type VOLUME   = { &volume, 0, 100, 10, 0U, " %", nullptr };
const menu_type::value_type LANGUAGE = { &language, 0, 2, 1, 0U, nullptr, LANGUAGES };
const menu_type::value_type CONTRAST = { &contrast, 0, 100, 5, 0U, " %", nullptr };

const menu_type::item_type audio_items[] = {
  { "Beep",   menu_type::ITEM_CHECK,  ID_BEEP,         &beep },
  { "Volume", menu_type::ITEM_VALUE,  ID_VOLUME,       &VOLUME },
  { "OK",     menu_type::ITEM_OK,     ID_AUDIO_OK,     nullptr },
  { "Cancel", menu_type::ITEM_CANCEL, ID_AUDIO_CANCEL, nullptr }
};
const menu_type::node_type audio = { "Audio", audio_items, 4U };

const menu_type::item_type root_items[] = {
  { "Audio",    menu_type::ITEM_SUB,    0U,          &audio },
  { "Language", menu_type::ITEM_VALUE,  ID_LANGUAGE, &LANGUAGE },
  { "Contrast", menu_type::ITEM_VALUE,  ID_CONTRAST, &CONTRAST },
  { "Name",     menu_type::ITEM_TEXT,   ID_NAME,     name },
  { "PIN",      menu_type::ITEM_TEXT,   ID_PIN,      pin_shown },
  { "Reset",    menu_type::ITEM_ACTION, ID_RESET,    nullptr },
  { "Info",     menu_type::ITEM_ACTION, ID_INFO,     nullptr }
};
const menu_type::node_type root = { "Settings", root_items, 7U };


///////////////////////////////////////////////////////////////////////////////
// I N P U T  -  the knob, or the script until the knob is used

enum press_type { NEXT, PREV, ENTER, LONG };

const press_type script[] = {
  ENTER,                                  // Audio
  ENTER,                                  // Beep off
  NEXT, ENTER, NEXT, NEXT, ENTER,         // Volume 60 %
  NEXT, NEXT, ENTER,                      // Cancel: Beep on, 40 % again
  ENTER,                                  // Audio
  NEXT, ENTER, NEXT, NEXT, NEXT, ENTER,   // Volume 70 %
  NEXT, ENTER,                            // OK
  NEXT, ENTER, NEXT, ENTER,               // Language: Deutsch
  NEXT, ENTER, PREV, PREV, LONG,          // Contrast 70 %, cancelled: 80 %
  NEXT, ENTER,                            // Name: editor page, QWERTY
  NEXT, NEXT, ENTER, NEXT, ENTER,         // "e", "r": "Peter"
  PREV, PREV, PREV, PREV, ENTER,          // around to enter: accepted
  NEXT, ENTER,                            // PIN: editor page, numeric pad
  ENTER, NEXT, ENTER, NEXT, ENTER,        // 1 2 3
  PREV, PREV, PREV, PREV, ENTER,          // around to OK: accepted
  NEXT, ENTER, NEXT, ENTER,               // Reset: message box, No selected, Yes: reset
  NEXT, ENTER, ENTER                      // Info: message box, OK
};
const std::uint32_t STEPS = sizeof(script) / sizeof(script[0]);
const std::uint32_t STEP_FRAMES = 12U;    // one press per 12 frames, the long press is held for 10 frames

bool          scripted = true;   // false after the first knob input
std::uint32_t frame    = 0U;
int           knob_angle = 0;    // the knob marker
bool          knob_lit   = false;

vic::dc*      win = nullptr;
vic::widget::label* status = nullptr;

// draw the knob beside the display
void draw_knob()
{
  const vic::vertex_type c = { 190, 44 };
  win->present_lock();
  win->set_color(knob_lit ? vic::color::gray08 : OFF);
  win->disc(c, 22U);
  win->set_color(vic::color::gray12);
  win->circle(c, 22U);
  // marker, 30 degree per notch
  static const std::int16_t dx[12] = { 0, 8, 14, 16, 14, 8, 0, -8, -14, -16, -14, -8 };
  static const std::int16_t dy[12] = { -16, -14, -8, 0, 8, 14, 16, 14, 8, 0, -8, -14 };
  const int a = ((knob_angle % 12) + 12) % 12;
  win->set_color(ON);
  win->disc({ static_cast<std::int16_t>(c.x + dx[a]), static_cast<std::int16_t>(c.y + dy[a]) }, 3U);
  win->present_lock(false);
}

// one frame: input to the focus, knob drawing, delay
void tick()
{
  vic::widget::event_type ev;
  bool lit = knob_lit;
  if (get_knob(ev)) {
    if (scripted) {
      scripted = false;
      status->set_text("knob: your turn");
      if (knob_lit) {
        vic::widget::base::focus(vic::widget::event_up);   // release a press of the script
      }
    }
    do {
      if (ev == vic::widget::event_next) { ++knob_angle; }
      if (ev == vic::widget::event_prev) { --knob_angle; }
      vic::widget::base::focus(ev);
    } while (get_knob(ev));
    lit = get_knob_pressed();
    draw_knob();
  }
  else if (scripted) {
    const press_type p     = script[(frame / STEP_FRAMES) % STEPS];
    const std::uint32_t ph = frame % STEP_FRAMES;
    if (ph == 0U) {
      if ((p == NEXT) || (p == PREV)) {
        knob_angle += p == NEXT ? 1 : -1;
        vic::widget::base::focus(p == NEXT ? vic::widget::event_next : vic::widget::event_prev);
      }
      else {
        lit = true;
        vic::widget::base::focus(vic::widget::event_down);
      }
      draw_knob();
    }
    if ((ph == ((p == LONG) ? 10U : 4U)) && ((p == ENTER) || (p == LONG))) {
      lit = false;
      knob_lit = false;
      draw_knob();
      vic::widget::base::focus(vic::widget::event_up);
      vic::widget::base::focus(p == LONG ? vic::widget::event_long_tap : vic::widget::event_tap);
    }
    ++frame;
  }
  if (lit != knob_lit) {
    knob_lit = lit;
    draw_knob();
  }
  vic::io::delay(FRAME_MS);
}


///////////////////////////////////////////////////////////////////////////////
// E D I T O R   P A G E S

struct page_type {
  bool done;
  bool accepted;
};

void on_edit(vic::widget::base& w, vic::vertex_type v, vic::widget::event_type ev, void* arg)
{
  (void)w; (void)v;
  page_type* p = static_cast<page_type*>(arg);
  if ((ev == vic::widget::event_tap) || (ev == vic::widget::event_long_tap)) {
    p->done     = true;
    p->accepted = ev == vic::widget::event_tap;
  }
}

void on_ok(vic::widget::base& w, vic::vertex_type v, vic::widget::event_type ev, void* arg)
{
  (void)w; (void)v;
  if (ev == vic::widget::event_tap) {
    static_cast<vic::widget::editor*>(arg)->accept();
  }
}

void on_cancel(vic::widget::base& w, vic::vertex_type v, vic::widget::event_type ev, void* arg)
{
  (void)w; (void)v;
  if (ev == vic::widget::event_tap) {
    static_cast<vic::widget::editor*>(arg)->cancel();
  }
}

// copy a text into a buffer
void copy(char* dst, std::size_t size, const char* src)
{
  std::size_t n = 0U;
  for (; (n + 1U < size) && (src[n] != 0); ++n) {
    dst[n] = src[n];
  }
  dst[n] = 0;
}

// the name page: edit field and QWERTY keyboard, enter accepts, cancel / long enter cancels
bool edit_name(vic::drv& oled)
{
  vic::dc d(oled);
  d.set_color(OFF);
  d.box({ 0, 0, 128, 64 });                  // cls() would clear the window behind the framebuffer too
  const vic::widget::editfield::config_type field_cfg = { { 0, 0, 128, 12 }, &font_6x8, 12U, 0U, ON, OFF, ON, ON };
  vic::widget::editfield field(oled, field_cfg);
  const kb_type::layout_type* layouts[] = { &kb_type::layout_qwerty(), &kb_type::layout_symbols() };
  const kb_type::config_type kb_cfg = { { 0, 13, 128, 64 }, 0U, 1U, &font_6x8, layouts, 2U, ON, OFF, OFF, OFF, ON, OFF, ON };
  kb_type kb(oled, kb_cfg);
  const vic::widget::editor::config_type ed_cfg = { &kb, &field };
  vic::widget::editor ed(oled, ed_cfg);
  page_type page = { false, false };
  ed.set_event_handler(on_edit, &page);
  field.init(); kb.init();
  field.set_text(name);
  ed.set_field(&field);                       // the session starts with the name
  vic::widget::base::focus(vic::widget::event_next);
  while (!page.done) {
    tick();
  }
  if (page.accepted) {
    copy(name, sizeof(name), field.get_text());
  }
  return page.accepted;
}

// the PIN page: masked edit field, numeric pad, OK and Cancel buttons
bool edit_pin(vic::drv& oled)
{
  vic::dc d(oled);
  d.set_color(OFF);
  d.box({ 0, 0, 128, 64 });                  // cls() would clear the window behind the framebuffer too
  const vic::widget::editfield::config_type field_cfg = { { 0, 0, 64, 12 }, &font_6x8, 6U, vic::widget::editfield::MASK_DOT, ON, OFF, ON, ON };
  vic::widget::editfield field(oled, field_cfg);
  const kb_type::layout_type* layouts[] = { &kb_type::layout_numeric() };
  const kb_type::config_type kb_cfg = { { 0, 14, 64, 64 }, 0U, 1U, &font_6x8, layouts, 1U, ON, OFF, OFF, OFF, ON, OFF, ON };
  kb_type kb(oled, kb_cfg);
  const vic::widget::editor::config_type ed_cfg = { &kb, &field };
  vic::widget::editor ed(oled, ed_cfg);
  const vic::widget::button::config_type ok_cfg     = { { 72, 14, 126, 36 }, 3U, &font_6x8, "OK",     ON, OFF, OFF, ON, nullptr, vic::color::none };
  const vic::widget::button::config_type cancel_cfg = { { 72, 40, 126, 62 }, 3U, &font_6x8, "Cancel", ON, OFF, OFF, ON, nullptr, vic::color::none };
  vic::widget::button ok(oled, ok_cfg);
  vic::widget::button cancel(oled, cancel_cfg);
  page_type page = { false, false };
  ed.set_event_handler(on_edit, &page);
  ok.set_event_handler(on_ok, &ed);
  cancel.set_event_handler(on_cancel, &ed);
  field.init(); kb.init(); ok.init(); cancel.init();
  vic::widget::base::focus(vic::widget::event_next);
  while (!page.done) {
    tick();
  }
  if (page.accepted) {
    copy(pin, sizeof(pin), field.get_text());
    std::size_t n = 0U;
    for (; pin[n] != 0; ++n) {
      pin_shown[n] = '*';
    }
    pin_shown[n] = 0;
    if (n == 0U) {
      copy(pin_shown, sizeof(pin_shown), "-");
    }
  }
  return page.accepted;
}


///////////////////////////////////////////////////////////////////////////////
// M E N U

std::uint16_t open_page = 0U;    // the id of a text item to edit or of an item with a message box

// the initial values
void reset_settings()
{
  beep = true; volume = 40; language = 0; contrast = 80;
  copy(name, sizeof(name), "Pet");
  copy(pin_shown, sizeof(pin_shown), "-");
  pin[0] = 0;
}

// the message box closed: the menu below it is drawn again, a Yes (result 0) of the Reset question resets
void on_box_close(vic::widget::msgbox& box, std::uint8_t result, void* arg)
{
  (void)box;
  if (open_page == ID_RESET) {
    if (result == 0U) {
      reset_settings();
    }
    status->set_text(result == 0U ? "settings reset" : "reset cancelled");
  }
  open_page = 0U;
  static_cast<menu_type*>(arg)->redraw();
}

void on_menu(vic::widget::base& w, vic::vertex_type v, vic::widget::event_type ev, void* arg)
{
  (void)v; (void)arg;
  const menu_type::item_type* it = static_cast<menu_type&>(w).get_item();
  if (!it) {
    return;
  }
  const bool ok = ev == vic::widget::event_tap;
  switch (it->id) {
    case ID_BEEP :        status->set_text(beep ? "beep on" : "beep off"); break;
    case ID_VOLUME :      status->set_text(ok ? "volume set" : "volume cancelled"); break;
    case ID_AUDIO_OK :    status->set_text("audio: OK, saved"); break;
    case ID_AUDIO_CANCEL: status->set_text("audio: cancelled"); break;
    case ID_LANGUAGE :    status->set_text(ok ? LANGUAGES[language] : "language cancelled"); break;
    case ID_CONTRAST :    status->set_text(ok ? "contrast set" : "contrast cancelled"); break;
    case ID_NAME :
    case ID_PIN :
    case ID_RESET :
    case ID_INFO :        open_page = it->id; break;
    default : break;
  }
}

} // namespace


void demo()
{
  // the 1 bit display: a framebuffer in front of the window, at its left top corner
  static vic::head::framebuffer<128, 64, 1, vic::color::format_L1> oled(head());
  oled.init();
  vic::dc w(head());
  win = &w;
  w.cls(OFF);
  w.set_color(vic::color::gray08);
  w.line({ 128, 0 }, { 128, 64 });
  w.line({ 0, 64 }, { 128, 64 });
  vic::tc txt(w);
  txt.set_font(font_6x10);
  txt.set_color(vic::color::gray10);
  txt.out({ 4, 74 },  reinterpret_cast<const std::uint8_t*>("128 x 64, 1 bit display, operated by a rotary knob:"));
  txt.out({ 4, 88 },  reinterpret_cast<const std::uint8_t*>("turn = NEXT / PREV, press = ENTER, hold = long ENTER"));
  txt.out({ 4, 102 }, reinterpret_cast<const std::uint8_t*>("mouse wheel turns, click presses (or arrows, Enter)"));
  txt.out({ 222, 30 }, reinterpret_cast<const std::uint8_t*>("knob"));

  const vic::widget::label::config_type status_cfg = { { 4, 124 }, 300U, 12U, &font_6x10, vic::widget::label::align_left, COL_INFO, OFF, vic::color::none };
  vic::widget::label status_lb(head(), status_cfg);
  status = &status_lb;
  status_lb.init();
  draw_knob();

  // the menu, title row and 5 rows of LCD_6x8 on the display
  const menu_type::config_type menu_cfg = { { { 0, 0, 128, 64 }, &font_6x8, 0U, 3U, ON, OFF, OFF, ON, vic::color::none }, true };
  menu_type mnu(oled, menu_cfg);
  mnu.set_event_handler(on_menu);
  mnu.init();
  mnu.set_root(root);
  vic::widget::base::focus(vic::widget::event_next);

  // the message box over the menu, created after it, its close callback redraws the menu
  const vic::widget::msgbox::config_type box_cfg = { 0U, 2U, 2U, &font_6x8, nullptr, ON, OFF, ON, OFF, ON, OFF, OFF, ON };
  vic::widget::msgbox box(oled, box_cfg);
  box.set_on_close(on_box_close, &mnu);

  for (;;) {
    tick();
    if (scripted && (frame % (STEPS * STEP_FRAMES) == 0U) && (frame > 0U)) {
      // a new round of the script: the initial values
      reset_settings();
      mnu.set_root(root);
      status_lb.set_text(nullptr);
    }
    if (((open_page == ID_RESET) || (open_page == ID_INFO)) && !box.is_open()) {
      // a message box over the menu, it takes the focus until it is closed
      if (open_page == ID_RESET) {
        box.show("Reset", "Reset all settings?", vic::widget::msgbox::ICON_QUESTION, "Yes\nNo", 1U);
      }
      else {
        box.show("Info", "vic widget demo, a knob menu on a 1 bit OLED", vic::widget::msgbox::ICON_INFO);
      }
    }
    if ((open_page == ID_NAME) || (open_page == ID_PIN)) {
      // an editor page over the menu, the menu is disabled meanwhile and gets the focus back after it
      const std::uint16_t id  = open_page;
      const std::uint16_t sel = mnu.get_list().get_selected();
      open_page = 0U;
      mnu.event_enable(false);
      const bool accepted = (id == ID_NAME) ? edit_name(oled) : edit_pin(oled);
      status_lb.set_text(accepted ? (id == ID_NAME ? "name accepted" : "PIN accepted") : (id == ID_NAME ? "name cancelled" : "PIN cancelled"));
      mnu.event_enable(true);
      vic::widget::base::focus(vic::widget::event_next);
      mnu.get_list().set_selected(sel);
      mnu.redraw();
    }
  }
}
