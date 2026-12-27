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
// \brief Marquee widget, a line of text which runs through a fixed cell, e.g. on a LED matrix
//
// Usage:
// vic::font::LCD_6x8 _font;
// vic::widget::marquee::config_type _cfg = { { 0, 0 }, 32, 8, &_font, 1, true, 0,
//                                            vic::color::white, vic::color::black };
// vic::widget::marquee mq(_head, _cfg);
// mq.init();
// mq.set_text("Next stop: Central Station");
// for (;;) {
//   mq.step();                // one pixel to the left
//   vic::io::delay(40);       // 25 pixels per second
// }
//
// Configuration:
// - origin is the left/top corner, x_size * y_size is the cell. The text is vertically centered in it and clipped to it
// - step is the movement per step() in pixels, positive moves the text to the left, negative to the right.
//   The speed is step * 1000 / interval of the step() calls in ms. 1 pixel per step runs smoothest
// - loop restarts the text when it has left the cell, without it the cell stays empty then
// - gap is the space in pixels between the text and its repetition. 0 takes the width of the cell: the text comes in
//   again when it has left. With a smaller gap the next copy follows while the text is still leaving
// - color_bg has to be an opaque color, the text can't run over a background
// - the position is the number of pixels the text is shifted to the left: 0 shows its start at the left edge of the
//   cell, -x_size puts it just outside of the right edge. set_text() lets the text come in from the edge
// - the text is not copied, so it has no length limit. It must stay valid, call redraw() if its content was changed
// - inline color escapes ("\aRRGGBB") in the text are supported
// - a step draws only the pixels which change (all pixels of the text rows at a restart or with a step of more than 8
//   pixels), every pixel once in its final color, so nothing flickers. This takes about 600 byte of stack
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_WIDGET_MARQUEE_H_
#define _VIC_WIDGET_MARQUEE_H_

#include "widget.h"


namespace vic {
namespace widget {


class marquee : public base
{
public:
  // configuration
  typedef struct tag_config_type {
    vertex_type             origin;         // origin (left/top)
    std::uint16_t           x_size;         // x size of the cell
    std::uint16_t           y_size;         // y size of the cell
    const font::font_type*  font;           // font, must stay valid during the lifetime of the widget
    std::int16_t            step;           // movement per step() in pixels, positive is to the left, 0 stands still
    bool                    loop;           // true: the text restarts when it has left the cell
    std::uint16_t           gap;            // space between the text and its repetition in pixels, 0 for the width of the cell
    color::value_type       color_text;     // text color
    color::value_type       color_bg;       // background color, opaque
  } config_type;

private:
  // a part of the cell, the text is rendered into it before it goes to the head
  class tile : public txr
  {
    std::int16_t  x_;     // left/top of the tile on the screen
    std::int16_t  y_;

    virtual void pixel_set(vertex_type vertex, color::value_type color) final
    {
      const std::int32_t x = static_cast<std::int32_t>(vertex.x) - x_;
      const std::int32_t y = static_cast<std::int32_t>(vertex.y) - y_;
      if ((x >= 0) && (x < WIDTH) && (y >= 0) && (y < HEIGHT)) {
        pixel[y][x] = color::alpha_blend(color, pixel[y][x]);
      }
    }

  public:
    static const std::int16_t WIDTH  = 16;
    static const std::int16_t HEIGHT = 8;
    color::value_type pixel[HEIGHT][WIDTH];

    tile(std::int16_t x, std::int16_t y, color::value_type bg)
      : x_(x)
      , y_(y)
    {
      for (std::int16_t r = 0; r < HEIGHT; ++r) {
        for (std::int16_t c = 0; c < WIDTH; ++c) {
          pixel[r][c] = bg;
        }
      }
    }

    // render the chars of the text which reach into the tile
    void render(const char* text, vertex_type pos, color::value_type color)
    {
      // chars of anti aliased fonts reach up to a quarter of the font height into their neighbors
      const std::int32_t reach = char_height() / 4 + 1;
      set_pos(pos);
      set_color(color);
      const std::uint8_t* s = reinterpret_cast<const std::uint8_t*>(text);
      for (std::uint16_t ch = util::utf8_decode(s); (ch != 0U) && (cursor_x() < x_ + WIDTH + reach); ch = util::utf8_decode(s)) {
        if (ch == '\a') {
          // inline color escape \aRRGGBB
          std::uint8_t esc[8] = { '\a' };
          for (std::size_t n = 1U; (n < 7U) && (*s != 0U); ++n) {
            esc[n] = *s++;
          }
          (void)out(esc);
        }
        else if (!skip(ch, x_ - reach)) {
          out(ch);
        }
      }
    }
  };

