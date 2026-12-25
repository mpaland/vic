///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2026, PALANDesign Hannover, Germany
//
// \license The MIT License (MIT)
//
// This file is part of the vic library.
//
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
// \brief Layout engine demo: one screen design on the screens of nine boards
// Two pages, a weather page and a music player page, are described once (layout.h), with all sizes in units of
// 0.2 mm. The demo steps through the screens of nine boards, from 240 x 240 pixels at 1.3" to 800 x 480 pixels at 7".
// Each screen is shown 1 : 1 as an area of the demo window, so a dense panel looks bigger here than it is. For every
// board the same design function says what stays and what goes, and where every part is:
// - the weather page shows three gauges on a big screen, two on a medium one and one on a small one. The header
//   with the forecast of the next hours comes only where there is room for it
// - the player page loses the track list, the cover, the album and the spectrum, one after the other
// - the widgets are bound to their parts with vic::layout::place(), a part which is not shown hides its widget
// - the fonts are vector fonts at a size of the design (font::sized), so a text has the same physical size on
//   every panel
// - the record of the player page is a drawing made for an area of 128 x 128, a canvas widget scales it into its
//   box with its view. The spectrum is drawn by the demo itself into the rect of its part
// A board has one screen, of course: its page is a constant which the compiler works out. This demo runs the
// design functions at run time, once for each screen.
//
// Link this file together with windows/main.cpp (see demo/CMakeLists.txt), the window is 800 x 824 pixels
//
///////////////////////////////////////////////////////////////////////////////

#include <cstdint>
#include <cstdio>

#include "dc.h"
#include "tc.h"
#include "layout.h"
#include "widget/gauge.h"
#include "widget/label.h"
#include "widget/button.h"
#include "widget/progress.h"
#include "widget/list.h"
#include "widget/canvas.h"

// font
#include "font/Montserrat_vec.h"


// the head is created in main.cpp
extern vic::drv& get_singlehead(void);

// output head
static vic::drv& head()
{
  return get_singlehead();
}


