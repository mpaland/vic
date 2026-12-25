///////////////////////////////////////////////////////////////////////////////
// vic unit tests - the canvas widget: place() and show(), the draw handler and the view
///////////////////////////////////////////////////////////////////////////////

#include "vic_test.h"
#include "helpers.h"
#include "io_stub.h"
#include "widget_place.h"

#include "widget/canvas.h"
#include "head/memory.h"

using namespace vic;


namespace {

typedef head::memory<200U, 120U> canvas_head_type;

// a canvas drawing which fills its design area up to the edges
void canvas_draw(widget::canvas& widget, dc& context, const layout::view& v, void* arg)
{
  (void)widget;
  if (!!arg) {
    ++*static_cast<unsigned*>(arg);
  }
  context.set_color(color::red);
  context.box({ v.x(0), v.y(0), v.x(100), v.y(50) });
  context.set_color(color::green);
  context.line({ v.x(0), v.y(0) }, { static_cast<std::int16_t>(v.x(100) - 1), static_cast<std::int16_t>(v.y(50) - 1) });
}

struct canvas_exercise {
  void operator()(widget::canvas& c) const
  {
    c.redraw();
  }
};

} // namespace


TEST_CASE(widget_canvas_place)
{
  canvas_head_type h;
  unsigned calls = 0U;
  const widget::canvas::config_type cfg = { { 0, 0, 40, 20 }, 100, 50, 6U, color::black, color::gray };
  widget::canvas c(h, cfg);
  c.set_draw_handler(canvas_draw, &calls);
  CHECK_PLACE(h, c, (rect_type{ 7, 5, 31, 17 }), (rect_type{ 20, 30, 180, 100 }), canvas_exercise());
  CHECK_PLACE_TINY(h, c, true, canvas_exercise());

  // the handler is not called while the widget is hidden
  c.place({ 7, 5, 31, 17 });
  c.show(false);
  calls = 0U;
  c.init();
  c.redraw();
  CHECK_EQ(calls, 0U);
  c.show(true);
  c.init();
  CHECK_EQ(calls, 1U);

  // the view: the design area of 100 x 50 inside the border, one scale, centered
  c.place({ 10, 10, 112, 112 });                // inside the border: 100 x 100, the drawing takes 100 x 50 of it
  const layout::view v = c.view();
  CHECK_EQ(v.rect().left, 11);
  CHECK_EQ(v.rect().right, 111);
  CHECK_EQ(v.rect().top, 36);
  CHECK_EQ(v.rect().bottom, 86);
  CHECK_EQ(v.x(50), 61);
  CHECK_EQ(v.y(25), 61);
  CHECK_EQ(v.len(10), 10);

  // without a design size one unit is one pixel
  const widget::canvas::config_type plain_cfg = { { 20, 30, 60, 50 }, 0, 0, 0U, color::none, color::none };
  widget::canvas plain(h, plain_cfg);
  const layout::view pv = plain.view();
  CHECK_EQ(pv.x(0), 20);
  CHECK_EQ(pv.y(0), 30);
  CHECK_EQ(pv.x(40), 60);
  CHECK_EQ(pv.y(20), 50);
  CHECK_EQ(pv.len(7), 7);
}
