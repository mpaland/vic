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
// \brief Burn-in protection demo: a room thermostat on a 128 x 64 OLED, protected by the burnin_guard head
//
// The OLED is a memory head which is shown with zoom 2, so the demo needs no hardware. The time runs faster.
// 1. somebody uses the display: the picture walks slowly over the border (blue), one pixel at a time
// 2. nobody uses it: the display is dimmed and shows a screen saver, later it is switched off. A touch wakes it up
// 3. the wear maps of two displays with the same screen, one without and one with the guard
//
// Link this file together with windows/main.cpp (see demo/CMakeLists.txt)
//
///////////////////////////////////////////////////////////////////////////////

#include <cstdint>

#include "dc.h"
#include "tc.h"
#include "head/memory.h"
#include "head/burnin_guard.h"
#include "widget/label.h"

// fonts
#include "font/LCD_6x8.h"
#include "font/LCD_6x10.h"
#include "font/Montserrat_12_aa2.h"
#include "font/Montserrat_24_aa4.h"


// the head is created in main.cpp
extern vic::drv& get_singlehead(void);

// output head
static vic::drv& head()
{
  return get_singlehead();
}


namespace {

const std::uint32_t FRAME_MS = 40U;     // 25 frames per second
const int           OLED_X   = 128;     // size of the OLED
const int           OLED_Y   = 64;
const int           BORDER   = 2;       // border of the guard, the picture is shifted by up to 2 pixels

const vic::color::value_type COL_BG     = vic::color::black;
const vic::color::value_type COL_TEXT   = vic::color::white;
const vic::color::value_type COL_INFO   = vic::color::argb(0xA0U, 0xA0U, 0xB0U);
const vic::color::value_type COL_FRAME  = vic::color::gray08;
const vic::color::value_type COL_BORDER = vic::color::argb(0x10U, 0x30U, 0x78U);
const vic::color::value_type COL_OLED   = vic::color::argb(0xC8U, 0xF0U, 0xFFU);
const vic::color::value_type COL_MARK   = vic::color::argb(0xF0U, 0xD0U, 0x20U);

vic::font::LCD_6x8           font_small;
vic::font::LCD_6x10          font_lcd;
vic::font::Montserrat_12_aa2 font_12;
vic::font::Montserrat_24_aa4 font_24;

typedef vic::widget::label label_type;


// the OLED: a memory head with brightness and on / off
class oled_type : public vic::head::memory<OLED_X, OLED_Y>
{
public:
  oled_type() : level_(255U), enable_(true) { }
  virtual void display_enable(bool enable = true)     { enable_ = enable; }
  virtual void display_brightness(std::uint8_t level) { level_  = level; }

  // brightness for the eye, 0 .. 255, about the square root of the light
  unsigned view_level() const
  {
    unsigned r = 0U;
    while (r * r < level_ * 255U) { ++r; }
    return !enable_ ? 0U : (r > 255U) ? 255U : r;
  }

private:
  std::uint8_t level_;
  bool         enable_;
};

// one counter per pixel, a real application would take cells of 8 x 8 pixels (0.5 KB instead of 32 KB)
typedef vic::head::burnin_guard<OLED_X, OLED_Y, BORDER, BORDER, 1> guard_type;


// text of a time in minutes
const char* time_text(unsigned minutes)
{
  static char text[6];
  const unsigned h = (minutes / 60U) % 24U, m = minutes % 60U;
  text[0] = static_cast<char>('0' + h / 10U);
  text[1] = static_cast<char>('0' + h % 10U);
  text[2] = ':';
  text[3] = static_cast<char>('0' + m / 10U);
  text[4] = static_cast<char>('0' + m % 10U);
  text[5] = 0;
  return text;
}


// the application on the OLED
class thermostat
{
public:
  thermostat(guard_type& guard)
    : guard_(guard), dc_(guard), minutes_(12U * 60U + 34U), step_(0U)
  {
    guard_.set_stage_handler(on_stage, this);
  }

  void init()
  {
    guard_.init();
    draw_screen();
  }

  // one second
  void step()
  {
    guard_.step();
    if (++step_ % 60U == 0U) {
      ++minutes_;
      if (guard_.stage() == guard_type::stage_normal) { draw_time(); }
      if (guard_.stage() == guard_type::stage_dim)    { draw_saver(); }
    }
  }

private:
  // the guard has changed the stage
  static void on_stage(guard_type& guard, guard_type::stage_type stage, void* arg)
  {
    (void)guard;
    thermostat& app = *static_cast<thermostat*>(arg);
    if (stage == guard_type::stage_normal) { app.draw_screen(); }
    if (stage == guard_type::stage_dim)    { app.draw_saver(); }
  }

