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
// \brief Checkbox widget, a box with a check mark and a caption at the right
//
// Usage:
// vic::widget::checkbox::config_type _cfg = { { 10, 10 }, 12, &_font, "Sound",
//                                             vic::color::white, vic::color::green, vic::color::gray04, vic::color::gray10 };
// vic::widget::checkbox cb(_head, _cfg);
// cb.init();
// cb.set_checked(true);
//
// Behavior:
// - event_tap toggles the state, then the event handler is called
// - the caption is vertically centered to the box, the hit area is box and caption
// - focus (see base::focus()): a ring in color_text 2 pixel inside the box, ENTER toggles
// - place() gives the widget a place for box and caption: the box takes the shorter side of it as its size, the
//   caption gets the room at the right of the box and is cut with three dots if it is too wide (up to
//   VIC_WIDGET_CHECKBOX_MAX_LEN bytes of it are shown then). The hit area is as wide as the place then.
//   show(false) hides the widget
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_WIDGET_CHECKBOX_H_
#define _VIC_WIDGET_CHECKBOX_H_

#include "widget.h"


// maximum length in bytes of a caption which is cut, as it is wider than its room in the place
#ifndef VIC_WIDGET_CHECKBOX_MAX_LEN
#define VIC_WIDGET_CHECKBOX_MAX_LEN  31U
#endif


namespace vic {
namespace widget {


class checkbox : public base
{
public:
  // configuration
  typedef struct tag_config_type {
    vertex_type             origin;         // origin (left/top) of the box
    std::uint8_t            size;           // box size in pixel (square), 8 or more
    const font::font_type*  font;           // caption font, must stay valid
    const char*             caption;        // caption (UTF-8), nullptr for none, must stay valid
    color::value_type       color_text;     // caption color
    color::value_type       color_check;    // check mark color
    color::value_type       color_box;      // box fill color
    color::value_type       color_border;   // box border color, color::none for no border
  } config_type;

private:
  dc            dc_;              // drawing context
  tc            tc_;              // text context
  config_type   config_;          // configuration
  bool          checked_;         // state
  std::int16_t  caption_width_;   // width of the rendered caption
  std::int16_t  width_;           // width of the place given by place(), box and caption. -1: not placed


public:
  /**
   * ctor
   * \param head Reference to the head driver
   * \param config Configuration params
   */
  checkbox(drv& head, const config_type& config)
    : base(head)
    , dc_(head)
    , tc_(dc_)
    , config_(config)
    , checked_(false)
    , caption_width_(0)
    , width_(-1)
  { }


  /**
   * Init: draw the widget
   */
  virtual void init() final
  {
    redraw();
  }


  /**
   * Set the state, redrawn only on change
   * \param checked True for checked
   */
  void set_checked(bool checked)
  {
    if (checked != checked_) {
      checked_ = checked;
      render_box();
    }
  }


  /**
   * Toggle the state
   */
  inline void toggle()
  {
    set_checked(!checked_);
  }


  /**
   * Returns the state
   * \return True if checked
   */
  inline bool is_checked() const
  {
    return checked_;
  }


  /**
   * Give the widget its place, e.g. the box of a layout part (layout.h). Nothing is drawn, init() draws it there.
   * The box takes the shorter side of the place as its size (255 at most) and is centered in its height, the
   * caption gets the room at the right of the box
   * \param rect The new place of box and caption
   */
  void place(const rect_type& rect)
  {
    const std::int16_t w = static_cast<std::int16_t>(rect.right  > rect.left ? rect.right  - rect.left : 0);
    const std::int16_t h = static_cast<std::int16_t>(rect.bottom > rect.top  ? rect.bottom - rect.top  : 0);
    const std::int16_t s = static_cast<std::int16_t>(w < h ? w : h);
    config_.size   = static_cast<std::uint8_t>(s > 255 ? 255 : s);
    config_.origin = { rect.left, static_cast<std::int16_t>(rect.top + (h - config_.size) / 2) };
    width_         = w;
    caption_width_ = 0;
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
    render_box();
    if (!!config_.caption && !!config_.font) {
      tc_.set_font(*config_.font);
      tc_.set_color(config_.color_text);
      // in a place the caption has the room at the right of the box: there it is cut and ends with three dots
      char buf[VIC_WIDGET_CHECKBOX_MAX_LEN + 4U];
      const char* caption = config_.caption;
      if (width_ >= 0) {
        const std::int16_t room = static_cast<std::int16_t>(width_ - config_.size - 4);
        caption = fit_text(tc_, caption, static_cast<std::int16_t>(room > 0 ? room : 0), buf, sizeof(buf));
      }
      rect_type ext;
      tc_.get_extend(ext, reinterpret_cast<const std::uint8_t*>(caption));
      caption_width_ = ext.width();
      tc_.out({ static_cast<std::int16_t>(config_.origin.x + config_.size + 4),
                static_cast<std::int16_t>(config_.origin.y + (config_.size - ext.height()) / 2) },
              reinterpret_cast<const std::uint8_t*>(caption));
    }
    dc_.present_lock(false);
  }


protected:

