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
// \brief Keyboard widget, an on-screen keyboard with backspace, enter, shift and switchable layouts
//
// Usage:
// const vic::widget::keyboard::layout_type* _layouts[] = { &vic::widget::keyboard::layout_qwertz(), &vic::widget::keyboard::layout_symbols() };
// vic::widget::keyboard::config_type _cfg = { { 0, 120, 320, 240 }, 3U, 2U, &_font, _layouts, 2U,
//                                             vic::color::white, vic::color::white, vic::color::gray04, vic::color::gray02,
//                                             vic::color::gray08, vic::color::black, vic::color::none };
// vic::widget::keyboard kb(_head, _cfg);
// kb.init();
// kb.set_event_handler(on_key, nullptr);      // on_key() reads kb.get_key(), or an editor (editor.h) types
//                                             // the keys into an editfield
//
// Layouts:
// - a layout has one UTF-8 string per row and one key per char of the row
// - the special keys are control chars: '\b' backspace, '\r' enter, '\x0E' shift, '\x0F' layout switch,
//   '\x11' cursor left, '\x12' cursor right and '\x1B' cancel
// - adjacent equal special keys or spaces form one wider key, e.g. "\x0F\x0F     .\r\r" is a switch
//   key of two units, a space key of five units, a '.' key and an enter key of two units
// - '\x1F' behind a key widens the key by half a unit, '\x1E' is a gap of half a unit, e.g.
//   "\x0E\x1Fzxcvbnm\b\x1F" is a shift key and a backspace key of one and a half units and
//   "\x0E\x1F\x1Eyx" is a shift key of one and a half units, a gap of half a unit and the keys y and x
// - all keys of a layout have the same unit width, the widest row fills the rect, shorter rows are centered
// - predefined: layout_numeric(), layout_decimal(), layout_hex(), layout_qwerty(), layout_qwertz(), layout_symbols()
//
// Behavior:
// - event_down shows the key pressed, event_up releases it, event_tap / event_long_tap enter it
// - the keyboard is just a keyboard: an entered key is reported to the event handler (get_key(), a char key
//   in upper case while shift is on), it edits nothing itself, an editor (editor.h) types into an editfield
// - shift is a one-shot shift, a long tap on shift locks it (caps lock), a tap releases it
// - the layout switch key shows the name of the next layout of config.layouts and switches to it
// - get_key() returns the last entered key, e.g. for enter (KEY_ENTER) in the event handler
// - press, release and shift draw only the affected keys, a layout switch redraws the keyboard
// - focus (see base::focus()): the focused key is drawn like a pressed key, NEXT / PREV move to the next /
//   previous key, past the last / first key the focus passes on, ENTER enters the focused key, after
//   enter and cancel the focus passes on, the entry is done
// - keep_focus() keeps the focus on the keyboard: NEXT / PREV wrap around at the last / first key, enter and
//   cancel keep the focus, e.g. for a modal entry which ends itself (see textinput.h)
// - monochrome displays: keys black, border and text white, pressed key white with color_text_pressed black,
//   and a font without anti aliasing (LCD_6x8, LCD_6x10), anti aliased edges switch on and make the glyphs bold
// - place() gives the keyboard a new rect, which the keys share. Gap, corner radius and font stay: a caption
//   which reaches over the edge of the keyboard is cut there, a key below 5 pixel shows no symbol
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_WIDGET_KEYBOARD_H_
#define _VIC_WIDGET_KEYBOARD_H_

#include "widget.h"


namespace vic {
namespace widget {


class keyboard : public base
{
public:
  // special key codes
  enum : std::uint16_t {
    KEY_NONE      = 0x00U,    // no key
    KEY_BACKSPACE = 0x08U,    // '\b'
    KEY_ENTER     = 0x0DU,    // '\r'
    KEY_SHIFT     = 0x0EU,    // '\x0E'
    KEY_SWITCH    = 0x0FU,    // '\x0F', switch to the next layout
    KEY_LEFT      = 0x11U,    // '\x11', cursor left
    KEY_RIGHT     = 0x12U,    // '\x12', cursor right
    KEY_CANCEL    = 0x1BU     // '\x1B', cancel the entry
  };

