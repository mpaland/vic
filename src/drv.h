///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2014-2020, PALANDesign Hannover, Germany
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
// \brief Driver base class and head interface functions
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_DRV_H_
#define _VIC_DRV_H_

#include "util.h"
#include "color.h"
#include "io.h"     // hardware dependent IO access


namespace vic {

namespace sprite { class base; }
namespace shader { class output; }
namespace head   { template<std::uint16_t Screen_Size_X, std::uint16_t Screen_Size_Y, std::size_t Head_Count>  class multihead;
                   template<std::uint16_t Screen_Size_X, std::uint16_t Screen_Size_Y, std::size_t Plane_Count, color::format_type Format> class framebuffer;
                   template<std::uint16_t Screen_Size_X, std::uint16_t Screen_Size_Y, std::uint16_t Border_X, std::uint16_t Border_Y, std::uint16_t Wear_Cell> class burnin_guard; }


class drv
{
  // friends which can access protected functions
  friend class dc;
  friend class tc;
  friend class shader::output;
  friend class sprite::base;
  template<std::uint16_t, std::uint16_t, std::size_t> friend class head::multihead;
  template<std::uint16_t, std::uint16_t, std::size_t, color::format_type> friend class head::framebuffer;
  template<std::uint16_t, std::uint16_t, std::uint16_t, std::uint16_t, std::uint16_t> friend class head::burnin_guard;

public:

  /**
   * Display orientation, the driver takes care of screen rotation
   * Set the orientation so that (0,0) is always top/left
   */
  typedef enum tag_orientation_type
  {
    orientation_0 = 0,    //   0° one to one
    orientation_90,       //  90° clockwise
    orientation_180,      // 180° clockwise
    orientation_270,      // 270° clockwise
    orientation_0m,       //   0°            vertical screen mirror
    orientation_90m,      //  90° clockwise, vertical screen mirror
    orientation_180m,     // 180° clockwise, vertical screen mirror
    orientation_270m      // 270° clockwise, vertical screen mirror
  } orientation_type;

  ///////////////////////////////////////////////////////////////////////////////

protected:
  const std::uint16_t     screen_size_x_;     // screen (buffer) width  in pixel (graphic) or chars (alpha)
  const std::uint16_t     screen_size_y_;     // screen (buffer) height in pixel (graphic) or chars (alpha)
  const std::uint16_t     viewport_size_x_;   // viewport (display) width in pixel (graphic) or chars (alpha)
  const std::uint16_t     viewport_size_y_;   // viewport (display) height in pixel (graphic) or chars (alpha)
  const orientation_type  orientation_;       // hardware orientation/rotation  of the display
  const std::uint16_t     screen_density_;    // pixels per inch of the display
  vertex_type             viewport_;          // viewport top/left corner (x offset to screen)


  /**
   * ctor
   * \param screen_size_x Screen (buffer) width in pixel on graphic displays or chars on text displays
   * \param screen_size_y Screen (buffer) height  in pixel on graphic displays or chars on text displays
   * \param viewport_size_x Viewport (physical) width in pixel on graphic displays or chars on text displays
   * \param viewport_size_y Viewport (physical) height  in pixel on graphic displays or chars on text displays
   * \param viewport_x X offset within the screen, relative to top/left corner
   * \param viewport_y Y offset within the screen, relative to top/left corner
   * \param orientation Orientation of the display
   * \param density Pixels per inch of the display. The default of 127 is one pixel per 0.2 mm, the unit of layout.h
   */
  drv(std::uint16_t screen_size_x,   std::uint16_t screen_size_y,
      std::uint16_t viewport_size_x, std::uint16_t viewport_size_y,
      std::int16_t  viewport_x = 0U, std::int16_t  viewport_y = 0U,
      orientation_type orientation = orientation_0,
      std::uint16_t density = 127U)
    : screen_size_x_(screen_size_x)
    , screen_size_y_(screen_size_y)
    , viewport_size_x_(viewport_size_x)
    , viewport_size_y_(viewport_size_y)
    , orientation_(orientation)
    , screen_density_(density > 0U ? density : static_cast<std::uint16_t>(127U))
    , viewport_({ viewport_x, viewport_y })
  { }


