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
// \brief Layout engine: one screen design for every display
//
// A screen is described once, as an outline of boxes and parts. The engine decides for a given display what stays
// and what goes, and where every part is. It is a pure function of the design, the size of the display and its
// pixel density. With C++14 and constant screen facts the compiler works it out: the result is a constant, and no
// engine code gets into the program.
//
// Usage:
// enum { TITLE, ARTIST, COVER, SEEK };
//
// constexpr vic::layout::design<8> player_design(std::int16_t width, std::int16_t height, std::uint16_t density)
// {
//   vic::layout::design<8> ui(width, height, density);   // the screen: a column, top to bottom
//   ui.margin(4);
//   ui.gap(4);
//   ui.auto_row().grow();                                // a row on a landscape screen, a column on a portrait one
//     ui.add(COVER, 60, 60).optional(2).grow();          // comes second, if there is room
//     ui.column().grow(2);
//       ui.add(TITLE,  80, 16);                          // required
//       ui.add(ARTIST, 80, 13).optional(1);              // comes first, if there is room
//     ui.end();
//   ui.end();
//   ui.add(SEEK, 80, 12);                                // required
//   ui.apply();
//   return ui;
// }
//
// static constexpr vic::layout::design<8> page = player_design(lcd_type::width, lcd_type::height, lcd_type::density);
// static_assert(page.fits(), "the required parts do not fit this screen");
//
// vic::layout::place(page, TITLE, title);                // places the widget if its part is shown, hides it if not
//
// The rules:
// - All sizes are in units of 0.2 mm (127 units per inch). The engine turns them into pixels with the density of
//   the display in pixels per inch. With the default density of 127 one unit is one pixel
// - Every part has a minimum width and height
// - A part is required unless it is marked optional(n). Optional parts come in the order 1, 2, 3 ... as long as
//   everything still fits at its minimum size. A part that does not fit is left out, the next number gets its try.
//   Parts with the same number come together or not at all. A part in an optional box has at least the number of
//   its box
// - Room that is left over goes to the parts marked grow(), in the ratio of their shares
// - If even the required parts do not fit, the parts with a least() size shrink down to it, and no optional part
//   comes. If that is not enough, fits() is false
// - A box needs the sum of its parts plus the gaps along its direction and the largest part across it. A box without
//   a shown part vanishes with its gap
// - pick(): a box which shows one of its children, the first one with which the design still fits, else the last
// - grid(): one part which is cut into equal tiles, as many columns and rows of the tile size as fit
//
// N of design<N> is the highest number of parts and boxes. The engine has no heap, no statics and no float.
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_LAYOUT_H_
#define _VIC_LAYOUT_H_

#include "util.h"

// the engine is constexpr from C++14 on, with C++11 it is plain run time code
#if (defined(__cplusplus) && (__cplusplus >= 201402L)) || (defined(_MSVC_LANG) && (_MSVC_LANG >= 201402L))
  #define VIC_LAYOUT_CONSTEXPR      constexpr
  #define VIC_LAYOUT_HAS_CONSTEXPR  1
#else
  #define VIC_LAYOUT_CONSTEXPR      inline
  #define VIC_LAYOUT_HAS_CONSTEXPR  0
#endif


