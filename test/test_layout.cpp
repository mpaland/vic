///////////////////////////////////////////////////////////////////////////////
// vic unit tests - layout engine (layout.h), at run time
///////////////////////////////////////////////////////////////////////////////

#include "vic_test.h"
#include "layout.h"
#include "layout_designs.h"

using namespace vic;


namespace {

enum { A, B, C, D, E, F, G, BOX, BOX2 };

bool rect_is(const rect_type& r, std::int16_t left, std::int16_t top, std::int16_t right, std::int16_t bottom)
{
  if ((r.left == left) && (r.top == top) && (r.right == right) && (r.bottom == bottom)) {
    return true;
  }
  std::printf("    rect is { %d, %d, %d, %d }, expected { %d, %d, %d, %d }\n", static_cast<int>(r.left), static_cast<int>(r.top),
              static_cast<int>(r.right), static_cast<int>(r.bottom), static_cast<int>(left), static_cast<int>(top),
              static_cast<int>(right), static_cast<int>(bottom));
  return false;
}

bool overlap(const rect_type& a, const rect_type& b)
{
  return (a.left < b.right) && (b.left < a.right) && (a.top < b.bottom) && (b.top < a.bottom);
}

// a stand-in for a widget: place() and show() as every widget has them
struct fake_widget {
  bool      visible;
  unsigned  placed;
  rect_type rect;
  fake_widget() : visible(true), placed(0U), rect() { rect.clear(); }
  void show(bool on)               { visible = on; }
  void place(const rect_type& r)   { rect = r; ++placed; }
};

// a stand-in for a drawing context
struct fake_dc {
  unsigned  count;
  rect_type last;
  fake_dc() : count(0U), last() { last.clear(); }
  void rectangle(const rect_type& r) { last = r; ++count; }
};

} // namespace


TEST_CASE(layout_units_to_pixels)
{
  // 127 pixels per inch: one unit (0.2 mm) is one pixel
  CHECK_EQ(layout::design<1>(100, 100).px(12), 12);
  CHECK_EQ(layout::design<1>(100, 100, 127U).px(12), 12);
  CHECK_EQ(layout::design<1>(100, 100, 254U).px(12), 24);
  CHECK_EQ(layout::design<1>(100, 100, 261U).px(12), 25);     // 24.66
  CHECK_EQ(layout::design<1>(100, 100, 247U).px(12), 23);     // 23.34
  CHECK_EQ(layout::design<1>(100, 100, 133U).px(12), 13);     // 12.57
  CHECK_EQ(layout::design<1>(100, 100, 128U).px(12), 12);     // 12.09
  CHECK_EQ(layout::design<1>(100, 100, 64U).px(12), 6);       // 6.05
  CHECK_EQ(layout::design<1>(100, 100, 190U).px(1), 1);       // 1.496 rounds down
  CHECK_EQ(layout::design<1>(100, 100, 191U).px(1), 2);       // 1.504 rounds up
  // a size above 0 never rounds to 0
  CHECK_EQ(layout::design<1>(100, 100, 30U).px(1), 1);
  CHECK_EQ(layout::design<1>(100, 100, 1U).px(1), 1);
  CHECK_EQ(layout::design<1>(100, 100, 254U).px(0), 0);
  CHECK_EQ(layout::design<1>(100, 100, 254U).px(-5), 0);
  // a density of 0 is taken as the default
  CHECK_EQ(layout::design<1>(100, 100, 0U).px(12), 12);
  // large values do not wrap
  CHECK_EQ(layout::design<1>(100, 100, 600U).px(32000), 32767);
}


TEST_CASE(layout_density)
{
  CHECK_EQ(layout::density(172U, 320U, 147U), 247U);
  CHECK_EQ(layout::density(320U, 172U, 147U), 247U);
  CHECK_EQ(layout::density(240U, 240U, 130U), 261U);
  CHECK_EQ(layout::density(320U, 240U, 200U), 200U);
  CHECK_EQ(layout::density(480U, 272U, 430U), 128U);
  CHECK_EQ(layout::density(800U, 480U, 700U), 133U);
  CHECK_EQ(layout::density(300U, 400U, 100U), 500U);          // a 3-4-5 triangle
  CHECK_EQ(layout::density(1U, 1U, 100U), 1U);                // 1.41
  CHECK_EQ(layout::density(65535U, 65535U, 10000U), 927U);    // no overflow
  CHECK_EQ(layout::density(480U, 272U, 0U), 127U);            // no diagonal: the default
  for (std::size_t i = 0U; i < 9U; ++i) {
    const layout_designs::board_type& b = layout_designs::boards[i];
    CHECK_EQ(layout::density(static_cast<std::uint16_t>(b.width), static_cast<std::uint16_t>(b.height), b.diagonal), b.density);
  }
}


TEST_CASE(layout_required_parts)
{
  // the screen is a column: parts top to bottom, each one as wide as the screen and as high as its minimum
  layout::design<4> ui(100, 100);
  ui.add(A, 60, 20);
  ui.add(B, 80, 30);
  ui.add(C, 10, 10);
  ui.apply();
  CHECK(ui.fits());
  CHECK(ui.shown(A) && ui.shown(B) && ui.shown(C));
  CHECK(!ui.shown(D));
  CHECK(!ui.shown(layout::no_id));
  CHECK(rect_is(ui.rect(A), 0,  0, 100, 20));
  CHECK(rect_is(ui.rect(B), 0, 20, 100, 50));
  CHECK(rect_is(ui.rect(C), 0, 50, 100, 60));
  CHECK(rect_is(ui.rect(D), 0, 0, 0, 0));
  CHECK_EQ(ui.need_width(), 80);
  CHECK_EQ(ui.need_height(), 60);
  CHECK_EQ(ui.size(), 3U);

  // margin and gap
  layout::design<4> m(100, 100);
  m.margin(5);
  m.gap(3);
  m.add(A, 60, 20);
  m.add(B, 80, 30);
  m.apply();
  CHECK(m.fits());
  CHECK(rect_is(m.rect(A), 5,  5, 95, 25));
  CHECK(rect_is(m.rect(B), 5, 28, 95, 58));
  CHECK_EQ(m.need_width(), 90);
  CHECK_EQ(m.need_height(), 63);

  // a row
  layout::design<4> r(100, 50);
  r.gap(2);
  r.row();
    r.add(A, 30, 20);
    r.add(B, 40, 30);
  r.end();
  r.apply();
  CHECK(r.fits());
  CHECK(rect_is(r.rect(A),  0, 0, 30, 30));      // across the row a part gets the size of the row
  CHECK(rect_is(r.rect(B), 32, 0, 72, 30));

  // apply() a second time changes nothing
  r.apply();
  CHECK(rect_is(r.rect(B), 32, 0, 72, 30));

  // nothing is shown before apply()
  layout::design<4> n(100, 100);
  n.add(A, 10, 10);
  CHECK(!n.shown(A));
  CHECK(!n.fits());
}


