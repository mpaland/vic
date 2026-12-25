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
// \brief Message box widget, a modal box with an icon, a caption, a text and buttons, centered on the screen
//
// Usage:
// vic::widget::msgbox::config_type _cfg = { 0U, 4U, 6U, &_font, nullptr,
//                                           vic::color::white, vic::color::gray02, vic::color::gray08,
//                                           vic::color::white, vic::color::darkblue,
//                                           vic::color::gray04, vic::color::gray08, vic::color::none };
// vic::widget::msgbox mb(_head, _cfg);        // create it after the other widgets of the screen
// mb.set_on_close(on_close, nullptr);         // on_close() redraws the screen and reads the result
// mb.show("Delete", "Delete the log file?", vic::widget::msgbox::ICON_QUESTION, "Yes\nNo", 1U);
//
// void on_close(vic::widget::msgbox& box, std::uint8_t result, void* arg)
// {
//   redraw_screen();                          // the box keeps no background, the screen is drawn again
//   if (result == 0U) { delete_log(); }       // 0 = "Yes", 1 = "No", RESULT_NONE = closed by close()
// }
//
// Configuration:
// - the box is centered on the screen, its size follows the content: the width is the widest of caption,
//   icon + text and button row, at most max_width (0 for the screen width), the text is wrapped to it
// - the text wraps at spaces, '\n' forces a line break, a line is at most VIC_WIDGET_MSGBOX_LINE_LEN bytes,
//   a word wider than the box is not broken, lines below the screen are not drawn
// - the caption is one line in a bar of color_caption_bg, nullptr for no caption bar
// - buttons: one string, the captions separated by '\n', e.g. "Yes\nNo\nCancel", up to VIC_WIDGET_MSGBOX_BUTTONS,
//   all of the same width, the row is centered; nullptr for none (the application closes the box with close())
// - icons: ICON_INFO, ICON_WARNING, ICON_ERROR and ICON_QUESTION are drawn in a square of two text lines with
//   the glyph in color_bg, in the standard colors (blue, amber, red, blue) or all in color_icon; a custom icon
//   is an XPM3 image (show() with the xpm)
// - caption, text, buttons and the XPM are NOT copied, they must stay valid while the box is open
// - anti_aliasing_enable() smoothes the icons and the rounded corners
//
// Behavior:
// - show() draws the box over the screen, the box takes all events and the focus until it is closed: while it
//   is open it covers the whole screen for base::event(), so it must be created after the other widgets of the
//   screen (the last created widget receives the event), base::focus() stays on the box
// - the selected button (default_button of show()) is drawn inverted (color_text / color_button)
// - touch: event_down on a button shows it pressed (color_button_pressed), event_up releases it, event_tap
//   (or event_long_tap) on a button closes the box with the index of the button, other taps are ignored
// - focus: NEXT / PREV select the next / previous button (wrapping around), ENTER presses the selected button
//   and closes the box with its index
// - closing (a button or close()): the box gives the focus back to the widget which had it at show(), then
//   calls the on_close callback with the result: the index of the button (0 is the first one) or RESULT_NONE
// - the box keeps no copy of the screen below it: the on_close callback redraws the screen, it may also
//   show() the next message; a show() on an open box first closes it with RESULT_NONE
// - one box object serves all messages, nothing is allocated, the box is never deleted by closing
// - pressing, releasing and selecting draw only the affected buttons, redraw() draws the whole box
// - a widget below the box which is updated while the box is open draws over it, pause such updates or
//   call redraw() after them
// - the widget which had the focus at show() must stay alive until the box is closed
// - show(false) hides the box: it draws nothing and gets no event, show(true) and init() draw an open box again;
//   the box has no place(), it arranges itself on the screen
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_WIDGET_MSGBOX_H_
#define _VIC_WIDGET_MSGBOX_H_

#include "widget.h"
#include "image.h"


// maximum line length of the text in bytes (without the terminating zero)
#ifndef VIC_WIDGET_MSGBOX_LINE_LEN
#define VIC_WIDGET_MSGBOX_LINE_LEN  63U
#endif

// maximum number of buttons
#ifndef VIC_WIDGET_MSGBOX_BUTTONS
#define VIC_WIDGET_MSGBOX_BUTTONS   4U
#endif