namespace vic {
namespace layout {


const std::uint8_t  no_id        = 0xFFU;   // a part or box without an id
const std::uint16_t density_unit = 127U;    // units per inch: one unit is 0.2 mm


namespace detail {

// kinds of a node
const std::uint8_t kind_part        = 0U;   // a part: a widget or an area the application draws
const std::uint8_t kind_space       = 1U;   // empty room
const std::uint8_t kind_grid        = 2U;   // one part, cut into equal tiles
const std::uint8_t kind_row         = 3U;   // boxes
const std::uint8_t kind_column      = 4U;
const std::uint8_t kind_auto_row    = 5U;
const std::uint8_t kind_auto_column = 6U;
const std::uint8_t kind_pick        = 7U;

// These two are not constexpr on purpose: a design with more parts than N, or with an end() too many, is no
// constant expression, so the compiler stops there with the name of the function in its message.
// At run time they do nothing, and fits() of the design is false.
inline void too_many_parts() { }
inline void end_without_box() { }

VIC_LAYOUT_CONSTEXPR std::int16_t s16(std::int32_t v)
{
  return static_cast<std::int16_t>(v > 32767 ? 32767 : (v < -32768 ? -32768 : v));
}

VIC_LAYOUT_CONSTEXPR bool is_box(std::uint8_t kind)
{
  return kind >= kind_row;
}

// v * num / den, rounded to the closest, den > 0
VIC_LAYOUT_CONSTEXPR std::int32_t scale(std::int32_t v, std::int32_t num, std::int32_t den)
{
  return (v >= 0) ? ((v * num + den / 2) / den) : -((-v * num + den / 2) / den);
}

} // namespace detail


template<std::size_t N> class design;


/**
 * Pixels per inch of a display out of its size in pixels and its diagonal
 * \param width Width in pixels
 * \param height Height in pixels
 * \param diagonal Diagonal in hundredths of an inch, 147 for a 1.47 inch display
 * \return Pixels per inch, e.g. 247 for density(172, 320, 147)
 */
VIC_LAYOUT_CONSTEXPR std::uint16_t density(std::uint16_t width, std::uint16_t height, std::uint16_t diagonal)
{
  if (diagonal == 0U) {
    return density_unit;
  }
  // pixels of the diagonal, in hundredths: the integer square root
  std::uint64_t rest = (static_cast<std::uint64_t>(width) * width + static_cast<std::uint64_t>(height) * height) * 10000U;
  std::uint64_t root = 0U;
  std::uint64_t bit  = static_cast<std::uint64_t>(1U) << 62U;
  while (bit > rest) {
    bit >>= 2U;
  }
  while (bit != 0U) {
    if (rest >= root + bit) {
      rest -= root + bit;
      root  = (root >> 1U) + bit;
    }
    else {
      root >>= 1U;
    }
    bit >>= 2U;
  }
  return static_cast<std::uint16_t>((root + diagonal / 2U) / diagonal);
}


/**
 * A drawing which scales: maps the coordinates of a drawing, made for an area of design_w x design_h, into a box.
 * The area is fitted into the box with one scale for both directions and centered, so the drawing keeps its shape.
 * Use the result with anything which takes pixels: the dc functions, a widget configuration, an own renderer.
 */
class view
{
  rect_type     rect_;    // where the drawing lands
  std::int16_t  size_;    // design size of the side which sets the scale

public:
  /**
   * ctor
   * \param box The box the drawing gets, in pixels
   * \param design_w Width of the area the drawing is made for, in its own units
   * \param design_h Height of that area
   */
  VIC_LAYOUT_CONSTEXPR view(const rect_type& box, std::int16_t design_w, std::int16_t design_h)
    : rect_{ box.left, box.top, box.right, box.bottom }
    , size_(design_w > 0 ? design_w : static_cast<std::int16_t>(1))
  {
    const std::int32_t dw = design_w > 0 ? design_w : 1;
    const std::int32_t dh = design_h > 0 ? design_h : 1;
    const std::int32_t bw = box.right > box.left ? box.right - box.left : 0;
    const std::int32_t bh = box.bottom > box.top ? box.bottom - box.top : 0;
    if (bw * dh <= bh * dw) {
      // the width sets the scale
      const std::int32_t h = (bw * dh) / dw;
      rect_.top    = detail::s16(box.top + (bh - h) / 2);
      rect_.bottom = detail::s16(rect_.top + h);
    }
    else {
      const std::int32_t w = (bh * dw) / dh;
      rect_.left  = detail::s16(box.left + (bw - w) / 2);
      rect_.right = detail::s16(rect_.left + w);
    }
  }

  /**
   * A place of the drawing as a pixel of the screen
   * \param v X (y) in the units of the drawing
   * \return X (y) in pixels
   */
  VIC_LAYOUT_CONSTEXPR std::int16_t x(std::int16_t v) const
  {
    return detail::s16(rect_.left + detail::scale(v, rect_.right - rect_.left, size_));
  }

  VIC_LAYOUT_CONSTEXPR std::int16_t y(std::int16_t v) const
  {
    return detail::s16(rect_.top + detail::scale(v, rect_.right - rect_.left, size_));
  }

  /**
   * A length of the drawing in pixels: a radius, a pen width, a text height
   * \param v Length in the units of the drawing
   * \return Length in pixels, a length above 0 is at least 1
   */
  VIC_LAYOUT_CONSTEXPR std::int16_t len(std::int16_t v) const
  {
    const std::int32_t l = detail::scale(v, rect_.right - rect_.left, size_);
    return detail::s16(((v > 0) && (l < 1)) ? 1 : l);
  }

  /**
   * \return Where the drawing lands in the box, in pixels
   */
  VIC_LAYOUT_CONSTEXPR rect_type rect() const
  {
    return rect_;
  }
};


/**
 * A part or a box of a design. It is created by the functions of the design, which return it for its settings:
 * ui.add(COVER, 60, 60).optional(2).grow();
 */
class part
{
  template<std::size_t N> friend class design;

  rect_type     rect_;      // result, in pixels
  std::int16_t  min_w_;     // minimum size, a box: what its parts need
  std::int16_t  min_h_;
  std::int16_t  low_w_;     // least size, a grid: the size of a tile
  std::int16_t  low_h_;
  std::int16_t  max_w_;     // highest size, 0 for none
  std::int16_t  max_h_;
  std::uint8_t  id_;
  std::uint8_t  parent_;    // the box it is in
  std::uint8_t  kind_;
  std::uint8_t  order_;     // 0: required, else the number of optional()
  std::uint8_t  share_;     // share of the spare room
  std::uint8_t  pad_;       // a box: room between its edge and its parts, in units
  std::uint8_t  columns_;   // a grid: the fewest columns and rows
  std::uint8_t  rows_;
  std::uint8_t  chosen_;    // a pick box: the child it shows, 0 for none
  std::uint8_t  count_;     // a box: number of its shown parts
  bool          least_;     // least() was given
  bool          pixels_;    // the sizes are pixels
  bool          off_;       // when(false)
  bool          on_;        // it has come
  bool          vis_;       // it has come, and all boxes around it

public:
  VIC_LAYOUT_CONSTEXPR part()
    : rect_{ 0, 0, 0, 0 }
    , min_w_(0)
    , min_h_(0)
    , low_w_(0)
    , low_h_(0)
    , max_w_(0)
    , max_h_(0)
    , id_(no_id)
    , parent_(0U)
    , kind_(detail::kind_part)
    , order_(0U)
    , share_(0U)
    , pad_(0U)
    , columns_(1U)
    , rows_(1U)
    , chosen_(0U)
    , count_(0U)
    , least_(false)
    , pixels_(false)
    , off_(false)
    , on_(false)
    , vis_(false)
  { }

