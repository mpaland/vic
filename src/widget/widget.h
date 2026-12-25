///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2014-2017, PALANDesign Hannover, Germany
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
// \brief Base class for complex widgets like gauges, buttons, progress bars,
//        checkboxes, switches, etc.
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_WIDGET_H_
#define _VIC_WIDGET_H_

#include "../tc.h"


namespace vic {
namespace widget {


/**
 * Colored value range (band) of a scale, used by the gauge widgets
 * A band covers the values from 'from' (inclusive) to 'to' (exclusive), e.g. { 2500, 2700, color::yellow }
 */
typedef struct tag_band_type {
  std::int16_t      from;     // first value of the band
  std::int16_t      to;       // end value of the band (exclusive)
  color::value_type color;    // band color
} band_type;


/**
 * Input event, e.g. from a touch controller, an encoder button or a mouse, routed by base::event()
 */
typedef enum tag_event_type {
  event_down = 0,   // button / finger down
  event_up,         // button / finger up
  event_tap,        // short tap (down and up)
  event_long_tap,   // long tap
  event_next,       // focus to the next widget / element, see base::focus()
  event_prev        // focus to the previous widget / element, see base::focus()
} event_type;


/**
 * Draw a ring sector from compass angle a0 to a1 (clockwise, 0 is 12 o'clock, a0 < a1)
 * gpr::sector() counts counter clockwise from 3 o'clock, so the compass end angle is the sector start.
 * The sector is half open: the start ray is part of it, the end ray is not, so adjacent sectors tile.
 * \param _dc Drawing context
 * \param center Center of the ring
 * \param ri Inner radius
 * \param ro Outer radius
 * \param a0 Start angle in compass degrees
 * \param a1 End angle in compass degrees
 */
inline void sector_cw(dc& _dc, vertex_type center, std::uint16_t ri, std::uint16_t ro, std::int32_t a0, std::int32_t a1)
{
  const std::int32_t sweep = a1 - a0;
  if (sweep <= 0) {
    return;
  }
  std::int32_t start = (450 - a1) % 360;
  if (start < 0) {
    start += 360;
  }
  _dc.sector(center, ri, ro, static_cast<std::uint16_t>(start), static_cast<std::uint16_t>(start + (sweep > 360 ? 360 : sweep)));
}


/**
 * Erase a ring including the halo of its anti aliased edges (up to two pixels, the sub pixel sampling
 * touches pixels whose center is up to 1.2 pixel outside the shape), used before an anti aliased ring
 * is redrawn, so nothing of the old edge pixels stays (anti aliased pixels blend over the old content)
 * \param _dc Drawing context
 * \param center Center of the ring
 * \param ri Inner radius
 * \param ro Outer radius
 * \param aa True if the ring is drawn anti aliased, false does nothing
 * \param bg Background color, color::none does nothing
 */
inline void erase_edges(dc& _dc, vertex_type center, std::uint16_t ri, std::uint16_t ro, bool aa, color::value_type bg)
{
  if (!aa || (bg == color::none)) {
    return;
  }
  _dc.anti_aliasing_enable(false);
  _dc.set_color(bg);
  _dc.sector(center, static_cast<std::uint16_t>(ri > 1U ? ri - 2U : 0U), static_cast<std::uint16_t>(ro + 2U), 0U, 360U);
  _dc.anti_aliasing_enable(true);
}


/**
 * Map a value of a range to an angle of a scale, rounded to the closest degree
 * \param value Value, must be within the range
 * \param range_lower Lower range limit
 * \param range_upper Upper range limit
 * \param angle_start Angle of range_lower
 * \param angle_end Angle of range_upper
 * \return The angle
 */
inline std::int16_t value_to_angle(std::int16_t value, std::int16_t range_lower, std::int16_t range_upper, std::int16_t angle_start, std::int16_t angle_end)
{
  const std::int32_t range = static_cast<std::int32_t>(range_upper) - range_lower;
  const std::int32_t sweep = static_cast<std::int32_t>(angle_end) - angle_start;
  if (range <= 0) {
    return angle_start;
  }
  return static_cast<std::int16_t>(angle_start + ((static_cast<std::int32_t>(value) - range_lower) * sweep + range / 2) / range);
}


/**
 * Cut a text which is wider than its room and end it with three dots, used by the widgets with a single line of text.
 * Three dots, as the small bitmap fonts have no ellipsis char. If not even the dots fit, fewer dots are taken.
 * \param _tc Text context with the font of the text selected
 * \param text Zero terminated UTF-8 text
 * \param width Room for the text in pixels
 * \param buf Buffer for the cut text
 * \param buf_size Size of the buffer, a longer text is cut to it
 * \return The text itself if it fits (the buffer is not used), else the buffer with the cut text
 */
inline const char* fit_text(tc& _tc, const char* text, std::int16_t width, char* buf, std::size_t buf_size)
{
  rect_type ext;
  _tc.get_extend(ext, reinterpret_cast<const std::uint8_t*>(text));
  if ((ext.width() <= width) || (buf_size < 4U)) {
    return text;
  }
  // take char by char as long as the text with the dots fits
  std::size_t len = 0U;
  for (;;) {
    // the next char, an UTF-8 char is not split. An inline color escape (\aRRGGBB) in front of it goes with it
    std::size_t n = len;
    while (text[n] == '\a') {
      ++n;
      for (std::uint_fast8_t i = 0U; (i < 6U) && (text[n] != 0); ++i) {
        ++n;
      }
    }
    if (text[n] != 0) {
      ++n;
      while ((static_cast<std::uint8_t>(text[n]) & 0xC0U) == 0x80U) {
        ++n;
      }
    }
    if ((n == len) || (n + 4U > buf_size)) {
      break;
    }
    for (std::size_t i = 0U; i < n; ++i) {
      buf[i] = text[i];
    }
    buf[n] = '.'; buf[n + 1U] = '.'; buf[n + 2U] = '.'; buf[n + 3U] = 0;
    _tc.get_extend(ext, reinterpret_cast<const std::uint8_t*>(buf));
    if (ext.width() > width) {
      break;
    }
    len = n;
  }
  for (std::size_t i = 0U; i < len; ++i) {
    buf[i] = text[i];
  }
  // the dots, as many as fit
  std::size_t dots = 3U;
  for (;;) {
    for (std::size_t i = 0U; i < dots; ++i) {
      buf[len + i] = '.';
    }
    buf[len + dots] = 0;
    _tc.get_extend(ext, reinterpret_cast<const std::uint8_t*>(buf));
    if ((ext.width() <= width) || (dots == 0U)) {
      break;
    }
    --dots;
  }
  return buf;
}


/**
 * Scale a pixel value of a widget configuration with the size of the widget, used by place()
 * \param value The value
 * \param to New size
 * \param from Old size
 * \return The scaled value, rounded. A value above 0 stays at least 1
 */
inline std::int32_t scale_value(std::int32_t value, std::int32_t to, std::int32_t from)
{
  if ((from <= 0) || (value <= 0) || (to < 0)) {
    return value;
  }
  const std::int32_t v = (value * to + from / 2) / from;
  return v < 1 ? 1 : v;
}


/**
 * Widget base class
 */
class base
{
public:
  /**
   * Event handler, set with set_event_handler()
   * \param widget The widget which received the event
   * \param vertex Position of the event
   * \param ev The event
   * \param arg The argument given in set_event_handler()
   */
  typedef void (*event_handler_type)(base& widget, vertex_type vertex, event_type ev, void* arg);

protected:
  drv&                head_;            // head instance
  base*               next_;            // next widget in chain
  event_handler_type  event_handler_;   // event handler, nullptr for none
  void*               event_arg_;       // event handler argument
  bool                event_enabled_;   // false: the widget is skipped by event()
  bool                visible_;         // false: the widget is hidden, see show()

public:
  /**
   * ctor
   * \param head Reference to the head instance
   */
  base(drv& head)
    : head_(head)
    , next_(nullptr)
    , event_handler_(nullptr)
    , event_arg_(nullptr)
    , event_enabled_(true)
    , visible_(true)
  {
    // register ctrl
    if (!*get_root()) {
      // set widget as root element
      *get_root() = this;
    }
    else {
      // append widget in the chain
      for (base* b = *get_root(); b != nullptr; b = b->next_) {
        if (!b->next_) {
          b->next_ = this;
          return;
        }
      }
    }
  }