TEST_CASE(layout_optional_order)
{
  // optional parts come in the order of their numbers, not in the order of the design
  layout::design<6> ui(100, 100);
  ui.add(A, 100, 40);
  ui.add(B, 100, 40).optional(3);     // 110: does not fit any more
  ui.add(C, 100, 30).optional(1);     // 70: fits
  ui.add(D, 100, 30).optional(2);     // 100: fits
  ui.apply();
  CHECK(ui.fits());
  CHECK(ui.shown(A) && ui.shown(C) && ui.shown(D));
  CHECK(!ui.shown(B));
  CHECK(rect_is(ui.rect(A), 0,  0, 100,  40));
  CHECK(rect_is(ui.rect(C), 0, 40, 100,  70));
  CHECK(rect_is(ui.rect(D), 0, 70, 100, 100));

  // the other way round: B has the lower number now, D does not fit
  layout::design<6> o(100, 100);
  o.add(A, 100, 40);
  o.add(B, 100, 40).optional(1);
  o.add(C, 100, 30).optional(3);
  o.add(D, 100, 30).optional(2);
  o.apply();
  CHECK(o.shown(A) && o.shown(B));
  CHECK(!o.shown(C) && !o.shown(D));
}


TEST_CASE(layout_optional_skip)
{
  // a part which does not fit is left out, the next number gets its try
  layout::design<6> ui(100, 100);
  ui.add(A, 100, 40);
  ui.add(B, 100, 30).optional(1);     // 70
  ui.add(C, 100, 40).optional(2);     // 110: left out
  ui.add(D, 100, 30).optional(3);     // 100: comes
  ui.add(E, 100, 1).optional(4);      // 101: left out
  ui.apply();
  CHECK(ui.shown(A) && ui.shown(B) && ui.shown(D));
  CHECK(!ui.shown(C) && !ui.shown(E));
  CHECK(rect_is(ui.rect(D), 0, 70, 100, 100));

  // too wide counts as well
  layout::design<6> w(100, 100);
  w.add(A, 100, 40);
  w.add(B, 101, 10).optional(1);
  w.add(C, 100, 10).optional(2);
  w.apply();
  CHECK(!w.shown(B));
  CHECK(w.shown(C));
}


TEST_CASE(layout_optional_same_number)
{
  // parts with the same number come together or not at all
  layout::design<6> ui(100, 100);
  ui.add(A, 100, 40);
  ui.add(B, 100, 30).optional(1);     // alone it would fit
  ui.add(C, 100, 40).optional(1);     // together 110
  ui.add(D, 100, 30).optional(2);
  ui.apply();
  CHECK(ui.shown(A) && ui.shown(D));
  CHECK(!ui.shown(B) && !ui.shown(C));
  CHECK(rect_is(ui.rect(D), 0, 40, 100, 70));

  layout::design<6> t(100, 100);
  t.add(A, 100, 40);
  t.add(B, 100, 30).optional(1);
  t.add(C, 100, 30).optional(1);
  t.apply();
  CHECK(t.shown(B) && t.shown(C));
}


TEST_CASE(layout_optional_box)
{
  // an optional box comes or goes as a whole with its required parts
  layout::design<8> ui(100, 100);
  ui.add(A, 100, 40);
  ui.row(BOX).optional(1);
    ui.add(B, 40, 30);
    ui.add(C, 40, 50);
    ui.add(D, 30, 50).optional(2);    // 110 wide: does not fit
  ui.end();
  ui.apply();
  CHECK(ui.shown(BOX) && ui.shown(B) && ui.shown(C));
  CHECK(!ui.shown(D));
  CHECK(rect_is(ui.rect(BOX), 0, 40, 100, 90));
  CHECK(rect_is(ui.rect(B),   0, 40,  40, 90));
  CHECK(rect_is(ui.rect(C),  40, 40,  80, 90));

  // the box does not fit: none of its parts comes, also not the small one
  layout::design<8> n(100, 80);
  n.add(A, 100, 40);
  n.row(BOX).optional(1);
    n.add(B, 40, 30);
    n.add(C, 40, 50);
  n.end();
  n.add(D, 100, 10).optional(2);
  n.apply();
  CHECK(!n.shown(BOX) && !n.shown(B) && !n.shown(C));
  CHECK(n.shown(D));

  // a part in an optional box has at least the number of its box: C (1) waits for its box (3)
  layout::design<8> k(100, 100);
  k.add(A, 100, 40);
  k.add(B, 100, 50).optional(2);
  k.row(BOX).optional(3);
    k.add(C, 40, 20).optional(1);
  k.end();
  k.apply();
  CHECK(k.shown(B));
  CHECK(!k.shown(C) && !k.shown(BOX));
}