  /////////////////////////////////////////////////////////////////////////////
  // M A N D A T O R Y   D R I V E R   F U N C T I O N S
  //
  // All pure virtual functions in this section are MANDATORY driver functions!
  // Every driver MUST implement them - even if unsupported
public:

  /**
   * Driver init
   */
  virtual void init(void) = 0;


  /**
   * Driver shutdown
   */
  virtual void shutdown(void) = 0;


  /**
   * Returns the driver version and name
   * \return Driver version and name
   */
  virtual const char* version(void) const = 0;


  /**
   * Returns the display capability: graphic or alpha numeric
   * \return True if graphic display type
   */
  virtual bool is_graphic(void) const = 0;


  ///////////////////////////////////////////////////////////////////////////////
  // C O M M O N  F U N C T I O N S
  //

protected:

  /**
   * Clear screen, set all pixels off, delete all characters or fill screen with background/blank color
   * \param bg_color Backgound/erase color, defines normally the default color of the display
   */
  virtual void cls(color::value_type bg_color = color::none)
  {
    (void)bg_color;
  }


  /**
   * Primitive rendering is done. May be overridden by driver to update the display,
   * frame buffer or something else (like copy RAM / rendering buffer to screen)
   */
  virtual void present()
  { }


  ///////////////////////////////////////////////////////////////////////////////
  // G R A P H I C   F U N C T I O N S
  //
  // These are fallback functions if the head does not implement them

  /**
   * Set pixel in given color
   * \param vertex Pixel coordinates
   * \param color Color of pixel in ARGB format, alpha channel is/maybe ignored
   */
  virtual void pixel_set(vertex_type vertex, color::value_type color)
  {
    (void)vertex; (void)color;
  }


  /**
   * Return the color of the pixel
   * A head which can't read its pixels back returns color::none ("unknown"), the drawing context
   * then blends against its background color. Put the framebuffer head in front of such a head
   * if the real pixels are needed (anti aliasing on non uniform backgrounds, sprites, fill).
   * \param vertex Vertex of the pixel
   * \return Color of pixel in ARGB format with opaque alpha, color::none if the head can't read
   */
  virtual color::value_type pixel_get(vertex_type vertex)
  {
    (void)vertex;
    return color::none;
  }


  /**
   * Write a block of pixels (bit block transfer)
   * This is the one shot transfer of a rectangular pixel block, e.g. the flush of a framebuffer or the
   * output of a bitmap. Heads with an autoincrementing GRAM window should override it and stream the
   * block with one address setup.
   * This is a slow fallback implementation which clips the block to the screen and sets every pixel
   * \param rect Destination rect on the screen, right and bottom are outside the rect
   * \param pixels Pixel block in ARGB format, row major, first pixel is the left/top pixel of rect
   * \param stride Distance between two rows in pixels, normally rect.width()
   */
  virtual void blit(const rect_type& rect, const color::value_type* pixels, std::size_t stride)
  {
    rect_type r = rect;
    std::size_t skip_x = 0U, skip_y = 0U;
    if (r.left < 0) {
      skip_x = static_cast<std::size_t>(-r.left);
      r.left = 0;
    }
    if (r.top < 0) {
      skip_y = static_cast<std::size_t>(-r.top);
      r.top = 0;
    }
    if (r.right > static_cast<std::int16_t>(screen_width())) {
      r.right = static_cast<std::int16_t>(screen_width());
    }
    if (r.bottom > static_cast<std::int16_t>(screen_height())) {
      r.bottom = static_cast<std::int16_t>(screen_height());
    }
    if ((r.left >= r.right) || (r.top >= r.bottom)) {
      return;
    }
    const color::value_type* row = pixels + skip_y * stride + skip_x;
    for (std::int16_t y = r.top; y < r.bottom; ++y, row += stride) {
      const color::value_type* p = row;
      for (std::int16_t x = r.left; x < r.right; ++x) {
        pixel_set({ x, y }, *p++);
      }
    }
  }


