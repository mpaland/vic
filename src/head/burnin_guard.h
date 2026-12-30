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
// \brief Burn-in protection head, sits in front of any other head.
// The pixels of OLEDs (and VFDs) age with the time and the brightness they are lit, so a picture
// which never changes burns in. This head
// - shifts the picture slowly over a small border, so the edges of the picture move
// - dims the display in stages and switches it off when nobody uses it
// - counts optionally how much every area of the display was lit (wear map)
// The drawing goes through to the display, there is no copy of the picture.
//
// Usage:
// vic::head::SSD1306<128, 64>            oled(device_handle);     // the display
// vic::head::burnin_guard<128, 64, 2, 2> guard(oled);             // border of 2 pixels, the application gets 124 x 60
// vic::dc                                _dc(guard);              // draw on the guard
// guard.init();                                                   // initializes the display as well
// guard.step();                                                   // call it periodically, e.g. every second
// guard.wake();                                                   // call it on every touch or key
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_HEAD_BURNIN_GUARD_H_
#define _VIC_HEAD_BURNIN_GUARD_H_

#include "../drv.h"


// defines the head name and version
#define VIC_HEAD_BURNIN_GUARD_VERSION   "Burn-in protection head 1.00"

namespace vic {
namespace head {


/**
 * Wear map of the burnin_guard head: one counter per cell of the display
 * \param Columns Count of cells in x direction
 * \param Rows Count of cells in y direction
 */
template<std::uint16_t Columns, std::uint16_t Rows>
class burnin_wear : public drv
{
public:
  /**
   * Get the wear of a cell
   * One count is about the wear of 1/16 step() with the complete cell in white and the maximum brightness, so with a step() per second
   * a counter lasts for more than 8 years. A counter stays at its maximum then
   * \param column Column of the cell, 0 is the left one of the display
   * \param row Row of the cell, 0 is the top one of the display
   * \return Counter of the cell, 0 if there is no such cell
   */
  inline std::uint32_t wear(std::uint16_t column, std::uint16_t row) const
  {
    return ((column < Columns) && (row < Rows)) ? wear_[static_cast<std::size_t>(row) * Columns + column] : 0U;
  }


  /**
   * Get the highest counter of the wear map
   */
  std::uint32_t wear_max() const
  {
    std::uint32_t m = 0U;
    for (std::size_t i = 0U; i < CELLS; ++i) {
      if (wear_[i] > m) { m = wear_[i]; }
    }
    return m;
  }


  // size of the wear map in cells
  static constexpr std::uint16_t wear_columns()
  { return Columns; }

  static constexpr std::uint16_t wear_rows()
  { return Rows; }


  /**
   * Access all counters, row by row, to store and restore them. The wear map starts with 0 after a reset, so an application
   * which wants to know the wear over the life time of the display has to store it
   * \return First counter, wear_size() is the size of all counters in bytes
   */
  inline std::uint32_t* wear_data()
  { return wear_; }

  inline const std::uint32_t* wear_data() const
  { return wear_; }

  static constexpr std::size_t wear_size()
  { return CELLS * sizeof(std::uint32_t); }

protected:
  static const std::size_t CELLS = static_cast<std::size_t>(Columns) * Rows;

  burnin_wear(std::uint16_t size_x, std::uint16_t size_y, std::uint16_t density)
    : drv(size_x, size_y, size_x, size_y, 0, 0, orientation_0, density)
  {
    for (std::size_t i = 0U; i < CELLS; ++i) {
      wear_[i] = 0U;
    }
  }

  inline void wear_add(std::size_t cell, std::uint32_t value)
  {
    wear_[cell] = (wear_[cell] > 0xFFFFFFFFUL - value) ? 0xFFFFFFFFUL : wear_[cell] + value;
  }

private:
  std::uint32_t wear_[CELLS];   // counter per cell, row by row
};


/**
 * No wear map: no RAM and none of the wear functions
 */
template<>
class burnin_wear<0U, 0U> : public drv
{
protected:
  burnin_wear(std::uint16_t size_x, std::uint16_t size_y, std::uint16_t density)
    : drv(size_x, size_y, size_x, size_y, 0, 0, orientation_0, density)
  { }