TEST_CASE(layout_empty_box)
{
  // a box without a shown part vanishes with its gap
  layout::design<8> ui(100, 100);
  ui.gap(10);
  ui.add(A, 100, 20);
  ui.row(BOX);
    ui.add(B, 100, 200).optional(1);
  ui.end();
  ui.add(C, 100, 20);
  ui.apply();
  CHECK(ui.fits());
  CHECK(!ui.shown(B) && !ui.shown(BOX));
  CHECK(rect_is(ui.rect(C), 0, 30, 100, 50));     // one gap, not two
  CHECK_EQ(ui.need_height(), 50);

  // with its part it is there
  layout::design<8> w(100, 100);
  w.gap(10);
  w.add(A, 100, 20);
  w.row(BOX);
    w.add(B, 100, 20).optional(1);
  w.end();
  w.add(C, 100, 20);
  w.apply();
  CHECK(w.shown(B) && w.shown(BOX));
  CHECK(rect_is(w.rect(C), 0, 60, 100, 80));

  // a box with no part at all
  layout::design<8> e(100, 100);
  e.gap(10);
  e.add(A, 100, 20);
  e.column(BOX).grow();
  e.end();
  e.add(C, 100, 20);
  e.apply();
  CHECK(!e.shown(BOX));
  CHECK(rect_is(e.rect(C), 0, 30, 100, 50));

  // a design without a part fits and shows nothing
  layout::design<2> z(100, 100);
  z.apply();
  CHECK(z.fits());
  CHECK_EQ(z.size(), 0U);
}


TEST_CASE(layout_grow)
{
  // spare room goes to the parts with grow(), in the ratio of their shares
  layout::design<6> ui(300, 50);
  ui.row();
    ui.add(A, 50, 20).grow();
    ui.add(B, 50, 20).grow(2);
    ui.add(C, 50, 20);
  ui.end();
  ui.apply();
  CHECK(rect_is(ui.rect(A),   0, 0, 100, 20));
  CHECK(rect_is(ui.rect(B), 100, 0, 250, 20));
  CHECK(rect_is(ui.rect(C), 250, 0, 300, 20));

  // without grow() the room stays empty at the end
  layout::design<6> n(300, 50);
  n.row();
    n.add(A, 50, 20);
    n.add(B, 50, 20);
  n.end();
  n.apply();
  CHECK(rect_is(n.rect(A),  0, 0,  50, 20));
  CHECK(rect_is(n.rect(B), 50, 0, 100, 20));

  // a rest which can not be divided: no pixel is lost, the parts fill the row
  layout::design<6> o(100, 50);
  o.row();
    o.add(A, 10, 20).grow();
    o.add(B, 10, 20).grow();
    o.add(C, 10, 20).grow();
  o.end();
  o.apply();
  CHECK_EQ(o.rect(A).left, 0);
  CHECK_EQ(o.rect(A).right, o.rect(B).left);
  CHECK_EQ(o.rect(B).right, o.rect(C).left);
  CHECK_EQ(o.rect(C).right, 100);
  CHECK(o.rect(A).width() >= 33);
  CHECK(o.rect(C).width() <= 34);

  // a box which grows hands the room on to its parts
  layout::design<6> g(100, 200);
  g.add(A, 100, 20);
  g.column(BOX).grow();
    g.add(B, 100, 20).grow();
    g.add(C, 100, 20);
  g.end();
  g.apply();
  CHECK(rect_is(g.rect(BOX), 0,  20, 100, 200));
  CHECK(rect_is(g.rect(B),   0,  20, 100, 180));
  CHECK(rect_is(g.rect(C),   0, 180, 100, 200));
}


TEST_CASE(layout_most_and_space)
{
  // a part does not grow beyond its highest size, the others take the rest
  layout::design<6> ui(300, 50);
  ui.row();
    ui.add(A, 50, 20).grow().most(70, 0);
    ui.add(B, 50, 20).grow();
    ui.add(C, 50, 20);
  ui.end();
  ui.apply();
  CHECK(rect_is(ui.rect(A),   0, 0,  70, 20));
  CHECK(rect_is(ui.rect(B),  70, 0, 250, 20));
  CHECK(rect_is(ui.rect(C), 250, 0, 300, 20));

  // across the box a part with a highest size is centered
  layout::design<6> c(100, 100);
  c.add(A, 20, 20).most(60, 0);
  c.add(B, 20, 20);
  c.apply();
  CHECK(rect_is(c.rect(A), 20,  0,  80, 20));
  CHECK(rect_is(c.rect(B),  0, 20, 100, 40));

  // both directions: a part which grows up to a square of 50, centered across
  layout::design<6> s(200, 100);
  s.add(A, 20, 20).grow().most(50, 50);
  s.apply();
  CHECK(rect_is(s.rect(A), 75, 0, 125, 50));

  // a highest size below the minimum is the minimum
  layout::design<6> l(100, 100);
  l.add(A, 40, 20).most(10, 0);
  l.apply();
  CHECK(rect_is(l.rect(A), 30, 0, 70, 20));

  // space() pushes parts apart
  layout::design<6> p(300, 50);
  p.row();
    p.add(A, 50, 20);
    p.space().grow();
    p.add(B, 50, 20);
  p.end();
  p.apply();
  CHECK(rect_is(p.rect(A),   0, 0,  50, 20));
  CHECK(rect_is(p.rect(B), 250, 0, 300, 20));

  // pad(): room between the edge of a box and its parts
  layout::design<6> d(100, 100);
  d.column(BOX).pad(6).grow();
    d.add(A, 20, 20).grow();
  d.end();
  d.apply();
  CHECK(rect_is(d.rect(BOX), 0, 0, 100, 100));
  CHECK(rect_is(d.rect(A),   6, 6,  94,  94));
  CHECK_EQ(d.need_width(), 32);
}


