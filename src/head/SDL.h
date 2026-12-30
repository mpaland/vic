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
// \brief SDL head, emulates a display in an SDL window on Windows, Linux (X11
//        and Wayland) and macOS.
//        The only dependency is SDL 3.2 or later (CMake: SDL3::SDL3).
//        Setup the desired screen and viewport size as template parameter.
//        present() services the SDL event queue, read the input with an
//        event watch (SDL_AddEventWatch()).
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_HEAD_SDL_H_
#define _VIC_HEAD_SDL_H_

#include "../drv.h"

#include <cstdio>
#include <cstdlib>
#include <SDL3/SDL.h>


// defines the head name and version
#define VIC_HEAD_SDL_VERSION   "SDL head 1.00"


namespace vic {
namespace head {


/**
 * SDL head
 * \param Screen_Size_X Screen (buffer) width
 * \param Screen_Size_Y Screen (buffer) height
 * \param Viewport_Size_X Viewport (window) width
 * \param Viewport_Size_Y Viewport (window) height
 * \param Density Pixels per inch of the display, see drv::screen_density(). 127 is one pixel per 0.2 mm
 */
template<std::uint16_t Screen_Size_X, std::uint16_t Screen_Size_Y,
         std::uint16_t Viewport_Size_X = Screen_Size_X, std::uint16_t Viewport_Size_Y = Screen_Size_Y,
         std::uint16_t Density = 127U>   // pixels per inch of the panel, 127: one layout unit (0.2 mm) is one pixel
class sdl final : public drv
{
  static_assert((Viewport_Size_X <= Screen_Size_X) && (Viewport_Size_Y <= Screen_Size_Y), "the viewport must fit into the screen");

public:

  // the screen as constants, e.g. for a layout which the compiler works out (layout.h)
  static constexpr std::uint16_t width   = Screen_Size_X;    // screen width in pixels
  static constexpr std::uint16_t height  = Screen_Size_Y;    // screen height in pixels
  static constexpr std::uint16_t density = Density;          // pixels per inch

  /**
   * ctor
   * \param viewport_x Viewport x position (left) on the screen, relative to top/left screen corner
   * \param viewport_y Viewport y position (top)  on the screen, relative to top/left screen corner
   * \param window_x Window x position on the desktop
   * \param window_y Window y position on the desktop
   * \param zoom_x X zoom factor
   * \param zoom_y Y zoom factor
   * \param caption Window caption, must be valid until init() is called
   */
  sdl(std::uint16_t viewport_x = 0U, std::uint16_t viewport_y = 0U,
      std::int16_t  window_x   = 0,  std::int16_t  window_y   = 0,
      std::uint8_t  zoom_x     = 1U, std::uint8_t  zoom_y     = 1U,
      const char*   caption    = "vic screen")
    : drv(Screen_Size_X, Screen_Size_Y,
          Viewport_Size_X, Viewport_Size_Y,
          static_cast<std::int16_t>(viewport_x), static_cast<std::int16_t>(viewport_y),
          orientation_0,
          Density)
    , caption_(caption)
    , window_x_(window_x)
    , window_y_(window_y)
    , zoom_x_(zoom_x)
    , zoom_y_(zoom_y)
    , window_(nullptr)
    , renderer_(nullptr)
    , texture_(nullptr)
    , offset_({ 0, 0 })
  { }


  /**
   * dtor
   * Shutdown the driver
   */
  ~sdl()
  {
    shutdown();
  }


  // the head owns the window
  sdl(const sdl&) = delete;
  sdl& operator=(const sdl&) = delete;


  /////////////////////////////////////////////////////////////////////////////
  // M A N D A T O R Y   D R I V E R   F U N C T I O N S
  //

  virtual void init()
  {
    // the video subsystem is reference counted, every head inits and quits it once
    if (!::SDL_InitSubSystem(SDL_INIT_VIDEO)) {
      std::fprintf(stderr, "vic SDL head: %s\n", ::SDL_GetError());
      return;
    }

    // fixed window size at the given position
    window_ = ::SDL_CreateWindow(caption_, viewport_width() * zoom_x_, viewport_height() * zoom_y_, SDL_WINDOW_HIDDEN);
    if (!window_) {
      std::fprintf(stderr, "vic SDL head: %s\n", ::SDL_GetError());
      ::SDL_QuitSubSystem(SDL_INIT_VIDEO);
      return;
    }
    ::SDL_SetWindowPosition(window_, window_x_, window_y_);
    ::SDL_ShowWindow(window_);
    ::SDL_SyncWindow(window_);

    // the viewport texture, scaled to the window with the zoom factors
    renderer_ = ::SDL_CreateRenderer(window_, nullptr);
    texture_  = renderer_ ? ::SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, Viewport_Size_X, Viewport_Size_Y) : nullptr;
    if (!texture_ || !::SDL_SetTextureScaleMode(texture_, SDL_SCALEMODE_NEAREST)) {
      std::fprintf(stderr, "vic SDL head: %s\n", ::SDL_GetError());
      shutdown();
      return;
    }

