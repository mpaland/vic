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
// \brief Keyboard demo: text entry with on-screen keyboards, operated by a simulated touch
//
// Left: a PIN field (masked) with the numeric keypad. Right: a name field with the German QWERTZ
// keyboard and the symbols layout. A simulated touch cursor types a PIN and a name, using
// backspace, shift, the layout switch, enter and a long tap on backspace to clear the fields.
// Every event goes through widget::base::event() exactly as a touch driver would send it.
//
// Link this file together with windows/main.cpp (see demo/CMakeLists.txt)
//
///////////////////////////////////////////////////////////////////////////////

#include <cstdint>

#include "dc.h"
#include "sprite.h"
#include "widget/label.h"
#include "widget/groupbox.h"
#include "widget/editfield.h"
#include "widget/editor.h"
#include "widget/keyboard.h"

// fonts
#include "font/Montserrat_12_aa2.h"
#include "font/Montserrat_16_aa4.h"


// the head is created in main.cpp
extern vic::drv& get_singlehead(void);

// output head
static vic::drv& head()
{
  return get_singlehead();
}


namespace {

const std::uint32_t FRAME_MS = 40U;     // 25 frames per second

// colors
const vic::color::value_type COL_BG      = vic::color::black;
const vic::color::value_type COL_TEXT    = vic::color::white;
const vic::color::value_type COL_FRAME   = vic::color::gray08;
const vic::color::value_type COL_KEY     = vic::color::gray04;
const vic::color::value_type COL_SPECIAL = vic::color::gray02;
const vic::color::value_type COL_PRESSED = vic::color::argb(0x20U, 0x50U, 0xA0U);
const vic::color::value_type COL_FIELD   = vic::color::argb(0x10U, 0x10U, 0x18U);
const vic::color::value_type COL_CYAN    = vic::color::argb(0x40U, 0xE0U, 0xFFU);
const vic::color::value_type COL_RED     = vic::color::argb(0xF0U, 0x20U, 0x20U);

vic::font::Montserrat_12_aa2 font_12;
vic::font::Montserrat_16_aa4 font_16;

typedef vic::widget::keyboard  kb_type;
typedef vic::widget::editfield ti_type;
typedef vic::widget::label     label_type;

// an editor with its field and its status line, reported on accept and cancel
struct entry_type {
  ti_type*    field;
  label_type* status;
  const char* what;
  bool        show;     // append the text of the field
};

char status_text[48];

void on_edit(vic::widget::base& w, vic::vertex_type v, vic::widget::event_type ev, void* arg)
{
  (void)w; (void)v;
  entry_type* e = static_cast<entry_type*>(arg);
  if (ev == vic::widget::event_long_tap) {
    e->status->set_text("cancelled");
  }
  if (ev == vic::widget::event_tap) {
    std::size_t n = 0U;
    for (const char* p = e->what;             *p && (n < 20U); ++p) { status_text[n++] = *p; }
    for (const char* p = e->field->get_text(); e->show && *p && (n < 46U); ++p) { status_text[n++] = *p; }
    status_text[n] = 0;
    e->status->set_text(status_text);
  }
}

// center of a key: row 'row' of 'rows', unit 'u' of a row with 'row_units' units, the widest row has 'units'
vic::vertex_type key(const vic::rect_type& r, std::int32_t units, std::int32_t row_units, std::int32_t u, std::int32_t row, std::int32_t rows)
{
  return { static_cast<std::int16_t>(r.left + ((units - row_units) * r.width() + (2 * u + 1) * r.width()) / (2 * units)),
           static_cast<std::int16_t>(r.top + (2 * row + 1) * r.height() / (2 * rows)) };
}

// one step of the touch script
struct step_type {
  vic::vertex_type          pos;
  vic::widget::event_type   ev;       // event_tap or event_long_tap
};

} // namespace