  /**
   * Write a block of pixels which are numbers of colors, a byte per pixel
   * The default looks the colors up and uses blit() in pieces of a row. A head with an autoincrementing GRAM window can
   * override it and stream the block with one address setup.
   * \param rect Destination rect on the screen, right and bottom are outside the rect
   * \param pixels Pixel block, row major, first pixel is the left/top pixel of rect
   * \param stride Distance between two rows in pixels, normally rect.width()
   * \param palette The colors in ARGB format
   * \param colors Number of colors in the palette
   */
  virtual void blit_palette(const rect_type& rect, const std::uint8_t* pixels, std::size_t stride, const color::value_type* palette, std::size_t colors)
  {
    (void)colors;
    color::value_type line[32];
    for (std::int16_t y = rect.top; y < rect.bottom; ++y, pixels += stride) {
      const std::uint8_t* p = pixels;
      for (std::int16_t x = rect.left; x < rect.right; ) {
        const std::int16_t n = ((rect.right - x) > 32) ? static_cast<std::int16_t>(32) : static_cast<std::int16_t>(rect.right - x);
        for (std::int16_t i = 0; i < n; ++i) {
          line[i] = palette[*p++];
        }
        const rect_type r = { x, y, static_cast<std::int16_t>(x + n), static_cast<std::int16_t>(y + 1) };
        blit(r, line, static_cast<std::size_t>(n));
        x = static_cast<std::int16_t>(x + n);
      }
    }
  }


  /**
   * Write a block of pixels which is stored in a display format (raw bit block transfer)
   * This is the fast path of a framebuffer: a head whose display takes the pixels in this format streams the
   * block with one address setup and without the conversion of every pixel to ARGB and back.
   * The default takes no format: the caller converts the block and uses blit().
   * \param rect Destination rect on the screen, right and bottom are outside the rect
   * \param data Pixel block in the given format, row major, first pixel is the left/top pixel of rect:
   *             format_RGB565   two bytes per pixel, low byte first
   *             format_RGB332   one byte per pixel
   *             format_ARGB8888 four bytes per pixel: blue, green, red, alpha
   * \param stride Distance between two rows in bytes
   * \param format Format of the pixels
   * \return true if the block is written, false if the head does not take the format (nothing is written)
   */
  virtual bool blit_raw(const rect_type& rect, const std::uint8_t* data, std::size_t stride, color::format_type format)
  {
    (void)rect; (void)data; (void)stride; (void)format;
    return false;
  }


  /**
   * Draw a horizontal line in the given color, width is one pixel
   * This is a slow fallback implementation which should be overridden by a high speed driver implementation
   * \param v0 Start vertex, included in line
   * \param v1 End vertex, included in line, y component is ignored
   * \param color Line color
   */
  virtual void line_horz(vertex_type v0, vertex_type v1, color::value_type color)
  {
    util::min_max_swap(v0.x, v1.x);   // set v0 to min x, keep the y of v0
    for (; v0.x <= v1.x; ++v0.x) {
      pixel_set(v0, color);
    }
  }


  /**
   * Draw a vertical line in the given color, width is one pixel
   * This is a slow fallback implementation which should be overridden by a high speed driver implementation
   * \param v0 Start vertex, included in line
   * \param v1 End vertex, included in line, x component is ignored
   * \param color Line color
   */
  virtual void line_vert(vertex_type v0, vertex_type v1, color::value_type color)
  {
    util::min_max_swap(v0.y, v1.y);   // set v0 to min y, keep the x of v0
    for (; v0.y <= v1.y; ++v0.y) {
      pixel_set(v0, color);
    }
  }


  /**
   * Draw a box (filled rectangle) in given color
   * This is a slow fallback implementation which should be overridden by a high speed driver implementation
   * \param rect Box bounding, included in box
   * \param color Box color
   */
  virtual void box(const rect_type& rect, color::value_type color)
  {
    if (rect.right <= rect.left) {
      // empty or not normalized rect
      return;
    }
    // right and bottom are outside the rect, line_horz includes its end vertex
    for (std::int_fast16_t y = rect.top; y < rect.bottom; ++y) {
      line_horz({ rect.left, static_cast<std::int16_t>(y) }, { static_cast<std::int16_t>(rect.right - 1), static_cast<std::int16_t>(y) }, color);
    }
  }