namespace vic {
namespace widget {


class msgbox : public base
{
public:
  // icons
  enum : std::uint8_t {
    ICON_NONE     = 0U,   // no icon
    ICON_INFO     = 1U,   // "i" in a blue disc
    ICON_WARNING  = 2U,   // "!" in an amber triangle
    ICON_ERROR    = 3U,   // "x" in a red disc
    ICON_QUESTION = 4U    // "?" in a blue disc
  };

  // result of a box closed without a button
  enum : std::uint8_t {
    RESULT_NONE = 0xFFU
  };

  /**
   * Close callback, set with set_on_close()
   * \param box The message box, closed
   * \param result Index of the button which closed the box (0 is the first one), RESULT_NONE for close()
   * \param arg The argument given in set_on_close()
   */
  typedef void (*on_close_type)(msgbox& box, std::uint8_t result, void* arg);

  // configuration
  typedef struct tag_config_type {
    std::uint16_t           max_width;            // maximum box width, 0 for the screen width
    std::uint8_t            radius;               // corner radius of the box and the buttons, 0 for sharp corners
    std::uint8_t            padding;              // inner spacing in pixel
    const font::font_type*  font;                 // text and button font, must stay valid
    const font::font_type*  font_caption;         // caption font, nullptr for font, must stay valid
    color::value_type       color_text;           // text and button caption color
    color::value_type       color_bg;             // box color, also the glyph color of the icons
    color::value_type       color_border;         // border color of the box and the buttons, color::none for none
    color::value_type       color_caption;        // caption color
    color::value_type       color_caption_bg;     // caption bar color
    color::value_type       color_button;         // button color
    color::value_type       color_button_pressed; // button color while pressed
    color::value_type       color_icon;           // icon color, color::none for the standard colors
  } config_type;

private:
  enum : std::uint8_t { NONE = 0xFFU };     // no button

  dc            dc_;              // drawing context
  tc            tc_;              // text context
  image         xpm_icon_;        // renderer of the XPM icon, not part of the event routing
  config_type   config_;          // configuration
  const char*   caption_;         // caption, nullptr for none
  const char*   text_;            // text, nullptr for none
  const char*   buttons_;         // button captions separated by '\n', nullptr for none
  const char**  xpm_;             // XPM icon, nullptr for none
  on_close_type on_close_;        // close callback, nullptr for none
  void*         on_close_arg_;    // close callback argument
  base*         focus_prev_;      // the focused widget at show()
  rect_type     box_;             // box rect
  std::int16_t  caption_h_;       // height of the caption bar, 0 for none
  std::int16_t  icon_w_;          // icon width, 0 for none
  std::int16_t  icon_h_;          // icon height
  std::int16_t  body_h_;          // height of icon and text
  std::int16_t  wrap_w_;          // width the text is wrapped to
  std::int16_t  button_x_;        // left of the first button
  std::int16_t  button_y_;        // top of the button row
  std::int16_t  button_w_;        // button width
  std::int16_t  button_h_;        // button height
  std::uint16_t lines_;           // drawn text lines
  std::uint8_t  icon_;            // ICON_ constant
  std::uint8_t  button_count_;    // number of buttons
  std::uint8_t  selected_;        // selected button
  std::uint8_t  pressed_;         // pressed button, NONE for none
  std::uint8_t  result_;          // result of the last close
  bool          open_;            // true while the box is shown


public:
  /**
   * ctor
   * \param head Reference to the head driver
   * \param config Configuration params
   */
  msgbox(drv& head, const config_type& config)
    : base(head)
    , dc_(head)
    , tc_(dc_)
    , xpm_icon_(head)
    , config_(config)
    , caption_(nullptr)
    , text_(nullptr)
    , buttons_(nullptr)
    , xpm_(nullptr)
    , on_close_(nullptr)
    , on_close_arg_(nullptr)
    , focus_prev_(nullptr)
    , box_({ 0, 0, 0, 0 })
    , caption_h_(0)
    , icon_w_(0)
    , icon_h_(0)
    , body_h_(0)
    , wrap_w_(0)
    , button_x_(0)
    , button_y_(0)
    , button_w_(0)
    , button_h_(0)
    , lines_(0U)
    , icon_(ICON_NONE)
    , button_count_(0U)
    , selected_(0U)
    , pressed_(NONE)
    , result_(RESULT_NONE)
    , open_(false)
  {
    xpm_icon_.event_enable(false);
  }


