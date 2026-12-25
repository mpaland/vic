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
// \brief Roller widget, a vertical value wheel with the selection in the center slot
//
// Usage:
// static const char* const _months[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
// vic::widget::roller::config_type _cfg = { { 0, 0, 40, 64 }, &_font, 0U, 5U, true, true,
//                                           vic::color::white, vic::color::black, vic::color::black, vic::color::white, vic::color::none };
// vic::widget::roller rol(_head, _cfg);
// rol.init();
// rol.set_options(_months, 12U);              // or set_range(0, 59, 1, 0U, 2U) for the minutes "00" to "59"
// rol.set_event_handler(on_roller, nullptr);  // on_roller() reads rol.get_selected() or rol.get_value()
//
// Behavior:
// - an odd number of slots, the center slot shows the selected option in the sel colors, the slots above and
//   below show the previous and the next options, optionally faded toward the background by their distance
// - the roller holds no option data: it asks a source for every slot it draws, a const array (set_options()),
//   a numeric range (set_range(), with decimals and leading zeros) or the application (set_source())
// - wrap: the wheel is infinite, the last option is followed by the first, else the slots beyond the ends are empty
// - touch: dragging (event_down at every move) moves the selection one option per line_height of the finger
//   travel, dragging up selects the next options, event_tap on an outer slot selects its option
// - focus (see base::focus()): a frame in color_text, NEXT / PREV select the next / previous option (NEXT wraps
//   from the last to the first, so NEXT alone reaches every option, PREV stops at the first unless wrap is set),
//   ENTER accepts the option and passes the focus on
// - the event handler is called after every event, set_selected(), set_value() and refresh() draw only the
//   slots whose text changed
// - place() gives the widget a new rect, the number of slots follows its height. show(false) hides it
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_WIDGET_ROLLER_H_
#define _VIC_WIDGET_ROLLER_H_

#include "widget.h"
#include "label.h"    // label::format()


// maximum number of slots whose content is cached for the delta drawing, slots beyond are always redrawn
#ifndef VIC_WIDGET_ROLLER_SLOTS
#define VIC_WIDGET_ROLLER_SLOTS  9U
#endif

// size of the text buffer given to the option source, incl. the terminating zero, at least 24
#ifndef VIC_WIDGET_ROLLER_TEXT
#define VIC_WIDGET_ROLLER_TEXT  24U
#endif


namespace vic {
namespace widget {


class roller : public base
{
public:
  /**
   * Source of the options
   * \param index Option index
   * \param buf Buffer of VIC_WIDGET_ROLLER_TEXT chars for a formatted text
   * \param arg The argument given in set_source()
   * \return UTF-8 text of the option (buf or any other text), nullptr for none
   */
  typedef const char* (*option_cb_type)(std::uint16_t index, char* buf, void* arg);

  // configuration
  typedef struct tag_config_type {
    rect_type               rect;           // widget rect
    const font::font_type*  font;           // font, must stay valid
    std::uint8_t            line_height;    // slot height, 0 for the font height + 4
    std::uint8_t            visible;        // number of slots, odd, 0 for as many as fit into the rect
    bool                    wrap;           // infinite wheel: the last option is followed by the first
    bool                    fade;           // outer slots in color_text faded toward color_bg by their distance
    color::value_type       color_text;     // text and focus frame color
    color::value_type       color_bg;       // background color
    color::value_type       color_sel_text; // text color of the center slot
    color::value_type       color_sel_bg;   // background color of the center slot
    color::value_type       color_border;   // border color, color::none for no border
  } config_type;

private:
  dc                  dc_;          // drawing context
  tc                  tc_;          // text context
  config_type         config_;      // configuration
  option_cb_type      option_cb_;   // option source
  void*               option_arg_;  // option source argument
  const char* const*  options_;     // options of set_options()
  std::uint16_t       count_;       // number of options
  std::uint16_t       sel_;         // selected option
  std::uint8_t        slots_;       // number of slots, odd
  bool                down_;        // touch down
  std::int16_t        down_y_;      // y of the touch down
  std::uint16_t       down_sel_;    // selected option at the touch down
  std::int16_t        range_lower_; // set_range(): value of option 0
  std::int16_t        range_step_;  // set_range(): step per option
  std::uint8_t        decimals_;    // set_range(): decimal places
  std::uint8_t        digits_;      // set_range(): minimum number of integer digits
  char                buf_[VIC_WIDGET_ROLLER_TEXT];       // text buffer of the source
  std::uint16_t       cache_[VIC_WIDGET_ROLLER_SLOTS];    // checksum of the drawn slots


public:
  /**
   * ctor
   * \param head Reference to the head driver
   * \param config Configuration params
   */
  roller(drv& head, const config_type& config)
    : base(head)
    , dc_(head)
    , tc_(dc_)
    , config_(config)
    , option_cb_(nullptr)
    , option_arg_(nullptr)
    , options_(nullptr)
    , count_(0U)
    , sel_(0U)
    , slots_(1U)
    , down_(false)
    , down_y_(0)
    , down_sel_(0U)
    , range_lower_(0)
    , range_step_(1)
    , decimals_(0U)
    , digits_(0U)
  {
    if (config_.line_height == 0U) {
      config_.line_height = static_cast<std::uint8_t>(!!config_.font ? config_.font->info().ysize + 4U : 12U);
    }
    fit_slots();
  }