  /**
   * Move display area
   * This is a slow fallback implementation which should be overridden by a high speed driver implementation
   * \param source Source rect
   * \param destination Destination top/left vertex
   */
  virtual void move(const rect_type& source, vertex_type destination)
  {
    if (source.left < destination.x) {
      if (source.top < destination.y) {
        for (std::int_fast16_t dy = destination.y + source.height() - 1, sy = source.bottom - 1; dy >= destination.y; --dy, --sy) {
          for (std::int_fast16_t dx = destination.x + source.width() - 1, sx = source.right - 1; dx >= destination.x; --dx, --sx) {
            pixel_set({ static_cast<std::int16_t>(dx), static_cast<std::int16_t>(dy) }, pixel_get({ static_cast<std::int16_t>(sx), static_cast<std::int16_t>(sy) }));
          }
        }
      }
      else {
        for (std::int_fast16_t dy = destination.y, sy = source.top; dy < destination.y + source.height(); ++dy, ++sy) {
          for (std::int_fast16_t dx = destination.x + source.width() - 1, sx = source.right - 1; dx >= destination.x; --dx, --sx) {
            pixel_set({ static_cast<std::int16_t>(dx), static_cast<std::int16_t>(dy) }, pixel_get({ static_cast<std::int16_t>(sx), static_cast<std::int16_t>(sy) }));
          }
        }
      }
    }
    else {
      if (source.top < destination.y) {
        for (std::int_fast16_t dy = destination.y + source.height() - 1, sy = source.bottom - 1; dy >= destination.y; --dy, --sy) {
          for (std::int_fast16_t dx = destination.x, sx = source.left; dx < destination.x + source.width(); ++dx, ++sx) {
            pixel_set({ static_cast<std::int16_t>(dx), static_cast<std::int16_t>(dy) }, pixel_get({ static_cast<std::int16_t>(sx), static_cast<std::int16_t>(sy) }));
          }
        }
      }
      else {
        for (std::int_fast16_t dy = destination.y, sy = source.top; dy < destination.y + source.height(); ++dy, ++sy) {
          for (std::int_fast16_t dx = destination.x, sx = source.left; dx < destination.x + source.width(); ++dx, ++sx) {
            pixel_set({ static_cast<std::int16_t>(dx), static_cast<std::int16_t>(dy) }, pixel_get({ static_cast<std::int16_t>(sx), static_cast<std::int16_t>(sy) }));
          }
        }
      }
    }
  }


  ///////////////////////////////////////////////////////////////////////////////
  // A L P H A   T E X T   F U N C T I O N S
  //
  // These are fallback functions if the head does not implement them

  /**
   * Output a single ASCII/UNICODE char at the actual cursor position
   * The cursor position is moved by the char width (distance)
   * \param ch Output character in 16 bit ASCII/UNICODE (NOT UTF-8) format, 00-7F is compatible with ASCII
   */
  virtual void text_out(std::uint16_t ch)
  {
    (void)ch;
  }


  /**
   * Render an UTF-8 / ASCII coded string at the actual cursor position
   * \param string Output string in UTF-8/ASCII format, zero terminated
   * \return Number of written characters, not bytes (as an UTF-8 character may consist out of more bytes)
   */
  virtual std::uint16_t text_out(const std::uint8_t* string)
  {
    std::uint16_t cnt = 0U;
    for (std::uint16_t ch = util::utf8_decode(string); ch != 0U; ch = util::utf8_decode(string)) {
      // handling of special chars
      if (ch == 0x0AU) {
        // LF: X = 0, Y = next line
      }
      else if (ch == 0x0DU) {
        // CR: X = 0
      }
      else {
        text_out(ch);
      }
      cnt++;
    }
    present();
    return cnt;
  }


  /**
   * Set the new text position
   * \param pos Position in chars on text displays (0/0 is left/top)
   */
  virtual void text_set_pos(vertex_type pos)
  {
    (void)pos;
  }


  /**
   * Set inverse text mode
   * \param inverse Set normal or inverse video
   */
  virtual void text_set_inverse(bool inverse)
  {
    (void)inverse;
  }


  /**
   * Mark the following output as a picture whose colors are meant as they are, like a photo
   * An e-paper head swaps black and white, so a screen which is made for a dark display is black on white paper.
   * It does not swap them in the picture mode. All other heads ignore it
   * \param enable True for a picture, false for normal drawing (default)
   */
  virtual void picture_mode(bool enable = true)
  {
    (void)enable;
  }


  /**
   * Clear the actual line from cursor pos (included) to end of line
   */
  virtual void text_clear_eol()
  { }


  /**
   * Clear the actual line from start to cursor pos (included)
   */
  virtual void text_clear_sol()
  { }