  /**
   * dtor: an open box gives the focus back, the close callback is not called
   */
  ~msgbox()
  {
    if (open_ && has_focus()) {
      *get_focused() = focus_prev_;
    }
  }


  /**
   * Init: draws the box if it is open
   */
  virtual void init() final
  {
    redraw();
  }


  /**
   * Show a message with a built-in icon, an open box is closed first (RESULT_NONE)
   * \param caption Caption (UTF-8), nullptr for none, must stay valid while the box is open
   * \param text Text (UTF-8), wrapped, '\n' breaks a line, nullptr for none, must stay valid while the box is open
   * \param icon ICON_ constant
   * \param buttons Button captions separated by '\n', e.g. "Yes\nNo", nullptr for none, must stay valid while the box is open
   * \param default_button Index of the selected button
   */
  void show(const char* caption, const char* text, std::uint8_t icon = ICON_NONE, const char* buttons = "OK", std::uint8_t default_button = 0U)
  {
    open(caption, text, icon, nullptr, buttons, default_button);
  }


  /**
   * Show a message with a custom icon, an open box is closed first (RESULT_NONE)
   * \param caption Caption (UTF-8), nullptr for none, must stay valid while the box is open
   * \param text Text (UTF-8), wrapped, '\n' breaks a line, nullptr for none, must stay valid while the box is open
   * \param xpm Icon in XPM3 format, nullptr for none, must stay valid while the box is open
   * \param buttons Button captions separated by '\n', e.g. "Yes\nNo", nullptr for none, must stay valid while the box is open
   * \param default_button Index of the selected button
   */
  void show(const char* caption, const char* text, const char** xpm, const char* buttons = "OK", std::uint8_t default_button = 0U)
  {
    open(caption, text, ICON_NONE, xpm, buttons, default_button);
  }


  /**
   * Show or hide the widget, see base::show(). This does not open or close the box: a hidden box draws nothing
   * and gets no event, after show(true) init() draws the box if it is open
   * \param on False to hide the widget
   */
  inline void show(bool on = true)
  {
    base::show(on);
  }


  /**
   * Close the box: the focus goes back, then the close callback is called
   * The box is not erased, the close callback redraws the screen.
   * \param result Result given to the close callback, RESULT_NONE by default
   */
  void close(std::uint8_t result = RESULT_NONE)
  {
    if (!open_) {
      return;
    }
    open_    = false;
    pressed_ = NONE;
    result_  = result;
    if (has_focus()) {
      *get_focused() = focus_prev_;
    }
    focus_prev_ = nullptr;
    if (!!on_close_) {
      on_close_(*this, result, on_close_arg_);
    }
  }


  /**
   * Returns true while the box is shown
   */
  inline bool is_open() const
  {
    return open_;
  }


  /**
   * Returns the result of the last close
   * \return Index of the button, RESULT_NONE for close() or while the box is open
   */
  inline std::uint8_t get_result() const
  {
    return result_;
  }


  /**
   * Returns the selected button
   * \return Index of the selected button
   */
  inline std::uint8_t get_selected() const
  {
    return selected_;
  }


  /**
   * Returns the rect of a button, e.g. for the cursor of a touch demo
   * \param i Index of the button
   * \return The rect of the button of the box shown last
   */
  inline rect_type get_button_rect(std::uint8_t i) const
  {
    const std::int16_t x = static_cast<std::int16_t>(button_x_ + i * (button_w_ + config_.padding));
    return { x, button_y_, static_cast<std::int16_t>(x + button_w_), static_cast<std::int16_t>(button_y_ + button_h_) };
  }


  /**
   * Set the close callback, called after the box is closed
   * \param handler Callback, nullptr for none
   * \param arg Argument passed to the callback
   */
  void set_on_close(on_close_type handler, void* arg = nullptr)
  {
    on_close_     = handler;
    on_close_arg_ = arg;
  }


  /**
   * Enable or disable anti aliasing of the icons and the rounded corners, an open box is redrawn
   * \param enable True to enable anti aliasing
   */
  void anti_aliasing_enable(bool enable = true)
  {
    dc_.anti_aliasing_enable(enable);
    redraw();
  }


