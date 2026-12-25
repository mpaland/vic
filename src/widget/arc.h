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
// \brief Arc widget, a ring (or a part of it) which fills with the value, like a round progress bar
//
// Usage:
// vic::widget::arc::config_type _cfg = { { 60, 60 }, 30, 8, -135, 135, 0, 100,
//                                        vic::color::green, vic::color::gray04, vic::color::black, 0, 0 };
// vic::widget::arc a(_head, _cfg);
// a.init();
// a.set_value(42);
//
// Configuration:
// - angles are "compass" degrees: 0 is 12 o'clock, positive is clockwise, angle_start < angle_end,
//   the arc fills clockwise from angle_start, a full ring is -180 .. 180 (or 0 .. 360)
// - the ring spans from radius - ring_width to radius
// - color_track is the color of the unfilled part of the ring, use the background color for an
//   invisible track (it is needed to erase the arc when the value decreases)
// - segment_count > 0 divides the ring into discrete segments, segment_gap degrees apart, like the
//   LED ring of a rotary knob, e.g. 10 segments from -150 to 150: the lit segments are drawn in
//   color_arc, the unlit ones in color_track, the gaps are not drawn; 0 is a continuous ring
// - a value change draws only the changed sector (or the segments which change their state), with
//   anti_aliasing_enable() the complete ring is
//   redrawn on every change (the anti aliased edges can't be delta drawn): the ring and two pixel
//   around it are erased with color_bg first, so keep two pixel clearance to other content
// - place() gives the widget a new place: center is the middle of the box, radius half its shorter side (one
//   pixel less with a color_bg, for the erased edge), ring_width is scaled with the radius. show(false) hides it
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_WIDGET_ARC_H_
#define _VIC_WIDGET_ARC_H_

#include "widget.h"


namespace vic {
namespace widget {


class arc : public base
{
public:
  // configuration
  typedef struct tag_config_type {
    vertex_type       center;         // center of the ring
    std::uint16_t     radius;         // outer radius of the ring
    std::uint8_t      ring_width;     // width of the ring
    std::int16_t      angle_start;    // angle of range_lower in compass degrees (0 = 12 o'clock, clockwise)
    std::int16_t      angle_end;      // angle of range_upper, must be greater than angle_start
    std::int16_t      range_lower;    // lower range, e.g. 0
    std::int16_t      range_upper;    // upper range, e.g. 100
    color::value_type color_arc;      // arc (value) color
    color::value_type color_track;    // track color (unfilled part of the ring)
    color::value_type color_bg;       // background around the ring, used to erase the anti aliased edges, color::none for none
    std::uint8_t      segment_count;  // number of discrete segments, 0 for a continuous ring
    std::uint8_t      segment_gap;    // gap between two segments in degrees
  } config_type;

private:
  dc            dc_;        // drawing context
  config_type   config_;    // configuration
  std::int16_t  value_;     // actual value
  bool          aa_;        // anti aliasing, full redraw on every change
  bool          room_;      // false: the place is too small for the ring, nothing is drawn
  std::uint16_t radius_;    // radius of the constructor, place() scales from it
  std::uint8_t  width_;     // ring width of the constructor


public:
  /**
   * ctor
   * \param head Reference to the head driver
   * \param config Configuration params
   */
  arc(drv& head, const config_type& config)
    : base(head)
    , dc_(head)
    , config_(config)
    , value_(config.range_lower)
    , aa_(false)
    , room_(true)
    , radius_(config.radius)
    , width_(config.ring_width)
  { }


  /**
   * Init: draw the widget
   */
  virtual void init() final
  {
    redraw();
  }


  /**
   * Set a new value, only the changed part of the ring is drawn
   * \param value New value, clamped to the valid range
   */
  void set_value(std::int16_t value)
  {
    value = clamp(value);
    if (value == value_) {
      return;
    }
    if (!visible() || !room_) {
      // hidden: only the value is taken
      value_ = value;
      return;
    }
    if (!!config_.segment_count) {
      // segments: only the ones which change their state are drawn
      const std::uint_fast8_t lit_old = lit_count(value_);
      const std::uint_fast8_t lit_new = lit_count(value);
      value_ = value;
      if (lit_old == lit_new) {
        return;
      }
      if (aa_) {
        redraw();
        return;
      }
      dc_.present_lock();
      render_segments(lit_old < lit_new ? lit_old : lit_new, lit_old < lit_new ? lit_new : lit_old);
      dc_.present_lock(false);
      return;
    }
    const std::int16_t a_old = value_to_angle(value_);
    const std::int16_t a_new = value_to_angle(value);
    value_ = value;
    if (aa_) {
      redraw();
      return;
    }
    if (a_new > a_old) {
      dc_.set_color(config_.color_arc);
      sector_cw(dc_, config_.center, inner_radius(), config_.radius, a_old, a_new);
    }
    else if (a_new < a_old) {
      dc_.set_color(config_.color_track);
      sector_cw(dc_, config_.center, inner_radius(), config_.radius, a_new, a_old);
    }
  }


  /**
   * Returns the actual value
   * \return Actual value
   */
  inline std::int16_t get_value() const
  {
    return value_;
  }