  /**
   * Init: draw the widget
   */
  virtual void init() final
  {
    redraw();
  }


  /**
   * Set the source of the options and redraw, the first option is selected
   * \param count Number of options
   * \param option_cb Callback which returns the text of an option, called for every slot which is drawn
   * \param arg Argument of the callback
   */
  void set_source(std::uint16_t count, option_cb_type option_cb, void* arg = nullptr)
  {
    count_      = count;
    option_cb_  = option_cb;
    option_arg_ = arg;
    sel_        = 0U;
    down_       = false;
    redraw();
  }


  /**
   * Set the options from an array of texts and redraw, the first option is selected
   * \param options Array of UTF-8 texts, not copied, must stay valid
   * \param count Number of options
   */
  void set_options(const char* const* options, std::uint16_t count)
  {
    options_     = options;
    range_lower_ = 0;
    range_step_  = 1;
    set_source(count, options_cb, this);
  }


  /**
   * Set a numeric range as options and redraw, the first option (lower) is selected
   * \param lower Value of the first option
   * \param upper Upper end, the last option is the last step which is not above it
   * \param step Step per option, > 0
   * \param decimals Decimal places of the shown value, e.g. 275 with decimals 1 is "27.5"
   * \param digits Minimum number of integer digits, filled with leading zeros, e.g. 2 for the minutes "07"
   */
  void set_range(std::int16_t lower, std::int16_t upper, std::int16_t step, std::uint8_t decimals = 0U, std::uint8_t digits = 0U)
  {
    range_lower_ = lower;
    range_step_  = step > 0 ? step : static_cast<std::int16_t>(1);
    decimals_    = decimals > 9U ? static_cast<std::uint8_t>(9U) : decimals;
    digits_      = digits > 9U ? static_cast<std::uint8_t>(9U) : digits;
    const std::int32_t n = upper >= lower ? (static_cast<std::int32_t>(upper) - lower) / range_step_ + 1 : 0;
    set_source(static_cast<std::uint16_t>(n > 0xFFFF ? 0xFFFF : n), range_cb, this);
  }


  /**
   * Returns the number of options
   */
  inline std::uint16_t get_count() const
  {
    return count_;
  }


  /**
   * Select an option, only the slots whose text changes are drawn
   * \param index Option index, clamped to the options
   */
  void set_selected(std::uint16_t index)
  {
    if (count_ == 0U) {
      return;
    }
    if (index >= count_) {
      index = static_cast<std::uint16_t>(count_ - 1U);
    }
    if (index != sel_) {
      sel_ = index;
      draw_slots(false);
    }
  }


  /**
   * Returns the selected option
   */
  inline std::uint16_t get_selected() const
  {
    return sel_;
  }


  /**
   * Select the option of a value of set_range(), the value is rounded to the nearest step and clamped
   * \param value Value
   */
  void set_value(std::int16_t value)
  {
    const std::int32_t d = static_cast<std::int32_t>(value) - range_lower_;
    const std::int32_t i = d <= 0 ? 0 : (d + range_step_ / 2) / range_step_;
    set_selected(static_cast<std::uint16_t>(i > 0xFFFF ? 0xFFFF : i));   // clamped by set_selected()
  }


  /**
   * Returns the value of the selected option of set_range(), the index for the other sources
   */
  inline std::int16_t get_value() const
  {
    return static_cast<std::int16_t>(range_lower_ + static_cast<std::int32_t>(sel_) * range_step_);
  }


  /**
   * Ask the source for the options again and draw only the slots which changed
   */
  inline void refresh()
  {
    draw_slots(false);
  }