  /**
   * Redraw the box if it is open
   */
  void redraw()
  {
    if (!open_ || !config_.font || !visible()) {
      return;
    }
    const std::int16_t bd = (config_.color_border != color::none) ? 1 : 0;
    const std::int16_t p  = config_.padding;

    dc_.present_lock();
    draw_frame();

    // caption
    if (caption_h_ > 0) {
      tc_.set_font(caption_font());
      tc_.set_color(config_.color_caption);
      tc_.out({ static_cast<std::int16_t>(box_.left + bd + p), static_cast<std::int16_t>(box_.top + bd + p / 2) },
              reinterpret_cast<const std::uint8_t*>(caption_));
    }

    // icon, top left of the body
    const std::int16_t body_top = static_cast<std::int16_t>(box_.top + bd + caption_h_ + p);
    const std::int16_t left     = static_cast<std::int16_t>(box_.left + bd + p);
    if (icon_w_ > 0) {
      draw_icon({ left, body_top });
    }

    // text, right of the icon, vertically centered to it
    if (lines_ > 0U) {
      const std::int16_t lh = config_.font->info().ysize;
      std::int16_t w;
      tc_.set_color(config_.color_text);
      wrap({ static_cast<std::int16_t>(left + (icon_w_ > 0 ? icon_w_ + p : 0)),
             static_cast<std::int16_t>(body_top + (body_h_ - static_cast<std::int16_t>(lines_) * lh) / 2) },
           wrap_w_, w, true);
    }

    for (std::uint8_t i = 0U; i < button_count_; ++i) {
      draw_button(i);
    }
    dc_.present_lock(false);
  }


protected:

  /**
   * An open box covers the whole screen, a closed one nothing
   */
  virtual bool is_inside(vertex_type vertex) const final
  {
    (void)vertex;
    return open_;
  }


  /**
   * Touch: down presses a button, up releases it, a tap on a button closes the box
   */
  virtual void on_event(vertex_type vertex, event_type ev) final
  {
    if (!open_) {
      return;
    }
    const std::uint8_t b = button_at(vertex);
    switch (ev) {
      case event_down :
        if (b != NONE) {
          press(b);
        }
        break;
      case event_up :
        press(NONE);
        break;
      case event_tap :
      case event_long_tap :
        if (b != NONE) {
          close(b);
        }
        break;
      default :
        break;
    }
  }


  /**
   * Focus: an open box keeps the focus, NEXT / PREV select a button, ENTER presses it and closes the box
   */
  virtual bool on_focus(event_type ev) final
  {
    if (!open_) {
      return false;                                     // a closed box is not focusable
    }
    if (!has_focus() || (button_count_ == 0U)) {
      return true;                                      // take the focus, a box without buttons takes all events
    }
    switch (ev) {
      case event_next :
      case event_prev : {
        const std::uint8_t old = selected_;
        selected_ = static_cast<std::uint8_t>((ev == event_next) ? (selected_ + 1U) % button_count_
                                                                 : (selected_ + button_count_ - 1U) % button_count_);
        dc_.present_lock();
        draw_button(old);
        draw_button(selected_);
        dc_.present_lock(false);
        break;
      }
      case event_down :
        press(selected_);
        break;
      case event_up :
        press(NONE);
        break;
      default :
        close(selected_);                               // ENTER
        break;
    }
    return true;
  }


private:

  // open the box
  void open(const char* caption, const char* text, std::uint8_t icon, const char** xpm, const char* buttons, std::uint8_t default_button)
  {
    close();
    caption_  = caption;
    text_     = text;
    icon_     = (icon <= ICON_QUESTION) ? icon : static_cast<std::uint8_t>(ICON_NONE);
    xpm_      = xpm;
    buttons_  = buttons;
    pressed_  = NONE;
    result_   = RESULT_NONE;
    button_count_ = 0U;
    if (!!buttons_ && (*buttons_ != 0)) {
      button_count_ = 1U;
      for (const char* p = buttons_; (*p != 0) && (button_count_ < VIC_WIDGET_MSGBOX_BUTTONS); ++p) {
        if (*p == '\n') {
          ++button_count_;
        }
      }
    }
    selected_ = (default_button < button_count_) ? default_button : 0U;
    layout();
    if (!has_focus()) {
      focus_prev_ = *get_focused();
      *get_focused() = this;
    }
    open_ = true;
    redraw();
  }