  /**
   * Set a new arc color and redraw
   * \param color New arc color
   */
  void set_color(color::value_type color)
  {
    config_.color_arc = color;
    redraw();
  }


  /**
   * Set a new range, the value is set to range_lower
   * \param lower Lower range limit
   * \param upper Upper range limit
   */
  void set_range(std::int16_t lower, std::int16_t upper)
  {
    if (lower < upper) {
      config_.range_lower = value_ = lower;
      config_.range_upper = upper;
    }
    redraw();
  }


  /**
   * Enable anti aliasing, the ring is then completely redrawn on every value change
   * \param enable True to enable anti aliasing, default is off
   */
  void anti_aliasing_enable(bool enable = true)
  {
    aa_ = enable;
    dc_.anti_aliasing_enable(enable);
    redraw();
  }


  /**
   * Give the widget its place, e.g. the box of a layout part (layout.h). Nothing is drawn, init() draws it there.
   * The ring sits in the middle of the place, its radius is half the shorter side and ring_width is scaled with
   * the radius. With a color_bg one pixel around the ring is left for the anti aliased edge, which is erased there
   * \param rect The new place of the widget
   */
  void place(const rect_type& rect)
  {
    const std::int32_t w = rect.right  > rect.left ? rect.right  - rect.left : 0;
    const std::int32_t h = rect.bottom > rect.top  ? rect.bottom - rect.top  : 0;
    // a ring is 2 * radius + 1 wide
    const std::int32_t r  = ((w < h ? w : h) - 1) / 2 - (config_.color_bg != color::none ? 1 : 0);
    const std::int32_t rw = scale_value(width_, r, radius_);
    room_              = r > 0;
    config_.center     = { static_cast<std::int16_t>(rect.left + w / 2), static_cast<std::int16_t>(rect.top + h / 2) };
    config_.radius     = static_cast<std::uint16_t>(room_ ? r : 0);
    config_.ring_width = static_cast<std::uint8_t>(rw < 255 ? rw : 255);
  }


  /**
   * Redraw the control
   */
  void redraw()
  {
    if (!visible() || !room_) {
      return;
    }
    const std::int16_t a = value_to_angle(value_);
    dc_.present_lock();
    erase_edges(dc_, config_.center, inner_radius(), config_.radius, aa_, config_.color_bg);
    if (!!config_.segment_count) {
      render_segments(0U, config_.segment_count);
    }
    else {
      dc_.set_color(config_.color_track);
      sector_cw(dc_, config_.center, inner_radius(), config_.radius, a, config_.angle_end);
      dc_.set_color(config_.color_arc);
      sector_cw(dc_, config_.center, inner_radius(), config_.radius, config_.angle_start, a);
    }
    dc_.present_lock(false);
  }


protected:

  /**
   * Check if the vertex is inside the widget (the ring disc)
   * \param vertex Vertex to check
   * \return true if vertex is inside
   */
  virtual bool is_inside(vertex_type vertex) const final
  {
    return util::distance_squared(vertex, config_.center) <= static_cast<std::uint32_t>(config_.radius) * config_.radius;
  }


private:

  inline std::uint16_t inner_radius() const
  {
    return static_cast<std::uint16_t>(config_.radius > config_.ring_width ? config_.radius - config_.ring_width : 0U);
  }


  inline std::int16_t clamp(std::int16_t value) const
  {
    return value < config_.range_lower ? config_.range_lower : (value > config_.range_upper ? config_.range_upper : value);
  }


  inline std::int16_t value_to_angle(std::int16_t value) const
  {
    return widget::value_to_angle(value, config_.range_lower, config_.range_upper, config_.angle_start, config_.angle_end);
  }


  /**
   * Calculate the number of lit segments for a value
   * \param value Value within the range
   * \return Lit segments, 0 to segment_count
   */
  std::uint_fast8_t lit_count(std::int16_t value) const
  {
    const std::int32_t range = static_cast<std::int32_t>(config_.range_upper) - config_.range_lower;
    if (range <= 0) {
      return 0U;
    }
    return static_cast<std::uint_fast8_t>((static_cast<std::int32_t>(config_.segment_count) * (value - config_.range_lower) + range / 2) / range);
  }


  /**
   * Render the segments in their actual state, lit or unlit, the rounding of the segment angles is
   * spread evenly so the last segment ends at angle_end
   * \param from First segment (inclusive), 0 is the segment at angle_start
   * \param to Last segment (exclusive)
   */
  void render_segments(std::uint_fast8_t from, std::uint_fast8_t to)
  {
    const std::uint_fast8_t lit    = lit_count(value_);
    const std::int32_t      length = static_cast<std::int32_t>(config_.angle_end) - config_.angle_start + config_.segment_gap;
    for (std::uint_fast8_t n = from; n < to; ++n) {
      dc_.set_color(n < lit ? config_.color_arc : config_.color_track);
      sector_cw(dc_, config_.center, inner_radius(), config_.radius,
                config_.angle_start + length * static_cast<std::int32_t>(n) / config_.segment_count,
                config_.angle_start + length * static_cast<std::int32_t>(n + 1U) / config_.segment_count - config_.segment_gap);
    }
  }
};


} // namespace widget
} // namespace vic

#endif  // _VIC_WIDGET_ARC_H_
