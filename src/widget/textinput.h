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
// \brief Text input widget, a modal box with a caption, an edit field and an on-screen keyboard
//
// Usage:
// vic::widget::textinput::config_type _cfg = { { 0, 0, 0, 0 }, 3U, 4U, 3U, 0U, 0U, &_font, nullptr, nullptr, 0U,
//                                              vic::color::white, vic::color::gray02, vic::color::none,
//                                              vic::color::white, vic::color::darkblue,
//                                              vic::color::black, vic::color::cyan,
//                                              vic::color::gray04, vic::color::gray08, vic::color::gray10, vic::color::black };
// vic::widget::textinput in(_head, _cfg);     // create it after the other widgets of the screen
// in.set_on_close(on_close, nullptr);         // on_close() redraws the screen and reads the text
// in.show("Search", "80s");
//
// void on_close(vic::widget::textinput& box, bool accepted, void* arg)
// {
//   redraw_screen();                          // the box keeps no background, the screen is drawn again
//   if (accepted) { search(box.get_text()); } // enter: accepted, cancel: the text of show() is back
// }
//
// Configuration:
// - the box fills config.rect, an empty rect ({ 0, 0, 0, 0 }) for the whole screen; from top to bottom: a caption
//   bar (one line of font_caption and the padding), the edit field (one line of font and twice the padding) and
//   the keyboard, which takes the rest of the box
// - the rects of the field and the keyboard follow from the configuration, they are set at the construction and
//   by place(), get_field_rect() and get_keyboard_rect() return them
// - layouts: the keyboard layouts (see keyboard.h), nullptr for layout_qwerty() and layout_symbols(); the layouts
//   need the cancel key '\x1B' and enter '\r' to close the box by touch, the predefined letter layouts have both
// - max_len and mask are the ones of the edit field: the text length in bytes, a mask char for a PIN or password
// - color_border frames the box, the field and the keys, color::none for no borders
// - the caption is NOT copied, it must stay valid while the box is open; the text is copied into the field
// - place() gives the box a new rect, the field and the keyboard get their rects in it like at the construction.
//   Padding, gap, corner radius and the fonts stay. show(false) hides the box with its field and keyboard
//
// Behavior:
// - show() draws the box over the screen with the text in the field and the cursor at its end, the keyboard
//   shows its first layout without shift; while the box is open it takes all events: it covers the whole screen
//   for base::event(), so it must be created after the other widgets of the screen (the last created widget
//   receives the event)
// - typing: see editor.h - char keys insert at the cursor, backspace erases, a long tap on backspace clears the
//   text, the cursor keys and a tap on the field move the cursor
// - enter (or close(true)) accepts the text: the box closes, the on_close callback gets accepted = true
// - cancel, a long tap on enter (or close()) restores the text of show(): the box closes, accepted = false
// - closing: the focus goes back to the widget which had it at show(), then the on_close callback is called,
//   the text stays readable with get_text() until the next show()
// - focus: if a widget has the focus at show() (an application with buttons), the keyboard takes it, NEXT / PREV
//   move over its keys and wrap around, ENTER enters the focused key; a touch application without a focused
//   widget keeps it so: no key is drawn focused
// - the box keeps no copy of the screen below it: the on_close callback redraws the screen, it may also show()
//   the next input; a show() on an open box first closes it (not accepted)
// - one object serves all inputs, nothing is allocated; it holds an editfield, a keyboard and an editor
// - the cursor does not blink by itself: show_cursor() hides and shows it, e.g. from a timer
// - a widget below the box which is updated while the box is open draws over it, pause such updates or
//   call redraw() after them
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_WIDGET_TEXTINPUT_H_
#define _VIC_WIDGET_TEXTINPUT_H_

#include "widget.h"
#include "editfield.h"
#include "keyboard.h"
#include "editor.h"


namespace vic {
namespace widget {


class textinput : public base
{
public:
  /**
   * Close callback, set with set_on_close()
   * \param box The text input, closed, get_text() returns the text
   * \param accepted True for enter, false for cancel (the text of show() is back)
   * \param arg The argument given in set_on_close()
   */
  typedef void (*on_close_type)(textinput& box, bool accepted, void* arg);