  // the caption font
  inline const font::font_type& caption_font() const
  {
    return !!config_.font_caption ? *config_.font_caption : *config_.font;
  }


  // compute the box: size from the content, centered on the screen
  void layout()
  {
    box_   = { 0, 0, 0, 0 };
    lines_ = 0U;
    if (!config_.font) {
      return;
    }
    const std::int16_t sw = static_cast<std::int16_t>(dc_.screen_width());
    const std::int16_t sh = static_cast<std::int16_t>(dc_.screen_height());
    const std::int16_t bd = (config_.color_border != color::none) ? 1 : 0;
    const std::int16_t p  = config_.padding;
    const std::int16_t lh = config_.font->info().ysize;
    const std::int16_t max_w   = ((config_.max_width > 0U) && (config_.max_width < static_cast<std::uint16_t>(sw))) ? static_cast<std::int16_t>(config_.max_width) : sw;
    const std::int16_t content = static_cast<std::int16_t>(max_w - 2 * (bd + p));

    // icon
    icon_w_ = 0;
    icon_h_ = 0;
    if (!!xpm_) {
      xpm_size(xpm_[0], icon_w_, icon_h_);
    }
    else if (icon_ != ICON_NONE) {
      icon_w_ = icon_h_ = static_cast<std::int16_t>(2 * lh);
    }
    const std::int16_t icon_space = (icon_w_ > 0) ? static_cast<std::int16_t>(icon_w_ + p) : 0;

    // text
    std::int16_t text_w = 0;
    wrap_w_ = static_cast<std::int16_t>(content - icon_space);
    std::uint16_t lines = wrap({ 0, 0 }, wrap_w_, text_w, false);

    // caption
    rect_type ext;
    std::int16_t caption_w = 0;
    caption_h_ = 0;
    if (!!caption_) {
      tc_.set_font(caption_font());
      tc_.get_extend(ext, reinterpret_cast<const std::uint8_t*>(caption_));
      caption_w  = ext.width();
      caption_h_ = static_cast<std::int16_t>(caption_font().info().ysize + p);
    }

    // buttons, all as wide as the widest caption plus a line height on both sides
    std::int16_t row_w = 0;
    button_w_ = 0;
    button_h_ = 0;
    if (button_count_ > 0U) {
      tc_.set_font(*config_.font);
      char cap[VIC_WIDGET_MSGBOX_LINE_LEN + 1U];
      for (std::uint8_t i = 0U; i < button_count_; ++i) {
        tc_.get_extend(ext, reinterpret_cast<const std::uint8_t*>(button_caption(i, cap)));
        button_w_ = (ext.width() > button_w_) ? ext.width() : button_w_;
      }
      button_w_ = static_cast<std::int16_t>(button_w_ + 2 * lh);
      button_h_ = static_cast<std::int16_t>(lh + p);
      row_w = static_cast<std::int16_t>(button_count_ * button_w_ + (button_count_ - 1) * p);
      if (row_w > content) {
        button_w_ = static_cast<std::int16_t>((content - (button_count_ - 1) * p) / button_count_);
        row_w     = static_cast<std::int16_t>(button_count_ * button_w_ + (button_count_ - 1) * p);
      }
    }

    // width: the widest part
    std::int16_t w = static_cast<std::int16_t>(icon_space + text_w);
    w = (caption_w > w) ? caption_w : w;
    w = (row_w > w) ? row_w : w;
    w = (w > content) ? content : w;
    w = static_cast<std::int16_t>(w + 2 * (bd + p));

    // height: caption, body and button row, the text lines which don't fit on the screen are dropped
    const std::int16_t fixed = static_cast<std::int16_t>(2 * bd + caption_h_ + 2 * p + (button_count_ > 0U ? button_h_ + p : 0));
    if ((lh > 0) && (fixed + static_cast<std::int32_t>(lines) * lh > sh)) {
      const std::int16_t fit = static_cast<std::int16_t>((sh - fixed) / lh);
      lines = static_cast<std::uint16_t>(fit > 0 ? fit : 0);
    }
    lines_  = lines;
    body_h_ = static_cast<std::int16_t>(lines * lh);
    body_h_ = (icon_h_ > body_h_) ? icon_h_ : body_h_;
    const std::int16_t h = static_cast<std::int16_t>(fixed + body_h_);

    box_.left   = static_cast<std::int16_t>((sw - w) / 2);
    box_.top    = static_cast<std::int16_t>((sh - h) / 2);
    box_.right  = static_cast<std::int16_t>(box_.left + w);
    box_.bottom = static_cast<std::int16_t>(box_.top + h);
    button_x_   = static_cast<std::int16_t>(box_.left + (w - row_w) / 2);
    button_y_   = static_cast<std::int16_t>(box_.bottom - bd - p - button_h_);
  }


