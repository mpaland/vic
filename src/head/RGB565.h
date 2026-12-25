///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2026, PALANDesign Hannover, Germany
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
// \brief RGB565 scan-out framebuffer head
// The display is a panel that a display controller refreshes on its own out of an
// RGB565 frame buffer in memory: an LCD-TFT controller (LTDC), a parallel RGB or a
// MIPI-DSI video mode (DPI) interface. The head draws straight into that buffer -
// the buffer IS the screen, there is no copy and no transfer.
// The buffer has the native size of the panel (Native_X pixels per line, Native_Y
// lines, 2 bytes per pixel, row major, the pixel as std::uint16_t RRRRRGGGGGGBBBBB),
// the screen size is the LOGICAL size and must match the orientation: a 480 x 800
// panel is 480 x 800 for orientation_0 / 180 (and the mirrored ones), 800 x 480 for
// orientation_90 / 270. The orientation maps every logical vertex to the panel like
// the ILI9325 head does (orientation_0: identity, the 'm' orientations mirror the
// panel top/bottom after the rotation), so drawing in any orientation costs the same.
// The head keeps the range of panel lines drawn since the last present(); present()
// hands it to flush(first, end), which a derived class overrides when the controller
// reads the memory past a data cache (write back the lines) - default: nothing.
// The buffer is given by the ctor or set_buffer() (e.g. once the controller allocated
// it); before that the head draws nothing.
// See doc/RGB565.md for the programming summary.
//
// Usage:
// vic::head::RGB565<800, 480, vic::drv::orientation_90> lcd(framebuffer);   // 480 x 800 panel in landscape
// vic::dc _dc(lcd);
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_HEAD_RGB565_H_
#define _VIC_HEAD_RGB565_H_

#include <cstddef>

#include "../drv.h"


// defines the head name and version
#define VIC_HEAD_RGB565_VERSION   "RGB565 head 1.00"


namespace vic {
namespace head {


/**
 * RGB565 scan-out framebuffer head
 * \param Screen_Size_X Logical screen width, must match the orientation
 * \param Screen_Size_Y Logical screen height, must match the orientation
 * \param Orientation Orientation of the screen on the panel
 * \param Density Pixels per inch of the display, see drv::screen_density(). 127 is one pixel per 0.2 mm
 */
template<std::uint16_t Screen_Size_X, std::uint16_t Screen_Size_Y,
         drv::orientation_type Orientation = drv::orientation_0,
         std::uint16_t Density = 127U>   // pixels per inch of the panel, 127: one layout unit (0.2 mm) is one pixel
class RGB565 : public drv
{
  static const bool ROTATED = (Orientation == orientation_90)  || (Orientation == orientation_270) ||
                              (Orientation == orientation_90m) || (Orientation == orientation_270m);

public:
  // native size of the panel = the frame buffer: pixels per line, lines
  static const std::uint16_t Native_X = ROTATED ? Screen_Size_Y : Screen_Size_X;
  static const std::uint16_t Native_Y = ROTATED ? Screen_Size_X : Screen_Size_Y;

private:
  // the mapping as buffer index = ORIGIN + x * STEP_X + y * STEP_Y (logical x, y), see the ILI9325 head
  static const std::ptrdiff_t PANEL_LINE_  = static_cast<std::ptrdiff_t>(Native_X);
  static const std::ptrdiff_t PANEL_MAX_X_ = static_cast<std::ptrdiff_t>(Native_X) - 1;
  static const std::ptrdiff_t PANEL_MAX_Y_ = static_cast<std::ptrdiff_t>(Native_Y) - 1;
  static const std::ptrdiff_t ORIGIN = (Orientation == orientation_0)    ? 0 :
                                       (Orientation == orientation_0m)   ? PANEL_MAX_Y_ * PANEL_LINE_ :
                                       (Orientation == orientation_180)  ? PANEL_MAX_Y_ * PANEL_LINE_ + PANEL_MAX_X_ :
                                       (Orientation == orientation_180m) ? PANEL_MAX_X_ :
                                       (Orientation == orientation_90)   ? PANEL_MAX_X_ :
                                       (Orientation == orientation_90m)  ? PANEL_MAX_Y_ * PANEL_LINE_ + PANEL_MAX_X_ :
                                       (Orientation == orientation_270)  ? PANEL_MAX_Y_ * PANEL_LINE_ : 0;
  static const std::ptrdiff_t STEP_X = (Orientation == orientation_0)    ?  1 :
                                       (Orientation == orientation_0m)   ?  1 :
                                       (Orientation == orientation_180)  ? -1 :
                                       (Orientation == orientation_180m) ? -1 :
                                       (Orientation == orientation_90)   ?  PANEL_LINE_ :
                                       (Orientation == orientation_90m)  ? -PANEL_LINE_ :
                                       (Orientation == orientation_270)  ? -PANEL_LINE_ : PANEL_LINE_;
  static const std::ptrdiff_t STEP_Y = (Orientation == orientation_0)    ?  PANEL_LINE_ :
                                       (Orientation == orientation_0m)   ? -PANEL_LINE_ :
                                       (Orientation == orientation_180)  ? -PANEL_LINE_ :
                                       (Orientation == orientation_180m) ?  PANEL_LINE_ :
                                       (Orientation == orientation_90)   ? -1 :
                                       (Orientation == orientation_90m)  ? -1 :
                                       (Orientation == orientation_270)  ?  1 : 1;

public:

  // the screen as constants, e.g. for a layout which the compiler works out (layout.h)
  static constexpr std::uint16_t width   = Screen_Size_X;    // screen width in pixels
  static constexpr std::uint16_t height  = Screen_Size_Y;    // screen height in pixels
  static constexpr std::uint16_t density = Density;          // pixels per inch

  /**
   * ctor
   * \param buffer The frame buffer, Native_X * Native_Y pixels; nullptr: set later with set_buffer()
   */
  RGB565(std::uint16_t* buffer = nullptr)
    : drv(Screen_Size_X, Screen_Size_Y,
          Screen_Size_X, Screen_Size_Y,
          0, 0,
          Orientation,
          Density)
    , buffer_(buffer)
    , first_(Native_Y)
    , end_(0U)
  { }


  /**
   * dtor
   */
  ~RGB565()
  {
    shutdown();
  }


  /**
   * Set the frame buffer (Native_X * Native_Y pixels), nullptr: the head draws nothing
   */
  inline void set_buffer(std::uint16_t* buffer)
  {
    buffer_ = buffer;
  }


  /**
   * The frame buffer
   */
  inline std::uint16_t* get_buffer() const
  {
    return buffer_;
  }


  /**
   * Map a logical vertex to the panel (column, line), the vertex must be on the screen
   */
  static inline vertex_type to_panel(vertex_type v)
  {
    const std::ptrdiff_t index = index_of(v.x, v.y);
    return { static_cast<std::int16_t>(index % PANEL_LINE_), static_cast<std::int16_t>(index / PANEL_LINE_) };
  }


  /////////////////////////////////////////////////////////////////////////////
  // M A N D A T O R Y   D R I V E R   F U N C T I O N S

  virtual void init()
  {
    cls();
    present();
  }


  virtual void shutdown()
  { }


  inline virtual const char* version() const
  {
    return (const char*)VIC_HEAD_RGB565_VERSION;
  }


  inline virtual bool is_graphic() const
  {
    return true;
  }


protected:

  /**
   * The panel lines first .. end - 1 were drawn since the last present()
   * Override to write them back from a data cache or to tell the controller; default: nothing
   */
  virtual void flush(std::uint16_t first, std::uint16_t end)
  {
    (void)first; (void)end;
  }


  ///////////////////////////////////////////////////////////////////////////////
  // C O M M O N  F U N C T I O N S
  //

  virtual void cls(color::value_type bg_color = color::none)
  {
    if (buffer_ == nullptr) {
      return;
    }
    const std::uint16_t pixel = color::color_to_RGB565(bg_color);
    for (std::size_t i = 0U; i < static_cast<std::size_t>(Native_X) * Native_Y; ++i) {
      buffer_[i] = pixel;
    }
    first_ = 0U;
    end_   = Native_Y;
  }


  virtual void present()
  {
    if (first_ < end_) {
      flush(first_, end_);
    }
    first_ = Native_Y;
    end_   = 0U;
  }


  ///////////////////////////////////////////////////////////////////////////////
  // G R A P H I C   F U N C T I O N S
  //

  virtual void pixel_set(vertex_type vertex, color::value_type color)
  {
    if ((buffer_ == nullptr) || !screen_is_inside(vertex)) {
      return;
    }
    const std::ptrdiff_t index = index_of(vertex.x, vertex.y);
    buffer_[index] = color::color_to_RGB565(color);
    mark_line(static_cast<std::uint16_t>(index / PANEL_LINE_));
  }


  virtual color::value_type pixel_get(vertex_type vertex)
  {
    if ((buffer_ == nullptr) || !screen_is_inside(vertex)) {
      return color::none;
    }
    return color::RGB565_to_color(buffer_[index_of(vertex.x, vertex.y)]);
  }


  ///////////////////////////////////////////////////////////////////////////////
  // overwritten drv functions for faster rendering
  //

  /**
   * Draw a horizontal line: one conversion, a strided fill
   */
  virtual void line_horz(vertex_type v0, vertex_type v1, color::value_type color)
  {
    if (v0.x > v1.x) {
      const std::int16_t t = v0.x; v0.x = v1.x; v1.x = t;
    }
    rect_type r = { v0.x, v0.y, static_cast<std::int16_t>(v1.x + 1), static_cast<std::int16_t>(v0.y + 1) };
    fill(r, color);
  }