  // configuration
  typedef struct tag_config_type {
    rect_type                     rect;               // box rect, an empty rect ({ 0, 0, 0, 0 }) for the whole screen
    std::uint8_t                  radius;             // corner radius of the box and the keys, 0 for sharp corners
    std::uint8_t                  padding;            // inner spacing in pixel
    std::uint8_t                  gap;                // gap between the keys
    std::uint8_t                  max_len;            // maximum text length in bytes, 0 for VIC_WIDGET_EDITFIELD_LEN
    std::uint16_t                 mask;               // mask char of the field (see editfield.h), 0 to show the text
    const font::font_type*        font;               // field and key font, must stay valid
    const font::font_type*        font_caption;       // caption font, nullptr for font, must stay valid
    const keyboard::layout_type* const* layouts;      // keyboard layouts, nullptr for QWERTY and symbols, must stay valid
    std::uint8_t                  layout_count;       // number of layouts
    color::value_type             color_text;         // text color of the field and the keys
    color::value_type             color_bg;           // box color, also between the keys
    color::value_type             color_border;       // border of the box, the field and the keys, color::none for none
    color::value_type             color_caption;      // caption color
    color::value_type             color_caption_bg;   // caption bar color
    color::value_type             color_field;        // field background
    color::value_type             color_cursor;       // cursor color
    color::value_type             color_key;          // char key color
    color::value_type             color_key_special;  // special key color (backspace, enter, shift, switch, cancel)
    color::value_type             color_key_pressed;  // key color while pressed or focused
    color::value_type             color_text_pressed; // key caption color while pressed or focused
  } config_type;

private:
  dc            dc_;              // drawing context
  tc            tc_;              // text context
  config_type   config_;          // configuration
  rect_type     box_;             // box rect
  editfield     field_;           // the field, created after the box: it receives the events on top of it
  keyboard      kb_;              // the keyboard
  editor        ed_;              // types the keys into the field
  const char*   caption_;         // caption, nullptr for none
  on_close_type on_close_;        // close callback, nullptr for none
  void*         on_close_arg_;    // close callback argument
  base*         focus_prev_;      // the focused widget at show()
  bool          open_;            // true while the box is shown
  bool          accepted_;        // result of the last close


public:
  /**
   * ctor
   * \param head Reference to the head driver
   * \param config Configuration params
   */
  textinput(drv& head, const config_type& config)
    : base(head)
    , dc_(head)
    , tc_(dc_)
    , config_(config)
    , box_(box_rect(head, config))
    , field_(head, field_config(box_, config))
    , kb_(head, keyboard_config(box_, config))
    , ed_(head, editor_config(kb_))
    , caption_(nullptr)
    , on_close_(nullptr)
    , on_close_arg_(nullptr)
    , focus_prev_(nullptr)
    , open_(false)
    , accepted_(false)
  {
    field_.event_enable(false);       // a closed box takes no events
    kb_.event_enable(false);
    kb_.keep_focus();                 // enter and cancel close the box, the focus goes back then
    ed_.set_event_handler(on_edit, this);
  }


  /**
   * dtor: an open box gives the focus back, the close callback is not called
   */
  ~textinput()
  {
    if (open_ && (*get_focused() == &kb_)) {
      *get_focused() = focus_prev_;
    }
  }


  /**
   * Init: draws the box if it is open
   */
  virtual void init() final
  {
    redraw();
  }


  /**
   * Show the box, an open box is closed first (not accepted)
   * \param caption Caption (UTF-8), nullptr for an empty caption bar, must stay valid while the box is open
   * \param text Text (UTF-8) in the field at the start, copied, nullptr for an empty field
   */
  void show(const char* caption, const char* text = nullptr)
  {
    close();
    caption_  = caption;
    accepted_ = false;
    open_     = true;
    field_.event_enable(true);
    kb_.event_enable(true);
    if (!!*get_focused()) {
      // an application with focus navigation: the keyboard takes the focus
      focus_prev_    = *get_focused();
      *get_focused() = &kb_;
    }
    dc_.present_lock();
    kb_.set_shift(false);
    if (kb_.get_layout() != 0U) {
      kb_.set_layout(0U);
    }
    field_.set_text(text);
    ed_.set_field(&field_);           // a new session: cancel restores this text
    redraw();
    dc_.present_lock(false);
  }


  /**
   * Show or hide the widget with its field and keyboard, see base::show(). This does not open or close the box:
   * a hidden box draws nothing and gets no event, after show(true) init() draws the box if it is open
   * \param on False to hide the widget
   */
  void show(bool on = true)
  {
    base::show(on);
    field_.show(on);
    kb_.show(on);
  }


  /**
   * Give the widget its place, e.g. the box of a layout part (layout.h). Nothing is drawn, init() draws an open
   * box there. The field and the keyboard get their rects in the new box, an empty rect gives an empty box.
   * An open box still takes the events of the whole screen
   * \param rect The new place of the box
   */
  void place(const rect_type& rect)
  {
    box_ = clip_rect(head_, rect);
    field_.place(field_config(box_, config_).rect);
    kb_.place(keyboard_config(box_, config_).rect);
  }