  // layout
  typedef struct tag_layout_type {
    const char*         name;         // caption of the switch key which leads to this layout, e.g. "abc" or "123"
    const char* const*  rows;         // one UTF-8 string per row, one key per char
    std::uint8_t        row_count;    // number of rows
  } layout_type;

  // configuration
  typedef struct tag_config_type {
    rect_type                   rect;               // keyboard rect
    std::uint8_t                radius;             // corner radius of the keys, 0 for sharp corners
    std::uint8_t                gap;                // gap between the keys
    const font::font_type*      font;               // key font, must stay valid
    const layout_type* const*   layouts;            // layouts, the switch key cycles through them, must stay valid
    std::uint8_t                layout_count;       // number of layouts
    color::value_type           color_text;         // caption and symbol color
    color::value_type           color_text_pressed; // caption and symbol color of a pressed or focused key
    color::value_type           color_key;          // char key color
    color::value_type           color_key_special;  // special key color (backspace, enter, shift, switch)
    color::value_type           color_key_pressed;  // key color while pressed
    color::value_type           color_bg;           // background between the keys, color::none to leave it untouched
    color::value_type           color_border;       // key border color, color::none for no border
  } config_type;

private:
  static const std::uint8_t NONE = 0xFFU;   // no pressed key

  dc            dc_;          // drawing context
  tc            tc_;          // text context
  config_type   config_;      // configuration
  std::uint8_t  layout_;      // active layout
  std::uint8_t  shift_;       // 0: off, 1: one-shot shift, 2: caps lock
  std::uint8_t  pressed_row_; // row of the pressed key, NONE for none
  std::uint8_t  pressed_idx_; // index of the pressed key in its row
  std::uint8_t  focus_row_;   // row of the focused key, valid while has_focus()
  std::uint8_t  focus_idx_;   // index of the focused key in its row
  std::uint16_t key_;         // last entered key
  bool          keep_;        // the focus stays on the keyboard, see keep_focus()


public:
  /**
   * ctor
   * \param head Reference to the head driver
   * \param config Configuration params
   */
  keyboard(drv& head, const config_type& config)
    : base(head)
    , dc_(head)
    , tc_(dc_)
    , config_(config)
    , layout_(0U)
    , shift_(0U)
    , pressed_row_(NONE)
    , pressed_idx_(0U)
    , focus_row_(0U)
    , focus_idx_(0U)
    , key_(KEY_NONE)
    , keep_(false)
  { }


  /**
   * Init: draw the widget
   */
  virtual void init() final
  {
    redraw();
  }


  /**
   * Returns the last entered key
   * \return Char (in upper case if shifted) or a KEY_ code, KEY_NONE if none
   */
  inline std::uint16_t get_key() const
  {
    return key_;
  }


  /**
   * Select a layout and redraw, shift is released
   * \param index Index in config.layouts
   */
  void set_layout(std::uint8_t index)
  {
    if (index < config_.layout_count) {
      layout_      = index;
      shift_       = 0U;
      pressed_row_ = NONE;
      if ((focus_row_ >= layout().row_count) || (key_code(focus_row_, focus_idx_) == 0U)) {
        focus_row_ = focus_idx_ = 0U;   // the focused key doesn't exist in this layout
      }
      redraw();
    }
  }


  /**
   * Returns the active layout
   * \return Index in config.layouts
   */
  inline std::uint8_t get_layout() const
  {
    return layout_;
  }


  /**
   * Set the shift state, only the keys which change are drawn
   * \param shift True for a one-shot shift
   * \param lock True for caps lock (shift stays on)
   */
  void set_shift(bool shift, bool lock = false)
  {
    const std::uint8_t s = static_cast<std::uint8_t>(!shift ? 0U : (lock ? 2U : 1U));
    if (s != shift_) {
      shift_ = s;
      draw_keys(true);
    }
  }


  /**
   * Returns the shift state
   * \return True if shift or caps lock is on
   */
  inline bool get_shift() const
  {
    return shift_ != 0U;
  }