  /**
   * The part is not required. Optional parts come in the order of their numbers, as long as everything fits
   * \param number 1 comes first. Parts with the same number come together or not at all
   */
  VIC_LAYOUT_CONSTEXPR part& optional(std::uint8_t number)
  {
    order_ = number;
    return *this;
  }

  /**
   * The part takes spare room
   * \param share Its share, a part with 2 gets twice the room of a part with 1
   */
  VIC_LAYOUT_CONSTEXPR part& grow(std::uint8_t share = 1U)
  {
    share_ = share;
    return *this;
  }

  /**
   * The part may shrink down to this size where even the required parts do not fit
   */
  VIC_LAYOUT_CONSTEXPR part& least(std::int16_t width, std::int16_t height)
  {
    low_w_ = width;
    low_h_ = height;
    least_ = true;
    return *this;
  }

  /**
   * The part does not get bigger than this size, 0 for no limit. Across the direction of its box it is centered
   */
  VIC_LAYOUT_CONSTEXPR part& most(std::int16_t width, std::int16_t height)
  {
    max_w_ = width;
    max_h_ = height;
    return *this;
  }

  /**
   * The part or box is only there when the condition holds, for a reason other than room: a board with touch,
   * data which is there or not
   */
  VIC_LAYOUT_CONSTEXPR part& when(bool condition)
  {
    off_ = off_ || !condition;
    return *this;
  }

  /**
   * The sizes of this part are pixels, not units: a bitmap font, a picture of a fixed size
   */
  VIC_LAYOUT_CONSTEXPR part& pixels()
  {
    pixels_ = true;
    return *this;
  }

  /**
   * A box: room between its edge and its parts
   * \param units Room in units
   */
  VIC_LAYOUT_CONSTEXPR part& pad(std::uint8_t units)
  {
    pad_ = units;
    return *this;
  }
};


/**
 * The design of a screen
 * \param N The highest number of parts and boxes, up to 250
 */
template<std::size_t N>
class design
{
  static_assert(N <= 250U, "vic::layout::design: up to 250 parts and boxes");

  part          nodes_[N + 2U];   // [0] the screen, [1 .. N] the parts and boxes, [N + 1] takes the settings of a part beyond N
  rect_type     area_;            // the screen, or a part of it, in pixels
  std::uint16_t density_;         // pixels per inch
  std::int16_t  margin_;          // units, in pixels after apply()
  std::int16_t  gap_;
  std::int16_t  need_w_;          // what the required parts need at least, in pixels
  std::int16_t  need_h_;
  std::uint8_t  count_;           // nodes in use, the screen included
  std::uint8_t  open_;            // the open box
  std::uint8_t  lost_;            // open boxes beyond N
  bool          over_;            // more parts than N, or an end() too many
  bool          fits_;
  bool          applied_;

public:
  /**
   * ctor
   * \param width Width of the screen in pixels
   * \param height Height of the screen in pixels
   * \param density Pixels per inch of the display, with 127 one unit is one pixel
   */
  VIC_LAYOUT_CONSTEXPR design(std::int16_t width, std::int16_t height, std::uint16_t density = density_unit)
    : nodes_()
    , area_{ 0, 0, width, height }
    , density_(density > 0U ? density : density_unit)
    , margin_(0)
    , gap_(0)
    , need_w_(0)
    , need_h_(0)
    , count_(1U)
    , open_(0U)
    , lost_(0U)
    , over_(false)
    , fits_(false)
    , applied_(false)
  {
    nodes_[0].kind_ = detail::kind_column;
  }

  /**
   * ctor of a design for a part of the screen: a page above a tab bar, a dialog, the square inside a round display
   * \param area The area in pixels, the results are in screen coordinates
   * \param density Pixels per inch of the display
   */
  VIC_LAYOUT_CONSTEXPR design(const rect_type& area, std::uint16_t density = density_unit)
    : nodes_()
    , area_{ area.left, area.top, area.right, area.bottom }
    , density_(density > 0U ? density : density_unit)
    , margin_(0)
    , gap_(0)
    , need_w_(0)
    , need_h_(0)
    , count_(1U)
    , open_(0U)
    , lost_(0U)
    , over_(false)
    , fits_(false)
    , applied_(false)
  {
    nodes_[0].kind_ = detail::kind_column;
  }


  /////////////////////////////////////////////////////////////////////////////
  // T H E   D E S I G N