  /**
   * Draw a vertical line: one conversion, a strided fill
   */
  virtual void line_vert(vertex_type v0, vertex_type v1, color::value_type color)
  {
    if (v0.y > v1.y) {
      const std::int16_t t = v0.y; v0.y = v1.y; v1.y = t;
    }
    rect_type r = { v0.x, v0.y, static_cast<std::int16_t>(v0.x + 1), static_cast<std::int16_t>(v1.y + 1) };
    fill(r, color);
  }


  /**
   * Draw a box (filled rectangle)
   * \param rect Box bounding, left/top is inside, right/bottom is outside the box
   */
  virtual void box(const rect_type& rect, color::value_type color)
  {
    fill(rect, color);
  }


  /**
   * Write a block of ARGB pixels (alpha ignored), clipped to the screen
   */
  virtual void blit(const rect_type& rect, const color::value_type* pixels, std::size_t stride)
  {
    if (buffer_ == nullptr) {
      return;
    }
    rect_type r = rect;
    std::size_t skip_x = 0U, skip_y = 0U;
    if (r.left < 0) { skip_x = static_cast<std::size_t>(-r.left); r.left = 0; }
    if (r.top  < 0) { skip_y = static_cast<std::size_t>(-r.top);  r.top  = 0; }
    if (!clip(r)) {
      return;
    }
    const color::value_type* row = pixels + skip_y * stride + skip_x;
    for (std::int16_t y = r.top; y < r.bottom; ++y, row += stride) {
      std::uint16_t* dst = buffer_ + index_of(r.left, y);
      const color::value_type* src = row;
      for (std::int16_t x = r.left; x < r.right; ++x, dst += STEP_X) {
        *dst = color::color_to_RGB565(*src++);
      }
    }
    mark_rect(r);
  }


private:

  // buffer index of a logical vertex on the screen
  static inline std::ptrdiff_t index_of(std::int16_t x, std::int16_t y)
  {
    return ORIGIN + static_cast<std::ptrdiff_t>(x) * STEP_X + static_cast<std::ptrdiff_t>(y) * STEP_Y;
  }


  // clip a rect (right / bottom outside) to the screen, false if nothing is left
  static inline bool clip(rect_type& r)
  {
    if (r.left < 0) { r.left = 0; }
    if (r.top  < 0) { r.top  = 0; }
    if (r.right  > static_cast<std::int16_t>(Screen_Size_X)) { r.right  = static_cast<std::int16_t>(Screen_Size_X); }
    if (r.bottom > static_cast<std::int16_t>(Screen_Size_Y)) { r.bottom = static_cast<std::int16_t>(Screen_Size_Y); }
    return (r.left < r.right) && (r.top < r.bottom);
  }


  // fill a (clipped) logical rect with one color
  void fill(const rect_type& rect, color::value_type color)
  {
    rect_type r = rect;
    if ((buffer_ == nullptr) || !clip(r)) {
      return;
    }
    const std::uint16_t pixel = color::color_to_RGB565(color);
    // Fill contiguous panel rows even when the logical screen is rotated.
    vertex_type a = to_panel({ r.left, r.top });
    vertex_type b = to_panel({ static_cast<std::int16_t>(r.right - 1), static_cast<std::int16_t>(r.bottom - 1) });
    util::min_max_swap(a.x, b.x);
    util::min_max_swap(a.y, b.y);
    const std::size_t count = static_cast<std::size_t>(b.x - a.x + 1);
    for (std::int16_t y = a.y; y <= b.y; ++y) {
      std::uint16_t* row = buffer_ + static_cast<std::ptrdiff_t>(y) * PANEL_LINE_ + a.x;
      for (std::size_t x = 0U; x < count; ++x) {
        row[x] = pixel;
      }
    }
    mark_line(static_cast<std::uint16_t>(a.y));
    mark_line(static_cast<std::uint16_t>(b.y));
  }


  // a panel line was drawn
  inline void mark_line(std::uint16_t line)
  {
    if (line < first_) { first_ = line; }
    if (line >= end_)  { end_ = static_cast<std::uint16_t>(line + 1U); }
  }


  // the panel lines of a (clipped) logical rect were drawn: the line of the panel depends on one logical axis
  // only, so the two opposite corners give the first and the last line
  inline void mark_rect(const rect_type& r)
  {
    mark_line(static_cast<std::uint16_t>(index_of(r.left, r.top) / PANEL_LINE_));
    mark_line(static_cast<std::uint16_t>(index_of(static_cast<std::int16_t>(r.right - 1), static_cast<std::int16_t>(r.bottom - 1)) / PANEL_LINE_));
  }


  std::uint16_t* buffer_;   // the frame buffer, Native_X * Native_Y pixels
  std::uint16_t  first_;    // first panel line drawn since the last present()
  std::uint16_t  end_;      // last panel line drawn + 1 (first_ >= end_: none)
};

} // namespace head
} // namespace vic

#endif  // _VIC_HEAD_RGB565_H_