void demo()
{
  head().init();
  vic::dc _dc(head());
  _dc.cls(COL_BG);

  // F R A M E S
  const vic::widget::groupbox::config_type grp_pin_cfg  = { { 2, 6, 104, 198 },   4U, &font_12, "PIN",  COL_FRAME, COL_TEXT, COL_BG };
  const vic::widget::groupbox::config_type grp_name_cfg = { { 108, 6, 318, 198 }, 4U, &font_12, "Name", COL_FRAME, COL_TEXT, COL_BG };
  vic::widget::groupbox grp_pin(head(), grp_pin_cfg);
  vic::widget::groupbox grp_name(head(), grp_name_cfg);

  // F I E L D S   A N D   S T A T U S
  const ti_type::config_type pin_cfg  = { { 10, 22, 96, 46 },   &font_16, 6U,  ti_type::MASK_DOT, COL_TEXT, COL_FIELD, COL_CYAN, COL_FRAME };
  const ti_type::config_type name_cfg = { { 116, 22, 310, 46 }, &font_16, 24U, 0U,  COL_TEXT, COL_FIELD, COL_CYAN, COL_FRAME };
  ti_type pin(head(), pin_cfg);
  ti_type name(head(), name_cfg);
  const label_type::config_type pin_st_cfg  = { { 10, 54 },  86U,  14U, &font_12, label_type::align_left, COL_CYAN, COL_BG, vic::color::none };
  const label_type::config_type name_st_cfg = { { 116, 54 }, 194U, 14U, &font_12, label_type::align_left, COL_CYAN, COL_BG, vic::color::none };
  label_type pin_st(head(), pin_st_cfg);
  label_type name_st(head(), name_st_cfg);

  // K E Y B O A R D S
  const vic::rect_type pad_rect = { 8, 96, 98, 194 };
  const vic::rect_type kb_rect  = { 112, 96, 314, 194 };
  const kb_type::layout_type* pad_layouts[] = { &kb_type::layout_numeric() };
  const kb_type::layout_type* kb_layouts[]  = { &kb_type::layout_qwertz(), &kb_type::layout_symbols() };
  const kb_type::config_type pad_cfg = { pad_rect, 4U, 4U, &font_16, pad_layouts, 1U, COL_TEXT, COL_TEXT, COL_KEY, COL_SPECIAL, COL_PRESSED, COL_BG, vic::color::none };
  const kb_type::config_type kb_cfg  = { kb_rect,  3U, 3U, &font_12, kb_layouts,  2U, COL_TEXT, COL_TEXT, COL_KEY, COL_SPECIAL, COL_PRESSED, COL_BG, vic::color::none };
  kb_type pad(head(), pad_cfg);
  kb_type kb(head(), kb_cfg);
  const vic::widget::editor::config_type pin_ed_cfg  = { &pad, &pin };
  const vic::widget::editor::config_type name_ed_cfg = { &kb,  &name };
  vic::widget::editor pin_ed(head(), pin_ed_cfg);
  vic::widget::editor name_ed(head(), name_ed_cfg);
  entry_type pin_entry  = { &pin,  &pin_st,  "PIN accepted", false };
  entry_type name_entry = { &name, &name_st, "Hello ", true };
  pin_ed.set_event_handler(on_edit, &pin_entry);
  name_ed.set_event_handler(on_edit, &name_entry);

  // the touch cursor: a crosshair canvas sprite
  vic::sprite::canvas<64, 1> cursor(head(), 10);
  cursor.set_color(COL_TEXT);
  cursor.line({ -6, 0 }, { 6, 0 });
  cursor.line({ 0, -6 }, { 0, 6 });
  cursor.set_color(COL_RED);
  cursor.circle({ 0, 0 }, 3U);

  // I N I T
  grp_pin.init(); grp_name.init();
  pin.init(); name.init();
  pin_st.init(); name_st.init();
  pad.init(); kb.init();

  // T O U C H   S C R I P T
  // numeric pad: 3 units, 4 rows / QWERTZ: 11 units, rows of 11, 11, 10, 11 units / symbols: 10 units
  // bottom row of QWERTZ: switch 0-1, cancel 2, cursor left 3, space 4-6, cursor right 7, '.' 8, enter 9-10
  const vic::widget::event_type tap = vic::widget::event_tap, hold = vic::widget::event_long_tap;
  const step_type script[] = {
    { key(pad_rect, 3, 3, 0, 1, 4), tap },          // 4
    { key(pad_rect, 3, 3, 0, 2, 4), tap },          // 7
    { key(pad_rect, 3, 3, 0, 0, 4), tap },          // 1
    { key(pad_rect, 3, 3, 0, 0, 4), tap },          // 1
    { key(pad_rect, 3, 3, 0, 3, 4), tap },          // backspace
    { key(pad_rect, 3, 3, 1, 0, 4), tap },          // 2
    { key(pad_rect, 3, 3, 2, 3, 4), tap },          // enter
    { key(kb_rect, 11, 11, 0, 2, 4), tap },         // shift
    { key(kb_rect, 11, 11, 4, 1, 4), tap },         // G
    { key(kb_rect, 11, 11, 3, 0, 4), tap },         // r
    { key(kb_rect, 11, 11, 10, 0, 4), tap },        // ü
    { key(kb_rect, 11, 11, 2, 0, 4), tap },         // e
    { key(kb_rect, 11, 11, 3, 3, 4), tap },         // cursor left
    { key(kb_rect, 11, 11, 9, 2, 4), tap },         // ß, inserted before the e
    { key(kb_rect, 11, 11, 7, 3, 4), tap },         // cursor right, to the end
    { key(kb_rect, 11, 11, 0, 3, 4), tap },         // switch to the symbols
    { key(kb_rect, 10, 10, 0, 2, 4), tap },         // !
    { key(kb_rect, 10, 10, 0, 3, 4), tap },         // switch back
    { key(kb_rect, 11, 11, 9, 3, 4), tap },         // enter
    { key(kb_rect, 11, 11, 0, 2, 4), hold },        // caps lock
    { key(kb_rect, 11, 11, 1, 0, 4), tap },         // W
    { key(kb_rect, 11, 11, 1, 1, 4), tap },         // S
    { key(kb_rect, 11, 11, 0, 2, 4), tap },         // shift off
    { key(kb_rect, 11, 11, 2, 3, 4), tap },         // cancel: back to the accepted text
    { key(kb_rect, 11, 11, 10, 2, 4), hold },       // clear
    { key(pad_rect, 3, 3, 0, 3, 4), hold },         // clear the PIN
  };
  const std::uint32_t steps = sizeof(script) / sizeof(script[0]);

  // one step per 24 frames: 12 frames move, down at frame 14, up and tap at frame 18 (a long tap stays down longer)
  vic::vertex_type cursor_pos = { 160, 80 };
  vic::vertex_type from       = cursor_pos;
  for (std::uint32_t t = 0U; ; ++t) {
    const std::uint32_t step  = (t / 24U) % steps;
    const std::uint32_t phase = t % 24U;
    const vic::vertex_type to = script[step].pos;
    if (phase == 0U) {
      from = cursor_pos;
      if (step == 0U) {
        pin_st.set_text(nullptr);
        name_st.set_text(nullptr);
      }
    }
    if (phase < 12U) {
      cursor_pos = { static_cast<std::int16_t>(from.x + (to.x - from.x) * static_cast<std::int32_t>(phase) / 12),
                     static_cast<std::int16_t>(from.y + (to.y - from.y) * static_cast<std::int32_t>(phase) / 12) };
    }
    else {
      cursor_pos = to;
    }
    // the touch driver part
    const bool long_tap = script[step].ev == hold;
    if ((phase == 14U) || (phase == (long_tap ? 22U : 18U))) {
      cursor.render(cursor_pos, 0xFFFFU);    // hide the cursor while the widget below redraws
      if (phase == 14U) {
        vic::widget::base::event(cursor_pos, vic::widget::event_down);
      }
      else {
        vic::widget::base::event(cursor_pos, vic::widget::event_up);
        vic::widget::base::event(cursor_pos, script[step].ev);
      }
    }
    cursor.render(cursor_pos, 0U);

    // blinking text cursors
    pin.show_cursor((t / 12U) % 2U == 0U);
    name.show_cursor((t / 12U) % 2U == 0U);

    vic::io::delay(FRAME_MS);
  }
}
