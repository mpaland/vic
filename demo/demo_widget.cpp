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
// \brief Widget demo: every widget with its specific features on one screen
//
// Six group boxes, one per widget:
// - progress: all four orientations, with and without border, bouncing with step_it(),
//   the top bar changes its color with set_color()
// - image:    an XPM3 icon, a monochrome L1 pattern with a cycling color, a spinning coin
//   out of a RGB565 sprite sheet rendered as raw pixel rows, an ARGB8888 alpha ramp and a JPEG photo,
//   which is decoded by vicpic directly in 1/8 of its size and averaged into its box
// - label:    left / center / right alignment, border and background, a fixed point value
//   readout without floating point and inline color escapes
// - gauge:    a 270 degree gauge with bands, ticks, hub, background disc and anti aliasing
//   next to a plain 180 degree gauge without anti aliasing
// - bargauge: all four orientations with bands, ticks, fill mode and one or two markers
// - groupbox: the frames around all of them
// The second page (the pages alternate every 15 s) shows:
// - arc:      a full ring and a knob ring with 10 segments filling with the value, anti aliased
// - led:      round and square LEDs, running light and bit patterns
// - spinner:  three rotating ring segments with different sweep, speed and direction
// - textbox:  word wrapped multi line text with a color escape, scrolled line by line
// - input:    the event routing: a simulated touch cursor taps on LED "buttons" and on empty
//             space, base::event() routes the event to the widget and its handler reacts
// The third page shows the input widgets and the compass:
// - compass:  a heading up compass rose with a turning heading
// - button:   soft keys with icon and caption, the tapped one is the active one
// - checkbox, switch, button, slider, spinbox operated by the simulated touch cursor
// The fourth page shows the level indicators:
// - vumeter:  a stereo pair with a three color gradient, a single colored and a two color meter,
//   an upright pair with four hard color zones, all four orientations
// - battery:  a phone size battery, the low level color, the charging symbol, the level as blocks
//   and upright batteries
// The fifth page shows the svg widget with the Bootstrap Icons (MIT), rendered by SVGIN in its micro profile:
// - icons:    22 icons with their own tint color
// - scaling:  one icon from 12 to 48 pixel, the vector is rendered sharp at every size
// - color / document: a big icon which changes its tint every frame and its document every second
// The sixth page is a weather station with multicolor Twemoji icons (CC-BY 4.0), every path has its own color:
// - weather:  the weather of today with a big icon, the temperature, wind and rain
// - forecast: the next seven days, the station moves on by one day every two seconds
// The seventh page shows the qrcode widget, one code per group box:
// - URL:      a link, black on white, ECC level L
// - WiFi:     a WiFi login (scanned, a phone offers to join the network), dark blue, ECC level M
// - live:     a clock with tenths on yellow, ECC level Q, every new text draws only the changed modules
// The eighth page shows the text entry:
// - keyboard: the QWERTY layout (and the symbols behind the switch key), the simulated touch cursor types
//             a text with shift, a typo and backspace
// - editfield: the field the keyboard types into, with a blinking cursor
// - qrcode:   a small code which follows the text of the field
// The ninth page shows the list and the menu:
// - menu:     a static const menu tree operated by touch: a submenu with a value, a check and radio items
//             and OK / Cancel, a value in edit mode (taps on the right half step up, a tap on another row
//             accepts) and a value with labels
// - list:     24 sensors with live values, refresh() draws only the changed rows, a check mark flags an alarm
// The tenth page shows the roller:
// - date:     day, month and year rollers operated by touch: drags move one option per slot height, a tap
//             on an outer slot selects its option, the year stops at its ends, the others wrap around
// - time:     hour and minute with leading zeros operated by a knob: NEXT / PREV step, ENTER passes the
//             focus to the next roller
// The eleventh page shows the chart:
// - sweep:    two sensors, a line with area and a wide line, value labels, grid and an alarm threshold, the
//             write position wraps and every sample draws only the changed points
// - xy:       a Lissajous figure, series 0 holds the x values, the oldest point drops
// - stacked:  three bar series stacked per day with day labels and a limit, a changed value draws only its bar part
// - shift:    a line with points which scrolls left with every new value
// The twelfth page shows the message box over a machine panel:
// - msgbox:   info, warning, question and error boxes with one to three buttons, the touch cursor taps a
//             button, the box closes and its close callback redraws the panel and shows the result
// - modal:    a box without buttons takes the tap beside it, the page closes it with close()
// The thirteenth page shows the marquee:
// - matrix:   a text runs over a LED matrix of 72 x 8 LEDs, which is a head of its own
// - loop:     the next copy of the text follows with a gap
// - once:     one pass, step() tells when the text has left and the next message is set
// - others:   to the right, the speed with set_step(), a title which goes back and forth with set_pos()
//
// Link this file together with windows/main.cpp (see demo/CMakeLists.txt)
//
///////////////////////////////////////////////////////////////////////////////

#include <cstdint>

// the JPEG decoder of the image widget and the smooth scaling: the decoders of the image files and the
// smooth scaling are switched off in vic_cfg.h by default, a project switches them on there
#include "vic_cfg.h"
#undef VICPIC_DISABLE_SUPPORT_JPEG
#undef VICPIC_DISABLE_SUPPORT_SMOOTH

#include "dc.h"
#include "widget/progress.h"
#include "widget/image.h"
#include "widget/label.h"
#include "widget/marquee.h"
#include "widget/groupbox.h"
#include "widget/gauge.h"
#include "widget/bargauge.h"
#include "widget/arc.h"
#include "widget/led.h"
#include "widget/spinner.h"
#include "widget/textbox.h"
#include "widget/button.h"
#include "widget/checkbox.h"
#include "widget/switch.h"
#include "widget/slider.h"
#include "widget/spinbox.h"
#include "widget/compass.h"
#include "widget/vumeter.h"
#include "widget/battery.h"
#include "widget/svg.h"
#include "widget/qrcode.h"
#include "widget/editfield.h"
#include "widget/editor.h"
#include "widget/keyboard.h"
#include "widget/list.h"
#include "widget/menu.h"
#include "widget/roller.h"
#include "widget/chart.h"
#include "widget/msgbox.h"
#include "sprite.h"
#include "head/dummy.h"

// fonts
#include "font/LCD_6x8.h"
#include "font/LCD_6x10.h"
#include "font/Montserrat_12_aa2.h"
#include "font/Montserrat_16_aa4.h"

// the coin sprite sheet is used as raw RGB565 bitmap
#include "sprite_sheets/coin.h"

// image files (the JPEG photo of the image group)
#include "images/images.h"

// SVG icons for the svg widget
#include "svg_icons/bootstrap.h"
#include "svg_icons/twemoji.h"


// the head is created in main.cpp
extern vic::drv& get_singlehead(void);

// output head
static vic::drv& head()
{
  return get_singlehead();
}


namespace {

const std::uint32_t FRAME_MS = 40U;     // 25 frames per second

// colors
const vic::color::value_type COL_BG     = vic::color::black;
const vic::color::value_type COL_RING   = vic::color::gray04;
const vic::color::value_type COL_TEXT   = vic::color::white;
const vic::color::value_type COL_NAME   = vic::color::white;
const vic::color::value_type COL_FRAME  = vic::color::gray08;
const vic::color::value_type COL_GREEN  = vic::color::argb(0x20U, 0xD0U, 0x20U);
const vic::color::value_type COL_YELLOW = vic::color::argb(0xF0U, 0xD0U, 0x20U);
const vic::color::value_type COL_RED    = vic::color::argb(0xF0U, 0x20U, 0x20U);
const vic::color::value_type COL_CYAN   = vic::color::argb(0x40U, 0xE0U, 0xFFU);
const vic::color::value_type COL_ORANGE = vic::color::argb(0xFFU, 0x90U, 0x20U);
const vic::color::value_type COL_BLUE   = vic::color::argb(0x40U, 0x80U, 0xFFU);

// fonts
vic::font::LCD_6x8           font_6x8;    // 1 bpp, for the LED matrix
vic::font::LCD_6x10          font_lcd;    // 1 bpp, crisp captions
vic::font::Montserrat_16_aa4 font_16;     // 4 bpp readouts

typedef vic::widget::gauge<>    gauge_type;
typedef vic::widget::bargauge<> bar_type;
typedef vic::widget::label      label_type;
typedef vic::widget::groupbox   group_type;
typedef vic::widget::progress   progress_type;


// B A N D S   A N D   M A R K E R S
const vic::widget::band_type bands_gauge[] = { { 10, 70, COL_GREEN }, { 70, 85, COL_YELLOW }, { 85, 100, COL_RED } };
const vic::widget::band_type bands_v[]     = { {  0, 15, COL_RED }, { 15, 30, COL_YELLOW }, { 30, 100, COL_GREEN } };
const vic::widget::band_type bands_h[]     = { {  0, 60, COL_GREEN }, { 60, 80, COL_YELLOW }, { 80, 100, COL_RED } };
const vic::widget::band_type bands_fill[]  = { { 90, 100, COL_RED } };

const bar_type::marker_type marker_dual[]  = { { COL_TEXT, bar_type::side_before, 4U }, { COL_CYAN, bar_type::side_after, 4U } };
const bar_type::marker_type marker_after[] = { { COL_TEXT, bar_type::side_after,  4U } };
const bar_type::marker_type marker_before[]= { { COL_TEXT, bar_type::side_before, 4U } };


// B I T M A P S

// XPM3 icon, 16 x 16, 5 colors, transparent corners
const char* xpm_icon[] = {
  "16 16 5 1",
  "  c None",
  ". c #F0D020",
  "o c #A08010",
  "x c #202020",
  "r c #F02020",
  "     oooooo     ",
  "   oo......oo   ",
  "  o..........o  ",
  " o............o ",
  " o...xx..xx...o ",
  "o....xx..xx....o",
  "o..............o",
  "o..............o",
  "o..r........r..o",
  "o..rr......rr..o",
  " o..rrrrrrrr..o ",
  " o....rrrr....o ",
  "  o..........o  ",
  "   oo......oo   ",
  "     oooooo     ",
  "                "
};

// L1 pattern, 16 x 16, as ASCII art, converted to a LSB first bitmap at startup
const char* l1_art[16] = {
  "................",
  "..XXXX....XXXX..",
  ".XXXXXX..XXXXXX.",
  "XXXXXXXXXXXXXXXX",
  "XXXXXXXXXXXXXXXX",
  "XXXXXXXXXXXXXXXX",
  "XXXXXXXXXXXXXXXX",
  ".XXXXXXXXXXXXXX.",
  "..XXXXXXXXXXXX..",
  "...XXXXXXXXXX...",
  "....XXXXXXXX....",
  ".....XXXXXX.....",
  "......XXXX......",
  ".......XX.......",
  "................",
  "................"
};
std::uint8_t l1_data[32];

// ARGB8888 alpha ramp, 40 x 12, yellow with alpha 0 .. 255 from left to right (B G R A)
const std::uint16_t ARGB_W = 40U;
const std::uint16_t ARGB_H = 12U;
std::uint8_t argb_data[ARGB_W * ARGB_H * 4U];

void build_images()
{
  for (std::size_t y = 0U; y < 16U; ++y) {
    std::uint16_t row = 0U;
    for (std::size_t x = 0U; x < 16U; ++x) {
      if (l1_art[y][x] == 'X') {
        row = static_cast<std::uint16_t>(row | (1U << x));
      }
    }
    l1_data[y * 2U]      = static_cast<std::uint8_t>(row & 0xFFU);
    l1_data[y * 2U + 1U] = static_cast<std::uint8_t>(row >> 8U);
  }
  for (std::size_t y = 0U; y < ARGB_H; ++y) {
    for (std::size_t x = 0U; x < ARGB_W; ++x) {
      std::uint8_t* p = &argb_data[(y * ARGB_W + x) * 4U];
      p[0] = 0x00U;                                                   // B
      p[1] = 0xD0U;                                                   // G
      p[2] = 0xF0U;                                                   // R
      p[3] = static_cast<std::uint8_t>(x * 255U / (ARGB_W - 1U));     // A
    }
  }
}


// C O N F I G   H E L P E R S
progress_type::config_type progress_cfg(std::int16_t x, std::int16_t y, std::uint16_t w, std::uint16_t h, progress_type::orientation_type o,
                                        vic::color::value_type bar, vic::color::value_type border)
{
  const progress_type::config_type cfg = { { x, y }, w, h, o, 0, 100, bar, vic::color::gray03, border };
  return cfg;
}

label_type::config_type label_cfg(std::int16_t x, std::int16_t y, std::uint16_t w, std::uint16_t h, const vic::font::font_type& font,
                                  label_type::align_type align, vic::color::value_type color,
                                  vic::color::value_type bg = COL_BG, vic::color::value_type border = vic::color::none)
{
  const label_type::config_type cfg = { { x, y }, w, h, &font, align, color, bg, border };
  return cfg;
}

group_type::config_type group_cfg(std::int16_t left, std::int16_t top, std::int16_t right, std::int16_t bottom, const char* title)
{
  const group_type::config_type cfg = { { left, top, right, bottom }, 4U, &font_lcd, title, COL_FRAME, COL_TEXT, COL_BG };
  return cfg;
}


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


/**
 * Advance a progress bar and bounce at the range ends
 */
void bounce(progress_type& p, std::int16_t& step)
{
  p.step_it();
  if ((p.get_pos() >= 100) || (p.get_pos() <= 0)) {
    step = static_cast<std::int16_t>(-step);
    p.set_step(step);
  }
}

} // namespace


/**
 * Page 1: progress, image, label, gauge and bargauge
 * \param frames Frames to show the page
 */