  // the box with the caption bar and the border
  void draw_frame()
  {
    const rect_type& b = box_;
    if (caption_h_ == 0) {
      dc_.set_color(config_.color_bg);
      dc_.box(b, config_.radius);
    }
    else {
      // caption bar with the upper and body with the lower rounded corners, every corner is drawn once over the
      // screen: the lower corners of the bar and the upper ones of the lower body part are covered by the body
      const std::int16_t cb = static_cast<std::int16_t>(b.top + (config_.color_border != color::none ? 1 : 0) + caption_h_);
      std::int16_t r = config_.radius;
      r = (r > cb - b.top) ? static_cast<std::int16_t>(cb - b.top) : r;
      r = (r > (b.bottom - cb) / 2) ? static_cast<std::int16_t>((b.bottom - cb) / 2) : r;
      dc_.set_color(config_.color_caption_bg);
      dc_.box({ b.left, b.top, b.right, static_cast<std::int16_t>(cb + r) }, static_cast<std::uint16_t>(r));
      dc_.set_color(config_.color_bg);
      dc_.box({ b.left, cb, b.right, static_cast<std::int16_t>(b.bottom - r) });
      if (r > 0) {
        dc_.box({ b.left, static_cast<std::int16_t>(b.bottom - 2 * r), b.right, b.bottom }, static_cast<std::uint16_t>(r));
      }
    }
    if (config_.color_border != color::none) {
      dc_.set_color(config_.color_border);
      dc_.rectangle(b, config_.radius);
    }
  }


  // the icon at the given left/top corner
  void draw_icon(vertex_type o)
  {
    if (!!xpm_) {
      xpm_icon_.render_xpm(o, xpm_);
      return;
    }
    const std::int16_t r  = static_cast<std::int16_t>((icon_w_ - 1) / 2);   // disc radius, the icon is 2r + 1 wide
    const std::int16_t s  = static_cast<std::int16_t>(2 * r);
    const std::int16_t st = static_cast<std::int16_t>(icon_w_ < 20 ? 1 : ((icon_w_ / 8) | 1));   // odd glyph stroke width
    const std::int16_t hs = static_cast<std::int16_t>(st / 2);
    const std::int16_t gap = static_cast<std::int16_t>(hs > 0 ? hs : 1);   // gap between a dot and a bar
    const vertex_type  c  = { static_cast<std::int16_t>(o.x + r), static_cast<std::int16_t>(o.y + r) };

    dc_.present_lock();
    dc_.set_color(config_.color_icon != color::none ? config_.color_icon : standard_color());
    if (icon_ == ICON_WARNING) {
      dc_.triangle_solid({ c.x, o.y }, { o.x, static_cast<std::int16_t>(o.y + s) }, { static_cast<std::int16_t>(o.x + s), static_cast<std::int16_t>(o.y + s) });
    }
    else {
      dc_.disc(c, static_cast<std::uint16_t>(r));
    }

    // the glyph in the box color
    dc_.set_color(config_.color_bg);
    switch (icon_) {
      case ICON_INFO : {
        const vertex_type dp = { c.x, static_cast<std::int16_t>(c.y - r / 2) };
        dot(dp, hs);
        dc_.box({ static_cast<std::int16_t>(c.x - hs), static_cast<std::int16_t>(dp.y + hs + 1 + gap),
                  static_cast<std::int16_t>(c.x + hs + 1), static_cast<std::int16_t>(c.y + (2 * r) / 3 + 1) });
        break;
      }
      case ICON_WARNING : {
        const vertex_type dp = { c.x, static_cast<std::int16_t>(o.y + (3 * s) / 4 + hs + 1) };
        dc_.box({ static_cast<std::int16_t>(c.x - hs), static_cast<std::int16_t>(o.y + (2 * s) / 5),
                  static_cast<std::int16_t>(c.x + hs + 1), static_cast<std::int16_t>(dp.y - hs - gap) });
        dot(dp, hs);
        break;
      }
      case ICON_ERROR : {
        const std::int16_t k = static_cast<std::int16_t>(r / 2);
        dc_.set_pen_width(static_cast<std::uint16_t>(st));
        dc_.line({ static_cast<std::int16_t>(c.x - k), static_cast<std::int16_t>(c.y - k) }, { static_cast<std::int16_t>(c.x + k), static_cast<std::int16_t>(c.y + k) });
        dc_.line({ static_cast<std::int16_t>(c.x - k), static_cast<std::int16_t>(c.y + k) }, { static_cast<std::int16_t>(c.x + k), static_cast<std::int16_t>(c.y - k) });
        dc_.set_pen_width(1U);
        break;
      }
      case ICON_QUESTION : {
        // the hook is a ring from its bottom over the top to the lower left, a bit thinner than the stem, which
        // hangs at its bottom, the dot below, the glyph is symmetric to the center
        // (the slanted end of the hook: a horizontal end through the pixel centers leaves a half covered row)
        const std::int16_t ro = static_cast<std::int16_t>((2 * r) / 5);
        const std::int16_t rt = static_cast<std::int16_t>(st > 1 ? (4 * st) / 5 : 1);
        const std::int16_t ri = static_cast<std::int16_t>(ro > rt ? ro - rt : 0);
        const vertex_type  hc = { c.x, static_cast<std::int16_t>(c.y - (2 * r) / 3 + ro) };
        const vertex_type  dp = { c.x, static_cast<std::int16_t>(c.y + (2 * r) / 3 - hs) };
        dc_.sector(hc, static_cast<std::uint16_t>(ri), static_cast<std::uint16_t>(ro), 270U, 560U);
        dc_.box({ static_cast<std::int16_t>(c.x - hs), static_cast<std::int16_t>(hc.y + ri),
                  static_cast<std::int16_t>(c.x + hs + 1), static_cast<std::int16_t>(dp.y - hs - gap) });
        dot(dp, hs);
        break;
      }
      default :
        break;
    }
    dc_.present_lock(false);
  }