  inline void wear_add(std::size_t, std::uint32_t)
  { }
};


/**
 * Burn-in protection head
 * \param Screen_Size_X Width of the display, must match the bound head
 * \param Screen_Size_Y Height of the display, must match the bound head
 * \param Border_X Pixels at the left and at the right which the application doesn't get: the picture is shifted by up to
 *                 this count of pixels to both sides. 0 = no shift in this direction
 * \param Border_Y Same for top and bottom
 * \param Wear_Cell Size of the square cells of the wear map in pixels, 0 = no wear map
 *
 * The screen of the application is Screen_Size - 2 * Border, width and height are the constants of it.
 * On text displays (is_graphic() is false) only the stages work, set both borders to 0 there. The stages need display_brightness()
 * and display_enable() of the bound head, a head without them stays as it is and only the stage handler can clear it.
 */
template<std::uint16_t Screen_Size_X, std::uint16_t Screen_Size_Y, std::uint16_t Border_X = 2U, std::uint16_t Border_Y = 2U, std::uint16_t Wear_Cell = 0U>
class burnin_guard : public burnin_wear<Wear_Cell ? (Screen_Size_X + Wear_Cell - 1U) / (Wear_Cell ? Wear_Cell : 1U) : 0U,
                                        Wear_Cell ? (Screen_Size_Y + Wear_Cell - 1U) / (Wear_Cell ? Wear_Cell : 1U) : 0U>
{
  static_assert((Screen_Size_X > 2U * Border_X) && (Screen_Size_Y > 2U * Border_Y), "burnin_guard: the border leaves no screen");
  static_assert((Border_X <= 100U) && (Border_Y <= 100U), "burnin_guard: the border is limited to 100 pixels");

  static const std::uint16_t CELL = Wear_Cell ? Wear_Cell : 1U;
  typedef burnin_wear<Wear_Cell ? (Screen_Size_X + Wear_Cell - 1U) / CELL : 0U, Wear_Cell ? (Screen_Size_Y + Wear_Cell - 1U) / CELL : 0U> base_type;

  // positions of the picture: a serpentine line over the border, row by row
  static const std::uint32_t PATH_X      = 2U * Border_X + 1U;
  static const std::uint32_t PATH_LENGTH = PATH_X * (2U * Border_Y + 1U);

public:
  // the screen as constants, the density is a constant of the bound head
  static constexpr std::uint16_t width  = Screen_Size_X - 2U * Border_X;    // screen width in pixels
  static constexpr std::uint16_t height = Screen_Size_Y - 2U * Border_Y;    // screen height in pixels

  // stages of the display
  typedef enum tag_stage_type
  {
    stage_normal = 0,     // normal brightness
    stage_dim,            // dimmed
    stage_off             // display switched off
  } stage_type;

  /**
   * Configuration, all times are counts of step() calls
   */
  typedef struct tag_config_type {
    std::uint32_t shift_interval;   // steps between two shifts by one pixel, 0 = no shift
    std::uint32_t dim_after;        // steps without wake() until the display is dimmed, 0 = never
    std::uint32_t off_after;        // steps without wake() until the display is switched off, 0 = never
    std::uint8_t  brightness;       // normal brightness, 0 .. 255
    std::uint8_t  brightness_dim;   // brightness of the dimmed display, 0 .. 255
    bool          wake_on_draw;     // true: every drawing of the application is a wake()

    tag_config_type()
      : shift_interval(60U)
      , dim_after(300U)
      , off_after(0U)
      , brightness(128U)
      , brightness_dim(16U)
      , wake_on_draw(false)
    { }
  } config_type;

  /**
   * Stage handler, called after every change of the stage by step(), wake() or drawing, not by init(). E.g. to draw a screen saver in
   * stage_dim and the normal picture in stage_normal
   * It is called before a display which was off is switched on again
   */
  typedef void (*stage_handler_type)(burnin_guard& guard, stage_type stage, void* arg);

  /**
   * Redraw handler, called after a shift on a display which can neither shift nor move its picture. The display is cleared, the
   * handler draws the complete screen
   */
  typedef void (*redraw_handler_type)(burnin_guard& guard, void* arg);


  /**
   * ctor
   * \param head The bound head, it must be constructed before the guard
   * \param config Times and brightness levels
   */
  burnin_guard(drv& head, const config_type& config = config_type())
    : base_type(width, height, head.screen_density())     // the pixel density is that of the display behind the guard
    , head_(head)
    , config_(config)
    , stage_handler_(nullptr)
    , stage_arg_(nullptr)
    , redraw_handler_(nullptr)
    , redraw_arg_(nullptr)
  {
    reset();
  }


  /**
   * dtor
   */
  ~burnin_guard()
  {
    shutdown();
  }


  /////////////////////////////////////////////////////////////////////////////
  // M A N D A T O R Y   D R I V E R   F U N C T I O N S

  virtual void init()
  {
    reset();
    head_.init();
    if (head_.is_graphic()) {
      // can the display shift in both directions? If not the picture has to be moved, so it has to be readable
      const bool shifts = ((Border_X == 0U) || head_.set_offset({ 1, 0 })) && ((Border_Y == 0U) || head_.set_offset({ 0, 1 }));
      if (PATH_LENGTH > 1U) {
        (void)head_.set_offset({ 0, 0 });
      }
      if (!shifts || (Wear_Cell != 0U)) {
        check_read_back();
      }
    }
    head_.display_brightness(level_);
  }


  virtual void shutdown()
  {
    head_.shutdown();
  }


  virtual inline const char* version() const
  {
    return (const char*)VIC_HEAD_BURNIN_GUARD_VERSION;
  }


  virtual inline bool is_graphic() const
  {
    return head_.is_graphic();
  }


  /////////////////////////////////////////////////////////////////////////////
  // B U R N - I N   P R O T E C T I O N

  /**
   * Do one time step: shift the picture, change the stage and count the wear when it is time to
   * Call it periodically, not from an interrupt and not while a present_lock() is held. The times of the configuration
   * are counts of this call, one call per second fits to the defaults
   */
  void step()
  {
    if (config_.wake_on_draw && drawn_) {
      wake();             // drawing without a present()
    }
    drawn_ = false;

    // shift, a dark display doesn't need it
    if ((config_.shift_interval != 0U) && (stage_ != stage_off) && (++shift_count_ >= config_.shift_interval)) {
      shift_count_ = 0U;
      shift_next();
    }

    // stages
    if (idle_ != 0xFFFFFFFFUL) {
      ++idle_;
    }
    if ((config_.off_after != 0U) && (idle_ >= config_.off_after)) {
      set_stage(stage_off);
    }
    else if ((config_.dim_after != 0U) && (idle_ >= config_.dim_after)) {
      set_stage(stage_dim);
    }

    if (Wear_Cell != 0U) {
      wear_sample();
    }
  }


  /**
   * Somebody uses the display: back to the normal stage, the times until the display is dimmed or switched off start again
   */
  void wake()
  {
    idle_ = 0U;
    set_stage(stage_normal);
  }


  /**
   * Get the current stage
   */
  inline stage_type stage() const
  {
    return stage_;
  }


  /**
   * Get the current shift of the picture
   * \return Pixels to the right and down (negative: left and up), -Border .. +Border
   */
  inline vertex_type shift() const
  {
    return shift_;
  }


  /**
   * Set the function which is called after every change of the stage
   * \param handler Handler function, nullptr for none
   * \param arg Any argument for the handler
   */
  inline void set_stage_handler(stage_handler_type handler, void* arg = nullptr)
  {
    stage_handler_ = handler;
    stage_arg_     = arg;
  }


  /**
   * Set the function which draws the complete screen after a shift. Needed only for displays which can neither shift (set_offset())
   * nor read their pixels back, they are not shifted without it. Other displays never call it
   * \param handler Handler function, nullptr for none
   * \param arg Any argument for the handler
   */
  inline void set_redraw_handler(redraw_handler_type handler, void* arg = nullptr)
  {
    redraw_handler_ = handler;
    redraw_arg_     = arg;
  }


  ///////////////////////////////////////////////////////////////////////////////
  // F R A M E B U F F E R
  // Of the bound head
  //

  virtual bool framebuffer_set_display(std::size_t plane, std::uint8_t alpha = 0U)
  {
    return head_.framebuffer_set_display(plane, alpha);
  }


  virtual bool framebuffer_set_access(std::size_t plane)
  {
    return head_.framebuffer_set_access(plane);
  }


  virtual std::size_t framebuffer_get_count() const
  {
    return head_.framebuffer_get_count();
  }


  ///////////////////////////////////////////////////////////////////////////////
  // D I S P L A Y   C O N T R O L
  //

  /**
   * Switch the display on or off. A display which is switched off by this function stays off in all stages, wake() doesn't switch it on.
   * A display which is off because of its stage is switched on by wake()
   */
  virtual void display_enable(bool enable = true)
  {
    enabled_ = enable;
    head_.display_enable(enabled_ && (stage_ != stage_off));
  }


  /**
   * Set the brightness of the normal stage
   */
  virtual void display_brightness(std::uint8_t level)
  {
    config_.brightness = level;
    set_level();
  }


  /**
   * The contrast goes to the display as it is. Some OLED controllers have one register for contrast and brightness (SSD1306, SSD1327),
   * use display_brightness() there
   */
  virtual void display_contrast(std::uint8_t level)
  {
    head_.display_contrast(level);
  }


  ///////////////////////////////////////////////////////////////////////////////
  // C O M M O N  F U N C T I O N S
  //

protected:

  /**
   * Clear the display, the border as well
   */
  virtual void cls(color::value_type bg_color = color::none)
  {
    drawn_    = true;
    bg_color_ = bg_color;
    head_.cls(bg_color);
  }


  virtual void present()
  {
    head_.present();
    if (config_.wake_on_draw && drawn_ && !in_handler_) {
      wake();
    }
    drawn_ = false;
  }


  ///////////////////////////////////////////////////////////////////////////////
  // G R A P H I C   F U N C T I O N S
  // Everything is clipped to the screen of the guard, so the border stays clean, and goes to the display at the current position
  //

  virtual void pixel_set(vertex_type vertex, color::value_type color)
  {
    if (this->screen_is_inside(vertex)) {
      drawn_ = true;
      head_.pixel_set(vertex + origin(), color);
    }
  }


  virtual color::value_type pixel_get(vertex_type vertex)
  {
    return this->screen_is_inside(vertex) ? head_.pixel_get(vertex + origin()) : color::none;
  }


  virtual void line_horz(vertex_type v0, vertex_type v1, color::value_type color)
  {
    util::min_max_swap(v0.x, v1.x);
    rect_type r = { v0.x, v0.y, v1.x, v0.y };
    if (clip_line(r)) {
      head_.line_horz({ r.left, r.top }, { r.right, r.bottom }, color);
    }
  }


  virtual void line_vert(vertex_type v0, vertex_type v1, color::value_type color)
  {
    util::min_max_swap(v0.y, v1.y);
    rect_type r = { v0.x, v0.y, v0.x, v1.y };
    if (clip_line(r)) {
      head_.line_vert({ r.left, r.top }, { r.right, r.bottom }, color);
    }
  }


  virtual void box(const rect_type& rect, color::value_type color)
  {
    rect_type r = rect;
    std::size_t skip_x, skip_y;
    if (clip(r, skip_x, skip_y)) {
      head_.box(r, color);
    }
  }


  virtual void blit(const rect_type& rect, const color::value_type* pixels, std::size_t stride)
  {
    rect_type r = rect;
    std::size_t skip_x, skip_y;
    if (clip(r, skip_x, skip_y)) {
      head_.blit(r, pixels + skip_y * stride + skip_x, stride);
    }
  }


  virtual bool blit_raw(const rect_type& rect, const std::uint8_t* data, std::size_t stride, color::format_type format)
  {
    // a block which has to be clipped is refused, the caller uses blit() then
    if ((rect.left < 0) || (rect.top < 0) || (rect.right > static_cast<std::int16_t>(width)) || (rect.bottom > static_cast<std::int16_t>(height)) ||
        !head_.blit_raw(on_display(rect), data, stride, format)) {
      return false;
    }
    drawn_ = true;
    return true;
  }


  virtual void move(const rect_type& source, vertex_type destination)
  {
    const rect_type dst = { destination.x, destination.y, static_cast<std::int16_t>(destination.x + source.width()), static_cast<std::int16_t>(destination.y + source.height()) };
    if (is_inside(source) && is_inside(dst)) {
      drawn_ = true;
      head_.move(on_display(source), destination + origin());
    }
    else {
      drv::move(source, destination);     // pixel by pixel, clipped
    }
  }


  /////////////////////////////////////////////////////////////////////////////
  // A L P H A   T E X T   F U N C T I O N S
  // Unchanged, a text display can't shift by pixels
  //

  virtual void text_out(std::uint16_t ch)
  {
    drawn_ = true;
    head_.text_out(ch);
  }

  virtual std::uint16_t text_out(const std::uint8_t* string)
  {
    drawn_ = true;
    return head_.text_out(string);
  }

  virtual void text_set_pos(vertex_type pos)
  {
    head_.text_set_pos(pos);
  }

  virtual void text_set_inverse(bool inverse)
  {
    head_.text_set_inverse(inverse);
  }

  virtual void picture_mode(bool enable = true)
  {
    head_.picture_mode(enable);
  }

  virtual void text_clear_eol()
  {
    drawn_ = true;
    head_.text_clear_eol();
  }

  virtual void text_clear_sol()
  {
    drawn_ = true;
    head_.text_clear_sol();
  }

  virtual void text_clear_line()
  {
    drawn_ = true;
    head_.text_clear_line();
  }


  ///////////////////////////////////////////////////////////////////////////////

private:

  // state after a reset: the picture is in the center, normal stage
  void reset()
  {
    bg_color_     = color::none;
    shift_        = { 0, 0 };
    moved_        = { 0, 0 };
    path_         = (PATH_LENGTH - 1U) / 2U;
    path_forward_ = true;
    shift_count_  = 0U;
    idle_         = 0U;
    samples_      = 0U;
    stage_        = stage_normal;
    level_        = config_.brightness;
    enabled_      = true;
    readable_all_ = false;
    readable_any_ = false;
    drawn_        = false;
    in_handler_   = false;
  }


  /**
   * Find out if the display can read its pixels back. The display can be a multihead of different displays, so a pixel of every
   * 8 x 8 block is checked: this finds every display of the wall
   */
  void check_read_back()
  {
    readable_all_ = true;
    for (std::uint_fast16_t y = 0U; y < Screen_Size_Y; y += 8U) {
      for (std::uint_fast16_t x = 0U; x < Screen_Size_X; x += 8U) {
        const vertex_type v = { static_cast<std::int16_t>(x), static_cast<std::int16_t>(y) };
        head_.pixel_set(v, color::black);
        if (head_.pixel_get(v) != color::none) {
          readable_any_ = true;
        }
        else {
          readable_all_ = false;
        }
      }
    }
    head_.cls();      // as after the init of the display
  }


  /////////////////////////////////////////////////////////////////////////////
  // C O O R D I N A T E S

  // position of the application's screen in the picture memory of the display
  inline vertex_type origin() const
  {
    return { static_cast<std::int16_t>(static_cast<std::int16_t>(Border_X) + moved_.x), static_cast<std::int16_t>(static_cast<std::int16_t>(Border_Y) + moved_.y) };
  }


  inline rect_type on_display(const rect_type& r) const
  {
    const vertex_type o = origin();
    return { static_cast<std::int16_t>(r.left  + o.x), static_cast<std::int16_t>(r.top    + o.y),
             static_cast<std::int16_t>(r.right + o.x), static_cast<std::int16_t>(r.bottom + o.y) };
  }


  static inline bool is_inside(const rect_type& r)
  {
    return (r.left >= 0) && (r.top >= 0) && (r.right <= static_cast<std::int16_t>(width)) && (r.bottom <= static_cast<std::int16_t>(height));
  }


  /**
   * Clip a rect to the screen and get its position on the display
   * \param r Rect, right and bottom are outside
   * \param skip_x Receives the count of clipped columns at the left
   * \param skip_y Receives the count of clipped rows at the top
   * \return False if nothing is left
   */
  bool clip(rect_type& r, std::size_t& skip_x, std::size_t& skip_y)
  {
    skip_x = 0U;
    skip_y = 0U;
    if (r.left < 0) { skip_x = static_cast<std::size_t>(-r.left); r.left = 0; }
    if (r.top  < 0) { skip_y = static_cast<std::size_t>(-r.top);  r.top  = 0; }
    if (r.right  > static_cast<std::int16_t>(width))  { r.right  = static_cast<std::int16_t>(width); }
    if (r.bottom > static_cast<std::int16_t>(height)) { r.bottom = static_cast<std::int16_t>(height); }
    if ((r.left >= r.right) || (r.top >= r.bottom)) {
      return false;
    }
    drawn_ = true;
    r = on_display(r);
    return true;
  }


  // the same for a line, right and bottom are the last pixel
  bool clip_line(rect_type& r)
  {
    if ((r.right < 0) || (r.bottom < 0) || (r.left >= static_cast<std::int16_t>(width)) || (r.top >= static_cast<std::int16_t>(height))) {
      return false;
    }
    if (r.left < 0) { r.left = 0; }
    if (r.top  < 0) { r.top  = 0; }
    if (r.right  >= static_cast<std::int16_t>(width))  { r.right  = static_cast<std::int16_t>(width  - 1U); }
    if (r.bottom >= static_cast<std::int16_t>(height)) { r.bottom = static_cast<std::int16_t>(height - 1U); }
    drawn_ = true;
    r = on_display(r);
    return true;
  }


  /////////////////////////////////////////////////////////////////////////////
  // S H I F T

  /**
   * Go to the next position of the path. The path goes over all positions and the same way back, it stays for two intervals at
   * its ends, so all positions are used equally. Positions which the display can't reach are skipped
   */
  void shift_next()
  {
    if (!head_.is_graphic()) {
      return;
    }
    for (;;) {
      if (path_ == (path_forward_ ? PATH_LENGTH - 1U : 0U)) {
        path_forward_ = !path_forward_;
        return;
      }
      path_ = path_forward_ ? path_ + 1U : path_ - 1U;
      const std::uint32_t row = path_ / PATH_X;
      const std::uint32_t col = (row & 1U) ? (PATH_X - 1U - path_ % PATH_X) : (path_ % PATH_X);
      const bool x = shift_axis(static_cast<std::int16_t>(static_cast<std::int32_t>(col) - static_cast<std::int32_t>(Border_X) - shift_.x), 0);
      const bool y = shift_axis(0, static_cast<std::int16_t>(static_cast<std::int32_t>(row) - static_cast<std::int32_t>(Border_Y) - shift_.y));
      if (x || y) {
        head_.present();
        return;
      }
    }
  }


  /**
   * Shift the picture in one direction, in the cheapest way
   * \param dx Pixels to the right, 0 for a vertical shift
   * \param dy Pixels down, 0 for a horizontal shift
   * \return False if there is nothing to shift or if the display can't do it
   */
  bool shift_axis(std::int16_t dx, std::int16_t dy)
  {
    if ((dx == 0) && (dy == 0)) {
      return false;
    }
    const vertex_type d = { dx, dy };

    // 1. the display does it. It shows its memory from the offset on, so the offset is the negative shift. Only the border wraps around
    if (head_.set_offset(moved_ - shift_ - d)) {
      shift_ = shift_ + d;
      return true;
    }

    // 2. move the picture in the memory of the display, possible if all of it can be read back
    if (readable_all_) {
      const rect_type         src = on_display({ 0, 0, static_cast<std::int16_t>(width), static_cast<std::int16_t>(height) });
      const vertex_type       dst = { static_cast<std::int16_t>(src.left + dx), static_cast<std::int16_t>(src.top + dy) };
      const color::value_type bg  = (bg_color_ == color::none) ? static_cast<color::value_type>(color::black) : bg_color_;
      head_.move(src, dst);
      // clear the strip which the picture has left
      rect_type strip = src;
      if      (dx > 0) { strip.right  = dst.x; }
      else if (dx < 0) { strip.left   = static_cast<std::int16_t>(src.right + dx); }
      else if (dy > 0) { strip.bottom = dst.y; }
      else             { strip.top    = static_cast<std::int16_t>(src.bottom + dy); }
      head_.box(strip, bg);
      moved_ = moved_ + d;
      shift_ = shift_ + d;
      return true;
    }

    // 3. the application draws the picture at the new position
    if (redraw_handler_ != nullptr) {
      moved_ = moved_ + d;
      shift_ = shift_ + d;
      head_.cls(bg_color_);
      const bool nested = in_handler_;
      in_handler_ = true;
      redraw_handler_(*this, redraw_arg_);
      in_handler_ = nested;
      drawn_      = false;
      return true;
    }
    return false;
  }


  /////////////////////////////////////////////////////////////////////////////
  // S T A G E S

  void set_stage(stage_type stage)
  {
    if (stage_ == stage) {
      return;
    }
    const bool was_off = (stage_ == stage_off);
    stage_ = stage;
    if (stage == stage_off) {
      head_.display_enable(false);
    }
    else {
      set_level();
    }
    if (stage_handler_ != nullptr) {
      const bool nested = in_handler_;
      in_handler_ = true;
      stage_handler_(*this, stage, stage_arg_);
      in_handler_ = nested;
      drawn_      = false;
    }
    if (was_off && enabled_) {
      head_.display_enable(true);     // the handler has drawn the new picture already
    }
  }


  // send the brightness of the stage, the dimmed display is never brighter than the normal one
  void set_level()
  {
    level_ = ((stage_ == stage_normal) || (config_.brightness < config_.brightness_dim)) ? config_.brightness : config_.brightness_dim;
    head_.display_brightness(level_);
  }


  /////////////////////////////////////////////////////////////////////////////
  // W E A R   M A P

  /**
   * Read one pixel of every cell, CELL * CELL calls read all of them
   */
  void wear_sample()
  {
    if (!readable_any_ || (stage_ == stage_off) || !enabled_) {
      return;
    }
    // the next pixel of the cell. Every round starts one pixel later, otherwise a cursor which blinks with the step rate
    // would be seen on or off only
    const std::uint32_t area  = static_cast<std::uint32_t>(CELL) * CELL;
    const std::uint32_t pos   = (samples_ + samples_ / area) % area;
    // rounding value between 0 and 1 count, evenly spread: also dark pixels count right on average
    const std::uint32_t round = static_cast<std::uint32_t>(samples_ * 0x9E3779B1UL) >> 12U;
    ++samples_;

    const vertex_type offset = moved_ - shift_;     // the display shows its memory from here on
    std::size_t cell = 0U;
    for (std::uint_fast16_t top = 0U; top < Screen_Size_Y; top += CELL) {
      const std::uint_fast16_t rows = (Screen_Size_Y - top < CELL) ? Screen_Size_Y - top : CELL;
      const std::int32_t y = wrap(static_cast<std::int32_t>(top + (pos / CELL) % rows) + offset.y, Screen_Size_Y);
      for (std::uint_fast16_t left = 0U; left < Screen_Size_X; left += CELL, ++cell) {
        const std::uint_fast16_t cols = (Screen_Size_X - left < CELL) ? Screen_Size_X - left : CELL;
        const std::int32_t x = wrap(static_cast<std::int32_t>(left + (pos % CELL) % cols) + offset.x, Screen_Size_X);
        const color::value_type c = head_.pixel_get({ static_cast<std::int16_t>(x), static_cast<std::int16_t>(y) });
        if (c == color::none) {
          continue;     // dark or not readable
        }
        // the brightest color wears out first, the light output is about the square of the color value
        std::uint32_t v = color::get_red(c);
        if (color::get_green(c) > v) { v = color::get_green(c); }
        if (color::get_blue(c)  > v) { v = color::get_blue(c); }
        this->wear_add(cell, (v * v * level_ + round) >> 20U);
      }
    }
  }


  static inline std::int32_t wrap(std::int32_t v, std::uint16_t size)
  {
    return (v < 0) ? v + size : (v >= static_cast<std::int32_t>(size)) ? v - size : v;
  }


  drv&                head_;              // bound head
  config_type         config_;            // times and brightness levels
  stage_handler_type  stage_handler_;     // stage handler and its argument
  void*               stage_arg_;
  redraw_handler_type redraw_handler_;    // redraw handler and its argument
  void*               redraw_arg_;
  color::value_type   bg_color_;          // color of the last cls(), the color of the border
  vertex_type         shift_;             // shift of the picture on the display
  vertex_type         moved_;             // part of it which is done in the memory of the display, the rest is done by set_offset()
  std::uint32_t       path_;              // position on the path
  std::uint32_t       shift_count_;       // steps since the last shift
  std::uint32_t       idle_;              // steps since the last wake()
  std::uint32_t       samples_;           // samples of the wear map
  stage_type          stage_;             // current stage
  std::uint8_t        level_;             // current brightness of the display
  bool                enabled_;           // the application has the display switched on
  bool                readable_all_;      // the complete display can be read back, so the picture can be moved
  bool                readable_any_;      // at least a part of it, for the wear map
  bool                path_forward_;      // direction on the path
  bool                drawn_;             // drawing since the last present()
  bool                in_handler_;        // a handler is running, its drawing is no wake()
};

} // namespace head
} // namespace vic

#endif  // _VIC_HEAD_BURNIN_GUARD_H_