  /**
   * Give the widget its place, e.g. the box of a layout part (layout.h). Nothing is drawn, init() draws it there.
   * The number of slots follows the height of the place, the slot height stays
   * \param rect The new place of the widget
   */
  void place(const rect_type& rect)
  {
    config_.rect = rect;
    down_        = false;
    fit_slots();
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
    // the space above and below the slots
    const rect_type a = area();
    const rect_type s = slots_rect();
    dc_.set_color(config_.color_bg);
    if (s.top > a.top) {
      dc_.box({ a.left, a.top, a.right, s.top });
    }
    if (s.bottom < a.bottom) {
      dc_.box({ a.left, s.bottom, a.right, a.bottom });
    }
    draw_slots(true);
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
    if (count_ == 0U) {
      return;
    }
    if (ev == event_down) {
      if (!down_) {
        down_     = true;
        down_y_   = vertex.y;
        down_sel_ = sel_;
        return;
      }
      // dragging: one option per line height, up selects the next options
      const std::int32_t d = (static_cast<std::int32_t>(down_y_) - vertex.y) / config_.line_height;
      std::int32_t i = static_cast<std::int32_t>(down_sel_) + d;
      if (config_.wrap) {
        i %= count_;
        i = i < 0 ? i + count_ : i;
      }
      else {
        i = i < 0 ? 0 : (i >= count_ ? count_ - 1 : i);
      }
      set_selected(static_cast<std::uint16_t>(i));
      return;
    }
    if (ev == event_tap) {
      // a tap on an outer slot selects its option
      const rect_type s = slots_rect();
      if (s.contain(vertex)) {
        const std::int32_t k = (vertex.y - s.top) / config_.line_height - slots_ / 2;
        const std::int32_t i = option(k);
        if ((k != 0) && (i >= 0)) {
          set_selected(static_cast<std::uint16_t>(i));
        }
      }
    }
  }


  virtual bool on_focus(event_type ev) final
  {
    if (!has_focus()) {
      return count_ > 0U;                                 // take the focus
    }
    if ((ev == event_tap) || (ev == event_long_tap)) {
      return false;                                       // ENTER: option accepted, the focus moves on
    }
    if (count_ == 0U) {
      return true;
    }
    if (ev == event_next) {
      set_selected(sel_ + 1U >= count_ ? static_cast<std::uint16_t>(0U) : static_cast<std::uint16_t>(sel_ + 1U));
    }
    else if (ev == event_prev) {
      set_selected(sel_ > 0U ? static_cast<std::uint16_t>(sel_ - 1U) : (config_.wrap ? static_cast<std::uint16_t>(count_ - 1U) : sel_));
    }
    return true;
  }


private:

  // source of set_options()
  static const char* options_cb(std::uint16_t index, char* buf, void* arg)
  {
    (void)buf;
    return static_cast<roller*>(arg)->options_[index];
  }


  // source of set_range(): the value with decimals and leading zeros
  static const char* range_cb(std::uint16_t index, char* buf, void* arg)
  {
    const roller& r = *static_cast<roller*>(arg);
    const std::int32_t value = r.range_lower_ + static_cast<std::int32_t>(index) * r.range_step_;
    char tmp[14];
    const std::size_t len = label::format(tmp, value, r.decimals_);
    std::size_t s = (tmp[0] == '-') ? 1U : 0U;          // sign
    std::size_t i = s;
    while ((i < len) && (tmp[i] != '.')) {
      ++i;                                                // integer digits
    }
    std::size_t n = 0U;
    for (std::size_t k = 0U; k < s; ++k) {
      buf[n++] = tmp[k];
    }
    for (std::size_t z = i - s; z < r.digits_; ++z) {
      buf[n++] = '0';
    }
    for (; s < len; ++s) {
      buf[n++] = tmp[s];
    }
    buf[n] = 0;
    return buf;
  }


  // as many slots as fit into the area, odd, at least one
  void fit_slots()
  {
    const std::int16_t h   = area().height();
    std::int16_t       fit = static_cast<std::int16_t>(h > 0 ? h / config_.line_height : 0);
    if ((config_.visible != 0U) && (config_.visible < fit)) {
      fit = config_.visible;
    }
    if ((fit & 1) == 0) {
      --fit;
    }
    slots_ = static_cast<std::uint8_t>(fit < 1 ? 1 : (fit > 255 ? 255 : fit));
  }


  // the slots area: inside the border and the focus frame
  inline rect_type area() const
  {
    const std::int16_t b = static_cast<std::int16_t>(config_.color_border != color::none ? 2 : 1);
    return { static_cast<std::int16_t>(config_.rect.left + b), static_cast<std::int16_t>(config_.rect.top + b),
             static_cast<std::int16_t>(config_.rect.right - b), static_cast<std::int16_t>(config_.rect.bottom - b) };
  }


