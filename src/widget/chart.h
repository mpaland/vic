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
// \brief Chart widget: line, area, bar and point series over the point index or as xy plot,
//        with grid, threshold lines, value and category labels, streaming by push()
//
// Usage:
// static const vic::widget::chart<>::series_type _series[] = {
//   { vic::widget::chart<>::LINE | vic::widget::chart<>::AREA, vic::color::cyan, 1U },
//   { vic::widget::chart<>::POINT, vic::color::yellow, 2U } };
// vic::widget::chart<>::config_type _cfg = { { 0, 0, 160, 80 }, vic::widget::chart<>::sweep, 0, 400, 0, 0,
//                                            _series, 2U, false, 3U, 3U, nullptr, 0U, &_font, 1U, nullptr, 0U,
//                                            vic::color::gray04, vic::color::white, vic::color::black, vic::color::none };
// vic::widget::chart<120U, 2U> temp(_head, _cfg);    // 120 points of 2 series
// temp.init();
// const std::int16_t sample[2] = { 231, 187 };
// temp.push(sample, 2U);                            // one sample of both series, push(231) for a single series
//
// Configuration:
// - Max_Points (template) is the number of points of every series, Max_Series the maximum number of series,
//   the chart holds the values (Max_Points * Max_Series int16), so every change draws only what changes
// - series is an array of series_count series, it must stay valid: style is a combination of LINE (pen width),
//   AREA (the series color mixed 25 % into color_bg, down to the baseline), BAR and POINT (disc of width radius,
//   0 is one pixel, so LINE | POINT of width 1 is a thin line with dots of 3 pixel); bars of several series stand
//   side by side in the slot of a point, stacked = true stacks them
// - the value NONE is not drawn and breaks the line, all values are NONE at the start
// - mode affects push() only:
//   shift: the new values enter at the right, all values move one point to the left (the plot is redrawn)
//   sweep: the values are written from left to right and wrap, the point after the newest one is cleared to NONE
//          as gap which shows the write position (only the changed points are drawn)
//   xy:    series 0 holds the x values (x_lower to x_upper) of the other series, the new point is appended and the
//          oldest one drops (only the changed segments are drawn), BAR and AREA are ignored
// - range_lower / range_upper is the y range, values outside are drawn at the border, bars and areas start at
//   the baseline, which is 0 clamped into the range (negative values go down)
// - the points are spread from the left to the right edge of the plot, with bars they are in the center of their slot
// - div_x / div_y grid lines divide the plot evenly, threshold lines are drawn over the grid
// - font: value labels at every horizontal grid line incl. top and bottom left of the plot (formatted with decimals,
//   270 with 1 decimal is "27.0"), x_labels (UTF-8, must stay valid) in a row below: one per point if x_label_count
//   is Max_Points, else spread evenly from the first to the last point; nullptr for no labels
// - color_bg clears the plot and the labels (color::none draws over the background, but then the chart can't erase
//   its old values), color_border frames the plot, color_grid / color_border color::none for none
// - drawing order: background, areas, grid, thresholds, bars, lines, points
// - place() gives the chart a new rect, plot and labels are laid out anew in it. Pen widths, point radii and the
//   font stay. A rect which has no room for the labels beside a plot shows the plot only
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_WIDGET_CHART_H_
#define _VIC_WIDGET_CHART_H_

#include "widget.h"
#include "label.h"    // label::format()


namespace vic {
namespace widget {


/**
 * Chart widget without the value storage, see chart<> below
 */
class chart_base : public base
{
public:
  // series styles, combinable
  enum : std::uint8_t {
    LINE  = 0x01U,    // line from point to point
    AREA  = 0x02U,    // area between the line and the baseline
    BAR   = 0x04U,    // bar from the baseline to the value
    POINT = 0x08U     // disc at the point
  };

  // no value: not drawn, breaks the line
  enum : std::int16_t {
    NONE = -32768
  };

  // push() mode
  typedef enum tag_mode_type {
    shift = 0,        // the new values enter at the right, the chart scrolls left
    sweep,            // the write position runs from left to right and wraps, a gap shows it
    xy                // series 0 holds the x values, the oldest point drops
  } mode_type;

  // series
  typedef struct tag_series_type {
    std::uint8_t            style;          // LINE | AREA | BAR | POINT
    color::value_type       color;          // series color
    std::uint8_t            width;          // line pen width, point radius (bars are sized by their slot)
  } series_type;