  /**
   * Room around the design
   * \param units Room in units
   */
  VIC_LAYOUT_CONSTEXPR void margin(std::int16_t units)
  {
    margin_ = units;
  }

  /**
   * Room between two parts of a box
   * \param units Room in units
   */
  VIC_LAYOUT_CONSTEXPR void gap(std::int16_t units)
  {
    gap_ = units;
  }

  /**
   * A part: a widget, or an area the application draws
   * \param id Id of the part, the results are asked with it
   * \param min_w Minimum width in units
   * \param min_h Minimum height in units
   * \return The part, for its settings
   */
  VIC_LAYOUT_CONSTEXPR part& add(std::uint8_t id, std::int16_t min_w, std::int16_t min_h)
  {
    return node(detail::kind_part, id, min_w, min_h);
  }

  /**
   * Empty room, with grow() it pushes the parts of a box apart
   */
  VIC_LAYOUT_CONSTEXPR part& space()
  {
    return node(detail::kind_space, no_id, 0, 0);
  }

  /**
   * Boxes: the parts which follow up to end() are in the box
   * row() left to right, column() top to bottom
   * auto_row() is a row on a landscape screen and a column on a portrait screen, auto_column() the other way round
   * \param id Id of the box, to ask its rect, e.g. for its backdrop
   */
  VIC_LAYOUT_CONSTEXPR part& row(std::uint8_t id = no_id)
  {
    return node(detail::kind_row, id, 0, 0);
  }

  VIC_LAYOUT_CONSTEXPR part& column(std::uint8_t id = no_id)
  {
    return node(detail::kind_column, id, 0, 0);
  }

  VIC_LAYOUT_CONSTEXPR part& auto_row(std::uint8_t id = no_id)
  {
    return node(detail::kind_auto_row, id, 0, 0);
  }

  VIC_LAYOUT_CONSTEXPR part& auto_column(std::uint8_t id = no_id)
  {
    return node(detail::kind_auto_column, id, 0, 0);
  }

  /**
   * A box which shows one of its children: the first one with which the design still fits, else the last one.
   * optional() of a child has no meaning
   */
  VIC_LAYOUT_CONSTEXPR part& pick(std::uint8_t id = no_id)
  {
    return node(detail::kind_pick, id, 0, 0);
  }

  /**
   * One part which is cut into equal tiles: as many columns and rows of the tile size as fit, see tiles() and tile()
   * \param id Id of the grid
   * \param tile_w Minimum width of a tile in units
   * \param tile_h Minimum height of a tile in units
   * \param columns The fewest columns, they set the minimum size of the grid
   * \param rows The fewest rows
   */
  VIC_LAYOUT_CONSTEXPR part& grid(std::uint8_t id, std::int16_t tile_w, std::int16_t tile_h, std::uint8_t columns = 1U, std::uint8_t rows = 1U)
  {
    part& p = node(detail::kind_grid, id, tile_w, tile_h);
    p.columns_ = columns > 0U ? columns : static_cast<std::uint8_t>(1U);
    p.rows_    = rows > 0U ? rows : static_cast<std::uint8_t>(1U);
    return p;
  }

  /**
   * Close the open box
   */
  VIC_LAYOUT_CONSTEXPR void end()
  {
    if (lost_ > 0U) {
      --lost_;
    }
    else if (open_ == 0U) {
      detail::end_without_box();
      over_ = true;
    }
    else {
      open_ = nodes_[open_].parent_;
    }
  }

