///////////////////////////////////////////////////////////////////////////////
// vic unit tests - the contract of place() and show(), which every widget keeps
//
// check_place() runs a widget through it:
// - after place(rect) and init() the widget draws inside the rect only, whatever is done with it
// - the widget is found at the center of the rect and not outside of it
// - after a move nothing is drawn at the old place
// - a hidden widget draws nothing and gets no event
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_TEST_WIDGET_PLACE_H_
#define _VIC_TEST_WIDGET_PLACE_H_

#include "vic_test.h"
#include "helpers.h"

// all test files of the executable must see one configuration of the image decoders, the one of test_widget.cpp:
// every decoder. Include this file before the widget headers
#include "vic_cfg.h"
#undef VICPIC_DISABLE_SUPPORT_JPEG
#undef VICPIC_DISABLE_SUPPORT_PNG
#undef VICPIC_DISABLE_SUPPORT_BMP
#undef VICPIC_DISABLE_SUPPORT_ICO
#undef VICPIC_DISABLE_SUPPORT_GIF

#include "dc.h"
#include "widget/widget.h"


namespace vic_test {

// a color no widget of the tests uses: a pixel with another color was drawn
const vic::color::value_type PLACE_GROUND = 0xFF123457UL;


template<typename Head>
inline void place_ground(Head& head)
{
  vic::dc d(head);
  d.set_color(PLACE_GROUND);
  d.box({ 0, 0, static_cast<std::int16_t>(head.screen_width()), static_cast<std::int16_t>(head.screen_height()) });
}


// number of drawn pixels inside (outside) the rect
template<typename Head>
inline std::size_t place_drawn(const Head& head, const vic::rect_type& rect, bool inside)
{
  std::size_t cnt = 0U;
  for (std::int16_t y = 0; y < static_cast<std::int16_t>(head.screen_height()); ++y) {
    for (std::int16_t x = 0; x < static_cast<std::int16_t>(head.screen_width()); ++x) {
      const bool in = (x >= rect.left) && (x < rect.right) && (y >= rect.top) && (y < rect.bottom);
      if ((in == inside) && (head.pixel({ x, y }) != PLACE_GROUND)) {
        ++cnt;
      }
    }
  }
  return cnt;
}


// the widget found at a vertex, base::find() is a member function
inline vic::widget::base* place_find(vic::widget::base& widget, vic::vertex_type vertex)
{
  return widget.find(vertex);
}


/**
 * The contract of place() and show()
 * \param head A memory head, the widget is the only one which is alive
 * \param widget The widget
 * \param small_rect A small place, the smallest one which makes sense for the widget
 * \param large_rect A large place
 * \param exercise Called with the widget after init(): everything which makes the widget draw, values at both ends
 *                 of their range, texts, events, the focus
 */
template<typename Head, typename Widget, typename Exercise>
inline void check_place(const char* file, int line, Head& head, Widget& widget,
                        const vic::rect_type& small_rect, const vic::rect_type& large_rect, Exercise exercise)
{
  // the small place a second time: after a move nothing of the old place is drawn
  const vic::rect_type rects[3] = { small_rect, large_rect, small_rect };
  for (std::size_t i = 0U; i < 3U; ++i) {
    const vic::rect_type& r = rects[i];
    place_ground(head);
    widget.show(true);
    widget.place(r);
    widget.init();
    exercise(widget);
    const std::size_t outside = place_drawn(head, r, false);
    const std::size_t inside  = place_drawn(head, r, true);
    if (!check(file, line, "no pixel outside of the place", outside == 0U) ||
        !check(file, line, "the widget is drawn in its place", inside > 0U)) {
      std::printf("    place %u: { %d, %d, %d, %d }, %u pixels outside, %u inside\n", static_cast<unsigned>(i),
                  static_cast<int>(r.left), static_cast<int>(r.top), static_cast<int>(r.right), static_cast<int>(r.bottom),
                  static_cast<unsigned>(outside), static_cast<unsigned>(inside));
    }
    const vic::vertex_type center = { static_cast<std::int16_t>((r.left + r.right) / 2), static_cast<std::int16_t>((r.top + r.bottom) / 2) };
    check(file, line, "the widget is found at the center of its place", place_find(widget, center) == &widget);
    check(file, line, "the widget is not found left of its place",
          place_find(widget, { static_cast<std::int16_t>(r.left - 1), center.y }) != &widget);
    check(file, line, "the widget is not found below its place", place_find(widget, { center.x, r.bottom }) != &widget);
  }

  // hidden: no pixel, no event
  const vic::rect_type& r = rects[2];
  const vic::vertex_type center = { static_cast<std::int16_t>((r.left + r.right) / 2), static_cast<std::int16_t>((r.top + r.bottom) / 2) };
  widget.show(false);
  check(file, line, "visible() is false after show(false)", !widget.visible());
  place_ground(head);
  widget.init();
  exercise(widget);
  check(file, line, "a hidden widget draws nothing", (place_drawn(head, r, false) == 0U) && (place_drawn(head, r, true) == 0U));
  check(file, line, "a hidden widget is not found", place_find(widget, center) != &widget);
  check(file, line, "a hidden widget gets no event", vic::widget::base::event(center, vic::widget::event_tap) != &widget);
  check(file, line, "a hidden widget keeps no focus", vic::widget::base::focus(vic::widget::event_next) != &widget);

  // shown again
  widget.show(true);
  check(file, line, "visible() is true after show(true)", widget.visible());
  widget.init();
  check(file, line, "a widget which is shown again is drawn", place_drawn(head, r, true) > 0U);
  check(file, line, "a widget which is shown again stays in its place", place_drawn(head, r, false) == 0U);
}


/**
 * A place which is too small for the widget, down to an empty one: the widget must not hang or crash
 * \param strict True: it must not draw outside of the place either. False for a widget with a text, a text which is
 *               higher than its place is drawn over the edge
 */
template<typename Head, typename Widget, typename Exercise>
inline void check_place_tiny(const char* file, int line, Head& head, Widget& widget, bool strict, Exercise exercise)
{
  const vic::rect_type rects[4] = { { 21, 17, 29, 23 }, { 21, 17, 24, 19 }, { 21, 17, 22, 18 }, { 21, 17, 21, 17 } };
  for (std::size_t i = 0U; i < 4U; ++i) {
    place_ground(head);
    widget.show(true);
    widget.place(rects[i]);
    widget.init();
    exercise(widget);
    if (strict) {
      const std::size_t outside = place_drawn(head, rects[i], false);
      if (!check(file, line, "no pixel outside of a tiny place", outside == 0U)) {
        std::printf("    tiny place %u: %u pixels outside\n", static_cast<unsigned>(i), static_cast<unsigned>(outside));
      }
    }
  }
}


} // namespace vic_test


#define CHECK_PLACE(head, widget, small_rect, large_rect, exercise) \
  vic_test::check_place(__FILE__, __LINE__, (head), (widget), (small_rect), (large_rect), (exercise))

#define CHECK_PLACE_TINY(head, widget, strict, exercise) \
  vic_test::check_place_tiny(__FILE__, __LINE__, (head), (widget), (strict), (exercise))


#endif  // _VIC_TEST_WIDGET_PLACE_H_