TEST_CASE(layout_auto_row)
{
  // landscape: width >= height
  for (int turn = 0; turn < 3; ++turn) {
    const std::int16_t w = (turn == 0) ? 300 : ((turn == 1) ? 100 : 200);
    const std::int16_t h = (turn == 0) ? 100 : ((turn == 1) ? 300 : 200);
    const bool landscape = (w >= h);
    layout::design<8> ui(w, h);
    ui.auto_row().grow();
      ui.add(A, 50, 50);
      ui.add(B, 50, 50);
    ui.end();
    ui.auto_column();
      ui.add(C, 20, 20);
      ui.add(D, 20, 20);
    ui.end();
    ui.apply();
    CHECK(ui.fits());
    if (landscape) {
      CHECK_EQ(ui.rect(B).left, 50);          // side by side
      CHECK_EQ(ui.rect(B).top, 0);
      CHECK_EQ(ui.rect(D).left, 0);           // stacked
      CHECK_EQ(ui.rect(D).top, ui.rect(C).bottom);
    }
    else {
      CHECK_EQ(ui.rect(B).left, 0);           // stacked
      CHECK_EQ(ui.rect(B).top, 50);
      CHECK_EQ(ui.rect(D).left, 20);          // side by side
      CHECK_EQ(ui.rect(D).top, ui.rect(C).top);
    }
  }
}


TEST_CASE(layout_tight)
{
  // the required parts do not fit: the part with a least size shrinks, no optional part comes, text keeps its size
  layout::design<6> ui(100, 100);
  ui.add(A, 100, 120).least(50, 50).grow();     // a dial
  ui.add(B, 100, 20);                           // a text
  ui.add(C, 100, 5).optional(1);                // would fit beside the shrunk dial, but stays out
  ui.apply();
  CHECK(ui.fits());
  CHECK(!ui.shown(C));
  CHECK(rect_is(ui.rect(A), 0,  0, 100,  80));
  CHECK(rect_is(ui.rect(B), 0, 80, 100, 100));
  CHECK_EQ(ui.need_height(), 70);
  CHECK_EQ(ui.need_width(), 100);

  // two parts shrink in the ratio of what each can give: A 40 of 60, B 20 of 60
  layout::design<6> t(100, 90);
  t.add(A, 100, 60).least(100, 20);
  t.add(B, 100, 60).least(100, 40);
  t.apply();
  CHECK(t.fits());
  CHECK(rect_is(t.rect(A), 0,  0, 100, 40));
  CHECK(rect_is(t.rect(B), 0, 40, 100, 90));

  // exactly the least sizes
  layout::design<6> e(100, 60);
  e.add(A, 100, 60).least(100, 20);
  e.add(B, 100, 60).least(100, 40);
  e.apply();
  CHECK(e.fits());
  CHECK(rect_is(e.rect(A), 0,  0, 100, 20));
  CHECK(rect_is(e.rect(B), 0, 20, 100, 60));

  // one pixel less: the design does not fit, need_height() says what is missing
  layout::design<6> f(100, 59);
  f.add(A, 100, 60).least(100, 20);
  f.add(B, 100, 60).least(100, 40);
  f.apply();
  CHECK(!f.fits());
  CHECK_EQ(f.need_height(), 60);
  CHECK(f.shown(A) && f.shown(B));              // the required parts are still placed, as well as it goes

  // a part without a least size does not shrink
  layout::design<6> n(100, 100);
  n.add(A, 100, 120);
  n.apply();
  CHECK(!n.fits());
  CHECK_EQ(n.need_height(), 120);

  // too wide
  layout::design<6> w(100, 100);
  w.add(A, 120, 20).least(80, 20);
  w.add(B, 101, 20);
  w.apply();
  CHECK(!w.fits());
  CHECK_EQ(w.need_width(), 101);

  // a least size above the minimum is the minimum
  layout::design<6> l(100, 100);
  l.add(A, 100, 120).least(200, 200);
  l.apply();
  CHECK(!l.fits());
  CHECK_EQ(l.need_height(), 120);

  // in a box: the box shrinks by what its parts can give
  layout::design<8> b(100, 100);
  b.column(BOX);
    b.add(A, 100, 100).least(40, 40);
    b.add(B, 100, 20);
  b.end();
  b.add(C, 100, 20);
  b.apply();
  CHECK(b.fits());
  CHECK(rect_is(b.rect(BOX), 0,  0, 100,  80));
  CHECK(rect_is(b.rect(A),   0,  0, 100,  60));
  CHECK(rect_is(b.rect(B),   0, 60, 100,  80));
  CHECK(rect_is(b.rect(C),   0, 80, 100, 100));
  CHECK_EQ(b.need_height(), 80);
}


TEST_CASE(layout_when)
{
  for (int on = 0; on < 2; ++on) {
    const bool touch = (on == 1);
    layout::design<8> ui(100, 100);
    ui.add(A, 100, 20);
    ui.add(B, 100, 20).when(touch);                 // a required part
    ui.add(C, 100, 20).optional(1).when(touch);     // an optional part
    ui.row(BOX).when(touch);                        // a box
      ui.add(D, 50, 20);
      ui.add(E, 50, 20).optional(2);
    ui.end();
    ui.add(F, 100, 20);
    ui.apply();
    CHECK(ui.fits());
    CHECK(ui.shown(A) && ui.shown(F));
    CHECK_EQ(ui.shown(B), touch);
    CHECK_EQ(ui.shown(C), touch);
    CHECK_EQ(ui.shown(BOX), touch);
    CHECK_EQ(ui.shown(D), touch);
    CHECK_EQ(ui.shown(E), touch);
    CHECK_EQ(ui.rect(F).top, touch ? 80 : 20);      // a part which is not there takes no room
    CHECK_EQ(ui.need_height(), touch ? 80 : 40);
  }

  // two conditions: both must hold
  layout::design<4> t(100, 100);
  t.add(A, 10, 10).when(true).when(false);
  t.add(B, 10, 10).when(false).when(true);
  t.add(C, 10, 10).when(true).when(true);
  t.apply();
  CHECK(!t.shown(A) && !t.shown(B));
  CHECK(t.shown(C));
}