  /**
   * Keep the focus on the keyboard: NEXT / PREV wrap around at the last / first key, enter and cancel don't
   * pass the focus on, the owner of the keyboard ends the entry (e.g. a modal text input)
   * \param keep True to keep the focus
   */
  inline void keep_focus(bool keep = true)
  {
    keep_ = keep;
  }


  /**
   * Give the widget its place, e.g. the box of a layout part (layout.h). Nothing is drawn, init() draws it there.
   * The keys share the new rect, the gap between them and their corner radius stay
   * \param rect The new rect of the keyboard
   */
  void place(const rect_type& rect)
  {
    config_.rect = rect;
    if (config_.rect.right < config_.rect.left) {
      config_.rect.right = config_.rect.left;
    }
    if (config_.rect.bottom < config_.rect.top) {
      config_.rect.bottom = config_.rect.top;
    }
  }


  /**
   * Redraw the control
   */
  void redraw()
  {
    if (!visible()) {
      return;
    }
    dc_.present_lock();
    if (config_.color_bg != color::none) {
      dc_.set_color(config_.color_bg);
      dc_.box(config_.rect);
    }
    draw_keys(false);
    dc_.present_lock(false);
  }


protected:

  virtual bool is_inside(vertex_type vertex) const final
  {
    return config_.rect.contain(vertex);
  }


  /**
   * Press / release the key on down / up, enter it on tap / long tap
   */
  virtual void on_event(vertex_type vertex, event_type ev) final
  {
    if (ev == event_up) {
      if (pressed_row_ != NONE) {
        const std::uint8_t row = pressed_row_;
        pressed_row_ = NONE;
        draw_key(row, pressed_idx_);
      }
      return;
    }
    std::uint8_t row, idx;
    if (!find(vertex, row, idx)) {
      return;
    }
    if (ev == event_down) {
      if (pressed_row_ != NONE) {
        const std::uint8_t r = pressed_row_;
        pressed_row_ = NONE;
        draw_key(r, pressed_idx_);
      }
      pressed_row_ = row;
      pressed_idx_ = idx;
      draw_key(row, idx);
      return;
    }
    enter(key_code(row, idx), ev == event_long_tap);
  }


  /**
   * Focus: NEXT / PREV move to the next / previous key, past the last / first key the focus passes on,
   * ENTER acts like a tap on the focused key, after enter and cancel the focus passes on;
   * with keep_focus() NEXT / PREV wrap around and the focus stays after enter and cancel
   */
  virtual bool on_focus(event_type ev) final
  {
    const std::uint8_t rows = layout().row_count;
    if (!has_focus()) {
      // take the focus at the first key, coming backwards at the last key
      focus_row_ = static_cast<std::uint8_t>(((ev == event_prev) && (rows > 0U)) ? rows - 1U : 0U);
      focus_idx_ = (ev == event_prev) ? last_key(focus_row_) : 0U;
      return rows > 0U;
    }
    if ((ev == event_next) || (ev == event_prev)) {
      std::uint8_t row = focus_row_, idx = focus_idx_;
      if (ev == event_next) {
        if (key_code(row, static_cast<std::uint8_t>(idx + 1U)) != 0U) { ++idx; }
        else if (row + 1U < rows)                                       { ++row; idx = 0U; }
        else if (keep_)                                                 { row = 0U; idx = 0U; }
        else                                                            { return false; }
      }
      else {
        if (idx > 0U)      { --idx; }
        else if (row > 0U) { --row; idx = last_key(row); }
        else if (keep_)    { row = static_cast<std::uint8_t>(rows - 1U); idx = last_key(row); }
        else               { return false; }
      }
      const std::uint8_t r0 = focus_row_, i0 = focus_idx_;
      focus_row_ = row;
      focus_idx_ = idx;
      dc_.present_lock();
      draw_key(r0, i0);
      draw_key(row, idx);
      dc_.present_lock(false);
      return true;
    }
    rect_type c;
    key_at(focus_row_, focus_idx_, c);
    on_event({ static_cast<std::int16_t>(c.left + c.width() / 2), static_cast<std::int16_t>(c.top + c.height() / 2) }, ev);
    // enter and cancel end the entry: the focus passes on, unless the keyboard keeps it
    const std::uint16_t code = key_code(focus_row_, focus_idx_);
    return keep_ || !(((ev == event_tap) || (ev == event_long_tap)) && ((code == KEY_ENTER) || (code == KEY_CANCEL)));
  }


private:

