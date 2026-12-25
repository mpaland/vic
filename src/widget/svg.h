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
// \brief SVG widget, renders a SVG document (an icon) out of a constant buffer (flash) into a box
// The rendering is done by SVGIN (lib/svg.h), a renderer without heap and floating point.
//
// Usage:
// static const char icon[] = R"(<svg viewBox="0 0 16 16"><path d="M8 1L15 15H1z"/></svg>)";
// vic::widget::svg<>::config_type _cfg = { { 10, 10 }, 32U, 32U, icon, sizeof(icon) - 1U,
//                                           vic::color::yellow, vic::color::black };
// vic::widget::svg<> s(_head, _cfg);
// s.init();
// s.set_color(vic::color::red);
//
// Configuration:
// - origin, width and height define the box, the viewBox of the document is fitted and centered into it
// - color tints the document: every pixel takes this color, the coverage (anti aliasing) and the opacity
//   of the document stay. color::none renders the colors of the document
// - color_bg clears the box before rendering, color::none draws over the background (transparent).
//   Set it if the color or the document changes, else the anti aliased edges are blended twice
// - Ram_Size is the RAM buffer of the renderer, 512 byte render an icon of 48 x 48 pixel in one band.
//   A smaller buffer makes the rendering slower, never fail
// - place() gives the widget a new box: origin, width and height, the document is fitted into it.
//   show(false) hides it
//
// Profile:
// vic configures SVGIN with the micro profile SVG_PROFILE_MICRO by default:
// The smallest renderer (4 to 5 KB of code) for icons out of filled paths, which is what most icon sets
// are made of. Strokes, basic shapes and transformations are left out, icons with them can be prepared
// once with an optimizer like SVGO. For more sophisticated icons another profile can be set in
// vic_cfg.h at a bigger code footprint: SVG_PROFILE_ICON (20 to 27 KB, adds strokes, basic shapes and
// transformations) or no profile for the complete renderer (28 to 38 KB, adds gradients, dashes, use,
// opacity ...). See https://github.com/mpaland/svgin#icon-or-micro-profile for further infos
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_WIDGET_SVG_H_
#define _VIC_WIDGET_SVG_H_

#include "widget.h"
#include "../lib/svg.h"


namespace vic {
namespace widget {


template<std::size_t Ram_Size = 512U>
class svg : public base
{
public:
  // configuration
  typedef struct tag_config_type {
    vertex_type       origin;     // left/top corner of the box
    std::uint16_t     width;      // width of the box
    std::uint16_t     height;     // height of the box
    const char*       doc;        // SVG document, needs no terminating zero
    std::size_t       len;        // length of the document in bytes
    color::value_type color;      // tint color, color::none for the colors of the document
    color::value_type color_bg;   // background color of the box, color::none for transparent
  } config_type;

private:
  // output of the renderer: draws through the drawing context and tints the colors
  class output_type : public ::svg::output
  {
    dc&                      dc_;
    const color::value_type& tint_;

    inline color::value_type paint(::svg::color_type c) const
    {
      if (tint_ == color::none) {
        return c;
      }
      return color::set_alpha(tint_, static_cast<std::uint8_t>((static_cast<std::uint16_t>(color::get_alpha(c)) * color::get_alpha(tint_) + 127U) / 255U));
    }

  public:
    output_type(dc& _dc, const color::value_type& tint)
      : dc_(_dc)
      , tint_(tint)
    { }

    virtual void pixel(std::int16_t x, std::int16_t y, ::svg::color_type c) override
    {
      dc_.pixel_set({ x, y }, paint(c));
    }

    virtual void span(std::int16_t x0, std::int16_t x1, std::int16_t y, ::svg::color_type c) override
    {
      dc_.set_color(paint(c));
      dc_.line_horz({ x0, y }, { x1, y });
    }

    virtual void box(const ::svg::rect_type& rect, ::svg::color_type c) override
    {
      dc_.set_color(paint(c));
      dc_.box(rect_type({ rect.left, rect.top, rect.right, rect.bottom }));
    }
  };

  dc                  dc_;              // drawing context
  config_type         config_;          // configuration
  output_type         output_;          // renderer output
  ::svg::result_type  result_;          // result of the last rendering
  std::uint8_t        ram_[Ram_Size];   // RAM buffer of the renderer

public:
  /**
   * ctor
   * \param head Reference to the head driver
   * \param config Configuration params
   */
  svg(drv& head, const config_type& config)
    : base(head)
    , dc_(head)
    , config_(config)
    , output_(dc_, config_.color)
    , result_(::svg::complete)
  { }


  /**
   * Init: draw the widget
   */
  virtual void init() final
  {
    redraw();
  }


  /**
   * Set a new document, redrawn only on change
   * \param doc SVG document, needs no terminating zero
   * \param len Length of the document in bytes
   */
  void set_document(const char* doc, std::size_t len)
  {
    if ((doc != config_.doc) || (len != config_.len)) {
      config_.doc = doc;
      config_.len = len;
      redraw();
    }
  }


  /**
   * Set the tint color, redrawn only on change
   * \param color Tint color, color::none for the colors of the document
   */
  void set_color(color::value_type color)
  {
    if (color != config_.color) {
      config_.color = color;
      redraw();
    }
  }


  /**
   * Returns the result of the last rendering
   * \return svg::complete (0) if the document was rendered completely, else a bit mask of the svg result values
   */
  inline ::svg::result_type result() const
  {
    return result_;
  }


  /**
   * Give the widget its place, e.g. the box of a layout part (layout.h). Nothing is drawn, init() draws it there
   * \param rect The new box, the document is fitted and centered into it
   */
  void place(const rect_type& rect)
  {
    config_.origin = { rect.left, rect.top };
    config_.width  = static_cast<std::uint16_t>(rect.right  > rect.left ? rect.right  - rect.left : 0);
    config_.height = static_cast<std::uint16_t>(rect.bottom > rect.top  ? rect.bottom - rect.top  : 0);
  }


  /**
   * Redraw the control
   */
  void redraw()
  {
    if (!visible()) {
      return;
    }
    const rect_type box = outer_rect();
    dc_.present_lock();
    if (config_.color_bg != color::none) {
      dc_.set_color(config_.color_bg);
      dc_.box(box);
    }
    const ::svg::rect_type target = { box.left, box.top, box.right, box.bottom };
    ::svg::renderer renderer(output_, ram_, sizeof(ram_));
    result_ = renderer.render(config_.doc, config_.doc ? config_.len : 0U, target, &target);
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
    return outer_rect().contain(vertex);
  }


private:

  // the box, right and bottom are outside
  inline rect_type outer_rect() const
  {
    return { config_.origin.x, config_.origin.y,
             static_cast<std::int16_t>(config_.origin.x + config_.width), static_cast<std::int16_t>(config_.origin.y + config_.height) };
  }
};


} // namespace widget
} // namespace vic

#endif  // _VIC_WIDGET_SVG_H_