TEST_CASE(layout_pixels)
{
  // 254 pixels per inch: one unit is two pixels, a part in pixels keeps its numbers
  layout::design<6> ui(400, 200, 254U);
  ui.margin(5);
  ui.gap(3);
  ui.row();
    ui.add(A, 50, 20);
    ui.add(B, 50, 20).pixels();
    ui.add(C, 1, 1);
  ui.end();
  ui.apply();
  CHECK(rect_is(ui.rect(A),  10, 10, 110, 50));
  CHECK(rect_is(ui.rect(B), 116, 10, 166, 50));
  CHECK(rect_is(ui.rect(C), 172, 10, 174, 50));

  // least() and most() of a part in pixels are pixels too
  layout::design<6> p(100, 100, 254U);
  p.add(A, 20, 20).pixels().grow().most(40, 30);
  p.apply();
  CHECK(rect_is(p.rect(A), 30, 0, 70, 30));

  // a low density: a size of one unit is still one pixel, the part is there
  layout::design<6> l(100, 100, 40U);
  l.gap(1);
  l.add(A, 1, 1);
  l.add(B, 1, 1);
  l.apply();
  CHECK(rect_is(l.rect(A), 0, 0, 100, 1));
  CHECK(rect_is(l.rect(B), 0, 2, 100, 3));

  // the same design at three densities: the parts keep their size in units
  const std::uint16_t dens[3] = { 127U, 254U, 381U };
  for (std::size_t i = 0U; i < 3U; ++i) {
    const std::int16_t f = static_cast<std::int16_t>(i + 1U);
    layout::design<6> d(static_cast<std::int16_t>(200 * f), static_cast<std::int16_t>(100 * f), dens[i]);
    d.margin(4);
    d.gap(2);
    d.add(A, 60, 12);
    d.add(B, 60, 30).grow();
    d.apply();
    CHECK(rect_is(d.rect(A), static_cast<std::int16_t>(4 * f), static_cast<std::int16_t>(4 * f),
                  static_cast<std::int16_t>(196 * f), static_cast<std::int16_t>(16 * f)));
    CHECK(rect_is(d.rect(B), static_cast<std::int16_t>(4 * f), static_cast<std::int16_t>(18 * f),
                  static_cast<std::int16_t>(196 * f), static_cast<std::int16_t>(96 * f)));
  }
}


TEST_CASE(layout_area)
{
  // a design for a part of the screen: the rects are in screen coordinates
  const rect_type area = { 100, 50, 300, 250 };
  layout::design<6> ui(area);
  ui.margin(10);
  ui.add(A, 50, 20);
  ui.add(B, 50, 20).grow();
  ui.apply();
  CHECK(ui.fits());
  CHECK(rect_is(ui.rect(A), 110, 60, 290,  80));
  CHECK(rect_is(ui.rect(B), 110, 80, 290, 240));

  // with a density
  layout::design<6> d(area, 254U);
  d.margin(10);
  d.add(A, 50, 20).grow();
  d.apply();
  CHECK(rect_is(d.rect(A), 120, 70, 280, 230));

  // the area is too small
  const rect_type narrow = { 100, 50, 140, 250 };
  layout::design<6> n(narrow);
  n.add(A, 50, 20);
  n.apply();
  CHECK(!n.fits());
  CHECK_EQ(n.need_width(), 50);
}


TEST_CASE(layout_too_many_parts)
{
  // at run time the parts beyond N are dropped, fits() is false
  layout::design<2> ui(100, 100);
  ui.add(A, 10, 10);
  ui.add(B, 10, 10);
  ui.add(C, 10, 10).optional(1).grow();     // the settings of a dropped part go nowhere
  ui.row(BOX);                              // a dropped box, its end() must not close the screen
    ui.add(D, 10, 10);
  ui.end();
  ui.apply();
  CHECK(!ui.fits());
  CHECK(ui.shown(A) && ui.shown(B));
  CHECK(!ui.shown(C) && !ui.shown(D) && !ui.shown(BOX));
  CHECK_EQ(ui.size(), 2U);

  // exactly N parts are fine
  layout::design<2> ok(100, 100);
  ok.add(A, 10, 10);
  ok.add(B, 10, 10);
  ok.apply();
  CHECK(ok.fits());

  // an end() too many
  layout::design<4> e(100, 100);
  e.row();
    e.add(A, 10, 10);
  e.end();
  e.end();
  e.apply();
  CHECK(!e.fits());
}