  /**
   * Decide what stays and where everything goes. Call it once, after the last part
   */
  VIC_LAYOUT_CONSTEXPR void apply()
  {
    if (applied_) {
      return;
    }
    applied_ = true;
    margin_  = px(margin_);
    gap_     = px(gap_);

    // sizes in pixels, what a box hands down to its parts
    for (std::uint8_t i = 1U; i < count_; ++i) {
      part&       p  = nodes_[i];
      const part& up = nodes_[p.parent_];
      p.off_ = p.off_ || up.off_;
      if (up.kind_ == detail::kind_pick) {
        p.order_ = 0U;
      }
      if (p.order_ < up.order_) {
        p.order_ = up.order_;
      }
      if (detail::is_box(p.kind_)) {
        continue;
      }
      if (!p.pixels_) {
        p.min_w_ = px(p.min_w_);
        p.min_h_ = px(p.min_h_);
        p.low_w_ = px(p.low_w_);
        p.low_h_ = px(p.low_h_);
      }
      if (p.kind_ == detail::kind_grid) {
        // the least size holds the tile, the minimum the fewest columns and rows
        p.low_w_ = p.min_w_;
        p.low_h_ = p.min_h_;
        p.min_w_ = detail::s16(static_cast<std::int32_t>(p.low_w_) * p.columns_ + static_cast<std::int32_t>(gap_) * (p.columns_ - 1));
        p.min_h_ = detail::s16(static_cast<std::int32_t>(p.low_h_) * p.rows_    + static_cast<std::int32_t>(gap_) * (p.rows_ - 1));
      }
      else {
        // without least() a part does not shrink, and a least size is never above the minimum
        if (!p.least_ || (p.low_w_ > p.min_w_)) {
          p.low_w_ = p.min_w_;
        }
        if (!p.least_ || (p.low_h_ > p.min_h_)) {
          p.low_h_ = p.min_h_;
        }
      }
    }
    // the highest sizes of all, boxes too
    for (std::uint8_t i = 1U; i < count_; ++i) {
      part& p = nodes_[i];
      if (!p.pixels_) {
        p.max_w_ = px(p.max_w_);
        p.max_h_ = px(p.max_h_);
      }
    }

    // the required parts, a pick box starts with its last child
    for (std::uint8_t i = 1U; i < count_; ++i) {
      part& p = nodes_[i];
      p.on_ = (p.order_ == 0U) && !p.off_;
      if (p.kind_ == detail::kind_pick) {
        for (std::uint8_t j = static_cast<std::uint8_t>(i + 1U); j < count_; ++j) {
          if ((nodes_[j].parent_ == i) && !nodes_[j].off_) {
            p.chosen_ = j;
          }
        }
      }
    }
    nodes_[0].on_ = true;
    measure();
    need_w_ = detail::s16(nodes_[0].low_w_ + 2 * margin_);
    need_h_ = detail::s16(nodes_[0].low_h_ + 2 * margin_);
    fits_   = !over_ && (need_w_ <= width()) && (need_h_ <= height());

    if (fits_min()) {
      // the optional parts in the order of their numbers
      settle(0U);
      for (std::uint8_t number = next_number(0U); number != 0U; number = next_number(number)) {
        for (std::uint8_t i = 1U; i < count_; ++i) {
          if ((nodes_[i].order_ == number) && !nodes_[i].off_) {
            nodes_[i].on_ = true;
          }
        }
        measure();
        if (fits_min()) {
          settle(number);
        }
        else {
          for (std::uint8_t i = 1U; i < count_; ++i) {
            if (nodes_[i].order_ == number) {
              nodes_[i].on_ = false;
            }
          }
        }
      }
      measure();
    }

    // where everything goes
    nodes_[0].rect_.left   = detail::s16(area_.left   + margin_);
    nodes_[0].rect_.top    = detail::s16(area_.top    + margin_);
    nodes_[0].rect_.right  = detail::s16(area_.right  - margin_);
    nodes_[0].rect_.bottom = detail::s16(area_.bottom - margin_);
    for (std::uint8_t i = 0U; i < count_; ++i) {
      if (nodes_[i].vis_ && detail::is_box(nodes_[i].kind_)) {
        arrange(i);
      }
    }
  }


  /////////////////////////////////////////////////////////////////////////////
  // T H E   R E S U L T

  /**
   * \return False if the required parts do not fit, even at their least sizes, or the design has more parts than N
   */
  VIC_LAYOUT_CONSTEXPR bool fits() const
  {
    return fits_;
  }

  /**
   * What the required parts need at least, in pixels. It tells why fits() is false
   */
  VIC_LAYOUT_CONSTEXPR std::int16_t need_width() const
  {
    return need_w_;
  }

  VIC_LAYOUT_CONSTEXPR std::int16_t need_height() const
  {
    return need_h_;
  }

  /**
   * \param id Id of a part or box
   * \return True if it is shown
   */
  VIC_LAYOUT_CONSTEXPR bool shown(std::uint8_t id) const
  {
    return find(id) != 0U;
  }

  /**
   * \param id Id of a part or box
   * \return Its place in pixels, an empty rect if it is not shown
   */
  VIC_LAYOUT_CONSTEXPR rect_type rect(std::uint8_t id) const
  {
    const std::uint8_t i = find(id);
    return (i != 0U) ? nodes_[i].rect_ : rect_type{ 0, 0, 0, 0 };
  }

  /**
   * Units to pixels, for the values of a widget configuration: a font height, a radius, a row height
   * \param units Size in units of 0.2 mm
   * \return Size in pixels, a size above 0 is at least 1
   */
  VIC_LAYOUT_CONSTEXPR std::int16_t px(std::int16_t units) const
  {
    if (units <= 0) {
      return 0;
    }
    const std::int32_t p = (static_cast<std::int32_t>(units) * density_ * 2 + density_unit) / (2 * density_unit);
    return detail::s16(p < 1 ? 1 : p);
  }

  /**
   * A drawing which scales, in the box of a part
   * \param id Id of the part
   * \param design_w Width of the area the drawing is made for, in its own units
   * \param design_h Height of that area
   */
  VIC_LAYOUT_CONSTEXPR vic::layout::view view(std::uint8_t id, std::int16_t design_w, std::int16_t design_h) const
  {
    return vic::layout::view(rect(id), design_w, design_h);
  }

  /**
   * A grid: the number of its columns (rows, tiles)
   * \param id Id of the grid
   * \return 0 if the grid is not shown
   */
  VIC_LAYOUT_CONSTEXPR std::uint16_t columns(std::uint8_t id) const
  {
    const part& g = nodes_[find(id)];
    return ((find(id) != 0U) && (g.kind_ == detail::kind_grid)) ? tiles_along(g.rect_.right - g.rect_.left, g.low_w_, g.columns_) : static_cast<std::uint16_t>(0U);
  }