void page1(std::uint32_t frames)
{
  vic::dc _dc(head());

  // G R O U P   B O X E S
  group_type grp_progress(head(), group_cfg(  2,   8, 108,  92, "progress"));
  group_type grp_image  (head(), group_cfg(112,   8, 208,  92, "image"));
  group_type grp_label   (head(), group_cfg(212,   8, 318,  92, "label"));
  group_type grp_gauge   (head(), group_cfg(  2, 100, 160, 196, "gauge"));
  group_type grp_bar     (head(), group_cfg(164, 100, 318, 196, "bargauge"));

  // P R O G R E S S  -  four orientations
  progress_type p_ltr(head(), progress_cfg(10, 16, 90U,  8U, progress_type::left_to_right, COL_GREEN,  COL_TEXT));
  progress_type p_rtl(head(), progress_cfg(10, 28, 90U,  8U, progress_type::right_to_left, COL_ORANGE, vic::color::none));
  progress_type p_btt(head(), progress_cfg(10, 40,  8U, 44U, progress_type::bottom_to_top, COL_CYAN,   COL_TEXT));
  progress_type p_ttb(head(), progress_cfg(22, 40,  8U, 44U, progress_type::top_to_bottom, COL_BLUE,   vic::color::none));
  label_type    p_val(head(), label_cfg(36, 52, 64U, 18U, font_16, label_type::align_center, COL_TEXT));
  label_type    p_txt(head(), label_cfg(36, 72, 64U, 12U, font_lcd, label_type::align_center, COL_NAME));

  // B I T M A P  -  XPM, L1, RGB565, ARGB8888 and a JPEG file
  // RAM of the decoder of the image files, an image buffer is not needed: the JPEG decoder and one row of the photo (40 pixel) to average it
  static std::uint8_t decoder_ram[vicpic::jpeg::RAM_SIZE + 4U * 40U];
  vicpic::any         decoder(decoder_ram, sizeof(decoder_ram));
  vic::widget::image  img_xpm (head());
  vic::widget::image  img_l1  (head());
  vic::widget::image  img_coin(head());
  vic::widget::image  img_argb(head());
  vic::widget::image  img_jpeg(head(), decoder);
  // static captions leave the background untouched (color::none), so they may overlap the group box frame
  label_type bmp_txt1(head(), label_cfg(108, 38, 36U, 12U, font_lcd, label_type::align_center, COL_NAME, vic::color::none));
  label_type bmp_txt2(head(), label_cfg(138, 38, 36U, 12U, font_lcd, label_type::align_center, COL_NAME, vic::color::none));
  label_type bmp_txt3(head(), label_cfg(168, 38, 36U, 12U, font_lcd, label_type::align_center, COL_NAME, vic::color::none));
  label_type bmp_txt4(head(), label_cfg(114, 79, 48U, 12U, font_lcd, label_type::align_center, COL_NAME, vic::color::none));
  label_type bmp_txt5(head(), label_cfg(164, 79, 40U, 12U, font_lcd, label_type::align_center, COL_NAME, vic::color::none));

  // L A B E L  -  alignment, border, value, color escapes
  label_type l_left  (head(), label_cfg(220, 14, 90U, 13U, font_lcd, label_type::align_left,   COL_TEXT, COL_BG, COL_FRAME));
  label_type l_center(head(), label_cfg(220, 29, 90U, 13U, font_lcd, label_type::align_center, COL_TEXT, vic::color::gray03));
  label_type l_right (head(), label_cfg(220, 44, 90U, 13U, font_lcd, label_type::align_right,  COL_TEXT));
  label_type l_value (head(), label_cfg(220, 59, 90U, 16U, font_16, label_type::align_center, COL_YELLOW));
  label_type l_color (head(), label_cfg(220, 77, 90U, 13U, font_lcd, label_type::align_center, COL_TEXT));

  // G A U G E  -  full featured with anti aliasing and a plain one without
  const gauge_type::config_type g_full_cfg  = { { 44, 148 }, 36U, 7U, -135, 135, 0, 100, bands_gauge, 3U, 7U, 24U, 5U,
                                                COL_RING, COL_TEXT, COL_TEXT, vic::color::gray12, vic::color::gray02 };
  const gauge_type::config_type g_plain_cfg = { { 116, 150 }, 30U, 5U, -90, 90, 0, 100, nullptr, 0U, 5U, 22U, 3U,
                                                COL_BLUE, COL_TEXT, COL_YELLOW, vic::color::none, vic::color::none };
  gauge_type g_full (head(), g_full_cfg);
  gauge_type g_plain(head(), g_plain_cfg);
  g_full.anti_aliasing_enable();
  label_type g_full_val (head(), label_cfg(24, 164, 40U, 16U, font_16, label_type::align_center, COL_TEXT, vic::color::gray02));   // same bg as the gauge disc
  label_type g_full_txt (head(), label_cfg(14, 182, 60U, 12U, font_lcd, label_type::align_center, COL_NAME));
  label_type g_plain_val(head(), label_cfg(96, 156, 40U, 16U, font_16, label_type::align_center, COL_TEXT));
  label_type g_plain_txt(head(), label_cfg(86, 182, 60U, 12U, font_lcd, label_type::align_center, COL_NAME));

  // B A R G A U G E  -  four orientations
  const bar_type::config_type b_btt_cfg = { { 172, 108 },  14U, 80U, bar_type::bottom_to_top, 6U, 0, 100, bands_v, 3U, 0U,
                                            marker_dual, 2U, vic::color::none, COL_RING, COL_BG, COL_BG };
  const bar_type::config_type b_ttb_cfg = { { 192, 108 },  14U, 80U, bar_type::top_to_bottom, 6U, 0, 100, bands_fill, 1U, 5U,
                                            marker_after, 1U, COL_GREEN, COL_RING, COL_BG, COL_BG };
  const bar_type::config_type b_ltr_cfg = { { 214, 110 },  96U, 14U, bar_type::left_to_right, 5U, 0, 100, bands_h, 3U, 6U,
                                            marker_before, 1U, vic::color::none, COL_RING, COL_BG, COL_BG };
  const bar_type::config_type b_rtl_cfg = { { 214, 130 },  96U, 14U, bar_type::right_to_left, 5U, 0, 100, bands_fill, 1U, 0U,
                                            marker_after, 1U, COL_CYAN, COL_RING, COL_BG, COL_BG };
  bar_type b_btt(head(), b_btt_cfg);
  bar_type b_ttb(head(), b_ttb_cfg);
  bar_type b_ltr(head(), b_ltr_cfg);
  bar_type b_rtl(head(), b_rtl_cfg);
  label_type b_val1(head(), label_cfg(214, 150, 48U, 16U, font_16, label_type::align_center, COL_TEXT));
  label_type b_val2(head(), label_cfg(262, 150, 48U, 16U, font_16, label_type::align_center, COL_CYAN));
  label_type b_txt (head(), label_cfg(214, 168, 96U, 12U, font_lcd, label_type::align_center, COL_NAME));

  // I N I T  -  group boxes first, then the widgets inside
  grp_progress.init(); grp_image.init(); grp_label.init(); grp_gauge.init(); grp_bar.init();
  p_ltr.init(); p_rtl.init(); p_btt.init(); p_ttb.init(); p_val.init(); p_txt.init();
  bmp_txt1.init(); bmp_txt2.init(); bmp_txt3.init(); bmp_txt4.init(); bmp_txt5.init();
  l_left.init(); l_center.init(); l_right.init(); l_value.init(); l_color.init();
  g_full.init(); g_plain.init(); g_full_val.init(); g_full_txt.init(); g_plain_val.init(); g_plain_txt.init();
  b_btt.init(); b_ttb.init(); b_ltr.init(); b_rtl.init(); b_val1.init(); b_val2.init(); b_txt.init();

  // static images: the XPM icon, the ARGB8888 ramp over a blue box (shows the alpha blending) and the JPEG photo:
  // the file has 640 x 360 pixel, the decoder renders it directly in 1/8 size and averages that into the box
  img_xpm.render_xpm({ 118, 20 }, xpm_icon);
  _dc.set_color(vic::color::navy);
  _dc.box({ 118, 58, 158, 70 });
  img_argb.render_raw({ 118, 58 }, ARGB_W, ARGB_H, vic::color::format_ARGB8888, argb_data);
  (void)img_jpeg.render_image({ 164, 53, 204, 76 }, image_kingfisher, sizeof(image_kingfisher));

  // static texts
  p_txt.set_text("step_it()");
  bmp_txt1.set_text("XPM");
  bmp_txt2.set_text("L1");
  bmp_txt3.set_text("RGB565");
  bmp_txt4.set_text("ARGB8888");
  bmp_txt5.set_text("JPEG");
  l_left.set_text("left");
  l_center.set_text("center");
  l_right.set_text("right");
  g_full_txt.set_text("270deg AA");   // the LCD font has no degree sign
  g_plain_txt.set_text("180deg");
  b_txt.set_text("dual markers");

  // A N I M A T I O N
  std::int16_t step_ltr = 2, step_rtl = -3, step_btt = 3, step_ttb = 5;
  p_ltr.set_step(step_ltr); p_rtl.set_step(step_rtl);
  p_btt.set_step(step_btt); p_ttb.set_step(step_ttb);
  p_rtl.set_pos(50);
  p_ttb.set_pos(70);
  bool ltr_red = false;

  for (std::uint32_t t = 0U; t < frames; ++t) {
    // progress: bounce at different speeds, the top bar turns red above 80
    bounce(p_ltr, step_ltr);
    bounce(p_rtl, step_rtl);
    bounce(p_btt, step_btt);
    bounce(p_ttb, step_ttb);
    if (ltr_red != (p_ltr.get_pos() > 80)) {
      ltr_red = !ltr_red;
      p_ltr.set_color(ltr_red ? COL_RED : COL_GREEN);
    }
    p_val.set_value(p_ltr.get_pos(), 0U, " %");

    // image: the L1 pattern cycles its hue, the coin spins (one RGB565 sheet frame, drawn row by row)
    img_l1.set_color(vic::color::hsv(static_cast<std::uint16_t>((t * 3U) % 360U), 100U, 100U));
    img_l1.render_raw({ 148, 20 }, 16U, 16U, vic::color::format_L1, l1_data);
    if ((t % 4U) == 0U) {
      const std::uint32_t frame = (t / 4U) % 8U;
      _dc.present_lock();
      for (std::int16_t row = 0; row < 16; ++row) {
        img_coin.render_raw({ 178, static_cast<std::int16_t>(20 + row) }, 16U, 1U, vic::color::format_RGB565,
                            &sprite_sheet_coin_data[static_cast<std::uint32_t>(row) * 256U + frame * 32U]);
      }
      _dc.present_lock(false);
    }

    // label: a fixed point readout and alternating color escape text
    l_value.set_value(wave(t, 300U, 0, 0, 1500), 2U, " V");
    l_color.set_text(((t / 50U) & 1U) ? "\aFF4040red \a40FF40green \a4080FFblue" : "inline colors");

    // gauge
    const std::int16_t v_full  = wave(t, 400U,   0, 0, 100);
    const std::int16_t v_plain = wave(t, 250U, 120, 0, 100);
    g_full.set_value(v_full);   g_full_val.set_value(v_full);
    g_plain.set_value(v_plain); g_plain_val.set_value(v_plain);

    // bargauge
    const std::int16_t v_b1 = wave(t, 500U,  30, 0, 100);
    const std::int16_t v_b2 = wave(t, 500U,  80, 0, 100);
    b_btt.set_value(0U, v_b1); b_val1.set_value(v_b1);
    b_btt.set_value(1U, v_b2); b_val2.set_value(v_b2);
    b_ttb.set_value(0U, wave(t, 350U, 200, 0, 100));
    b_ltr.set_value(0U, wave(t, 450U, 300, 0, 100));
    b_rtl.set_value(0U, wave(t, 280U,  60, 0, 100));

    vic::io::delay(FRAME_MS);
  }
}


namespace {

// the text of the textbox, the widget keeps only the pointer
const char* textbox_text =
  "The textbox wraps a long text at spaces to the cell width and honors explicit line breaks.\n"
  "\aF0D020Color escapes\aFFFFFF work across lines. The text is not copied, lines which don't fit are "
  "scrolled in with scroll(1).";

// event handler of the input demo: toggles the LED and reports the event in a label
struct input_report_type {
  vic::widget::label* report;
  const char*         name;
};

void on_led_event(vic::widget::base& w, vic::vertex_type v, vic::widget::event_type ev, void* arg)
{
  (void)v;
  input_report_type* r = static_cast<input_report_type*>(arg);
  if (ev == vic::widget::event_tap) {
    static_cast<vic::widget::led&>(w).toggle();
    char txt[16] = "tap ";
    txt[4] = r->name[0]; txt[5] = 0;
    r->report->set_text(txt);
  }
  else if (ev == vic::widget::event_long_tap) {
    static_cast<vic::widget::led&>(w).set_state(false);
    char txt[16] = "long tap ";
    txt[9] = r->name[0]; txt[10] = 0;
    r->report->set_text(txt);
  }
}

} // namespace


/**
 * Page 2: arc, led, spinner, textbox and the input routing
 * \param frames Frames to show the page
 */