  // a dot of a glyph: a disc, a square for a radius up to 1 (a disc of radius 1 is a plus)
  void dot(vertex_type c, std::int16_t radius)
  {
    if (radius > 1) {
      dc_.disc(c, static_cast<std::uint16_t>(radius));
      return;
    }
    dc_.box({ static_cast<std::int16_t>(c.x - radius), static_cast<std::int16_t>(c.y - radius),
              static_cast<std::int16_t>(c.x + radius + 1), static_cast<std::int16_t>(c.y + radius + 1) });
  }


  // standard color of the icon
  color::value_type standard_color() const
  {
    switch (icon_) {
      case ICON_WARNING : return 0xFFFFB300U;    // amber
      case ICON_ERROR   : return 0xFFE53935U;    // red
      default           : return 0xFF1E88E5U;    // blue
    }
  }


  // the button at the vertex, NONE for none
  std::uint8_t button_at(vertex_type vertex) const
  {
    for (std::uint8_t i = 0U; i < button_count_; ++i) {
      if (get_button_rect(i).contain(vertex)) {
        return i;
      }
    }
    return NONE;
  }


  // press a button, NONE releases the pressed one, only the changed buttons are drawn
  void press(std::uint8_t b)
  {
    if (b == pressed_) {
      return;
    }
    const std::uint8_t old = pressed_;
    pressed_ = b;
    dc_.present_lock();
    draw_button(old);
    draw_button(b);
    dc_.present_lock(false);
  }


  // draw a button: pressed, selected (inverted) or normal
  void draw_button(std::uint8_t i)
  {
    if (i >= button_count_) {
      return;
    }
    const rect_type r = get_button_rect(i);
    const bool      sel = (i == selected_) && (i != pressed_);
    dc_.present_lock();
    dc_.set_color((i == pressed_) ? config_.color_button_pressed : (sel ? config_.color_text : config_.color_button));
    dc_.box(r, config_.radius);
    if (config_.color_border != color::none) {
      dc_.set_color(config_.color_border);
      dc_.rectangle(r, config_.radius);
    }
    char cap[VIC_WIDGET_MSGBOX_LINE_LEN + 1U];
    rect_type ext;
    tc_.set_font(*config_.font);
    tc_.set_color(sel ? config_.color_button : config_.color_text);
    tc_.get_extend(ext, reinterpret_cast<const std::uint8_t*>(button_caption(i, cap)));
    tc_.out({ static_cast<std::int16_t>(r.left + (r.width() - ext.width()) / 2), static_cast<std::int16_t>(r.top + (r.height() - ext.height()) / 2) },
            reinterpret_cast<const std::uint8_t*>(cap));
    dc_.present_lock(false);
  }


