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
// \brief List widget, a scrollable list of rows with a selection, marks, values and a scrollbar
//
// Usage:
// static const vic::widget::list::row_type _rows[] = { { "Red", nullptr, 0U }, { "Green", nullptr, 0U }, { "Blue", nullptr, 0U } };
// vic::widget::list::config_type _cfg = { { 0, 0, 128, 64 }, &_font, 0U, 3U,
//                                         vic::color::white, vic::color::black, vic::color::black, vic::color::white, vic::color::none };
// vic::widget::list lst(_head, _cfg);
// lst.init();
// lst.set_rows(_rows, 3U);
// lst.set_event_handler(on_list, nullptr);    // on_list() reads lst.get_selected() on event_tap
//
// Behavior:
// - the list displays rows, it holds no row data: it asks a source callback for every row it draws, so the
//   rows can come from a const array (set_rows()), a menu or the application data (set_source())
// - a row is a text, an optional right aligned value and an optional right aligned check / radio mark, the
//   marks are drawn with primitives, so all texts start at the left
// - the selected row is drawn in the sel colors, in edit mode (set_edit()) the row is drawn normal with its
//   value cell in the sel colors, NEXT / PREV and taps don't move the selection then, they are only reported
// - the rows scroll to keep the selection visible, the scrollbar (if any) shows the position
// - touch: event_down selects the row under the finger, dragging over the top / bottom row scrolls,
//   event_tap / event_long_tap select the row and are reported to the event handler
// - focus (see base::focus()): a frame in color_text, NEXT / PREV move the selection, past the last / first
//   row the focus passes on (a list which is the only focusable widget wraps around), ENTER is reported to
//   the event handler and the focus stays
// - set_selected() draws only the old and the new row (all rows when it scrolls), refresh() asks the source
//   again and draws only the rows which changed
// - place() gives the widget a new rect, the rows scroll to keep the selection visible in it. Row height and
//   scrollbar width stay, a rect which is lower than a row shows no row
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_WIDGET_LIST_H_
#define _VIC_WIDGET_LIST_H_

#include "widget.h"


// maximum number of visible rows whose content is cached for refresh(), rows beyond are always redrawn
#ifndef VIC_WIDGET_LIST_ROWS
#define VIC_WIDGET_LIST_ROWS  16U
#endif


namespace vic {
namespace widget {


class list : public base
{
public:
  // row marks
  enum : std::uint8_t {
    MARK_NONE      = 0U,    // no mark
    MARK_CHECK_OFF = 1U,    // empty check box
    MARK_CHECK_ON  = 2U,    // checked box
    MARK_RADIO_OFF = 3U,    // empty radio circle
    MARK_RADIO_ON  = 4U     // selected radio circle
  };

  // no row
  enum : std::uint16_t {
    NONE = 0xFFFFU
  };

  // a row
  typedef struct tag_row_type {
    const char*   text;     // UTF-8 text, nullptr for none
    const char*   value;    // UTF-8 value, right aligned, nullptr for none
    std::uint8_t  mark;     // MARK_ constant
  } row_type;

  // source of the rows: fills row with the row at index
  typedef void (*row_cb_type)(std::uint16_t index, row_type& row, void* arg);