namespace {

const std::uint32_t FRAME_MS   = 40U;     // 25 frames per second
#ifndef VIC_DEMO_LAYOUT_FRAMES
const std::uint32_t FRAMES     = 75U;     // frames of one page: 3 s
#else
const std::uint32_t FRAMES     = VIC_DEMO_LAYOUT_FRAMES;
#endif
const std::int16_t  CAPTION_H  = 24;      // height of the caption line of the demo window

// colors
const vic::color::value_type COL_DESK   = vic::color::argb(0x30U, 0x34U, 0x3CU);
const vic::color::value_type COL_BG     = vic::color::black;
const vic::color::value_type COL_PANEL  = vic::color::argb(0x18U, 0x1CU, 0x24U);
const vic::color::value_type COL_RING   = vic::color::gray04;
const vic::color::value_type COL_TEXT   = vic::color::white;
const vic::color::value_type COL_NAME   = vic::color::gray10;
const vic::color::value_type COL_FRAME  = vic::color::gray08;
const vic::color::value_type COL_GREEN  = vic::color::argb(0x20U, 0xD0U, 0x20U);
const vic::color::value_type COL_YELLOW = vic::color::argb(0xF0U, 0xD0U, 0x20U);
const vic::color::value_type COL_RED    = vic::color::argb(0xF0U, 0x20U, 0x20U);
const vic::color::value_type COL_CYAN   = vic::color::argb(0x40U, 0xE0U, 0xFFU);
const vic::color::value_type COL_BLUE   = vic::color::argb(0x30U, 0x70U, 0xF0U);

// the font of all texts, at the sizes of the designs
const vic::font::Montserrat_vec montserrat;

typedef vic::widget::gauge<2048U> gauge_type;     // the needle of the biggest dial (262 pixels) needs about 1400 pixels
typedef vic::widget::label        label_type;
typedef vic::widget::button       button_type;
typedef vic::widget::progress     progress_type;
typedef vic::widget::list         list_type;
typedef vic::widget::canvas       canvas_type;


// B O A R D S
struct board_type {
  const char*   name;
  std::int16_t  width;        // pixels
  std::int16_t  height;
  std::uint16_t diagonal;     // in hundredths of an inch
};

const board_type boards[] = {
  { "ESP32-C6-LCD-1.3",          240, 240, 130U },
  { "ESP32-C6-LCD-1.47",         172, 320, 147U },
  { "ESP32-C6-LCD-1.47, turned", 320, 172, 147U },
  { "M5Stack CoreS3",            320, 240, 200U },
  { "STM32F429I-DISCO",          240, 320, 240U },
  { "Pico Display 2.8",          320, 240, 280U },
  { "STM32F746G-DISCO",          480, 272, 430U },
  { "ESP32-P4 4.3 inch",         480, 800, 430U },
  { "7 inch panel",              800, 480, 700U }
};


// T H E   D E S I G N S
// A board passes the pixels of its screen: vic::layout::design<24> ui(width, height, density);
// Here the screen of the board is an area of the demo window.

// parts of the weather page
enum { PLACE, HOUR1, HOUR2, HOUR3, CLOCK, TEMP_DIAL, TEMP_TITLE, TEMP_VALUE, LIGHT_DIAL, LIGHT_TITLE, LIGHT_VALUE,
       BARO_DIAL, BARO_TITLE, BARO_VALUE, CREDIT };

// parts of the player page
enum { COVER, TITLE, ARTIST, ALBUM, BARS, SEEK, PREV, PLAY, NEXT, TRACKS };


// the weather page, sizes in units of 0.2 mm
VIC_LAYOUT_CONSTEXPR vic::layout::design<24> weather_design(const vic::rect_type& screen, std::uint16_t density)
{
  vic::layout::design<24> ui(screen, density);   // the screen: a column, top to bottom
  ui.margin(4);
  ui.gap(4);

  ui.row().optional(1);                        // header
    ui.add(PLACE, 70, 12).grow(2);
    ui.add(HOUR1, 40, 34).optional(5);
    ui.add(HOUR2, 40, 34).optional(6);
    ui.add(HOUR3, 40, 34).optional(7);
    ui.add(CLOCK, 50, 16).grow();
  ui.end();
  ui.auto_row().grow();                        // the gauges: side by side, on a portrait screen stacked
    ui.column().grow();                        // temperature: always there
      ui.add(TEMP_DIAL,  120, 120).least(50, 50).grow();   // 24 mm, on a tight screen down to 10 mm
      ui.add(TEMP_TITLE,  60,  10).optional(4);
      ui.add(TEMP_VALUE,  60,  12);
    ui.end();
    ui.column().optional(2).grow();            // lightning: only with room for a 24 mm dial
      ui.add(LIGHT_DIAL, 120, 120).grow();
      ui.add(LIGHT_TITLE, 60,  10).optional(4);
      ui.add(LIGHT_VALUE, 60,  12);
    ui.end();
    ui.column().optional(3).grow();            // barometer: the same
      ui.add(BARO_DIAL,  120, 120).grow();
      ui.add(BARO_TITLE,  60,  10).optional(4);
      ui.add(BARO_VALUE,  60,  12);
    ui.end();
  ui.end();
  ui.add(CREDIT, 80, 10);                      // required

  ui.apply();                                  // decides what stays and where everything goes
  return ui;
}


// the player page
VIC_LAYOUT_CONSTEXPR vic::layout::design<20> player_design(const vic::rect_type& screen, std::uint16_t density, bool touch)
{
  vic::layout::design<20> ui(screen, density);
  ui.margin(4);
  ui.gap(4);

  ui.auto_row().grow();                        // player beside the track list
    ui.column().grow();
      ui.auto_row().grow();                    // cover beside the texts, on a portrait screen above them
        ui.add(COVER, 60, 60).optional(4).grow();
        ui.column().grow(2);
          ui.add(TITLE,  80, 16);              // required
          ui.add(ARTIST, 80, 13).optional(1);
          ui.add(ALBUM,  80, 13).optional(3);
          ui.add(BARS,   70, 20).optional(5).grow();
        ui.end();
      ui.end();
      ui.add(SEEK, 80, 12);                    // required
      ui.row().optional(2).when(touch);        // three buttons, only on a board with touch
        ui.add(PREV, 36, 24).grow();
        ui.add(PLAY, 36, 24).grow();
        ui.add(NEXT, 36, 24).grow();
      ui.end();
    ui.end();
    ui.add(TRACKS, 180, 130).optional(6).grow();           // only where there is room for a list
  ui.end();

  ui.apply();
  return ui;
}


// H E L P E R S

/**
 * Slow sine wave between lo and hi
 * \param t Frame counter
 * \param period Period in frames
 * \param phase Phase in degree
 */
std::int16_t wave(std::uint32_t t, std::uint32_t period, std::int16_t phase, std::int16_t lo, std::int16_t hi)
{
  const std::int16_t a = static_cast<std::int16_t>((t * 360U / period + static_cast<std::uint32_t>(phase)) % 360U);
  const std::int32_t s = vic::util::sin(a) + 16384;   // 0 .. 32768
  return static_cast<std::int16_t>(lo + (static_cast<std::int32_t>(hi - lo) * s) / 32768);
}


// a text
const std::uint8_t* str(const char* text)
{
  return reinterpret_cast<const std::uint8_t*>(text);
}


// a label without a place, it gets one from the page
label_type::config_type label_cfg(const vic::font::font_type& font, label_type::align_type align, vic::color::value_type color)
{
  const label_type::config_type cfg = { { 0, 0 }, 0U, 0U, &font, align, color, COL_BG, vic::color::none };
  return cfg;
}


// a gauge without a place. The ring and the needle are given for a radius of 60 pixels, place() scales them
gauge_type::config_type gauge_cfg(std::int16_t lower, std::int16_t upper, const vic::widget::band_type* bands, std::uint8_t band_count)
{
  const gauge_type::config_type cfg = { { 0, 0 }, 60U, 7U, -120, 120, lower, upper, bands, band_count, 7U, 46U, 3U,
                                        COL_RING, COL_TEXT, COL_TEXT, vic::color::gray12, COL_BG };
  return cfg;
}


/**
 * Draw the frame of the demo window: the caption line, and the screen of the board as an area in the middle
 * \param board The board
 * \param density Pixels per inch of its screen
 * \param page Name of the page
 * \return The screen of the board in the window
 */
vic::rect_type draw_board(const board_type& board, std::uint16_t density, const char* page)
{
  const std::int16_t sw = static_cast<std::int16_t>(head().screen_width());
  const std::int16_t sh = static_cast<std::int16_t>(head().screen_height());
  const std::int16_t x  = static_cast<std::int16_t>((sw - board.width) / 2);
  const std::int16_t y  = static_cast<std::int16_t>(CAPTION_H + (sh - CAPTION_H - board.height) / 2);
  const vic::rect_type screen = { x, y, static_cast<std::int16_t>(x + board.width), static_cast<std::int16_t>(y + board.height) };

  vic::dc dc(head());
  vic::tc tc(dc);
  dc.present_lock();
  dc.set_color(COL_DESK);
  dc.box({ 0, 0, sw, sh });
  dc.set_color(COL_BG);
  dc.box(screen);
  if ((board.width < sw) && (board.height < sh - CAPTION_H)) {
    dc.set_color(COL_FRAME);
    dc.rectangle({ static_cast<std::int16_t>(screen.left - 1), static_cast<std::int16_t>(screen.top - 1),
                   static_cast<std::int16_t>(screen.right + 1), static_cast<std::int16_t>(screen.bottom + 1) });
  }

  char text[96];
  (void)snprintf(text, sizeof(text), "%s:  %d x %d pixels, %u.%02u\", %u ppi  -  %s", board.name, board.width, board.height,
                 static_cast<unsigned>(board.diagonal / 100U), static_cast<unsigned>(board.diagonal % 100U),
                 static_cast<unsigned>(density), page);
  const vic::font::sized font(montserrat, 16);
  dc.set_color(COL_PANEL);
  dc.box({ 0, 0, sw, CAPTION_H });
  tc.set_font(font);
  tc.set_color(COL_TEXT);
  tc.out({ 8, 4 }, str(text));
  dc.present_lock(false);

  return screen;
}


// W E A T H E R   P A G E

// the forecast of one hour
struct hour_type {
  const char*   time;
  const char*   temp;
  std::uint8_t  cloud;      // cloud cover in percent
};

const hour_type hours[3] = { { "15:00", "22\xC2\xB0", 0U }, { "16:00", "21\xC2\xB0", 40U }, { "17:00", "19\xC2\xB0", 90U } };

// bands of the dials (the temperature is stored times 10)
const vic::widget::band_type bands_temp[]  = { { -200, 0, COL_BLUE }, { 0, 250, COL_GREEN }, { 250, 400, COL_RED } };
const vic::widget::band_type bands_light[] = { { 0, 10, COL_RED }, { 10, 20, COL_YELLOW }, { 20, 40, COL_GREEN } };
const vic::widget::band_type bands_baro[]  = { { 960, 1000, COL_BLUE }, { 1000, 1030, COL_GREEN }, { 1030, 1060, COL_YELLOW } };


/**
 * Draw the forecast of one hour. The drawing is made for an area of 40 x 34, the view scales it into the canvas
 */
void draw_hour(canvas_type& widget, vic::dc& dc, const vic::layout::view& v, void* arg)
{
  (void)widget;
  const hour_type& hour = *static_cast<const hour_type*>(arg);
  const vic::font::sized small(montserrat, v.len(10));
  const vic::font::sized big(montserrat, v.len(13));
  vic::tc tc(dc);

  tc.set_font(small);
  tc.set_color(COL_NAME);
  tc.out({ v.x(4), v.y(3) }, str(hour.time));

  // sun and cloud
  dc.anti_aliasing_enable();
  if (hour.cloud < 80U) {
    dc.set_color(COL_YELLOW);
    dc.disc({ v.x(10), v.y(23) }, static_cast<std::uint16_t>(v.len(5)));
  }
  if (hour.cloud > 20U) {
    dc.set_color(vic::color::gray12);
    dc.disc({ v.x(7),  v.y(26) }, static_cast<std::uint16_t>(v.len(3)));
    dc.disc({ v.x(11), v.y(25) }, static_cast<std::uint16_t>(v.len(4)));
    dc.disc({ v.x(14), v.y(27) }, static_cast<std::uint16_t>(v.len(3)));
  }
  dc.anti_aliasing_enable(false);

  tc.set_font(big);
  tc.set_color(COL_TEXT);
  tc.out({ v.x(20), v.y(17) }, str(hour.temp));
}


/**
 * Show the weather page on the screen of a board
 * \param board The board
 * \param frames Number of frames to show it
 */
void weather_page(const board_type& board, std::uint32_t frames)
{
  const std::uint16_t  density = vic::layout::density(static_cast<std::uint16_t>(board.width), static_cast<std::uint16_t>(board.height), board.diagonal);
  const vic::rect_type screen  = draw_board(board, density, "weather page");

  // the page of this screen
  const vic::layout::design<24> page = weather_design(screen, density);

  // fonts: 12 units are 2.4 mm on every panel
  const vic::font::sized font_clock(montserrat, page.px(16));
  const vic::font::sized font_text (montserrat, page.px(12));
  const vic::font::sized font_small(montserrat, page.px(10));

  // widgets
  label_type  place_name (head(), label_cfg(font_text,  label_type::align_left,   COL_TEXT));
  label_type  clock      (head(), label_cfg(font_clock, label_type::align_right,  COL_TEXT));
  label_type  temp_title (head(), label_cfg(font_small, label_type::align_center, COL_NAME));
  label_type  temp_value (head(), label_cfg(font_text,  label_type::align_center, COL_TEXT));
  label_type  light_title(head(), label_cfg(font_small, label_type::align_center, COL_NAME));
  label_type  light_value(head(), label_cfg(font_text,  label_type::align_center, COL_TEXT));
  label_type  baro_title (head(), label_cfg(font_small, label_type::align_center, COL_NAME));
  label_type  baro_value (head(), label_cfg(font_text,  label_type::align_center, COL_TEXT));
  label_type  credit     (head(), label_cfg(font_small, label_type::align_center, COL_NAME));
  gauge_type  temp_dial  (head(), gauge_cfg(-200, 400, bands_temp,  3U));
  gauge_type  light_dial (head(), gauge_cfg(   0,  40, bands_light, 3U));
  gauge_type  baro_dial  (head(), gauge_cfg( 960, 1060, bands_baro, 3U));
  const canvas_type::config_type hour_cfg = { { 0, 0, 0, 0 }, 40, 34, static_cast<std::uint8_t>(page.px(3)), COL_PANEL, vic::color::none };
  canvas_type hour1(head(), hour_cfg);
  canvas_type hour2(head(), hour_cfg);
  canvas_type hour3(head(), hour_cfg);
  hour1.set_draw_handler(draw_hour, const_cast<hour_type*>(&hours[0]));
  hour2.set_draw_handler(draw_hour, const_cast<hour_type*>(&hours[1]));
  hour3.set_draw_handler(draw_hour, const_cast<hour_type*>(&hours[2]));

  // each widget gets the box of its part, the widget of a part which is not shown is hidden
  vic::layout::place(page, PLACE,       place_name);
  vic::layout::place(page, HOUR1,       hour1);
  vic::layout::place(page, HOUR2,       hour2);
  vic::layout::place(page, HOUR3,       hour3);
  vic::layout::place(page, CLOCK,       clock);
  vic::layout::place(page, TEMP_DIAL,   temp_dial);
  vic::layout::place(page, TEMP_TITLE,  temp_title);
  vic::layout::place(page, TEMP_VALUE,  temp_value);
  vic::layout::place(page, LIGHT_DIAL,  light_dial);
  vic::layout::place(page, LIGHT_TITLE, light_title);
  vic::layout::place(page, LIGHT_VALUE, light_value);
  vic::layout::place(page, BARO_DIAL,   baro_dial);
  vic::layout::place(page, BARO_TITLE,  baro_title);
  vic::layout::place(page, BARO_VALUE,  baro_value);
  vic::layout::place(page, CREDIT,      credit);

  // draw them, a hidden widget draws nothing
  temp_dial.anti_aliasing_enable();
  light_dial.anti_aliasing_enable();
  baro_dial.anti_aliasing_enable();
  place_name.init();  clock.init();        credit.init();
  hour1.init();       hour2.init();        hour3.init();
  temp_dial.init();   temp_title.init();   temp_value.init();
  light_dial.init();  light_title.init();  light_value.init();
  baro_dial.init();   baro_title.init();   baro_value.init();

  // static texts
  place_name.set_text("Hannover");
  clock.set_text("14:08");
  temp_title.set_text("Outside");
  light_title.set_text("Lightning");
  baro_title.set_text("Pressure");
  credit.set_text("Data: vic demo");

  for (std::uint32_t t = 0U; t < frames; ++t) {
    const std::int16_t v_temp  = wave(t, 300U,   0, 120,  290);
    const std::int16_t v_light = wave(t, 220U,  90,   4,   36);
    const std::int16_t v_baro  = wave(t, 400U, 200, 985, 1040);

    temp_dial.set_value(v_temp);      temp_value.set_value(v_temp, 1U, " \xC2\xB0" "C");
    light_dial.set_value(v_light);    light_value.set_value(v_light, 0U, " km");
    baro_dial.set_value(v_baro);      baro_value.set_value(v_baro, 0U, " hPa");

    vic::io::delay(FRAME_MS);
  }
}


// P L A Y E R   P A G E

const list_type::row_type tracks[] = {
  { "Morning Light",    "3:42", 0U }, { "Paper Planes",     "4:05", 0U }, { "Blue Hour",        "5:18", 0U },
  { "Slow Train North", "3:57", 0U }, { "Glass and Copper", "4:31", 0U }, { "Low Tide",         "6:02", 0U },
  { "Night Shift",      "3:26", 0U }, { "Seven Bridges",    "4:48", 0U }, { "Last Bus Home",    "5:09", 0U },
  { "Quiet Engines",    "4:12", 0U }
};


/**
 * Draw the record. The drawing is made for an area of 128 x 128, the view scales it into the canvas
 */
void draw_record(canvas_type& widget, vic::dc& dc, const vic::layout::view& v, void* arg)
{
  (void)widget; (void)arg;
  const vic::vertex_type c = { v.x(64), v.y(64) };
  dc.anti_aliasing_enable();
  dc.set_color(vic::color::gray02);
  dc.disc(c, static_cast<std::uint16_t>(v.len(60)));        // the record
  dc.set_color(vic::color::gray05);
  dc.circle(c, static_cast<std::uint16_t>(v.len(52)));      // grooves
  dc.circle(c, static_cast<std::uint16_t>(v.len(44)));
  dc.circle(c, static_cast<std::uint16_t>(v.len(36)));
  dc.circle(c, static_cast<std::uint16_t>(v.len(28)));
  dc.set_color(COL_RED);
  dc.disc(c, static_cast<std::uint16_t>(v.len(20)));        // the label
  dc.set_color(COL_BG);
  dc.disc(c, static_cast<std::uint16_t>(v.len(3)));         // the hole
  dc.anti_aliasing_enable(false);
}


/**
 * Turn the record: a mark on its label, drawn with the view of the canvas
 * \param cover The canvas of the record
 * \param t Frame counter
 */
void turn_record(const canvas_type& cover, std::uint32_t t)
{
  if (!cover.visible()) {
    return;
  }
  const vic::layout::view v = cover.view();
  const vic::vertex_type  c = { v.x(64), v.y(64) };
  const std::int16_t      a = static_cast<std::int16_t>((t * 8U) % 360U);
  const std::int32_t      r = v.len(13);
  vic::dc dc(head());
  dc.present_lock();
  dc.anti_aliasing_enable();
  dc.set_color(COL_RED);
  dc.disc(c, static_cast<std::uint16_t>(v.len(17)));
  dc.set_color(COL_TEXT);
  dc.disc({ static_cast<std::int16_t>(c.x + (r * vic::util::cos(a)) / 16384), static_cast<std::int16_t>(c.y + (r * vic::util::sin(a)) / 16384) },
          static_cast<std::uint16_t>(v.len(3)));
  dc.set_color(COL_BG);
  dc.disc(c, static_cast<std::uint16_t>(v.len(3)));
  dc.present_lock(false);
}


/**
 * Draw the spectrum: bars in an area which the application draws itself, the design gives the rect
 * \param area The rect of the part
 * \param t Frame counter
 */
void draw_spectrum(const vic::rect_type& area, std::uint32_t t)
{
  const std::int16_t width  = static_cast<std::int16_t>(area.right - area.left);
  const std::int16_t height = static_cast<std::int16_t>(area.bottom - area.top);
  const std::int16_t count  = 12;
  const std::int16_t pitch  = static_cast<std::int16_t>(width / count);
  if ((pitch < 2) || (height < 2)) {
    return;
  }
  vic::dc dc(head());
  dc.present_lock();
  for (std::int16_t i = 0; i < count; ++i) {
    const std::int16_t level = wave(t, static_cast<std::uint32_t>(22 + 5 * i), static_cast<std::int16_t>(i * 67), 1, height);
    const std::int16_t left  = static_cast<std::int16_t>(area.left + i * pitch);
    const std::int16_t right = static_cast<std::int16_t>(left + pitch - (pitch > 3 ? 2 : 1));
    const std::int16_t top   = static_cast<std::int16_t>(area.bottom - level);
    dc.set_color(COL_BG);
    dc.box({ left, area.top, right, top });
    dc.set_color(COL_CYAN);
    dc.box({ left, top, right, area.bottom });
  }
  dc.present_lock(false);
}


/**
 * Show the player page on the screen of a board
 * \param board The board
 * \param frames Number of frames to show it
 */
void player_page(const board_type& board, std::uint32_t frames)
{
  const std::uint16_t  density = vic::layout::density(static_cast<std::uint16_t>(board.width), static_cast<std::uint16_t>(board.height), board.diagonal);
  const vic::rect_type screen  = draw_board(board, density, "player page");

  // the page of this screen, of a board with touch
  const vic::layout::design<20> page = player_design(screen, density, true);

  // fonts
  const vic::font::sized font_title(montserrat, page.px(16));
  const vic::font::sized font_text (montserrat, page.px(12));

  // widgets
  const canvas_type::config_type cover_cfg = { { 0, 0, 0, 0 }, 128, 128, 0U, COL_BG, vic::color::none };
  canvas_type cover(head(), cover_cfg);
  cover.set_draw_handler(draw_record);
  label_type  title (head(), label_cfg(font_title, label_type::align_left, COL_TEXT));
  label_type  artist(head(), label_cfg(font_text,  label_type::align_left, COL_NAME));
  label_type  album (head(), label_cfg(font_text,  label_type::align_left, COL_NAME));
  const progress_type::config_type seek_cfg = { { 0, 0 }, 0U, 0U, progress_type::left_to_right, 0, 100, COL_CYAN, COL_PANEL, COL_FRAME };
  progress_type seek(head(), seek_cfg);
  const std::uint8_t radius = static_cast<std::uint8_t>(page.px(4));
  const button_type::config_type prev_cfg = { { 0, 0, 0, 0 }, radius, &font_text, "Prev", COL_TEXT, COL_PANEL, COL_BLUE, COL_FRAME, nullptr, vic::color::none };
  const button_type::config_type play_cfg = { { 0, 0, 0, 0 }, radius, &font_text, "Pause", COL_TEXT, COL_PANEL, COL_BLUE, COL_FRAME, nullptr, COL_BLUE };
  const button_type::config_type next_cfg = { { 0, 0, 0, 0 }, radius, &font_text, "Next", COL_TEXT, COL_PANEL, COL_BLUE, COL_FRAME, nullptr, vic::color::none };
  button_type prev(head(), prev_cfg);
  button_type play(head(), play_cfg);
  button_type next(head(), next_cfg);
  const list_type::config_type tracks_cfg = { { 0, 0, 0, 0 }, &font_text, static_cast<std::uint8_t>(page.px(17)), static_cast<std::uint8_t>(page.px(3)),
                                              COL_TEXT, COL_PANEL, COL_BG, COL_CYAN, COL_FRAME };
  list_type track_list(head(), tracks_cfg);
  track_list.set_rows(tracks, static_cast<std::uint16_t>(sizeof(tracks) / sizeof(tracks[0])));
  track_list.set_selected(2U);

  // each widget gets the box of its part, the widget of a part which is not shown is hidden
  vic::layout::place(page, COVER,  cover);
  vic::layout::place(page, TITLE,  title);
  vic::layout::place(page, ARTIST, artist);
  vic::layout::place(page, ALBUM,  album);
  vic::layout::place(page, SEEK,   seek);
  vic::layout::place(page, PREV,   prev);
  vic::layout::place(page, PLAY,   play);
  vic::layout::place(page, NEXT,   next);
  vic::layout::place(page, TRACKS, track_list);

  // draw them, a hidden widget draws nothing
  play.set_active(true);
  cover.init();  title.init();  artist.init();  album.init();
  seek.init();   prev.init();   play.init();    next.init();
  track_list.init();

  title.set_text("Blue Hour");
  artist.set_text("The Night Shift Quartet");
  album.set_text("Seven Bridges (2026)");

  for (std::uint32_t t = 0U; t < frames; ++t) {
    seek.set_pos(static_cast<std::int16_t>(20U + (t * 60U) / (frames > 1U ? frames : 1U)));
    turn_record(cover, t);
    if (page.shown(BARS)) {
      draw_spectrum(page.rect(BARS), t);
    }
    vic::io::delay(FRAME_MS);
  }
}

} // namespace


// demo
void demo()
{
  head().init();

  for (;;) {
    for (std::size_t i = 0U; i < sizeof(boards) / sizeof(boards[0]); ++i) {
      weather_page(boards[i], FRAMES);
      player_page(boards[i], FRAMES);
    }
  }
}