void page2(std::uint32_t frames)
{
  // G R O U P   B O X E S
  group_type grp_arc    (head(), group_cfg(  2,   8, 108,  92, "arc"));
  group_type grp_led    (head(), group_cfg(112,   8, 208,  92, "led"));
  group_type grp_spinner(head(), group_cfg(212,   8, 318,  92, "spinner"));
  group_type grp_text   (head(), group_cfg(  2, 100, 160, 196, "textbox"));
  group_type grp_input  (head(), group_cfg(164, 100, 318, 196, "input"));

  // A R C  -  a full ring (anti aliased) and the ring of a rotary knob with 10 segments
  const vic::widget::arc::config_type a_full_cfg = { { 30, 52 }, 27U, 8U, -180, 180, 0, 100, COL_GREEN, COL_RING, COL_BG,  0U, 0U };
  const vic::widget::arc::config_type a_part_cfg = { { 80, 52 }, 22U, 6U, -150, 150, 0, 100, COL_CYAN,  COL_RING, COL_BG, 10U, 6U };
  vic::widget::arc a_full(head(), a_full_cfg);
  vic::widget::arc a_part(head(), a_part_cfg);
  a_full.anti_aliasing_enable();
  a_part.anti_aliasing_enable();
  // the value labels must fit into the ring holes (radius 19 and 16) with two pixel clearance for the erased edges
  label_type a_full_val(head(), label_cfg(16, 44, 28U, 16U, font_16, label_type::align_center, COL_TEXT));
  label_type a_part_val(head(), label_cfg(67, 44, 26U, 16U, font_16, label_type::align_center, COL_TEXT));
  label_type a_txt     (head(), label_cfg( 8, 80, 96U, 12U, font_lcd, label_type::align_center, COL_NAME, vic::color::none));

  // L E D  -  four round LEDs as running light, three square LEDs showing a bit pattern
  const vic::color::value_type led_colors[4] = { COL_RED, COL_YELLOW, COL_GREEN, COL_BLUE };
  vic::widget::led::config_type led_cfg = { { 0, 30 }, 6U, vic::widget::led::shape_round, COL_RED, vic::color::gray03, vic::color::gray08 };
  led_cfg.center.x = 128; led_cfg.color_on = led_colors[0]; vic::widget::led led_r0(head(), led_cfg);
  led_cfg.center.x = 149; led_cfg.color_on = led_colors[1]; vic::widget::led led_r1(head(), led_cfg);
  led_cfg.center.x = 170; led_cfg.color_on = led_colors[2]; vic::widget::led led_r2(head(), led_cfg);
  led_cfg.center.x = 191; led_cfg.color_on = led_colors[3]; vic::widget::led led_r3(head(), led_cfg);
  led_cfg.shape = vic::widget::led::shape_square; led_cfg.radius = 7U; led_cfg.center.y = 58; led_cfg.color_on = COL_ORANGE;
  led_cfg.center.x = 138; vic::widget::led led_s0(head(), led_cfg);
  led_cfg.center.x = 160; vic::widget::led led_s1(head(), led_cfg);
  led_cfg.center.x = 182; vic::widget::led led_s2(head(), led_cfg);
  vic::widget::led* leds_round[4]  = { &led_r0, &led_r1, &led_r2, &led_r3 };
  vic::widget::led* leds_square[3] = { &led_s0, &led_s1, &led_s2 };
  label_type led_txt(head(), label_cfg(112, 76, 96U, 12U, font_lcd, label_type::align_center, COL_NAME, vic::color::none));

  // S P I N N E R  -  three ring segments, different sweep, speed and direction
  const vic::widget::spinner::config_type sp_big_cfg = { { 240, 50 }, 22U, 6U,  90U,   6, COL_TEXT,   COL_RING, COL_BG };
  const vic::widget::spinner::config_type sp_mid_cfg = { { 286, 38 }, 14U, 5U, 120U,  -8, COL_YELLOW, COL_RING, COL_BG };
  const vic::widget::spinner::config_type sp_sml_cfg = { { 286, 70 },  8U, 3U, 180U,  15, COL_CYAN,   COL_RING, COL_BG };
  vic::widget::spinner sp_big(head(), sp_big_cfg);
  vic::widget::spinner sp_mid(head(), sp_mid_cfg);
  vic::widget::spinner sp_sml(head(), sp_sml_cfg);
  sp_big.anti_aliasing_enable();
  label_type sp_txt(head(), label_cfg(212, 78, 56U, 12U, font_lcd, label_type::align_center, COL_NAME, vic::color::none));

  // T E X T B O X  -  word wrapped text, scrolled line by line
  const vic::widget::textbox::config_type tb_cfg = { { 8, 108 }, 146U, 62U, &font_lcd, vic::widget::textbox::align_left, 1U,
                                                     COL_TEXT, COL_BG, vic::color::none };
  vic::widget::textbox tb(head(), tb_cfg);
  label_type tb_txt(head(), label_cfg(8, 180, 146U, 12U, font_lcd, label_type::align_center, COL_NAME, vic::color::none));

  // I N P U T  -  three LED "buttons", a report label and a simulated touch cursor
  led_cfg.radius = 10U; led_cfg.center.y = 124; led_cfg.color_on = COL_GREEN;
  led_cfg.center.x = 192; vic::widget::led btn_a(head(), led_cfg);
  led_cfg.center.x = 241; vic::widget::led btn_b(head(), led_cfg);
  led_cfg.center.x = 290; vic::widget::led btn_c(head(), led_cfg);
  label_type btn_txt_a(head(), label_cfg(180, 140, 24U, 12U, font_lcd, label_type::align_center, COL_NAME));
  label_type btn_txt_b(head(), label_cfg(229, 140, 24U, 12U, font_lcd, label_type::align_center, COL_NAME));
  label_type btn_txt_c(head(), label_cfg(278, 140, 24U, 12U, font_lcd, label_type::align_center, COL_NAME));
  label_type report   (head(), label_cfg(170, 156, 142U, 16U, font_16, label_type::align_center, COL_YELLOW));
  label_type in_txt   (head(), label_cfg(170, 180, 142U, 12U, font_lcd, label_type::align_center, COL_NAME));
  input_report_type rep_a = { &report, "A" };
  input_report_type rep_b = { &report, "B" };
  input_report_type rep_c = { &report, "C" };
  btn_a.set_event_handler(on_led_event, &rep_a);
  btn_b.set_event_handler(on_led_event, &rep_b);
  btn_c.set_event_handler(on_led_event, &rep_c);
  // the cursor: a crosshair canvas sprite
  vic::sprite::canvas<64, 1> cursor(head(), 10);
  cursor.set_color(COL_TEXT);
  cursor.line({ -6, 0 }, { 6, 0 });
  cursor.line({ 0, -6 }, { 0, 6 });
  cursor.set_color(COL_RED);
  cursor.circle({ 0, 0 }, 3U);

  // I N I T  -  group boxes first, then the widgets inside
  grp_arc.init(); grp_led.init(); grp_spinner.init(); grp_text.init(); grp_input.init();
  a_full.init(); a_part.init(); a_full_val.init(); a_part_val.init(); a_txt.init();
  for (std::size_t i = 0U; i < 4U; ++i) { leds_round[i]->init(); }
  for (std::size_t i = 0U; i < 3U; ++i) { leds_square[i]->init(); }
  led_txt.init();
  sp_big.init(); sp_mid.init(); sp_sml.init(); sp_txt.init();
  tb.init(); tb_txt.init();
  btn_a.init(); btn_b.init(); btn_c.init(); btn_txt_a.init(); btn_txt_b.init(); btn_txt_c.init(); report.init(); in_txt.init();

  // static texts
  a_txt.set_text("ring / segments");
  led_txt.set_text("round / square");
  sp_txt.set_text("step()");
  tb.set_text(textbox_text);
  tb_txt.set_text("scroll(1)");
  btn_txt_a.set_text("A");
  btn_txt_b.set_text("B");
  btn_txt_c.set_text("C");
  in_txt.set_text("base::event()");

  // A N I M A T I O N
  // the cursor visits the three buttons and an empty spot, 100 frames per stop: 40 frames move, tap at frame 60
  const vic::vertex_type targets[4] = { { 192, 124 }, { 241, 124 }, { 290, 124 }, { 241, 184 } };
  vic::vertex_type cursor_pos = targets[3];
  for (std::uint32_t t = 0U; t < frames; ++t) {
    // arc
    const std::int16_t v_full = wave(t, 300U,   0, 0, 99);
    const std::int16_t v_part = wave(t, 220U, 180, 0, 99);
    a_full.set_value(v_full); a_full_val.set_value(v_full);
    a_part.set_value(v_part); a_part_val.set_value(v_part);

    // led: running light and a 3 bit counter
    for (std::size_t i = 0U; i < 4U; ++i) { leds_round[i]->set_state(((t / 10U) % 4U) == i); }
    for (std::size_t i = 0U; i < 3U; ++i) { leds_square[i]->set_state((((t / 25U) >> i) & 1U) != 0U); }

    // spinner
    sp_big.step();
    sp_mid.step();
    if ((t % 2U) == 0U) { sp_sml.step(); }

    // textbox: scroll one line every 50 frames, start over at the end
    if ((t % 50U) == 49U) {
      if (tb.get_first_line() + tb.get_visible_lines() >= tb.get_line_count()) { tb.set_first_line(0U); }
      else                                                                      { tb.scroll(1); }
    }

    // input: move the cursor to the next target and tap, every 4th stop is a long tap
    {
      const std::uint32_t stop  = t / 100U;
      const std::uint32_t phase = t % 100U;
      const vic::vertex_type from = targets[(stop + 3U) % 4U];
      const vic::vertex_type to   = targets[stop % 4U];
      if (phase < 40U) {
        cursor_pos = { static_cast<std::int16_t>(from.x + (to.x - from.x) * static_cast<std::int32_t>(phase) / 40),
                       static_cast<std::int16_t>(from.y + (to.y - from.y) * static_cast<std::int32_t>(phase) / 40) };
      }
      else {
        cursor_pos = to;
      }
      if (phase == 60U) {
        // the touch driver would call base::event() like this; the cursor is hidden while the widget redraws below it
        cursor.render(cursor_pos, 0xFFFFU);
        vic::widget::base::event(cursor_pos, vic::widget::event_down);
        vic::widget::base::event(cursor_pos, vic::widget::event_up);
        if (vic::widget::base::event(cursor_pos, (stop % 8U) == 5U ? vic::widget::event_long_tap : vic::widget::event_tap) == nullptr) {
          report.set_text("no widget");
        }
      }
      cursor.render(cursor_pos, 0U);
    }

    vic::io::delay(FRAME_MS);
  }
}


namespace {

// soft key icons of page 3, 12 x 10 XPM
const char* xpm_map[] = {
  "12 10 2 1", "  c None", ". c #40E0FF",
  "   ..       ", "  .  .      ", " .    .     ", ".      .    ", ".       .   ",
  " .       .  ", "  .       . ", "   .     .  ", "    .   .   ", "     ...    "
};
const char* xpm_eng[] = {
  "12 10 2 1", "  c None", ". c #F0D020",
  "    ....    ", "   ......   ", "  ..    ..  ", " ..      .. ", " .        . ",
  " .        . ", " ..      .. ", "  ..    ..  ", "   ......   ", "    ....    "
};

// a generic event report: label and widget name
struct report3_type {
  label_type* line;
  const char* name;
};
char report3_text[32];

void on_input3(vic::widget::base& w, vic::vertex_type v, vic::widget::event_type ev, void* arg)
{
  (void)w; (void)v;
  if ((ev != vic::widget::event_tap) && (ev != vic::widget::event_long_tap)) {
    return;
  }
  report3_type* r = static_cast<report3_type*>(arg);
  const char* what = (ev == vic::widget::event_tap) ? "tap " : "long ";
  std::size_t n = 0U;
  for (const char* p = what;    *p && (n < 30U); ++p) { report3_text[n++] = *p; }
  for (const char* p = r->name; *p && (n < 31U); ++p) { report3_text[n++] = *p; }
  report3_text[n] = 0;
  r->line->set_text(report3_text);
}

vic::widget::button* softkeys3[2] = { nullptr, nullptr };

void on_softkey3(vic::widget::base& w, vic::vertex_type v, vic::widget::event_type ev, void* arg)
{
  on_input3(w, v, ev, arg);
  if (ev == vic::widget::event_tap) {
    softkeys3[0]->set_active(softkeys3[0] == &w);
    softkeys3[1]->set_active(softkeys3[1] == &w);
  }
}

} // namespace


/**
 * Page 3: compass, soft keys and the input widgets
 * \param frames Frames to show the page
 */
void page3(std::uint32_t frames)
{
  const vic::color::value_type COL_CTRL = vic::color::gray04, COL_PRESSED = vic::color::gray08, COL_ACTIVE = vic::color::argb(0x20U, 0x50U, 0xA0U);
  const vic::color::value_type COL_MAGENTA = vic::color::argb(0xFFU, 0x40U, 0xFFU);

  // G R O U P   B O X E S
  group_type grp_compass(head(), group_cfg(  2,   8, 108,  92, "compass"));
  group_type grp_keys   (head(), group_cfg(112,   8, 208,  92, "soft keys"));
  group_type grp_check  (head(), group_cfg(212,   8, 318,  92, "checkbox/switch"));
  group_type grp_ctrl   (head(), group_cfg(  2, 100, 318, 196, "button/slider/spinbox"));

  // C O M P A S S
  const vic::widget::compass::config_type cp_cfg = { { 42, 50 }, 36U, &font_lcd, COL_BG, COL_FRAME, COL_TEXT, COL_TEXT, COL_MAGENTA };
  vic::widget::compass cp(head(), cp_cfg);
  cp.anti_aliasing_enable();
  label_type cp_val(head(), label_cfg(82, 44, 24U, 12U, font_lcd, label_type::align_right, COL_MAGENTA));

  // S O F T   K E Y S  -  two buttons with icon, the tapped one is active
  const vic::widget::button::config_type sk0_cfg = { { 118, 24, 158, 56 }, 3U, &font_lcd, "MAP", COL_TEXT, COL_CTRL, COL_PRESSED, COL_FRAME, xpm_map, COL_ACTIVE };
  const vic::widget::button::config_type sk1_cfg = { { 162, 24, 202, 56 }, 3U, &font_lcd, "ENG", COL_TEXT, COL_CTRL, COL_PRESSED, COL_FRAME, xpm_eng, COL_ACTIVE };
  vic::widget::button sk0(head(), sk0_cfg);
  vic::widget::button sk1(head(), sk1_cfg);
  softkeys3[0] = &sk0; softkeys3[1] = &sk1;
  label_type sk_txt(head(), label_cfg(112, 64, 96U, 12U, font_lcd, label_type::align_center, COL_NAME, vic::color::none));

  // C H E C K B O X   /   S W I T C H
  const vic::widget::checkbox::config_type cb0_cfg = { { 220, 22 }, 12U, &font_lcd, "Sound", COL_TEXT, COL_GREEN, COL_CTRL, COL_FRAME };
  const vic::widget::checkbox::config_type cb1_cfg = { { 220, 40 }, 12U, &font_lcd, "Light", COL_TEXT, COL_GREEN, COL_CTRL, COL_FRAME };
  vic::widget::checkbox cb0(head(), cb0_cfg);
  vic::widget::checkbox cb1(head(), cb1_cfg);
  const vic::widget::toggle::config_type sw0_cfg = { { 220, 60 }, 30U, 14U, COL_GREEN, COL_CTRL, COL_TEXT, COL_FRAME };
  const vic::widget::toggle::config_type sw1_cfg = { { 270, 60 }, 30U, 14U, COL_CYAN,  COL_CTRL, COL_TEXT, COL_FRAME };
  vic::widget::toggle sw0(head(), sw0_cfg);
  vic::widget::toggle sw1(head(), sw1_cfg);
  sw0.anti_aliasing_enable();
  sw1.anti_aliasing_enable();

  // B U T T O N   /   S L I D E R   /   S P I N B O X
  const vic::widget::button::config_type btn0_cfg = { { 12, 116, 72, 138 }, 4U, &font_lcd, "OK",     COL_TEXT, COL_CTRL, COL_PRESSED, COL_FRAME, nullptr, vic::color::none };
  const vic::widget::button::config_type btn1_cfg = { { 78, 116, 150, 138 }, 4U, &font_lcd, "CANCEL", COL_TEXT, COL_CTRL, COL_PRESSED, COL_FRAME, nullptr, vic::color::none };
  vic::widget::button btn0(head(), btn0_cfg);
  vic::widget::button btn1(head(), btn1_cfg);
  const vic::widget::slider::config_type slh_cfg = { { 10, 146 }, 140U, 16U, vic::widget::slider::horizontal, 0, 100, 4U, 6U, COL_CTRL, COL_CYAN, COL_TEXT, COL_BG };
  const vic::widget::slider::config_type slv_cfg = { { 292, 112 }, 16U, 76U, vic::widget::slider::vertical,   0, 100, 4U, 6U, COL_CTRL, COL_GREEN, COL_TEXT, COL_BG };
  vic::widget::slider slh(head(), slh_cfg);
  vic::widget::slider slv(head(), slv_cfg);
  slh.anti_aliasing_enable();
  slv.anti_aliasing_enable();
  label_type sl_val(head(), label_cfg(100, 166, 50U, 12U, font_lcd, label_type::align_right, COL_CYAN));
  const vic::widget::spinbox::config_type sb_cfg = { { 166, 116, 282, 136 }, 3U, &font_lcd, 0, 20000, 100, 0, COL_TEXT, COL_BG, COL_CTRL, COL_FRAME };
  vic::widget::spinbox sb(head(), sb_cfg);
  label_type sb_txt(head(), label_cfg(166, 140, 116U, 12U, font_lcd, label_type::align_center, COL_NAME, vic::color::none));
  label_type report(head(), label_cfg(166, 166, 120U, 12U, font_lcd, label_type::align_left, COL_CYAN));
  label_type in_txt(head(), label_cfg(10, 182, 300U, 12U, font_lcd, label_type::align_left, COL_NAME, vic::color::none));

  // handlers
  report3_type rep_cb0 = { &report, "Sound" }, rep_cb1 = { &report, "Light" }, rep_sw0 = { &report, "switch 1" }, rep_sw1 = { &report, "switch 2" };
  report3_type rep_b0 = { &report, "OK" }, rep_b1 = { &report, "CANCEL" }, rep_slh = { &report, "slider" }, rep_slv = { &report, "slider" };
  report3_type rep_sb = { &report, "spinbox" }, rep_sk0 = { &report, "MAP" }, rep_sk1 = { &report, "ENG" };
  cb0.set_event_handler(on_input3, &rep_cb0); cb1.set_event_handler(on_input3, &rep_cb1);
  sw0.set_event_handler(on_input3, &rep_sw0); sw1.set_event_handler(on_input3, &rep_sw1);
  btn0.set_event_handler(on_input3, &rep_b0); btn1.set_event_handler(on_input3, &rep_b1);
  slh.set_event_handler(on_input3, &rep_slh); slv.set_event_handler(on_input3, &rep_slv);
  sb.set_event_handler(on_input3, &rep_sb);
  sk0.set_event_handler(on_softkey3, &rep_sk0); sk1.set_event_handler(on_softkey3, &rep_sk1);

  // the touch cursor
  vic::sprite::canvas<64, 1> cursor(head(), 10);
  cursor.set_color(COL_TEXT);
  cursor.line({ -6, 0 }, { 6, 0 });
  cursor.line({ 0, -6 }, { 0, 6 });
  cursor.set_color(COL_RED);
  cursor.circle({ 0, 0 }, 3U);

  // I N I T
  grp_compass.init(); grp_keys.init(); grp_check.init(); grp_ctrl.init();
  cp.init(); cp_val.init();
  sk0.init(); sk1.init(); sk_txt.init();
  cb0.init(); cb1.init(); sw0.init(); sw1.init();
  btn0.init(); btn1.init(); slh.init(); slv.init(); sl_val.init(); sb.init(); sb_txt.init(); report.init(); in_txt.init();
  sk_txt.set_text("soft keys");
  sb_txt.set_text("altitude");
  in_txt.set_text("simulated touch via base::event()");
  sk0.set_active(true);
  cb0.set_checked(true);
  slh.set_value(60);
  slv.set_value(30);
  sb.set_value(3500);

  // T O U C H   S C R I P T  -  one step per 50 frames: 25 frames move, down at 32, up and tap at 40
  struct step_type { vic::vertex_type pos; vic::widget::event_type ev; };
  const step_type script[] = {
    { { 226,  28 }, vic::widget::event_tap },        // Sound off
    { { 226,  46 }, vic::widget::event_tap },        // Light on
    { { 235,  67 }, vic::widget::event_tap },        // switch 1 on
    { { 285,  67 }, vic::widget::event_tap },        // switch 2 on
    { { 182,  40 }, vic::widget::event_tap },        // ENG soft key
    { {  40, 154 }, vic::widget::event_tap },        // slider low
    { { 130, 154 }, vic::widget::event_tap },        // slider high
    { { 300, 125 }, vic::widget::event_tap },        // vertical slider high
    { { 273, 126 }, vic::widget::event_tap },        // spinbox + 100
    { { 273, 126 }, vic::widget::event_long_tap },   // spinbox + 1000
    { { 175, 126 }, vic::widget::event_tap },        // spinbox - 100
    { {  42, 127 }, vic::widget::event_tap },        // OK
    { { 138,  40 }, vic::widget::event_tap },        // MAP soft key
    { { 235,  67 }, vic::widget::event_tap },        // switch 1 off
    { { 300, 175 }, vic::widget::event_tap },        // vertical slider low
    { { 114, 127 }, vic::widget::event_long_tap },   // CANCEL, long
  };
  const std::uint32_t steps = sizeof(script) / sizeof(script[0]);

  vic::vertex_type cursor_pos = { 160, 100 };
  vic::vertex_type from       = cursor_pos;
  for (std::uint32_t t = 0U; t < frames; ++t) {
    const std::uint32_t step  = (t / 50U) % steps;
    const std::uint32_t phase = t % 50U;
    const vic::vertex_type to = script[step].pos;
    if (phase == 0U) {
      from = cursor_pos;
    }
    if (phase < 25U) {
      cursor_pos = { static_cast<std::int16_t>(from.x + (to.x - from.x) * static_cast<std::int32_t>(phase) / 25),
                     static_cast<std::int16_t>(from.y + (to.y - from.y) * static_cast<std::int32_t>(phase) / 25) };
    }
    else {
      cursor_pos = to;
    }
    const bool long_tap = script[step].ev == vic::widget::event_long_tap;
    if ((phase == 32U) || (phase == (long_tap ? 46U : 40U))) {
      cursor.render(cursor_pos, 0xFFFFU);
      if (phase == 32U) {
        vic::widget::base::event(cursor_pos, vic::widget::event_down);
      }
      else {
        vic::widget::base::event(cursor_pos, vic::widget::event_up);
        vic::widget::base::event(cursor_pos, script[step].ev);
      }
    }
    cursor.render(cursor_pos, 0U);

    // compass turns, readouts follow
    const std::int16_t hdg = static_cast<std::int16_t>((t / 2U) % 360U);
    cp.set_heading(hdg);
    cp_val.set_value(hdg);
    sl_val.set_value(slh.get_value(), 0U, " %");

    vic::io::delay(FRAME_MS);
  }
}