  void text(const vic::font::font_type& font, vic::vertex_type pos, const char* string)
  {
    vic::tc t(dc_);
    t.set_font(font);
    t.set_color(COL_OLED);
    t.out(pos, reinterpret_cast<const std::uint8_t*>(string));
  }

  void draw_time()
  {
    dc_.present_lock();
    dc_.set_color(COL_BG);
    dc_.box({ 93, 0, 124, 9 });
    text(font_small, { 93, 1 }, time_text(minutes_));
    dc_.present_lock(false);
  }

  void draw_screen()
  {
    dc_.present_lock();
    dc_.anti_aliasing_enable();
    dc_.cls(COL_BG);
    text(font_small, { 1, 1 }, "LIVING ROOM");
    draw_time();
    dc_.set_color(COL_OLED);
    dc_.box({ 0, 11, 124, 13 });
    text(font_24, { 28, 17 }, "21.5\xC2\xB0""C");
    dc_.rectangle({ 0, 47, 124, 60 });
    dc_.box({ 2, 49, 78, 58 });
    dc_.present_lock(false);
  }

  // the time wanders over the screen
  void draw_saver()
  {
    dc_.present_lock();
    dc_.cls(COL_BG);
    const unsigned x = (minutes_ * 23U) % 170U, y = (minutes_ * 11U) % 96U;
    text(font_12, { static_cast<std::int16_t>(x < 85U ? x : 169U - x), static_cast<std::int16_t>(y < 48U ? y : 95U - y) }, time_text(minutes_));
    dc_.present_lock(false);
  }