TEST_CASE(layout_pick)
{
  // the first child with which the design still fits
  for (int wide = 0; wide < 2; ++wide) {
    layout::design<8> ui(static_cast<std::int16_t>(wide ? 400 : 300), 50);
    ui.row();
      ui.pick(BOX);
        ui.add(A, 200, 20);      // the long variant
        ui.add(B,  60, 20);      // the short one
      ui.end();
      ui.add(C, 150, 20);
    ui.end();
    ui.apply();
    CHECK(ui.fits());
    CHECK_EQ(ui.shown(A), wide == 1);
    CHECK_EQ(ui.shown(B), wide == 0);
    CHECK(rect_is(ui.rect(BOX), 0, 0, static_cast<std::int16_t>(wide ? 200 : 60), 20));
    CHECK(rect_is(ui.rect(static_cast<std::uint8_t>(wide ? A : B)), 0, 0, static_cast<std::int16_t>(wide ? 200 : 60), 20));
    CHECK_EQ(ui.rect(C).left, wide ? 200 : 60);
  }

  // none fits: the last child
  layout::design<8> n(100, 50);
  n.pick();
    n.add(A, 200, 20);
    n.add(B, 150, 20);
    n.add(C, 120, 20);
  n.end();
  n.apply();
  CHECK(!n.fits());
  CHECK(!n.shown(A) && !n.shown(B));
  CHECK(n.shown(C));
  CHECK_EQ(n.need_width(), 120);

  // three children, the middle one fits
  layout::design<8> m(160, 50);
  m.pick();
    m.add(A, 200, 20);
    m.add(B, 150, 20);
    m.add(C, 120, 20);
  m.end();
  m.apply();
  CHECK(m.fits());
  CHECK(m.shown(B));
  CHECK(!m.shown(A) && !m.shown(C));

  // a child which is not there (when) is no candidate
  layout::design<8> w(400, 50);
  w.pick();
    w.add(A, 200, 20).when(false);
    w.add(B, 150, 20);
    w.add(C, 120, 20);
  w.end();
  w.apply();
  CHECK(w.shown(B));
  CHECK(!w.shown(A));

  // a required pick box is settled before the optional parts: the long variant costs D its place
  layout::design<8> o(300, 50);
  o.row();
    o.add(C, 50, 20);
    o.pick();
      o.add(A, 200, 20);
      o.add(B,  60, 20);
    o.end();
    o.add(D, 100, 20).optional(1);
  o.end();
  o.apply();
  CHECK(o.shown(A));
  CHECK(!o.shown(D));

  // a pick box with a number comes at its turn, D (1) is there first, so the short variant is taken
  layout::design<8> r(300, 50);
  r.row();
    r.add(C, 50, 20);
    r.pick(BOX).optional(2);
      r.add(A, 200, 20);
      r.add(B,  60, 20);
    r.end();
    r.add(D, 100, 20).optional(1);
  r.end();
  r.apply();
  CHECK(r.shown(D));
  CHECK(r.shown(BOX) && r.shown(B));
  CHECK(!r.shown(A));

  // a pick box with a number which does not fit with any child does not come
  layout::design<8> x(100, 50);
  x.row();
    x.add(C, 50, 20);
    x.pick(BOX).optional(1);
      x.add(A, 200, 20);
      x.add(B,  60, 20);
    x.end();
  x.end();
  x.apply();
  CHECK(x.fits());
  CHECK(!x.shown(BOX) && !x.shown(A) && !x.shown(B));

  // two pick boxes: the first one is settled first
  layout::design<8> t(300, 50);
  t.row();
    t.pick();
      t.add(A, 200, 20);
      t.add(B,  50, 20);
    t.end();
    t.pick();
      t.add(C, 200, 20);
      t.add(D,  50, 20);
    t.end();
  t.end();
  t.apply();
  CHECK(t.fits());
  CHECK(t.shown(A) && t.shown(D));
  CHECK(!t.shown(B) && !t.shown(C));

  // a child can be a box
  layout::design<8> b(300, 50);
  b.pick();
    b.row(BOX);
      b.add(A, 200, 20);
      b.add(B, 200, 20);
    b.end();
    b.add(C, 100, 20);
  b.end();
  b.apply();
  CHECK(b.shown(C));
  CHECK(!b.shown(BOX) && !b.shown(A) && !b.shown(B));
}


TEST_CASE(layout_grid)
{
  // as many columns and rows of the tile size as fit
  layout::design<4> ui(300, 200);
  ui.grid(G, 60, 40).grow();
  ui.apply();
  CHECK(ui.fits());
  CHECK(rect_is(ui.rect(G), 0, 0, 300, 200));
  CHECK_EQ(ui.columns(G), 5U);
  CHECK_EQ(ui.rows(G), 5U);
  CHECK_EQ(ui.tiles(G), 25U);
  CHECK(rect_is(ui.tile(G, 0U),    0,   0,  60,  40));
  CHECK(rect_is(ui.tile(G, 4U),  240,   0, 300,  40));
  CHECK(rect_is(ui.tile(G, 5U),    0,  40,  60,  80));
  CHECK(rect_is(ui.tile(G, 24U), 240, 160, 300, 200));
  CHECK(rect_is(ui.tile(G, 25U),   0,   0,   0,   0));      // an index beyond tiles()
  CHECK(rect_is(ui.tile(G, 60000U), 0,  0,   0,   0));

  // with a gap, and room which is left: the tiles share the box equally, no overlap, inside the box
  const std::int16_t widths[4] = { 300, 240, 175, 61 };
  for (std::size_t n = 0U; n < 4U; ++n) {
    layout::design<4> g(static_cast<std::int16_t>(widths[n] + 10), 210);
    g.margin(5);
    g.gap(10);
    g.grid(G, 60, 40).grow();
    g.apply();
    CHECK(g.fits());
    const std::uint16_t columns = g.columns(G);
    const std::uint16_t rows    = g.rows(G);
    CHECK_EQ(columns, static_cast<std::uint16_t>((widths[n] + 10) / 70));
    CHECK_EQ(rows, 4U);
    CHECK_EQ(g.tiles(G), static_cast<std::uint16_t>(columns * rows));
    const rect_type box = g.rect(G);
    for (std::uint16_t i = 0U; i < g.tiles(G); ++i) {
      const rect_type t = g.tile(G, i);
      CHECK((t.left >= box.left) && (t.right <= box.right) && (t.top >= box.top) && (t.bottom <= box.bottom));
      CHECK(t.width() >= 60);
      CHECK(t.height() >= 40);
      CHECK(t.width()  - g.tile(G, 0U).width()  <= 1);
      CHECK(g.tile(G, 0U).width() - t.width()   <= 1);
      CHECK(t.height() - g.tile(G, 0U).height() <= 1);
      CHECK(g.tile(G, 0U).height() - t.height() <= 1);
      if ((i % columns) != 0U) {
        CHECK_EQ(t.left - g.tile(G, static_cast<std::uint16_t>(i - 1U)).right, 10);     // the gap
        CHECK_EQ(t.top, g.tile(G, static_cast<std::uint16_t>(i - 1U)).top);
      }
      else {
        CHECK_EQ(t.left, box.left);
      }
      if (i >= columns) {
        CHECK_EQ(static_cast<int>(t.top - g.tile(G, static_cast<std::uint16_t>(i - columns)).bottom), 10);
      }
      if ((i % columns) == static_cast<std::uint16_t>(columns - 1U)) {
        CHECK_EQ(t.right, box.right);
      }
      for (std::uint16_t k = 0U; k < i; ++k) {
        CHECK(!overlap(t, g.tile(G, k)));
      }
    }
    CHECK_EQ(g.tile(G, static_cast<std::uint16_t>(g.tiles(G) - 1U)).bottom, box.bottom);
  }

  // the fewest columns and rows are the minimum of the grid
  layout::design<4> m(300, 200);
  m.gap(10);
  m.grid(G, 60, 40, 2U, 3U);
  m.add(A, 10, 10);
  m.apply();
  CHECK(m.fits());
  CHECK(rect_is(m.rect(G), 0, 0, 300, 140));      // as wide as the screen, as high as three rows and two gaps
  CHECK_EQ(m.columns(G), 4U);
  CHECK_EQ(m.rows(G), 3U);
  CHECK_EQ(m.need_width(), 130);
  CHECK_EQ(m.need_height(), 160);

  // a grid does not shrink below its fewest tiles
  layout::design<4> s(100, 200);
  s.grid(G, 60, 40, 2U, 1U);
  s.apply();
  CHECK(!s.fits());
  CHECK_EQ(s.need_width(), 120);

  // an optional grid which does not fit: no tiles
  layout::design<4> o(100, 200);
  o.add(A, 10, 10);
  o.grid(G, 60, 40, 2U, 1U).optional(1);
  o.apply();
  CHECK(o.fits());
  CHECK(!o.shown(G));
  CHECK_EQ(o.tiles(G), 0U);
  CHECK_EQ(o.columns(G), 0U);
  CHECK(rect_is(o.tile(G, 0U), 0, 0, 0, 0));

  // the tile functions of a part which is no grid
  CHECK_EQ(o.tiles(A), 0U);
  CHECK(rect_is(o.tile(A, 0U), 0, 0, 0, 0));

  // tiles in units at a higher density, tiles in pixels
  layout::design<4> d(300, 200, 254U);
  d.grid(G, 60, 40).grow();
  d.apply();
  CHECK_EQ(d.columns(G), 2U);
  CHECK_EQ(d.rows(G), 2U);
  layout::design<4> p(300, 200, 254U);
  p.grid(G, 60, 40).pixels().grow();
  p.apply();
  CHECK_EQ(p.columns(G), 5U);
  CHECK_EQ(p.rows(G), 5U);
}