namespace {

// V U   M E T E R   C O L O R S
const vic::color::value_type vu_gradient[] = { COL_GREEN, COL_YELLOW, COL_RED };              // blended
const vic::color::value_type vu_zones[]    = { COL_GREEN, COL_YELLOW, COL_ORANGE, COL_RED };  // hard zones
const vic::color::value_type vu_single[]   = { COL_CYAN };
const vic::color::value_type vu_two[]      = { COL_BLUE, COL_CYAN };

typedef vic::widget::vumeter vu_type;
typedef vic::widget::battery battery_type;

vu_type::config_type vu_cfg(std::int16_t x, std::int16_t y, std::uint16_t w, std::uint16_t h, vu_type::orientation_type o,
                            std::uint8_t segments, std::uint8_t gap, const vic::color::value_type* colors, std::uint8_t color_count, bool gradient)
{
  const vu_type::config_type cfg = { { x, y }, w, h, o, segments, gap, 0, 100, colors, color_count, gradient, 48U, COL_BG };
  return cfg;
}

battery_type::config_type battery_cfg(std::int16_t x, std::int16_t y, std::uint16_t w, std::uint16_t h, battery_type::orientation_type o,
                                      std::uint8_t segments, vic::color::value_type color)
{
  const battery_type::config_type cfg = { { x, y }, w, h, o, segments, 20U, color, COL_RED, COL_TEXT, COL_TEXT, COL_BG };
  return cfg;
}


/**
 * Audio like level: random peaks below an envelope, fast attack and slow decay
 * \param level Actual level
 * \param envelope Maximum of the next peak
 * \param seed Random seed
 * \return New level
 */
std::int16_t vu_level(std::int16_t level, std::int16_t envelope, std::uint32_t& seed)
{
  seed = seed * 1103515245U + 12345U;
  const std::int16_t peak = static_cast<std::int16_t>(static_cast<std::int32_t>(envelope) * static_cast<std::int32_t>((seed >> 16U) % 100U) / 100);
  return peak > level ? peak : static_cast<std::int16_t>(level > 4 ? level - 4 : 0);
}

} // namespace


/**
 * Page 4: vumeter and battery
 * \param frames Frames to show the page
 */
void page4(std::uint32_t frames)
{
  // G R O U P   B O X E S
  group_type grp_vu (head(), group_cfg(2,   8, 318,  92, "vumeter"));
  group_type grp_bat(head(), group_cfg(2, 100, 318, 196, "battery"));

  // V U   M E T E R  -  a stereo pair with a gradient, one color, two colors right to left
  label_type vu_txt_l(head(), label_cfg(10, 18, 8U, 10U, font_lcd, label_type::align_left, COL_NAME));
  label_type vu_txt_r(head(), label_cfg(10, 32, 8U, 10U, font_lcd, label_type::align_left, COL_NAME));
  vu_type vu_l  (head(), vu_cfg(22, 18, 167U, 10U, vu_type::left_to_right, 24U, 1U, vu_gradient, 3U, true));
  vu_type vu_r  (head(), vu_cfg(22, 32, 167U, 10U, vu_type::left_to_right, 24U, 1U, vu_gradient, 3U, true));
  vu_type vu_one(head(), vu_cfg(22, 48, 166U,  8U, vu_type::left_to_right, 12U, 2U, vu_single,   1U, false));
  vu_type vu_rtl(head(), vu_cfg(22, 60, 167U,  8U, vu_type::right_to_left, 24U, 1U, vu_two,      2U, true));
  label_type vu_txt (head(), label_cfg(22, 74, 167U, 12U, font_lcd, label_type::align_center, COL_NAME));
  // an upright pair with four hard zones and a meter from top to bottom
  vu_type vu_vl (head(), vu_cfg(204, 18, 10U, 63U, vu_type::bottom_to_top, 16U, 1U, vu_zones,  4U, false));
  vu_type vu_vr (head(), vu_cfg(218, 18, 10U, 63U, vu_type::bottom_to_top, 16U, 1U, vu_zones,  4U, false));
  vu_type vu_ttb(head(), vu_cfg(236, 18, 10U, 63U, vu_type::top_to_bottom, 16U, 1U, vu_two,    2U, true));
  label_type vu_val (head(), label_cfg(252, 30, 60U, 18U, font_16,  label_type::align_center, COL_TEXT));
  label_type vu_txt2(head(), label_cfg(252, 54, 60U, 12U, font_lcd, label_type::align_center, COL_NAME));

  // B A T T E R Y  -  phone size, big with the low level color, charging, blocks and upright
  battery_type bat_phone(head(), battery_cfg( 10, 110, 24U, 11U, battery_type::left_to_right, 0U, COL_GREEN));
  battery_type bat_small(head(), battery_cfg( 98, 110, 24U, 11U, battery_type::left_to_right, 0U, COL_GREEN));
  battery_type bat_big  (head(), battery_cfg( 10, 128, 76U, 34U, battery_type::left_to_right, 0U, COL_GREEN));
  battery_type bat_chg  (head(), battery_cfg( 98, 128, 76U, 34U, battery_type::left_to_right, 0U, COL_GREEN));
  battery_type bat_seg  (head(), battery_cfg(188, 110, 56U, 22U, battery_type::left_to_right, 5U, COL_GREEN));
  battery_type bat_rtl  (head(), battery_cfg(188, 140, 56U, 22U, battery_type::right_to_left, 4U, COL_CYAN));
  battery_type bat_btt  (head(), battery_cfg(258, 110, 20U, 52U, battery_type::bottom_to_top, 0U, COL_GREEN));
  battery_type bat_ttb  (head(), battery_cfg(288, 110, 20U, 52U, battery_type::top_to_bottom, 5U, COL_ORANGE));
  label_type bat_val (head(), label_cfg( 38, 110, 44U, 12U, font_lcd, label_type::align_left, COL_TEXT));
  label_type bat_val2(head(), label_cfg(126, 110, 44U, 12U, font_lcd, label_type::align_left, COL_TEXT));
  label_type bat_txt1(head(), label_cfg( 10, 168, 76U, 12U, font_lcd, label_type::align_center, COL_NAME));
  label_type bat_txt2(head(), label_cfg( 98, 168, 76U, 12U, font_lcd, label_type::align_center, COL_NAME));
  label_type bat_txt3(head(), label_cfg(188, 168, 56U, 12U, font_lcd, label_type::align_center, COL_NAME));
  label_type bat_txt4(head(), label_cfg(252, 168, 62U, 12U, font_lcd, label_type::align_center, COL_NAME));

  // I N I T
  grp_vu.init(); grp_bat.init();
  vu_txt_l.init(); vu_txt_r.init(); vu_l.init(); vu_r.init(); vu_one.init(); vu_rtl.init(); vu_txt.init();
  vu_vl.init(); vu_vr.init(); vu_ttb.init(); vu_val.init(); vu_txt2.init();
  bat_phone.init(); bat_small.init(); bat_big.init(); bat_chg.init(); bat_seg.init(); bat_rtl.init(); bat_btt.init(); bat_ttb.init();
  bat_val.init(); bat_val2.init(); bat_txt1.init(); bat_txt2.init(); bat_txt3.init(); bat_txt4.init();
  vu_txt_l.set_text("L");
  vu_txt_r.set_text("R");
  vu_txt.set_text("gradient / 1 color / 2 colors");
  vu_txt2.set_text("4 zones");
  bat_txt1.set_text("low color");
  bat_txt2.set_text("charging");
  bat_txt3.set_text("blocks");
  bat_txt4.set_text("upright");
  bat_small.set_charging();
  bat_chg.set_charging();

  // A N I M A T I O N
  std::int16_t  lvl_l = 0, lvl_r = 0;
  std::uint32_t seed  = 1U;
  for (std::uint32_t t = 0U; t < frames; ++t) {
    // vumeter: the stereo pair and the upright pair show the same two channels
    lvl_l = vu_level(lvl_l, wave(t, 120U,  0, 40, 100), seed);
    lvl_r = vu_level(lvl_r, wave(t, 150U, 90, 30, 100), seed);
    vu_l.set_value(lvl_l);  vu_vl.set_value(lvl_l);
    vu_r.set_value(lvl_r);  vu_vr.set_value(lvl_r);
    vu_one.set_value(wave(t, 100U,   0, 0, 100));
    vu_rtl.set_value(wave(t, 140U, 180, 0, 100));
    vu_ttb.set_value(wave(t,  80U,  90, 0, 100));
    vu_val.set_value(lvl_l, 0U, " %");

    // battery: one half discharges from 100 to 0 over the page, the other half charges
    const std::uint8_t down = static_cast<std::uint8_t>(100U - t * 100U / (frames > 1U ? frames - 1U : 1U));
    const std::uint8_t up   = static_cast<std::uint8_t>(100U - down);
    bat_phone.set_level(down); bat_val.set_value(down, 0U, " %");
    bat_big.set_level(down);
    bat_seg.set_level(down);
    bat_btt.set_level(down);
    bat_small.set_level(up);   bat_val2.set_value(up, 0U, " %");
    bat_chg.set_level(up);
    bat_rtl.set_level(up);
    bat_ttb.set_level(up);

    vic::io::delay(FRAME_MS);
  }
}

///////////////////////////////////////////////////////////////////////////////
// P A G E   5  -  S V G
//

namespace {

typedef vic::widget::svg<256U> svg_small_type;  // 256 byte render an icon up to 128 pixel wide in bands
typedef vic::widget::svg<>     svg_type;        // 512 byte

const std::size_t SVG_ICONS = sizeof(svg_icons) / sizeof(svg_icons[0]);

// tint colors of the icon grid
const vic::color::value_type svg_tints[] = { COL_CYAN, COL_BLUE, COL_GREEN, COL_ORANGE, COL_TEXT, COL_YELLOW, COL_RED };

svg_small_type::config_type svg_small_cfg(std::int16_t x, std::int16_t y, std::uint16_t size, const svg_icon_type& icon, vic::color::value_type color)
{
  const svg_small_type::config_type cfg = { { x, y }, size, size, icon.doc, icon.len, color, COL_BG };
  return cfg;
}

} // namespace


/**
 * Page 5: svg
 * \param frames Frames to show the page
 */
