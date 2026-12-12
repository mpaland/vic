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
//
// \brief Focus demo: a 128 x 64 monochrome display without touch, operated by two buttons NEXT and ENTER
//
// The widgets draw on a 1 bit framebuffer (format_L1) in front of the window, so they look like on a
// SSD1306 class OLED. Two simulated buttons drive widget::base::focus(): NEXT moves the focus (key by key
// through the keypad, value steps on the slider), ENTER taps the focused element (types the focused key,
// toggles the checkbox, accepts the slider value and moves on, presses OK).
//
// Link this file together with windows/main.cpp (see demo/CMakeLists.txt)
//
///////////////////////////////////////////////////////////////////////////////

#include <cstdint>

#include "dc.h"
#include "head/framebuffer.h"
#include "widget/label.h"
#include "widget/editfield.h"
#include "widget/editor.h"
#include "widget/keyboard.h"
#include "widget/checkbox.h"
#include "widget/slider.h"
#include "widget/button.h"

// fonts
#include "font/LCD_6x8.h"
#include "font/LCD_6x10.h"


// the head is created in main.cpp
extern vic::drv& get_singlehead(void);

// output head
static vic::drv& head()
{
  return get_singlehead();
}


namespace {

const std::uint32_t FRAME_MS = 40U;     // 25 frames per second

const vic::color::value_type ON  = vic::color::white;   // the two colors of the monochrome display
const vic::color::value_type OFF = vic::color::black;

vic::font::LCD_6x8  font_6x8;
vic::font::LCD_6x10 font_6x10;

typedef vic::widget::keyboard kb_type;

// widgets the event handlers report about
kb_type*                pad    = nullptr;
vic::widget::checkbox*  beep   = nullptr;
vic::widget::slider*    volume = nullptr;
vic::widget::label*     vol    = nullptr;
vic::widget::label*     status = nullptr;

void on_pad(vic::widget::base& w, vic::vertex_type v, vic::widget::event_type ev, void* arg)
{
  (void)w; (void)v; (void)arg;
  if ((ev == vic::widget::event_tap) && (pad->get_key() == kb_type::KEY_ENTER)) {
    status->set_text("PIN entered");
  }
}

void on_beep(vic::widget::base& w, vic::vertex_type v, vic::widget::event_type ev, void* arg)
{
  (void)w; (void)v; (void)arg;
  if (ev == vic::widget::event_tap) {
    status->set_text(beep->is_checked() ? "beep on" : "beep off");
  }
}

void on_volume(vic::widget::base& w, vic::vertex_type v, vic::widget::event_type ev, void* arg)
{
  (void)w; (void)v; (void)arg;
  vol->set_value(volume->get_value(), 0U, " %");
  if (ev == vic::widget::event_tap) {
    status->set_text("volume accepted");
  }
}

void on_ok(vic::widget::base& w, vic::vertex_type v, vic::widget::event_type ev, void* arg)
{
  (void)w; (void)v; (void)arg;
  if (ev == vic::widget::event_tap) {
    status->set_text("OK pressed");
  }
}

// a hardware button beside the display, lit while pressed
void draw_button(vic::dc& d, vic::tc& t, const vic::rect_type& r, const char* caption, bool lit)
{
  d.present_lock();
  d.set_color(lit ? ON : OFF);
  d.box(r, 4U);
  d.set_color(ON);
  d.rectangle(r, 4U);
  t.set_color(lit ? OFF : ON);
  vic::rect_type ext;
  t.get_extend(ext, reinterpret_cast<const std::uint8_t*>(caption));
  t.out({ static_cast<std::int16_t>(r.left + (r.width() - ext.width()) / 2), static_cast<std::int16_t>(r.top + (r.height() - ext.height()) / 2) },
        reinterpret_cast<const std::uint8_t*>(caption));
  d.present_lock(false);
}

// the button script
enum press_type { NEXT, ENTER };

} // namespace


