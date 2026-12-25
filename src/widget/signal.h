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
// \brief Signal strength widget: the fan of a WiFi connection or the bars of a cell phone, a level from 0 to 100 %
//
// Usage:
// vic::widget::signal::config_type _cfg = { { 290, 4 }, 22, 16, vic::widget::signal::wifi, 4,
//                                           vic::color::white, vic::color::gray04, vic::color::black };
// vic::widget::signal sig(_head, _cfg);
// sig.init();
// sig.set_level(75);        // 0 = no signal, 100 = full signal
//
// Configuration:
// - origin is the left/top corner, x_size * y_size is the box the symbol is drawn in
// - type wifi: a dot with arcs above it, a fan of 90 degrees, centered in the box. The fan is about 1.4 times as wide
//   as it is high, the smaller side of the box sets its size
// - type cell: bars side by side, each one higher than the one before, over the complete box
// - segment_count is the number of elements: the dot and the arcs, or the bars. 4 is the usual symbol
// - any level above 0 lights at least one element, only level 0 lights none
// - color_on is the color of the lit elements, color_off of the others (a dark one, e.g. gray04 to white),
//   color::none doesn't draw them
// - color_bg: the box is cleared with it, color::none leaves it untouched. A falling level needs color_off or color_bg
// - a change of the level draws only the changed elements. With anti aliasing, or without color_off, all are redrawn
// - place() gives the widget a new box: origin, x_size and y_size, the symbol takes its size from the box.
//   show(false) hides it
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_WIDGET_SIGNAL_H_
#define _VIC_WIDGET_SIGNAL_H_

#include "widget.h"


namespace vic {
namespace widget {


class signal : public base
{
public:
  // look of the symbol
  typedef enum tag_symbol_type {
    wifi = 0,     // a dot and arcs, a fan
    cell          // ascending bars
  } symbol_type;

  // configuration
  typedef struct tag_config_type {
    vertex_type       origin;         // origin (left/top)
    std::uint16_t     x_size;         // x size of the box
    std::uint16_t     y_size;         // y size of the box
    symbol_type       symbol;         // look of the symbol, see symbol_type
    std::uint8_t      segment_count;  // number of elements: the dot and the arcs, or the bars
    color::value_type color_on;       // color of the lit elements
    color::value_type color_off;      // color of the elements which are not lit, color::none for not drawn
    color::value_type color_bg;       // background color of the box, color::none to leave it untouched
  } config_type;

private:
  dc            dc_;          // drawing context
  config_type   config_;      // configuration
  std::uint8_t  level_;       // actual level in percent, 0 to 100
  bool          aa_;          // anti aliasing is enabled


public:
  /**
   * ctor
   * \param head Reference to the head driver
   * \param config Configuration params
   */
  signal(drv& head, const config_type& config)
    : base(head)
    , dc_(head)
    , config_(config)
    , level_(0U)
    , aa_(false)
  { }


  /**
   * Init: draw the widget
   */
  virtual void init() final
  {
    redraw();
  }


  /**
   * Set the level, only the changed elements are drawn
   * \param level New level in percent, 0 is no signal, 100 is full, bigger values are clamped to 100
   */
  void set_level(std::uint8_t level)
  {
    const std::uint8_t lit_old = get_lit();
    level_ = level > 100U ? static_cast<std::uint8_t>(100U) : level;
    const std::uint8_t lit_new = get_lit();
    if ((lit_old == lit_new) || !visible()) {
      return;
    }
    if (aa_ || (config_.color_off == color::none)) {
      // the blended edges of the old elements can't be painted over, or there is no color to paint over with
      redraw();
      return;
    }
    dc_.present_lock();
    render(lit_old < lit_new ? lit_old : lit_new, lit_old < lit_new ? lit_new : lit_old);
    dc_.present_lock(false);
  }


  /**
   * Returns the actual level
   * \return Level in percent
   */
  inline std::uint8_t get_level() const
  {
    return level_;
  }


  /**
   * Returns the number of lit elements, rounded up: any level above 0 lights one
   * \return Number of lit elements, 0 to segment_count
   */
  inline std::uint8_t get_lit() const
  {
    return static_cast<std::uint8_t>((static_cast<std::uint32_t>(level_) * config_.segment_count + 99U) / 100U);
  }


  /**
   * Set a new color of the lit elements and redraw
   * \param color New color
   */
  void set_color(color::value_type color)
  {
    if (color != config_.color_on) {
      config_.color_on = color;
      redraw();
    }
  }


