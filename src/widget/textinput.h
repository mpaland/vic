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
// \brief Text input widget, a single line edit field with a cursor at the end of the text
//
// Usage:
// vic::widget::textinput::config_type _cfg = { { 10, 10, 130, 30 }, &_font, 16U, 0U,
//                                              vic::color::white, vic::color::black, vic::color::cyan, vic::color::gray10 };
// vic::widget::textinput ti(_head, _cfg);
// ti.init();
// ti.key('4'); ti.key('2'); ti.key('\b');   // "4"
// kb.set_target(&ti);                         // or let an on-screen keyboard type into it
//
// Behavior:
// - the text is edited at its end: key() appends a printable char, '\b' deletes the last char,
//   other control codes (e.g. '\r' for enter) are not handled and left to the application
// - the text is copied into the widget, max_len limits it in bytes (UTF-8), at most VIC_WIDGET_TEXTINPUT_LEN
// - mask != 0 shows every char as the mask char, e.g. '*' for a PIN or a password
// - a text wider than the field is scrolled left, so its end and the cursor stay visible
// - the cursor is a bar after the text, set_cursor() shows / hides it (focus, blinking)
// - key() and set_cursor() repaint only a clipped strip around the change (chars of anti aliased
//   fonts reach into their neighbors, the strip covers that), color_bg must not be color::none
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_WIDGET_TEXTINPUT_H_
#define _VIC_WIDGET_TEXTINPUT_H_

#include "widget.h"


// maximum text length in bytes (without the terminating zero)
#ifndef VIC_WIDGET_TEXTINPUT_LEN
#define VIC_WIDGET_TEXTINPUT_LEN  63U
#endif


namespace vic {
namespace widget {


class textinput : public base
{
public:
  // configuration
  typedef struct tag_config_type {
    rect_type               rect;           // widget rect
    const font::font_type*  font;           // font, must stay valid
    std::uint8_t            max_len;        // maximum text length in bytes, 0 or > VIC_WIDGET_TEXTINPUT_LEN for VIC_WIDGET_TEXTINPUT_LEN
    std::uint16_t           mask;           // mask char shown instead of each char, 0 to show the text
    color::value_type       color_text;     // text color
    color::value_type       color_bg;       // background color
    color::value_type       color_cursor;   // cursor color
    color::value_type       color_border;   // border color, color::none for no border
  } config_type;

private:
  static const std::int16_t PAD      = 2;   // space between the border and the text
  static const std::int16_t CURSOR_W = 1;   // cursor width

  dc            dc_;          // drawing context
  tc            tc_;          // text context
  config_type   config_;      // configuration
  char          text_[VIC_WIDGET_TEXTINPUT_LEN + 1U];
  std::size_t   len_;         // text length in bytes
  std::int16_t  offset_;      // scroll offset in pixel, the text is shifted left by it
  bool          cursor_;      // cursor visible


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
    , len_(0U)
    , offset_(0)
    , cursor_(true)
  {
    text_[0] = 0;
    if ((config_.max_len == 0U) || (config_.max_len > VIC_WIDGET_TEXTINPUT_LEN)) {
      config_.max_len = static_cast<std::uint8_t>(VIC_WIDGET_TEXTINPUT_LEN);
    }
  }


  /**
   * Init: draw the widget
   */
  virtual void init() final
  {
    redraw();
  }


  /**
   * Set a new text and redraw
   * \param utf8 Zero terminated UTF-8 text, copied and cut to max_len at a char boundary, nullptr clears the text
   */
  void set_text(const char* utf8)
  {
    len_ = 0U;
    if (!!utf8) {
      while ((utf8[len_] != 0) && (len_ < config_.max_len)) {
        text_[len_] = utf8[len_];
        ++len_;
      }
      if ((len_ > 0U) && ((utf8[len_] & 0xC0) == 0x80)) {
        // cut inside a char: remove its lead and continuation bytes
        len_ = prev(len_);
      }
    }
    text_[len_] = 0;
    scroll();
    redraw();
  }


  /**
   * Returns the text
   * \return Zero terminated UTF-8 text
   */
  inline const char* get_text() const
  {
    return text_;
  }


  /**
   * Returns the text length
   * \return Length in bytes
   */
  inline std::size_t get_length() const
  {
    return len_;
  }


  /**
   * Clear the text
   */
  void clear()
  {
    if (len_ > 0U) {
      len_     = 0U;
      text_[0] = 0;
      scroll();
      repaint(area());
    }
  }


  /**
   * Process a key: a printable char is appended, '\b' deletes the last char
   * \param code Char in 16 bit UNICODE format
   * \return True if the text changed, false if the key is not handled (control code, text full or empty)
   */
  bool key(std::uint16_t code)
  {
    if (code == '\b') {
      return backspace();
    }
    if ((code < 0x20U) || (code == 0x7FU)) {
      return false;
    }
    std::uint8_t ch[3];
    const std::size_t n = util::utf8_encode(code, ch);
    if (len_ + n > config_.max_len) {
      return false;
    }
    const std::int16_t x0 = x_of(len_);
    for (std::size_t i = 0U; i < n; ++i) {
      text_[len_++] = static_cast<char>(ch[i]);
    }
    text_[len_] = 0;
    changed(x0, x_of(len_) + CURSOR_W);
    return true;
  }


  /**
   * Delete the last char
   * \return True if a char was deleted, false if the text is empty
   */
  bool backspace()
  {
    if (len_ == 0U) {
      return false;
    }
    const std::int16_t x1 = static_cast<std::int16_t>(x_of(len_) + CURSOR_W);
    len_ = prev(len_);
    text_[len_] = 0;
    changed(x_of(len_), x1);
    return true;
  }