  // threshold line
  typedef struct tag_threshold_type {
    std::int16_t            value;          // y value of the horizontal line
    color::value_type       color;          // line color
  } threshold_type;

  // configuration
  typedef struct tag_config_type {
    rect_type               rect;           // widget rect incl. the labels
    mode_type               mode;           // push() mode
    std::int16_t            range_lower;    // y range lower limit
    std::int16_t            range_upper;    // y range upper limit
    std::int16_t            x_lower;        // x range lower limit, xy mode only
    std::int16_t            x_upper;        // x range upper limit, xy mode only
    const series_type*      series;         // series, must stay valid
    std::uint8_t            series_count;   // number of series, xy: incl. the x series 0
    bool                    stacked;        // true: the bars are stacked, false: side by side
    std::uint8_t            div_x;          // vertical grid lines, 0 for none
    std::uint8_t            div_y;          // horizontal grid lines, 0 for none
    const threshold_type*   thresholds;     // threshold lines, nullptr for none, must stay valid
    std::uint8_t            threshold_count;// number of threshold lines
    const font::font_type*  font;           // label font, nullptr for no labels, must stay valid
    std::uint8_t            decimals;       // decimals of the value labels
    const char* const*      x_labels;       // x labels, nullptr for none, must stay valid
    std::uint8_t            x_label_count;  // number of x labels
    color::value_type       color_grid;     // grid color, color::none for no grid
    color::value_type       color_text;     // label color
    color::value_type       color_bg;       // plot and label background color
    color::value_type       color_border;   // plot frame color, color::none for no frame
  } config_type;

private:
  // drawing context, which offers the round joint of polyline() for the lines that are drawn segment by segment
  class pen_dc : public dc
  {
  public:
    pen_dc(drv& head) : dc(head) { }
    using dc::pen_joint;
  };

  pen_dc          dc_;          // drawing context
  tc              tc_;          // text context
  config_type     config_;      // configuration
  std::int16_t*   values_;      // values, series after series
  std::uint16_t   points_;      // points per series
  std::uint16_t   write_;       // sweep: next point to write
  std::uint8_t    halo_;        // pixels a line or point reaches beyond its vertex
  bool            aa_;          // anti aliasing
  bool            bars_;        // bar series present: the points are in the center of their slot
  bool            labels_;      // the rect has room for the labels
  rect_type       plot_;        // plot rect incl. the frame
  rect_type       inner_;       // plot rect inside the frame
  rect_type       area_;        // value area: inner rect minus the halo


protected:
  /**
   * ctor
   * \param head Reference to the head driver
   * \param config Configuration params
   * \param values Value storage of points * series values
   * \param points Points per series
   * \param series Maximum number of series
   */
  chart_base(drv& head, const config_type& config, std::int16_t* values, std::uint16_t points, std::uint8_t series)
    : base(head)
    , dc_(head)
    , tc_(dc_)
    , config_(config)
    , values_(values)
    , points_(points)
    , write_(0U)
    , halo_(1U)
    , aa_(false)
    , bars_(false)
    , labels_(false)
  {
    if (config_.series_count > series) {
      config_.series_count = series;
    }
    layout();
  }


  // set all values to NONE, called by the ctor of chart<>
  void reset()
  {
    for (std::uint32_t n = 0U; n < static_cast<std::uint32_t>(points_) * config_.series_count; ++n) {
      values_[n] = NONE;
    }
    write_ = 0U;
  }


public:
  /**
   * Init: draw the widget
   */
  virtual void init() final
  {
    redraw();
  }


  /**
   * Give the widget its place, e.g. the box of a layout part (layout.h). Nothing is drawn, init() draws it there.
   * Plot and labels are laid out anew in the rect
   * \param rect The new rect of the widget incl. the labels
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
    layout();
  }


  /**
   * Redraw the widget: labels, frame and plot
   */
  void redraw()
  {
    if (!visible()) {
      return;
    }
    dc_.present_lock();
    if (config_.color_bg != color::none) {
      // label column and row
      dc_.set_color(config_.color_bg);
      fill(config_.rect, { config_.rect.left, config_.rect.top, plot_.left, config_.rect.bottom });
      fill(config_.rect, { plot_.left, plot_.bottom, config_.rect.right, config_.rect.bottom });
    }
    if ((config_.color_border != color::none) && !plot_.empty()) {
      dc_.set_color(config_.color_border);
      dc_.rectangle(plot_);
    }
    labels();
    render(inner_);
    dc_.present_lock(false);
  }