  VIC_LAYOUT_CONSTEXPR std::uint16_t rows(std::uint8_t id) const
  {
    const part& g = nodes_[find(id)];
    return ((find(id) != 0U) && (g.kind_ == detail::kind_grid)) ? tiles_along(g.rect_.bottom - g.rect_.top, g.low_h_, g.rows_) : static_cast<std::uint16_t>(0U);
  }

  VIC_LAYOUT_CONSTEXPR std::uint16_t tiles(std::uint8_t id) const
  {
    return static_cast<std::uint16_t>(columns(id) * rows(id));
  }

  /**
   * A grid: the place of a tile
   * \param id Id of the grid
   * \param index Index of the tile, row by row from the left top
   * \return Its place in pixels, an empty rect for an index beyond tiles()
   */
  VIC_LAYOUT_CONSTEXPR rect_type tile(std::uint8_t id, std::uint16_t index) const
  {
    const std::int32_t c = columns(id);
    const std::int32_t r = rows(id);
    if (index >= c * r) {
      return rect_type{ 0, 0, 0, 0 };
    }
    const rect_type&   g = nodes_[find(id)].rect_;
    const std::int32_t w = g.right - g.left + gap_;
    const std::int32_t h = g.bottom - g.top + gap_;
    const std::int32_t x = index % c;
    const std::int32_t y = index / c;
    return rect_type{ detail::s16(g.left + (w * x) / c),             detail::s16(g.top + (h * y) / r),
                      detail::s16(g.left + (w * (x + 1)) / c - gap_), detail::s16(g.top + (h * (y + 1)) / r - gap_) };
  }

  /**
   * The parts and boxes by their number, for a debug aid like outline()
   * \return Number of parts and boxes
   */
  VIC_LAYOUT_CONSTEXPR std::uint8_t size() const
  {
    return static_cast<std::uint8_t>(count_ - 1U);
  }

  VIC_LAYOUT_CONSTEXPR bool shown_at(std::uint8_t index) const
  {
    return (index < size()) && nodes_[index + 1U].vis_ && (nodes_[index + 1U].kind_ != detail::kind_space);
  }

  VIC_LAYOUT_CONSTEXPR rect_type rect_at(std::uint8_t index) const
  {
    return shown_at(index) ? nodes_[index + 1U].rect_ : rect_type{ 0, 0, 0, 0 };
  }


private:

  VIC_LAYOUT_CONSTEXPR std::int32_t width() const
  {
    return area_.right - area_.left;
  }

  VIC_LAYOUT_CONSTEXPR std::int32_t height() const
  {
    return area_.bottom - area_.top;
  }

  // a new part or box in the open box
  VIC_LAYOUT_CONSTEXPR part& node(std::uint8_t kind, std::uint8_t id, std::int16_t w, std::int16_t h)
  {
    if (count_ > N) {
      detail::too_many_parts();
      over_ = true;
      if (detail::is_box(kind)) {
        ++lost_;
      }
      return nodes_[N + 1U];
    }
    part& p   = nodes_[count_];
    p.kind_   = kind;
    p.id_     = id;
    p.parent_ = open_;
    p.min_w_  = w;
    p.min_h_  = h;
    if (detail::is_box(kind)) {
      open_ = count_;
    }
    ++count_;
    return p;
  }

  // the shown part or box with the id, 0 for none
  VIC_LAYOUT_CONSTEXPR std::uint8_t find(std::uint8_t id) const
  {
    for (std::uint8_t i = 1U; (i < count_) && (id != no_id); ++i) {
      if ((nodes_[i].id_ == id) && nodes_[i].vis_) {
        return i;
      }
    }
    return 0U;
  }

  // the lowest number of optional() above the given one, 0 for none
  VIC_LAYOUT_CONSTEXPR std::uint8_t next_number(std::uint8_t number) const
  {
    std::uint8_t next = 0U;
    for (std::uint8_t i = 1U; i < count_; ++i) {
      if ((nodes_[i].order_ > number) && ((next == 0U) || (nodes_[i].order_ < next))) {
        next = nodes_[i].order_;
      }
    }
    return next;
  }

  VIC_LAYOUT_CONSTEXPR bool is_row(std::uint8_t kind) const
  {
    return (kind == detail::kind_row) ||
           ((kind == detail::kind_auto_row)    && (width() >= height())) ||
           ((kind == detail::kind_auto_column) && (width() <  height()));
  }

  // a grid: tiles along a side of its box
  VIC_LAYOUT_CONSTEXPR std::uint16_t tiles_along(std::int32_t length, std::int32_t tile, std::uint8_t fewest) const
  {
    const std::int32_t n = (tile > 0) ? ((length + gap_) / (tile + gap_)) : fewest;
    return static_cast<std::uint16_t>(n < 1 ? 1 : n);
  }

  // true if all shown parts fit at their minimum sizes
  VIC_LAYOUT_CONSTEXPR bool fits_min() const
  {
    return !over_ && (nodes_[0].min_w_ + 2 * margin_ <= width()) && (nodes_[0].min_h_ + 2 * margin_ <= height());
  }