  /**
   * Clear the actual line
   */
  virtual void text_clear_line()
  { }


  ///////////////////////////////////////////////////////////////////////////////
  // S C R E E N   /   V I E W P O R T   F U N C T I O N S
  //

public:

  /**
   * Returns the screen (buffer) width
   * \return Screen width in pixel or chars
   */
  inline std::uint16_t screen_width() const
  {
    return screen_size_x_;
  }


  /**
   * Returns the screen (buffer) height
   * \return Screen height in pixel or chars
   */
  inline std::uint16_t screen_height() const
  {
    return screen_size_y_;
  }


  /**
   * Returns the pixel density of the display, a head states it with its template parameter Density
   * \return Pixels per inch, 127 if the head does not state it
   */
  inline std::uint16_t screen_density() const
  {
    return screen_density_;
  }


  /**
   * Returns true if the given vertex is within the screen area
   * \param v Vertex in screen coordinates
   * \return true if the given vertex is within the screen area
   */
  inline bool screen_is_inside(vertex_type v) const
  {
    return (v.x < screen_size_x_) && (v.y < screen_size_y_) && (v.x >= 0) && (v.y >= 0);
  }


  /**
   * Returns the viewport (display) width
   * \return Viewport width in pixel or chars
   */
  inline std::uint16_t viewport_width() const
  {
    return viewport_size_x_;
  }


  /**
   * Returns the viewport (display) height
   * \return Viewport height in pixel or chars
   */
  inline std::uint16_t viewport_height() const
  {
    return viewport_size_y_;
  }


  /**
   * Returns true, if the given vertex is within the visible viewport
   * \param v Vertex in screen coordinates
   * \return true if the given vertex is within the viewport area
   */
  inline bool viewport_is_inside(vertex_type v) const
  {
    return (v.x >= viewport_.x) && (v.x < (viewport_.x + viewport_size_x_)) &&
           (v.y >= viewport_.y) && (v.y < (viewport_.y + viewport_size_y_));
  }


  /**
   * Set the new viewport origin
   * \param v New viewport origin in screen coordinates
   */
  inline virtual void viewport_set(vertex_type v)
  {
    viewport_ = v;
    present(); // refresh the screen
  }


  /**
   * Get the actual viewport origin
   * \return Viewport origin in screen coordinates
   */
  inline virtual vertex_type viewport_get() const
  {
    return viewport_;
  }


  ///////////////////////////////////////////////////////////////////////////////
  // F R A M E B U F F E R
  //

  /**
   * Set the given framebuffer plane index as active display
   * \param plane The index of the framebuffer/plane to display, 0 for 1st
   * \param alpha Alpha level, 0 = opaque/active, 255 = complete transparent/disabled
   */
  virtual bool framebuffer_set_display(std::size_t plane, std::uint8_t alpha = 0U)
  {
    (void)plane; (void)alpha;
    return false;
  }


 /**
  * Use the given framebuffer plane as read/write buffer
  * \param plane The index of the framebuffer/plane to access, 0 for 1st
  */
  virtual bool framebuffer_set_access(std::size_t plane)
  {
    (void)plane;
    return false;
  }


  /**
   * Returns the number of available framebuffers/planes. 1 if no framebuffer support (so just one buffer)
   * \return Number of frame buffers
   */
  virtual std::size_t framebuffer_get_count() const
  {
    return 1U;
  }


  ///////////////////////////////////////////////////////////////////////////////
  // D I S P L A Y   C O N T R O L
  //

  /**
   * Enable/disable the display
   * \param enable True to switch the display on, false to switch it off (standby, powersave)
   */
  virtual void display_enable(bool enable = true)
  {
    (void)enable;
  }


  /**
   * Set display or backlight brightness
   * \param level 0: dark, backlight off; 255: maximum brightness, backlight full on
   */
  virtual void display_brightness(std::uint8_t level)
  {
    (void)level;
  }


  /**
   * Set display contrast brightness
   * \param level 0: minimum; 255: maximum
   */
  virtual void display_contrast(std::uint8_t level)
  {
    (void)level;
  }