  /**
   * Push a value to a single series chart, see push(values, count)
   * \param value New value of series 0
   */
  inline void push(std::int16_t value)
  {
    push(&value, 1U);
  }


  /**
   * Push one sample of all series, what happens depends on the mode (see config_type::mode)
   * \param values New values from series 0 on, in xy mode the x value first
   * \param count Number of values, the series without a value get NONE
   */
  void push(const std::int16_t* values, std::uint8_t count)
  {
    const std::uint8_t n  = config_.series_count;
    const std::uint8_t s0 = static_cast<std::uint8_t>((config_.mode == xy) ? 1U : 0U);   // grow() covers the x series by the y series
    rect_type dirty = empty_rect();
    if (config_.mode == sweep) {
      // the new values at the write position, the next point is the gap
      const std::uint16_t w = write_, g = static_cast<std::uint16_t>((write_ + 1U) % points_);
      for (std::uint8_t s = 0U; s < n; ++s) {
        grow(dirty, w, s);
        grow(dirty, g, s);
      }
      for (std::uint8_t s = 0U; s < n; ++s) {
        at(s, w) = (s < count) ? values[s] : static_cast<std::int16_t>(NONE);
        at(s, g) = NONE;
      }
      for (std::uint8_t s = 0U; s < n; ++s) {
        grow(dirty, w, s);
        grow(dirty, g, s);
      }
      write_ = g;
      render(dirty);
      return;
    }
    if (config_.mode == xy) {
      // the oldest point drops
      for (std::uint8_t s = s0; s < n; ++s) {
        grow(dirty, 0U, s);
      }
    }
    for (std::uint8_t s = 0U; s < n; ++s) {
      for (std::uint16_t i = 1U; i < points_; ++i) {
        at(s, static_cast<std::uint16_t>(i - 1U)) = at(s, i);
      }
      at(s, static_cast<std::uint16_t>(points_ - 1U)) = (s < count) ? values[s] : static_cast<std::int16_t>(NONE);
    }
    if (config_.mode == shift) {
      // all points moved
      render(inner_);
      return;
    }
    for (std::uint8_t s = s0; s < n; ++s) {
      grow(dirty, static_cast<std::uint16_t>(points_ - 1U), s);
    }
    render(dirty);
  }


  /**
   * Set a value, only the pixels which change are drawn
   * \param series Series index
   * \param index Point index, 0 is the left (shift, sweep) or the oldest (xy) point
   * \param value New value, NONE for no value
   */
  void set_value(std::uint8_t series, std::uint16_t index, std::int16_t value)
  {
    if ((series >= config_.series_count) || (index >= points_) || (value == at(series, index))) {
      return;
    }
    rect_type dirty = empty_rect();
    grow(dirty, index, series);
    at(series, index) = value;
    grow(dirty, index, series);
    render(dirty);
  }


  /**
   * Returns a value
   * \param series Series index
   * \param index Point index
   * \return The value, NONE for no value or an invalid index
   */
  inline std::int16_t get_value(std::uint8_t series, std::uint16_t index) const
  {
    return ((series < config_.series_count) && (index < points_)) ? values_[static_cast<std::uint32_t>(series) * points_ + index] : static_cast<std::int16_t>(NONE);
  }


  /**
   * Set the first values of a series, the values are copied, only the pixels which change are drawn
   * \param series Series index
   * \param values New values from point 0 on
   * \param count Number of values, more than Max_Points are ignored
   */
  void set_values(std::uint8_t series, const std::int16_t* values, std::uint16_t count)
  {
    if (series >= config_.series_count) {
      return;
    }
    if (count > points_) {
      count = points_;
    }
    if (!visible()) {
      // hidden: the values are taken, nothing is drawn
      for (std::uint16_t i = 0U; i < count; ++i) {
        at(series, i) = values[i];
      }
      return;
    }
    dc_.present_lock();
    for (std::uint16_t i = 0U; i < count; ) {
      if (at(series, i) == values[i]) {
        ++i;
        continue;
      }
      // a run of changed values is drawn at once
      std::uint16_t end = i;
      while ((end < count) && (at(series, end) != values[end])) {
        ++end;
      }
      rect_type dirty = empty_rect();
      for (std::uint16_t n = i; n < end; ++n) {
        grow(dirty, n, series);
      }
      for (std::uint16_t n = i; n < end; ++n) {
        at(series, n) = values[n];
      }
      for (std::uint16_t n = i; n < end; ++n) {
        grow(dirty, n, series);
      }
      render(dirty);
      i = end;
    }
    dc_.present_lock(false);
  }