void demo()
{
  // the 1 bit display: a framebuffer in front of the window, at its left top corner
  static vic::head::framebuffer<128, 64, 1, vic::color::format_L1> oled(head());
  oled.init();
  vic::dc win(head());
  win.cls(OFF);
  win.set_color(vic::color::gray08);
  win.line({ 128, 0 }, { 128, 64 });
  win.line({ 0, 64 }, { 128, 64 });
  vic::tc txt(win);
  txt.set_font(font_6x10);
  txt.set_color(vic::color::gray10);
  txt.out({ 140, 4 },  reinterpret_cast<const std::uint8_t*>("128 x 64, 1 bit display"));
  txt.out({ 140, 18 }, reinterpret_cast<const std::uint8_t*>("no touch, two buttons:"));
  txt.out({ 140, 30 }, reinterpret_cast<const std::uint8_t*>("NEXT moves the focus,"));
  txt.out({ 140, 42 }, reinterpret_cast<const std::uint8_t*>("ENTER taps it"));
  const vic::rect_type btn_next  = { 140, 60, 200, 80 };
  const vic::rect_type btn_enter = { 210, 60, 270, 80 };

  // W I D G E T S  on the display, the focus order is the creation order
  const vic::widget::editfield::config_type pin_cfg = { { 0, 0, 64, 12 }, &font_6x8, 6U, '*', ON, OFF, ON, ON };
  vic::widget::editfield pin(oled, pin_cfg);                                                   // not focusable
  const kb_type::layout_type* layouts[] = { &kb_type::layout_numeric() };
  const kb_type::config_type pad_cfg = { { 0, 14, 64, 64 }, 0U, 1U, &font_6x8, layouts, 1U, ON, OFF, OFF, OFF, ON, OFF, ON };
  kb_type pad_kb(oled, pad_cfg);
  const vic::widget::checkbox::config_type beep_cfg = { { 70, 2 }, 9U, &font_6x8, "Beep", ON, ON, OFF, ON };
  vic::widget::checkbox beep_cb(oled, beep_cfg);
  const vic::widget::slider::config_type vol_cfg = { { 68, 16 }, 60U, 10U, vic::widget::slider::horizontal, 0, 100, 2U, 3U, ON, vic::color::none, ON, OFF };
  vic::widget::slider vol_sl(oled, vol_cfg);
  const vic::widget::label::config_type vol_txt_cfg = { { 70, 28 }, 20U, 9U, &font_6x8, vic::widget::label::align_left, ON, OFF, vic::color::none };
  const vic::widget::label::config_type vol_val_cfg = { { 92, 28 }, 34U, 9U, &font_6x8, vic::widget::label::align_right, ON, OFF, vic::color::none };
  vic::widget::label vol_txt(oled, vol_txt_cfg);
  vic::widget::label vol_val(oled, vol_val_cfg);
  const vic::widget::button::config_type ok_cfg = { { 72, 42, 124, 62 }, 3U, &font_6x8, "OK", ON, OFF, OFF, ON };
  vic::widget::button ok(oled, ok_cfg);

  // the status line in the window
  const vic::widget::label::config_type status_cfg = { { 140, 92 }, 170U, 12U, &font_6x10, vic::widget::label::align_left, vic::color::argb(0x40U, 0xE0U, 0xFFU), OFF, vic::color::none };
  vic::widget::label status_lb(head(), status_cfg);

  pad = &pad_kb; beep = &beep_cb; volume = &vol_sl; vol = &vol_val; status = &status_lb;
  const vic::widget::editor::config_type ed_cfg = { &pad_kb, &pin };
  vic::widget::editor ed(oled, ed_cfg);
  ed.set_event_handler(on_pad);
  beep_cb.set_event_handler(on_beep);
  vol_sl.set_event_handler(on_volume);
  ok.set_event_handler(on_ok);

  pin.init(); pad_kb.init(); beep_cb.init(); vol_sl.init(); vol_txt.init(); vol_val.init(); ok.init(); status_lb.init();
  vol_txt.set_text("Vol");
  vol_val.set_value(0, 0U, " %");
  draw_button(win, txt, btn_next,  "NEXT",  false);
  draw_button(win, txt, btn_enter, "ENTER", false);

  // B U T T O N   S C R I P T  -  starts with the focus on key '1' of the pad
  const press_type script[] = {
    NEXT, NEXT, NEXT, ENTER,                // 4
    NEXT, NEXT, NEXT, ENTER,                // 7
    NEXT, NEXT, ENTER,                      // 9
    NEXT, ENTER,                            // backspace
    NEXT, ENTER,                            // 0
    NEXT, ENTER,                            // enter: PIN entered
    NEXT, ENTER,                            // Beep on
    NEXT,                                   // slider
    NEXT, NEXT, NEXT, NEXT, NEXT, NEXT, NEXT, NEXT,   // 40 %
    ENTER,                                  // accept, the focus moves to OK
    ENTER,                                  // OK
    NEXT                                    // around to key '1' of the pad
  };
  const std::uint32_t steps = sizeof(script) / sizeof(script[0]);
  vic::widget::base::focus(vic::widget::event_next);    // the first focusable widget: the pad
  status_lb.set_text("focus on the keypad");

  // one press per 14 frames: down at 0, up at 7, the next press after a pause
  for (std::uint32_t t = 0U; ; ++t) {
    const std::uint32_t step  = (t / 14U) % steps;
    const std::uint32_t phase = t % 14U;
    const bool next = script[step] == NEXT;
    if ((step == 0U) && (phase == 0U) && (t > 0U)) {
      // a new round
      pin.clear();
      beep_cb.set_checked(false);
      vol_sl.set_value(0);
      vol_val.set_value(0, 0U, " %");
      status_lb.set_text(nullptr);
    }
    if (phase == 0U) {
      draw_button(win, txt, next ? btn_next : btn_enter, next ? "NEXT" : "ENTER", true);
      if (next) {
        vic::widget::base::focus(vic::widget::event_next);
      }
      else {
        vic::widget::base::focus(vic::widget::event_down);
      }
    }
    if (phase == 7U) {
      draw_button(win, txt, next ? btn_next : btn_enter, next ? "NEXT" : "ENTER", false);
      if (!next) {
        vic::widget::base::focus(vic::widget::event_up);
        vic::widget::base::focus(vic::widget::event_tap);
      }
    }
    vic::io::delay(FRAME_MS);
  }
}