  /**
   * Close the box: the focus goes back, then the close callback is called
   * The box is not erased, the close callback redraws the screen.
   * \param accept True to accept the text (like enter), false to restore the text of show() (like cancel)
   */
  void close(bool accept = false)
  {
    if (!open_) {
      return;
    }
    if (accept) {
      ed_.accept();                   // the editor calls on_edit(), which closes the box
    }
    else {
      ed_.cancel();
    }
  }


  /**
   * Returns true while the box is shown
   */
  inline bool is_open() const
  {
    return open_;
  }


  /**
   * Returns the result of the last close
   * \return True if the text was accepted, false for cancel or while the box is open
   */
  inline bool is_accepted() const
  {
    return accepted_;
  }


  /**
   * Returns the text of the field
   * \return Zero terminated UTF-8 text, valid until the next show()
   */
  inline const char* get_text() const
  {
    return field_.get_text();
  }


  /**
   * Show or hide the cursor of the field, e.g. from a timer to let it blink
   * \param on True to show the cursor
   */
  void show_cursor(bool on)
  {
    if (open_) {
      field_.show_cursor(on);
    }
  }


  /**
   * Returns the rect of the edit field, e.g. for the cursor of a touch demo
   */
  inline rect_type get_field_rect() const
  {
    return field_config(box_, config_).rect;
  }


  /**
   * Returns the rect of the keyboard
   */
  inline rect_type get_keyboard_rect() const
  {
    return keyboard_config(box_, config_).rect;
  }


  /**
   * Set the close callback, called after the box is closed
   * \param handler Callback, nullptr for none
   * \param arg Argument passed to the callback
   */
  void set_on_close(on_close_type handler, void* arg = nullptr)
  {
    on_close_     = handler;
    on_close_arg_ = arg;
  }


  /**
   * Redraw the box if it is open
   */
  void redraw()
  {
    if (!open_ || !config_.font || !visible()) {
      return;
    }
    const std::int16_t bd = border(config_);
    const std::int16_t p  = config_.padding;

    dc_.present_lock();
    draw_frame();
    if (!!caption_) {
      // a caption which is wider than the box is cut at its edge
      shader::clipping clip({ static_cast<std::int16_t>(box_.left + bd), static_cast<std::int16_t>(box_.top + bd),
                              static_cast<std::int16_t>(box_.right - bd), static_cast<std::int16_t>(box_.bottom - bd) });
      dc_.shader_register(&clip);
      tc_.set_font(caption_font(config_));
      tc_.set_color(config_.color_caption);
      tc_.out({ static_cast<std::int16_t>(box_.left + bd + p), static_cast<std::int16_t>(box_.top + bd + p / 2) },
              reinterpret_cast<const std::uint8_t*>(caption_));
      dc_.shader_remove(&clip);
    }
    field_.init();
    kb_.init();
    dc_.present_lock(false);
  }


protected:

  /**
   * An open box covers the whole screen, a closed one nothing
   */
  virtual bool is_inside(vertex_type vertex) const final
  {
    (void)vertex;
    return open_;
  }


private:

  // the caption font
  static inline const font::font_type& caption_font(const config_type& c)
  {
    return !!c.font_caption ? *c.font_caption : *c.font;
  }


  // 1 with a border, else 0
  static inline std::int16_t border(const config_type& c)
  {
    return (c.color_border != color::none) ? 1 : 0;
  }


  // a rect on the screen
  static rect_type clip_rect(const drv& head, rect_type r)
  {
    const std::int16_t sw = static_cast<std::int16_t>(head.screen_width());
    const std::int16_t sh = static_cast<std::int16_t>(head.screen_height());
    r.left   = (r.left < 0)    ? static_cast<std::int16_t>(0) : r.left;
    r.top    = (r.top < 0)     ? static_cast<std::int16_t>(0) : r.top;
    r.right  = (r.right > sw)  ? sw : r.right;
    r.bottom = (r.bottom > sh) ? sh : r.bottom;
    return r;
  }


  // the box: the configured rect on the screen, the whole screen for an empty rect
  static rect_type box_rect(const drv& head, const config_type& c)
  {
    if (c.rect.empty()) {
      return { 0, 0, static_cast<std::int16_t>(head.screen_width()), static_cast<std::int16_t>(head.screen_height()) };
    }
    return clip_rect(head, c.rect);
  }