  // what the boxes need for their shown parts: the minimum and the least sizes
  VIC_LAYOUT_CONSTEXPR void measure()
  {
    nodes_[0].vis_ = true;
    for (std::uint8_t i = 0U; i < count_; ++i) {
      part& p = nodes_[i];
      if (i > 0U) {
        const part& up = nodes_[p.parent_];
        p.vis_ = p.on_ && up.vis_ && ((up.kind_ != detail::kind_pick) || (up.chosen_ == i));
      }
      if (detail::is_box(p.kind_)) {
        p.min_w_ = 0;
        p.min_h_ = 0;
        p.low_w_ = 0;
        p.low_h_ = 0;
        p.count_ = 0U;
      }
    }
    // the parts of a box come after it, so from the end every box is complete when its turn comes
    for (std::uint8_t i = static_cast<std::uint8_t>(count_ - 1U); i > 0U; --i) {
      part& p = nodes_[i];
      if (!p.vis_) {
        continue;
      }
      const bool box = detail::is_box(p.kind_);
      if (box) {
        if (p.count_ == 0U) {
          p.vis_ = false;     // a box without a shown part vanishes
          continue;
        }
        const std::int32_t pad = 2 * px(p.pad_);
        p.min_w_ = detail::s16(p.min_w_ + pad);
        p.min_h_ = detail::s16(p.min_h_ + pad);
        p.low_w_ = detail::s16(p.low_w_ + pad);
        p.low_h_ = detail::s16(p.low_h_ + pad);
      }
      const bool         fixed = (p.kind_ == detail::kind_grid);    // its least size holds the tile
      const std::int32_t mw = p.min_w_;
      const std::int32_t mh = p.min_h_;
      const std::int32_t lw = fixed ? mw : p.low_w_;
      const std::int32_t lh = fixed ? mh : p.low_h_;
      part&              up = nodes_[p.parent_];
      const std::int32_t g  = (up.count_ > 0U) ? gap_ : 0;
      if (up.kind_ == detail::kind_pick) {
        up.min_w_ = detail::s16(mw);
        up.min_h_ = detail::s16(mh);
        up.low_w_ = detail::s16(lw);
        up.low_h_ = detail::s16(lh);
      }
      else if (is_row(up.kind_)) {
        up.min_w_ = detail::s16(up.min_w_ + mw + g);
        up.low_w_ = detail::s16(up.low_w_ + lw + g);
        up.min_h_ = detail::s16(up.min_h_ > mh ? up.min_h_ : mh);
        up.low_h_ = detail::s16(up.low_h_ > lh ? up.low_h_ : lh);
      }
      else {
        up.min_h_ = detail::s16(up.min_h_ + mh + g);
        up.low_h_ = detail::s16(up.low_h_ + lh + g);
        up.min_w_ = detail::s16(up.min_w_ > mw ? up.min_w_ : mw);
        up.low_w_ = detail::s16(up.low_w_ > lw ? up.low_w_ : lw);
      }
      ++up.count_;
    }
  }

  // the pick boxes which came with this number take their first child with which the design still fits
  VIC_LAYOUT_CONSTEXPR void settle(std::uint8_t number)
  {
    for (std::uint8_t i = 1U; i < count_; ++i) {
      part& p = nodes_[i];
      if ((p.kind_ != detail::kind_pick) || (p.order_ != number) || !p.vis_) {
        continue;
      }
      const std::uint8_t last = p.chosen_;
      for (std::uint8_t j = static_cast<std::uint8_t>(i + 1U); (j < count_) && (j != last); ++j) {
        if ((nodes_[j].parent_ != i) || nodes_[j].off_) {
          continue;
        }
        p.chosen_ = j;
        measure();
        if (fits_min()) {
          break;
        }
        p.chosen_ = last;
      }
      measure();
    }
  }

  // sizes of a part along (across) the direction of its box
  VIC_LAYOUT_CONSTEXPR std::int32_t min_of(const part& p, bool along_x) const
  {
    return along_x ? p.min_w_ : p.min_h_;
  }

  VIC_LAYOUT_CONSTEXPR std::int32_t low_of(const part& p, bool along_x) const
  {
    return (p.kind_ == detail::kind_grid) ? min_of(p, along_x) : (along_x ? p.low_w_ : p.low_h_);
  }

  // the highest size, never below the minimum, 0 for none
  VIC_LAYOUT_CONSTEXPR std::int32_t max_of(const part& p, bool along_x) const
  {
    const std::int32_t m = along_x ? p.max_w_ : p.max_h_;
    return (m > 0) ? (m > min_of(p, along_x) ? m : min_of(p, along_x)) : 0;
  }

  // a part into its room, a side with a highest size is centered
  VIC_LAYOUT_CONSTEXPR void put(part& p, std::int32_t left, std::int32_t top, std::int32_t right, std::int32_t bottom, bool keep_x, bool keep_y)
  {
    const std::int32_t mx = keep_x ? 0 : max_of(p, true);
    const std::int32_t my = keep_y ? 0 : max_of(p, false);
    if ((mx > 0) && (right - left > mx)) {
      left  = left + (right - left - mx) / 2;
      right = left + mx;
    }
    if ((my > 0) && (bottom - top > my)) {
      top    = top + (bottom - top - my) / 2;
      bottom = top + my;
    }
    p.rect_.left   = detail::s16(left);
    p.rect_.top    = detail::s16(top);
    p.rect_.right  = detail::s16(right);
    p.rect_.bottom = detail::s16(bottom);
  }