void page5(std::uint32_t frames)
{
  // G R O U P   B O X E S
  group_type grp_icons(head(), group_cfg(  2,   8, 318, 100, "svg icons"));
  group_type grp_scale(head(), group_cfg(  2, 106, 206, 196, "scaling"));
  group_type grp_color(head(), group_cfg(210, 106, 318, 196, "color / document"));
  grp_icons.init(); grp_scale.init(); grp_color.init();

  // I C O N S  -  every icon is rendered once, the widget is not needed afterwards
  for (std::size_t i = 0U; i < SVG_ICONS; ++i) {
    const std::int16_t x = static_cast<std::int16_t>(12 + (i % 11U) * 27U);
    const std::int16_t y = static_cast<std::int16_t>(20 + (i / 11U) * 32U);
    svg_small_type icon(head(), svg_small_cfg(x, y, 24U, svg_icons[i], svg_tints[i % (sizeof(svg_tints) / sizeof(svg_tints[0]))]));
    icon.init();
  }
  label_type icons_txt(head(), label_cfg(10, 84, 300U, 12U, font_lcd, label_type::align_center, COL_NAME));
  icons_txt.init();
  icons_txt.set_text("Bootstrap Icons - micro profile, filled paths");

  // S C A L I N G  -  the gear from 12 to 48 pixel
  const std::uint16_t sizes[] = { 12U, 16U, 24U, 32U, 48U };
  std::int16_t x = 12;
  for (std::size_t i = 0U; i < sizeof(sizes) / sizeof(sizes[0]); ++i) {
    svg_small_type icon(head(), svg_small_cfg(x, static_cast<std::int16_t>(166 - sizes[i]), sizes[i], svg_icons[4], COL_TEXT));
    icon.init();
    x = static_cast<std::int16_t>(x + sizes[i] + 10);
  }
  label_type scale_txt(head(), label_cfg(10, 174, 190U, 12U, font_lcd, label_type::align_center, COL_NAME));
  scale_txt.init();
  scale_txt.set_text("12 16 24 32 48 pixel");

  // C O L O R   /   D O C U M E N T  -  tint and document change at runtime
  const svg_type::config_type big_cfg = { { 240, 118 }, 48U, 48U, svg_icons[0].doc, svg_icons[0].len, COL_CYAN, COL_BG };
  svg_type big(head(), big_cfg);
  label_type big_txt(head(), label_cfg(214, 174, 100U, 12U, font_lcd, label_type::align_center, COL_NAME));
  big.init();
  big_txt.init();
  big_txt.set_text(svg_icons[0].name);

  // A N I M A T I O N
  std::size_t doc = 0U;
  for (std::uint32_t t = 0U; t < frames; ++t) {
    if ((t % 25U) == 24U) {
      // next document every second
      doc = (doc + 1U) % SVG_ICONS;
      big.set_document(svg_icons[doc].doc, svg_icons[doc].len);
      big_txt.set_text(svg_icons[doc].name);
    }
    // tint: a slow walk around the color wheel
    big.set_color(vic::color::argb(static_cast<std::uint8_t>(wave(t, 120U,   0, 64, 255)),
                                   static_cast<std::uint8_t>(wave(t, 120U, 120, 64, 255)),
                                   static_cast<std::uint8_t>(wave(t, 120U, 240, 64, 255))));
    vic::io::delay(FRAME_MS);
  }
}


///////////////////////////////////////////////////////////////////////////////
// P A G E   6  -  W E A T H E R
//

namespace {

// weather of a day: icon index in weather_icons, temperatures, wind and rain
typedef struct tag_weather_day_type {
  std::uint8_t icon;
  std::int8_t  high;
  std::int8_t  low;
  std::uint8_t wind;    // km/h
  std::uint8_t rain;    // %
} weather_day_type;

const weather_day_type weather_days[] = {
  {  0U, 24, 13,  8U,  0U }, {  1U, 22, 12, 10U,  5U }, {  2U, 19, 11, 14U, 20U }, {  5U, 17, 10, 18U, 60U },
  {  6U, 14,  9, 22U, 90U }, {  9U, 16, 10, 35U, 80U }, {  8U, 18, 12, 28U, 40U }, {  3U, 20, 11, 12U, 10U },
  { 14U, 21, 13,  9U, 30U }, { 12U, 11,  6,  4U, 10U }, {  4U,  8,  3, 16U, 30U }, { 10U,  1, -4, 20U, 70U },
  { 11U, -3, -8, 12U, 20U }, {  7U, 12,  7, 25U, 85U }, { 13U, 15,  9, 60U, 50U }, {  0U, 23, 12,  6U,  0U }
};
const std::size_t WEATHER_DAYS = sizeof(weather_days) / sizeof(weather_days[0]);

const char* const day_names[] = { "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun" };

const std::size_t FORECAST = 7U;     // forecast days
const std::int16_t FORECAST_W = 44;  // width of a forecast column

label_type::config_type day_txt_cfg(std::size_t i)
{
  return label_cfg(static_cast<std::int16_t>(6 + static_cast<std::int16_t>(i) * FORECAST_W), 124, static_cast<std::uint16_t>(FORECAST_W), 10U, font_lcd, label_type::align_center, COL_NAME);
}

label_type::config_type day_temp_cfg(std::size_t i)
{
  return label_cfg(static_cast<std::int16_t>(6 + static_cast<std::int16_t>(i) * FORECAST_W), 176, static_cast<std::uint16_t>(FORECAST_W), 10U, font_lcd, label_type::align_center, COL_TEXT);
}

svg_small_type::config_type day_icon_cfg(std::size_t i)
{
  const svg_small_type::config_type cfg = { { static_cast<std::int16_t>(12 + static_cast<std::int16_t>(i) * FORECAST_W), 138 }, 32U, 32U, nullptr, 0U, vic::color::none, COL_BG };
  return cfg;
}

// "high/low" without stdio
void temp_range(char* str, std::int8_t high, std::int8_t low)
{
  const std::int8_t v[2] = { high, low };
  for (std::size_t i = 0U; i < 2U; ++i) {
    std::int16_t t = v[i];
    if (t < 0) {
      *str++ = '-';
      t = static_cast<std::int16_t>(-t);
    }
    if (t >= 10) {
      *str++ = static_cast<char>('0' + t / 10);
    }
    *str++ = static_cast<char>('0' + t % 10);
    if (i == 0U) {
      *str++ = '/';
    }
  }
  *str = '\0';
}

} // namespace


/**
 * Page 6: weather station with multicolor icons
 * \param frames Frames to show the page
 */
void page6(std::uint32_t frames)
{
  // G R O U P   B O X E S
  group_type grp_today(head(), group_cfg(2,   8, 318, 108, "weather - Twemoji, multicolor"));
  group_type grp_days (head(), group_cfg(2, 114, 318, 196, "forecast"));
  grp_today.init(); grp_days.init();

  // T O D A Y  -  the icons are rendered in their own colors: color::none
  const svg_type::config_type today_cfg = { { 14, 20 }, 80U, 80U, nullptr, 0U, vic::color::none, COL_BG };
  svg_type today(head(), today_cfg);
  label_type today_txt (head(), label_cfg(108, 22, 200U, 18U, font_16,  label_type::align_left, COL_TEXT));
  label_type today_temp(head(), label_cfg(136, 46,  80U, 18U, font_16,  label_type::align_left, COL_YELLOW));
  label_type today_wind(head(), label_cfg(108, 74, 200U, 10U, font_lcd, label_type::align_left, COL_NAME));
  label_type today_rain(head(), label_cfg(108, 86, 200U, 10U, font_lcd, label_type::align_left, COL_NAME));
  {
    const svg_small_type::config_type cfg = { { 108, 42 }, 24U, 24U, weather_thermometer, sizeof(weather_thermometer) - 1U, vic::color::none, COL_BG };
    svg_small_type thermo(head(), cfg);
    thermo.init();
  }
  today.init(); today_txt.init(); today_temp.init(); today_wind.init(); today_rain.init();

  // F O R E C A S T  -  seven columns of day, icon and temperatures
  label_type day_txt[FORECAST] = { { head(), day_txt_cfg(0U) }, { head(), day_txt_cfg(1U) }, { head(), day_txt_cfg(2U) }, { head(), day_txt_cfg(3U) },
                                   { head(), day_txt_cfg(4U) }, { head(), day_txt_cfg(5U) }, { head(), day_txt_cfg(6U) } };
  svg_small_type day_icon[FORECAST] = { { head(), day_icon_cfg(0U) }, { head(), day_icon_cfg(1U) }, { head(), day_icon_cfg(2U) }, { head(), day_icon_cfg(3U) },
                                        { head(), day_icon_cfg(4U) }, { head(), day_icon_cfg(5U) }, { head(), day_icon_cfg(6U) } };
  label_type day_temp[FORECAST] = { { head(), day_temp_cfg(0U) }, { head(), day_temp_cfg(1U) }, { head(), day_temp_cfg(2U) }, { head(), day_temp_cfg(3U) },
                                    { head(), day_temp_cfg(4U) }, { head(), day_temp_cfg(5U) }, { head(), day_temp_cfg(6U) } };
  for (std::size_t i = 0U; i < FORECAST; ++i) {
    day_txt[i].init(); day_icon[i].init(); day_temp[i].init();
  }

  // A N I M A T I O N  -  one day every two seconds
  for (std::uint32_t t = 0U; t < frames; ++t) {
    if ((t % 50U) == 0U) {
      const std::size_t d = t / 50U;
      const weather_day_type& w = weather_days[d % WEATHER_DAYS];
      today.set_document(weather_icons[w.icon].doc, weather_icons[w.icon].len);
      today_txt.set_text(weather_icons[w.icon].name);
      today_temp.set_value(w.high, 0U, "°C");
      today_wind.set_value(w.wind, 0U, " km/h wind");
      today_rain.set_value(w.rain, 0U, " % rain");
      for (std::size_t i = 0U; i < FORECAST; ++i) {
        const weather_day_type& f = weather_days[(d + 1U + i) % WEATHER_DAYS];
        char str[12];
        temp_range(str, f.high, f.low);
        day_txt[i].set_text(day_names[(d + 1U + i) % 7U]);
        day_icon[i].set_document(weather_icons[f.icon].doc, weather_icons[f.icon].len);
        day_temp[i].set_text(str);
      }
    }
    vic::io::delay(FRAME_MS);
  }
}


///////////////////////////////////////////////////////////////////////////////
// P A G E   7  -  Q R   C O D E
//

namespace {

typedef vic::widget::qrcode<> qr_type;    // up to version 10

// a code in a 99 x 99 box with a quiet zone of two modules
qr_type::config_type qr_cfg(std::int16_t x, std::int16_t y, qr_type::ecc_type ecc, vic::color::value_type fg, vic::color::value_type bg)
{
  const qr_type::config_type cfg = { { x, y, static_cast<std::int16_t>(x + 99), static_cast<std::int16_t>(y + 99) }, ecc, 2U, fg, bg };
  return cfg;
}

// "version 2, 25x25"
void qr_info(char* str, const qr_type& qr)
{
  const char* prefix = "version ";
  while (*prefix) {
    *str++ = *prefix++;
  }
  const unsigned n[3] = { qr.get_version(), qr.get_size(), qr.get_size() };
  for (std::size_t i = 0U; i < 3U; ++i) {
    if (n[i] >= 10U) {
      *str++ = static_cast<char>('0' + n[i] / 10U);
    }
    *str++ = static_cast<char>('0' + n[i] % 10U);
    if (i < 2U) {
      *str++ = i ? 'x' : ',';
      if (!i) {
        *str++ = ' ';
      }
    }
  }
  *str = '\0';
}

} // namespace


/**
 * Page 7: qrcode
 * \param frames Frames to show the page
 */
void page7(std::uint32_t frames)
{
  // G R O U P   B O X E S
  group_type grp_url (head(), group_cfg(  2, 8, 106, 196, "URL"));
  group_type grp_wifi(head(), group_cfg(108, 8, 212, 196, "WiFi login"));
  group_type grp_live(head(), group_cfg(214, 8, 318, 196, "live"));

  // C O D E S  -  a link, a WiFi login and a clock with tenths, the clock draws only the changed modules
  qr_type qr_url (head(), qr_cfg(  5, 20, qr_type::ecc_low,      vic::color::black, vic::color::white));
  qr_type qr_wifi(head(), qr_cfg(111, 20, qr_type::ecc_medium,   vic::color::argb(0x10U, 0x30U, 0x80U), vic::color::white));
  qr_type qr_live(head(), qr_cfg(217, 20, qr_type::ecc_quartile, vic::color::black, COL_YELLOW));
  label_type url_txt1 (head(), label_cfg(  6, 126, 96U, 12U, font_lcd, label_type::align_center, COL_NAME));
  label_type url_txt2 (head(), label_cfg(  6, 140, 96U, 12U, font_lcd, label_type::align_center, COL_TEXT));
  label_type url_txt3 (head(), label_cfg(  6, 160, 96U, 12U, font_lcd, label_type::align_center, COL_CYAN));
  label_type url_txt4 (head(), label_cfg(  6, 174, 96U, 12U, font_lcd, label_type::align_center, COL_CYAN));
  label_type wifi_txt1(head(), label_cfg(112, 126, 96U, 12U, font_lcd, label_type::align_center, COL_NAME));
  label_type wifi_txt2(head(), label_cfg(112, 140, 96U, 12U, font_lcd, label_type::align_center, COL_TEXT));
  label_type wifi_txt3(head(), label_cfg(112, 160, 96U, 12U, font_lcd, label_type::align_center, COL_CYAN));
  label_type wifi_txt4(head(), label_cfg(112, 174, 96U, 12U, font_lcd, label_type::align_center, COL_CYAN));
  label_type live_txt1(head(), label_cfg(218, 126, 96U, 12U, font_lcd, label_type::align_center, COL_NAME));
  label_type live_txt2(head(), label_cfg(218, 140, 96U, 12U, font_lcd, label_type::align_center, COL_TEXT));
  label_type live_time(head(), label_cfg(218, 160, 96U, 12U, font_lcd, label_type::align_center, COL_YELLOW));
  label_type live_mod (head(), label_cfg(218, 174, 96U, 12U, font_lcd, label_type::align_center, COL_TEXT));

  // I N I T
  grp_url.init(); grp_wifi.init(); grp_live.init();
  qr_url.init(); qr_wifi.init(); qr_live.init();
  url_txt1.init(); url_txt2.init(); url_txt3.init(); url_txt4.init();
  wifi_txt1.init(); wifi_txt2.init(); wifi_txt3.init(); wifi_txt4.init();
  live_txt1.init(); live_txt2.init(); live_time.init(); live_mod.init();
  char str[20];
  qr_url.set_text("https://github.com/mpaland/vic");
  qr_info(str, qr_url);
  url_txt1.set_text("byte, ECC L");
  url_txt2.set_text(str);
  url_txt3.set_text("github.com/");
  url_txt4.set_text("mpaland/vic");
  qr_wifi.set_text("WIFI:S:vic-demo;T:WPA;P:embedded;;");
  qr_info(str, qr_wifi);
  wifi_txt1.set_text("byte, ECC M");
  wifi_txt2.set_text(str);
  wifi_txt3.set_text("SSID vic-demo");
  wifi_txt4.set_text("WPA embedded");
  live_txt1.set_text("alnum, ECC Q");

  // A N I M A T I O N  -  the clock 12:00:00.0 runs with the frames, 25 frames per second
  bool modules[21][21] = { };
  for (std::uint32_t t = 0U; t < frames; ++t) {
    const std::uint32_t tenths = t * FRAME_MS / 100U;
    const std::uint32_t s = tenths / 10U;
    const char clock[] = { '1', '2', ':', static_cast<char>('0' + s / 600U % 6U), static_cast<char>('0' + s / 60U % 10U), ':',
                           static_cast<char>('0' + s / 10U % 6U), static_cast<char>('0' + s % 10U), '.', static_cast<char>('0' + tenths % 10U), '\0' };
    qr_live.set_text(clock);
    // count the modules which the delta drawing changed
    std::uint32_t changed = 0U;
    for (std::uint8_t y = 0U; y < 21U; ++y) {
      for (std::uint8_t x = 0U; x < 21U; ++x) {
        changed += modules[y][x] != qr_live.get_module(x, y) ? 1U : 0U;
        modules[y][x] = qr_live.get_module(x, y);
      }
    }
    if (t == 0U) {
      qr_info(str, qr_live);
      live_txt2.set_text(str);
    }
    else if (changed) {
      live_mod.set_value(static_cast<std::int32_t>(changed), 0U, " changed");
    }
    live_time.set_text(clock);
    vic::io::delay(FRAME_MS);
  }
}


