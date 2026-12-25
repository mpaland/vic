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
// \brief Button widget, a push button with a caption and an optional XPM icon, also a soft key
//
// Usage:
// vic::widget::button::config_type _cfg = { { 10, 10, 70, 30 }, 4, &_font, "OK",
//                                           vic::color::white, vic::color::gray04, vic::color::gray08, vic::color::gray10,
//                                           nullptr, vic::color::none };
// vic::widget::button btn(_head, _cfg);
// btn.init();
// btn.set_event_handler(on_button, nullptr);    // called with event_tap when the button is tapped
//
// With an icon (soft key):
// vic::widget::button::config_type _cfg = { { 10, 10, 50, 50 }, 3, &_font, "MAP", vic::color::white, vic::color::black,
//                                           vic::color::gray06, vic::color::gray08, xpm_icon, vic::color::darkblue };
// vic::widget::button sk(_head, _cfg);
// sk.init();
// sk.set_active(true);    // selected / latched look
//
// Behavior:
// - event_down shows the button pressed (color_bg_pressed), event_up releases it, the tap itself
//   is reported to the event handler
// - set_active() switches the latched look (color_bg_active), e.g. for the selected page of a soft key bar
// - the caption is centered, nullptr for a blank button. With an icon, icon and caption are stacked and
//   centered as a block, the icon above the caption. Without an icon it is a plain button
// - focus (see base::focus()): a ring in color_text 2 pixel inside the rect, ENTER acts like a tap
// - a caption which is wider than the button is cut and ends with three dots (up to VIC_WIDGET_BUTTON_MAX_LEN bytes
//   of it are shown then), an icon which is bigger than the button is not drawn
// - place() gives the button a new rect, the corner radius is limited to half of its smaller side. show(false)
//   hides it
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_WIDGET_BUTTON_H_
#define _VIC_WIDGET_BUTTON_H_

#include "widget.h"
#include "image.h"

// maximum length in bytes of a caption which is cut, as it is wider than the button
#ifndef VIC_WIDGET_BUTTON_MAX_LEN
#define VIC_WIDGET_BUTTON_MAX_LEN  31U
#endif


namespace vic {
namespace widget {


class button : public base
{
public:
  // configuration
  typedef struct tag_config_type {
    rect_type               rect;               // button rect
    std::uint8_t            radius;             // corner radius, 0 for sharp corners
    const font::font_type*  font;               // caption font, must stay valid
    const char*             caption;            // caption (UTF-8), nullptr for none, must stay valid
    color::value_type       color_text;         // caption color
    color::value_type       color_bg;           // button color
    color::value_type       color_bg_pressed;   // button color while pressed
    color::value_type       color_border;       // border color, color::none for no border
    const char**            xpm;                // icon in XPM3 format, nullptr for none, must stay valid
    color::value_type       color_bg_active;    // button color in active (latched) state
  } config_type;

private:
  dc            dc_;        // drawing context
  tc            tc_;        // text context
#ifdef VICPIC_SUPPORT_XPM
  image         icon_;      // icon renderer, not part of the event routing
#endif
  config_type   config_;    // configuration
  std::uint8_t  radius_;    // corner radius of the configuration, place() limits the used one
  bool          pressed_;   // pressed state
  bool          active_;    // latched state


public:
  /**
   * ctor
   * \param head Reference to the head driver
   * \param config Configuration params
   */
  button(drv& head, const config_type& config)
    : base(head)
    , dc_(head)
    , tc_(dc_)
#ifdef VICPIC_SUPPORT_XPM
    , icon_(head)
#endif
    , config_(config)
    , radius_(config.radius)
    , pressed_(false)
    , active_(false)
  {
#ifdef VICPIC_SUPPORT_XPM
    icon_.event_enable(false);
#endif
  }


  /**
   * Init: draw the widget
   */
  virtual void init() final
  {
    redraw();
  }


  /**
   * Set a new caption and redraw
   * \param caption New caption, nullptr for none, must stay valid
   */
  void set_caption(const char* caption)
  {
    config_.caption = caption;
    redraw();
  }


  /**
   * Set the active (latched) state, redrawn on change
   * \param active True for the active look
   */
  void set_active(bool active)
  {
    if (active != active_) {
      active_ = active;
      redraw();
    }
  }


  /**
   * Returns the active state
   * \return True if active
   */
  inline bool is_active() const
  {
    return active_;
  }


  /**
   * Returns the pressed state
   * \return True while the button is pressed (between event_down and event_up)
   */
  inline bool is_pressed() const
  {
    return pressed_;
  }