  /**
   * Set all values to NONE and redraw the plot
   */
  void clear()
  {
    reset();
    render(inner_);
  }


  /**
   * Set a new y range and redraw
   * \param lower Lower range limit
   * \param upper Upper range limit
   */
  void set_range(std::int16_t lower, std::int16_t upper)
  {
    if (lower < upper) {
      config_.range_lower = lower;
      config_.range_upper = upper;
      layout();
    }
    redraw();
  }


  /**
   * Enable or disable anti aliasing of the lines and points, takes effect with the next drawing
   * \param enable True to enable anti aliasing
   */
  inline void anti_aliasing_enable(bool enable = true)
  {
    aa_ = enable;
  }


protected:

  /**
   * Check if the vertex is inside the widget
   * \param vertex Vertex to check
   * \return true if vertex is inside
   */
  virtual bool is_inside(vertex_type vertex) const final
  {
    return config_.rect.contain(vertex);
  }


private:

  inline std::int16_t& at(std::uint8_t series, std::uint16_t index)
  {
    return values_[static_cast<std::uint32_t>(series) * points_ + index];
  }


  inline std::int16_t at(std::uint8_t series, std::uint16_t index) const
  {
    return values_[static_cast<std::uint32_t>(series) * points_ + index];
  }


  static inline std::int16_t min16(std::int32_t a, std::int32_t b)
  {
    return static_cast<std::int16_t>(a < b ? a : b);
  }


  static inline std::int16_t max16(std::int32_t a, std::int32_t b)
  {
    return static_cast<std::int16_t>(a > b ? a : b);
  }


  static inline rect_type empty_rect()
  {
    return { 32767, 32767, -32768, -32768 };
  }


  // grow r to contain the rect a
  static inline void unite(rect_type& r, const rect_type& a)
  {
    r.left   = min16(r.left,   a.left);
    r.top    = min16(r.top,    a.top);
    r.right  = max16(r.right,  a.right);
    r.bottom = max16(r.bottom, a.bottom);
  }


  // grow r to contain the vertex and its halo
  inline void unite(rect_type& r, vertex_type v) const
  {
    unite(r, { static_cast<std::int16_t>(v.x - halo_),      static_cast<std::int16_t>(v.y - halo_),
               static_cast<std::int16_t>(v.x + halo_ + 1), static_cast<std::int16_t>(v.y + halo_ + 1) });
  }


  // draw the part of the box inside the clip rect in the actual color
  inline void fill(const rect_type& clip, const rect_type& box)
  {
    const rect_type b = { max16(box.left, clip.left), max16(box.top, clip.top), min16(box.right, clip.right), min16(box.bottom, clip.bottom) };
    if ((b.left < b.right) && (b.top < b.bottom)) {
      dc_.box(b);
    }
  }


  // map a value of the range lower..upper to the pixels 0..size-1, the value is clamped to the range
  static std::int16_t map(std::int32_t value, std::int32_t lower, std::int32_t upper, std::int32_t size)
  {
    if ((upper <= lower) || (size <= 1)) {
      return 0;
    }
    value = value < lower ? lower : (value > upper ? upper : value);
    return static_cast<std::int16_t>((static_cast<std::uint32_t>(value - lower) * static_cast<std::uint32_t>(size - 1) + static_cast<std::uint32_t>(upper - lower) / 2U) / static_cast<std::uint32_t>(upper - lower));
  }


  // y of a value
  inline std::int16_t py(std::int32_t value) const
  {
    return static_cast<std::int16_t>(area_.bottom - 1 - map(value, config_.range_lower, config_.range_upper, area_.height()));
  }


  // left edge of the slot of a point (bars)
  inline std::int16_t slot(std::uint32_t index) const
  {
    return static_cast<std::int16_t>(area_.left + static_cast<std::int32_t>(static_cast<std::uint32_t>(area_.width()) * index / points_));
  }