///////////////////////////////////////////////////////////////////////////////
// P A G E   8  -  K E Y B O A R D
//

namespace {

typedef vic::widget::keyboard  kb_type;
typedef vic::widget::editfield ti_type;

vic::font::Montserrat_12_aa2 font_12;     // key captions

// a point of a key: half unit u of a row of row_units half units, row 'row' of 'rows', the widest row has 'units' half units
vic::vertex_type kb_key(const vic::rect_type& r, std::int32_t units, std::int32_t row_units, std::int32_t u, std::int32_t row, std::int32_t rows)
{
  return { static_cast<std::int16_t>(r.left + ((units - row_units) * r.width() + 2 * u * r.width()) / (2 * units)),
           static_cast<std::int16_t>(r.top + (2 * row + 1) * r.height() / (2 * rows)) };
}

} // namespace


/**
 * Page 8: keyboard and editfield, a QR code follows the text
 * \param frames Frames to show the page
 */
void page8(std::uint32_t frames)
{
  // G R O U P   B O X E S
  group_type grp_ti(head(), group_cfg(  2,   6, 226, 100, "editfield"));
  group_type grp_qr(head(), group_cfg(230,   6, 318, 100, "qrcode"));
  group_type grp_kb(head(), group_cfg(  2, 104, 318, 198, "keyboard - QWERTY"));

  // T E X T   F I E L D  -  typed on the keyboard, the QR code shows its text
  const ti_type::config_type ti_cfg = { { 10, 22, 218, 46 }, &font_16, 24U, 0U, COL_TEXT, vic::color::argb(0x10U, 0x10U, 0x18U), COL_CYAN, COL_FRAME };
  ti_type field(head(), ti_cfg);
  label_type ti_txt1(head(), label_cfg(10, 58, 208U, 12U, font_lcd, label_type::align_left, COL_NAME));
  label_type ti_txt2(head(), label_cfg(10, 74, 208U, 12U, font_lcd, label_type::align_left, COL_CYAN));
  const qr_type::config_type qr_text_cfg = { { 236, 18, 312, 94 }, qr_type::ecc_medium, 2U, vic::color::black, vic::color::white };
  qr_type qr_text(head(), qr_text_cfg);

  // K E Y B O A R D  -  QWERTY and the symbols, the switch key cycles through them
  const vic::rect_type kb_rect = { 8, 118, 312, 194 };
  const kb_type::layout_type* layouts[] = { &kb_type::layout_qwerty(), &kb_type::layout_symbols() };
  const kb_type::config_type kb_cfg = { kb_rect, 3U, 3U, &font_12, layouts, 2U, COL_TEXT, COL_TEXT, vic::color::gray04, vic::color::gray02,
                                        vic::color::argb(0x20U, 0x50U, 0xA0U), COL_BG, vic::color::none };
  kb_type kb(head(), kb_cfg);
  const vic::widget::editor::config_type ed_cfg = { &kb, &field };
  vic::widget::editor ed(head(), ed_cfg);     // types the keys into the field

  // the cursor: a crosshair canvas sprite
  vic::sprite::canvas<64, 1> cursor(head(), 10);
  cursor.set_color(COL_TEXT);
  cursor.line({ -6, 0 }, { 6, 0 });
  cursor.line({ 0, -6 }, { 0, 6 });
  cursor.set_color(COL_RED);
  cursor.circle({ 0, 0 }, 3U);

  // I N I T
  grp_ti.init(); grp_qr.init(); grp_kb.init();
  field.init(); ti_txt1.init(); ti_txt2.init(); qr_text.init(); kb.init();
  ti_txt1.set_text("typed on the on-screen keyboard,");
  ti_txt2.set_text("the QR code follows the text");
  qr_text.set_text(field.get_text());

  // T O U C H   S C R I P T  -  QWERTY: 10 units, rows of 10, 9, 9 and 10 units
  struct step_type { vic::vertex_type pos; vic::widget::event_type ev; };
  const vic::widget::event_type tap = vic::widget::event_tap;
  const step_type script[] = {
    { kb_key(kb_rect, 20, 20,  2, 2, 4), tap },    // shift
    { kb_key(kb_rect, 20, 18, 11, 1, 4), tap },    // H
    { kb_key(kb_rect, 20, 20, 15, 0, 4), tap },    // i
    { kb_key(kb_rect, 20, 20,  9, 3, 4), tap },    // space
    { kb_key(kb_rect, 20, 20, 10, 2, 4), tap },    // v
    { kb_key(kb_rect, 20, 20, 15, 0, 4), tap },    // i
    { kb_key(kb_rect, 20, 20,  8, 2, 4), tap },    // c
    { kb_key(kb_rect, 20, 20,  6, 2, 4), tap },    // x, a typo
    { kb_key(kb_rect, 20, 20, 18, 2, 4), tap },    // backspace
    { kb_key(kb_rect, 20, 20, 15, 3, 4), tap }     // .
  };
  const std::uint32_t steps = sizeof(script) / sizeof(script[0]);

  // one step per 24 frames: 12 frames move, down at frame 14, up and tap at frame 18
  vic::vertex_type cursor_pos = { 160, 70 };
  vic::vertex_type from       = cursor_pos;
  for (std::uint32_t t = 0U; t < frames; ++t) {
    const std::uint32_t step  = t / 24U;
    const std::uint32_t phase = t % 24U;
    if (step < steps) {
      const vic::vertex_type to = script[step].pos;
      if (phase == 0U) {
        from = cursor_pos;
      }
      if (phase < 12U) {
        cursor_pos = { static_cast<std::int16_t>(from.x + (to.x - from.x) * static_cast<std::int32_t>(phase) / 12),
                       static_cast<std::int16_t>(from.y + (to.y - from.y) * static_cast<std::int32_t>(phase) / 12) };
      }
      else {
        cursor_pos = to;
      }
      if ((phase == 14U) || (phase == 18U)) {
        cursor.render(cursor_pos, 0xFFFFU);    // hide the cursor while the key below redraws
        if (phase == 14U) {
          vic::widget::base::event(cursor_pos, vic::widget::event_down);
        }
        else {
          vic::widget::base::event(cursor_pos, vic::widget::event_up);
          vic::widget::base::event(cursor_pos, script[step].ev);
          qr_text.set_text(field.get_text());    // only the changed modules are drawn
        }
      }
      cursor.render(cursor_pos, 0U);
    }
    field.show_cursor((t / 12U) % 2U == 0U);    // blinking text cursor
    vic::io::delay(FRAME_MS);
  }
}


namespace {

typedef vic::widget::menu menu_type;
typedef vic::widget::list list_type;

// the menu tree of page 9, static const, the items point to these variables
std::int32_t  p9_bright = 60;
bool          p9_dark   = false;
std::int32_t  p9_theme  = 0;
bool          p9_sound  = true;
std::int32_t  p9_volume = 5;
std::int32_t  p9_units  = 0;

const char* const P9_UNITS[] = { "metric", "imperial" };
const menu_type::value_type P9_BRIGHT = { &p9_bright, 0, 100, 10, 0U, " %", nullptr };
const menu_type::value_type P9_VOLUME = { &p9_volume, 0, 10, 1, 0U, nullptr, nullptr };
const menu_type::value_type P9_UNIT   = { &p9_units, 0, 1, 1, 0U, nullptr, P9_UNITS };
const menu_type::radio_type P9_BLUE   = { &p9_theme, 0 };
const menu_type::radio_type P9_GREEN  = { &p9_theme, 1 };

const menu_type::item_type p9_display_items[] = {
  { "Brightness", menu_type::ITEM_VALUE,  1U, &P9_BRIGHT },
  { "Dark mode",  menu_type::ITEM_CHECK,  2U, &p9_dark },
  { "Blue",       menu_type::ITEM_RADIO,  3U, &P9_BLUE },
  { "Green",      menu_type::ITEM_RADIO,  4U, &P9_GREEN },
  { "OK",         menu_type::ITEM_OK,     5U, nullptr },
  { "Cancel",     menu_type::ITEM_CANCEL, 6U, nullptr }
};
const menu_type::node_type p9_display = { "Display", p9_display_items, 6U };

const menu_type::item_type p9_root_items[] = {
  { "Display", menu_type::ITEM_SUB,    0U,  &p9_display },
  { "Sound",   menu_type::ITEM_CHECK,  7U,  &p9_sound },
  { "Units",   menu_type::ITEM_VALUE,  8U,  &P9_UNIT },
  { "Volume",  menu_type::ITEM_VALUE,  9U,  &P9_VOLUME },
  { "About",   menu_type::ITEM_ACTION, 10U, nullptr }
};
const menu_type::node_type p9_root = { "Settings", p9_root_items, 5U };

// the sensors of the list
const std::uint16_t P9_SENSORS = 24U;
std::int16_t p9_temp[P9_SENSORS];     // 1/10 degree

void p9_sensor_row(std::uint16_t index, list_type::row_type& row, void* arg)
{
  (void)arg;
  static char text[12], value[12];
  text[0] = 'S'; text[1] = 'e'; text[2] = 'n'; text[3] = 's'; text[4] = 'o'; text[5] = 'r'; text[6] = ' ';
  text[7] = static_cast<char>('0' + (index + 1U) / 10U);
  text[8] = static_cast<char>('0' + (index + 1U) % 10U);
  text[9] = 0;
  const std::int16_t t = p9_temp[index];
  value[0] = static_cast<char>('0' + t / 100);
  value[1] = static_cast<char>('0' + (t / 10) % 10);
  value[2] = '.';
  value[3] = static_cast<char>('0' + t % 10);
  value[4] = ' '; value[5] = 'C'; value[6] = 0;
  row.text  = text;
  row.value = value;
  row.mark  = t >= 300 ? list_type::MARK_CHECK_ON : list_type::MARK_NONE;   // alarm
}

} // namespace


/**
 * Page 9: menu and list
 * \param frames Frames to show the page
 */
void page9(std::uint32_t frames)
{
  // G R O U P   B O X E S
  group_type grp_menu(head(), group_cfg(  2,   6, 158, 198, "menu"));
  group_type grp_list(head(), group_cfg(162,   6, 318, 198, "list"));

  // M E N U  -  title row and rows of 16 pixel: row i at y = 45 + 16 i
  p9_bright = 60; p9_dark = false; p9_theme = 0; p9_units = 0;
  const menu_type::config_type menu_cfg = { { { 8, 20, 152, 192 }, &font_12, 16U, 4U, COL_TEXT, vic::color::argb(0x10U, 0x10U, 0x18U),
                                              COL_TEXT, vic::color::argb(0x20U, 0x50U, 0xA0U), vic::color::none }, true };
  menu_type mnu(head(), menu_cfg);

  // L I S T  -  24 sensors, 10 visible rows
  for (std::uint16_t i = 0U; i < P9_SENSORS; ++i) {
    p9_temp[i] = static_cast<std::int16_t>(200 + (i * 37) % 90);
  }
  const list_type::config_type list_cfg = { { 168, 20, 312, 192 }, &font_12, 16U, 4U, COL_TEXT, vic::color::argb(0x10U, 0x10U, 0x18U),
                                            COL_BG, COL_CYAN, vic::color::none };
  list_type lst(head(), list_cfg);

  // the cursor: a crosshair canvas sprite
  vic::sprite::canvas<64, 1> cursor(head(), 10);
  cursor.set_color(COL_TEXT);
  cursor.line({ -6, 0 }, { 6, 0 });
  cursor.line({ 0, -6 }, { 0, 6 });
  cursor.set_color(COL_RED);
  cursor.circle({ 0, 0 }, 3U);

  // I N I T
  grp_menu.init(); grp_list.init();
  mnu.init();
  mnu.set_root(p9_root);
  lst.init();
  lst.set_source(P9_SENSORS, p9_sensor_row);

  // T O U C H   S C R I P T
  struct step_type { vic::vertex_type pos; vic::widget::event_type ev; };
  const vic::widget::event_type tap = vic::widget::event_tap;
  const step_type script[] = {
    { {  40,  45 }, tap },    // Display
    { {  40,  45 }, tap },    // Brightness: edit mode
    { { 130,  45 }, tap },    // right half: + 10 %
    { { 130,  45 }, tap },    // 80 %
    { {  40,  61 }, tap },    // another row: accept
    { {  40,  61 }, tap },    // Dark mode
    { {  40,  93 }, tap },    // Green
    { {  40, 109 }, tap },    // OK
    { {  40,  77 }, tap },    // Units: edit mode
    { { 130,  77 }, tap },    // imperial
    { {  40,  61 }, tap }     // another row: accept
  };
  const std::uint32_t steps = sizeof(script) / sizeof(script[0]);

  // one step per 20 frames: 10 frames move, down at frame 12, up and tap at frame 15
  vic::vertex_type cursor_pos = { 80, 150 };
  vic::vertex_type from       = cursor_pos;
  for (std::uint32_t t = 0U; t < frames; ++t) {
    const std::uint32_t step  = t / 20U;
    const std::uint32_t phase = t % 20U;
    if (step < steps) {
      const vic::vertex_type to = script[step].pos;
      if (phase == 0U) {
        from = cursor_pos;
      }
      if (phase < 10U) {
        cursor_pos = { static_cast<std::int16_t>(from.x + (to.x - from.x) * static_cast<std::int32_t>(phase) / 10),
                       static_cast<std::int16_t>(from.y + (to.y - from.y) * static_cast<std::int32_t>(phase) / 10) };
      }
      else {
        cursor_pos = to;
      }
      if ((phase == 12U) || (phase == 15U)) {
        cursor.render(cursor_pos, 0xFFFFU);    // hide the cursor while the row below redraws
        if (phase == 12U) {
          vic::widget::base::event(cursor_pos, vic::widget::event_down);
        }
        else {
          vic::widget::base::event(cursor_pos, vic::widget::event_up);
          vic::widget::base::event(cursor_pos, script[step].ev);
        }
      }
      cursor.render(cursor_pos, 0U);
    }
    // the sensors: a few values change every 10 frames, refresh() draws only the changed rows,
    // the selection walks through the list and scrolls it
    if (t % 10U == 0U) {
      for (std::uint16_t k = 0U; k < 3U; ++k) {
        const std::uint16_t i = static_cast<std::uint16_t>((t / 10U * 7U + k * 11U) % P9_SENSORS);
        p9_temp[i] = static_cast<std::int16_t>(200 + (p9_temp[i] - 200 + 3 + (t / 10U + k) % 5U) % 120);
      }
      lst.refresh();
    }
    if (t % 25U == 0U) {
      lst.set_selected(static_cast<std::uint16_t>((t / 25U * 3U) % P9_SENSORS));
    }
    vic::io::delay(FRAME_MS);
  }
}