TEST_CASE(layout_place_widget)
{
  layout::design<4> ui(100, 100);
  ui.add(A, 100, 40);
  ui.add(B, 100, 200).optional(1);
  ui.apply();

  // a shown part: the widget is shown and placed
  fake_widget a;
  a.visible = false;
  layout::place(ui, A, a);
  CHECK(a.visible);
  CHECK_EQ(a.placed, 1U);
  CHECK(rect_is(a.rect, 0, 0, 100, 40));

  // a part which is not shown: the widget is hidden and keeps its place
  fake_widget b;
  layout::place(ui, B, b);
  CHECK(!b.visible);
  CHECK_EQ(b.placed, 0U);

  // an id which is not in the design
  fake_widget c;
  layout::place(ui, C, c);
  CHECK(!c.visible);
  CHECK_EQ(c.placed, 0U);
}


TEST_CASE(layout_outline)
{
  layout::design<8> ui(100, 100);
  ui.add(A, 100, 20);
  ui.row(BOX);
    ui.add(B, 50, 20);
    ui.space().grow();
    ui.add(C, 50, 200).optional(1);
  ui.end();
  ui.apply();
  fake_dc context;
  layout::outline(ui, context);
  CHECK_EQ(context.count, 3U);          // A, the box and B: not the space, not the part which is left out
  CHECK(rect_is(context.last, 0, 20, 50, 40));
}


TEST_CASE(layout_view)
{
  // a wide box: the height sets the scale, the drawing is centered
  const layout::view w({ 0, 0, 200, 100 }, 100, 100);
  CHECK(rect_is(w.rect(), 50, 0, 150, 100));
  CHECK_EQ(w.x(0), 50);
  CHECK_EQ(w.x(100), 150);
  CHECK_EQ(w.x(50), 100);
  CHECK_EQ(w.y(0), 0);
  CHECK_EQ(w.y(50), 50);
  CHECK_EQ(w.len(10), 10);
  CHECK_EQ(w.len(0), 0);
  CHECK_EQ(w.len(100), 100);

  // a tall box: the width sets the scale
  const layout::view t({ 10, 20, 110, 220 }, 100, 50);
  CHECK(rect_is(t.rect(), 10, 95, 110, 145));
  CHECK_EQ(t.x(50), 60);
  CHECK_EQ(t.y(25), 120);
  CHECK_EQ(t.y(50), 145);

  // one scale for both directions: twice the size
  const layout::view d({ 0, 0, 256, 300 }, 128, 128);
  CHECK(rect_is(d.rect(), 0, 22, 256, 278));
  CHECK_EQ(d.x(62), 124);
  CHECK_EQ(d.y(66), 22 + 132);
  CHECK_EQ(d.len(48), 96);
  CHECK_EQ(d.len(3), 6);

  // scaled down: a length above 0 stays at least 1, values are rounded
  const layout::view s({ 0, 0, 10, 10 }, 100, 100);
  CHECK_EQ(s.len(1), 1);
  CHECK_EQ(s.len(4), 1);
  CHECK_EQ(s.len(15), 2);
  CHECK_EQ(s.len(100), 10);
  CHECK_EQ(s.x(14), 1);
  CHECK_EQ(s.x(16), 2);

  // a place outside of the drawing
  CHECK_EQ(w.x(-10), 40);
  CHECK_EQ(w.y(-10), -10);

  // an empty box, a design size of 0
  const layout::view e({ 5, 5, 5, 5 }, 100, 100);
  CHECK_EQ(e.x(50), 5);
  CHECK_EQ(e.len(50), 1);
  const layout::view z({ 0, 0, 100, 100 }, 0, 0);
  CHECK_EQ(z.x(1), 100);

  // the view of a part
  layout::design<4> ui(200, 100);
  ui.add(A, 50, 50).grow();
  ui.apply();
  const layout::view v = ui.view(A, 128, 128);
  CHECK(rect_is(v.rect(), 50, 0, 150, 100));
  // of a part which is not shown: an empty view
  CHECK(rect_is(ui.view(B, 128, 128).rect(), 0, 0, 0, 0));
}