  ~base()
  {
    if (this == *get_focused()) {
      *get_focused() = nullptr;
    }
    // remove widget from list
    if (this == *get_root()) {
      // set as root element
      *get_root() = next_;
    }
    else {
      for (base* b = *get_root(); b != nullptr; b = b->next_) {
        if (this == b->next_) {
          b->next_ = next_;
          return;
        }
      }
    }
  }


  /**
   * Init the widget
   * Initially draw the widget, init structures etc.
   */
  virtual void init(void) = 0;


  /**
   * Find a widget by vertex
   * This can be used to find the according widget if a touch event happend
   * \param vertex Vertex to check
   * \return Pointer to the widget containing the vertex, nullptr if no widget was found
   */
  base* find(vertex_type vertex)
  {
    return find_widget(vertex);
  }


  /**
   * Route an input event to the widget at the given vertex
   * Call this from the touch / mouse / button driver of the application with the position and the
   * event. The widget reacts first (on_event(), e.g. a future button changes its state), then the
   * handler set with set_event_handler() is called. With overlapping widgets the one created last
   * receives the event, as it is drawn on top (e.g. a LED inside a group box).
   * \param vertex Position of the event
   * \param ev The event
   * \return The widget which received the event, nullptr if no widget is at the vertex
   */
  static base* event(vertex_type vertex, event_type ev)
  {
    base* b = find_widget(vertex);
    if (!!b) {
      b->on_event(vertex, ev);
      if (!!b->event_handler_) {
        b->event_handler_(*b, vertex, ev, b->event_arg_);
      }
    }
    return b;
  }