  // copy the caption of button i into buf
  const char* button_caption(std::uint8_t i, char* buf) const
  {
    const char* p = buttons_;
    for (; (i > 0U) && (*p != 0); ++p) {
      if (*p == '\n') {
        --i;
      }
    }
    std::size_t n = 0U;
    for (; (p[n] != 0) && (p[n] != '\n') && (n < VIC_WIDGET_MSGBOX_LINE_LEN); ++n) {
      buf[n] = p[n];
    }
    buf[n] = 0;
    return buf;
  }


  /**
   * Wrap the text to the width: measure it or draw the first lines_ lines
   * \param pos Left/top of the first line (draw)
   * \param width Maximum line width
   * \param widest Returns the width of the widest line
   * \param draw True to draw the lines
   * \return Number of lines
   */
  std::uint16_t wrap(vertex_type pos, std::int16_t width, std::int16_t& widest, bool draw)
  {
    widest = 0;
    if (!text_) {
      return 0U;
    }
    tc_.set_font(*config_.font);
    std::uint16_t n = 0U;
    char line[VIC_WIDGET_MSGBOX_LINE_LEN + 1U];
    std::size_t line_len = 0U;
    const char* p = text_;
    for (;;) {
      // end of text or explicit line break: flush the line
      if ((*p == 0) || (*p == '\n')) {
        line[line_len] = 0;
        flush(line, pos, n, widest, draw);
        line_len = 0U;
        if (*p == 0) {
          break;
        }
        ++p;
        continue;
      }
      // next word including the trailing spaces
      const char* w = p;
      while ((*p != 0) && (*p != ' ') && (*p != '\n')) { ++p; }
      while (*p == ' ') { ++p; }
      std::size_t word_len = static_cast<std::size_t>(p - w);
      word_len = (word_len > VIC_WIDGET_MSGBOX_LINE_LEN) ? VIC_WIDGET_MSGBOX_LINE_LEN : word_len;
      if (line_len + word_len > VIC_WIDGET_MSGBOX_LINE_LEN) {
        line[line_len] = 0;
        flush(line, pos, n, widest, draw);
        line_len = 0U;
      }
      // does the line still fit with the word? if not, the word starts the next line
      for (std::size_t i = 0U; i < word_len; ++i) {
        line[line_len + i] = w[i];
      }
      line[line_len + word_len] = 0;
      rect_type ext;
      tc_.get_extend(ext, reinterpret_cast<const std::uint8_t*>(line));
      if ((ext.width() > width) && (line_len > 0U)) {
        line[line_len] = 0;
        flush(line, pos, n, widest, draw);
        for (std::size_t i = 0U; i < word_len; ++i) {
          line[i] = w[i];
        }
        line_len = word_len;
      }
      else {
        line_len += word_len;
      }
    }
    return n;
  }


  // a wrapped line: trim the trailing spaces, measure it and draw it if it is one of the first lines_ lines
  void flush(char* line, vertex_type pos, std::uint16_t& n, std::int16_t& widest, bool draw)
  {
    std::size_t len = 0U;
    while (line[len] != 0) { ++len; }
    while ((len > 0U) && (line[len - 1U] == ' ')) { line[--len] = 0; }
    rect_type ext;
    tc_.get_extend(ext, reinterpret_cast<const std::uint8_t*>(line));
    widest = (ext.width() > widest) ? ext.width() : widest;
    if (draw && (n < lines_)) {
      tc_.out({ pos.x, static_cast<std::int16_t>(pos.y + n * config_.font->info().ysize) }, reinterpret_cast<const std::uint8_t*>(line));
    }
    ++n;
  }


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
};


} // namespace widget
} // namespace vic

#endif  // _VIC_WIDGET_MSGBOX_H_
