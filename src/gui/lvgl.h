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
// \brief LVGL adapter: a vic head is the display of the LVGL GUI framework (LVGL 9)
// LVGL renders into its own buffer, the flush callback hands every rendered area
// to the head with one blit(), the last area of a refresh ends with one present().
// LVGL's XRGB8888 pixel is vic's ARGB8888 color word, no pixel is converted.
// Any head works: a memory mapped display, a framebuffer head in front of a
// serial display, a multihead, the PC heads, ...
//
// Rules:
// - lv_init() is called before the adapter is created, and every LVGL call
//   (lv_timer_handler() too) comes from one thread
// - the render buffer holds XRGB8888 pixels (4 byte/pixel), aligned to 4 byte;
//   a tenth of the screen is a good start
// - LVGL's tick (lv_tick_set_cb()) and its input devices belong to the
//   application: vic has no clock and no input
// - the folder above lvgl/ is on the include path ("lvgl/lvgl.h")
// - little endian CPUs: LVGL stores XRGB8888 as the bytes B, G, R, X
//
// Usage:
// vic::head::windows<480, 272> head;                       // any head
// static std::uint32_t buf[480U * 27U];                    // render buffer, a tenth of the screen
// lv_init();
// lv_tick_set_cb(my_ms_tick);                              // the application's millisecond clock
// vic::gui::lvgl gui(head, buf, sizeof(buf));              // LVGL draws on the head
// ...                                                      // build the screen with lv_* calls
// for (;;) { my_sleep_ms(lv_timer_handler()); }
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_GUI_LVGL_H_
#define _VIC_GUI_LVGL_H_

#include "../dc.h"

#include "lvgl/lvgl.h"


// defines the adapter name and version
#define VIC_GUI_LVGL_VERSION   "LVGL adapter 1.00"

namespace vic {
namespace gui {


class lvgl
{
public:

  /**
   * ctor, creates the LVGL display with the size of the head
   * lv_init() must be called before
   * \param head The head LVGL draws on
   * \param buffer Render buffer for XRGB8888 pixels, aligned to 4 byte, must stay valid while the adapter lives
   * \param buffer_size Size of the render buffer in bytes, at least one screen line
   */
  lvgl(drv& head, void* buffer, std::uint32_t buffer_size)
    : dc_(head)
    , display_(lv_display_create(static_cast<std::int32_t>(head.screen_width()), static_cast<std::int32_t>(head.screen_height())))
  {
    // LVGL's pixels are final, the blit goes to the head in one piece
    dc_.alpha_blending_enable(false);
    // the head presents once per refresh: the lock is held, the last area of a refresh releases it for one present()
    dc_.present_lock();

    lv_display_set_color_format(display_, LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_buffers(display_, buffer, nullptr, buffer_size, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_user_data(display_, this);
    lv_display_set_flush_cb(display_, &flush);
  }


  /**
   * dtor, deletes the LVGL display
   */
  ~lvgl()
  {
    lv_display_delete(display_);
  }


  // LVGL keeps the address of the adapter
  lvgl(const lvgl&) = delete;
  lvgl& operator=(const lvgl&) = delete;


  /**
   * The LVGL display of the head, e.g. for lv_indev_set_display() or lv_display_get_screen_active()
   * \return LVGL display
   */
  inline lv_display_t* display() const
  {
    return display_;
  }


  /**
   * The drawing context of the flush, a shader added here (zoom, offset, ...) works on every LVGL pixel
   * \return Drawing context
   */
  inline dc& context()
  {
    return dc_;
  }


private:

  // LVGL flush callback: one rendered area to the head
  static void flush(lv_display_t* disp, const lv_area_t* area, std::uint8_t* px_map)
  {
    lvgl& self = *static_cast<lvgl*>(lv_display_get_user_data(disp));

    const rect_type rect = {
      static_cast<std::int16_t>(area->x1),
      static_cast<std::int16_t>(area->y1),
      static_cast<std::int16_t>(area->x2 + 1),     // LVGL's area includes x2 / y2, vic's rect not
      static_cast<std::int16_t>(area->y2 + 1)
    };
    const std::size_t stride = static_cast<std::size_t>(lv_draw_buf_width_to_stride(static_cast<std::uint32_t>(lv_area_get_width(area)), LV_COLOR_FORMAT_XRGB8888)) / 4U;

    // px_map is LVGL's draw buffer (the render buffer), aligned to 4 byte: its pixels are 32 bit words
    self.dc_.blit(rect, static_cast<const color::value_type*>(static_cast<const void*>(px_map)), stride);

    if (lv_display_flush_is_last(disp)) {
      self.dc_.present_lock(false);     // present()
      self.dc_.present_lock();
    }
    lv_display_flush_ready(disp);
  }


  dc            dc_;          // drawing context on the head
  lv_display_t* display_;     // LVGL display
};

} // namespace gui
} // namespace vic

#endif  // _VIC_GUI_LVGL_H_