  // configuration
  typedef struct tag_config_type {
    rect_type               rect;           // widget rect
    const font::font_type*  font;           // font, must stay valid
    std::uint8_t            line_height;    // row height, 0 for the font height + 2
    std::uint8_t            scrollbar;      // scrollbar width, 0 for none
    color::value_type       color_text;     // text, mark, scrollbar and focus frame color
    color::value_type       color_bg;       // background color
    color::value_type       color_sel_text; // text color of the selected row
    color::value_type       color_sel_bg;   // background color of the selected row
    color::value_type       color_border;   // border color, color::none for no border
  } config_type;

private:
  dc                dc_;          // drawing context
  tc                tc_;          // text context
  config_type       config_;      // configuration
  row_cb_type       row_cb_;      // row source
  void*             row_arg_;     // row source argument
  const row_type*   rows_;        // rows of set_rows()
  std::uint16_t     count_;       // number of rows
  std::uint16_t     sel_;         // selected row
  std::uint16_t     first_;       // first visible row
  bool              edit_;        // edit mode
  bool              down_;        // touch down
  std::uint16_t     cache_[VIC_WIDGET_LIST_ROWS];   // checksum of the drawn visible rows


public:
  /**
   * ctor
   * \param head Reference to the head driver
   * \param config Configuration params
   */
  list(drv& head, const config_type& config)
    : base(head)
    , dc_(head)
    , tc_(dc_)
    , config_(config)
    , row_cb_(nullptr)
    , row_arg_(nullptr)
    , rows_(nullptr)
    , count_(0U)
    , sel_(0U)
    , first_(0U)
    , edit_(false)
    , down_(false)
  {
    if (config_.line_height == 0U) {
      config_.line_height = static_cast<std::uint8_t>(!!config_.font ? config_.font->info().ysize + 2U : 10U);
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
   * Set the source of the rows and redraw, the first row is selected
   * \param count Number of rows
   * \param row_cb Callback which fills a row, called for every row which is drawn
   * \param arg Argument of the callback
   */
  void set_source(std::uint16_t count, row_cb_type row_cb, void* arg = nullptr)
  {
    count_   = count;
    row_cb_  = row_cb;
    row_arg_ = arg;
    sel_     = 0U;
    first_   = 0U;
    edit_    = false;
    redraw();
  }


  /**
   * Set the rows from an array and redraw, the first row is selected
   * \param rows Array of rows, not copied, must stay valid
   * \param count Number of rows
   */
  void set_rows(const row_type* rows, std::uint16_t count)
  {
    rows_ = rows;
    set_source(count, rows_cb, this);
  }


  /**
   * Returns the number of rows
   */
  inline std::uint16_t get_count() const
  {
    return count_;
  }


  /**
   * Select a row, the rows scroll to keep it visible, only the old and the new row are drawn if no scrolling is needed
   * \param index Row index, clamped to the rows
   */
  void set_selected(std::uint16_t index)
  {
    if (count_ == 0U) {
      return;
    }
    if (index >= count_) {
      index = static_cast<std::uint16_t>(count_ - 1U);
    }
    if (index == sel_) {
      return;
    }
    const std::uint16_t old = sel_;
    sel_ = index;
    const bool scrolled = scroll();
    if (!visible()) {
      return;
    }
    dc_.present_lock();
    if (scrolled) {
      draw_rows();
    }
    else {
      draw_row(old);
      draw_row(sel_);
    }
    dc_.present_lock(false);
  }


  /**
   * Returns the selected row
   */
  inline std::uint16_t get_selected() const
  {
    return sel_;
  }


  /**
   * Returns the first visible row
   */
  inline std::uint16_t get_first() const
  {
    return first_;
  }


  /**
   * Returns the row at a point
   * \param vertex Point
   * \return Row index, NONE if there is no row
   */
  std::uint16_t row_at(vertex_type vertex) const
  {
    const rect_type a = rows_rect();
    if (!a.contain(vertex)) {
      return NONE;
    }
    const std::uint32_t i = first_ + static_cast<std::uint32_t>(vertex.y - a.top) / config_.line_height;
    return i < count_ ? static_cast<std::uint16_t>(i) : static_cast<std::uint16_t>(NONE);
  }


  /**
   * Edit mode: the selected row is drawn normal with its value cell in the sel colors, the selection holds,
   * NEXT / PREV and taps are only reported to the event handler (e.g. to change the value)
   * \param edit True for edit mode
   */
  void set_edit(bool edit)
  {
    if (edit != edit_) {
      edit_ = edit;
      draw_row(sel_);
    }
  }


  /**
   * Returns true in edit mode
   */
  inline bool is_edit() const
  {
    return edit_;
  }


  /**
   * Ask the source for the visible rows again and draw only the rows which changed
   */
  void refresh()
  {
    if (!visible()) {
      return;
    }
    dc_.present_lock();
    for (std::uint16_t i = first_; (i < count_) && (i < first_ + visible_rows()); ++i) {
      if ((static_cast<std::uint32_t>(i - first_) >= VIC_WIDGET_LIST_ROWS) || (cache_[i - first_] != checksum(i))) {
        draw_row(i);
      }
    }
    dc_.present_lock(false);
  }


  /**
   * Give the widget its place, e.g. the box of a layout part (layout.h). Nothing is drawn, init() draws it there.
   * The rows scroll to keep the selection visible in the new rect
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
    rect_type r = config_.rect;
    if (config_.color_border != color::none) {
      dc_.set_color(config_.color_border);
      dc_.rectangle(r);
      r.left++; r.top++; r.right--; r.bottom--;
    }
    dc_.set_color(has_focus() ? config_.color_text : config_.color_bg);   // focus frame
    dc_.rectangle(r);
    scroll();
    draw_rows();
    dc_.present_lock(false);
  }


protected:

  virtual bool is_inside(vertex_type vertex) const final
  {
    return config_.rect.contain(vertex);
  }


  virtual void on_event(vertex_type vertex, event_type ev) final
  {
    if (ev == event_up) {
      down_ = false;
      return;
    }
    if (edit_) {
      return;     // the selection holds, the handler gets the event
    }
    const rect_type a = rows_rect();
    const std::uint16_t i = row_at(vertex);
    if ((ev == event_down) && down_ && (count_ > 0U) && (visible_rows() > 0U)) {
      // dragging over the top / bottom row scrolls
      const std::int16_t lh = static_cast<std::int16_t>(config_.line_height);
      if ((vertex.y < a.top + lh) && (first_ > 0U)) {
        set_selected(static_cast<std::uint16_t>(first_ - 1U));
        return;
      }
      if ((vertex.y >= a.top + static_cast<std::int16_t>(visible_rows() - 1U) * lh) && (first_ + visible_rows() < count_)) {
        set_selected(static_cast<std::uint16_t>(first_ + visible_rows()));
        return;
      }
    }
    if (ev == event_down) {
      down_ = true;
    }
    if (i != NONE) {
      set_selected(i);
    }
  }


  virtual bool on_focus(event_type ev) final
  {
    if (!has_focus()) {
      if (count_ == 0U) {
        return false;
      }
      // take the focus at the first row, coming backwards at the last row
      sel_ = (ev == event_prev) ? static_cast<std::uint16_t>(count_ - 1U) : 0U;
      return true;
    }
    if (edit_ || ((ev != event_next) && (ev != event_prev))) {
      return true;    // reported to the handler
    }
    if (ev == event_next) {
      if (sel_ + 1U >= count_) {
        return false;
      }
      set_selected(static_cast<std::uint16_t>(sel_ + 1U));
    }
    else {
      if (sel_ == 0U) {
        return false;
      }
      set_selected(static_cast<std::uint16_t>(sel_ - 1U));
    }
    return true;
  }


private:

  // source of set_rows()
  static void rows_cb(std::uint16_t index, row_type& row, void* arg)
  {
    row = static_cast<list*>(arg)->rows_[index];
  }


  // a row from the source
  inline void get_row(std::uint16_t index, row_type& row) const
  {
    row.text  = nullptr;
    row.value = nullptr;
    row.mark  = MARK_NONE;
    if (!!row_cb_) {
      row_cb_(index, row, row_arg_);
    }
  }


  // the rows area: inside the border and the focus frame, incl. the scrollbar
  inline rect_type area() const
  {
    const std::int16_t b = static_cast<std::int16_t>(config_.color_border != color::none ? 2 : 1);
    return { static_cast<std::int16_t>(config_.rect.left + b), static_cast<std::int16_t>(config_.rect.top + b),
             static_cast<std::int16_t>(config_.rect.right - b), static_cast<std::int16_t>(config_.rect.bottom - b) };
  }


  // the rows area without the scrollbar
  inline rect_type rows_rect() const
  {
    rect_type a = area();
    a.right = static_cast<std::int16_t>(a.right - config_.scrollbar);
    return a;
  }


  // number of rows which fit completely into the rows area
  inline std::uint16_t visible_rows() const
  {
    const std::int16_t h = area().height();
    return static_cast<std::uint16_t>(h > 0 ? h / config_.line_height : 0);
  }


  // scroll so the selection is visible, returns true if the first row changed
  bool scroll()
  {
    const std::uint16_t old = first_;
    const std::uint16_t v   = visible_rows() > 0U ? visible_rows() : 1U;
    if (sel_ < first_) {
      first_ = sel_;
    }
    if (sel_ >= first_ + v) {
      first_ = static_cast<std::uint16_t>(sel_ - v + 1U);
    }
    if ((count_ > v) && (first_ > count_ - v)) {
      first_ = static_cast<std::uint16_t>(count_ - v);
    }
    if (count_ <= v) {
      first_ = 0U;
    }
    return first_ != old;
  }


  // checksum of the drawn content of a row
  std::uint16_t checksum(std::uint16_t index) const
  {
    row_type row;
    get_row(index, row);
    std::uint32_t h = 2166136261U ^ row.mark ^ (index == sel_ ? (edit_ ? 0x200U : 0x100U) : 0U);
    const char* s[2] = { row.text, row.value };
    for (std::size_t k = 0U; k < 2U; ++k) {
      for (const char* p = s[k]; !!p && (*p != 0); ++p) {
        h = (h ^ static_cast<std::uint8_t>(*p)) * 16777619U;
      }
      h = (h ^ 0xFFU) * 16777619U;
    }
    return static_cast<std::uint16_t>(h ^ (h >> 16U));
  }


  // draw all visible rows, the empty space below them and the scrollbar
  void draw_rows()
  {
    const rect_type a  = rows_rect();
    const std::int16_t lh = static_cast<std::int16_t>(config_.line_height);
    dc_.present_lock();
    for (std::uint16_t i = first_; (i < count_) && (i < first_ + visible_rows()); ++i) {
      draw_row(i);
    }
    const std::int16_t y = static_cast<std::int16_t>(a.top + static_cast<std::int16_t>(count_ - first_ < visible_rows() ? count_ - first_ : visible_rows()) * lh);
    if (y < a.bottom) {
      dc_.set_color(config_.color_bg);
      dc_.box({ a.left, y, a.right, a.bottom });
    }
    draw_scrollbar();
    dc_.present_lock(false);
  }


  // draw the scrollbar: track in the background color, thumb in the text color
  void draw_scrollbar()
  {
    const rect_type a = area();
    if ((config_.scrollbar == 0U) || (a.width() < config_.scrollbar)) {
      return;     // no scrollbar, or no room for it
    }
    const rect_type t = { static_cast<std::int16_t>(a.right - config_.scrollbar), a.top, a.right, a.bottom };
    dc_.set_color(config_.color_bg);
    dc_.box(t);
    const std::uint16_t v = visible_rows();
    if ((count_ > v) && (v > 0U)) {
      const std::int32_t h  = t.height();
      std::int32_t th = h * v / count_;
      th = th < 3 ? 3 : th;
      th = th > h ? h : th;
      const std::int32_t y = t.top + (h - th) * first_ / (count_ - v);
      dc_.set_color(config_.color_text);
      dc_.box({ static_cast<std::int16_t>(t.left + 1), static_cast<std::int16_t>(y), t.right, static_cast<std::int16_t>(y + th) });
    }
  }


  // draw a row if it is visible
  void draw_row(std::uint16_t index)
  {
    if (!visible() || (index < first_) || (index >= first_ + visible_rows()) || (index >= count_) || !config_.font) {
      return;
    }
    const rect_type a  = rows_rect();
    const std::int16_t lh = static_cast<std::int16_t>(config_.line_height);
    const rect_type r  = { a.left, static_cast<std::int16_t>(a.top + static_cast<std::int16_t>(index - first_) * lh), a.right,
                           static_cast<std::int16_t>(a.top + static_cast<std::int16_t>(index - first_ + 1U) * lh) };
    row_type row;
    get_row(index, row);
    if (static_cast<std::uint32_t>(index - first_) < VIC_WIDGET_LIST_ROWS) {
      cache_[index - first_] = checksum(index);
    }
    const bool sel = (index == sel_) && !edit_;
    const bool val = (index == sel_) && edit_;
    const color::value_type fg = sel ? config_.color_sel_text : config_.color_text;

    shader::clipping clip(r);
    dc_.present_lock();
    dc_.shader_register(&clip);
    dc_.set_color(sel ? config_.color_sel_bg : config_.color_bg);
    dc_.box(r);
    tc_.set_font(*config_.font);
    const std::int16_t fh = static_cast<std::int16_t>(config_.font->info().ysize);
    const std::int16_t y  = static_cast<std::int16_t>(r.top + (lh - fh) / 2);
    const std::int16_t x = static_cast<std::int16_t>(r.left + 2);
    std::int16_t xr = static_cast<std::int16_t>(r.right - 2);     // right end of the value column

    // mark, right aligned
    if (row.mark != MARK_NONE) {
      std::int16_t m = static_cast<std::int16_t>((fh < lh - 2 ? fh : lh - 2) & ~1);    // even mark size
      m = m < 4 ? 4 : m;
      const rect_type b = { static_cast<std::int16_t>(xr - m), static_cast<std::int16_t>(r.top + (lh - m) / 2), xr,
                            static_cast<std::int16_t>(r.top + (lh - m) / 2 + m) };
      const std::int16_t in = static_cast<std::int16_t>(m >= 8 ? 2 : 1);
      dc_.set_color(fg);
      if ((row.mark == MARK_CHECK_OFF) || (row.mark == MARK_CHECK_ON)) {
        dc_.rectangle(b);
        if (row.mark == MARK_CHECK_ON) {
          dc_.box({ static_cast<std::int16_t>(b.left + in + 1), static_cast<std::int16_t>(b.top + in + 1),
                    static_cast<std::int16_t>(b.right - in - 1), static_cast<std::int16_t>(b.bottom - in - 1) });
        }
      }
      else {
        const vertex_type c = { static_cast<std::int16_t>(b.left + m / 2), static_cast<std::int16_t>(b.top + m / 2) };
        dc_.circle(c, static_cast<std::uint16_t>(m / 2));
        if (row.mark == MARK_RADIO_ON) {
          dc_.disc(c, static_cast<std::uint16_t>(m / 2 - in - 1 > 0 ? m / 2 - in - 1 : 1));
        }
      }
      xr = static_cast<std::int16_t>(b.left - 3);
    }

    // text
    if (!!row.text) {
      tc_.set_color(fg);
      tc_.out({ x, y }, reinterpret_cast<const std::uint8_t*>(row.text));
    }

    // value, right aligned (left of a mark), in the sel colors in edit mode
    if (!!row.value) {
      rect_type ext;
      tc_.get_extend(ext, reinterpret_cast<const std::uint8_t*>(row.value));
      const std::int16_t vx = static_cast<std::int16_t>(xr - ext.width());
      if (val) {
        dc_.set_color(config_.color_sel_bg);
        dc_.box({ static_cast<std::int16_t>(vx - 2), r.top, r.right, r.bottom });
      }
      tc_.set_color(val ? config_.color_sel_text : fg);
      tc_.out({ vx, y }, reinterpret_cast<const std::uint8_t*>(row.value));
    }
    dc_.shader_remove(&clip);
    dc_.present_lock(false);
  }
};


} // namespace widget
} // namespace vic

#endif  // _VIC_WIDGET_LIST_H_