  /**
   * Enable anti aliasing, the symbol is then completely redrawn on every change
   * \param enable True to enable anti aliasing
   */
  void anti_aliasing_enable(bool enable = true)
  {
    aa_ = enable;
    dc_.anti_aliasing_enable(enable);
  }


  /**
   * Give the widget its place, e.g. the box of a layout part (layout.h). Nothing is drawn, init() draws it there
   * \param rect The new box of the symbol
   */
  void place(const rect_type& rect)
  {
    config_.origin = { rect.left, rect.top };
    config_.x_size = static_cast<std::uint16_t>(rect.right  > rect.left ? rect.right  - rect.left : 0);
    config_.y_size = static_cast<std::uint16_t>(rect.bottom > rect.top  ? rect.bottom - rect.top  : 0);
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
      dc_.box(outer_rect());
    }
    render(0U, config_.segment_count);
    dc_.present_lock(false);
  }


protected:

  /**
   * Check if the vertex is inside the widget
   * \param vertex Vertex to check
   * \return true if vertex is inside
   */
  virtual bool is_inside(vertex_type vertex) const final
  {
    return outer_rect().contain(vertex);
  }


private:

  // the complete widget rect
  inline rect_type outer_rect() const
  {
    return { config_.origin.x, config_.origin.y,
             static_cast<std::int16_t>(config_.origin.x + config_.x_size), static_cast<std::int16_t>(config_.origin.y + config_.y_size) };
  }


  /**
   * Draw a range of elements in their actual color
   * \param first First element, 0 is the dot / the lowest bar
   * \param end End of the range (exclusive)
   */
  void render(std::uint8_t first, std::uint8_t end)
  {
    const std::uint8_t lit = get_lit();
    for (std::uint8_t n = first; n < end; ++n) {
      const color::value_type color = n < lit ? config_.color_on : config_.color_off;
      if (color != color::none) {
        dc_.set_color(color);
        if (config_.symbol == cell) {
          render_bar(n);
        }
        else {
          render_arc(n);
        }
      }
    }
  }


  // the dot (0) or an arc of the fan
  void render_arc(std::uint8_t n)
  {
    // the radius of the fan consists of the dot, then a gap and an arc in turn, all of the same thickness r / (2 * count - 1).
    // Half of the dot is below the center
    const std::int32_t parts = 2 * static_cast<std::int32_t>(config_.segment_count) - 1;
    std::int32_t       r     = (static_cast<std::int32_t>(config_.y_size) - 1) * parts / (parts + 1);
    const std::int32_t r_x   = (static_cast<std::int32_t>(config_.x_size) - 1) * 707 / 1000;    // the fan is 2 * r * sin(45) wide
    r = r < r_x ? r : r_x;
    if (r <= 0) {
      return;
    }
    const std::int32_t dot    = (r + parts / 2) / parts;
    const std::int32_t height = r + dot + 1;
    const vertex_type  center = { static_cast<std::int16_t>(config_.origin.x + (config_.x_size - 1) / 2),
                                  static_cast<std::int16_t>(config_.origin.y + (config_.y_size - height) / 2 + r) };
    if (n == 0U) {
      dc_.disc(center, static_cast<std::uint16_t>(dot));
    }
    else {
      // -46: a sector doesn't contain its end ray, which is the left one here
      sector_cw(dc_, center, static_cast<std::uint16_t>((r * (2 * n) + parts / 2) / parts), static_cast<std::uint16_t>((r * (2 * n + 1) + parts / 2) / parts), -46, 45);
    }
  }


  // a bar, the last one is as high as the box
  void render_bar(std::uint8_t n)
  {
    const std::int32_t count = config_.segment_count;
    const std::int32_t gap   = config_.x_size / (count * 3) > 0 ? config_.x_size / (count * 3) : 1;
    const std::int32_t x0    = n * (config_.x_size + gap) / count;
    const std::int32_t x1    = (n + 1) * (config_.x_size + gap) / count - gap;
    const std::int32_t h     = (config_.y_size * (n + 1) + count - 1) / count;
    if (x0 < x1) {
      const rect_type out = outer_rect();
      dc_.box({ static_cast<std::int16_t>(out.left + x0), static_cast<std::int16_t>(out.bottom - h), static_cast<std::int16_t>(out.left + x1), out.bottom });
    }
  }
};


} // namespace widget
} // namespace vic

#endif  // _VIC_WIDGET_SIGNAL_H_
