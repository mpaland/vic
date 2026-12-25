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
// \brief Edit field widget, a single line display of a text and a cursor
//
// Usage:
// vic::widget::editfield::config_type _cfg = { { 10, 10, 130, 30 }, &_font, 16U, 0U,
//                                              vic::color::white, vic::color::black, vic::color::cyan, vic::color::gray10 };
// vic::widget::editfield ed(_head, _cfg);
// ed.init();
// ed.insert('4'); ed.insert('2'); ed.erase();    // "4"
// ed.set_cursor(0U); ed.insert('1');             // "14", the cursor is after the '1'
//
// Behavior:
// - the field shows a text and a cursor, it has no keys and no focus: an editor (see editor.h) or the
//   application edits it, e.g. with the keys of an on-screen keyboard or of buttons
// - insert() inserts a printable char at the cursor, erase() deletes the char before the cursor
// - the cursor position counts chars (not bytes), the text is UTF-8
// - the text is copied into the widget, max_len limits it in bytes (UTF-8), at most VIC_WIDGET_EDITFIELD_LEN
// - mask != 0 shows every char as the mask char, e.g. '*' for a PIN or a password
// - mask = MASK_DOT shows every char as a dot, drawn (not a font char) in the vertical middle of the line
// - a text wider than the field is scrolled, so the cursor stays visible
// - the cursor is a bar, show_cursor() shows / hides it (active field, blinking)
// - insert(), erase(), set_cursor() and show_cursor() repaint only a clipped strip around the change (chars of
//   anti aliased fonts reach into their neighbors, the strip covers that), color_bg must not be color::none
// - place() gives the widget a new rect, the text is scrolled anew so the cursor is visible in it
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_WIDGET_EDITFIELD_H_
#define _VIC_WIDGET_EDITFIELD_H_

#include "widget.h"


// maximum text length in bytes (without the terminating zero)
#ifndef VIC_WIDGET_EDITFIELD_LEN
#define VIC_WIDGET_EDITFIELD_LEN  63U
#endif


namespace vic {
namespace widget {


class editfield : public base
{
public:
  // configuration
  typedef struct tag_config_type {
    rect_type               rect;           // widget rect
    const font::font_type*  font;           // font, must stay valid
    std::uint8_t            max_len;        // maximum text length in bytes, 0 or > VIC_WIDGET_EDITFIELD_LEN for VIC_WIDGET_EDITFIELD_LEN
    std::uint16_t           mask;           // mask char shown instead of each char, MASK_DOT for drawn dots, 0 to show the text
    color::value_type       color_text;     // text color
    color::value_type       color_bg;       // background color
    color::value_type       color_cursor;   // cursor color
    color::value_type       color_border;   // border color, color::none for no border
  } config_type;

  // mask: every char is shown as a drawn, vertically centered dot (the code of the bullet char)
  static const std::uint16_t MASK_DOT = 0x2022U;

private:
  static const std::int16_t PAD      = 2;   // space between the border and the text
  static const std::int16_t CURSOR_W = 1;   // cursor width

  dc            dc_;          // drawing context
  tc            tc_;          // text context
  config_type   config_;      // configuration
  char          text_[VIC_WIDGET_EDITFIELD_LEN + 1U];
  std::size_t   len_;         // text length in bytes
  std::size_t   cur_;         // cursor position in bytes
  std::int16_t  offset_;      // scroll offset in pixel, the text is shifted left by it
  bool          cursor_;      // cursor visible


public:
  /**
   * ctor
   * \param head Reference to the head driver
   * \param config Configuration params
   */
  editfield(drv& head, const config_type& config)
    : base(head)
    , dc_(head)
    , tc_(dc_)
    , config_(config)
    , len_(0U)
    , cur_(0U)
    , offset_(0)
    , cursor_(true)
  {
    text_[0] = 0;
    if ((config_.max_len == 0U) || (config_.max_len > VIC_WIDGET_EDITFIELD_LEN)) {
      config_.max_len = static_cast<std::uint8_t>(VIC_WIDGET_EDITFIELD_LEN);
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
   * Set a new text and redraw, the cursor is placed at the end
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
    cur_        = len_;
    offset_     = 0;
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
      cur_     = 0U;
      text_[0] = 0;
      offset_  = 0;
      repaint(area());
    }
  }