  dc            dc_;        // drawing context
  config_type   config_;    // configuration
  const char*   text_;      // actual text, nullptr for none
  std::int32_t  pos_;       // actual position, the text is shifted to the left by it
  std::int32_t  width_;     // width of the text in pixels
  bool          right_;     // direction, true: the text moves to the right


public:
  /**
   * ctor
   * \param head Reference to the head driver
   * \param config Configuration params
   */
  marquee(drv& head, const config_type& config)
    : base(head)
    , dc_(head)
    , config_(config)
    , text_(nullptr)
    , pos_(0)
    , width_(0)
    , right_(config.step < 0)
  {
    pos_ = start_pos();
  }


  /**
   * Init: draw the widget
   */
  virtual void init() final
  {
    redraw();
  }


  /**
   * Set a new text. It starts outside of the cell and comes in with the next steps, set_pos(0) shows it at once
   * \param utf8 Zero terminated UTF-8 text, must stay valid, nullptr for none
   */
  void set_text(const char* utf8)
  {
    text_ = utf8;
    start();
  }


  /**
   * Start the text again: it is outside of the cell and comes in with the next steps
   */
  void start()
  {
    measure();
    pos_ = start_pos();
    redraw();
  }


  /**
   * Move the text by the configured step, only the changed pixels are drawn. Call it periodically, e.g. every 40 ms
   * \return True if the text has left the cell. With loop it restarts then, without loop the cell stays empty
   */
  bool step()
  {
    const std::int32_t old  = pos_;
    const std::int32_t end  = right_ ? -static_cast<std::int32_t>(config_.x_size) : width_;
    pos_ += config_.step;
    const bool left = right_ ? pos_ <= end : pos_ >= end;
    if (left && config_.loop) {
      while (right_ ? pos_ <= end : pos_ >= end) {
        pos_ += right_ ? distance() : -distance();
      }
      render(0);
      return true;
    }
    if (left) {
      pos_ = end;
    }
    if (pos_ != old) {
      render(pos_ - old);
    }
    return left;
  }


  /**
   * Set the position of the text
   * \param pos Pixels the text is shifted to the left: 0 shows its start at the left edge of the cell, a negative
   *            value moves it to the right, -x_size puts it just outside of the right edge
   */
  void set_pos(std::int16_t pos)
  {
    pos_ = pos;
    render(0);
  }


  /**
   * Returns the position of the text
   * \return Pixels the text is shifted to the left
   */
  inline std::int16_t get_pos() const
  {
    return static_cast<std::int16_t>(pos_);
  }


  /**
   * Returns the width of the text
   * \return Width in pixels, 0 without a text
   */
  inline std::uint16_t get_width() const
  {
    return static_cast<std::uint16_t>(width_);
  }


  /**
   * Set the movement per step(), the speed
   * \param step Pixels per step(), positive is to the left, negative to the right, 0 stands still
   */
  void set_step(std::int16_t step)
  {
    config_.step = step;
    if ((step != 0) && (right_ != (step < 0))) {
      // the repetitions follow on the other side now
      right_ = step < 0;
      render(0);
    }
  }


  /**
   * Switch the loop on or off, off lets the text leave the cell a last time
   * \param loop True if the text restarts when it has left the cell
   */
  void set_loop(bool loop)
  {
    if (loop != config_.loop) {
      config_.loop = loop;
      render(0);
    }
  }


  /**
   * Set a new text color
   * \param color New text color, the widget is redrawn
   */
  void set_color(color::value_type color)
  {
    config_.color_text = color;
    render(0);
  }


  /**
   * Give the widget its place, e.g. the box of a layout part (layout.h). Nothing is drawn, init() draws it there.
   * The text starts again
   * \param rect The new place of the widget
   */
  void place(const rect_type& rect)
  {
    config_.origin = { rect.left, rect.top };
    config_.x_size = static_cast<std::uint16_t>(rect.right  > rect.left ? rect.right  - rect.left : 0);
    config_.y_size = static_cast<std::uint16_t>(rect.bottom > rect.top  ? rect.bottom - rect.top  : 0);
    pos_ = start_pos();
  }


  /**
   * Redraw the control. The text is measured again, so call it after the content of the text was changed
   */
  void redraw()
  {
    measure();
    if (!visible()) {
      return;
    }
    // the rows above and below the text, the text rows are drawn with their background
    const rect_type c = cell(), t = text_rows();
    dc_.present_lock();
    dc_.set_color(config_.color_bg);
    dc_.box({ c.left, c.top,    c.right, t.top    });
    dc_.box({ c.left, t.bottom, c.right, c.bottom });
    render(0);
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
    return cell().contain(vertex);
  }


private:

  // the complete widget rect
  inline rect_type cell() const
  {
    return { config_.origin.x, config_.origin.y,
             static_cast<std::int16_t>(config_.origin.x + config_.x_size), static_cast<std::int16_t>(config_.origin.y + config_.y_size) };
  }