  /**
   * Route a button event to the focused widget, for devices without touch
   * Call this from the button driver: NEXT (and PREV) with event_next (event_prev), ENTER with event_down,
   * event_up and event_tap (event_long_tap for a long press).
   * event_next / event_prev go to the focused widget first (e.g. the next key of a keyboard, a value step of a
   * slider). If it doesn't take them, the focus moves to the next / previous widget of the chain (creation order,
   * wraps around) which accepts it. All other events go to the focused widget. If the focused widget doesn't take
   * an ENTER event (a value widget accepts its value with a tap), the focus moves on to the next widget.
   * The event handler of the focused widget is called for every event it took, with the vertex { -1, -1 }.
   * The two widgets of a focus change are redrawn by init(), they show the focus when has_focus() is true.
   * \param ev The event
   * \return The focused widget, nullptr if there is no focusable widget
   */
  static base* focus(event_type ev)
  {
    base* const f = *get_focused();
    const bool  active = !!f && f->event_enabled_ && f->visible_;   // a disabled widget (e.g. covered by a page) or a hidden one keeps no focus
    if (!active && (ev != event_next) && (ev != event_prev)) {
      return nullptr;
    }
    if (active && f->on_focus(ev)) {
      f->notify(ev);
      return f;
    }
    if (active && (ev != event_next) && (ev != event_prev)) {
      // ENTER not taken: the widget is done, the focus moves on
      f->notify(ev);
      ev = event_next;
    }
    // search the next / previous widget which accepts the focus, the focused one is the last candidate
    *get_focused() = nullptr;
    std::size_t n = 0U;
    for (base* b = *get_root(); b != nullptr; b = b->next_) {
      ++n;
    }
    base* c = f;
    for (; n > 0U; --n) {
      c = (ev == event_prev) ? chain_prev(c) : chain_next(c);
      if (c->event_enabled_ && c->visible_ && c->on_focus(ev)) {
        *get_focused() = c;
        if (active && (f != c)) {
          f->init();      // a disabled widget is not redrawn, it may be covered
        }
        c->init();
        return c;
      }
    }
    // no other widget takes the focus: it stays where it is, a hidden widget loses it
    *get_focused() = (!!f && f->visible_) ? f : nullptr;
    return *get_focused();
  }