  // the slots, vertically centered in the area
  inline rect_type slots_rect() const
  {
    const rect_type    a = area();
    const std::int16_t h = static_cast<std::int16_t>(slots_ * config_.line_height);
    const std::int16_t t = static_cast<std::int16_t>(a.top + (a.height() - h) / 2);
    return { a.left, t, a.right, static_cast<std::int16_t>(t + h) };
  }


  // option of the slot k (-slots / 2 .. slots / 2, 0 is the center), -1 for none
  std::int32_t option(std::int32_t k) const
  {
    if (count_ == 0U) {
      return -1;
    }
    std::int32_t i = static_cast<std::int32_t>(sel_) + k;
    if (config_.wrap) {
      i %= count_;
      return i < 0 ? i + count_ : i;
    }
    return (i < 0) || (i >= count_) ? -1 : i;
  }


  // text of the slot k, nullptr for none
  const char* slot_text(std::int32_t k)
  {
    const std::int32_t i = option(k);
    return (i >= 0) && !!option_cb_ ? option_cb_(static_cast<std::uint16_t>(i), buf_, option_arg_) : nullptr;
  }


  // checksum of a text
  static std::uint16_t checksum(const char* text)
  {
    std::uint32_t h = 2166136261U;
    for (const char* p = text; !!p && (*p != 0); ++p) {
      h = (h ^ static_cast<std::uint8_t>(*p)) * 16777619U;
    }
    return static_cast<std::uint16_t>(h ^ (h >> 16U));
  }


  // draw the slots, all (force) or only the ones whose text changed
  void draw_slots(bool force)
  {
    if (!visible()) {
      return;
    }
    const std::int32_t half = slots_ / 2;
    dc_.present_lock();
    for (std::int32_t k = -half; k <= half; ++k) {
      draw_slot(k, force);
    }
    dc_.present_lock(false);
  }


  // draw the slot k with the text of its option
  void draw_slot(std::int32_t k, bool force)
  {
    const char* const   text = slot_text(k);
    const std::uint16_t sum  = checksum(text);
    const std::size_t   n    = static_cast<std::size_t>(k + slots_ / 2);
    if (n < VIC_WIDGET_ROLLER_SLOTS) {
      if (!force && (cache_[n] == sum)) {
        return;
      }
      cache_[n] = sum;
    }

    const rect_type    s  = slots_rect();
    const std::int16_t lh = static_cast<std::int16_t>(config_.line_height);
    const rect_type    r  = { s.left, static_cast<std::int16_t>(s.top + static_cast<std::int16_t>(n) * lh), s.right,
                              static_cast<std::int16_t>(s.top + static_cast<std::int16_t>(n + 1U) * lh) };
    const std::int32_t d  = k < 0 ? -k : k;   // distance to the center
    color::value_type  fg = d == 0 ? config_.color_sel_text : config_.color_text;
    if ((d > 0) && config_.fade) {
      fg = color::mix(config_.color_text, config_.color_bg, static_cast<std::uint8_t>(255 - d * 160 / (slots_ / 2 + 1)));
    }

    // a slot which is higher than the area is cut at its edges
    const rect_type a = area();
    const rect_type c = { r.left, r.top > a.top ? r.top : a.top, r.right, r.bottom < a.bottom ? r.bottom : a.bottom };
    if ((c.right <= c.left) || (c.bottom <= c.top)) {
      return;
    }
    shader::clipping clip(c);
    dc_.present_lock();
    dc_.shader_register(&clip);
    dc_.set_color(d == 0 ? config_.color_sel_bg : config_.color_bg);
    dc_.box(r);
    if (!!text && !!config_.font) {
      tc_.set_font(*config_.font);
      rect_type ext;
      tc_.get_extend(ext, reinterpret_cast<const std::uint8_t*>(text));
      const std::int16_t fh = static_cast<std::int16_t>(config_.font->info().ysize);
      tc_.set_color(fg);
      tc_.out({ static_cast<std::int16_t>(r.left + (r.width() - ext.width()) / 2), static_cast<std::int16_t>(r.top + (lh - fh) / 2) },
              reinterpret_cast<const std::uint8_t*>(text));
    }
    dc_.shader_remove(&clip);
    dc_.present_lock(false);
  }
};


} // namespace widget
} // namespace vic

#endif  // _VIC_WIDGET_ROLLER_H_