  // x of a point index
  inline std::int16_t px(std::uint16_t index) const
  {
    if (bars_) {
      return static_cast<std::int16_t>((slot(index) + slot(index + 1U) - 1) / 2);
    }
    return static_cast<std::int16_t>(area_.left + map(index, 0, points_ - 1, area_.width()));
  }


  // the vertex of a point, false for no value
  bool point(std::uint8_t series, std::uint16_t index, vertex_type& v) const
  {
    const std::int16_t y = at(series, index);
    if (y == NONE) {
      return false;
    }
    if (config_.mode == xy) {
      const std::int16_t x = at(0U, index);
      if (x == NONE) {
        return false;
      }
      v = { static_cast<std::int16_t>(area_.left + map(x, config_.x_lower, config_.x_upper, area_.width())), py(y) };
      return true;
    }
    v = { px(index), py(y) };
    return true;
  }


  // true if the vertices a and b (with halo) touch the clip rect
  inline bool touch(const rect_type& clip, vertex_type a, vertex_type b) const
  {
    return (min16(a.x, b.x) - halo_ < clip.right) && (max16(a.x, b.x) + halo_ >= clip.left) &&
           (min16(a.y, b.y) - halo_ < clip.bottom) && (max16(a.y, b.y) + halo_ >= clip.top);
  }


  // the grid line k of div lines between the edges of a range of size pixels
  static inline std::int16_t grid(std::int32_t k, std::int32_t div, std::int16_t size)
  {
    return map(k, 0, div + 1, size);
  }


  // the area color of a series
  inline color::value_type area_color(color::value_type c) const
  {
    return (config_.color_bg != color::none) ? color::mix_25(c, config_.color_bg) : color::dim_25(c);
  }


  /**
   * Calculate the plot rects out of the config
   */
  void layout()
  {
    const rect_type& r = config_.rect;
    std::int16_t lw = 0, lh = 0;
    labels_ = false;
    if (!!config_.font) {
      // the label column is as wide as the wider range limit, the label row as high as the font
      tc_.set_font(*config_.font);
      char buf[16];
      rect_type ext;
      buf[label::format(buf, config_.range_lower, config_.decimals)] = 0;
      tc_.get_extend(ext, reinterpret_cast<const std::uint8_t*>(buf));
      lw = ext.width();
      buf[label::format(buf, config_.range_upper, config_.decimals)] = 0;
      tc_.get_extend(ext, reinterpret_cast<const std::uint8_t*>(buf));
      lw = static_cast<std::int16_t>(max16(lw, ext.width()) + 2);
      if (!!config_.x_labels && !!config_.x_label_count) {
        lh = static_cast<std::int16_t>(tc_.char_height() + 1U);
      }
      // the labels need the rect to be wider than the label column and as high as a value label and as the label row
      labels_ = (lw < r.width()) && (tc_.char_height() <= r.height()) && (lh <= r.height());
      if (!labels_) {
        lw = lh = 0;
      }
    }
    plot_  = { static_cast<std::int16_t>(r.left + lw), r.top, r.right, static_cast<std::int16_t>(r.bottom - lh) };
    plot_.right  = max16(plot_.right,  plot_.left);
    plot_.bottom = max16(plot_.bottom, plot_.top);
    inner_ = plot_;
    if ((config_.color_border != color::none) && (inner_.width() > 2) && (inner_.height() > 2)) {
      inner_ = { static_cast<std::int16_t>(plot_.left + 1), static_cast<std::int16_t>(plot_.top + 1), static_cast<std::int16_t>(plot_.right - 1), static_cast<std::int16_t>(plot_.bottom - 1) };
    }

    // halo: half the pen width or the point radius and one pixel for the anti aliased edges
    std::uint8_t w = 0U;
    bars_ = false;
    for (std::uint8_t s = 0U; s < config_.series_count; ++s) {
      const std::uint8_t reach = static_cast<std::uint8_t>((config_.series[s].style & POINT) ? config_.series[s].width : config_.series[s].width / 2U);
      w = (reach > w) ? reach : w;
      bars_ = bars_ || ((config_.mode != xy) && !!(config_.series[s].style & BAR));
    }
    halo_ = static_cast<std::uint8_t>(w + 1U);
    area_ = inner_;
    if ((area_.width() > 2 * halo_) && (area_.height() > 2 * halo_)) {
      area_ = { static_cast<std::int16_t>(inner_.left + halo_),  static_cast<std::int16_t>(inner_.top + halo_),
                static_cast<std::int16_t>(inner_.right - halo_), static_cast<std::int16_t>(inner_.bottom - halo_) };
    }
  }