TEST_CASE(layout_boards_weather)
{
  for (std::size_t i = 0U; i < 9U; ++i) {
    const layout_designs::board_type& b = layout_designs::boards[i];
    const layout::design<24> page = layout_designs::weather_design(b.width, b.height, b.density);
    const bool ok = page.fits() &&
                    (page.px(12) == b.text) &&
                    (page.shown(layout_designs::TEMP_DIAL)) &&
                    (page.shown(layout_designs::LIGHT_DIAL) == (b.gauges >= 2U)) &&
                    (page.shown(layout_designs::BARO_DIAL)  == (b.gauges >= 3U)) &&
                    (layout_designs::side(page.rect(layout_designs::TEMP_DIAL))  == b.dial[0]) &&
                    (layout_designs::side(page.rect(layout_designs::LIGHT_DIAL)) == b.dial[1]) &&
                    (layout_designs::side(page.rect(layout_designs::BARO_DIAL))  == b.dial[2]) &&
                    (layout_designs::weather_mask(page) == b.weather) &&
                    page.shown(layout_designs::CREDIT) && page.shown(layout_designs::TEMP_VALUE);
    if (!CHECK(ok)) {
      std::printf("    board %s: text %d, dials %d %d %d, mask 0x%02X\n", b.name, static_cast<int>(page.px(12)),
                  static_cast<int>(layout_designs::side(page.rect(layout_designs::TEMP_DIAL))),
                  static_cast<int>(layout_designs::side(page.rect(layout_designs::LIGHT_DIAL))),
                  static_cast<int>(layout_designs::side(page.rect(layout_designs::BARO_DIAL))),
                  static_cast<unsigned>(layout_designs::weather_mask(page)));
    }
  }
}


TEST_CASE(layout_boards_player)
{
  const std::uint32_t all     = (static_cast<std::uint32_t>(1U) << layout_designs::PLAYER_PARTS) - 1U;
  const std::uint32_t buttons = LAYOUT_BIT(layout_designs::PREV) | LAYOUT_BIT(layout_designs::PLAY) | LAYOUT_BIT(layout_designs::NEXT);
  for (std::size_t i = 0U; i < 9U; ++i) {
    const layout_designs::board_type& b = layout_designs::boards[i];
    const layout::design<20> page = layout_designs::player_design(b.width, b.height, b.density, true);
    CHECK(page.fits());
    if (!CHECK_EQ(layout_designs::player_mask(page), all & ~b.player_gone)) {
      std::printf("    board %s\n", b.name);
    }
    // without touch the buttons are gone on every board
    const layout::design<20> keys = layout_designs::player_design(b.width, b.height, b.density, false);
    CHECK(keys.fits());
    CHECK_EQ(layout_designs::player_mask(keys) & buttons, 0U);
  }
}


TEST_CASE(layout_sweep)
{
  // every screen size and density: the shown parts are inside the screen, they do not overlap, a design which
  // fits shows its required parts, and a part which is shown has at least its minimum size where nothing is tight
  static const std::uint16_t dens[5] = { 64U, 127U, 180U, 254U, 400U };
  unsigned fit = 0U, tight = 0U;
  for (std::int16_t w = 40; w <= 1000; w = static_cast<std::int16_t>(w + 37)) {
    for (std::int16_t h = 40; h <= 1000; h = static_cast<std::int16_t>(h + 41)) {
      for (std::size_t d = 0U; d < 5U; ++d) {
        const layout::design<24> page = layout_designs::weather_design(w, h, dens[d]);
        const std::int16_t       m    = page.px(4);
        bool ok = true;
        for (std::uint8_t a = 0U; a < layout_designs::WEATHER_PARTS; ++a) {
          if (!page.shown(a)) {
            ok = ok && (page.rect(a).right == 0);
            continue;
          }
          const rect_type r = page.rect(a);
          if (page.fits()) {
            ok = ok && (r.left >= m) && (r.top >= m) && (r.right <= w - m) && (r.bottom <= h - m) && (r.right > r.left) && (r.bottom > r.top);
            for (std::uint8_t k = 0U; k < a; ++k) {
              ok = ok && (!page.shown(k) || !overlap(r, page.rect(k)));
            }
          }
        }
        if (page.fits()) {
          ++fit;
          ok = ok && page.shown(layout_designs::TEMP_DIAL) && page.shown(layout_designs::TEMP_VALUE) && page.shown(layout_designs::CREDIT);
          // the text keeps its size, tight or not
          ok = ok && (page.rect(layout_designs::CREDIT).height() == page.px(10)) && (page.rect(layout_designs::TEMP_VALUE).height() == page.px(12));
          if (layout_designs::side(page.rect(layout_designs::TEMP_DIAL)) < page.px(120)) {
            // tight: the dial is not below its least size, and no optional part is there
            ++tight;
            ok = ok && (layout_designs::side(page.rect(layout_designs::TEMP_DIAL)) >= page.px(50)) &&
                 !page.shown(layout_designs::PLACE) && !page.shown(layout_designs::LIGHT_DIAL) && !page.shown(layout_designs::TEMP_TITLE);
          }
          else {
            ok = ok && (!page.shown(layout_designs::LIGHT_DIAL) || (layout_designs::side(page.rect(layout_designs::LIGHT_DIAL)) >= page.px(120))) &&
                       (!page.shown(layout_designs::BARO_DIAL)  || (layout_designs::side(page.rect(layout_designs::BARO_DIAL))  >= page.px(120))) &&
                       (!page.shown(layout_designs::HOUR1)      || (page.rect(layout_designs::HOUR1).width() >= page.px(40)));
          }
        }
        else {
          ok = ok && ((page.need_width() > w) || (page.need_height() > h));
        }
        if (!ok) {
          CHECK_MSG(ok, "sweep");
          std::printf("    weather design at %d x %d, %u ppi\n", static_cast<int>(w), static_cast<int>(h), static_cast<unsigned>(dens[d]));
          return;
        }
      }
    }
  }
  CHECK(fit > 1000U);
  CHECK(tight > 100U);
}
