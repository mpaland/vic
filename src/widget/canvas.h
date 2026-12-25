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
// \brief Canvas widget, an area the application draws itself, with a view which scales the drawing into it
//
// Usage:
// static void draw_record(vic::widget::canvas& widget, vic::dc& dc, const vic::layout::view& v, void* arg)
// {
//   dc.set_color(vic::color::gray02);
//   dc.disc({ v.x(64), v.y(64) }, static_cast<std::uint16_t>(v.len(60)));     // the drawing is made for 128 x 128
//   dc.set_color(vic::color::red);
//   dc.disc({ v.x(64), v.y(64) }, static_cast<std::uint16_t>(v.len(18)));
// }
//
// vic::widget::canvas::config_type _cfg = { { 10, 10, 110, 90 }, 128, 128, 0U, vic::color::black, vic::color::none };
// vic::widget::canvas record(_head, _cfg);
// record.set_draw_handler(draw_record);
// record.init();
//
// Configuration:
// - rect is the area of the widget, the border (if any) is part of it
// - design_w x design_h is the size the drawing is made for, in its own units. The view fits this area into the
//   widget with one scale for both directions and centers it, so the drawing keeps its shape at every size.
//   0 x 0 takes the pixels of the widget, then one unit of the view is one pixel
// - init() and redraw() clear the area with color_bg (color::none leaves it untouched), draw the border and call
//   the draw handler with the drawing context of the widget and the view
// - the drawing must stay inside the area of the view by itself, vic has no clip rectangle
// - the widget takes events like every widget: the event handler (set_event_handler()) is called for a tap on it
// - place() gives the widget a new rect, e.g. the box of a layout part or of a layout box (as its backdrop).
//   show(false) hides it
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_WIDGET_CANVAS_H_
#define _VIC_WIDGET_CANVAS_H_

#include "widget.h"
#include "../layout.h"


namespace vic {
namespace widget {


class canvas : public base
{
public:
  /**
   * Draw handler, set with set_draw_handler(). It draws the content of the widget
   * \param widget The widget
   * \param context The drawing context of the widget
   * \param view The view of the widget: x(), y() and len() turn the units of the drawing into pixels
   * \param arg The argument given in set_draw_handler()
   */
  typedef void (*draw_handler_type)(canvas& widget, dc& context, const layout::view& view, void* arg);

  // configuration
  typedef struct tag_config_type {
    rect_type         rect;           // area of the widget
    std::int16_t      design_w;       // width of the area the drawing is made for, in its own units, 0 for the pixels of the widget
    std::int16_t      design_h;       // height of that area
    std::uint8_t      radius;         // corner radius of background and border, 0 for sharp corners
    color::value_type color_bg;       // background color, color::none to leave the background untouched
    color::value_type color_border;   // border color, color::none for no border
  } config_type;

private:
  dc                dc_;              // drawing context
  config_type       config_;          // configuration
  std::uint8_t      radius_;          // corner radius of the configuration, place() limits the used one
  draw_handler_type draw_handler_;    // draw handler, nullptr for none
  void*             draw_arg_;        // draw handler argument

public:
  /**
   * ctor
   * \param head Reference to the head driver
   * \param config Configuration params
   */
  canvas(drv& head, const config_type& config)
    : base(head)
    , dc_(head)
    , config_(config)
    , radius_(config.radius)
    , draw_handler_(nullptr)
    , draw_arg_(nullptr)
  { }


  /**
   * Init: draw the widget
   */
  virtual void init() final
  {
    redraw();
  }


  /**
   * Set the draw handler, it is called by init() and redraw()
   * \param handler Handler function, nullptr for none
   * \param arg Argument passed to the handler
   */
  void set_draw_handler(draw_handler_type handler, void* arg = nullptr)
  {
    draw_handler_ = handler;
    draw_arg_     = arg;
  }


  /**
   * Returns the view of the widget: the area the drawing is made for, fitted into the widget
   * \return The view, see layout::view
   */
  layout::view view() const
  {
    const rect_type in = inner_rect();
    const bool own = (config_.design_w > 0) && (config_.design_h > 0);
    return layout::view(in, own ? config_.design_w : (in.width()  > 0 ? in.width()  : static_cast<std::int16_t>(1)),
                            own ? config_.design_h : (in.height() > 0 ? in.height() : static_cast<std::int16_t>(1)));
  }


  /**
   * Returns the area of the widget
   * \return The rect of the widget
   */
  inline const rect_type& rect() const
  {
    return config_.rect;
  }


  /**
   * Give the widget its place, e.g. the box of a layout part (layout.h). Nothing is drawn, init() draws it there
   * \param area The new rect of the widget
   */
  void place(const rect_type& area)
  {
    config_.rect = area;
    if (config_.rect.right < config_.rect.left) {
      config_.rect.right = config_.rect.left;
    }
    if (config_.rect.bottom < config_.rect.top) {
      config_.rect.bottom = config_.rect.top;
    }
    // the corners never take more than the half of the smaller side
    const std::int16_t side = static_cast<std::int16_t>((config_.rect.width() < config_.rect.height() ? config_.rect.width() : config_.rect.height()) / 2);
    config_.radius = (radius_ > side) ? static_cast<std::uint8_t>(side) : radius_;
  }


  /**
   * Redraw the control: background, border, then the draw handler
   */
  void redraw()
  {
    if (!visible() || config_.rect.empty()) {
      return;
    }
    dc_.present_lock();
    if (config_.color_bg != color::none) {
      dc_.set_color(config_.color_bg);
      dc_.box(config_.rect, config_.radius);
    }
    if (config_.color_border != color::none) {
      dc_.set_color(config_.color_border);
      dc_.rectangle(config_.rect, config_.radius);
    }
    if (!!draw_handler_ && !inner_rect().empty()) {
      draw_handler_(*this, dc_, view(), draw_arg_);
    }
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
    return config_.rect.contain(vertex);
  }


private:
  // the area inside the border
  inline rect_type inner_rect() const
  {
    rect_type r = config_.rect;
    if (config_.color_border != color::none) {
      r.left++; r.top++; r.right--; r.bottom--;
      if (r.right < r.left) { r.right = r.left; }
      if (r.bottom < r.top) { r.bottom = r.top; }
    }
    return r;
  }
};


} // namespace widget
} // namespace vic

#endif  // _VIC_WIDGET_CANVAS_H_