  /**
   * Grow the rect by all pixels of the series which depend on a point, called before and after the change
   * \param r Rect to grow
   * \param index Point index
   * \param series Series index
   */
  void grow(rect_type& r, std::uint16_t index, std::uint8_t series) const
  {
    if (config_.mode == xy) {
      if (series == 0U) {
        // an x value moves the points of all series
        for (std::uint8_t s = 1U; s < config_.series_count; ++s) {
          grow(r, index, s);
        }
        return;
      }
    }
    const std::uint8_t  style = config_.series[series].style;
    const std::uint16_t first = index ? static_cast<std::uint16_t>(index - 1U) : 0U;
    const std::uint16_t last  = (index + 1U < points_) ? static_cast<std::uint16_t>(index + 1U) : index;
    vertex_type v;
    if (style & (LINE | AREA)) {
      // the segments to the neighbors
      bool gap = false;
      for (std::uint16_t n = first; n <= last; ++n) {
        if (point(series, n, v)) {
          unite(r, v);
        }
        else {
          gap = true;
        }
      }
      if ((style & AREA) && gap && (config_.mode != xy)) {
        // a segment appears or disappears: its area reaches the baseline
        const std::int16_t y = py(0);
        unite(r, { static_cast<std::int16_t>(px(first) - halo_), y, static_cast<std::int16_t>(px(last) + halo_ + 1), static_cast<std::int16_t>(y + 1) });
      }
    }
    else if ((style & POINT) && point(series, index, v)) {
      unite(r, v);
    }
    if ((style & BAR) && (config_.mode != xy)) {
      // the bar top changes, stacked: the tops of all bars above
      const std::int16_t l = slot(index), rt = slot(index + 1U);
      if (!config_.stacked) {
        const std::int16_t val = at(series, index), y = py(val == NONE ? 0 : val);
        unite(r, { l, y, rt, static_cast<std::int16_t>(y + 1) });
      }
      else {
        std::int32_t pos = 0, neg = 0;
        for (std::uint8_t s = 0U; s < config_.series_count; ++s) {
          if (config_.series[s].style & BAR) {
            const std::int16_t val = at(s, index);
            std::int32_t level = pos;
            if (val != NONE) {
              level = (val < 0) ? (neg += val) : (pos += val);
            }
            const std::int16_t y = py(level);
            unite(r, { l, y, rt, static_cast<std::int16_t>(y + 1) });
          }
        }
      }
    }
  }