  /**
   * Insert a printable char at the cursor, the cursor moves behind it
   * \param code Char in 16 bit UNICODE format
   * \return True if the text changed, false for a control code or if the text is full
   */
  bool insert(std::uint16_t code)
  {
    if ((code < 0x20U) || (code == 0x7FU)) {
      return false;
    }
    std::uint8_t ch[3];
    const std::size_t n = util::utf8_encode(code, ch);
    if (len_ + n > config_.max_len) {
      return false;
    }
    const std::int16_t x0 = x_of(cur_);
    const std::int16_t x1 = x_of(len_);
    for (std::size_t i = len_ + 1U; i-- > cur_; ) {
      text_[i + n] = text_[i];     // incl. the terminating zero
    }
    for (std::size_t i = 0U; i < n; ++i) {
      text_[cur_++] = static_cast<char>(ch[i]);
    }
    len_ += n;
    changed(x0, x_of(len_) > x1 ? x_of(len_) : x1);
    return true;
  }


  /**
   * Delete the char before the cursor (backspace)
   * \return True if a char was deleted, false if the cursor is at the start
   */
  bool erase()
  {
    if (cur_ == 0U) {
      return false;
    }
    const std::int16_t x1 = x_of(len_);
    const std::size_t  p  = prev(cur_);
    const std::size_t  n  = cur_ - p;
    for (std::size_t i = p; i + n <= len_; ++i) {
      text_[i] = text_[i + n];     // incl. the terminating zero
    }
    len_ -= n;
    cur_  = p;
    changed(x_of(cur_), x1);
    return true;
  }


  /**
   * Set the cursor position
   * \param pos Position in chars, 0 is before the first char, a position after the end is the end
   */
  void set_cursor(std::size_t pos)
  {
    std::size_t p = 0U;
    for (; (pos > 0U) && (p < len_); --pos) {
      p = next(p);
    }
    if (p != cur_) {
      const std::int16_t x0 = x_of(cur_);
      cur_ = p;
      if (scroll()) {
        repaint(area());
      }
      else {
        const std::int16_t x1 = x_of(cur_);
        repaint({ x0, 0, static_cast<std::int16_t>(x0 + CURSOR_W), 0 });
        repaint({ x1, 0, static_cast<std::int16_t>(x1 + CURSOR_W), 0 });
      }
    }
  }


  /**
   * Returns the cursor position
   * \return Position in chars, 0 is before the first char
   */
  std::size_t get_cursor() const
  {
    std::size_t pos = 0U;
    for (std::size_t p = 0U; p < cur_; p = next(p)) {
      ++pos;
    }
    return pos;
  }


  /**
   * Returns the cursor position closest to a point, e.g. to place the cursor with a tap
   * \param vertex Point, only x is used
   * \return Position in chars
   */
  std::size_t cursor_at(vertex_type vertex)
  {
    std::size_t best = 0U;
    std::int32_t dist = 0x7FFFFFFF;
    std::size_t pos = 0U;
    for (std::size_t p = 0U; ; p = next(p), ++pos) {
      const std::int32_t d = static_cast<std::int32_t>(x_of(p)) - vertex.x;
      if ((d < 0 ? -d : d) < dist) {
        dist = d < 0 ? -d : d;
        best = pos;
      }
      if (p >= len_) {
        break;
      }
    }
    return best;
  }


  /**
   * Show or hide the cursor, e.g. for the active field or to let it blink
   * \param visible True to show the cursor
   */
  void show_cursor(bool visible)
  {
    if (visible != cursor_) {
      cursor_ = visible;
      const std::int16_t x = x_of(cur_);
      repaint({ x, 0, static_cast<std::int16_t>(x + CURSOR_W), 0 });
    }
  }