  inline const layout_type& layout() const
  {
    return *config_.layouts[layout_];
  }


  // half units in a layout row: HALF widens the key in front of it, GAP is an empty half unit
  enum : std::uint8_t { GAP = 0x1EU, HALF = 0x1FU };


  // special keys are the control chars, they and spaces merge with equal neighbors to wider keys
  static inline bool is_wide(std::uint16_t code)
  {
    return (code < 0x20U) || (code == ' ');
  }


  // upper case of a Latin-1 char
  static inline std::uint16_t upper(std::uint16_t code)
  {
    return ((code >= 'a') && (code <= 'z')) || ((code >= 0xE0U) && (code <= 0xFEU) && (code != 0xF7U)) ? static_cast<std::uint16_t>(code - 0x20U) : code;
  }


  // decode the next key of a row, returns its code (0 at the end), its width and the gap in front of it in half units
  static std::uint16_t next_key(const std::uint8_t*& p, std::uint8_t& units, std::uint8_t& gap)
  {
    gap = 0U;
    while ((*p == GAP) || (*p == HALF)) {   // a HALF at the row start is a gap too
      ++p;
      ++gap;
    }
    const std::uint16_t code = util::utf8_decode(p);
    units = 2U;
    if ((code != 0U) && is_wide(code)) {
      while (*p == code) {
        ++p;
        units = static_cast<std::uint8_t>(units + 2U);
      }
    }
    while ((code != 0U) && (*p == HALF)) {
      ++p;
      ++units;
    }
    return code;
  }


  // width of a row in half units
  static std::uint16_t row_units(const char* row)
  {
    std::uint16_t n = 0U;
    std::uint8_t  units, gap;
    for (const std::uint8_t* p = reinterpret_cast<const std::uint8_t*>(row); next_key(p, units, gap) != 0U; ) {
      n = static_cast<std::uint16_t>(n + gap + units);
    }
    return n;
  }


  // width of the widest row in half units
  std::uint16_t max_units() const
  {
    std::uint16_t m = 1U;
    for (std::uint8_t r = 0U; r < layout().row_count; ++r) {
      const std::uint16_t n = row_units(layout().rows[r]);
      m = n > m ? n : m;
    }
    return m;
  }


  // the cell of the key which starts at half unit u of a row and is 'units' half units wide, the gaps included
  rect_type cell(std::uint8_t row, std::uint16_t u, std::uint8_t units, std::uint16_t row_width, std::uint16_t width) const
  {
    const rect_type&   r = config_.rect;
    const std::int32_t w = r.width();
    const std::int32_t h = r.height();
    const std::int32_t off = static_cast<std::int32_t>(width - row_width) * w / 2;    // centers the row
    return { static_cast<std::int16_t>(r.left + (off + static_cast<std::int32_t>(u) * w) / width),
             static_cast<std::int16_t>(r.top  + static_cast<std::int32_t>(row) * h / layout().row_count),
             static_cast<std::int16_t>(r.left + (off + static_cast<std::int32_t>(u + units) * w) / width),
             static_cast<std::int16_t>(r.top  + static_cast<std::int32_t>(row + 1U) * h / layout().row_count) };
  }


  // walk the keys of a row up to key idx, returns its code and its cell
  std::uint16_t key_at(std::uint8_t row, std::uint8_t idx, rect_type& c) const
  {
    const std::uint16_t row_width = row_units(layout().rows[row]);
    const std::uint16_t width     = max_units();
    const std::uint8_t* p = reinterpret_cast<const std::uint8_t*>(layout().rows[row]);
    std::uint16_t u = 0U;
    std::uint8_t  units, gap;
    for (std::uint8_t i = 0U; ; ++i) {
      const std::uint16_t code = next_key(p, units, gap);
      u = static_cast<std::uint16_t>(u + gap);
      if ((code == 0U) || (i == idx)) {
        c = cell(row, u, units, row_width, width);
        return code;
      }
      u = static_cast<std::uint16_t>(u + units);
    }
  }