  /**
   * Render the plot inside the clip rect
   * \param clip Rect to render, clipped to the plot
   */
  void render(rect_type clip)
  {
    clip = { max16(clip.left, inner_.left), max16(clip.top, inner_.top), min16(clip.right, inner_.right), min16(clip.bottom, inner_.bottom) };
    if (!visible() || (clip.left >= clip.right) || (clip.top >= clip.bottom)) {
      return;
    }
    const bool         index_mode = config_.mode != xy;
    const std::int16_t baseline   = py(0);
    dc_.present_lock();

    // background
    if (config_.color_bg != color::none) {
      dc_.set_color(config_.color_bg);
      dc_.box(clip);
    }

    // areas
    for (std::uint8_t s = 0U; index_mode && (s < config_.series_count); ++s) {
      if (!(config_.series[s].style & AREA)) {
        continue;
      }
      dc_.set_color(area_color(config_.series[s].color));
      for (std::uint16_t i = 0U; i + 1U < points_; ++i) {
        vertex_type a, b;
        if (!point(s, i, a) || !point(s, static_cast<std::uint16_t>(i + 1U), b) || (b.x < clip.left) || (a.x >= clip.right)) {
          continue;
        }
        const std::int32_t dx = b.x - a.x;
        for (std::int16_t x = max16(a.x, clip.left); x <= min16(b.x, static_cast<std::int16_t>(clip.right - 1)); ++x) {
          // the line y at the column, rounded
          const std::int32_t num = static_cast<std::int32_t>(b.y - a.y) * (x - a.x) * 2;
          const std::int16_t y   = static_cast<std::int16_t>(a.y + (dx ? (num + (num < 0 ? -dx : dx)) / (2 * dx) : 0));
          fill(clip, { x, min16(y, baseline), static_cast<std::int16_t>(x + 1), static_cast<std::int16_t>(max16(y, baseline) + 1) });
        }
      }
    }

    // grid
    if (config_.color_grid != color::none) {
      dc_.set_color(config_.color_grid);
      for (std::uint8_t k = 1U; k <= config_.div_x; ++k) {
        const std::int16_t x = static_cast<std::int16_t>(area_.left + grid(k, config_.div_x, area_.width()));
        fill(clip, { x, inner_.top, static_cast<std::int16_t>(x + 1), inner_.bottom });
      }
      for (std::uint8_t k = 1U; k <= config_.div_y; ++k) {
        const std::int16_t y = static_cast<std::int16_t>(area_.bottom - 1 - grid(k, config_.div_y, area_.height()));
        fill(clip, { inner_.left, y, inner_.right, static_cast<std::int16_t>(y + 1) });
      }
    }

    // thresholds
    for (std::uint8_t t = 0U; !!config_.thresholds && (t < config_.threshold_count); ++t) {
      const std::int16_t y = py(config_.thresholds[t].value);
      dc_.set_color(config_.thresholds[t].color);
      fill(clip, { inner_.left, y, inner_.right, static_cast<std::int16_t>(y + 1) });
    }

    // bars, 3/4 of the slot, side by side or stacked
    if (bars_) {
      std::uint8_t bar_count = 0U;
      for (std::uint8_t s = 0U; s < config_.series_count; ++s) {
        bar_count = static_cast<std::uint8_t>(bar_count + ((config_.series[s].style & BAR) ? 1U : 0U));
      }
      for (std::uint16_t i = 0U; i < points_; ++i) {
        const std::int16_t l = slot(i), w = static_cast<std::int16_t>(slot(i + 1U) - l);
        if ((l >= clip.right) || (l + w <= clip.left)) {
          continue;
        }
        const std::int16_t g  = max16(static_cast<std::int16_t>(w * 3 / 4), static_cast<std::int16_t>(1));
        const std::int16_t gl = static_cast<std::int16_t>(l + (w - g) / 2);
        std::int32_t pos = 0, neg = 0;
        std::uint8_t k = 0U;
        for (std::uint8_t s = 0U; s < config_.series_count; ++s) {
          if (!(config_.series[s].style & BAR)) {
            continue;
          }
          const std::int16_t val = at(s, i);
          if (val != NONE) {
            std::int32_t from = 0, to = val;
            std::int16_t x0 = gl, x1 = static_cast<std::int16_t>(gl + g);
            if (config_.stacked) {
              from = (val < 0) ? neg : pos;
              to   = (val < 0) ? (neg += val) : (pos += val);
            }
            else {
              x0 = static_cast<std::int16_t>(gl + g * k / bar_count);
              x1 = static_cast<std::int16_t>(gl + g * (k + 1) / bar_count);
            }
            const std::int16_t y0 = py(from), y1 = py(to);
            dc_.set_color(config_.series[s].color);
            fill(clip, { x0, min16(y0, y1), x1, static_cast<std::int16_t>(max16(y0, y1) + 1) });
          }
          ++k;
        }
      }
    }

    // lines and points, through a clipping shader
    shader::clipping clipping(clip);
    dc_.shader_register(&clipping);
    dc_.anti_aliasing_enable(aa_);
    for (std::uint8_t s = static_cast<std::uint8_t>(index_mode ? 0U : 1U); s < config_.series_count; ++s) {
      const series_type& ser = config_.series[s];
      if (!(ser.style & LINE)) {
        continue;
      }
      dc_.set_color(ser.color);
      dc_.set_pen_width(ser.width);
      for (std::uint16_t i = 0U; i + 1U < points_; ++i) {
        vertex_type a, b, c;
        if (!point(s, i, a) || !point(s, static_cast<std::uint16_t>(i + 1U), b) || !touch(clip, a, b)) {
          continue;
        }
        dc_.line(a, b);
        if ((ser.width > 1U) && (i + 2U < points_) && point(s, static_cast<std::uint16_t>(i + 2U), c)) {
          // round joint to the next segment, like polyline()
          dc_.pen_joint(b);
        }
      }
    }
    dc_.set_pen_width(1U);
    for (std::uint8_t s = static_cast<std::uint8_t>(index_mode ? 0U : 1U); s < config_.series_count; ++s) {
      const series_type& ser = config_.series[s];
      if (!(ser.style & POINT)) {
        continue;
      }
      dc_.set_color(ser.color);
      for (std::uint16_t i = 0U; i < points_; ++i) {
        vertex_type v;
        if (point(s, i, v) && touch(clip, v, v)) {
          dc_.disc(v, ser.width);
        }
      }
    }
    dc_.anti_aliasing_enable(false);
    dc_.shader_remove(&clipping);
    dc_.present_lock(false);
  }