  // the field: below the caption bar, one line of the font and the padding above and below it
  static editfield::config_type field_config(const rect_type& b, const config_type& c)
  {
    const std::int16_t bd  = border(c);
    const std::int16_t p   = c.padding;
    const std::int16_t lh  = !!c.font ? static_cast<std::int16_t>(c.font->info().ysize) : 0;
    const std::int16_t ch  = !!c.font ? static_cast<std::int16_t>(caption_font(c).info().ysize + p) : 0;
    rect_type r = { static_cast<std::int16_t>(b.left + bd + p), static_cast<std::int16_t>(b.top + bd + ch + p),
                    static_cast<std::int16_t>(b.right - bd - p), static_cast<std::int16_t>(b.top + bd + ch + p + lh + 2 * p) };
    // a box which is too small for the field: the field ends at the box, down to an empty field
    r.bottom = (r.bottom > b.bottom - bd) ? static_cast<std::int16_t>(b.bottom - bd) : r.bottom;
    r.top    = (r.top > r.bottom) ? r.bottom : r.top;
    r.right  = (r.right < r.left) ? r.left : r.right;
    const editfield::config_type f = { r, c.font, c.max_len, c.mask, c.color_text, c.color_field, c.color_cursor, c.color_border };
    return f;
  }


  // the keyboard: the rest of the box below the field
  static keyboard::config_type keyboard_config(const rect_type& b, const config_type& c)
  {
    static const keyboard::layout_type* const _layouts[] = { &keyboard::layout_qwerty(), &keyboard::layout_symbols() };
    const rect_type    f  = field_config(b, c).rect;
    const std::int16_t bd = border(c);
    const std::int16_t p  = c.padding;
    const bool         dl = !c.layouts || (c.layout_count == 0U);
    std::int16_t       top = static_cast<std::int16_t>(f.bottom + p);
    const std::int16_t bottom = static_cast<std::int16_t>(b.bottom - bd - p);
    top = (top > bottom) ? bottom : top;
    const keyboard::config_type k = {
      { f.left, top, f.right, bottom },
      c.radius, c.gap, c.font,
      dl ? _layouts : c.layouts, dl ? static_cast<std::uint8_t>(2U) : c.layout_count,
      c.color_text, c.color_text_pressed, c.color_key, c.color_key_special, c.color_key_pressed, c.color_bg, c.color_border
    };
    return k;
  }


  // the editor of the keyboard, the field comes with show()
  static editor::config_type editor_config(keyboard& kb)
  {
    const editor::config_type e = { &kb, nullptr };
    return e;
  }


  // the box with the caption bar and the border
  void draw_frame()
  {
    const rect_type&   b  = box_;
    std::int16_t cb = static_cast<std::int16_t>(b.top + border(config_) + caption_font(config_).info().ysize + config_.padding);
    cb = (cb > b.bottom) ? b.bottom : cb;       // a box which is lower than the caption bar
    std::int16_t r = config_.radius;
    r = (r > cb - b.top) ? static_cast<std::int16_t>(cb - b.top) : r;
    r = (r > (b.bottom - cb) / 2) ? static_cast<std::int16_t>((b.bottom - cb) / 2) : r;
    r = (r < 0) ? static_cast<std::int16_t>(0) : r;
    // caption bar with the upper and body with the lower rounded corners (see msgbox.h)
    dc_.set_color(config_.color_caption_bg);
    dc_.box({ b.left, b.top, b.right, static_cast<std::int16_t>(cb + r) }, static_cast<std::uint16_t>(r));
    dc_.set_color(config_.color_bg);
    dc_.box({ b.left, cb, b.right, static_cast<std::int16_t>(b.bottom - r) });
    if (r > 0) {
      dc_.box({ b.left, static_cast<std::int16_t>(b.bottom - 2 * r), b.right, b.bottom }, static_cast<std::uint16_t>(r));
    }
    if (config_.color_border != color::none) {
      dc_.set_color(config_.color_border);
      dc_.rectangle(b, config_.radius);
    }
  }


  // the editor ended the session: enter (event_tap) or cancel (event_long_tap)
  static void on_edit(base& w, vertex_type v, event_type ev, void* arg)
  {
    (void)w; (void)v;
    textinput& t = *static_cast<textinput*>(arg);
    if ((ev == event_tap) || (ev == event_long_tap)) {
      t.finish(ev == event_tap);
    }
  }


  // close the box
  void finish(bool accepted)
  {
    if (!open_) {
      return;
    }
    open_     = false;
    accepted_ = accepted;
    field_.event_enable(false);
    kb_.event_enable(false);
    if (*get_focused() == &kb_) {
      *get_focused() = focus_prev_;
    }
    focus_prev_ = nullptr;
    if (!!on_close_) {
      on_close_(*this, accepted, on_close_arg_);
    }
  }
};


} // namespace widget
} // namespace vic

#endif  // _VIC_WIDGET_TEXTINPUT_H_