  // the shown parts of a box get their places
  VIC_LAYOUT_CONSTEXPR void arrange(std::uint8_t box)
  {
    const part&        b      = nodes_[box];
    const std::int32_t pad    = px(b.pad_);
    const std::int32_t left   = b.rect_.left   + pad;
    const std::int32_t top    = b.rect_.top    + pad;
    const std::int32_t right  = b.rect_.right  - pad;
    const std::int32_t bottom = b.rect_.bottom - pad;
    const std::uint8_t first  = static_cast<std::uint8_t>(box + 1U);

    if (b.kind_ == detail::kind_pick) {
      if ((b.chosen_ != 0U) && nodes_[b.chosen_].vis_) {
        put(nodes_[b.chosen_], left, top, right, bottom, false, false);
      }
      return;
    }

    const bool         x      = is_row(b.kind_);
    const std::int32_t length = x ? (right - left) : (bottom - top);
    std::int32_t       need   = 0;    // minimum sizes
    std::int32_t       low    = 0;    // least sizes
    std::int32_t       n      = 0;
    for (std::uint8_t j = first; j < count_; ++j) {
      const part& c = nodes_[j];
      if ((c.parent_ == box) && c.vis_) {
        need += min_of(c, x);
        low  += low_of(c, x);
        ++n;
      }
    }
    const std::int32_t gaps  = (n > 1) ? gap_ * (n - 1) : 0;
    const bool         tight = (need + gaps > length);
    std::int32_t       spare = tight ? 0 : (length - need - gaps);
    // tight: what is missing is taken from the parts which can shrink, in the ratio of what each can give
    const std::int32_t slack = need - low;
    const std::int32_t lack  = tight ? ((need + gaps - length) < slack ? (need + gaps - length) : slack) : 0;

    // spare room: a part which would pass its highest size keeps that size, the others share again
    bool         capped[N + 2U] = { };
    std::int32_t shares         = 0;
    for (bool again = !tight; again; ) {
      again  = false;
      shares = 0;
      for (std::uint8_t j = first; j < count_; ++j) {
        const part& c = nodes_[j];
        if ((c.parent_ == box) && c.vis_ && !capped[j]) {
          shares += c.share_;
        }
      }
      std::int32_t sum  = 0;
      std::int32_t done = 0;
      for (std::uint8_t j = first; (j < count_) && (shares > 0) && !again; ++j) {
        const part& c = nodes_[j];
        if ((c.parent_ != box) || !c.vis_ || capped[j] || (c.share_ == 0U)) {
          continue;
        }
        sum += c.share_;
        const std::int32_t more = (spare * sum) / shares - done;
        const std::int32_t most = max_of(c, x);
        done += more;
        if ((most > 0) && (min_of(c, x) + more > most)) {
          capped[j] = true;
          spare    -= most - min_of(c, x);
          again     = true;
        }
      }
    }

    std::int32_t pos   = x ? left : top;
    std::int32_t sum   = 0;
    std::int32_t done  = 0;
    for (std::uint8_t j = first; j < count_; ++j) {
      part& c = nodes_[j];
      if ((c.parent_ != box) || !c.vis_) {
        continue;
      }
      std::int32_t len = min_of(c, x);
      if (tight) {
        sum += len - low_of(c, x);
        const std::int32_t cut = (slack > 0) ? ((lack * sum) / slack - done) : 0;
        done += cut;
        len  -= cut;
      }
      else if (capped[j]) {
        len = max_of(c, x);
      }
      else if ((c.share_ > 0U) && (shares > 0)) {
        sum += c.share_;
        const std::int32_t more = (spare * sum) / shares - done;
        done += more;
        len  += more;
      }
      if (x) {
        put(c, pos, top, pos + len, bottom, true, false);
      }
      else {
        put(c, left, pos, right, pos + len, false, true);
      }
      pos += len + gap_;
    }
  }
};


/**
 * Bind a widget to a part: the widget is placed if the part is shown, and hidden if not
 * \param page The design, after apply()
 * \param id Id of the part
 * \param widget The widget, any type with show(bool) and place(const rect_type&)
 */
template<std::size_t N, typename Widget>
inline void place(const design<N>& page, std::uint8_t id, Widget& widget)
{
  const bool on = page.shown(id);
  widget.show(on);
  if (on) {
    widget.place(page.rect(id));
  }
}


/**
 * Debug aid: draw the edge of every shown part and box with the pen of the drawing context
 * \param page The design, after apply()
 * \param context The drawing context, any type with rectangle(const rect_type&)
 */
template<std::size_t N, typename Context>
inline void outline(const design<N>& page, Context& context)
{
  for (std::uint8_t i = 0U; i < page.size(); ++i) {
    if (page.shown_at(i)) {
      context.rectangle(page.rect_at(i));
    }
  }
}


} // namespace layout
} // namespace vic

#endif  // _VIC_LAYOUT_H_