  /**
   * Draw the value and x labels
   */
  void labels()
  {
    if (!labels_) {
      return;
    }
    tc_.set_font(*config_.font);
    tc_.set_color(config_.color_text);
    const std::int16_t fh = static_cast<std::int16_t>(tc_.char_height());
    char      buf[16];
    rect_type ext;

    // value labels at the horizontal grid lines incl. top and bottom, right aligned left of the plot
    const std::int32_t range = static_cast<std::int32_t>(config_.range_upper) - config_.range_lower;
    for (std::int32_t k = 0; k <= config_.div_y + 1; ++k) {
      const std::int32_t val = config_.range_lower + (range * k + (config_.div_y + 1) / 2) / (config_.div_y + 1);
      buf[label::format(buf, val, config_.decimals)] = 0;
      tc_.get_extend(ext, reinterpret_cast<const std::uint8_t*>(buf));
      std::int16_t y = static_cast<std::int16_t>(area_.bottom - 1 - grid(k, config_.div_y, area_.height()) - fh / 2);
      y = max16(min16(y, static_cast<std::int16_t>(config_.rect.bottom - fh)), config_.rect.top);
      tc_.out({ max16(plot_.left - 2 - ext.width(), config_.rect.left), y }, reinterpret_cast<const std::uint8_t*>(buf));
    }

    // x labels centered below the points
    if (!config_.x_labels || !config_.x_label_count) {
      return;
    }
    const std::uint8_t cnt   = config_.x_label_count;
    const bool         index = (config_.mode != xy);
    const std::int16_t x0    = index ? px(0U) : area_.left;
    const std::int16_t x1    = index ? px(static_cast<std::uint16_t>(points_ - 1U)) : static_cast<std::int16_t>(area_.right - 1);
    for (std::uint8_t k = 0U; k < cnt; ++k) {
      const char* const text = config_.x_labels[k];
      if (!text) {
        continue;
      }
      std::int16_t x = (index && (cnt == points_)) ? px(k) :
                       (cnt > 1U) ? static_cast<std::int16_t>(x0 + (static_cast<std::int32_t>(x1 - x0) * k + (cnt - 1) / 2) / (cnt - 1)) :
                       static_cast<std::int16_t>((x0 + x1) / 2);
      tc_.get_extend(ext, reinterpret_cast<const std::uint8_t*>(text));
      if (ext.width() > config_.rect.width()) {
        continue;     // no room for this label
      }
      x = static_cast<std::int16_t>(x - ext.width() / 2);
      x = max16(min16(x, static_cast<std::int16_t>(config_.rect.right - ext.width())), config_.rect.left);
      tc_.out({ x, static_cast<std::int16_t>(plot_.bottom + 1) }, reinterpret_cast<const std::uint8_t*>(text));
    }
  }
};


/**
 * Chart widget
 * \param Max_Points Number of points of every series
 * \param Max_Series Maximum number of series
 */
template <std::uint16_t Max_Points = 64U, std::uint8_t Max_Series = 2U>
class chart : public chart_base
{
  static_assert(Max_Points >= 2U, "a chart needs at least 2 points");
  static_assert(Max_Series >= 1U, "a chart needs at least 1 series");

  std::int16_t buffer_[Max_Series * Max_Points];   // values, series after series

public:
  /**
   * ctor
   * \param head Reference to the head driver
   * \param config Configuration params
   */
  chart(drv& head, const config_type& config)
    : chart_base(head, config, buffer_, Max_Points, Max_Series)
  {
    reset();
  }
};


} // namespace widget
} // namespace vic

#endif  // _VIC_WIDGET_CHART_H_