  inline std::uint16_t key_code(std::uint8_t row, std::uint8_t idx) const
  {
    rect_type c;
    return key_at(row, idx, c);
  }


  // index of the last key of a row
  std::uint8_t last_key(std::uint8_t row) const
  {
    std::uint8_t idx = 0U;
    while (key_code(row, static_cast<std::uint8_t>(idx + 1U)) != 0U) {
      ++idx;
    }
    return idx;
  }


  // find the key at the vertex, returns false if there is none (beside a shorter row)
  bool find(vertex_type vertex, std::uint8_t& row, std::uint8_t& idx) const
  {
    const std::int32_t h = config_.rect.height();
    if ((h <= 0) || (layout().row_count == 0U)) {
      return false;
    }
    row = static_cast<std::uint8_t>((static_cast<std::int32_t>(vertex.y) - config_.rect.top) * layout().row_count / h);
    rect_type c;
    for (idx = 0U; key_at(row, idx, c) != 0U; ++idx) {
      if ((vertex.x >= c.left) && (vertex.x < c.right)) {
        return true;
      }
    }
    return false;
  }


  // enter a key
  void enter(std::uint16_t code, bool long_tap)
  {
    switch (code) {
      case KEY_SHIFT :
        set_shift(long_tap ? (shift_ != 2U) : (shift_ == 0U), long_tap);
        break;
      case KEY_SWITCH :
        set_layout(static_cast<std::uint8_t>((layout_ + 1U) % config_.layout_count));
        break;
      default :
        if ((shift_ != 0U) && (code >= 0x20U)) {
          code = upper(code);
          if (shift_ == 1U) {
            set_shift(false);
          }
        }
        break;
    }
    key_ = code;
  }


  // draw all keys, or only the keys which change with shift
  void draw_keys(bool shift_only)
  {
    if (!visible()) {
      return;
    }
    dc_.present_lock();
    for (std::uint8_t row = 0U; row < layout().row_count; ++row) {
      std::uint16_t code;
      rect_type c;
      for (std::uint8_t idx = 0U; (code = key_at(row, idx, c)) != 0U; ++idx) {
        if (!shift_only || (code == KEY_SHIFT) || (upper(code) != code)) {
          draw_key(row, idx);
        }
      }
    }
    dc_.present_lock(false);
  }


  // draw a key
  void draw_key(std::uint8_t row, std::uint8_t idx)
  {
    rect_type c;
    const std::uint16_t code = key_at(row, idx, c);
    const std::int16_t  g    = config_.gap;
    const rect_type     k    = { static_cast<std::int16_t>(c.left + g / 2), static_cast<std::int16_t>(c.top + g / 2),
                                 static_cast<std::int16_t>(c.right - (g - g / 2)), static_cast<std::int16_t>(c.bottom - (g - g / 2)) };
    if ((k.right <= k.left) || (k.bottom <= k.top)) {
      return;     // no room for the key
    }
    const bool pressed = ((row == pressed_row_) && (idx == pressed_idx_)) || (has_focus() && (row == focus_row_) && (idx == focus_idx_));
    const color::value_type text = pressed ? config_.color_text_pressed : config_.color_text;

    dc_.present_lock();
    dc_.set_color(pressed ? config_.color_key_pressed : (code < 0x20U ? config_.color_key_special : config_.color_key));
    dc_.box(k, config_.radius);
    if (config_.color_border != color::none) {
      dc_.set_color(config_.color_border);
      dc_.rectangle(k, config_.radius);
    }

    // caption: the char, the name of the next layout or a symbol
    std::uint8_t buf[4];
    const std::uint8_t* caption = buf;
    buf[0] = 0U;
    if (code == KEY_SWITCH) {
      const char* name = config_.layouts[(layout_ + 1U) % config_.layout_count]->name;
      caption = !!name ? reinterpret_cast<const std::uint8_t*>(name) : buf;
    }
    else if (code >= 0x20U) {
      buf[util::utf8_encode(shift_ != 0U ? upper(code) : code, buf)] = 0U;
    }
    else {
      draw_symbol(k, code, text);
    }
    if ((caption[0] != 0U) && !!config_.font) {
      tc_.set_font(*config_.font);
      tc_.set_color(text);
      rect_type ext;
      tc_.get_extend(ext, caption);
      const std::int16_t x = static_cast<std::int16_t>(k.left + (k.width()  - ext.width())  / 2);
      const std::int16_t y = static_cast<std::int16_t>(k.top  + (k.height() - ext.height()) / 2);
      // a caption which reaches over the edge of the keyboard is cut there
      const rect_type& r   = config_.rect;
      const bool       cut = (x < r.left) || (x + ext.width() > r.right) || (y < r.top) || (y + ext.height() > r.bottom);
      shader::clipping clip(r);
      if (cut) {
        dc_.shader_register(&clip);
      }
      tc_.out({ x, y }, caption);
      if (cut) {
        dc_.shader_remove(&clip);
      }
    }
    dc_.present_lock(false);
  }