namespace {

typedef vic::widget::roller roller_type;

const char* const P10_MONTHS[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

// roller of 5 slots of 24 pixel, the rect is 122 pixel high: the center slot at y = 25 + 2 * 24 = 73 .. 97
roller_type::config_type roller_cfg(std::int16_t left, std::int16_t right, bool wrap)
{
  const roller_type::config_type cfg = { { left, 24, right, 146 }, &font_16, 24U, 5U, wrap, true, COL_TEXT, vic::color::argb(0x10U, 0x10U, 0x18U),
                                         COL_TEXT, vic::color::argb(0x20U, 0x50U, 0xA0U), vic::color::none };
  return cfg;
}

// "dd.mm.yyyy" or "hh:mm"
void p10_two(char* buf, std::int32_t v)
{
  buf[0] = static_cast<char>('0' + v / 10);
  buf[1] = static_cast<char>('0' + v % 10);
}

} // namespace


/**
 * Page 10: rollers as date and time picker
 * \param frames Frames to show the page
 */
void page10(std::uint32_t frames)
{
  // G R O U P   B O X E S
  group_type grp_date(head(), group_cfg(  2,   6, 196, 198, "roller - date, touch"));
  group_type grp_time(head(), group_cfg(200,   6, 318, 198, "time, knob"));

  // R O L L E R S  -  day, month and year (no wrap at the ends), hour and minute with leading zeros
  roller_type day(head(),    roller_cfg( 10,  54, true));
  roller_type month(head(),  roller_cfg( 58, 118, true));
  roller_type year(head(),   roller_cfg(122, 188, false));
  roller_type hour(head(),   roller_cfg(210, 252, true));
  roller_type minute(head(), roller_cfg(266, 308, true));
  label_type  colon(head(),  label_cfg(252, 76, 14U, 18U, font_16, label_type::align_center, COL_TEXT));
  label_type  date_lbl(head(),   label_cfg( 10, 160, 178U, 18U, font_16, label_type::align_center, COL_CYAN));
  label_type  time_lbl(head(),   label_cfg(210, 160, 98U, 18U, font_16, label_type::align_center, COL_CYAN));

  // the cursor: a crosshair canvas sprite
  vic::sprite::canvas<64, 1> cursor(head(), 10);
  cursor.set_color(COL_TEXT);
  cursor.line({ -6, 0 }, { 6, 0 });
  cursor.line({ 0, -6 }, { 0, 6 });
  cursor.set_color(COL_RED);
  cursor.circle({ 0, 0 }, 3U);

  // I N I T
  grp_date.init(); grp_time.init();
  day.init(); month.init(); year.init(); hour.init(); minute.init();
  colon.init(); date_lbl.init(); time_lbl.init();
  day.set_range(1, 31, 1);
  day.set_value(10);
  month.set_options(P10_MONTHS, 12U);
  month.set_selected(9U);
  year.set_range(2000, 2099, 1);
  year.set_value(2025);
  hour.set_range(0, 23, 1, 0U, 2U);
  hour.set_value(12);
  minute.set_range(0, 59, 1, 0U, 2U);
  minute.set_value(1);
  colon.set_text(":");

  // T O U C H   S C R I P T  -  a drag from a to b (a tap for a == b), slot k is at y = 85 + 24 k
  struct step_type { vic::vertex_type a, b; };
  const step_type script[] = {
    { {  32, 133 }, {  32,  58 } },    // day: drag up three slots, 10 -> 13
    { {  88, 133 }, {  88, 133 } },    // month: tap on the slot below the next, Oct -> Dec
    { { 155,  37 }, { 155, 133 } },    // year: drag down four slots, 2025 -> 2021
    { { 155, 145 }, { 155,  25 } }     // year: drag up five slots, 2021 -> 2026
  };
  const std::uint32_t steps = sizeof(script) / sizeof(script[0]);

  // K N O B  -  after the touch: NEXT takes the focus, ENTER passes it on, one action per 10 frames
  const vic::widget::event_type knob[] = {
    vic::widget::event_next,                                                          // focus: day
    vic::widget::event_tap, vic::widget::event_tap, vic::widget::event_tap,           // month, year, hour
    vic::widget::event_next, vic::widget::event_next, vic::widget::event_next,        // 15 h
    vic::widget::event_tap,                                                           // minute
    vic::widget::event_prev, vic::widget::event_prev, vic::widget::event_prev,        // 01 -> 58, wrapped
    vic::widget::event_tap                                                            // accepted, back to the day
  };
  const std::uint32_t actions = sizeof(knob) / sizeof(knob[0]);

  // one touch step per 30 frames: 10 frames move to a, down, 14 frames drag to b with a down per frame, up (and tap)
  vic::vertex_type cursor_pos = { 100, 185 };
  vic::vertex_type from       = cursor_pos;
  for (std::uint32_t t = 0U; t < frames; ++t) {
    const std::uint32_t step  = t / 30U;
    const std::uint32_t phase = t % 30U;
    if (step < steps) {
      const step_type& s = script[step];
      if (phase == 0U) {
        from = cursor_pos;
      }
      bool ev = false;
      if (phase < 10U) {
        cursor_pos = { static_cast<std::int16_t>(from.x + (s.a.x - from.x) * static_cast<std::int32_t>(phase) / 10),
                       static_cast<std::int16_t>(from.y + (s.a.y - from.y) * static_cast<std::int32_t>(phase) / 10) };
      }
      else if (phase <= 24U) {
        cursor_pos = { static_cast<std::int16_t>(s.a.x + (s.b.x - s.a.x) * static_cast<std::int32_t>(phase - 10U) / 14),
                       static_cast<std::int16_t>(s.a.y + (s.b.y - s.a.y) * static_cast<std::int32_t>(phase - 10U) / 14) };
        ev = (phase == 10U) || (s.a.y != s.b.y);
      }
      else {
        ev = phase == 26U;
      }
      if (ev) {
        cursor.render(cursor_pos, 0xFFFFU);    // hide the cursor while the roller below redraws
        if (phase <= 24U) {
          vic::widget::base::event(cursor_pos, vic::widget::event_down);
        }
        else {
          vic::widget::base::event(cursor_pos, vic::widget::event_up);
          if ((s.a.x == s.b.x) && (s.a.y == s.b.y)) {
            vic::widget::base::event(cursor_pos, vic::widget::event_tap);
          }
        }
      }
      cursor.render(cursor_pos, 0U);
      if ((step + 1U == steps) && (phase == 29U)) {
        cursor.render(cursor_pos, 0xFFFFU);    // the knob takes over
      }
    }
    else if ((t - steps * 30U) % 10U == 0U) {
      const std::uint32_t action = (t - steps * 30U) / 10U;
      if (action < actions) {
        vic::widget::base::focus(knob[action]);
      }
    }

    // the readouts, redrawn only when the text changes
    char buf[12];
    p10_two(buf, day.get_value());
    buf[2] = '.';
    p10_two(buf + 3, month.get_selected() + 1);
    buf[5] = '.';
    p10_two(buf + 6, year.get_value() / 100);
    p10_two(buf + 8, year.get_value() % 100);
    buf[10] = 0;
    date_lbl.set_text(buf);
    p10_two(buf, hour.get_value());
    buf[2] = ':';
    p10_two(buf + 3, minute.get_value());
    buf[5] = 0;
    time_lbl.set_text(buf);
    vic::io::delay(FRAME_MS);
  }
}



// P A G E   1 1  -  charts
namespace {

typedef vic::widget::chart<> chart_type;    // the series and config types of all charts

const chart_type::series_type p11_sweep[] = {
  { chart_type::LINE | chart_type::AREA,  COL_CYAN,   1U },    // temperature
  { chart_type::LINE,                     COL_YELLOW, 2U }     // humidity
};
const chart_type::series_type p11_xy[] = {
  { 0U,                                   COL_BG,     0U },    // x values
  { chart_type::LINE,                     COL_GREEN,  1U }
};
const chart_type::series_type p11_week[] = {
  { chart_type::BAR,                      COL_BLUE,   0U },    // night
  { chart_type::BAR,                      COL_GREEN,  0U },    // day
  { chart_type::BAR,                      COL_ORANGE, 0U }     // peak
};
const chart_type::series_type p11_shift[] = {
  { chart_type::LINE | chart_type::POINT, COL_ORANGE, 2U }
};

const chart_type::threshold_type p11_alarm[] = { { 80, COL_RED } };
const chart_type::threshold_type p11_limit[] = { { 24, COL_RED } };
const char* const p11_days[] = { "Mo", "Tu", "We", "Th", "Fr", "Sa", "Su" };

// small pseudo random numbers 0 .. range-1
std::int16_t p11_rand(std::uint32_t& seed, std::uint32_t range)
{
  seed = seed * 1103515245U + 12345U;
  return static_cast<std::int16_t>(((seed >> 16) & 0x7FFFU) % range);
}

} // namespace


/**
 * Page 11: charts
 * \param frames Frames to show the page
 */
void page11(std::uint32_t frames)
{
  // G R O U P   B O X E S
  group_type grp_sweep(head(), group_cfg(  2,   6, 208, 112, "chart - sweep, area"));
  group_type grp_xy(head(),    group_cfg(212,   6, 318, 112, "xy plot"));
  group_type grp_week(head(),  group_cfg(  2, 116, 208, 198, "stacked bars"));
  group_type grp_shift(head(), group_cfg(212, 116, 318, 198, "shift"));

  // C H A R T S
  const chart_type::config_type cfg_sweep = { { 8, 20, 202, 106 }, chart_type::sweep, 0, 100, 0, 0, p11_sweep, 2U, false, 5U, 3U,
                                              p11_alarm, 1U, &font_lcd, 0U, nullptr, 0U, COL_RING, COL_TEXT, COL_BG, COL_FRAME };
  const chart_type::config_type cfg_xy    = { { 218, 20, 312, 106 }, chart_type::xy, -100, 100, -100, 100, p11_xy, 2U, false, 3U, 3U,
                                              nullptr, 0U, nullptr, 0U, nullptr, 0U, COL_RING, COL_TEXT, COL_BG, COL_FRAME };
  const chart_type::config_type cfg_week  = { { 8, 130, 202, 194 }, chart_type::sweep, 0, 30, 0, 0, p11_week, 3U, true, 0U, 1U,
                                              p11_limit, 1U, &font_lcd, 0U, p11_days, 7U, COL_RING, COL_TEXT, COL_BG, COL_FRAME };
  const chart_type::config_type cfg_shift = { { 218, 130, 312, 194 }, chart_type::shift, 0, 100, 0, 0, p11_shift, 1U, false, 3U, 3U,
                                              nullptr, 0U, nullptr, 0U, nullptr, 0U, COL_RING, COL_TEXT, COL_BG, COL_FRAME };
  vic::widget::chart<120U, 2U> sweep(head(), cfg_sweep);     // 480 byte values
  vic::widget::chart<64U, 2U>  xy(head(), cfg_xy);
  vic::widget::chart<7U, 3U>   week(head(), cfg_week);
  vic::widget::chart<16U, 1U>  shift(head(), cfg_shift);
  sweep.anti_aliasing_enable();
  xy.anti_aliasing_enable();
  shift.anti_aliasing_enable();

  // I N I T
  grp_sweep.init(); grp_xy.init(); grp_week.init(); grp_shift.init();
  sweep.init(); xy.init(); week.init(); shift.init();
  static const std::int16_t night[7] = { 6, 7, 5, 8, 6, 4, 5 };
  static const std::int16_t day[7]   = { 9, 11, 10, 12, 8, 6, 7 };
  static const std::int16_t peak[7]  = { 4, 6, 3, 7, 5, 2, 3 };
  week.set_values(0U, night, 7U);
  week.set_values(1U, day, 7U);
  week.set_values(2U, peak, 7U);

  std::uint32_t seed = 7U;
  for (std::uint32_t t = 0U; t < frames; ++t) {
    // sweep: two sensors, one sample per frame
    const std::int16_t sample[2] = { static_cast<std::int16_t>(wave(t, 160U, 0, 25, 75) + p11_rand(seed, 7U) - 3),
                                     wave(t, 70U, 90, 55, 92) };
    sweep.push(sample, 2U);

    // xy: a Lissajous figure, the oldest points drop
    const std::int16_t a = static_cast<std::int16_t>((t * 4U) % 360U);
    const std::int16_t point[2] = { static_cast<std::int16_t>(vic::util::sin(static_cast<std::int16_t>((3 * a) % 360)) * 90 / 16384),
                                    static_cast<std::int16_t>(vic::util::sin(static_cast<std::int16_t>((2 * a + 30) % 360)) * 90 / 16384) };
    xy.push(point, 2U);

    // stacked bars: one value of one day changes every 10 frames, only its bar part is drawn
    if (t % 10U == 0U) {
      const std::uint8_t series = static_cast<std::uint8_t>(p11_rand(seed, 3U));
      week.set_value(series, static_cast<std::uint16_t>(p11_rand(seed, 7U)), static_cast<std::int16_t>(2 + p11_rand(seed, 10U)));
    }

    // shift: a new value every 6 frames, the line scrolls left
    if (t % 6U == 0U) {
      shift.push(static_cast<std::int16_t>(wave(t, 300U, 0, 20, 80) + p11_rand(seed, 21U) - 10));
    }
    vic::io::delay(FRAME_MS);
  }
}


///////////////////////////////////////////////////////////////////////////////
// P A G E   1 2  -  message box

namespace {

// a message of the page 12 script and the button the touch cursor taps, NONE: the page closes the box
struct p12_message_type {
  const char*   caption;
  const char*   text;
  std::uint8_t  icon;
  const char*   buttons;
  std::uint8_t  default_button;
  std::uint8_t  tap;
};

const std::uint8_t P12_NONE = vic::widget::msgbox::RESULT_NONE;

const p12_message_type p12_messages[] = {
  { "Job started", "Job 42 is printing, 3 copies.",                            vic::widget::msgbox::ICON_INFO,     "OK",              0U, 0U },
  { "Battery low", "The battery is at 15 %. Connect the charger, the device shuts down at 5 %.",
                                                                                vic::widget::msgbox::ICON_WARNING,  "OK\nLater",       0U, 1U },
  { "Delete",      "Delete the log file of job 41?",                           vic::widget::msgbox::ICON_QUESTION, "Yes\nNo\nCancel", 1U, 0U },
  { "Paper jam",   "Tray 2: open the cover and remove the paper.",             vic::widget::msgbox::ICON_ERROR,    "Retry\nCancel",   0U, 0U },
  { nullptr,       "Cleaning the print head, please wait ...",                 vic::widget::msgbox::ICON_NONE,     nullptr,           0U, P12_NONE }
};

// the widgets below the box: the box keeps no background, its close callback redraws the screen
struct p12_screen_type {
  vic::widget::base* const* widgets;
  std::size_t               count;
  label_type*               result;
  const char*               buttons;    // the buttons of the box shown last
  char                      text[24];   // result text
};

void p12_on_close(vic::widget::msgbox& box, std::uint8_t result, void* arg)
{
  (void)box;
  p12_screen_type* s = static_cast<p12_screen_type*>(arg);
  vic::dc d(head());
  d.cls(COL_BG);
  for (std::size_t i = 0U; i < s->count; ++i) {
    s->widgets[i]->init();
  }
  // the result is the index of the button, its caption is shown
  std::size_t n = 0U;
  if (result == vic::widget::msgbox::RESULT_NONE) {
    for (const char* p = "close()"; *p != 0; ++p) { s->text[n++] = *p; }
  }
  else {
    const char* p = s->buttons;
    for (std::uint8_t i = result; (i > 0U) && (*p != 0); ++p) {
      i = static_cast<std::uint8_t>(i - (*p == '\n' ? 1U : 0U));
    }
    for (; (*p != 0) && (*p != '\n') && (n + 1U < sizeof(s->text)); ++p) { s->text[n++] = *p; }
  }
  s->text[n] = 0;
  s->result->set_text(s->text);
}

} // namespace


/**
 * Page 12: message boxes over a machine panel, operated by the touch cursor
 * \param frames Frames to show the page
 */
void page12(std::uint32_t frames)
{
  // P A N E L  -  job progress, battery, status LEDs and the result of the last box
  group_type grp(head(), group_cfg(2, 6, 318, 198, "msgbox - modal, centered, sized by its content"));
  label_type    job_txt(head(), label_cfg(12, 22, 140U, 12U, font_lcd, label_type::align_left, COL_NAME));
  progress_type job(head(), progress_cfg(12, 36, 140U, 10U, progress_type::left_to_right, COL_GREEN, COL_TEXT));
  battery_type  bat(head(), battery_cfg(256, 22, 50U, 22U, battery_type::left_to_right, 0U, COL_GREEN));
  label_type    bat_txt(head(), label_cfg(196, 28, 56U, 12U, font_lcd, label_type::align_right, COL_TEXT));
  vic::widget::led::config_type led_cfg = { { 20, 180 }, 5U, vic::widget::led::shape_round, COL_GREEN, vic::color::gray03, vic::color::gray08 };
  vic::widget::led led_run(head(), led_cfg);
  led_cfg.center.x = 74;  led_cfg.color_on = COL_YELLOW; vic::widget::led led_paper(head(), led_cfg);
  led_cfg.center.x = 128; led_cfg.color_on = COL_CYAN;   vic::widget::led led_net(head(), led_cfg);
  label_type led_txt(head(), label_cfg(30, 174, 140U, 12U, font_lcd, label_type::align_left, COL_NAME, vic::color::none));
  label_type res_txt(head(), label_cfg(196, 160, 112U, 12U, font_lcd, label_type::align_right, COL_NAME));
  label_type res_val(head(), label_cfg(196, 174, 112U, 18U, font_16, label_type::align_right, COL_YELLOW));
  vic::widget::base* const widgets[] = { &grp, &job_txt, &job, &bat, &bat_txt, &led_run, &led_paper, &led_net, &led_txt, &res_txt, &res_val };
  p12_screen_type screen = { widgets, sizeof(widgets) / sizeof(widgets[0]), &res_val, nullptr, { 0 } };

  // M E S S A G E   B O X  -  created after the panel, so it receives the touch events while it is open
  const vic::widget::msgbox::config_type box_cfg = { 260U, 4U, 6U, &font_12, &font_16,
                                                     COL_TEXT, vic::color::gray02, COL_FRAME, COL_TEXT, vic::color::darkblue,
                                                     vic::color::gray04, vic::color::gray08, vic::color::none };
  vic::widget::msgbox box(head(), box_cfg);
  box.anti_aliasing_enable();
  box.set_on_close(p12_on_close, &screen);

  // the touch cursor
  vic::sprite::canvas<64, 1> cursor(head(), 10);
  cursor.set_color(COL_TEXT);
  cursor.line({ -6, 0 }, { 6, 0 });
  cursor.line({ 0, -6 }, { 0, 6 });
  cursor.set_color(COL_RED);
  cursor.circle({ 0, 0 }, 3U);

  // I N I T
  grp.init(); job_txt.init(); job.init(); bat.init(); bat_txt.init();
  led_run.init(); led_paper.init(); led_net.init(); led_txt.init(); res_txt.init(); res_val.init();
  job_txt.set_text("job 42, 3 copies");
  led_txt.set_text("run      paper    net");
  res_txt.set_text("last result");
  led_run.set_state(true);
  led_net.set_state(true);

  // S C R I P T  -  one message per 50 frames: the panel runs for 10 frames, the box opens, the cursor moves
  // to its button in 20 frames, down at 34, tap at 40, the box without buttons is closed by the page
  const std::uint32_t count = sizeof(p12_messages) / sizeof(p12_messages[0]);
  vic::vertex_type cursor_pos = { 160, 120 };
  vic::vertex_type from       = cursor_pos;
  vic::vertex_type to         = cursor_pos;
  std::int16_t     level      = 40;
  std::int16_t     printed    = 0;
  for (std::uint32_t t = 0U; t < frames; ++t) {
    const p12_message_type& m = p12_messages[(t / 50U) % count];
    const std::uint32_t phase = t % 50U;

    if (phase == 10U) {
      // a new message, the touch cursor heads for its button (or taps beside the box without buttons)
      cursor.hide();
      screen.buttons = m.buttons;
      box.show(m.caption, m.text, m.icon, m.buttons, m.default_button);
      const vic::rect_type r = (m.tap != P12_NONE) ? box.get_button_rect(m.tap) : vic::rect_type{ 20, 170, 21, 171 };
      from = cursor_pos;
      to   = { static_cast<std::int16_t>((r.left + r.right) / 2), static_cast<std::int16_t>((r.top + r.bottom) / 2) };
    }
    if ((phase > 10U) && (phase <= 30U)) {
      cursor_pos = { static_cast<std::int16_t>(from.x + (to.x - from.x) * static_cast<std::int32_t>(phase - 10U) / 20),
                     static_cast<std::int16_t>(from.y + (to.y - from.y) * static_cast<std::int32_t>(phase - 10U) / 20) };
    }
    if ((phase == 34U) || (phase == 40U)) {
      // the touch driver: the open box takes every event, a tap beside it reaches no LED
      cursor.hide();
      if (phase == 34U) {
        vic::widget::base::event(cursor_pos, vic::widget::event_down);
      }
      else {
        vic::widget::base::event(cursor_pos, vic::widget::event_up);
        vic::widget::base::event(cursor_pos, vic::widget::event_tap);
        box.close();                                        // the box without buttons, a closed box isn't closed again
      }
    }

    // the panel is updated while no box covers it, every 5th frame
    if (!box.is_open() && (t % 5U == 0U)) {
      cursor.hide();
      printed = static_cast<std::int16_t>((printed + 3) % 103);
      job.set_pos(printed > 100 ? 100 : printed);
      level = static_cast<std::int16_t>(level > 5 ? level - 1 : 40);
      bat.set_level(static_cast<std::uint8_t>(level));
      bat_txt.set_value(level, 0U, " %");
      led_paper.set_state(((t / 5U) % 2U) == 0U);
    }
    cursor.render(cursor_pos, 0U);
    vic::io::delay(FRAME_MS);
  }
}


namespace {

// a LED matrix out of nine 8 x 8 modules as head of its own, every pixel is a LED of 3 x 3 pixels on the screen
class led_matrix : public vic::head::dummy<72U, 8U>
{
  vic::dc&          dc_;
  vic::vertex_type  origin_;