  /**
   * Returns true if the widget has the focus, see focus()
   */
  inline bool has_focus() const
  {
    return this == *get_focused();
  }


  /**
   * Set the event handler of the widget, called by event() after the widget processed the event
   * \param handler Handler function, nullptr for none
   * \param arg Argument passed to the handler
   */
  void set_event_handler(event_handler_type handler, void* arg = nullptr)
  {
    event_handler_ = handler;
    event_arg_     = arg;
  }


  /**
   * Enable or disable the event routing to this widget, a disabled widget is transparent for
   * event(), so the widget below it receives the event (e.g. a decoration inside a button)
   * \param enable False to skip the widget in event()
   */
  inline void event_enable(bool enable = true)
  {
    event_enabled_ = enable;
  }


  /**
   * Show or hide the widget. A hidden widget draws nothing, gets no event and no focus. Its values can still be
   * set, they are drawn when it is shown again.
   * The call itself draws nothing: after show(true) call init() to draw the widget, after show(false) the
   * application clears the place of the widget if it is not drawn over anyway.
   * A layout hides the widgets of the parts which a screen has no room for, see layout.h
   * \param on False to hide the widget
   */
  inline void show(bool on = true)
  {
    visible_ = on;
  }


  /**
   * Returns true if the widget is shown, see show()
   */
  inline bool visible() const
  {
    return visible_;
  }


protected:

  /**
   * Check if the given vertex is inside the widget
   * \param vertex Vertex to check
   * \return true if point is inside the widget
   */
  virtual bool is_inside(vertex_type vertex) const = 0;


  /**
   * Event reaction of the widget, called by event() before the event handler, default does nothing
   * \param vertex Position of the event
   * \param ev The event
   */
  virtual void on_event(vertex_type vertex, event_type ev)
  {
    (void)vertex;
    (void)ev;
  }


  /**
   * Focus reaction of the widget, called by focus(), default: the widget is not focusable
   * Without the focus (has_focus() is false) the call asks the widget to take the focus, event_next / event_prev
   * tell the direction it comes from. With the focus the widget processes the event.
   * \param ev The event
   * \return Without the focus: true to take it. With the focus: true if the event was taken, false to pass the
   *         focus on (e.g. event_next at the last key of a keyboard, event_tap of a value widget)
   */
  virtual bool on_focus(event_type ev)
  {
    (void)ev;
    return false;
  }


  /**
   * Call the event handler without a position, e.g. for a focus event or a result like accept / cancel
   * \param ev The event
   */
  inline void notify(event_type ev)
  {
    if (!!event_handler_) {
      event_handler_(*this, { -1, -1 }, ev, event_arg_);
    }
  }


  // find the widget which contains the vertex, the last created one (drawn on top) wins
  static base* find_widget(vertex_type vertex)
  {
    base* found = nullptr;
    for (base* b = *get_root(); b != nullptr; b = b->next_) {
      if (b->event_enabled_ && b->visible_ && b->is_inside(vertex)) {
        found = b;
      }
    }
    return found;
  }


  // get the root of the widget chain
  static inline base** get_root()
  {
    static base* _root = nullptr;
    return &_root;
  }


  // get the focused widget
  static inline base** get_focused()
  {
    static base* _focused = nullptr;
    return &_focused;
  }


private:

  // next widget in the chain, wraps around, the first one for nullptr
  static base* chain_next(const base* b)
  {
    return (!!b && !!b->next_) ? b->next_ : *get_root();
  }


  // previous widget in the chain, wraps around, the last one for nullptr
  static base* chain_prev(const base* b)
  {
    base* p = *get_root();
    if (!p) {
      return nullptr;
    }
    while (!!p->next_ && (p->next_ != b)) {
      p = p->next_;
    }
    return p;
  }



private:
  const base& operator=(const base& rhs) { return rhs; }  // non copyable
};

} // namespace widget
} // namespace vic

#endif  // _VIC_WIDGET_H_