  /**
   * Give the widget its place, e.g. the box of a layout part (layout.h). Nothing is drawn, init() draws it there
   * \param rect The new rect of the button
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
    // the corners never take more than the half of the smaller side
    const std::int16_t side = static_cast<std::int16_t>((config_.rect.width() < config_.rect.height() ? config_.rect.width() : config_.rect.height()) / 2);
    config_.radius = (radius_ > side) ? static_cast<std::uint8_t>(side) : radius_;
  }


  /**
   * Redraw the control
   */
  void redraw()
  {
    if (!visible()) {
      return;
    }
    const rect_type r = config_.rect;
    if (r.empty()) {
      return;
    }
    dc_.present_lock();
    dc_.set_color(pressed_ ? config_.color_bg_pressed : (active_ ? config_.color_bg_active : config_.color_bg));
    dc_.box(r, config_.radius);
    if (config_.color_border != color::none) {
      dc_.set_color(config_.color_border);
      dc_.rectangle(r, config_.radius);
    }
    if (has_focus() && (r.width() > 6) && (r.height() > 6)) {
      // focus ring inside the border, visible with and without a border and on monochrome displays
      dc_.set_color(config_.color_text);
      dc_.rectangle({ static_cast<std::int16_t>(r.left + 2), static_cast<std::int16_t>(r.top + 2),
                      static_cast<std::int16_t>(r.right - 2), static_cast<std::int16_t>(r.bottom - 2) }, static_cast<std::uint16_t>(config_.radius > 2U ? config_.radius - 2U : 0U));
    }

    // icon and caption are stacked and centered as a block
    std::int16_t icon_h = 0, text_w = 0, text_h = 0;
    rect_type ext;
#ifdef VICPIC_SUPPORT_XPM
    std::int16_t icon_w = 0;
    if (!!config_.xpm) {
      xpm_size(config_.xpm[0], icon_w, icon_h);
      if ((icon_w > r.width()) || (icon_h > r.height())) {
        icon_w = icon_h = 0;    // an icon which is bigger than the button is not drawn
      }
    }
#endif
    // a caption which is wider than the button is cut and ends with three dots
    char buf[VIC_WIDGET_BUTTON_MAX_LEN + 4U];
    const char* caption = config_.caption;
    if (!!config_.caption && !!config_.font) {
      tc_.set_font(*config_.font);
      caption = fit_text(tc_, config_.caption, static_cast<std::int16_t>(r.width() - (config_.color_border != color::none ? 2 : 0)), buf, sizeof(buf));
      tc_.get_extend(ext, reinterpret_cast<const std::uint8_t*>(caption));
      text_w = ext.width();
      text_h = ext.height();
    }
    const std::int16_t gap = ((icon_h > 0) && (text_h > 0)) ? 2 : 0;
    std::int16_t       y   = static_cast<std::int16_t>(r.top + (r.height() - icon_h - gap - text_h) / 2);
#ifdef VICPIC_SUPPORT_XPM
    if (icon_h > 0) {
      icon_.render_xpm({ static_cast<std::int16_t>(r.left + (r.width() - icon_w) / 2), y }, config_.xpm);
      y = static_cast<std::int16_t>(y + icon_h + gap);
    }
#endif
    if (text_h > 0) {
      tc_.set_color(config_.color_text);
      tc_.out({ static_cast<std::int16_t>(r.left + (r.width() - text_w) / 2), y }, reinterpret_cast<const std::uint8_t*>(caption));
    }
    dc_.present_lock(false);
  }


protected:

  virtual bool is_inside(vertex_type vertex) const final
  {
    return config_.rect.contain(vertex);
  }


  /**
   * Pressed look on down, released on up
   */
  virtual void on_event(vertex_type vertex, event_type ev) final
  {
    (void)vertex;
    if ((ev == event_down) && !pressed_) {
      pressed_ = true;
      redraw();
    }
    else if ((ev == event_up) && pressed_) {
      pressed_ = false;
      redraw();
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


#ifdef VICPIC_SUPPORT_XPM
private:

  // read width and height out of the XPM header line "w h colors cpp"
  static void xpm_size(const char* header, std::int16_t& w, std::int16_t& h)
  {
    std::int16_t v[2] = { 0, 0 };
    std::size_t  n = 0U;
    for (const char* p = header; (*p != 0) && (n < 2U); ) {
      while (*p == ' ') { ++p; }
      std::int16_t val = 0;
      bool digit = false;
      while ((*p >= '0') && (*p <= '9')) {
        val = static_cast<std::int16_t>(val * 10 + (*p - '0'));
        digit = true;
        ++p;
      }
      if (!digit) {
        break;
      }
      v[n++] = val;
    }
    w = v[0];
    h = v[1];
  }
#endif
};


} // namespace widget
} // namespace vic

#endif  // _VIC_WIDGET_BUTTON_H_