  // draw the symbol of a special key with primitives, so no glyphs are needed
  void draw_symbol(const rect_type& k, std::uint16_t code, color::value_type color)
  {
    if ((k.width() < 5) || (k.height() < 5)) {
      return;     // no room for a symbol
    }
    const std::int16_t s  = static_cast<std::int16_t>((k.width() < k.height() ? k.width() : k.height()) / 2);   // symbol size
    const std::int16_t a  = static_cast<std::int16_t>(s / 3 > 1 ? s / 3 : 1);                                     // arrow head size
    const std::int16_t t  = static_cast<std::int16_t>(s >= 12 ? 2 : 1);                                           // stroke
    const std::int16_t cx = static_cast<std::int16_t>(k.left + k.width() / 2);
    const std::int16_t cy = static_cast<std::int16_t>(k.top + k.height() / 2);
    const std::int16_t x0 = static_cast<std::int16_t>(cx - s / 2);
    const std::int16_t x1 = static_cast<std::int16_t>(x0 + s);
    const std::int16_t y0 = static_cast<std::int16_t>(cy - s / 2);
    const std::int16_t y1 = static_cast<std::int16_t>(y0 + s);
    dc_.set_color(color);
    switch (code) {
      case KEY_BACKSPACE :
      case KEY_ENTER : {
        // arrow to the left, enter with a riser at its right end
        const std::int16_t y = code == KEY_ENTER ? static_cast<std::int16_t>(cy + s / 4) : cy;
        dc_.triangle_solid({ x0, y }, { static_cast<std::int16_t>(x0 + a), static_cast<std::int16_t>(y - a) }, { static_cast<std::int16_t>(x0 + a), static_cast<std::int16_t>(y + a) });
        dc_.box({ static_cast<std::int16_t>(x0 + a), static_cast<std::int16_t>(y - t / 2), x1, static_cast<std::int16_t>(y - t / 2 + t) });
        if (code == KEY_ENTER) {
          dc_.box({ static_cast<std::int16_t>(x1 - t), static_cast<std::int16_t>(cy - s / 2), x1, static_cast<std::int16_t>(y - t / 2 + t) });
        }
        break;
      }
      case KEY_SHIFT : {
        // arrow up, outlined when off, solid when on, with a bar below for caps lock
        const vertex_type v0 = { cx, y0 };
        const vertex_type v1 = { static_cast<std::int16_t>(cx - a - t), static_cast<std::int16_t>(y0 + a + t) };
        const vertex_type v2 = { static_cast<std::int16_t>(cx + a + t), static_cast<std::int16_t>(y0 + a + t) };
        const rect_type stem = { static_cast<std::int16_t>(cx - t), static_cast<std::int16_t>(y0 + a + t), static_cast<std::int16_t>(cx + t + 1), static_cast<std::int16_t>(y1 - (shift_ == 2U ? 2 * t + 1 : 0)) };
        if (shift_ == 0U) {
          dc_.triangle(v0, v1, v2);
          dc_.rectangle(stem);
        }
        else {
          dc_.triangle_solid(v0, v1, v2);
          dc_.box(stem);
        }
        if (shift_ == 2U) {
          dc_.box({ static_cast<std::int16_t>(cx - a - t), static_cast<std::int16_t>(y1 - t), static_cast<std::int16_t>(cx + a + t + 1), y1 });
        }
        break;
      }
      case KEY_LEFT :
      case KEY_RIGHT : {
        // triangle pointing left / right
        const std::int16_t h  = static_cast<std::int16_t>(s / 2 > 1 ? s / 2 : 1);
        const std::int16_t xt = static_cast<std::int16_t>(code == KEY_LEFT ? cx - h / 2 - 1 : cx + h / 2 + 1);   // tip
        const std::int16_t xb = static_cast<std::int16_t>(code == KEY_LEFT ? cx + h / 2 : cx - h / 2);           // base
        dc_.triangle_solid({ xt, cy }, { xb, static_cast<std::int16_t>(cy - h) }, { xb, static_cast<std::int16_t>(cy + h) });
        break;
      }
      case KEY_CANCEL : {
        // a cross
        const std::int16_t h = static_cast<std::int16_t>(s / 2 > 1 ? s / 2 : 1);
        for (std::int16_t i = 0; i < t; ++i) {
          dc_.line({ static_cast<std::int16_t>(cx - h + i), static_cast<std::int16_t>(cy - h) }, { static_cast<std::int16_t>(cx + h + i), static_cast<std::int16_t>(cy + h) });
          dc_.line({ static_cast<std::int16_t>(cx - h + i), static_cast<std::int16_t>(cy + h) }, { static_cast<std::int16_t>(cx + h + i), static_cast<std::int16_t>(cy - h) });
        }
        break;
      }
      default :
        break;
    }
  }


public:

  ///////////////////////////////////////////////////////////////////////////////
  // L A Y O U T S

  /**
   * Numeric keypad, phone / PIN order: 1 2 3 on top, backspace, 0 and enter in the last row
   */
  static const layout_type& layout_numeric()
  {
    static const char* const rows[] = { "123", "456", "789", "\b0\r" };
    static const layout_type layout = { "123", rows, 4U };
    return layout;
  }


  /**
   * Decimal keypad: digits, minus, decimal point, backspace and enter
   */
  static const layout_type& layout_decimal()
  {
    static const char* const rows[] = { "123\b", "456-", "789.", "0\r\r\r" };
    static const layout_type layout = { "123", rows, 4U };
    return layout;
  }


  /**
   * Hex keypad: 0-9, A-F, backspace and enter
   */
  static const layout_type& layout_hex()
  {
    static const char* const rows[] = { "0123", "4567", "89AB", "CDEF", "\b\b\r\r" };
    static const layout_type layout = { "hex", rows, 5U };
    return layout;
  }


  /**
   * English QWERTY layout, combine it with layout_symbols()
   */
  static const layout_type& layout_qwerty()
  {
    static const char* const rows[] = { "qwertyuiop", "asdfghjkl", "\x0E\x1Fzxcvbnm\b\x1F", "\x0F\x0F\x1B\x11  \x12.\r\r" };
    static const layout_type layout = { "abc", rows, 4U };
    return layout;
  }


  /**
   * German QWERTZ layout with umlauts and sharp s, combine it with layout_symbols()
   */
  static const layout_type& layout_qwertz()
  {
    static const char* const rows[] = { "qwertzuiop\xC3\xBC", "asdfghjkl\xC3\xB6\xC3\xA4", "\x0E\x1F\x1Eyxcvbnm\xC3\x9F\b", "\x0F\x0F\x1B\x11   \x12.\r\r" };
    static const layout_type layout = { "abc", rows, 4U };
    return layout;
  }


  /**
   * Digits and punctuation
   */
  static const layout_type& layout_symbols()
  {
    static const char* const rows[] = { "1234567890", "@#$%&*-+()", "!?\"':;/,_\b", "\x0F\x0F\x1B\x11  \x12.\r\r" };
    static const layout_type layout = { "123", rows, 4U };
    return layout;
  }
};


} // namespace widget
} // namespace vic

#endif  // _VIC_WIDGET_KEYBOARD_H_