  guard_type& guard_;
  vic::dc     dc_;
  unsigned    minutes_;
  unsigned    step_;
};


// show a part of the OLED on the window
void show_oled(vic::dc& dc, const oled_type& oled, const guard_type& guard, const vic::rect_type& part, vic::vertex_type pos, int zoom)
{
  static vic::color::value_type line[320];
  const unsigned level = oled.view_level();
  const vic::vertex_type s = guard.shift();
  for (std::int16_t y = part.top; y < part.bottom; ++y) {
    int n = 0;
    for (std::int16_t x = part.left; x < part.right; ++x) {
      const bool border = (x < BORDER + s.x) || (y < BORDER + s.y) || (x >= OLED_X - BORDER + s.x) || (y >= OLED_Y - BORDER + s.y);
      const vic::color::value_type c = border ? COL_BORDER : oled.visible({ x, y });
      const vic::color::value_type v = vic::color::argb(static_cast<std::uint8_t>(vic::color::get_red(c)   * level / 255U),
                                                        static_cast<std::uint8_t>(vic::color::get_green(c) * level / 255U),
                                                        static_cast<std::uint8_t>(vic::color::get_blue(c)  * level / 255U));
      for (int i = 0; i < zoom; ++i) { line[n++] = v; }
    }
    for (int i = 0; i < zoom; ++i) {
      const std::int16_t row = static_cast<std::int16_t>(pos.y + (y - part.top) * zoom + i);
      dc.blit({ pos.x, row, static_cast<std::int16_t>(pos.x + n), static_cast<std::int16_t>(row + 1) }, line, static_cast<std::size_t>(n));
    }
  }
}


// color of the heat map: black, violet, red, orange, yellow
vic::color::value_type heat(std::uint32_t wear, std::uint32_t max)
{
  static const std::uint8_t stops[5][3] = { { 0U, 0U, 0U }, { 90U, 25U, 170U }, { 210U, 40U, 100U }, { 250U, 140U, 30U }, { 255U, 255U, 130U } };
  const std::uint64_t scaled = (max == 0U) ? 0U : static_cast<std::uint64_t>(wear) * 1024U / max;
  const unsigned t = (scaled > 1023U) ? 1023U : static_cast<unsigned>(scaled);
  const std::uint8_t* a = stops[t / 256U];
  const std::uint8_t* b = stops[t / 256U + 1U];
  const unsigned      f = t % 256U;
  return vic::color::argb(static_cast<std::uint8_t>((a[0] * (256U - f) + b[0] * f) / 256U),
                          static_cast<std::uint8_t>((a[1] * (256U - f) + b[1] * f) / 256U),
                          static_cast<std::uint8_t>((a[2] * (256U - f) + b[2] * f) / 256U));
}


// show a part of a wear map on the window
void show_wear(vic::dc& dc, const guard_type& guard, std::uint32_t max, const vic::rect_type& part, vic::vertex_type pos, int zoom)
{
  static vic::color::value_type line[320];
  for (std::int16_t y = part.top; y < part.bottom; ++y) {
    int n = 0;
    for (std::int16_t x = part.left; x < part.right; ++x) {
      const vic::color::value_type c = heat(guard.wear(static_cast<std::uint16_t>(x), static_cast<std::uint16_t>(y)), max);
      for (int i = 0; i < zoom; ++i) { line[n++] = c; }
    }
    for (int i = 0; i < zoom; ++i) {
      const std::int16_t row = static_cast<std::int16_t>(pos.y + (y - part.top) * zoom + i);
      dc.blit({ pos.x, row, static_cast<std::int16_t>(pos.x + n), static_cast<std::int16_t>(row + 1) }, line, static_cast<std::size_t>(n));
    }
  }
}


label_type::config_type label_cfg(std::int16_t x, std::int16_t y, std::uint16_t w, vic::color::value_type color, label_type::align_type align = label_type::align_left)
{
  const label_type::config_type cfg = { { x, y }, w, 10U, &font_lcd, align, color, COL_BG, vic::color::none };
  return cfg;
}


///////////////////////////////////////////////////////////////////////////////
// page 1: shift and stages

void page_guard(vic::dc& dc)
{
  static oled_type  oled;
  guard_type::config_type cfg;      // defaults: shift every 60 s, dimmed after 5 minutes
  cfg.off_after      = 1200U;       // off after 20 minutes
  cfg.brightness     = 200U;
  cfg.brightness_dim = 24U;
  static guard_type guard(oled, cfg);
  thermostat        app(guard);
  app.init();

  dc.cls(COL_BG);
  label_type title(head(), label_cfg(8, 3, 304U, COL_TEXT));
  label_type info(head(), label_cfg(8, 156, 304U, COL_MARK));
  label_type note(head(), label_cfg(8, 170, 304U, COL_INFO));
  label_type idle(head(), label_cfg(8, 184, 304U, COL_INFO));
  label_type shift(head(), label_cfg(272, 16, 48U, COL_INFO));
  label_type zoom(head(), label_cfg(272, 78, 48U, COL_INFO));
  title.set_text("OLED 128 x 64 with burnin_guard, fast motion");
  shift.set_text("shift");
  zoom.set_text("corner");
  dc.set_color(COL_FRAME);
  dc.rectangle({ 7, 17, 265, 147 });
  dc.rectangle({ 272, 27, 314, 69 });
  dc.rectangle({ 272, 89, 314, 131 });

  const int USE_FRAMES = 160, FRAMES = 340;
  int touched = 0;
  static char text[24];
  std::uint32_t seconds = 0U;
  guard_type::stage_type stage = guard_type::stage_off;
  for (int frame = 0; frame < FRAMES; ++frame) {
    // somebody uses the display at the beginning, later there is a single touch
    if ((frame < USE_FRAMES) || (frame == FRAMES - 45)) {
      guard.wake();
      seconds = 0U;
      touched = (frame < USE_FRAMES) ? 0 : 12;
    }
    for (int i = 0; i < 10; ++i) {
      app.step();       // 10 seconds per frame
      ++seconds;
    }

    dc.present_lock();
    show_oled(dc, oled, guard, { 0, 0, OLED_X, OLED_Y }, { 8, 18 }, 2);
    if (touched > 0) {
      --touched;
      dc.set_color(COL_MARK);
      dc.circle({ 150, 90 }, static_cast<std::uint16_t>(16 - touched));
      dc.circle({ 150, 90 }, 4U);
    }
    // the position of the picture
    const vic::vertex_type s = guard.shift();
    for (std::int16_t y = -BORDER; y <= BORDER; ++y) {
      for (std::int16_t x = -BORDER; x <= BORDER; ++x) {
        const std::int16_t left = static_cast<std::int16_t>(273 + (x + BORDER) * 8), top = static_cast<std::int16_t>(28 + (y + BORDER) * 8);
        dc.set_color(((x == s.x) && (y == s.y)) ? COL_MARK : COL_BORDER);
        dc.box({ static_cast<std::int16_t>(left + 1), static_cast<std::int16_t>(top + 1), static_cast<std::int16_t>(left + 7), static_cast<std::int16_t>(top + 7) });
      }
    }
    // the left / bottom corner enlarged
    show_oled(dc, oled, guard, { 0, OLED_Y - 10, 10, OLED_Y }, { 273, 90 }, 4);

    if (frame < USE_FRAMES) {
      info.set_text("in use: the picture moves one pixel per minute");
      note.set_text("over a border of 2 pixels (blue)");
      idle.set_text("");
    }
    else {
      if (guard.stage() != stage) {
        stage = guard.stage();
        info.set_text(stage == guard_type::stage_normal ? "normal" : stage == guard_type::stage_dim ? "stage_dim: dimmed, with a screen saver" : "stage_off: switched off");
        note.set_text(stage == guard_type::stage_off ? "until somebody touches it" : (stage == guard_type::stage_normal) && (frame > FRAMES - 50) ? "a touch calls wake()" : "nobody uses the display");
      }
      const char* unused = "unused for ";
      const char* t      = time_text(seconds);      // minutes and seconds
      std::size_t n = 0U;
      while (*unused) { text[n++] = *unused++; }
      while (*t)      { text[n++] = *t++; }
      text[n] = 0;
      idle.set_text(text);
    }
    dc.present_lock(false);
    vic::io::delay(FRAME_MS);
  }
}


///////////////////////////////////////////////////////////////////////////////
// page 2: wear maps

void page_wear(vic::dc& dc)
{
  static oled_type oled_plain, oled_guarded;
  guard_type::config_type cfg;
  cfg.shift_interval = 0U;          // no protection, only the wear map
  cfg.dim_after      = 0U;
  cfg.brightness     = 200U;
  static guard_type plain(oled_plain, cfg);
  cfg.shift_interval = 7U;
  cfg.dim_after      = 60U;
  cfg.off_after      = 150U;
  cfg.brightness_dim = 24U;
  static guard_type guarded(oled_guarded, cfg);
  thermostat app_plain(plain), app_guarded(guarded);
  app_plain.init();
  app_guarded.init();

  dc.cls(COL_BG);
  label_type title(head(), label_cfg(8, 3, 304U, COL_TEXT));
  label_type left(head(), label_cfg(16, 18, 144U, COL_INFO));
  label_type right(head(), label_cfg(168, 18, 144U, COL_INFO));
  label_type info(head(), label_cfg(8, 188, 304U, COL_MARK));
  title.set_text("wear maps of two OLEDs with the same screen");
  left.set_text("without guard");
  right.set_text("with burnin_guard");
  info.set_text("shifted, dimmed and off when nobody uses it");
  dc.set_color(COL_FRAME);
  dc.rectangle({ 15, 29, 145, 95 });
  dc.rectangle({ 167, 29, 297, 95 });
  dc.rectangle({ 15, 99, 161, 181 });
  dc.rectangle({ 167, 99, 313, 181 });

  const std::uint32_t LIFE = 5200U;           // steps until the end of the page
  const vic::rect_type detail = { 30, 22, 66, 42 };
  std::uint32_t step = 0U;
  const std::uint32_t full = 200U * 255U / 16U * LIFE / 255U;       // wear of a white pixel without protection at the end
  while (step < LIFE + 1000U) {
    for (int i = 0; (i < 32) && (step < LIFE); ++i, ++step) {
      app_plain.step();
      app_guarded.step();
      if (step % 220U == 0U) {
        guarded.wake();             // somebody uses it now and then
      }
    }
    if (step >= LIFE) {
      step += 20U;                  // hold the result for a moment
    }
    dc.present_lock();
    show_wear(dc, plain,   full, { 0, 0, OLED_X, OLED_Y }, {  16,  30 }, 1);
    show_wear(dc, guarded, full, { 0, 0, OLED_X, OLED_Y }, { 168,  30 }, 1);
    show_wear(dc, plain,   full, detail, {  16, 100 }, 4);
    show_wear(dc, guarded, full, detail, { 168, 100 }, 4);
    dc.present_lock(false);
    vic::io::delay(FRAME_MS);
  }
  // the next round starts with new displays
  for (std::size_t i = 0U; i < guard_type::wear_size() / sizeof(std::uint32_t); ++i) {
    plain.wear_data()[i] = guarded.wear_data()[i] = 0U;
  }
}

} // namespace


void demo()
{
  head().init();
  vic::dc dc(head());
  for (;;) {
    page_guard(dc);
    page_wear(dc);
  }
}