  virtual void pixel_set(vic::vertex_type v, vic::color::value_type color)
  {
    const std::int16_t x = static_cast<std::int16_t>(origin_.x + v.x * 4);
    const std::int16_t y = static_cast<std::int16_t>(origin_.y + v.y * 4);
    dc_.set_color(color);
    dc_.box({ x, y, static_cast<std::int16_t>(x + 3), static_cast<std::int16_t>(y + 3) });
  }

public:
  led_matrix(vic::dc& _dc, vic::vertex_type origin)
    : dc_(_dc)
    , origin_(origin)
  { }
};

typedef vic::widget::marquee marquee_type;

} // namespace


/**
 * Page 13: marquees
 * \param frames Frames to show the page
 */
void page13(std::uint32_t frames)
{
  // G R O U P   B O X E S
  group_type grp_matrix(head(), group_cfg(  2,   8, 318,  64, "marquee on a LED matrix"));
  group_type grp_loop  (head(), group_cfg(  2,  72, 318, 108, "loop with a gap"));
  group_type grp_once  (head(), group_cfg(  2, 116, 158, 158, "once"));
  group_type grp_right (head(), group_cfg(162, 116, 318, 158, "to the right"));
  group_type grp_speed (head(), group_cfg(  2, 166, 158, 196, "speed"));
  group_type grp_pos   (head(), group_cfg(162, 166, 318, 196, "back and forth"));

  // M A R Q U E E  -  the matrix, its LEDs which are off are the background color
  vic::dc _dc(head());
  led_matrix matrix(_dc, { 16, 23 });
  const marquee_type::config_type mq_matrix_cfg = { { 0, 0 }, 72U, 8U, &font_6x8, 1, true, 0U, COL_RED, vic::color::argb(0x30U, 0x10U, 0x10U) };
  marquee_type mq_matrix(matrix, mq_matrix_cfg);
  // the next copy follows after 40 pixels
  const marquee_type::config_type mq_loop_cfg = { { 10, 81 }, 300U, 20U, &font_16, 1, true, 40U, COL_TEXT, vic::color::darkblue };
  marquee_type mq_loop(head(), mq_loop_cfg);
  // one pass, then the next message
  const marquee_type::config_type mq_once_cfg = { { 10, 124 }, 140U, 16U, &font_16, 2, false, 0U, COL_YELLOW, COL_BG };
  marquee_type mq_once(head(), mq_once_cfg);
  label_type once_txt(head(), label_cfg(8, 143, 144U, 12U, font_lcd, label_type::align_center, COL_NAME));
  const marquee_type::config_type mq_right_cfg = { { 170, 124 }, 140U, 16U, &font_16, -1, true, 0U, COL_GREEN, COL_BG };
  marquee_type mq_right(head(), mq_right_cfg);
  label_type right_txt(head(), label_cfg(168, 143, 144U, 12U, font_lcd, label_type::align_center, COL_NAME));
  // the speed changes with set_step()
  const marquee_type::config_type mq_speed_cfg = { { 10, 176 }, 98U, 14U, &font_lcd, 1, true, 12U, COL_CYAN, COL_BG };
  marquee_type mq_speed(head(), mq_speed_cfg);
  label_type speed_txt(head(), label_cfg(112, 177, 42U, 12U, font_lcd, label_type::align_right, COL_NAME));
  // moved by the application with set_pos()
  const marquee_type::config_type mq_pos_cfg = { { 170, 176 }, 140U, 14U, &font_lcd, 0, false, 0U, COL_ORANGE, COL_BG };
  marquee_type mq_pos(head(), mq_pos_cfg);

  // I N I T
  grp_matrix.init(); grp_loop.init(); grp_once.init(); grp_right.init(); grp_speed.init(); grp_pos.init();
  mq_matrix.init(); mq_loop.init(); mq_once.init(); mq_right.init(); mq_speed.init(); mq_pos.init();
  once_txt.init(); right_txt.init(); speed_txt.init();

  static const char* const messages[] = { "Door open", "Welcome!", "Mind the gap" };
  std::size_t message = 0U;
  mq_matrix.set_text("NEXT STOP: \aFFC020CENTRAL STATION");
  mq_loop.set_text("Line 4 is \aFFFF00delayed\aFFFFFF by 5 min");
  mq_loop.set_pos(0);
  mq_once.set_text(messages[0]);
  once_txt.set_text("message 1");
  mq_right.set_text("Backwards");
  right_txt.set_text("step = -1");
  mq_speed.set_text("set_step() sets the speed");
  mq_speed.set_pos(0);
  mq_pos.set_text("A title which is too long for its cell");
  mq_pos.set_pos(0);

  // A N I M A T I O N
  const std::int32_t range = mq_pos.get_width() - 140;    // way of the title which goes back and forth
  for (std::uint32_t t = 0U; t < frames; ++t) {
    _dc.present_lock();
    mq_matrix.step();
    _dc.present_lock(false);
    mq_loop.step();
    if (mq_once.step()) {
      // the text has left: the next message
      message = (message + 1U) % 3U;
      mq_once.set_text(messages[message]);
      once_txt.set_text(message == 0U ? "message 1" : (message == 1U ? "message 2" : "message 3"));
    }
    mq_right.step();

    // 1, 2, 3 pixels per step, then a pause
    if ((t % 60U) == 0U) {
      const std::int16_t step = static_cast<std::int16_t>((t / 60U + 1U) % 4U);
      mq_speed.set_step(step);
      speed_txt.set_value(step, 0U, " px");
    }
    mq_speed.step();

    // a rest of 20 frames, then one pixel per frame to the end of the title, the same way back
    const std::int32_t way   = 20 + range;
    const std::int32_t phase = static_cast<std::int32_t>(t) % (2 * way);
    const std::int32_t p     = phase < way ? phase - 20 : range - (phase - way - 20);
    mq_pos.set_pos(static_cast<std::int16_t>(p < 0 ? 0 : (p > range ? range : p)));

    vic::io::delay(FRAME_MS);
  }
}


void demo()
{
  head().init();
  build_images();

  vic::dc _dc(head());
  for (;;) {
    _dc.cls(COL_BG);
    page1(250U);     // 10 s
    _dc.cls(COL_BG);
    page2(250U);
    _dc.cls(COL_BG);
    page3(250U);
    _dc.cls(COL_BG);
    page4(250U);
    _dc.cls(COL_BG);
    page5(250U);
    _dc.cls(COL_BG);
    page6(250U);
    _dc.cls(COL_BG);
    page7(250U);
    _dc.cls(COL_BG);
    page8(250U);
    _dc.cls(COL_BG);
    page9(250U);
    _dc.cls(COL_BG);
    page10(250U);
    _dc.cls(COL_BG);
    page11(250U);
    _dc.cls(COL_BG);
    page12(250U);
    _dc.cls(COL_BG);
    page13(250U);
  }
}