  virtual bool is_inside(vertex_type vertex) const final
  {
    // box and caption, in a place the complete width of it
    const std::int16_t width = static_cast<std::int16_t>(width_ < 0 ? config_.size + (caption_width_ > 0 ? 4 + caption_width_ : 0) : width_);
    const rect_type r = { config_.origin.x, config_.origin.y,
                          static_cast<std::int16_t>(config_.origin.x + width),
                          static_cast<std::int16_t>(config_.origin.y + config_.size) };
    return r.contain(vertex);
  }


  /**
   * A tap toggles the state
   */
  virtual void on_event(vertex_type vertex, event_type ev) final
  {
    (void)vertex;
    if (ev == event_tap) {
      toggle();
    }
  }


  /**
   * Focus: NEXT / PREV pass the focus on, ENTER acts like a tap
   */
  virtual bool on_focus(event_type ev) final
  {
    if (!has_focus()) {
      return true;                                      // take the focus
    }
    if ((ev == event_next) || (ev == event_prev)) {
      return false;                                     // pass it on
    }
    on_event({ -1, -1 }, ev);                           // ENTER
    return true;
  }


private:

  // render the box with the check mark
  void render_box()
  {
    if (!visible()) {
      return;
    }
    const std::int16_t s = config_.size;
    const rect_type box  = { config_.origin.x, config_.origin.y, static_cast<std::int16_t>(config_.origin.x + s), static_cast<std::int16_t>(config_.origin.y + s) };
    dc_.present_lock();
    dc_.set_color(config_.color_box);
    dc_.box(box);
    if (config_.color_border != color::none) {
      dc_.set_color(config_.color_border);
      dc_.rectangle(box);
    }
    if (has_focus()) {
      // focus ring inside the border, visible with and without a border and on monochrome displays
      dc_.set_color(config_.color_text);
      dc_.rectangle({ static_cast<std::int16_t>(box.left + 2), static_cast<std::int16_t>(box.top + 2),
                      static_cast<std::int16_t>(box.right - 2), static_cast<std::int16_t>(box.bottom - 2) });
    }
    if (checked_ && (s >= 4)) {
      // check mark: two strokes, two pixel thick. A smaller box has no room for it
      const std::int16_t x0 = static_cast<std::int16_t>(box.left + s / 4),       y0 = static_cast<std::int16_t>(box.top + s / 2);
      const std::int16_t x1 = static_cast<std::int16_t>(box.left + s * 5 / 12),  y1 = static_cast<std::int16_t>(box.bottom - 1 - s / 4);
      const std::int16_t x2 = static_cast<std::int16_t>(box.right - 1 - s / 5),  y2 = static_cast<std::int16_t>(box.top + s / 4);
      dc_.set_color(config_.color_check);
      dc_.line({ x0, y0 }, { x1, y1 });
      dc_.line({ x1, y1 }, { x2, y2 });
      dc_.line({ x0, static_cast<std::int16_t>(y0 - 1) }, { x1, static_cast<std::int16_t>(y1 - 1) });
      dc_.line({ x1, static_cast<std::int16_t>(y1 - 1) }, { x2, static_cast<std::int16_t>(y2 - 1) });
    }
    dc_.present_lock(false);
  }
};


} // namespace widget
} // namespace vic

#endif  // _VIC_WIDGET_CHECKBOX_H_