    cls();
    present();
  }


  virtual void shutdown()
  {
    if (!window_) {
      return;
    }
    if (texture_) {
      ::SDL_DestroyTexture(texture_);
      texture_ = nullptr;
    }
    if (renderer_) {
      ::SDL_DestroyRenderer(renderer_);
      renderer_ = nullptr;
    }
    ::SDL_DestroyWindow(window_);
    window_ = nullptr;
    ::SDL_QuitSubSystem(SDL_INIT_VIDEO);
  }


  inline virtual const char* version() const
  {
    return (const char*)VIC_HEAD_SDL_VERSION;
  }


  inline virtual bool is_graphic() const
  {
    // This SDL driver is a graphic display
    return true;
  }


  /**
   * Set the screen offset, any position is possible. It is visible with the next present()
   * \param position Memory position shown at the left / top edge of the screen
   */
  virtual bool set_offset(vertex_type position)
  {
    offset_ = offset_modulo(position);
    return true;
  }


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
    const std::uint32_t c = color::color_to_RGB888(bg_color);
    for (std::size_t i = 0U; i < sizeof(frame_buffer_) / sizeof(frame_buffer_[0]); ++i) {
      frame_buffer_[i] = c;
    }
  }


  /**
   * Rendering is done (copy the viewport of the frame buffer to the window)
   */
  virtual void present()
  {
    if (!texture_) {
      return;
    }

    // service the event queue, closing the window ends the program
    SDL_Event ev;
    while (::SDL_PollEvent(&ev)) {
      if ((ev.type == SDL_EVENT_QUIT) || (ev.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)) {
        std::exit(0);
      }
    }

    // the viewport origin, limited to the screen
    vertex_type vp = viewport_get();
    vp.x = static_cast<std::int16_t>((vp.x < 0) ? 0 : util::min2<int>(vp.x, Screen_Size_X - Viewport_Size_X));
    vp.y = static_cast<std::int16_t>((vp.y < 0) ? 0 : util::min2<int>(vp.y, Screen_Size_Y - Viewport_Size_Y));

    // copy the viewport to the texture (one part, up to four with a screen offset) and the texture (zoomed) to the window
    const rect_type view = { vp.x, vp.y, static_cast<std::int16_t>(vp.x + Viewport_Size_X), static_cast<std::int16_t>(vp.y + Viewport_Size_Y) };
    rect_type   src;
    vertex_type dst;
    for (std::uint_fast8_t part = 0U; part < 4U; ++part) {
      if (offset_part(part, offset_, view, src, dst)) {
        const SDL_Rect r = { dst.x, dst.y, src.width(), src.height() };
        ::SDL_UpdateTexture(texture_, &r, &frame_buffer_[static_cast<std::size_t>(src.top) * Screen_Size_X + static_cast<std::size_t>(src.left)],
                            static_cast<int>(Screen_Size_X * sizeof(std::uint32_t)));
      }
    }
    ::SDL_RenderTexture(renderer_, texture_, nullptr, nullptr);
    ::SDL_RenderPresent(renderer_);
  }


  ///////////////////////////////////////////////////////////////////////////////
  // G R A P H I C   F U N C T I O N S
  //

  /**
   * Set pixel in given color, the color doesn't change the actual drawing color
   * \param vertex Pixel coordinates
   * \param color Color of pixel in ARGB format
   */
  virtual inline void pixel_set(vertex_type vertex, color::value_type color)
  {
    // check limits
    if (!screen_is_inside(vertex)) {
      // out of bounds
      return;
    }

    frame_buffer_[static_cast<std::size_t>(vertex.y) * Screen_Size_X + static_cast<std::size_t>(vertex.x)] = color::color_to_RGB888(color);
  }


  /**
   * Get pixel color
   * \param vertex Vertex of the pixel
   * \return Color of pixel in ARGB format
   */
  virtual inline color::value_type pixel_get(vertex_type vertex)
  {
    // check limits
    if (!screen_is_inside(vertex)) {
      // out of bounds
      return color::none;
    }

    // return the color
    return color::RGB888_to_color(frame_buffer_[static_cast<std::size_t>(vertex.y) * Screen_Size_X + static_cast<std::size_t>(vertex.x)]);
  }


private:
  const char*         caption_;         // window caption
  const std::int16_t  window_x_;        // x coordinate of the window on the desktop
  const std::int16_t  window_y_;        // y coordinate of the window on the desktop
  const std::uint8_t  zoom_x_;          // x zoom factor of the window
  const std::uint8_t  zoom_y_;          // y zoom factor of the window
  SDL_Window*         window_;          // output window
  SDL_Renderer*       renderer_;        // renderer of the window
  SDL_Texture*        texture_;         // viewport texture in 0RGB format
  vertex_type         offset_;          // screen offset
  std::uint32_t       frame_buffer_[static_cast<std::size_t>(Screen_Size_X) * Screen_Size_Y];  // frame buffer in 0RGB format
};

} // namespace head
} // namespace vic

#endif  // _VIC_HEAD_SDL_H_