  /**
   * Set the screen offset: the display shows its picture memory from this position on and wraps around at the end
   * This is the scrolling of the display controller. Drawing goes on in memory coordinates and nothing is copied: to scroll
   * by some pixels, set the offset and draw only the part that came into view. An offset of { 0, 0 } is the normal picture.
   * The new offset is visible with the next present() at the latest.
   * \param position Memory position which is shown at the left / top edge of the screen, taken modulo the screen size
   * \return False if the head can't do this at all (the default) or not in this direction. The offset is unchanged then
   */
  virtual bool set_offset(vertex_type position)
  {
    (void)position;
    return false;
  }


  ///////////////////////////////////////////////////////////////////////////////
  // H E L P E R S   F O R   T H E   S C R E E N   O F F S E T   O F   A   H E A D
  //

protected:

  /**
   * Get an offset in the range of the screen
   * \param position Any position, also negative
   * \return Position modulo the screen size
   */
  inline vertex_type offset_modulo(vertex_type position) const
  {
    const std::int32_t x = position.x % static_cast<std::int32_t>(screen_size_x_);
    const std::int32_t y = position.y % static_cast<std::int32_t>(screen_size_y_);
    return { static_cast<std::int16_t>(x < 0 ? x + screen_size_x_ : x), static_cast<std::int16_t>(y < 0 ? y + screen_size_y_ : y) };
  }


  /**
   * For controllers with a display start line: get the memory line which has to be shown first
   * \param position Offset of the screen
   * \param along_x True if the lines of the controller are the columns of the (rotated) screen
   * \param mirror True if the logical position 0 is the last memory line, so if the head mirrors the memory address.
   *               False if the controller mirrors the output of the lines only
   * \param line Resulting memory line, 0 .. screen size - 1, unchanged if the offset is not possible
   * \return False if the offset has a part in the other direction
   */
  inline bool offset_line(vertex_type position, bool along_x, bool mirror, std::uint16_t& line) const
  {
    const vertex_type o = offset_modulo(position);
    if ((along_x ? o.y : o.x) != 0) {
      return false;
    }
    const std::uint16_t pos = static_cast<std::uint16_t>(along_x ? o.x : o.y);
    line = (mirror && (pos != 0U)) ? static_cast<std::uint16_t>((along_x ? screen_size_x_ : screen_size_y_) - pos) : pos;
    return true;
  }


  /**
   * For heads with the picture in RAM: the screen with an offset consists of up to four parts of the picture
   * \param index Part 0 .. 3
   * \param position Offset of the screen, in the range of the screen (offset_modulo())
   * \param view Visible part of the screen, right and bottom are outside
   * \param source Resulting part of the picture, right and bottom are outside
   * \param destination Resulting left / top position of the part, relative to the view
   * \return False if this part is empty
   */
  inline bool offset_part(std::uint_fast8_t index, vertex_type position, const rect_type& view, rect_type& source, vertex_type& destination) const
  {
    // the first part of an axis is shown from 0 on, the second one is the wrapped around begin of the picture
    const bool wrap_x = (index & 1U) != 0U, wrap_y = (index & 2U) != 0U;
    const std::int32_t shift_x = wrap_x ? position.x - static_cast<std::int32_t>(screen_size_x_) : position.x;   // picture = screen + shift
    const std::int32_t shift_y = wrap_y ? position.y - static_cast<std::int32_t>(screen_size_y_) : position.y;
    std::int32_t left   = wrap_x ? -shift_x : 0;
    std::int32_t top    = wrap_y ? -shift_y : 0;
    std::int32_t right  = static_cast<std::int32_t>(screen_size_x_) - (wrap_x ? 0 : shift_x);
    std::int32_t bottom = static_cast<std::int32_t>(screen_size_y_) - (wrap_y ? 0 : shift_y);
    if (left   < view.left)   { left   = view.left; }
    if (top    < view.top)    { top    = view.top; }
    if (right  > view.right)  { right  = view.right; }
    if (bottom > view.bottom) { bottom = view.bottom; }
    if ((left >= right) || (top >= bottom)) {
      return false;
    }
    source      = { static_cast<std::int16_t>(left + shift_x),  static_cast<std::int16_t>(top + shift_y),
                    static_cast<std::int16_t>(right + shift_x), static_cast<std::int16_t>(bottom + shift_y) };
    destination = { static_cast<std::int16_t>(left - view.left), static_cast<std::int16_t>(top - view.top) };
    return true;
  }

};

} // namespace vic

#endif  // _VIC_DRV_H_