  /**
   * Show or hide the cursor, e.g. to show the focus or to let it blink
   * \param visible True to show the cursor
   */
  void set_cursor(bool visible)
  {
    if (visible != cursor_) {
      cursor_ = visible;
      const std::int16_t x = x_of(len_);
      repaint({ x, 0, static_cast<std::int16_t>(x + CURSOR_W), 0 });
    }
  }


  /**
   * Returns the cursor visibility
   * \return True if the cursor is shown
   */
  inline bool get_cursor() const
  {
    return cursor_;
  }


  /**
   * Redraw the control
   */
  void redraw()
  {
    dc_.present_lock();
    if (config_.color_border != color::none) {
      dc_.set_color(config_.color_border);
      dc_.rectangle(config_.rect);
    }
    dc_.set_color(config_.color_bg);
    dc_.box(inner_rect());
    repaint(area());
    dc_.present_lock(false);
  }


protected:

  virtual bool is_inside(vertex_type vertex) const final
  {
    return config_.rect.contain(vertex);
  }


private:

  // the cell inside the border
  inline rect_type inner_rect() const
  {
    rect_type r = config_.rect;
    if (config_.color_border != color::none) {
      r.left++; r.top++; r.right--; r.bottom--;
    }
    return r;
  }


  // the text area: the cell without the left and right padding
  inline rect_type area() const
  {
    rect_type r = inner_rect();
    r.left  = static_cast<std::int16_t>(r.left + PAD);
    r.right = static_cast<std::int16_t>(r.right - PAD);
    return r;
  }


  // byte index of the char before pos
  inline std::size_t prev(std::size_t pos) const
  {
    do { --pos; } while ((pos > 0U) && ((text_[pos] & 0xC0) == 0x80));
    return pos;
  }


  // byte index of the char after pos
  inline std::size_t next(std::size_t pos) const
  {
    do { ++pos; } while ((text_[pos] & 0xC0) == 0x80);
    return pos;
  }


  // the shown string (the text or mask chars) of the chars from byte 'from' to 'to' (exclusive)
  void shown(std::size_t from, std::size_t to, std::uint8_t* buf) const
  {
    std::size_t n = 0U;
    for (std::size_t p = from; p < to; ) {
      if (config_.mask != 0U) {
        n += util::utf8_encode(config_.mask, buf + n);
        p  = next(p);
      }
      else {
        buf[n++] = static_cast<std::uint8_t>(text_[p++]);
      }
    }
    buf[n] = 0U;
  }


  // x position of the char at byte pos, every char is placed at the width of the shown text before it
  std::int16_t x_of(std::size_t pos)
  {
    if (!config_.font) {
      return area().left;
    }
    std::uint8_t buf[3U * VIC_WIDGET_TEXTINPUT_LEN + 1U];
    shown(0U, pos, buf);
    tc_.set_font(*config_.font);
    rect_type ext;
    tc_.get_extend(ext, buf);
    return static_cast<std::int16_t>(area().left - offset_ + ext.width());
  }


  // scroll the text, so its end and the cursor fit into the area, returns true if the offset changed
  bool scroll()
  {
    const std::int16_t old = offset_;
    offset_ = 0;
    const std::int16_t over = static_cast<std::int16_t>(x_of(len_) + CURSOR_W - area().right);
    offset_ = over > 0 ? over : 0;
    return offset_ != old;
  }


  // the text changed between x0 and x1 (cursor incl.): repaint that part, or all after scrolling
  void changed(std::int32_t x0, std::int32_t x1)
  {
    if (scroll()) {
      repaint(area());
      return;
    }
    // chars of anti aliased fonts reach up to a quarter of the font height into their neighbors
    const std::int32_t m = config_.font->info().ysize / 4 + 1;
    repaint({ static_cast<std::int16_t>(x0 - m), 0, static_cast<std::int16_t>(x1 + m), 0 });
  }


  /**
   * Repaint the columns from strip.left to strip.right (exclusive) of the text area: background,
   * all chars reaching into it and the cursor, clipped to the strip, so it equals a full redraw there
   * \param strip Columns to repaint, top and bottom are ignored
   */
  void repaint(const rect_type& strip)
  {
    const rect_type a = area();
    rect_type c = { strip.left < a.left ? a.left : strip.left, a.top, strip.right > a.right ? a.right : strip.right, a.bottom };
    if ((c.left >= c.right) || !config_.font) {
      return;
    }
    shader::clipping clip(c);
    dc_.present_lock();
    dc_.shader_register(&clip);
    dc_.set_color(config_.color_bg);
    dc_.box(c);

    const std::int16_t h = static_cast<std::int16_t>(config_.font->info().ysize);
    const std::int16_t y = static_cast<std::int16_t>(a.top + (a.height() - h) / 2);
    tc_.set_color(config_.color_text);
    std::int16_t x = x_of(0U);
    for (std::size_t p = 0U, n; p < len_; p = n) {
      n = next(p);
      const std::int16_t xn = x_of(n);
      if ((xn + h > c.left) && (x - h < c.right)) {
        std::uint8_t buf[4];
        shown(p, n, buf);
        tc_.out({ x, y }, buf);
      }
      x = xn;
    }
    if (cursor_) {
      dc_.set_color(config_.color_cursor);
      dc_.box({ x, y, static_cast<std::int16_t>(x + CURSOR_W), static_cast<std::int16_t>(y + h) });
    }
    dc_.shader_remove(&clip);
    dc_.present_lock(false);
  }
};


} // namespace widget
} // namespace vic

#endif  // _VIC_WIDGET_TEXTINPUT_H_