  /**
   * Returns the cursor visibility
   * \return True if the cursor is shown
   */
  inline bool is_cursor_shown() const
  {
    return cursor_;
  }


  /**
   * Give the widget its place, e.g. the box of a layout part (layout.h). Nothing is drawn, init() draws it there.
   * The text is scrolled anew, so the cursor is visible in the new rect
   * \param rect The new rect of the widget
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
    offset_ = 0;
    scroll();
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


  // radius of a mask dot: a sixth of the font height, the dot is about a third of it
  inline std::int16_t dot_radius() const
  {
    return static_cast<std::int16_t>(config_.font->info().ysize / 6U);
  }


  // width of a mask dot cell: the dot and a gap
  inline std::int16_t dot_pitch() const
  {
    return static_cast<std::int16_t>(3 * dot_radius() + 2);
  }


  // x position of the char at byte pos, every char is placed at the width of the shown text before it
  std::int16_t x_of(std::size_t pos)
  {
    if (!config_.font) {
      return area().left;
    }
    if (config_.mask == MASK_DOT) {
      std::int16_t n = 0;
      for (std::size_t p = 0U; p < pos; p = next(p)) {
        ++n;
      }
      return static_cast<std::int16_t>(area().left - offset_ + n * dot_pitch());
    }
    std::uint8_t buf[3U * VIC_WIDGET_EDITFIELD_LEN + 1U];
    shown(0U, pos, buf);
    tc_.set_font(*config_.font);
    rect_type ext;
    tc_.get_extend(ext, buf);
    return static_cast<std::int16_t>(area().left - offset_ + ext.width());
  }


  // scroll the text, so the cursor is inside the area and no space is left after the end of a long text,
  // returns true if the offset changed
  bool scroll()
  {
    const std::int16_t old = offset_;
    const std::int16_t w   = area().width();
    offset_ = 0;
    const std::int16_t c = static_cast<std::int16_t>(x_of(cur_) - area().left);                // cursor, unscrolled
    const std::int16_t e = static_cast<std::int16_t>(x_of(len_) + CURSOR_W - area().left);     // end, unscrolled
    std::int16_t o = old;
    if (o > e - w) { o = static_cast<std::int16_t>(e - w); }                // no space after the end
    if (o > c)     { o = c; }                                               // the cursor is left of the area
    if (o < c + CURSOR_W - w) { o = static_cast<std::int16_t>(c + CURSOR_W - w); }   // right of the area
    offset_ = o > 0 ? o : 0;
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
    repaint({ static_cast<std::int16_t>(x0 - m), 0, static_cast<std::int16_t>(x1 + CURSOR_W + m), 0 });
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
    if (!visible() || (c.left >= c.right) || (c.top >= c.bottom) || !config_.font) {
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
    std::int16_t x  = x_of(0U);
    std::int16_t xc = x;
    for (std::size_t p = 0U, n; p < len_; p = n) {
      n = next(p);
      const std::int16_t xn = x_of(n);
      if ((xn + h > c.left) && (x - h < c.right)) {
        if (config_.mask == MASK_DOT) {
          dc_.set_color(config_.color_text);
          dc_.disc({ static_cast<std::int16_t>(x + dot_pitch() / 2), static_cast<std::int16_t>(y + h / 2) }, static_cast<std::uint16_t>(dot_radius()));
        }
        else {
          std::uint8_t buf[4];
          shown(p, n, buf);
          tc_.out({ x, y }, buf);
        }
      }
      if (n == cur_) {
        xc = xn;
      }
      x = xn;
    }
    if (cursor_) {
      dc_.set_color(config_.color_cursor);
      dc_.box({ xc, y, static_cast<std::int16_t>(xc + CURSOR_W), static_cast<std::int16_t>(y + h) });
    }
    dc_.shader_remove(&clip);
    dc_.present_lock(false);
  }
};


} // namespace widget
} // namespace vic

#endif  // _VIC_WIDGET_EDITFIELD_H_