  // top of the text line, above the cell if the font is higher than it
  inline std::int16_t text_top() const
  {
    return static_cast<std::int16_t>(config_.origin.y + (static_cast<std::int32_t>(config_.y_size) - config_.font->info().ysize) / 2);
  }


  // the rows of the cell which the text takes, empty without a font
  rect_type text_rows() const
  {
    rect_type r = cell();
    if (!config_.font) {
      r.bottom = r.top;
      return r;
    }
    const std::int16_t top    = text_top();
    const std::int16_t bottom = static_cast<std::int16_t>(top + config_.font->info().ysize);
    if (r.top    < top)    { r.top    = top;    }
    if (r.bottom > bottom) { r.bottom = bottom; }
    return r;
  }


  // position of the text just before it comes in
  inline std::int32_t start_pos() const
  {
    return right_ ? width_ : -static_cast<std::int32_t>(config_.x_size);
  }


  // distance between two repetitions
  inline std::int32_t distance() const
  {
    const std::int32_t d = width_ + (config_.gap > 0U ? config_.gap : config_.x_size);
    return d > 0 ? d : 1;
  }


  void measure()
  {
    width_ = 0;
    if (!!text_ && !!config_.font) {
      tc t(dc_);
      rect_type ext;
      t.set_font(*config_.font);
      t.get_extend(ext, reinterpret_cast<const std::uint8_t*>(text_));
      width_ = ext.width();
    }
  }


  /**
   * Draw the text rows tile by tile
   * \param moved Pixels the text has moved to the left since it was drawn, only the changed pixels are drawn. 0 draws all
   */
  void render(std::int32_t moved)
  {
    if (!visible()) {
      return;
    }
    if ((moved > tile::WIDTH / 2) || (moved < -tile::WIDTH / 2)) {
      moved = 0;
    }
    // The old look of a column is the new look of the column which is 'moved' pixels beside it, so the tile gets
    // these columns in addition and the changed pixels are found without rendering the old text
    const std::int16_t before = static_cast<std::int16_t>(moved > 0 ?  moved : 0);
    const std::int16_t after  = static_cast<std::int16_t>(moved < 0 ? -moved : 0);
    const std::int16_t width  = static_cast<std::int16_t>(tile::WIDTH - before - after);
    const rect_type    r      = text_rows();

    dc_.present_lock();
    for (std::int32_t y = r.top; y < r.bottom; y += tile::HEIGHT) {
      const std::int16_t h = static_cast<std::int16_t>(r.bottom - y < tile::HEIGHT ? r.bottom - y : tile::HEIGHT);
      for (std::int32_t x = r.left; x < r.right; x += width) {
        const std::int16_t w = static_cast<std::int16_t>(r.right - x < width ? r.right - x : width);
        tile t(static_cast<std::int16_t>(x - before), static_cast<std::int16_t>(y), config_.color_bg);
        render_text(t, x - before);
        if (moved == 0) {
          dc_.blit({ static_cast<std::int16_t>(x), static_cast<std::int16_t>(y), static_cast<std::int16_t>(x + w), static_cast<std::int16_t>(y + h) },
                   &t.pixel[0][0], static_cast<std::size_t>(tile::WIDTH));
          continue;
        }
        for (std::int16_t j = 0; j < h; ++j) {
          const color::value_type* const p = &t.pixel[j][before];
          for (std::int16_t i = 0; i < w; ++i) {
            if (p[i] != p[i - moved]) {
              dc_.pixel_set({ static_cast<std::int16_t>(x + i), static_cast<std::int16_t>(y + j) }, p[i]);
            }
          }
        }
      }
    }
    dc_.present_lock(false);
  }


  // render the text and its repetitions into the tile, x is the left edge of the tile
  void render_text(tile& t, std::int32_t x) const
  {
    if (width_ <= 0) {
      return;
    }
    t.set_font(*config_.font);
    const std::int32_t reach = config_.font->info().ysize / 4 + 1;    // see tile::render()
    const std::int32_t dist  = right_ ? -distance() : distance();     // the repetitions follow the text
    // done when the text is beyond the tile in the direction of the repetitions
    for (std::int32_t p = config_.origin.x - pos_; right_ ? p + width_ + reach > x : p - reach < x + tile::WIDTH; p += dist) {
      if ((p + width_ + reach > x) && (p - reach < x + tile::WIDTH)) {
        t.render(text_, { static_cast<std::int16_t>(p), text_top() }, config_.color_text);
      }
      if (!config_.loop) {
        break;
      }
    }
  }
};


} // namespace widget
} // namespace vic

#endif  // _VIC_WIDGET_MARQUEE_H_
