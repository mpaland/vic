///////////////////////////////////////////////////////////////////////////////
// \brief Tests for the widgets: progress bar and image
///////////////////////////////////////////////////////////////////////////////

#include "vic_test.h"
#include "helpers.h"

// the decoders of the image files are switched off by default, the tests take all of them
#include "vic_cfg.h"
#undef VICPIC_DISABLE_SUPPORT_JPEG
#undef VICPIC_DISABLE_SUPPORT_PNG
#undef VICPIC_DISABLE_SUPPORT_BMP
#undef VICPIC_DISABLE_SUPPORT_ICO
#undef VICPIC_DISABLE_SUPPORT_GIF

#include "widget/progress.h"
#include "widget/image.h"
#include "widget/label.h"
#include "widget/groupbox.h"
#include "widget/bargauge.h"
#include "widget/gauge.h"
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
#include "widget/signal.h"
#include "widget/svg.h"
#include "widget/editfield.h"
#include "widget/keyboard.h"
#include "widget/editor.h"
#include "widget/list.h"
#include "widget/menu.h"
#include "widget/roller.h"
#include "widget/chart.h"
#include "widget/qrcode.h"
#include "widget/msgbox.h"
#include "widget/textinput.h"
#include "font/LCD_6x8.h"
#include "font/Montserrat_12_aa2.h"
#include "font/Orbitron_24_aa4.h"
#include <string.h>
#include "head/memory.h"
#include "head/framebuffer.h"

using namespace vic;

namespace {

typedef head::memory<24, 10> head_type;

// B = bar, G = background, R = border
const vic_test::palette PAL_BAR = { { { 'B', color::red }, { 'G', color::darkgray }, { 'R', color::white } }, 3U, color::none };

widget::progress::config_type make_config(widget::progress::orientation_type o, bool border)
{
  const widget::progress::config_type cfg = { { 2, 1 }, 20U, 5U, o, 0, 100, color::red, color::darkgray, border ? color::white : color::none };
  return cfg;
}

// counts the pixels which are drawn as a picture and those which are not
class picture_spy : public head::memory<32, 32>
{
public:
  bool     mode;
  unsigned picture;
  unsigned normal;

  picture_spy()
    : mode(false), picture(0U), normal(0U)
  { }

  // true if all pixels since the last call are of this kind and the mode is off again
  bool only(bool as_picture)
  {
    const bool result = !mode && (as_picture ? (picture > 0U && normal == 0U) : (normal > 0U && picture == 0U));
    picture = normal = 0U;
    return result;
  }

protected:
  virtual void picture_mode(bool enable) { mode = enable; }

  virtual void pixel_set(vertex_type vertex, color::value_type color)
  {
    ++(mode ? picture : normal);
    head::memory<32, 32>::pixel_set(vertex, color);
  }
};

} // namespace


TEST_CASE(widget_progress_left_to_right)
{
  head_type h;
  widget::progress p(h, make_config(widget::progress::left_to_right, false));
  p.init();
  CHECK_EQ(p.get_pos(), 0);
  // empty bar: everything background, all 5 rows and 20 columns
  CHECK_RASTER(h, PAL_BAR,
    "........................",
    "..GGGGGGGGGGGGGGGGGGGG..",
    "..GGGGGGGGGGGGGGGGGGGG..",
    "..GGGGGGGGGGGGGGGGGGGG..",
    "..GGGGGGGGGGGGGGGGGGGG..",
    "..GGGGGGGGGGGGGGGGGGGG..",
    "........................",
    "........................",
    "........................",
    "........................");
  CHECK_EQ(h.present_count(), 1U);

  p.set_pos(50);
  CHECK_EQ(p.get_pos(), 50);
  CHECK_RASTER(h, PAL_BAR,
    "........................",
    "..BBBBBBBBBBGGGGGGGGGG..",
    "..BBBBBBBBBBGGGGGGGGGG..",
    "..BBBBBBBBBBGGGGGGGGGG..",
    "..BBBBBBBBBBGGGGGGGGGG..",
    "..BBBBBBBBBBGGGGGGGGGG..",
    "........................",
    "........................",
    "........................",
    "........................");
  CHECK_EQ(h.present_count(), 2U);

  // full and empty
  p.set_pos(100);
  CHECK_EQ(vic_test::count_pixels(h, color::red), 100U);
  CHECK_EQ(vic_test::count_pixels(h, color::darkgray), 0U);
  p.set_pos(0);
  CHECK_EQ(vic_test::count_pixels(h, color::red), 0U);
  CHECK_EQ(vic_test::count_pixels(h, color::darkgray), 100U);

  // out of range positions are clamped
  p.set_pos(150);
  CHECK_EQ(p.get_pos(), 100);
  CHECK_EQ(vic_test::count_pixels(h, color::red), 100U);
  p.set_pos(-5);
  CHECK_EQ(p.get_pos(), 0);

  // no present without change
  h.reset_counters();
  p.set_pos(0);
  CHECK_EQ(h.present_count(), 1U);
  CHECK_EQ(h.pixel_set_count(), 0U);
}


TEST_CASE(widget_progress_delta_equals_redraw)
{
  // the delta drawing of set_pos must produce the same pixels as a full redraw
  for (int o = 0; o < 4; ++o) {
    for (int border = 0; border < 2; ++border) {
      head_type a, b;
      widget::progress pa(a, make_config(static_cast<widget::progress::orientation_type>(o), border != 0));
      widget::progress pb(b, make_config(static_cast<widget::progress::orientation_type>(o), border != 0));
      pa.init();
      pb.init();
      pa.set_pos(80);
      pa.set_pos(30);
      pa.set_pos(55);
      pb.set_pos(55);
      pb.redraw();
      CHECK_SAME_BUFFER(a, b);
      // step_it clamps at the range
      pa.set_step(30);
      pa.step_it();
      CHECK_EQ(pa.get_pos(), 85);
      pa.step_it();
      CHECK_EQ(pa.get_pos(), 100);
      pa.set_step(-200);
      pa.step_it();
      CHECK_EQ(pa.get_pos(), 0);
      pb.set_pos(0);
      CHECK_SAME_BUFFER(a, b);
    }
  }
}


TEST_CASE(widget_progress_orientations_and_border)
{
  head_type h;
  widget::progress p(h, make_config(widget::progress::right_to_left, true));
  p.init();
  p.set_pos(50);
  // border is one pixel, the inner bar is 18 x 3, half of it (9) is filled from the right
  CHECK_RASTER(h, PAL_BAR,
    "........................",
    "..RRRRRRRRRRRRRRRRRRRR..",
    "..RGGGGGGGGGBBBBBBBBBR..",
    "..RGGGGGGGGGBBBBBBBBBR..",
    "..RGGGGGGGGGBBBBBBBBBR..",
    "..RRRRRRRRRRRRRRRRRRRR..",
    "........................",
    "........................",
    "........................",
    "........................");

  head_type v;
  widget::progress::config_type cfg = { { 1, 1 }, 4U, 8U, widget::progress::bottom_to_top, 0, 100, color::red, color::darkgray, color::none };
  widget::progress pv(v, cfg);
  pv.init();
  pv.set_pos(25);
  CHECK_RASTER_PART(v, PAL_BAR, (vertex_type{ 1, 1 }),
    "GGGG",
    "GGGG",
    "GGGG",
    "GGGG",
    "GGGG",
    "GGGG",
    "BBBB",
    "BBBB");
  cfg.orientation = widget::progress::top_to_bottom;
  head_type t;
  widget::progress pt(t, cfg);
  pt.init();
  pt.set_pos(75);
  CHECK_RASTER_PART(t, PAL_BAR, (vertex_type{ 1, 1 }),
    "BBBB",
    "BBBB",
    "BBBB",
    "BBBB",
    "BBBB",
    "BBBB",
    "GGGG",
    "GGGG");
  CHECK_EQ(vic_test::count_pixels_not(t, color::none), 32U);
}


TEST_CASE(widget_progress_edge_cases)
{
  // zero range must not divide by zero
  head_type h;
  widget::progress::config_type cfg = { { 0, 0 }, 10U, 2U, widget::progress::left_to_right, 5, 5, color::red, color::darkgray, color::none };
  widget::progress p(h, cfg);
  p.init();
  p.set_pos(5);
  p.step_it();
  CHECK_EQ(vic_test::count_pixels(h, color::darkgray), 20U);
  // set_range repairs it
  p.set_range(0, 10);
  p.set_pos(5);
  CHECK_EQ(vic_test::count_pixels(h, color::red), 10U);
  // an invalid range is ignored
  p.set_range(10, 0);
  CHECK_EQ(p.get_pos(), 5);
  // no background color: the background is left untouched
  head_type n;
  widget::progress::config_type cfg2 = { { 0, 0 }, 10U, 2U, widget::progress::left_to_right, 0, 10, color::red, color::none, color::none };
  widget::progress pn(n, cfg2);
  pn.init();
  pn.set_pos(5);
  CHECK_EQ(vic_test::count_pixels(n, color::red), 10U);
  CHECK_EQ(vic_test::count_pixels(n, color::none), 24U * 10U - 10U);
  pn.set_pos(2);
  CHECK_EQ(vic_test::count_pixels(n, color::red), 10U);   // nothing is erased without a background color
  // a tiny bar with border
  head_type s;
  widget::progress::config_type cfg3 = { { 0, 0 }, 2U, 2U, widget::progress::left_to_right, 0, 10, color::red, color::darkgray, color::white };
  widget::progress ps(s, cfg3);
  ps.init();
  ps.set_pos(10);
  CHECK_EQ(vic_test::count_pixels(s, color::white), 4U);
  // set_color redraws
  p.set_color(color::green);
  CHECK_EQ(vic_test::count_pixels(h, color::green), 10U);
}


TEST_CASE(widget_find)
{
  head_type h;
  widget::progress p(h, make_config(widget::progress::left_to_right, false));
  p.init();
  // inside is exclusive at right/bottom
  CHECK_EQ(static_cast<const void*>(p.find({ 2, 1 })), static_cast<const void*>(&p));
  CHECK_EQ(static_cast<const void*>(p.find({ 21, 5 })), static_cast<const void*>(&p));
  CHECK_EQ(static_cast<const void*>(p.find({ 22, 5 })), static_cast<const void*>(nullptr));
  CHECK_EQ(static_cast<const void*>(p.find({ 2, 6 })), static_cast<const void*>(nullptr));
  CHECK_EQ(static_cast<const void*>(p.find({ 1, 1 })), static_cast<const void*>(nullptr));
}


///////////////////////////////////////////////////////////////////////////////
// I M A G E

TEST_CASE(widget_image_raw)
{
  head_type h;
  dc d(h);
  widget::image img(h);
  img.init();
  img.set_color(color::white);

  // L1: 10 x 2 pixel, rows are byte aligned, LSB first
  static const std::uint8_t l1[] = { 0x05U, 0x02U, 0xF0U, 0x01U };
  img.render_raw({ 1, 1 }, 10U, 2U, color::format_L1, l1);
  CHECK_RASTER_PART(h, vic_test::PAL_X, (vertex_type{ 1, 1 }),
    "X.X......X",
    "....XXXXX.");
  CHECK_EQ(h.present_count(), 1U);
  CHECK_EQ(vic_test::count_pixels(h, color::white), 8U);
  CHECK_EQ(static_cast<const void*>(img.find({ 10, 2 })), static_cast<const void*>(&img));
  CHECK_EQ(static_cast<const void*>(img.find({ 11, 2 })), static_cast<const void*>(nullptr));

  // RGB332
  d.cls();
  static const std::uint8_t rgb332[] = { 0xE0U, 0x03U };
  img.render_raw({ 0, 0 }, 2U, 1U, color::format_RGB332, rgb332);
  CHECK_EQ(h.pixel({ 0, 0 }), 0xFFE00000UL);
  CHECK_EQ(h.pixel({ 1, 0 }), 0xFF0000C0UL);

  // RGB565 and RGB555, little endian
  static const std::uint8_t rgb565[] = { 0x00U, 0xF8U, 0xE0U, 0x07U };
  img.render_raw({ 0, 1 }, 2U, 1U, color::format_RGB565, rgb565);
  CHECK_EQ(h.pixel({ 0, 1 }), 0xFFF80000UL);
  CHECK_EQ(h.pixel({ 1, 1 }), 0xFF00FC00UL);
  static const std::uint8_t rgb555[] = { 0x00U, 0x7CU, 0x1FU, 0x00U };
  img.render_raw({ 0, 2 }, 2U, 1U, color::format_RGB555, rgb555);
  CHECK_EQ(h.pixel({ 0, 2 }), 0xFFF80000UL);
  CHECK_EQ(h.pixel({ 1, 2 }), 0xFF0000F8UL);

  // RGB888 (B G R), exactly 6 bytes for two pixels
  static const std::uint8_t rgb888[6] = { 0x00U, 0x00U, 0xFFU, 0x12U, 0x34U, 0x56U };
  img.render_raw({ 0, 3 }, 2U, 1U, color::format_RGB888, rgb888);
  CHECK_EQ(h.pixel({ 0, 3 }), color::red);
  CHECK_EQ(h.pixel({ 1, 3 }), 0xFF563412UL);

  // ARGB8888 (B G R A): the half transparent pixel is blended with the background
  d.cls(color::blue);
  static const std::uint8_t argb[8] = { 0x00U, 0x00U, 0xFFU, 0xFFU, 0x00U, 0x00U, 0xFFU, 0x80U };
  img.render_raw({ 0, 4 }, 2U, 1U, color::format_ARGB8888, argb);
  CHECK_EQ(h.pixel({ 0, 4 }), color::red);
  const color::value_type m = h.pixel({ 1, 4 });
  CHECK(color::is_opaque(m));
  CHECK(color::get_red(m) >= 127U && color::get_red(m) <= 128U);
  CHECK(color::get_blue(m) >= 127U && color::get_blue(m) <= 128U);

  // unsupported format renders nothing
  d.cls();
  img.render_raw({ 0, 0 }, 2U, 1U, color::format_L4, rgb332);
  CHECK_EQ(vic_test::count_pixels_not(h, color::none), 0U);
}


TEST_CASE(widget_image_xpm)
{
  head_type h;
  widget::image img(h);
  // 4 x 2 image, 3 colors, one char per pixel, lower and upper case hex, transparent "None"
  static const char* xpm[] = {
    "4 2 3 1",
    "a c #ff0000",
    "b\tc\t#00FF00",
    "  c None",
    "aabb",
    "b  a"
  };
  img.render_xpm({ 2, 1 }, xpm);
  CHECK_RASTER_AT(h, vic_test::PAL_RG, (vertex_type{ 2, 1 }),
    "RRGG",
    "G..R");
  CHECK_EQ(h.present_count(), 1U);
  CHECK_EQ(static_cast<const void*>(img.find({ 5, 2 })), static_cast<const void*>(&img));
  CHECK_EQ(static_cast<const void*>(img.find({ 6, 2 })), static_cast<const void*>(nullptr));

  // two chars per pixel
  static const char* xpm2[] = {
    "2 1 2 2",
    "a. c #0000FF",
    ".. c None",
    "a..."
  };
  head_type h2;
  widget::image img2(h2);
  img2.render_xpm({ 0, 0 }, xpm2);
  CHECK_EQ(h2.pixel({ 0, 0 }), color::blue);
  CHECK_EQ(h2.pixel({ 1, 0 }), color::none);

  // five chars per pixel
  static const char* xpm3[] = {
    "2 1 2 5",
    "aaaaa c #FFFFFF",
    "bbbbb c #000000",
    "aaaaabbbbb"
  };
  head_type h3;
  widget::image img3(h3);
  img3.render_xpm({ 0, 0 }, xpm3);
  CHECK_EQ(h3.pixel({ 0, 0 }), color::white);
  CHECK_EQ(h3.pixel({ 1, 0 }), color::black);
  CHECK_EQ(h3.present_count(), 1U);

  // the widgets take the same decoder: an image of the first one after the one of another widget
  img.render_xpm({ 2, 4 }, xpm);
  CHECK_RASTER_PART(h, vic_test::PAL_RG, (vertex_type{ 2, 4 }),
    "RRGG",
    "G..R");
  CHECK_EQ(h3.present_count(), 1U);
  CHECK_EQ(static_cast<const void*>(img.find({ 5, 5 })), static_cast<const void*>(&img));
  CHECK_EQ(static_cast<const void*>(img.find({ 5, 2 })), static_cast<const void*>(nullptr));

  // all colors which the table of the decoder takes, and one more: this image is not rendered
  static const char* xpm16[] = {
    "16 1 16 1",
    "a c #FF0000", "b c #00FF00", "c c #0000FF", "d c #FFFFFF", "e c #FF0000", "f c #00FF00", "g c #0000FF", "h c #FFFFFF",
    "i c #FF0000", "j c #00FF00", "k c #0000FF", "l c #FFFFFF", "m c #FF0000", "n c #00FF00", "o c #0000FF", "p c #FFFFFF",
    "abcdefghijklmnop"
  };
  static const char* xpm17[] = {
    "17 1 17 1",
    "a c #FF0000", "b c #00FF00", "c c #0000FF", "d c #FFFFFF", "e c #FF0000", "f c #00FF00", "g c #0000FF", "h c #FFFFFF",
    "i c #FF0000", "j c #00FF00", "k c #0000FF", "l c #FFFFFF", "m c #FF0000", "n c #00FF00", "o c #0000FF", "p c #FFFFFF",
    "q c #FF0000",
    "abcdefghijklmnopq"
  };
  head_type h4;
  widget::image img4(h4);
  img4.render_xpm({ 0, 0 }, xpm16);
  CHECK_RASTER_AT(h4, vic_test::PAL_RG, (vertex_type{ 0, 0 }),
    "RGBWRGBWRGBWRGBW");
  img4.render_xpm({ 0, 1 }, xpm17);
  CHECK_EQ(vic_test::count_pixels_not(h4, color::none), 16U);
  // the decoder renders the next image
  img4.render_xpm({ 0, 2 }, xpm16);
  CHECK_RASTER_PART(h4, vic_test::PAL_RG, (vertex_type{ 0, 2 }),
    "RGBWRGBWRGBWRGBW");
}


// raw pixels with colors and image files are pictures, L1 and XPM arrays are icons which are drawn like text
TEST_CASE(widget_image_picture_mode)
{
  picture_spy   h;
  std::uint8_t  ram[1024];
  vicpic::any   decoder(ram, sizeof(ram));
  widget::image img(h, decoder);
  static const std::uint8_t pixels[8] = { 0x55U, 0xFFU, 0x33U, 0xFFU, 0x00U, 0xFFU, 0x0FU, 0xFFU };
  img.render_raw({ 0, 0 }, 2U, 1U, color::format_RGB332, pixels);
  CHECK(h.only(true));
  img.render_raw({ 0, 0 }, 2U, 1U, color::format_RGB565, pixels);
  CHECK(h.only(true));
  img.render_raw({ 0, 0 }, 2U, 1U, color::format_RGB888, pixels);
  CHECK(h.only(true));
  img.render_raw({ 0, 0 }, 2U, 1U, color::format_ARGB8888, pixels);
  CHECK(h.only(true));
  img.render_raw({ 0, 0 }, 8U, 1U, color::format_L1, pixels);
  CHECK(h.only(false));
  static const char* icon[] = { "2 1 1 1", "a c #FFFFFF", "aa" };
  img.render_xpm({ 0, 0 }, icon);
  CHECK(h.only(false));

  // an image file which comes in packets: what is drawn in between is no picture
  static const char file[] = "/* XPM */\nstatic char* icon[] = {\n\"2 2 1 1\",\n\"a c red\",\n\"aa\",\n\"aa\"\n};\n";
  dc d(h);
  unsigned pictures = 0U;
  img.render_stream({ 0, 0, 2, 2 }, vicpic::original);
  for (std::size_t i = 0U; i < sizeof(file) - 1U; ++i) {
    (void)img.write(reinterpret_cast<const std::uint8_t*>(&file[i]), 1U);
    pictures += h.picture;
    CHECK_EQ(h.normal, 0U);
    d.pixel_set({ 5, 5 }, color::white);
    CHECK_EQ(h.normal, 1U);
    h.picture = h.normal = 0U;
  }
  CHECK_EQ(pictures, 4U);
  CHECK(!h.mode);
}


TEST_CASE(widget_image_file)
{
  // BMP file, 4 x 2 pixel, 24 bit: "RGBW" over "WBGR"
  static const std::uint8_t BMP[] = {
    0x42U, 0x4DU, 0x4EU, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x36U, 0x00U, 0x00U, 0x00U, 0x28U, 0x00U, 0x00U, 0x00U, 0x04U, 0x00U,
    0x00U, 0x00U, 0x02U, 0x00U, 0x00U, 0x00U, 0x01U, 0x00U, 0x18U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x18U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0x00U, 0x00U,
    0x00U, 0xFFU, 0x00U, 0x00U, 0x00U, 0xFFU, 0x00U, 0x00U, 0xFFU, 0x00U, 0xFFU, 0x00U, 0xFFU, 0x00U, 0x00U, 0xFFU, 0xFFU, 0xFFU
  };
  // PNG file, 2 x 1 pixel, RGBA: red, half transparent red
  static const std::uint8_t PNG[] = {
    0x89U, 0x50U, 0x4EU, 0x47U, 0x0DU, 0x0AU, 0x1AU, 0x0AU, 0x00U, 0x00U, 0x00U, 0x0DU, 0x49U, 0x48U, 0x44U, 0x52U, 0x00U, 0x00U, 0x00U, 0x02U,
    0x00U, 0x00U, 0x00U, 0x01U, 0x08U, 0x06U, 0x00U, 0x00U, 0x00U, 0xF4U, 0x22U, 0x7FU, 0x8AU, 0x00U, 0x00U, 0x00U, 0x0FU, 0x49U, 0x44U, 0x41U,
    0x54U, 0x78U, 0xDAU, 0x63U, 0xF8U, 0xCFU, 0xC0U, 0xF0U, 0x1FU, 0x88U, 0x1BU, 0x00U, 0x11U, 0x78U, 0x03U, 0x7EU, 0xF5U, 0x70U, 0x95U, 0x30U,
    0x00U, 0x00U, 0x00U, 0x00U, 0x49U, 0x45U, 0x4EU, 0x44U, 0xAEU, 0x42U, 0x60U, 0x82U
  };
  // JPEG file, 8 x 8 pixel, gray 200
  static const std::uint8_t JPEG[] = {
    0xFFU, 0xD8U, 0xFFU, 0xE0U, 0x00U, 0x10U, 0x4AU, 0x46U, 0x49U, 0x46U, 0x00U, 0x01U, 0x01U, 0x00U, 0x00U, 0x01U, 0x00U, 0x01U, 0x00U, 0x00U,
    0xFFU, 0xDBU, 0x00U, 0x43U, 0x00U, 0x08U, 0x06U, 0x06U, 0x07U, 0x06U, 0x05U, 0x08U, 0x07U, 0x07U, 0x07U, 0x09U, 0x09U, 0x08U, 0x0AU, 0x0CU,
    0x14U, 0x0DU, 0x0CU, 0x0BU, 0x0BU, 0x0CU, 0x19U, 0x12U, 0x13U, 0x0FU, 0x14U, 0x1DU, 0x1AU, 0x1FU, 0x1EU, 0x1DU, 0x1AU, 0x1CU, 0x1CU, 0x20U,
    0x24U, 0x2EU, 0x27U, 0x20U, 0x22U, 0x2CU, 0x23U, 0x1CU, 0x1CU, 0x28U, 0x37U, 0x29U, 0x2CU, 0x30U, 0x31U, 0x34U, 0x34U, 0x34U, 0x1FU, 0x27U,
    0x39U, 0x3DU, 0x38U, 0x32U, 0x3CU, 0x2EU, 0x33U, 0x34U, 0x32U, 0xFFU, 0xC0U, 0x00U, 0x0BU, 0x08U, 0x00U, 0x08U, 0x00U, 0x08U, 0x01U, 0x01U,
    0x11U, 0x00U, 0xFFU, 0xC4U, 0x00U, 0x14U, 0x00U, 0x01U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
    0x00U, 0x00U, 0x00U, 0x07U, 0xFFU, 0xC4U, 0x00U, 0x14U, 0x10U, 0x01U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0xFFU, 0xDAU, 0x00U, 0x08U, 0x01U, 0x01U, 0x00U, 0x00U, 0x3FU, 0x00U, 0x48U, 0x7FU, 0xFFU, 0xD9U
  };
  // XPM file, 2 x 2 pixel, the text of the C source with a color name
  static const char XPM[] = "/* XPM */\nstatic char* icon[] = {\n\"2 2 2 1\",\n\"a c red\",\n\". c None\",\n\"a.\",\n\".a\"\n};\n";
  // GIF file, 2 x 2 pixel: red and a transparent color
  static const std::uint8_t GIF[] = {
    0x47U, 0x49U, 0x46U, 0x38U, 0x39U, 0x61U, 0x02U, 0x00U, 0x02U, 0x00U, 0x80U, 0x00U, 0x00U, 0xFFU, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x21U,
    0xF9U, 0x04U, 0x01U, 0x00U, 0x00U, 0x01U, 0x00U, 0x2CU, 0x00U, 0x00U, 0x00U, 0x00U, 0x02U, 0x00U, 0x02U, 0x00U, 0x00U, 0x02U, 0x03U, 0x44U,
    0x02U, 0x05U, 0x00U, 0x3BU
  };

  head_type h;
  dc d(h);
  std::uint8_t  ram[vicpic::jpeg::RAM_SIZE];
  vicpic::any   decoder(ram, sizeof(ram));
  widget::image img(h, decoder);
  CHECK_EQ(static_cast<const void*>(img.decoder()), static_cast<const void*>(&decoder));

  // complete file in its original size: centered in the box and presented once
  CHECK(img.render_image({ 2, 1, 8, 5 }, BMP, sizeof(BMP), vicpic::original) == vicpic::complete);
  CHECK_RASTER_AT(h, vic_test::PAL_RG, (vertex_type{ 3, 2 }),
    "RGBW",
    "WBGR");
  CHECK_EQ(h.present_count(), 1U);
  // the hit area is the box
  CHECK_EQ(static_cast<const void*>(img.find({ 2, 1 })), static_cast<const void*>(&img));
  CHECK_EQ(static_cast<const void*>(img.find({ 7, 4 })), static_cast<const void*>(&img));
  CHECK_EQ(static_cast<const void*>(img.find({ 8, 4 })), static_cast<const void*>(nullptr));
  CHECK_EQ(static_cast<const void*>(img.find({ 1, 1 })), static_cast<const void*>(nullptr));

  // fitted into the box: twice the size, centered
  d.cls();
  CHECK(img.render_image({ 0, 0, 8, 10 }, BMP, sizeof(BMP)) == vicpic::complete);
  CHECK_RASTER_AT(h, vic_test::PAL_RG, (vertex_type{ 0, 3 }),
    "RRGGBBWW",
    "RRGGBBWW",
    "WWBBGGRR",
    "WWBBGGRR");

  // stretched to the box: every pixel takes 6 x 5 pixel
  d.cls();
  std::size_t presented = h.present_count();
  CHECK(img.render_image({ 0, 0, 24, 10 }, BMP, sizeof(BMP), vicpic::stretch) == vicpic::complete);
  CHECK_EQ(h.present_count(), presented + 1U);
  CHECK_EQ(vic_test::count_pixels(h, color::red),   60U);
  CHECK_EQ(vic_test::count_pixels(h, color::white), 60U);
  CHECK_EQ(h.pixel({ 5, 4 }),  color::red);
  CHECK_EQ(h.pixel({ 6, 4 }),  color::green);
  CHECK_EQ(h.pixel({ 23, 4 }), color::white);
  CHECK_EQ(h.pixel({ 0, 5 }),  color::white);
  CHECK_EQ(h.pixel({ 23, 9 }), color::red);

  // PNG with an alpha channel: the half transparent pixel is blended with the background
  d.cls(color::blue);
  CHECK(img.render_image({ 0, 0, 2, 1 }, PNG, sizeof(PNG)) == vicpic::complete);
  CHECK_EQ(h.pixel({ 0, 0 }), color::red);
  const color::value_type m = h.pixel({ 1, 0 });
  CHECK(color::is_opaque(m));
  CHECK(color::get_red(m)  >= 127U && color::get_red(m)  <= 129U);
  CHECK(color::get_blue(m) >= 126U && color::get_blue(m) <= 128U);

  // XPM file
  d.cls();
  CHECK(img.render_image({ 1, 1, 3, 3 }, reinterpret_cast<const std::uint8_t*>(XPM), sizeof(XPM) - 1U, vicpic::original) == vicpic::complete);
  CHECK_RASTER_AT(h, vic_test::PAL_RG, (vertex_type{ 1, 1 }),
    "R.",
    ".R");

  // GIF file
  d.cls();
  CHECK(img.render_image({ 1, 1, 3, 3 }, GIF, sizeof(GIF), vicpic::original) == vicpic::complete);
  CHECK_RASTER_AT(h, vic_test::PAL_RG, (vertex_type{ 1, 1 }),
    "R.",
    ".R");

  // JPEG as a stream of single bytes: it is presented once, when the image is done
  d.cls();
  presented = h.present_count();
  img.render_stream({ 4, 1, 12, 9 });
  for (std::size_t i = 0U; i < sizeof(JPEG); ++i) {
    CHECK_EQ(h.present_count(), presented + (decoder.result() == vicpic::complete ? 1U : 0U));
    (void)img.write(&JPEG[i], 1U);
  }
  CHECK(decoder.result() == vicpic::complete);
  CHECK(decoder.format() == vicpic::format_jpeg);
  CHECK_EQ(h.present_count(), presented + 1U);
  CHECK_EQ(vic_test::count_pixels_not(h, color::none), 64U);
  for (std::int16_t y = 1; y < 9; ++y) {
    for (std::int16_t x = 4; x < 12; ++x) {
      const color::value_type c = h.pixel({ x, y });
      CHECK(color::get_red(c) >= 198U && color::get_red(c) <= 202U && color::get_green(c) == color::get_red(c) && color::get_blue(c) == color::get_red(c));
    }
  }
  CHECK_EQ(static_cast<const void*>(img.find({ 11, 8 })), static_cast<const void*>(&img));
  CHECK_EQ(static_cast<const void*>(img.find({ 12, 8 })), static_cast<const void*>(nullptr));

  // a file which is not complete is presented as far as it is drawn (the rows of this BMP are bottom up)
  d.cls();
  presented = h.present_count();
  CHECK(img.render_image({ 0, 0, 4, 2 }, BMP, sizeof(BMP) - 12U) == vicpic::need_data);
  CHECK_EQ(h.present_count(), presented + 1U);
  CHECK_RASTER_AT(h, vic_test::PAL_RG, (vertex_type{ 0, 0 }),
    "....",
    "WBGR");

  // an unknown format, a RAM buffer which is too small and a widget without a decoder render nothing
  d.cls();
  presented = h.present_count();
  CHECK(img.render_image({ 0, 0, 4, 2 }, reinterpret_cast<const std::uint8_t*>("no image"), 8U) == vicpic::unsupported);
  CHECK_EQ(h.present_count(), presented + 1U);
  vicpic::any   less(ram, 100U);
  widget::image small(h, less);
  CHECK(small.render_image({ 0, 0, 8, 8 }, JPEG, sizeof(JPEG)) == vicpic::limit_ram);
  widget::image none(h);
  CHECK(none.render_image({ 0, 0, 4, 2 }, BMP, sizeof(BMP)) == vicpic::limit_ram);
  CHECK_EQ(static_cast<const void*>(none.decoder()), static_cast<const void*>(nullptr));
  CHECK_EQ(vic_test::count_pixels_not(h, color::none), 0U);

  // two widgets on two heads share the decoder: an image which is begun ends the one of the other widget
  head_type h2;
  widget::image img2(h2, decoder);
  img.render_stream({ 0, 0, 4, 2 }, vicpic::original);
  CHECK(img.write(BMP, sizeof(BMP) - 12U) == vicpic::need_data);
  CHECK(img2.render_image({ 1, 1, 3, 3 }, GIF, sizeof(GIF), vicpic::original) == vicpic::complete);
  CHECK_RASTER_AT(h2, vic_test::PAL_RG, (vertex_type{ 1, 1 }),
    "R.",
    ".R");
  CHECK_EQ(h2.present_count(), 1U);
  CHECK_RASTER_AT(h, vic_test::PAL_RG, (vertex_type{ 0, 0 }),
    "....",
    "WBGR");
  // the rest of the first file would go to the image of the second widget, which is complete
  CHECK(img.write(BMP + sizeof(BMP) - 12U, 12U) == vicpic::complete);
  CHECK_EQ(vic_test::count_pixels_not(h, color::none), 4U);
  d.cls();
  CHECK(img.render_image({ 0, 0, 4, 2 }, BMP, sizeof(BMP)) == vicpic::complete);
  CHECK_RASTER_AT(h, vic_test::PAL_RG, (vertex_type{ 0, 0 }),
    "RGBW",
    "WBGR");
}


///////////////////////////////////////////////////////////////////////////////
// L A B E L
//

namespace {

vic::font::LCD_6x8 test_font;

widget::label::config_type label_config(widget::label::align_type align, color::value_type bg, color::value_type border)
{
  const widget::label::config_type cfg = { { 0, 0 }, 24U, 10U, &test_font, align, color::white, bg, border };
  return cfg;
}

} // namespace


TEST_CASE(widget_label_text_and_alignment)
{
  head_type h;
  widget::label l(h, label_config(widget::label::align_left, color::black, color::none));
  l.init();
  // empty label: the cell is cleared
  CHECK_EQ(vic_test::count_pixels(h, color::black), 24U * 10U);
  CHECK_EQ(h.present_count(), 1U);

  l.set_text("A");
  CHECK(vic_test::count_pixels(h, color::white) > 0U);
  CHECK_EQ(h.present_count(), 2U);
  // left aligned: the glyph is in the first 6 columns, vertically centered (rows 1 - 8)
  for (std::int16_t y = 0; y < 10; ++y) {
    for (std::int16_t x = 6; x < 24; ++x) {
      CHECK_EQ(h.pixel({ x, y }), color::black);
    }
  }
  CHECK_EQ(h.pixel({ 0, 0 }), color::black);
  CHECK_EQ(h.pixel({ 0, 9 }), color::black);

  // same text again: nothing is drawn
  h.reset_counters();
  l.set_text("A");
  CHECK_EQ(h.present_count(), 0U);
  CHECK_EQ(h.pixel_set_count(), 0U);

  // right aligned: the glyph is in the last 6 columns, the old text is erased
  widget::label r(h, label_config(widget::label::align_right, color::black, color::none));
  r.init();
  r.set_text("A");
  for (std::int16_t y = 0; y < 10; ++y) {
    for (std::int16_t x = 0; x < 18; ++x) {
      CHECK_EQ(h.pixel({ x, y }), color::black);
    }
  }
  CHECK(vic_test::count_pixels(h, color::white) > 0U);

  // centered: columns 9 - 14
  widget::label c(h, label_config(widget::label::align_center, color::black, color::none));
  c.init();
  c.set_text("A");
  for (std::int16_t y = 0; y < 10; ++y) {
    for (std::int16_t x = 0; x < 9; ++x) {
      CHECK_EQ(h.pixel({ x, y }), color::black);
    }
    for (std::int16_t x = 15; x < 24; ++x) {
      CHECK_EQ(h.pixel({ x, y }), color::black);
    }
  }

  // border
  widget::label b(h, label_config(widget::label::align_left, color::black, color::red));
  b.init();
  CHECK_EQ(vic_test::count_pixels(h, color::red), 24U * 2U + 8U * 2U);
  CHECK(b.find({ 5, 5 }) != nullptr);
}


TEST_CASE(widget_label_value)
{
  head_type h;
  widget::label l(h, label_config(widget::label::align_left, color::black, color::none));
  l.init();

  l.set_value(0);
  CHECK_EQ(strcmp(l.get_text(), "0"), 0);
  l.set_value(2100);
  CHECK_EQ(strcmp(l.get_text(), "2100"), 0);
  l.set_value(-5);
  CHECK_EQ(strcmp(l.get_text(), "-5"), 0);
  l.set_value(270, 1U);
  CHECK_EQ(strcmp(l.get_text(), "27.0"), 0);
  l.set_value(-4, 1U);
  CHECK_EQ(strcmp(l.get_text(), "-0.4"), 0);
  l.set_value(0, 2U);
  CHECK_EQ(strcmp(l.get_text(), "0.00"), 0);
  l.set_value(12345, 3U);
  CHECK_EQ(strcmp(l.get_text(), "12.345"), 0);
  l.set_value(140, 0U, "KT");
  CHECK_EQ(strcmp(l.get_text(), "140KT"), 0);
  l.set_value(-2147483647 - 1);
  CHECK_EQ(strcmp(l.get_text(), "-2147483648"), 0);

  // texts are truncated to the maximum length
  l.set_text("0123456789012345678901234567890123456789012345678901234567890123456789");
  CHECK_EQ(strlen(l.get_text()), static_cast<std::size_t>(VIC_WIDGET_LABEL_MAX_LEN));
}


///////////////////////////////////////////////////////////////////////////////
// G R O U P B O X
//

TEST_CASE(widget_groupbox)
{
  head_type h;
  widget::groupbox::config_type cfg = { { 0, 0, 24, 10 }, 0U, &test_font, nullptr, color::white, color::red, color::black };
  widget::groupbox g(h, cfg);
  g.init();
  // plain frame without title
  CHECK_EQ(vic_test::count_pixels(h, color::white), 24U * 2U + 8U * 2U);
  CHECK_EQ(vic_test::count_pixels(h, color::black), 22U * 8U);
  CHECK_EQ(h.present_count(), 1U);
  CHECK(g.find({ 5, 5 }) == &g);
  CHECK(g.find({ 24, 5 }) == nullptr);

  // title: cut into the top border at x = left + radius + 4 - 2
  g.set_title("A");
  CHECK_EQ(h.pixel({ 1, 0 }), color::white);
  CHECK_EQ(h.pixel({ 2, 0 }), color::black);
  CHECK_EQ(h.pixel({ 11, 0 }), color::black);
  CHECK_EQ(h.pixel({ 12, 0 }), color::white);
  CHECK(vic_test::count_pixels(h, color::red) > 0U);

  // rounded frame: the corners are not drawn
  head_type r;
  cfg.radius = 3U;
  cfg.title  = nullptr;
  widget::groupbox gr(r, cfg);
  gr.init();
  CHECK_EQ(r.pixel({ 0, 0 }), color::none);
  CHECK_EQ(r.pixel({ 23, 9 }), color::none);
  CHECK_EQ(r.pixel({ 10, 0 }), color::white);
  CHECK_EQ(r.pixel({ 0, 5 }), color::white);
}


///////////////////////////////////////////////////////////////////////////////
// B A R G A U G E
//

namespace {

typedef widget::bargauge<> bar_type;

// R = red band, G = green band, W = marker, F = fill
const vic_test::palette PAL_GAUGE = { { { 'R', color::red }, { 'G', color::green }, { 'W', color::white }, { 'F', color::blue } }, 4U, color::none };

const widget::band_type   bands_rg[]  = { { 0, 50, color::red }, { 50, 100, color::green } };
const bar_type::marker_type marker_b[] = { { color::white, bar_type::side_after,  3U } };
const bar_type::marker_type marker_2[] = { { color::white, bar_type::side_before, 3U }, { color::white, bar_type::side_after, 3U } };

bar_type::config_type bar_config(bar_type::orientation_type o, const bar_type::marker_type* markers, std::uint8_t marker_count, color::value_type fill)
{
  const bar_type::config_type cfg = { { 0, 0 }, 20U, 10U, o, 4U, 0, 100, bands_rg, 2U, 0U, markers, marker_count, fill, color::gray, color::black, color::none };
  return cfg;
}

} // namespace


TEST_CASE(widget_bargauge_bands_and_marker)
{
  head_type h;
  bar_type b(h, bar_config(bar_type::left_to_right, marker_b, 1U, color::none));
  b.init();
  CHECK_EQ(b.get_value(0U), 0);
  // strip rows 3 - 6, marker below the strip at the left end (clipped at the screen edge)
  CHECK_RASTER(h, PAL_GAUGE,
    "........................",
    "........................",
    "........................",
    "RRRRRRRRRRGGGGGGGGGG....",
    "RRRRRRRRRRGGGGGGGGGG....",
    "RRRRRRRRRRGGGGGGGGGG....",
    "RRRRRRRRRRGGGGGGGGGG....",
    "W.......................",
    "WW......................",
    "WWW.....................");

  b.set_value(0U, 50);
  CHECK_EQ(b.get_value(0U), 50);
  CHECK_RASTER(h, PAL_GAUGE,
    "........................",
    "........................",
    "........................",
    "RRRRRRRRRRGGGGGGGGGG....",
    "RRRRRRRRRRGGGGGGGGGG....",
    "RRRRRRRRRRGGGGGGGGGG....",
    "RRRRRRRRRRGGGGGGGGGG....",
    "..........W.............",
    ".........WWW............",
    "........WWWWW...........");

  // full scale: the tip points at the last strip column
  b.set_value(0U, 100);
  CHECK_EQ(h.pixel({ 19, 7 }), color::white);
  CHECK_EQ(h.pixel({ 10, 7 }), color::none);
  // clamping
  b.set_value(0U, 150);
  CHECK_EQ(b.get_value(0U), 100);
  b.set_value(0U, -5);
  CHECK_EQ(b.get_value(0U), 0);
  CHECK_EQ(h.pixel({ 0, 7 }), color::white);
  // invalid marker is ignored
  b.set_value(1U, 50);
  CHECK_EQ(h.pixel({ 10, 7 }), color::none);
  // no present without change
  h.reset_counters();
  b.set_value(0U, 0);
  CHECK_EQ(h.present_count(), 0U);
}


TEST_CASE(widget_bargauge_fill_delta_equals_redraw)
{
  // all sprites share one chain, so the widgets of the two heads must not live at the same time
  for (int o = 0; o < 4; ++o) {
    head_type a, b;
    {
      bar_type pa(a, bar_config(static_cast<bar_type::orientation_type>(o), marker_2, 2U, color::blue));
      pa.init();
      pa.set_value(0U, 80);
      pa.set_value(1U, 30);
      pa.set_value(0U, 30);
      pa.set_value(0U, 55);
      pa.set_value(1U, 70);
      // the fill covers the bands up to the value, the bands show in the rest
      CHECK(vic_test::count_pixels(a, color::blue) > 0U);
      CHECK(vic_test::count_pixels(a, color::green) > 0U);
      CHECK_EQ(vic_test::count_pixels(a, color::red), 0U);
    }
    {
      bar_type pb(b, bar_config(static_cast<bar_type::orientation_type>(o), marker_2, 2U, color::blue));
      pb.init();
      pb.set_value(0U, 55);
      pb.set_value(1U, 70);
      pb.redraw();
    }
    CHECK_SAME_BUFFER(a, b);

    // back to zero and a new range
    {
      bar_type pa(a, bar_config(static_cast<bar_type::orientation_type>(o), marker_2, 2U, color::blue));
      pa.init();
      pa.set_value(0U, 90);
      pa.set_value(1U, 70);
      pa.set_value(0U, 0);
      CHECK_EQ(vic_test::count_pixels(a, color::blue), 0U);
      pa.set_range(0, 10);
      pa.set_value(0U, 5);
    }
    {
      bar_type pb(b, bar_config(static_cast<bar_type::orientation_type>(o), marker_2, 2U, color::blue));
      pb.init();
      pb.set_range(0, 10);
      pb.set_value(0U, 5);
    }
    CHECK_SAME_BUFFER(a, b);
  }
}


TEST_CASE(widget_bargauge_vertical_fill)
{
  head_type h;
  bar_type::config_type cfg = { { 1, 0 }, 10U, 10U, bar_type::bottom_to_top, 4U, 0, 100, nullptr, 0U, 0U, marker_b, 1U, color::blue, color::gray, color::black, color::none };
  bar_type b(h, cfg);
  b.init();
  b.set_value(0U, 50);
  // strip columns 4 - 7, filled from the bottom to the middle, marker right of the strip (tip at x = 8, row 4)
  const vic_test::palette pal = { { { 'S', color::gray }, { 'F', color::blue }, { 'W', color::white } }, 3U, color::none };
  CHECK_RASTER(h, pal,
    "....SSSS................",
    "....SSSS................",
    "....SSSS..W.............",
    "....SSSS.WW.............",
    "....SSSSWWW.............",
    "....FFFF.WW.............",
    "....FFFF..W.............",
    "....FFFF................",
    "....FFFF................",
    "....FFFF................");
}


///////////////////////////////////////////////////////////////////////////////
// G A U G E
//

TEST_CASE(widget_gauge_scale_and_needle)
{
  head::memory<40, 40> h;
  const widget::band_type bands[] = { { 0, 50, color::red }, { 50, 100, color::green } };
  // half circle from 9 o'clock over the top to 3 o'clock
  widget::gauge<>::config_type cfg = { { 20, 20 }, 16U, 4U, -90, 90, 0, 100, bands, 2U, 3U, 12U, 2U,
                                       color::gray, color::white, color::white, color::none, color::none };
  head::memory<40, 40> r;
  {
    widget::gauge<> g(h, cfg);
    g.init();
    CHECK_EQ(g.get_value(), 0);

    // bands: just left of 12 o'clock is red (the tick is at 12 o'clock), 45 degree is green, -45 degree is red
    CHECK_EQ(h.pixel({ 18, 6 }), color::red);
    CHECK_EQ(h.pixel({ 30, 10 }), color::green);
    CHECK_EQ(h.pixel({ 10, 10 }), color::red);
    // the lower half is untouched
    CHECK_EQ(h.pixel({ 20, 34 }), color::none);
    CHECK_EQ(h.pixel({ 10, 30 }), color::none);
    // ticks cross the ring at both ends and the middle (outside the ring)
    CHECK_EQ(h.pixel({ 20, 3 }), color::white);
    CHECK_EQ(h.pixel({ 37, 20 }), color::white);
    CHECK_EQ(h.pixel({ 3, 20 }), color::white);

    // needle at value 0 points to 9 o'clock
    CHECK(h.pixel({ 12, 20 }) != color::none);
    CHECK(h.pixel({ 28, 20 }) == color::none);
    CHECK(g.find({ 20, 20 }) == &g);
    CHECK(g.find({ 38, 38 }) == nullptr);

    // move to full scale: the old needle is restored
    g.set_value(100);
    CHECK(h.pixel({ 12, 20 }) == color::none);
    CHECK(h.pixel({ 28, 20 }) != color::none);
    g.set_value(50);
    CHECK(h.pixel({ 28, 20 }) == color::none);
    CHECK(h.pixel({ 20, 12 }) != color::none);
    CHECK(h.pixel({ 20, 12 }) != color::red);

    // no present without change
    h.reset_counters();
    g.set_value(50);
    CHECK_EQ(h.present_count(), 0U);

    // clamping
    g.set_value(200);
    CHECK_EQ(g.get_value(), 100);
    g.set_value(50);
    g.redraw();

  }
  // a fresh gauge reproduces the same picture (sprites share one chain, so the first gauge is gone first)
  {
    widget::gauge<> gr(r, cfg);
    gr.init();
    gr.set_value(50);
  }
  CHECK_SAME_BUFFER(h, r);
}


TEST_CASE(widget_gauge_anti_aliasing)
{
  head::memory<40, 40> h;
  dc d(h);
  d.cls(color::black);
  // plain white ring without bands, short needle so the ring region (radius 12 - 16) only holds scale pixels
  widget::gauge<>::config_type cfg = { { 20, 20 }, 16U, 4U, -90, 90, 0, 100, nullptr, 0U, 3U, 6U, 2U,
                                       color::white, color::white, color::white, color::none, color::none };
  widget::gauge<> g(h, cfg);
  g.init();

  // count the blended (neither black nor white) pixels outside radius 10
  std::size_t blended = 0U;
  for (std::int16_t y = 0; y < 40; ++y) {
    for (std::int16_t x = 0; x < 40; ++x) {
      const color::value_type c = h.pixel({ x, y });
      if ((util::distance_squared({ x, y }, { 20, 20 }) > 100U) && (c != color::black) && (c != color::white)) {
        ++blended;
      }
    }
  }
  // anti aliasing is off by default
  CHECK_EQ(blended, 0U);
  CHECK_EQ(h.pixel({ 30, 10 }), color::white);

  // switch it on: the scale is redrawn with blended edge pixels, interior ring pixels stay white
  g.anti_aliasing_enable();
  blended = 0U;
  for (std::int16_t y = 0; y < 40; ++y) {
    for (std::int16_t x = 0; x < 40; ++x) {
      const color::value_type c = h.pixel({ x, y });
      if ((util::distance_squared({ x, y }, { 20, 20 }) > 100U) && (c != color::black) && (c != color::white)) {
        ++blended;
      }
    }
  }
  CHECK(blended > 0U);
  CHECK_EQ(h.pixel({ 30, 10 }), color::white);
  CHECK_EQ(h.pixel({ 10, 10 }), color::white);
}


///////////////////////////////////////////////////////////////////////////////
// A R C
//

TEST_CASE(widget_arc_delta_equals_redraw)
{
  // a full ring from 0 to 100, delta drawing must give the same pixels as a redraw
  head::memory<40, 40> a, b;
  const widget::arc::config_type cfg = { { 20, 20 }, 16U, 5U, -180, 180, 0, 100, color::green, color::gray, color::none, 0U, 0U };
  widget::arc pa(a, cfg);
  widget::arc pb(b, cfg);
  pa.init();
  pb.init();
  CHECK_EQ(pa.get_value(), 0);
  // empty: only track pixels
  CHECK_EQ(vic_test::count_pixels(a, color::green), 0U);
  CHECK(vic_test::count_pixels(a, color::gray) > 0U);
  const std::size_t ring = vic_test::count_pixels(a, color::gray);

  pa.set_value(80);
  pa.set_value(30);
  pa.set_value(55);
  pb.set_value(55);
  CHECK_SAME_BUFFER(a, b);
  // the ring pixel count stays constant, arc + track
  CHECK_EQ(vic_test::count_pixels(a, color::green) + vic_test::count_pixels(a, color::gray), ring);
  // -180 degree (6 o'clock) is the start, clockwise over 9 o'clock, so 55 % covers the left half and a bit past 12
  CHECK_EQ(a.pixel({ 7, 20 }), color::green);
  CHECK_EQ(a.pixel({ 33, 20 }), color::gray);
  CHECK_EQ(a.pixel({ 20, 7 }), color::green);

  // full and empty
  pa.set_value(100);
  CHECK_EQ(vic_test::count_pixels(a, color::gray), 0U);
  CHECK_EQ(vic_test::count_pixels(a, color::green), ring);
  pa.set_value(0);
  CHECK_EQ(vic_test::count_pixels(a, color::green), 0U);
  CHECK_EQ(vic_test::count_pixels(a, color::gray), ring);

  // clamping and no present without change
  pa.set_value(200);
  CHECK_EQ(pa.get_value(), 100);
  a.reset_counters();
  pa.set_value(100);
  CHECK_EQ(a.present_count(), 0U);
  CHECK(pa.find({ 20, 20 }) == &pb);   // both arcs contain the vertex, the one created last wins
}


TEST_CASE(widget_arc_partial_and_aa)
{
  head::memory<40, 40> h;
  dc d(h);
  d.cls(color::black);
  // 270 degree arc from the lower left over the top to the lower right
  const widget::arc::config_type cfg = { { 20, 20 }, 16U, 5U, -135, 135, 0, 100, color::green, color::gray, color::black, 0U, 0U };
  widget::arc a(h, cfg);
  a.init();
  // the gap at the bottom stays black
  CHECK_EQ(h.pixel({ 20, 34 }), color::black);
  CHECK_EQ(h.pixel({ 20, 6 }), color::gray);
  a.set_value(50);
  CHECK_EQ(h.pixel({ 20, 6 }), color::green);    // 12 o'clock is the middle of the scale, start ray is part of the arc
  CHECK_EQ(h.pixel({ 10, 10 }), color::green);
  CHECK_EQ(h.pixel({ 30, 10 }), color::gray);

  // anti aliasing: blended edge pixels appear, interior pixels stay
  a.anti_aliasing_enable();
  std::size_t blended = 0U;
  for (std::int16_t y = 0; y < 40; ++y) {
    for (std::int16_t x = 0; x < 40; ++x) {
      const color::value_type c = h.pixel({ x, y });
      if ((c != color::black) && (c != color::gray) && (c != color::green)) {
        ++blended;
      }
    }
  }
  CHECK(blended > 0U);
  CHECK_EQ(h.pixel({ 10, 10 }), color::green);
  CHECK_EQ(h.pixel({ 30, 10 }), color::gray);
  a.set_value(80);   // 81 degree, covers the 45 degree pixel
  CHECK_EQ(h.pixel({ 30, 10 }), color::green);

  // lowering the value must leave no green remnants, the anti aliased edges are erased before the redraw
  a.set_value(100);
  a.set_value(0);
  std::size_t greenish = 0U;
  for (std::int16_t y = 0; y < 40; ++y) {
    for (std::int16_t x = 0; x < 40; ++x) {
      const color::value_type c = h.pixel({ x, y });
      if (color::get_green(c) > color::get_red(c) + 8U) {
        ++greenish;
      }
    }
  }
  CHECK_EQ(greenish, 0U);
}


TEST_CASE(widget_arc_segments)
{
  // the LED ring of a rotary knob: 10 segments from -150 to 150 degree, 8 degree apart, the value is the lit count
  head::memory<40, 40> a, b;
  dc da(a), db(b);
  da.cls(color::black);
  db.cls(color::black);
  const widget::arc::config_type cfg = { { 20, 20 }, 16U, 5U, -150, 150, 0, 10, color::green, color::gray, color::none, 10U, 8U };
  widget::arc pa(a, cfg);
  widget::arc pb(b, cfg);
  pa.init();
  pb.init();
  // empty: only track pixels, the gap at 12 o'clock (between segment 4 and 5) and the open bottom are not drawn
  CHECK_EQ(vic_test::count_pixels(a, color::green), 0U);
  const std::size_t ring = vic_test::count_pixels(a, color::gray);
  CHECK(ring > 0U);
  CHECK_EQ(a.pixel({ 20, 6 }), color::black);
  CHECK_EQ(a.pixel({ 20, 34 }), color::black);
  CHECK_EQ(a.pixel({ 10, 10 }), color::gray);

  // delta drawing must give the same pixels as a redraw
  pa.set_value(3);
  pa.set_value(8);
  pa.set_value(5);
  pb.set_value(5);
  CHECK_SAME_BUFFER(a, b);
  CHECK_EQ(vic_test::count_pixels(a, color::green) + vic_test::count_pixels(a, color::gray), ring);
  CHECK_EQ(a.pixel({ 10, 10 }), color::green);   // -45 degree is segment 3, lit
  CHECK_EQ(a.pixel({ 30, 10 }), color::gray);    //  45 degree is segment 6, unlit
  CHECK_EQ(a.pixel({ 20, 6 }), color::black);

  // full and empty
  pa.set_value(10);
  CHECK_EQ(vic_test::count_pixels(a, color::gray), 0U);
  CHECK_EQ(vic_test::count_pixels(a, color::green), ring);
  pa.set_value(0);
  CHECK_EQ(vic_test::count_pixels(a, color::green), 0U);
  CHECK_EQ(vic_test::count_pixels(a, color::gray), ring);

  // a value change within one segment draws nothing
  head::memory<40, 40> c;
  widget::arc::config_type ccfg = cfg;
  ccfg.range_upper = 100;
  widget::arc pc(c, ccfg);
  pc.init();
  pc.set_value(20);
  const std::size_t two = vic_test::count_pixels(c, color::green);
  c.reset_counters();
  pc.set_value(24);
  CHECK_EQ(c.present_count(), 0U);
  CHECK_EQ(pc.get_value(), 24);
  CHECK_EQ(vic_test::count_pixels(c, color::green), two);
  pc.set_value(25);   // rounds to the third segment
  CHECK(vic_test::count_pixels(c, color::green) > two);

  // anti aliasing: lowering the value must leave no green remnants
  head::memory<40, 40> h;
  dc d(h);
  d.cls(color::black);
  widget::arc::config_type acfg = cfg;
  acfg.color_bg = color::black;
  widget::arc s(h, acfg);
  s.init();
  s.anti_aliasing_enable();
  s.set_value(10);
  CHECK_EQ(h.pixel({ 10, 10 }), color::green);
  CHECK_EQ(h.pixel({ 20, 6 }), color::black);
  s.set_value(0);
  std::size_t greenish = 0U;
  for (std::int16_t y = 0; y < 40; ++y) {
    for (std::int16_t x = 0; x < 40; ++x) {
      const color::value_type col = h.pixel({ x, y });
      if (color::get_green(col) > color::get_red(col) + 8U) {
        ++greenish;
      }
    }
  }
  CHECK_EQ(greenish, 0U);
}


///////////////////////////////////////////////////////////////////////////////
// L E D
//

TEST_CASE(widget_led)
{
  head_type h;
  widget::led::config_type cfg = { { 5, 5 }, 3U, widget::led::shape_round, color::green, color::darkgreen, color::none };
  widget::led l(h, cfg);
  l.init();
  CHECK(!l.is_on());
  CHECK_EQ(vic_test::count_pixels(h, color::green), 0U);
  const std::size_t disc = vic_test::count_pixels(h, color::darkgreen);
  CHECK(disc > 0U);
  CHECK_EQ(h.present_count(), 1U);

  l.set_state(true);
  CHECK(l.is_on());
  CHECK_EQ(vic_test::count_pixels(h, color::green), disc);
  CHECK_EQ(vic_test::count_pixels(h, color::darkgreen), 0U);
  // no redraw without change
  h.reset_counters();
  l.set_state(true);
  CHECK_EQ(h.present_count(), 0U);
  l.toggle();
  CHECK(!l.is_on());
  CHECK_EQ(vic_test::count_pixels(h, color::darkgreen), disc);
  CHECK(l.find({ 5, 5 }) == &l);
  CHECK(l.find({ 9, 9 }) == nullptr);

  // square LED with border: 7 x 7 box with a white frame
  head_type s;
  cfg.shape        = widget::led::shape_square;
  cfg.color_border = color::white;
  widget::led ls(s, cfg);
  ls.init();
  ls.set_state(true);
  CHECK_EQ(s.pixel({ 5, 5 }), color::green);
  CHECK_EQ(s.pixel({ 2, 5 }), color::white);
  CHECK_EQ(s.pixel({ 8, 5 }), color::white);
  CHECK_EQ(s.pixel({ 5, 2 }), color::white);
  CHECK_EQ(s.pixel({ 5, 8 }), color::white);
  CHECK_EQ(s.pixel({ 1, 5 }), color::none);
  CHECK_EQ(s.pixel({ 9, 5 }), color::none);
}


///////////////////////////////////////////////////////////////////////////////
// S V G
//

namespace {
const char SVG_SQUARE[] = "<svg viewBox=\"0 0 10 10\"><path d=\"M0 0H10V10H0z\"/></svg>";
const char SVG_BLUE[]   = "<svg viewBox=\"0 0 10 10\"><path fill=\"#0000ff\" d=\"M0 0H10V10H0z\"/></svg>";
const char SVG_HALF[]   = "<svg viewBox=\"0 0 10 10\"><path d=\"M0 0H5V10H0z\"/></svg>";
} // namespace

TEST_CASE(widget_svg_render_and_tint)
{
  head::memory<20, 20> h;
  widget::svg<>::config_type cfg = { { 5, 5 }, 10U, 10U, SVG_SQUARE, sizeof(SVG_SQUARE) - 1U, color::red, color::none };
  widget::svg<> s(h, cfg);
  s.init();
  CHECK_EQ(s.result(), ::svg::complete);
  CHECK_EQ(vic_test::count_pixels(h, color::red), 100U);
  CHECK_EQ(h.pixel({ 5, 5 }), color::red);
  CHECK_EQ(h.pixel({ 14, 14 }), color::red);
  CHECK_EQ(h.pixel({ 4, 5 }), color::none);
  CHECK_EQ(h.pixel({ 15, 14 }), color::none);
  CHECK_EQ(h.present_count(), 1U);
  CHECK(s.find({ 10, 10 }) == &s);
  CHECK(s.find({ 15, 15 }) == nullptr);

  // same color: nothing is drawn
  h.reset_counters();
  s.set_color(color::red);
  CHECK_EQ(h.pixel_set_count(), 0U);
  CHECK_EQ(h.present_count(), 0U);
  s.set_color(color::green);
  CHECK_EQ(vic_test::count_pixels(h, color::green), 100U);

  // no tint: the colors of the document
  s.set_color(color::none);
  s.set_document(SVG_BLUE, sizeof(SVG_BLUE) - 1U);
  CHECK_EQ(vic_test::count_pixels(h, color::blue), 100U);
}


TEST_CASE(widget_svg_document_and_background)
{
  head::memory<20, 20> h;
  widget::svg<64U>::config_type cfg = { { 0, 0 }, 10U, 10U, SVG_SQUARE, sizeof(SVG_SQUARE) - 1U, color::white, color::black };
  widget::svg<64U> s(h, cfg);
  s.init();
  CHECK_EQ(vic_test::count_pixels(h, color::white), 100U);

  // same document: nothing is drawn
  h.reset_counters();
  s.set_document(SVG_SQUARE, sizeof(SVG_SQUARE) - 1U);
  CHECK_EQ(h.pixel_set_count(), 0U);

  // the background clears the right half
  s.set_document(SVG_HALF, sizeof(SVG_HALF) - 1U);
  CHECK_EQ(s.result(), ::svg::complete);
  CHECK_EQ(vic_test::count_pixels(h, color::white), 50U);
  CHECK_EQ(vic_test::count_pixels(h, color::black), 50U);
  CHECK_EQ(h.pixel({ 4, 9 }), color::white);
  CHECK_EQ(h.pixel({ 5, 0 }), color::black);

  // no document: only the background
  s.set_document("<html/>", 7U);
  CHECK_EQ(s.result(), ::svg::no_document);
  CHECK_EQ(vic_test::count_pixels(h, color::black), 100U);
  CHECK_EQ(h.oob_count(), 0U);
}


///////////////////////////////////////////////////////////////////////////////
// S P I N N E R
//

TEST_CASE(widget_spinner_step_equals_redraw)
{
  const std::int16_t steps[] = { 10, -10, 100, -100, 45 };
  for (std::size_t n = 0U; n < sizeof(steps) / sizeof(steps[0]); ++n) {
    head::memory<40, 40> a, b;
    const widget::spinner::config_type cfg = { { 20, 20 }, 16U, 5U, 90U, steps[n], color::white, color::gray, color::none };
    widget::spinner sa(a, cfg);
    widget::spinner sb(b, cfg);
    sa.init();
    CHECK_EQ(sa.get_pos(), 0);
    const std::size_t ring = vic_test::count_pixels(a, color::white) + vic_test::count_pixels(a, color::gray);
    CHECK(vic_test::count_pixels(a, color::white) > 0U);
    for (int i = 0; i < 7; ++i) {
      sa.step();
      sb.set_pos(sa.get_pos());
      CHECK_SAME_BUFFER(a, b);
      CHECK_EQ(vic_test::count_pixels(a, color::white) + vic_test::count_pixels(a, color::gray), ring);
    }
    CHECK_EQ(sa.get_pos(), static_cast<std::int16_t>(((7 * steps[n]) % 360 + 360) % 360));
  }
}


TEST_CASE(widget_spinner_segment_position)
{
  head::memory<40, 40> h;
  const widget::spinner::config_type cfg = { { 20, 20 }, 16U, 5U, 90U, 90, color::white, color::gray, color::none };
  widget::spinner s(h, cfg);
  s.init();
  // segment from 12 to 3 o'clock
  CHECK_EQ(h.pixel({ 30, 10 }), color::white);
  CHECK_EQ(h.pixel({ 10, 10 }), color::gray);
  CHECK_EQ(h.pixel({ 30, 30 }), color::gray);
  s.step();
  // segment from 3 to 6 o'clock
  CHECK_EQ(h.pixel({ 30, 10 }), color::gray);
  CHECK_EQ(h.pixel({ 30, 30 }), color::white);
  s.set_pos(270);
  CHECK_EQ(h.pixel({ 10, 10 }), color::white);
  CHECK_EQ(h.pixel({ 30, 30 }), color::gray);
  CHECK(s.find({ 20, 20 }) == &s);
}


///////////////////////////////////////////////////////////////////////////////
// T E X T B O X
//

TEST_CASE(widget_textbox_wrap_and_scroll)
{
  // 24 x 20 head, LCD_6x8 font: 4 characters per line, 2 lines of 8 pixel fit with 1 pixel spacing
  head::memory<24, 20> h;
  widget::textbox::config_type cfg = { { 0, 0 }, 24U, 20U, &test_font, widget::textbox::align_left, 1U, color::white, color::black, color::none };
  widget::textbox tb(h, cfg);
  tb.init();
  CHECK_EQ(tb.get_line_count(), 0U);
  CHECK_EQ(tb.get_visible_lines(), 2U);
  CHECK_EQ(vic_test::count_pixels(h, color::black), 24U * 20U);

  // "AB CD" fits on one line (5 chars = 30 px? no: 24 px cell holds 4 chars), so it wraps into "AB" / "CD"
  CHECK_EQ(tb.set_text("AB CD"), 2U);
  CHECK_EQ(tb.get_line_count(), 2U);
  // first line in rows 0 - 7, second line in rows 9 - 16, glyph columns 0 - 11
  CHECK(vic_test::count_pixels(h, color::white) > 0U);
  for (std::int16_t x = 12; x < 24; ++x) {
    for (std::int16_t y = 0; y < 20; ++y) {
      CHECK_EQ(h.pixel({ x, y }), color::black);
    }
  }
  for (std::int16_t x = 0; x < 24; ++x) {
    CHECK_EQ(h.pixel({ x, 8 }), color::black);    // spacing row
    CHECK_EQ(h.pixel({ x, 17 }), color::black);   // below the second line
  }

  // explicit line breaks, three lines, only two visible
  CHECK_EQ(tb.set_text("A\nB\nC"), 3U);
  head::memory<24, 20> r;
  widget::textbox tr(r, cfg);
  tr.init();
  tr.set_text("A\nB");
  CHECK_SAME_BUFFER(h, r);

  // scroll down: "B" and "C" are shown
  tb.scroll(1);
  CHECK_EQ(tb.get_first_line(), 1U);
  tr.set_text("B\nC");
  CHECK_SAME_BUFFER(h, r);
  // scrolling is clamped to the last line
  tb.scroll(5);
  CHECK_EQ(tb.get_first_line(), 2U);
  tb.scroll(-10);
  CHECK_EQ(tb.get_first_line(), 0U);
  tr.set_text("A\nB");
  CHECK_SAME_BUFFER(h, r);

  // a long word is wrapped on its own line, the text in front of it stays
  CHECK_EQ(tb.set_text("A ABCDEFGH B"), 3U);
  // right alignment: the single char line "A" is in the last 6 columns
  cfg.align = widget::textbox::align_right;
  widget::textbox ta(r, cfg);
  ta.init();
  ta.set_text("A");
  for (std::int16_t x = 0; x < 18; ++x) {
    for (std::int16_t y = 0; y < 20; ++y) {
      CHECK_EQ(r.pixel({ x, y }), color::black);
    }
  }
  CHECK(vic_test::count_pixels(r, color::white) > 0U);
  // nullptr clears the box
  CHECK_EQ(ta.set_text(nullptr), 0U);
  CHECK_EQ(vic_test::count_pixels(r, color::white), 0U);
  CHECK(tb.find({ 3, 3 }) == &ta);     // all boxes contain the vertex, the one created last wins
}


///////////////////////////////////////////////////////////////////////////////
// E V E N T   R O U T I N G
//

namespace {

struct event_log_type {
  widget::base*       widget;
  vertex_type         vertex;
  widget::event_type  ev;
  int                 count;
};

void log_event(widget::base& w, vertex_type v, widget::event_type ev, void* arg)
{
  event_log_type* log = static_cast<event_log_type*>(arg);
  log->widget = &w;
  log->vertex = v;
  log->ev     = ev;
  log->count++;
}

} // namespace


TEST_CASE(widget_event_routing)
{
  head_type h;
  // a group box around everything (created first) and two LEDs, the second one with a handler
  const widget::groupbox::config_type gcfg = { { 0, 0, 24, 10 }, 0U, nullptr, nullptr, color::white, color::white, color::none };
  widget::groupbox g(h, gcfg);
  g.init();
  const widget::led::config_type cfg1 = { { 4, 5 }, 3U, widget::led::shape_round, color::green, color::darkgreen, color::none };
  const widget::led::config_type cfg2 = { { 16, 5 }, 3U, widget::led::shape_round, color::red, color::darkred, color::none };
  widget::led l1(h, cfg1);
  widget::led l2(h, cfg2);
  l1.init();
  l2.init();
  event_log_type log = { nullptr, { 0, 0 }, widget::event_down, 0 };
  l2.set_event_handler(log_event, &log);

  // outside of everything: no widget; between the LEDs: the group box
  CHECK(widget::base::event({ 10, 15 }, widget::event_tap) == nullptr);
  CHECK(widget::base::event({ 10, 5 }, widget::event_tap) == &g);
  CHECK_EQ(log.count, 0);
  // l1 lies inside the group box but was created later, so it gets the event; it has no handler
  CHECK(widget::base::event({ 4, 5 }, widget::event_tap) == &l1);
  CHECK_EQ(log.count, 0);
  // l2: handler called with the widget, position and event
  CHECK(widget::base::event({ 17, 6 }, widget::event_long_tap) == &l2);
  CHECK_EQ(log.count, 1);
  CHECK(log.widget == &l2);
  CHECK((log.vertex == vertex_type{ 17, 6 }));
  CHECK(log.ev == widget::event_long_tap);
  // the handler may change the widget
  l2.set_event_handler(nullptr);
  CHECK(widget::base::event({ 16, 5 }, widget::event_down) == &l2);
  CHECK_EQ(log.count, 1);
}


///////////////////////////////////////////////////////////////////////////////
// I N P U T   W I D G E T S
//

namespace {

// counts the events a handler receives
struct event_count_type {
  int tap;
  int down;
  int up;
  int long_tap;
};

void count_event(widget::base& w, vertex_type v, widget::event_type ev, void* arg)
{
  (void)w; (void)v;
  event_count_type* c = static_cast<event_count_type*>(arg);
  switch (ev) {
    case widget::event_tap      : c->tap++;      break;
    case widget::event_down     : c->down++;     break;
    case widget::event_up       : c->up++;       break;
    case widget::event_long_tap : c->long_tap++; break;
    default : break;
  }
}

} // namespace


TEST_CASE(widget_button)
{
  head_type h;
  const widget::button::config_type cfg = { { 0, 0, 20, 10 }, 0U, &test_font, "OK", color::white, color::gray, color::red, color::none, nullptr, color::none };
  widget::button b(h, cfg);
  b.init();
  CHECK(!b.is_pressed());
  CHECK(vic_test::count_pixels(h, color::gray) > 0U);
  CHECK(vic_test::count_pixels(h, color::white) > 0U);     // caption
  CHECK_EQ(vic_test::count_pixels(h, color::red), 0U);
  event_count_type cnt = { 0, 0, 0, 0 };
  b.set_event_handler(count_event, &cnt);

  // down: pressed look, up: released, the tap goes to the handler
  CHECK(widget::base::event({ 5, 5 }, widget::event_down) == &b);
  CHECK(b.is_pressed());
  CHECK(vic_test::count_pixels(h, color::red) > 0U);
  CHECK_EQ(vic_test::count_pixels(h, color::gray), 0U);
  CHECK(widget::base::event({ 5, 5 }, widget::event_up) == &b);
  CHECK(!b.is_pressed());
  CHECK_EQ(vic_test::count_pixels(h, color::red), 0U);
  widget::base::event({ 5, 5 }, widget::event_tap);
  CHECK_EQ(cnt.down, 1);
  CHECK_EQ(cnt.up, 1);
  CHECK_EQ(cnt.tap, 1);
  CHECK(widget::base::event({ 21, 5 }, widget::event_tap) == nullptr);
  b.set_caption(nullptr);
  CHECK_EQ(vic_test::count_pixels(h, color::white), 0U);
}


TEST_CASE(widget_checkbox)
{
  head_type h;
  const widget::checkbox::config_type cfg = { { 1, 1 }, 8U, &test_font, "A", color::white, color::green, color::gray, color::none };
  widget::checkbox cb(h, cfg);
  cb.init();
  CHECK(!cb.is_checked());
  CHECK_EQ(vic_test::count_pixels(h, color::gray), 64U);
  CHECK_EQ(vic_test::count_pixels(h, color::green), 0U);
  CHECK(vic_test::count_pixels(h, color::white) > 0U);     // caption
  event_count_type cnt = { 0, 0, 0, 0 };
  cb.set_event_handler(count_event, &cnt);

  // tap on the box toggles, the handler is called after the toggle
  CHECK(widget::base::event({ 4, 4 }, widget::event_tap) == &cb);
  CHECK(cb.is_checked());
  CHECK(vic_test::count_pixels(h, color::green) > 0U);
  CHECK_EQ(cnt.tap, 1);
  // tap on the caption toggles as well, beyond the caption nothing
  CHECK(widget::base::event({ 15, 4 }, widget::event_tap) == &cb);
  CHECK(!cb.is_checked());
  CHECK_EQ(vic_test::count_pixels(h, color::green), 0U);
  CHECK(widget::base::event({ 20, 4 }, widget::event_tap) == nullptr);
  // down / up don't toggle
  widget::base::event({ 4, 4 }, widget::event_down);
  widget::base::event({ 4, 4 }, widget::event_up);
  CHECK(!cb.is_checked());
  cb.set_checked(true);
  cb.toggle();
  CHECK(!cb.is_checked());
}


TEST_CASE(widget_switch)
{
  head_type h;
  const widget::toggle::config_type cfg = { { 0, 0 }, 20U, 10U, color::green, color::gray, color::white, color::none };
  widget::toggle sw(h, cfg);
  sw.init();
  CHECK(!sw.is_on());
  // off: gray track, the knob at the left
  CHECK(vic_test::count_pixels(h, color::gray) > 0U);
  CHECK_EQ(vic_test::count_pixels(h, color::green), 0U);
  CHECK_EQ(h.pixel({ 5, 5 }), color::white);
  CHECK_EQ(h.pixel({ 14, 5 }), color::gray);
  // tap: on, green track, the knob at the right
  CHECK(widget::base::event({ 10, 5 }, widget::event_tap) == &sw);
  CHECK(sw.is_on());
  CHECK_EQ(vic_test::count_pixels(h, color::gray), 0U);
  CHECK_EQ(h.pixel({ 14, 5 }), color::white);
  CHECK_EQ(h.pixel({ 5, 5 }), color::green);
  sw.toggle_state();
  CHECK(!sw.is_on());
  // no redraw without change
  h.reset_counters();
  sw.set_state(false);
  CHECK_EQ(h.present_count(), 0U);
}


TEST_CASE(widget_slider)
{
  head_type h;
  // horizontal: track from x = 3 to 20 (knob radius 3 kept free), knob travel 17 pixel
  const widget::slider::config_type cfg = { { 0, 0 }, 24U, 10U, widget::slider::horizontal, 0, 100, 2U, 3U,
                                            color::gray, color::green, color::white, color::black };
  widget::slider sl(h, cfg);
  sl.init();
  CHECK_EQ(sl.get_value(), 0);
  CHECK_EQ(h.pixel({ 3, 5 }), color::white);    // knob at the left end
  CHECK_EQ(h.pixel({ 12, 5 }), color::gray);    // track
  CHECK_EQ(vic_test::count_pixels(h, color::green), 0U);
  sl.set_value(100);
  CHECK_EQ(h.pixel({ 20, 5 }), color::white);   // knob at the right end
  CHECK_EQ(h.pixel({ 12, 5 }), color::green);   // filled track
  CHECK_EQ(h.pixel({ 3, 5 }), color::green);
  event_count_type cnt = { 0, 0, 0, 0 };
  sl.set_event_handler(count_event, &cnt);

  // a tap sets the value to the position: x = 11 is 8 of 17 pixel travel
  CHECK(widget::base::event({ 11, 5 }, widget::event_tap) == &sl);
  CHECK_EQ(sl.get_value(), 47);
  CHECK_EQ(cnt.tap, 1);
  CHECK_EQ(h.pixel({ 11, 5 }), color::white);
  CHECK_EQ(h.pixel({ 20, 5 }), color::gray);
  // positions outside the travel are clamped, down works like tap
  widget::base::event({ 0, 5 }, widget::event_down);
  CHECK_EQ(sl.get_value(), 0);
  widget::base::event({ 23, 5 }, widget::event_down);
  CHECK_EQ(sl.get_value(), 100);
  // up does nothing
  widget::base::event({ 11, 5 }, widget::event_up);
  CHECK_EQ(sl.get_value(), 100);
  // clamping of set_value
  sl.set_value(-10);
  CHECK_EQ(sl.get_value(), 0);

  // vertical: range_lower at the bottom
  head::memory<10, 24> v;
  const widget::slider::config_type vcfg = { { 0, 0 }, 10U, 24U, widget::slider::vertical, 0, 100, 2U, 3U,
                                             color::gray, color::green, color::white, color::black };
  widget::slider sv(v, vcfg);
  sv.init();
  CHECK_EQ(v.pixel({ 5, 20 }), color::white);
  widget::base::event({ 5, 3 }, widget::event_tap);
  CHECK_EQ(sv.get_value(), 100);
  CHECK_EQ(v.pixel({ 5, 3 }), color::white);
  CHECK_EQ(v.pixel({ 5, 12 }), color::green);
}


TEST_CASE(widget_spinbox)
{
  head::memory<40, 10> h;
  // buttons are 8 x 8 at the ends, the value cell in between
  const widget::spinbox::config_type cfg = { { 0, 0, 40, 8 }, 0U, &test_font, 0, 100, 5, 0, color::white, color::black, color::gray, color::none };
  widget::spinbox sb(h, cfg);
  sb.init();
  CHECK_EQ(sb.get_value(), 0);
  // buttons, value cell and signs cover everything but the two one pixel gaps beside the value cell
  CHECK_EQ(vic_test::count_pixels(h, color::gray) + vic_test::count_pixels(h, color::white) + vic_test::count_pixels(h, color::black), 40U * 8U - 16U);
  CHECK(vic_test::count_pixels(h, color::white) > 0U);     // signs and the "0"
  event_count_type cnt = { 0, 0, 0, 0 };
  sb.set_event_handler(count_event, &cnt);

  // plus / minus taps, long tap is 10 steps, the value cell taps do nothing
  CHECK(widget::base::event({ 36, 4 }, widget::event_tap) == &sb);
  CHECK_EQ(sb.get_value(), 5);
  CHECK_EQ(cnt.tap, 1);
  widget::base::event({ 36, 4 }, widget::event_long_tap);
  CHECK_EQ(sb.get_value(), 55);
  widget::base::event({ 3, 4 }, widget::event_tap);
  CHECK_EQ(sb.get_value(), 50);
  widget::base::event({ 20, 4 }, widget::event_tap);
  CHECK_EQ(sb.get_value(), 50);
  // clamping
  widget::base::event({ 36, 4 }, widget::event_long_tap);
  CHECK_EQ(sb.get_value(), 100);
  widget::base::event({ 36, 4 }, widget::event_tap);
  CHECK_EQ(sb.get_value(), 100);
  sb.set_step(50);
  widget::base::event({ 3, 4 }, widget::event_long_tap);
  CHECK_EQ(sb.get_value(), 0);
  sb.set_range(10, 20);
  CHECK_EQ(sb.get_value(), 10);
  // the value is rendered with decimals
  const widget::spinbox::config_type dcfg = { { 0, 0, 40, 8 }, 0U, &test_font, 0, 1000, 25, 1, color::white, color::black, color::gray, color::none };
  head::memory<40, 10> d;
  widget::spinbox sd(d, dcfg);
  sd.init();
  sd.set_value(275);
  CHECK(vic_test::count_pixels(d, color::white) > vic_test::count_pixels(h, color::white));   // "27.5" is longer than "10"
}


TEST_CASE(widget_button_icon)
{
  head::memory<24, 16> h;
  static const char* xpm[] = { "4 2 2 1", "a c #FF0000", "  c None", "aaaa", " aa " };
  // 14 pixel high: icon (2) + gap (2) + caption (8) stacked and centered
  const widget::button::config_type cfg = { { 0, 0, 24, 14 }, 0U, &test_font, "A",
                                            color::white, color::gray, color::blue, color::none, xpm, color::green };
  widget::button ib(h, cfg);
  ib.init();
  // icon (6 red pixels) and caption on the gray button
  CHECK_EQ(vic_test::count_pixels(h, color::red), 6U);
  CHECK(vic_test::count_pixels(h, color::white) > 0U);
  CHECK(vic_test::count_pixels(h, color::gray) > 0U);
  event_count_type cnt = { 0, 0, 0, 0 };
  ib.set_event_handler(count_event, &cnt);

  // the inner icon widget is transparent for events, the button receives them (also on the icon pixels)
  CHECK(widget::base::event({ 11, 0 }, widget::event_down) == &ib);
  CHECK(ib.is_pressed());
  CHECK(vic_test::count_pixels(h, color::blue) > 0U);
  CHECK_EQ(vic_test::count_pixels(h, color::red), 6U);      // the icon is drawn again on the pressed button
  CHECK(widget::base::event({ 11, 0 }, widget::event_up) == &ib);
  CHECK(!ib.is_pressed());
  widget::base::event({ 5, 5 }, widget::event_tap);
  CHECK_EQ(cnt.tap, 1);
  // active look
  ib.set_active(true);
  CHECK(ib.is_active());
  CHECK(vic_test::count_pixels(h, color::green) > 0U);
  CHECK_EQ(vic_test::count_pixels(h, color::gray), 0U);
  ib.set_active(false);
  CHECK_EQ(vic_test::count_pixels(h, color::green), 0U);
}


TEST_CASE(widget_compass)
{
  head::memory<40, 40> h;
  const widget::compass::config_type cfg = { { 20, 20 }, 16U, nullptr, color::black, color::gray, color::white, color::yellow, color::red };
  widget::compass cp(h, cfg);
  cp.init();
  CHECK_EQ(cp.get_heading(), 0);
  // disc, ring, pointer and ticks
  CHECK_EQ(h.pixel({ 20, 20 }), color::red);     // center dot
  CHECK_EQ(h.pixel({ 20, 4 }), color::red);      // pointer
  CHECK_EQ(h.pixel({ 36, 20 }), color::gray);    // ring
  CHECK_EQ(h.pixel({ 31, 20 }), color::white);   // the east tick (90 degree, 4 pixel long) reaches radius 11
  CHECK_EQ(h.pixel({ 20, 12 }), color::black);   // inside
  const std::size_t ticks = vic_test::count_pixels(h, color::white);
  CHECK(ticks > 0U);
  CHECK_EQ(h.present_count(), 1U);

  // heading 180: the rose turned by half, the tick pattern is the same (every 10 degree), the picture differs
  head::memory<40, 40> r;
  widget::compass cr(r, cfg);
  cr.init();
  cr.set_heading(180);
  CHECK_EQ(cr.get_heading(), 180);
  CHECK_EQ(vic_test::count_pixels(r, color::white), ticks);
  CHECK_EQ(r.pixel({ 20, 4 }), color::red);
  // heading 60: the 150 degree tick (2 pixel) is at the east, it doesn't reach radius 11
  cr.set_heading(60);
  CHECK_EQ(r.pixel({ 31, 20 }), color::black);
  CHECK_EQ(r.pixel({ 33, 20 }), color::white);
  // normalization
  cr.set_heading(-90);
  CHECK_EQ(cr.get_heading(), 270);
  cr.set_heading(725);
  CHECK_EQ(cr.get_heading(), 5);
  // no redraw without change
  r.reset_counters();
  cr.set_heading(5);
  CHECK_EQ(r.present_count(), 0U);
  CHECK(cr.find({ 20, 30 }) == &cr);
  CHECK(cr.find({ 38, 38 }) == nullptr);
}



///////////////////////////////////////////////////////////////////////////////
// V U   M E T E R
//

TEST_CASE(widget_vumeter_segments)
{
  // one color, five segments of 3 pixel with one pixel gap, unlit segments are dimmed
  head_type h;
  static const color::value_type colors[] = { color::green };
  const color::value_type dimmed = color::dim(color::green, 64U);
  const vic_test::palette pal = { { { 'G', color::green }, { 'd', dimmed } }, 2U, color::none };
  const widget::vumeter::config_type cfg = { { 2, 1 }, 19U, 3U, widget::vumeter::left_to_right, 5U, 1U, 0, 100, colors, 1U, false, 64U, color::none };
  widget::vumeter vu(h, cfg);
  vu.init();
  CHECK_EQ(vu.get_value(), 0);
  CHECK_RASTER(h, pal,
    "........................",
    "..ddd.ddd.ddd.ddd.ddd...",
    "..ddd.ddd.ddd.ddd.ddd...",
    "..ddd.ddd.ddd.ddd.ddd...",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................");
  CHECK_EQ(h.present_count(), 1U);

  vu.set_value(60);
  CHECK_EQ(vu.get_value(), 60);
  CHECK_RASTER(h, pal,
    "........................",
    "..GGG.GGG.GGG.ddd.ddd...",
    "..GGG.GGG.GGG.ddd.ddd...",
    "..GGG.GGG.GGG.ddd.ddd...",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................");
  CHECK_EQ(h.present_count(), 2U);

  // out of range values are clamped
  vu.set_value(150);
  CHECK_EQ(vu.get_value(), 100);
  CHECK_EQ(vic_test::count_pixels(h, color::green), 45U);
  CHECK_EQ(vic_test::count_pixels(h, dimmed), 0U);
  vu.set_value(-5);
  CHECK_EQ(vu.get_value(), 0);
  CHECK_EQ(vic_test::count_pixels(h, color::green), 0U);
  CHECK_EQ(vic_test::count_pixels(h, dimmed), 45U);

  // nothing is drawn if no segment changes, the value is taken
  h.reset_counters();
  vu.set_value(5);
  CHECK_EQ(vu.get_value(), 5);
  CHECK_EQ(h.present_count(), 0U);
  CHECK_EQ(h.pixel_set_count(), 0U);
  // only the changed segment is drawn
  vu.set_value(20);
  CHECK_EQ(h.pixel_set_count(), 9U);

  // a new range resets the value
  vu.set_range(0, 10);
  CHECK_EQ(vu.get_value(), 0);
  vu.set_value(10);
  CHECK_EQ(vic_test::count_pixels(h, color::green), 45U);

  CHECK(vu.find({ 2, 1 }) == &vu);
  CHECK(vu.find({ 21, 1 }) == nullptr);
}


TEST_CASE(widget_vumeter_hard_zones)
{
  // four colors on eight segments: two segments per color (off_lum 255 shows the colors of the unlit segments)
  head::memory<24, 2> h;
  static const color::value_type colors[] = { color::red, color::green, color::blue, color::white };
  widget::vumeter::config_type cfg = { { 0, 0 }, 24U, 2U, widget::vumeter::left_to_right, 8U, 0U, 0, 100, colors, 4U, false, 255U, color::none };
  widget::vumeter vu(h, cfg);
  vu.init();
  CHECK_RASTER(h, vic_test::PAL_RG,
    "RRRRRRGGGGGGBBBBBBWWWWWW",
    "RRRRRRGGGGGGBBBBBBWWWWWW");

  // a repeated color widens its zone
  head::memory<24, 2> w;
  static const color::value_type wide[] = { color::red, color::red, color::red, color::green };
  cfg.colors = wide;
  widget::vumeter vw(w, cfg);
  vw.init();
  CHECK_RASTER(w, vic_test::PAL_RG,
    "RRRRRRRRRRRRRRRRRRGGGGGG",
    "RRRRRRRRRRRRRRRRRRGGGGGG");

  // no colors: nothing is drawn
  head::memory<24, 2> n;
  cfg.colors = nullptr;
  widget::vumeter vn(n, cfg);
  vn.init();
  vn.set_value(100);
  CHECK_EQ(vic_test::count_pixels_not(n, color::none), 0U);
}


TEST_CASE(widget_vumeter_gradient)
{
  // three colors on five segments (4 pixel each): the first, the middle and the last segment hit the stops
  head::memory<20, 1> h;
  static const color::value_type colors[] = { color::red, color::green, color::blue };
  widget::vumeter::config_type cfg = { { 0, 0 }, 20U, 1U, widget::vumeter::left_to_right, 5U, 0U, 0, 100, colors, 3U, true, 255U, color::none };
  widget::vumeter vu(h, cfg);
  vu.init();
  CHECK_EQ(h.pixel({ 0, 0 }),  color::red);
  CHECK_EQ(h.pixel({ 8, 0 }),  color::green);
  CHECK_EQ(h.pixel({ 19, 0 }), color::blue);
  // the segments between are blends of their two neighbour stops
  const color::value_type rg = h.pixel({ 4, 0 }), gb = h.pixel({ 12, 0 });
  CHECK((color::get_red(rg) > 0U) && (color::get_green(rg) > 0U) && (color::get_blue(rg) == 0U));
  CHECK((color::get_red(gb) == 0U) && (color::get_green(gb) > 0U) && (color::get_blue(gb) > 0U));

  // two colors: start and end are exact, the red falls and the blue rises from segment to segment
  head::memory<20, 1> t;
  static const color::value_type two[] = { color::red, color::blue };
  cfg.colors      = two;
  cfg.color_count = 2U;
  widget::vumeter vt(t, cfg);
  vt.init();
  CHECK_EQ(t.pixel({ 0, 0 }),  color::red);
  CHECK_EQ(t.pixel({ 19, 0 }), color::blue);
  for (std::int16_t x = 4; x < 20; x = static_cast<std::int16_t>(x + 4)) {
    CHECK(color::get_red(t.pixel({ x, 0 }))  < color::get_red(t.pixel({ static_cast<std::int16_t>(x - 4), 0 })));
    CHECK(color::get_blue(t.pixel({ x, 0 })) > color::get_blue(t.pixel({ static_cast<std::int16_t>(x - 4), 0 })));
  }

  // the same three colors without gradient are hard zones
  head::memory<24, 1> z;
  const widget::vumeter::config_type zcfg = { { 0, 0 }, 24U, 1U, widget::vumeter::left_to_right, 6U, 0U, 0, 100, colors, 3U, false, 255U, color::none };
  widget::vumeter vz(z, zcfg);
  vz.init();
  CHECK_RASTER(z, vic_test::PAL_RG, "RRRRRRRRGGGGGGGGBBBBBBBB");

  // a single segment works in gradient mode
  head::memory<4, 1> s;
  const widget::vumeter::config_type scfg = { { 0, 0 }, 4U, 1U, widget::vumeter::left_to_right, 1U, 0U, 0, 100, colors, 3U, true, 255U, color::none };
  widget::vumeter vs(s, scfg);
  vs.init();
  CHECK_RASTER(s, vic_test::PAL_RG, "RRRR");
}


TEST_CASE(widget_vumeter_delta_equals_redraw)
{
  static const color::value_type colors[] = { color::red, color::green, color::blue };
  for (int o = 0; o < 4; ++o) {
    for (int gradient = 0; gradient < 2; ++gradient) {
      // four segments: 4 pixel long (horizontal) or 1 pixel long (vertical) with one pixel gap
      const bool horizontal = o < 2;
      const widget::vumeter::config_type cfg = { { 1, 1 }, static_cast<std::uint16_t>(horizontal ? 19U : 4U), static_cast<std::uint16_t>(horizontal ? 4U : 7U),
                                                 static_cast<widget::vumeter::orientation_type>(o), 4U, 1U, 0, 100, colors, 3U, gradient != 0, 64U, color::black };
      head_type a, b;
      widget::vumeter va(a, cfg);
      widget::vumeter vb(b, cfg);
      va.init();
      vb.init();
      va.set_value(80);
      va.set_value(30);
      va.set_value(55);
      vb.set_value(55);
      vb.redraw();
      CHECK_SAME_BUFFER(a, b);

      // one lit segment: it is at the start of the orientation and has the first color
      va.set_value(25);
      vb.set_value(25);
      vb.redraw();
      CHECK_SAME_BUFFER(a, b);
      CHECK_EQ(vic_test::count_pixels(a, color::red), horizontal ? 16U : 4U);
      const vertex_type first[4] = { { 1, 1 }, { 19, 1 }, { 1, 7 }, { 1, 1 } };
      const vertex_type gap[4]   = { { 5, 1 }, { 15, 1 }, { 1, 6 }, { 1, 2 } };
      CHECK_EQ(a.pixel(first[o]), color::red);
      CHECK_EQ(a.pixel(gap[o]),   color::black);
    }
  }
}


///////////////////////////////////////////////////////////////////////////////
// B A T T E R Y
//

namespace {

// W = frame, K = background, G = level, R = low level, Y = charging symbol
const vic_test::palette PAL_BAT = { { { 'W', color::white }, { 'K', color::black }, { 'G', color::green }, { 'R', color::red }, { 'Y', color::yellow } }, 5U, color::none };

// 20 x 7 battery (or 7 x 9 upright): terminal 1 x 3, level area 15 x 3 (or 3 x 4)
widget::battery::config_type battery_config(widget::battery::orientation_type o, std::uint8_t segments)
{
  const bool horizontal = (o == widget::battery::left_to_right) || (o == widget::battery::right_to_left);
  const widget::battery::config_type cfg = { { 1, static_cast<std::int16_t>(horizontal ? 1 : 0) }, static_cast<std::uint16_t>(horizontal ? 20U : 7U), static_cast<std::uint16_t>(horizontal ? 7U : 9U),
                                             o, segments, 20U, color::green, color::red, color::white, color::yellow, color::black };
  return cfg;
}

} // namespace


TEST_CASE(widget_battery_level)
{
  head_type h;
  widget::battery bat(h, battery_config(widget::battery::left_to_right, 0U));
  bat.init();
  CHECK_EQ(bat.get_level(), 0U);
  // empty: outline with cut corners, terminal on the right, background inside
  CHECK_RASTER(h, PAL_BAT,
    "........................",
    "..WWWWWWWWWWWWWWWWW.....",
    ".WKKKKKKKKKKKKKKKKKW....",
    ".WKKKKKKKKKKKKKKKKKWW...",
    ".WKKKKKKKKKKKKKKKKKWW...",
    ".WKKKKKKKKKKKKKKKKKWW...",
    ".WKKKKKKKKKKKKKKKKKW....",
    "..WWWWWWWWWWWWWWWWW.....",
    "........................",
    "........................");
  CHECK_EQ(h.present_count(), 1U);

  // half: 8 of 15 columns, one pixel clearance to the outline
  bat.set_level(50U);
  CHECK_EQ(bat.get_level(), 50U);
  CHECK_RASTER(h, PAL_BAT,
    "........................",
    "..WWWWWWWWWWWWWWWWW.....",
    ".WKKKKKKKKKKKKKKKKKW....",
    ".WKGGGGGGGGKKKKKKKKWW...",
    ".WKGGGGGGGGKKKKKKKKWW...",
    ".WKGGGGGGGGKKKKKKKKWW...",
    ".WKKKKKKKKKKKKKKKKKW....",
    "..WWWWWWWWWWWWWWWWW.....",
    "........................",
    "........................");
  CHECK_EQ(h.present_count(), 2U);

  // full, levels above 100 are clamped
  bat.set_level(100U);
  CHECK_EQ(vic_test::count_pixels(h, color::green), 45U);
  bat.set_level(200U);
  CHECK_EQ(bat.get_level(), 100U);
  CHECK_EQ(vic_test::count_pixels(h, color::green), 45U);

  // only 0 is empty, 1 % shows one column
  bat.set_level(21U);
  CHECK_EQ(vic_test::count_pixels(h, color::green), 12U);
  bat.set_level(0U);
  CHECK_EQ(vic_test::count_pixels(h, color::green), 0U);
  bat.set_level(1U);
  CHECK_EQ(vic_test::count_pixels(h, color::red), 3U);

  // the low color is used up to the threshold
  bat.set_level(20U);
  CHECK_EQ(vic_test::count_pixels(h, color::red), 9U);
  CHECK_EQ(vic_test::count_pixels(h, color::green), 0U);
  bat.set_level(21U);
  CHECK_EQ(vic_test::count_pixels(h, color::red), 0U);

  // a new level color
  bat.set_color(color::blue);
  CHECK_EQ(vic_test::count_pixels(h, color::blue), 12U);
  CHECK_EQ(vic_test::count_pixels(h, color::green), 0U);

  // no redraw without change, the frame was never touched
  h.reset_counters();
  bat.set_level(21U);
  bat.set_color(color::blue);
  bat.set_charging(false);
  CHECK_EQ(h.present_count(), 0U);
  CHECK_EQ(vic_test::count_pixels(h, color::white), 47U);
  CHECK(bat.find({ 20, 4 }) == &bat);
  CHECK(bat.find({ 21, 4 }) == nullptr);
}


TEST_CASE(widget_battery_orientations)
{
  // the terminal is at the full end, the level starts at the other end
  const vertex_type terminal[4] = { { 20, 4 }, {  1, 4 }, { 4, 0 }, { 4, 8 } };
  const vertex_type first[4]    = { {  3, 4 }, { 18, 4 }, { 4, 6 }, { 4, 2 } };
  const vertex_type last[4]     = { { 17, 4 }, {  4, 4 }, { 4, 3 }, { 4, 5 } };
  for (int o = 0; o < 4; ++o) {
    head_type h;
    widget::battery bat(h, battery_config(static_cast<widget::battery::orientation_type>(o), 0U));
    bat.init();
    CHECK_EQ(h.pixel(terminal[o]), color::white);
    CHECK_EQ(vic_test::count_pixels(h, color::white), o < 2 ? 47U : 25U);
    bat.set_level(21U);
    CHECK_EQ(h.pixel(first[o]), color::green);
    CHECK_EQ(h.pixel(last[o]),  color::black);
    bat.set_level(100U);
    CHECK_EQ(h.pixel(last[o]),  color::green);
    CHECK_EQ(vic_test::count_pixels(h, color::green), o < 2 ? 45U : 12U);
  }
}


TEST_CASE(widget_battery_segments_and_charging)
{
  // four blocks of 3 x 3 pixel with one pixel gap, any level shows the first block
  head_type h;
  widget::battery bat(h, battery_config(widget::battery::left_to_right, 4U));
  bat.init();
  CHECK_EQ(vic_test::count_pixels(h, color::red), 0U);
  bat.set_level(1U);
  CHECK_EQ(vic_test::count_pixels(h, color::red), 9U);
  bat.set_level(25U);
  CHECK_EQ(vic_test::count_pixels(h, color::green), 9U);
  bat.set_level(26U);
  CHECK_EQ(vic_test::count_pixels(h, color::green), 18U);
  bat.set_level(75U);
  CHECK_RASTER(h, PAL_BAT,
    "........................",
    "..WWWWWWWWWWWWWWWWW.....",
    ".WKKKKKKKKKKKKKKKKKW....",
    ".WKGGGKGGGKGGGKKKKKWW...",
    ".WKGGGKGGGKGGGKKKKKWW...",
    ".WKGGGKGGGKGGGKKKKKWW...",
    ".WKKKKKKKKKKKKKKKKKW....",
    "..WWWWWWWWWWWWWWWWW.....",
    "........................",
    "........................");
  bat.set_level(100U);
  CHECK_EQ(vic_test::count_pixels(h, color::green), 36U);

  // the charging symbol is drawn over the level in the middle of the body and vanishes again
  bat.set_charging();
  CHECK(bat.is_charging());
  CHECK_RASTER(h, PAL_BAT,
    "........................",
    "..WWWWWWWWWWWWWWWWW.....",
    ".WKKKKKKKKKKKKKKKKKW....",
    ".WKGGGKGGGKYGGKGGGKWW...",
    ".WKGGGKGGYYYGGKGGGKWW...",
    ".WKGGGKGGYKGGGKGGGKWW...",
    ".WKKKKKKKKKKKKKKKKKW....",
    "..WWWWWWWWWWWWWWWWW.....",
    "........................",
    "........................");
  bat.set_level(50U);
  CHECK(vic_test::count_pixels(h, color::yellow) > 0U);
  bat.set_charging(false);
  CHECK(!bat.is_charging());
  CHECK_EQ(vic_test::count_pixels(h, color::yellow), 0U);
  CHECK_EQ(vic_test::count_pixels(h, color::green), 18U);
}


TEST_CASE(widget_battery_delta)
{
  // only the changed part of the level is drawn: 15 columns of 3 pixel
  head_type h;
  widget::battery bat(h, battery_config(widget::battery::left_to_right, 0U));
  bat.init();
  bat.set_level(50U);                       // 8 columns
  h.reset_counters();
  bat.set_level(60U);                       // 9 columns: one new column
  CHECK_EQ(h.pixel_set_count(), 3U);
  CHECK_EQ(h.present_count(), 1U);
  h.reset_counters();
  bat.set_level(50U);                       // one column erased
  CHECK_EQ(h.pixel_set_count(), 3U);
  h.reset_counters();
  bat.set_level(48U);                       // still 8 columns: nothing to draw
  CHECK_EQ(bat.get_level(), 48U);
  CHECK_EQ(h.pixel_set_count(), 0U);
  CHECK_EQ(h.present_count(), 0U);
  // crossing the low level threshold draws the complete level in the new color
  bat.set_level(21U);                       // 4 columns
  h.reset_counters();
  bat.set_level(20U);                       // 3 columns in the low color, one erased
  CHECK_EQ(h.pixel_set_count(), 12U);
  CHECK_EQ(vic_test::count_pixels(h, color::red), 9U);
  CHECK_EQ(vic_test::count_pixels(h, color::green), 0U);
  // a new level color draws the level only, not if the low color is shown
  h.reset_counters();
  bat.set_color(color::blue);
  CHECK_EQ(h.pixel_set_count(), 0U);
  bat.set_level(40U);                       // 6 columns
  h.reset_counters();
  bat.set_color(color::green);
  CHECK_EQ(h.pixel_set_count(), 18U);
  // the charging symbol is drawn alone (5 pixel, the two triangles share one), a level change far away leaves it
  h.reset_counters();
  bat.set_charging();
  CHECK(h.pixel_set_count() <= 6U);
  CHECK_EQ(vic_test::count_pixels(h, color::yellow), 5U);
  bat.set_level(20U);                       // 3 columns
  h.reset_counters();
  bat.set_level(10U);                       // 2 columns
  CHECK_EQ(h.pixel_set_count(), 3U);
  CHECK_EQ(vic_test::count_pixels(h, color::yellow), 5U);
  // a level change below the symbol draws it again
  bat.set_level(60U);
  CHECK_EQ(vic_test::count_pixels(h, color::yellow), 5U);
  bat.set_level(40U);
  CHECK_EQ(vic_test::count_pixels(h, color::yellow), 5U);

  // blocks: a new block is drawn alone (with the gap in front of it)
  head_type s;
  widget::battery bs(s, battery_config(widget::battery::left_to_right, 4U));
  bs.init();
  bs.set_level(50U);
  s.reset_counters();
  bs.set_level(75U);
  CHECK_EQ(s.pixel_set_count(), 12U);
  s.reset_counters();
  bs.set_level(60U);                        // still three blocks
  CHECK_EQ(s.pixel_set_count(), 0U);
}


TEST_CASE(widget_battery_delta_equals_redraw)
{
  // the delta drawing must produce the same pixels as a full redraw
  const std::uint8_t levels[] = { 80U, 30U, 55U, 20U, 21U, 5U, 0U, 100U, 1U, 60U };
  for (int o = 0; o < 4; ++o) {
    for (std::uint8_t segments = 0U; segments <= 2U; segments = static_cast<std::uint8_t>(segments + 2U)) {
      head_type a, b;
      widget::battery ba(a, battery_config(static_cast<widget::battery::orientation_type>(o), segments));
      widget::battery bb(b, battery_config(static_cast<widget::battery::orientation_type>(o), segments));
      ba.init();
      bb.init();
      for (std::size_t n = 0U; n < sizeof(levels) / sizeof(levels[0]); ++n) {
        // the charging symbol and the level color change on the way
        ba.set_charging((n % 3U) == 1U);
        ba.set_color((n % 4U) == 2U ? color::blue : color::green);
        ba.set_level(levels[n]);
        bb.set_charging((n % 3U) == 1U);
        bb.set_color((n % 4U) == 2U ? color::blue : color::green);
        bb.set_level(levels[n]);
        bb.redraw();
        CHECK_SAME_BUFFER(a, b);
      }
    }
  }
}


///////////////////////////////////////////////////////////////////////////////
// signal

namespace {

typedef widget::signal signal_type;

// W = lit, D = not lit, K = background
const vic_test::palette PAL_SIG = { { { 'W', color::white }, { 'D', color::darkgray }, { 'K', color::black } }, 3U, color::none };

signal_type::config_type signal_config(signal_type::symbol_type symbol, std::uint16_t w, std::uint16_t h)
{
  const signal_type::config_type cfg = { { 1, 1 }, w, h, symbol, 4U, color::white, color::darkgray, color::black };
  return cfg;
}

} // namespace


TEST_CASE(widget_signal_bars)
{
  head_type h;
  signal_type sig(h, signal_config(signal_type::cell, 11U, 8U));
  sig.init();
  CHECK_EQ(sig.get_level(), 0U);
  CHECK_EQ(sig.get_lit(), 0U);
  CHECK_EQ(vic_test::count_pixels(h, color::white), 0U);
  CHECK_EQ(h.present_count(), 1U);
  sig.set_level(50U);
  CHECK_EQ(sig.get_lit(), 2U);
  CHECK_RASTER(h, PAL_SIG,
    "........................",
    ".KKKKKKKKKDD............",
    ".KKKKKKKKKDD............",
    ".KKKKKKDDKDD............",
    ".KKKKKKDDKDD............",
    ".KKKWWKDDKDD............",
    ".KKKWWKDDKDD............",
    ".WWKWWKDDKDD............",
    ".WWKWWKDDKDD............",
    "........................");
  CHECK_EQ(h.present_count(), 2U);
}


TEST_CASE(widget_signal_level)
{
  head_type h;
  signal_type sig(h, signal_config(signal_type::cell, 11U, 8U));
  sig.init();
  // rounded up: any level above 0 lights the first element, only 100 % (above 75 %) all of them
  const struct { std::uint8_t level; std::uint8_t lit; } steps[] = { { 1U, 1U }, { 25U, 1U }, { 26U, 2U }, { 50U, 2U }, { 51U, 3U }, { 75U, 3U }, { 76U, 4U }, { 100U, 4U }, { 0U, 0U } };
  for (const auto& s : steps) {
    sig.set_level(s.level);
    CHECK_EQ(sig.get_lit(), s.lit);
    CHECK_EQ(vic_test::count_pixels(h, color::white), static_cast<std::size_t>(2 * (s.lit * (s.lit + 1))));   // 2 wide, 2, 4, 6, 8 high
  }
  sig.set_level(200U);
  CHECK_EQ(sig.get_level(), 100U);

  // the same number of elements draws nothing, one more only this one
  sig.set_level(60U);
  h.reset_counters();
  sig.set_level(75U);
  CHECK_EQ(sig.get_level(), 75U);
  CHECK_EQ(h.pixel_set_count(), 0U);
  CHECK_EQ(h.present_count(), 0U);
  sig.set_level(80U);
  CHECK_EQ(h.pixel_set_count(), 16U);
}


TEST_CASE(widget_signal_fan)
{
  // the fan stays in its box, is symmetric to the middle column and shows each element
  const struct { std::uint16_t w; std::uint16_t h; } sizes[] = { { 13U, 8U }, { 21U, 8U }, { 9U, 8U }, { 11U, 6U } };
  for (const auto& z : sizes) {
    head_type h;
    signal_type::config_type cfg = signal_config(signal_type::wifi, z.w, z.h);
    cfg.color_bg = color::none;
    signal_type sig(h, cfg);
    sig.init();
    std::size_t last = 0U;
    for (std::uint8_t n = 1U; n <= 4U; ++n) {
      sig.set_level(static_cast<std::uint8_t>(n * 25U));
      const std::size_t lit = vic_test::count_pixels(h, color::white);
      CHECK(lit > last);
      last = lit;
    }
    CHECK_EQ(vic_test::count_pixels(h, color::darkgray), 0U);
    std::size_t inside = 0U;
    for (std::int16_t y = 1; y <= static_cast<std::int16_t>(z.h); ++y) {
      for (std::int16_t x = 0; x < static_cast<std::int16_t>(z.w); ++x) {
        const bool on = h.pixel({ static_cast<std::int16_t>(1 + x), y }) == color::white;
        inside += on ? 1U : 0U;
        CHECK_EQ(on, h.pixel({ static_cast<std::int16_t>(z.w - x), y }) == color::white);
      }
    }
    CHECK_EQ(inside, last);
  }
}


TEST_CASE(widget_signal_delta_equals_redraw)
{
  const std::uint8_t levels[] = { 100U, 30U, 80U, 0U, 1U, 60U, 10U };
  for (unsigned variant = 0U; variant < 8U; ++variant) {
    signal_type::config_type cfg = signal_config((variant & 1U) ? signal_type::cell : signal_type::wifi, 13U, 8U);
    cfg.color_off = (variant & 2U) ? color::none : color::darkgray;
    head_type a;
    signal_type sig(a, cfg);
    sig.anti_aliasing_enable((variant & 4U) != 0U);
    sig.init();
    for (const std::uint8_t level : levels) {
      sig.set_level(level);
      head_type b;
      signal_type fresh(b, cfg);
      fresh.anti_aliasing_enable((variant & 4U) != 0U);
      fresh.set_level(level);
      fresh.redraw();
      std::size_t diff = 0U;
      for (std::int16_t y = 0; y < 10; ++y) {
        for (std::int16_t x = 0; x < 24; ++x) {
          diff += (a.pixel({ x, y }) != b.pixel({ x, y })) ? 1U : 0U;
        }
      }
      CHECK_EQ(diff, 0U);
    }
  }
}


TEST_CASE(widget_signal_color)
{
  // a new color draws the lit elements again
  head_type h;
  signal_type sig(h, signal_config(signal_type::cell, 11U, 8U));
  sig.init();
  sig.set_level(50U);
  sig.set_color(color::red);
  CHECK_EQ(vic_test::count_pixels(h, color::white), 0U);
  CHECK_EQ(vic_test::count_pixels(h, color::red), 12U);
}



namespace {

font::Montserrat_12_aa2 ti_font_12;
font::Orbitron_24_aa4   ti_font_24;

widget::editfield::config_type editfield_config(const font::font_type* f, std::uint8_t max_len, std::uint16_t mask)
{
  const widget::editfield::config_type cfg = { { 2, 2, 94, 28 }, f, max_len, mask, color::white, color::black, color::red, color::gray };
  return cfg;
}

} // namespace


TEST_CASE(widget_editfield_edit)
{
  head::memory<96, 30> h;
  widget::editfield ti(h, editfield_config(&test_font, 8U, 0U));
  ti.init();
  CHECK_EQ(ti.get_length(), 0U);
  CHECK_EQ(vic_test::count_pixels(h, color::red), 8U);       // cursor, font height
  CHECK(ti.insert('A'));
  CHECK(ti.insert('b'));
  CHECK(strcmp(ti.get_text(), "Ab") == 0);
  CHECK(vic_test::count_pixels(h, color::white) > 0U);
  CHECK(!ti.insert('\r'));                                       // control codes are left to the application
  CHECK(!ti.insert(0x7FU));
  CHECK(ti.insert(0xE4U));                                       // 'ä', two bytes
  CHECK_EQ(ti.get_length(), 4U);
  CHECK(ti.erase());                                        // deletes the whole char
  CHECK(strcmp(ti.get_text(), "Ab") == 0);

  // max_len in bytes, a two byte char doesn't fit into the last byte
  for (int i = 0; i < 10; ++i) {
    ti.insert('x');
  }
  CHECK_EQ(ti.get_length(), 8U);
  CHECK(!ti.insert('y'));
  ti.set_text("1234567");
  CHECK(!ti.insert(0xE4U));
  CHECK(ti.insert('8'));
  ti.set_text("1234567\xC3\xA4");                             // cut at the char boundary
  CHECK(strcmp(ti.get_text(), "1234567") == 0);

  // clear and backspace on the empty text
  ti.clear();
  CHECK_EQ(ti.get_length(), 0U);
  CHECK(!ti.erase());
  CHECK_EQ(vic_test::count_pixels(h, color::white), 0U);

  // cursor visibility
  h.reset_counters();
  ti.show_cursor(false);
  CHECK(!ti.is_cursor_shown());
  CHECK_EQ(vic_test::count_pixels(h, color::red), 0U);
  CHECK(h.pixel_set_count() <= 24U);                          // one column of the text area
  ti.show_cursor(true);
  CHECK_EQ(vic_test::count_pixels(h, color::red), 8U);
}


TEST_CASE(widget_editfield_mask)
{
  // a masked text looks like the same number of mask chars
  head::memory<96, 30> a, b;
  widget::editfield ta(a, editfield_config(&test_font, 0U, '*'));
  widget::editfield tb(b, editfield_config(&test_font, 0U, 0U));
  ta.init();
  tb.init();
  ta.insert('1'); ta.insert(0xE4U); ta.insert('3');
  tb.set_text("***");
  CHECK_SAME_BUFFER(a, b);
  CHECK(strcmp(ta.get_text(), "1\xC3\xA4" "3") == 0);
  ta.erase();
  tb.erase();
  CHECK_SAME_BUFFER(a, b);
}


TEST_CASE(widget_editfield_mask_dot)
{
  // MASK_DOT draws one dot per char, centered on the cursor line, the same for every text of the same length
  const font::font_type* fonts[] = { &test_font, &ti_font_12, &ti_font_24 };
  for (std::size_t f = 0U; f < sizeof(fonts) / sizeof(fonts[0]); ++f) {
    head::memory<96, 30> a, b;
    widget::editfield ta(a, editfield_config(fonts[f], 0U, widget::editfield::MASK_DOT));
    widget::editfield tb(b, editfield_config(fonts[f], 0U, widget::editfield::MASK_DOT));
    ta.init();
    tb.init();
    ta.insert('1'); ta.insert(0xE4U); ta.insert('3');
    tb.set_text("*j*");
    CHECK_SAME_BUFFER(a, b);                                   // delta equals redraw, the text does not matter
    CHECK(strcmp(ta.get_text(), "1\xC3\xA4" "3") == 0);

    // the dots: three separate groups of columns, vertically centered on the cursor
    std::int16_t top = 30, bottom = -1, ctop = 30, cbottom = -1, groups = 0;
    bool last = false;
    for (std::int16_t x = 3; x < 93; ++x) {
      bool any = false;
      for (std::int16_t y = 3; y < 27; ++y) {
        const color::value_type c = a.pixel({ x, y });
        if (c == color::white) {
          any = true;
          if (y < top) { top = y; }
          if (y > bottom) { bottom = y; }
        }
        if (c == color::red) {
          if (y < ctop) { ctop = y; }
          if (y > cbottom) { cbottom = y; }
        }
      }
      if (any && !last) { ++groups; }
      last = any;
    }
    CHECK_EQ(groups, 3);
    CHECK(top + bottom - (ctop + cbottom) <= 1);
    CHECK(top + bottom - (ctop + cbottom) >= -1);

    ta.erase();
    tb.erase();
    CHECK_SAME_BUFFER(a, b);
  }
}


TEST_CASE(widget_editfield_delta_equals_redraw)
{
  // typing and deleting must produce the same pixels as a full redraw, also with anti aliased
  // fonts whose chars reach into their neighbors and when the text scrolls
  const font::font_type* fonts[] = { &test_font, &ti_font_12, &ti_font_24 };
  const char* typed = "Wjf.yj_AVfij/T|y WMWMW";
  for (std::size_t f = 0U; f < sizeof(fonts) / sizeof(fonts[0]); ++f) {
    head::memory<96, 30> a, b;
    widget::editfield ta(a, editfield_config(fonts[f], 0U, 0U));
    widget::editfield tb(b, editfield_config(fonts[f], 0U, 0U));
    ta.init();
    tb.init();
    bool scrolled = false;
    // type, then delete everything again
    for (std::size_t n = 0U; typed[n] != 0; ++n) {
      a.reset_counters();
      ta.insert(static_cast<std::uint16_t>(typed[n]));
      scrolled = scrolled || (a.pixel_set_count() >= 86U * 24U);   // the whole text area
      tb.set_text(ta.get_text());
      CHECK_SAME_BUFFER(a, b);
    }
    CHECK(scrolled);
    while (ta.erase()) {
      tb.set_text(ta.get_text());
      CHECK_SAME_BUFFER(a, b);
    }
    CHECK_EQ(ta.get_length(), 0U);
  }

  // a key repaints only a strip around the new char, not the whole field
  head::memory<96, 30> h;
  widget::editfield ti(h, editfield_config(&test_font, 0U, 0U));
  ti.init();
  ti.insert('a');
  h.reset_counters();
  ti.insert('b');
  CHECK(h.pixel_set_count() > 0U);
  CHECK(h.pixel_set_count() <= (6U + 1U + 2U * 3U) * 24U + 2U * 6U * 8U + 8U);   // strip of char, cursor and margins, two chars, cursor
}


TEST_CASE(widget_editfield_cursor)
{
  head::memory<96, 30> h;
  widget::editfield ti(h, editfield_config(&test_font, 0U, 0U));
  ti.init();
  ti.set_text("a\xC3\xA4" "c");                         // "a\xC3\xA4" "c", 3 chars, 4 bytes
  CHECK_EQ(ti.get_cursor(), 3U);
  ti.set_cursor(1U);
  CHECK_EQ(ti.get_cursor(), 1U);
  CHECK(ti.insert('X'));                                 // insert in the middle
  CHECK(strcmp(ti.get_text(), "aX\xC3\xA4" "c") == 0);
  CHECK_EQ(ti.get_cursor(), 2U);
  ti.set_cursor(3U);
  CHECK(ti.erase());                                     // deletes the whole two byte char before the cursor
  CHECK(strcmp(ti.get_text(), "aXc") == 0);
  CHECK_EQ(ti.get_cursor(), 2U);
  ti.set_cursor(0U);
  CHECK(!ti.erase());                                    // nothing before the cursor
  ti.set_cursor(99U);                                    // after the end is the end
  CHECK_EQ(ti.get_cursor(), 3U);

  // the cursor is drawn at its position, one bar of the font height
  std::int16_t col[4];
  for (std::size_t pos = 0U; pos < 4U; ++pos) {
    ti.set_cursor(pos);
    CHECK_EQ(vic_test::count_pixels(h, color::red), 8U);
    col[pos] = -1;
    for (std::int16_t x = 0; x < 96; ++x) {
      if (h.pixel({ x, 14 }) == color::red) { col[pos] = x; }
    }
  }
  CHECK((col[0] >= 0) && (col[0] < col[1]) && (col[1] < col[2]) && (col[2] < col[3]));
  // a tap selects the closest char boundary
  for (std::size_t pos = 0U; pos < 4U; ++pos) {
    CHECK_EQ(ti.cursor_at({ static_cast<std::int16_t>(col[pos] + 1), 10 }), pos);
  }
  CHECK_EQ(ti.cursor_at({ 90, 10 }), 3U);

  // moving the cursor repaints only the two cursor columns (background and glyph pixels in them)
  h.reset_counters();
  ti.set_cursor(1U);
  CHECK(h.pixel_set_count() > 0U);
  CHECK(h.pixel_set_count() <= 2U * (24U + 8U));
}


TEST_CASE(widget_editfield_cursor_delta_equals_redraw)
{
  // editing in the middle, cursor moves and scrolling equal a full redraw, the cursor stays visible
  // b gets the same calls as a and a redraw after each
  const font::font_type* fonts[] = { &test_font, &ti_font_12, &ti_font_24 };
  for (std::size_t f = 0U; f < sizeof(fonts) / sizeof(fonts[0]); ++f) {
    head::memory<96, 30> a, b;
    widget::editfield ta(a, editfield_config(fonts[f], 0U, 0U));
    widget::editfield tb(b, editfield_config(fonts[f], 0U, 0U));
    ta.init();
    tb.init();
    ta.set_text("Wjf.yj_AVfij/T|y WMWMW");
    tb.set_text("Wjf.yj_AVfij/T|y WMWMW");
    // walk to the start, insert there, walk back to the end, delete and insert in the middle
    std::size_t steps = 0U;
    for (int phase = 0; phase < 4; ++phase) {
      for (int i = 0; i < 30; ++i) {
        switch (phase) {
          case 0 : ta.set_cursor(ta.get_cursor() - (ta.get_cursor() > 0U ? 1U : 0U)); tb.set_cursor(tb.get_cursor() - (tb.get_cursor() > 0U ? 1U : 0U)); break;
          case 1 : if (i < 3) { ta.insert('M'); tb.insert('M'); } break;
          case 2 : ta.set_cursor(ta.get_cursor() + 1U); tb.set_cursor(tb.get_cursor() + 1U); break;
          default: if (i < 8) { ta.set_cursor(14U - static_cast<std::size_t>(i)); tb.set_cursor(14U - static_cast<std::size_t>(i)); ta.erase(); tb.erase(); }
                   else if (i < 10) { ta.insert(0xE4U); tb.insert(0xE4U); }
                   break;
        }
        tb.redraw();
        CHECK_SAME_BUFFER(a, b);
        CHECK(vic_test::count_pixels(a, color::red) > 0U);   // the cursor is visible
        ++steps;
      }
      if (phase == 0) {
        CHECK_EQ(ta.cursor_at({ 4, 14 }), 0U);               // scrolled back to the start
      }
    }
    CHECK_EQ(steps, 120U);
  }
}

namespace {

typedef widget::keyboard kb_type;

kb_type::config_type keyboard_config(const kb_type::layout_type* const* layouts, std::uint8_t count, rect_type rect)
{
  const kb_type::config_type cfg = { rect, 0U, 0U, &test_font, layouts, count,
                                     color::white, color::white, color::gray, color::darkgray, color::red, color::black, color::none };
  return cfg;
}

void tap(vertex_type v, widget::event_type ev = widget::event_tap)
{
  widget::base::event(v, widget::event_down);
  widget::base::event(v, widget::event_up);
  widget::base::event(v, ev);
}

} // namespace


TEST_CASE(widget_keyboard_numeric)
{
  // 3 x 4 keys of 10 x 10 pixel
  head::memory<96, 30> t;
  widget::editfield ti(t, editfield_config(&test_font, 0U, 0U));   // on its own head, below the keyboard in the chain
  head::memory<30, 40> h;
  const kb_type::layout_type* layouts[] = { &kb_type::layout_numeric() };
  kb_type kb(h, keyboard_config(layouts, 1U, { 0, 0, 30, 40 }));
  kb.init();
  CHECK_EQ(kb.get_key(), kb_type::KEY_NONE);
  CHECK(vic_test::count_pixels(h, color::gray) > 0U);        // digit keys
  CHECK(vic_test::count_pixels(h, color::darkgray) > 0U);    // backspace and enter
  event_count_type cnt = { 0, 0, 0, 0 };
  kb.set_event_handler(count_event, &cnt);

  // without target only get_key() reports the keys
  tap({ 5, 5 });
  CHECK_EQ(kb.get_key(), '1');
  CHECK_EQ(cnt.tap, 1);
  CHECK_EQ(cnt.down, 1);
  CHECK_EQ(cnt.up, 1);

  // typing into the editfield through an editor, the editor is the handler of the keyboard
  const widget::editor::config_type ed_cfg = { &kb, &ti };
  widget::editor ed(t, ed_cfg);
  event_count_type ecnt = { 0, 0, 0, 0 };
  ed.set_event_handler(count_event, &ecnt);
  tap({ 5, 5 });
  tap({ 29, 29 });
  tap({ 10, 30 });
  CHECK(strcmp(ti.get_text(), "190") == 0);
  CHECK_EQ(kb.get_key(), '0');
  tap({ 5, 35 });
  CHECK_EQ(kb.get_key(), kb_type::KEY_BACKSPACE);
  CHECK(strcmp(ti.get_text(), "19") == 0);
  tap({ 25, 35 });
  CHECK_EQ(kb.get_key(), kb_type::KEY_ENTER);
  CHECK(strcmp(ti.get_text(), "19") == 0);
  CHECK_EQ(ecnt.tap, 1);                                     // accepted
  tap({ 5, 35 }, widget::event_long_tap);                    // long tap on backspace clears
  CHECK_EQ(ti.get_length(), 0U);

  // down presses only the key below, up releases it
  h.reset_counters();
  widget::base::event({ 15, 15 }, widget::event_down);
  CHECK(vic_test::count_pixels(h, color::red) > 50U);       // the key without the pixels of '5'
  CHECK(vic_test::count_pixels(h, color::red) < 100U);
  CHECK(h.pixel_set_count() <= 100U + 48U);
  widget::base::event({ 15, 15 }, widget::event_up);
  CHECK_EQ(vic_test::count_pixels(h, color::red), 0U);
}


TEST_CASE(widget_keyboard_wide_keys_and_switch)
{
  // qwerty: 10 units of 10 pixel, 4 rows of 10 pixel
  head::memory<100, 40> h;
  const kb_type::layout_type* layouts[] = { &kb_type::layout_qwerty(), &kb_type::layout_symbols() };
  kb_type kb(h, keyboard_config(layouts, 2U, { 0, 0, 100, 40 }));
  kb.init();
  tap({ 5, 5 });
  CHECK_EQ(kb.get_key(), 'q');
  tap({ 6, 15 });                                            // the shorter rows are centered
  CHECK_EQ(kb.get_key(), 'a');
  tap({ 2, 15 });                                            // beside the row: no key
  CHECK_EQ(kb.get_key(), 'a');
  tap({ 20, 35 });                                           // cancel, cursor left, space 2 units, cursor right
  CHECK_EQ(kb.get_key(), kb_type::KEY_CANCEL);
  tap({ 39, 35 });
  CHECK_EQ(kb.get_key(), kb_type::KEY_LEFT);
  tap({ 40, 35 });
  CHECK_EQ(kb.get_key(), ' ');
  tap({ 59, 35 });
  CHECK_EQ(kb.get_key(), ' ');
  tap({ 60, 35 });
  CHECK_EQ(kb.get_key(), kb_type::KEY_RIGHT);
  tap({ 70, 35 });
  CHECK_EQ(kb.get_key(), '.');
  tap({ 80, 35 });                                           // enter, two units
  CHECK_EQ(kb.get_key(), kb_type::KEY_ENTER);
  tap({ 99, 35 });
  CHECK_EQ(kb.get_key(), kb_type::KEY_ENTER);

  // the switch key cycles through the layouts
  CHECK_EQ(kb.get_layout(), 0U);
  tap({ 19, 35 });
  CHECK_EQ(kb.get_key(), kb_type::KEY_SWITCH);
  CHECK_EQ(kb.get_layout(), 1U);
  tap({ 5, 5 });
  CHECK_EQ(kb.get_key(), '1');
  tap({ 0, 35 });
  CHECK_EQ(kb.get_layout(), 0U);
}


TEST_CASE(widget_keyboard_half_units)
{
  // qwerty, 10 units of 10 pixel: shift and backspace are one and a half units wide, z is below s
  head::memory<100, 40> h;
  const kb_type::layout_type* layouts[] = { &kb_type::layout_qwerty(), &kb_type::layout_qwertz() };
  kb_type kb(h, keyboard_config(layouts, 2U, { 0, 0, 100, 40 }));
  kb.init();
  tap({ 14, 25 });
  CHECK_EQ(kb.get_key(), kb_type::KEY_SHIFT);
  tap({ 14, 25 });
  tap({ 16, 25 });
  CHECK_EQ(kb.get_key(), 'z');
  tap({ 84, 25 });
  CHECK_EQ(kb.get_key(), 'm');
  tap({ 86, 25 });
  CHECK_EQ(kb.get_key(), kb_type::KEY_BACKSPACE);

  // qwertz, 11 units of 10 pixel: shift from 0 to 15, a gap to 20, y below d (20 to 30)
  head::memory<110, 40> h2;
  const kb_type::layout_type* layouts2[] = { &kb_type::layout_qwertz() };
  kb_type kb2(h2, keyboard_config(layouts2, 1U, { 0, 0, 110, 40 }));
  kb.event_enable(false);
  kb2.init();
  tap({ 21, 15 });
  CHECK_EQ(kb2.get_key(), 'd');
  tap({ 1, 25 });
  CHECK_EQ(kb2.get_key(), kb_type::KEY_SHIFT);
  tap({ 14, 25 });
  CHECK_EQ(kb2.get_key(), kb_type::KEY_SHIFT);
  tap({ 17, 25 });                                           // the gap: no key
  CHECK_EQ(kb2.get_key(), kb_type::KEY_SHIFT);
  tap({ 21, 25 });
  CHECK_EQ(kb2.get_key(), 'y');
  tap({ 105, 25 });
  CHECK_EQ(kb2.get_key(), kb_type::KEY_BACKSPACE);
}


TEST_CASE(widget_keyboard_shift)
{
  // qwertz: 11 units of 10 pixel
  head::memory<96, 30> t;
  widget::editfield ti(t, editfield_config(&test_font, 0U, 0U));
  head::memory<110, 40> h;
  const kb_type::layout_type* layouts[] = { &kb_type::layout_qwertz() };
  kb_type kb(h, keyboard_config(layouts, 1U, { 0, 0, 110, 40 }));
  kb.init();
  const widget::editor::config_type ed_cfg = { &kb, &ti };
  widget::editor ed(t, ed_cfg);
  const vertex_type key_shift = { 10, 25 }, key_q = { 5, 5 }, key_ue = { 105, 5 }, key_ss = { 95, 25 };

  tap(key_ue);
  CHECK_EQ(kb.get_key(), 0xFCU);                              // ü
  tap(key_shift);                                            // one-shot shift
  CHECK(kb.get_shift());
  tap(key_ue);
  CHECK_EQ(kb.get_key(), 0xDCU);                              // Ü
  CHECK(!kb.get_shift());
  tap(key_q);
  tap(key_shift, widget::event_long_tap);                    // caps lock
  tap(key_q);
  tap(key_ss);                                               // ß has no upper case here
  tap(key_q);
  CHECK(kb.get_shift());
  tap(key_shift);                                            // release
  CHECK(!kb.get_shift());
  tap(key_q);
  CHECK(strcmp(ti.get_text(), "\xC3\xBC\xC3\x9C" "qQ\xC3\x9FQq") == 0);
}


TEST_CASE(widget_keyboard_shift_delta_equals_redraw)
{
  // shift draws only the letter keys and the shift key, with the same result as a redraw
  head::memory<110, 40> a, b;
  const kb_type::layout_type* layouts[] = { &kb_type::layout_qwertz() };
  kb_type ka(a, keyboard_config(layouts, 1U, { 0, 0, 110, 40 }));
  kb_type kb(b, keyboard_config(layouts, 1U, { 0, 0, 110, 40 }));
  ka.init();
  kb.init();
  const std::size_t full = a.pixel_set_count();
  for (int s = 0; s < 3; ++s) {
    a.reset_counters();
    ka.set_shift(s != 1, s == 0);                            // caps lock, off, shift
    CHECK(a.pixel_set_count() < full);
    kb.set_shift(s != 1, s == 0);
    kb.redraw();
    CHECK_SAME_BUFFER(a, b);
  }
}



///////////////////////////////////////////////////////////////////////////////
// Q R   C O D E
//

namespace {

// reference matrices: equal to the ones of segno 1.6.6 with the same mask (segno pads with ISO/IEC 18004 7.4.10),
// decoded by zxing-cpp
// "01234567", version 1, ECC M, numeric mode, mask 0
const char* const QR_NUMERIC_1M[] = {
  "#######...###.#######",
  "#.....#.###...#.....#",
  "#.###.#..##...#.###.#",
  "#.###.#..#.##.#.###.#",
  "#.###.#.##.##.#.###.#",
  "#.....#....#..#.....#",
  "#######.#.#.#.#######",
  ".....................",
  "#.#.#.#...#.#...#..#.",
  "##.#....#.##.#.#...#.",
  "...##.###.##.###.###.",
  "##..##.#.#.###.##..#.",
  "..#..###.###.###....#",
  "........#.#...#....#.",
  "#######.....#...#...#",
  "#.....#...#...#..#.##",
  "#.###.#.###.#.#.###.#",
  "#.###.#..#.#.#.#.###.",
  "#.###.#.##.#.###..#.#",
  "#.....#....###.###...",
  "#######.#..#.###..#.#"
};

// "HELLO WORLD", version 1, ECC Q, alphanumeric mode, mask 0
const char* const QR_ALNUM_1Q[] = {
  "#######.##....#######",
  "#.....#.#..#..#.....#",
  "#.###.#.#..##.#.###.#",
  "#.###.#.#.....#.###.#",
  "#.###.#.#.#...#.###.#",
  "#.....#...#...#.....#",
  "#######.#.#.#.#######",
  "........#............",
  ".##.#.##....#.#.#####",
  ".#......####....#...#",
  "..##.###.##...#.##...",
  ".##.##.#..##.#.#.###.",
  "#...#.#.#.###.###.#.#",
  "........##.#..#...#.#",
  "#######.#.#....#.##..",
  "#.....#..#.##.##.#...",
  "#.###.#.#.#...#######",
  "#.###.#..#.#.#.#...#.",
  "#.###.#.#..#.###.#..#",
  "#.....#.#.####...#.##",
  "#######....#.###....#"
};

// "https://github.com/mpaland/vic", version 2, ECC L, byte mode, mask 6
const char* const QR_BYTE_2L[] = {
  "#######.###...#...#######",
  "#.....#..#...#..#.#.....#",
  "#.###.#..#..###...#.###.#",
  "#.###.#...#######.#.###.#",
  "#.###.#......##.#.#.###.#",
  "#.....#..#.####...#.....#",
  "#######.#.#.#.#.#.#######",
  "........##.#.#.#.........",
  "##.##.#..#....###.#.....#",
  ".#..##....##.###...#####.",
  "####..####.#...#.#.#.#..#",
  ".###....#.....##..##.####",
  ".#.#.######.#...#.##....#",
  "##.#......####.#.#..#..#.",
  "##...##...#.##.####.#####",
  "#.####.#.#....###.##.##.#",
  "#...#.#..#.###.######.##.",
  "........#.#.....#...#.##.",
  "#######...#####.#.#.#...#",
  "#.....#..#.#.#.##...#....",
  "#.###.#.#.###.#######..#.",
  "#.###.#.#..#.######....##",
  "#.###.#...##.....#..#####",
  "#.....#.#####..#.#.##.###",
  "#######.#..##...###..#..#"
};

// "a", version 1, ECC H, byte mode, mask 6
const char* const QR_BYTE_1H[] = {
  "#######..#..#.#######",
  "#.....#...##..#.....#",
  "#.###.#.#..##.#.###.#",
  "#.###.#.##....#.###.#",
  "#.###.#..###..#.###.#",
  "#.....#...###.#.....#",
  "#######.#.#.#.#######",
  ".........####........",
  "...##.##.#.#.....##..",
  "##..##..#.###.####..#",
  ".###.##.#.#....#.#..#",
  ".#..##.#.....####..#.",
  "#..######..#.########",
  "........####.##...##.",
  "#######.###......##..",
  "#.....#.....#.....###",
  "#.###.#.#.##..#.#.#.#",
  "#.###.#.##....###....",
  "#.###.#..##....###.##",
  "#.....#..###.#.#.#.##",
  "#######..#..#..##.#.."
};

typedef widget::qrcode<>   qr_type;
typedef widget::qrcode<40> qr40_type;

qr_type::config_type qr_config(rect_type rect, qr_type::ecc_type ecc, std::uint8_t quiet_zone)
{
  const qr_type::config_type cfg = { rect, ecc, quiet_zone, color::black, color::white };
  return cfg;
}

// true if the modules of the code are the reference rows
template<typename QR>
bool qr_same_modules(const QR& qr, const char* const* rows)
{
  for (std::uint8_t y = 0U; y < qr.get_size(); ++y) {
    for (std::uint8_t x = 0U; x < qr.get_size(); ++x) {
      if (qr.get_module(x, y) != (rows[y][x] == '#')) {
        return false;
      }
    }
  }
  return true;
}

template<typename QR>
std::size_t qr_dark_modules(const QR& qr)
{
  std::size_t n = 0U;
  for (std::uint8_t y = 0U; y < qr.get_size(); ++y) {
    for (std::uint8_t x = 0U; x < qr.get_size(); ++x) {
      n += qr.get_module(x, y) ? 1U : 0U;
    }
  }
  return n;
}

// a text of len chars, the given chars repeated
char qr_text[7100];
const char* qr_repeat(const char* chars, std::size_t len)
{
  const std::size_t n = strlen(chars);
  for (std::size_t i = 0U; i < len; ++i) {
    qr_text[i] = chars[i % n];
  }
  qr_text[len] = '\0';
  return qr_text;
}

} // namespace


TEST_CASE(widget_qrcode_reference)
{
  // the three modes and the four ECC levels
  head::memory<1, 1> h;
  const struct { const char* text; qr_type::ecc_type ecc; std::uint8_t version; const char* const* rows; } refs[] = {
    { "01234567",                       qr_type::ecc_medium,   1U, QR_NUMERIC_1M },
    { "HELLO WORLD",                    qr_type::ecc_quartile, 1U, QR_ALNUM_1Q },
    { "https://github.com/mpaland/vic", qr_type::ecc_low,      2U, QR_BYTE_2L },
    { "a",                              qr_type::ecc_high,     1U, QR_BYTE_1H }
  };
  for (std::size_t i = 0U; i < sizeof(refs) / sizeof(refs[0]); ++i) {
    qr_type qr(h, qr_config({ 0, 0, 1, 1 }, refs[i].ecc, 4U));
    CHECK_EQ(qr.get_version(), 0U);
    CHECK(qr.set_text(refs[i].text));
    CHECK_EQ(qr.get_version(), refs[i].version);
    CHECK_EQ(qr.get_size(), static_cast<std::uint8_t>(17U + 4U * refs[i].version));
    CHECK(qr_same_modules(qr, refs[i].rows));
    CHECK(!qr.get_module(qr.get_size(), 0U));
  }
}


TEST_CASE(widget_qrcode_version_info)
{
  // version 7 and 8 carry the 18 bit version information of ISO/IEC 18004 table D.1 left of the
  // top right finder and above the bottom left finder
  head::memory<1, 1> h;
  qr_type qr(h, qr_config({ 0, 0, 1, 1 }, qr_type::ecc_low, 4U));
  const std::uint32_t info[] = { 0x07C94U, 0x085BCU };
  std::size_t len = 1U;
  for (std::uint8_t v = 7U; v <= 8U; ++v) {
    while (qr.get_version() < v) {
      CHECK(qr.set_text(qr_repeat("0123456789", len++)));
    }
    REQUIRE(qr.get_version() == v);
    const std::uint8_t size = qr.get_size();
    std::uint32_t right = 0U, bottom = 0U;
    for (std::uint8_t i = 0U; i < 18U; ++i) {
      const std::uint8_t a = static_cast<std::uint8_t>(size - 11U + i % 3U), b = static_cast<std::uint8_t>(i / 3U);
      right  |= (qr.get_module(a, b) ? 1U : 0U) << i;
      bottom |= (qr.get_module(b, a) ? 1U : 0U) << i;
    }
    CHECK_EQ(right, info[v - 7U]);
    CHECK_EQ(bottom, info[v - 7U]);
  }
}


TEST_CASE(widget_qrcode_capacity)
{
  // capacities of ISO/IEC 18004 table 7, the smallest mode which holds all chars is used
  head::memory<1, 1> h;
  {
    qr_type qr(h, qr_config({ 0, 0, 1, 1 }, qr_type::ecc_low, 4U));
    CHECK(qr.set_text(qr_repeat("0123456789", 41U)));       // numeric
    CHECK_EQ(qr.get_version(), 1U);
    CHECK(qr.set_text(qr_repeat("0123456789", 42U)));
    CHECK_EQ(qr.get_version(), 2U);
    CHECK(qr.set_text(qr_repeat("AZ09 $%*+-./:", 25U)));    // alphanumeric
    CHECK_EQ(qr.get_version(), 1U);
    CHECK(qr.set_text(qr_repeat("AZ09 $%*+-./:", 26U)));
    CHECK_EQ(qr.get_version(), 2U);
    CHECK(qr.set_text(qr_repeat("az", 17U)));               // byte
    CHECK_EQ(qr.get_version(), 1U);
    CHECK(qr.set_text(qr_repeat("az", 18U)));
    CHECK_EQ(qr.get_version(), 2U);
    CHECK(qr.set_text(qr_repeat("AZ", 18U)));               // the same length alphanumeric
    CHECK_EQ(qr.get_version(), 1U);
    CHECK(qr.set_text(""));                                 // an empty code
    CHECK_EQ(qr.get_version(), 1U);
  }
  {
    widget::qrcode<1> qr(h, { { 0, 0, 1, 1 }, widget::qrcode<1>::ecc_high, 4U, color::black, color::white });
    CHECK(qr.set_text(qr_repeat("0123456789", 17U)));
    CHECK(!qr.set_text(qr_repeat("0123456789", 18U)));
    CHECK(qr.set_text(qr_repeat("AZ09 $%*+-./:", 10U)));
    CHECK(!qr.set_text(qr_repeat("AZ09 $%*+-./:", 11U)));
    CHECK(qr.set_text(qr_repeat("az", 7U)));
    CHECK(!qr.set_text(qr_repeat("az", 8U)));
    CHECK_EQ(qr.get_version(), 1U);
  }
  {
    qr_type qr(h, qr_config({ 0, 0, 1, 1 }, qr_type::ecc_medium, 4U));
    CHECK(qr.set_text(qr_repeat("az", 213U)));
    CHECK_EQ(qr.get_version(), 10U);
    CHECK(!qr.set_text(qr_repeat("az", 214U)));             // version 11 is bigger than Max_Version
    CHECK_EQ(qr.get_version(), 10U);
  }
  {
    qr40_type qr(h, { { 0, 0, 1, 1 }, qr40_type::ecc_medium, 4U, color::black, color::white });
    CHECK(qr.set_text(qr_repeat("az", 214U)));
    CHECK_EQ(qr.get_version(), 11U);
  }
  {
    qr40_type qr(h, { { 0, 0, 1, 1 }, qr40_type::ecc_low, 4U, color::black, color::white });
    CHECK(qr.set_text(qr_repeat("0123456789", 7089U)));
    CHECK_EQ(qr.get_version(), 40U);
    CHECK(!qr.set_text(qr_repeat("0123456789", 7090U)));
    CHECK(qr.set_text(qr_repeat("az", 2953U)));
    CHECK(!qr.set_text(qr_repeat("az", 2954U)));
  }
  {
    qr40_type qr(h, { { 0, 0, 1, 1 }, qr40_type::ecc_high, 4U, color::black, color::white });
    CHECK(qr.set_text(qr_repeat("AZ09 $%*+-./:", 1852U)));
    CHECK_EQ(qr.get_version(), 40U);
    CHECK(!qr.set_text(qr_repeat("AZ09 $%*+-./:", 1853U)));
  }
}


TEST_CASE(widget_qrcode_fit)
{
  // the biggest module size which fits the code and its quiet zone, centered in the rect
  head::memory<48, 32> h;
  qr_type qr(h, qr_config({ 2, 1, 46, 31 }, qr_type::ecc_medium, 2U));
  qr.init();
  CHECK_EQ(vic_test::count_pixels(h, color::white), 44U * 30U);   // no text: the background only
  CHECK(qr.set_text("01234567"));
  // 21 + 2 * 2 modules in 30 pixel: one pixel per module, the code at 13 / 5
  CHECK_PIXELS(h,
    { { 13, 5 }, color::black }, { { 12, 5 }, color::white }, { { 13, 4 }, color::white },
    { { 33, 5 }, color::black }, { { 34, 5 }, color::white }, { { 13, 25 }, color::black },
    { { 13, 26 }, color::white }, { { 2, 1 }, color::white }, { { 45, 30 }, color::white },
    { { 1, 1 }, color::none }, { { 46, 30 }, color::none }, { { 2, 0 }, color::none });
  CHECK_EQ(vic_test::count_pixels(h, color::black), qr_dark_modules(qr));
  CHECK(qr.find({ 2, 1 }) == &qr);
  CHECK(qr.find({ 45, 30 }) == &qr);
  CHECK(qr.find({ 46, 30 }) == nullptr);

  // 21 + 2 * 4 modules in 64 pixel: two pixel per module, the code at 11 / 11
  head::memory<64, 64> s;
  qr_type qs(s, qr_config({ 0, 0, 64, 64 }, qr_type::ecc_medium, 4U));
  qs.init();
  CHECK(qs.set_text("01234567"));
  CHECK_PIXELS(s,
    { { 11, 11 }, color::black }, { { 12, 12 }, color::black }, { { 10, 11 }, color::white },
    { { 52, 11 }, color::black }, { { 53, 11 }, color::white }, { { 11, 53 }, color::white });
  CHECK_EQ(vic_test::count_pixels(s, color::black), qr_dark_modules(qs) * 4U);
  bool same = true;
  for (std::uint8_t y = 0U; y < qs.get_size(); ++y) {
    for (std::uint8_t x = 0U; x < qs.get_size(); ++x) {
      same = same && (s.pixel({ static_cast<std::int16_t>(12 + 2 * x), static_cast<std::int16_t>(12 + 2 * y) }) == (qs.get_module(x, y) ? color::black : color::white));
    }
  }
  CHECK(same);
}


TEST_CASE(widget_qrcode_delta)
{
  // a new text of the same version draws only the changed modules
  head::memory<64, 64> h;
  qr_type qr(h, qr_config({ 0, 0, 64, 64 }, qr_type::ecc_medium, 4U));
  qr.init();
  CHECK(qr.set_text("HELLO WORLD"));
  bool old[21][21];
  for (std::uint8_t y = 0U; y < 21U; ++y) {
    for (std::uint8_t x = 0U; x < 21U; ++x) {
      old[y][x] = qr.get_module(x, y);
    }
  }
  h.reset_counters();
  CHECK(qr.set_text("HELLO VIC"));
  CHECK_EQ(qr.get_version(), 1U);
  std::size_t changed = 0U;
  for (std::uint8_t y = 0U; y < 21U; ++y) {
    for (std::uint8_t x = 0U; x < 21U; ++x) {
      changed += old[y][x] != qr.get_module(x, y) ? 1U : 0U;
    }
  }
  CHECK(changed > 0U);
  CHECK_EQ(h.pixel_set_count(), changed * 4U);              // two pixel per module
  CHECK_EQ(h.present_count(), 1U);
  // the same text: nothing to draw
  h.reset_counters();
  CHECK(qr.set_text("HELLO VIC"));
  CHECK_EQ(h.pixel_set_count(), 0U);
  CHECK_EQ(h.present_count(), 0U);
  // a rejected text leaves the code
  CHECK(!qr.set_text(qr_repeat("az", 214U)));
  CHECK_EQ(qr.get_version(), 1U);
  CHECK_EQ(h.pixel_set_count(), 0U);
  CHECK_EQ(h.present_count(), 0U);
  // a new version redraws the widget: 29 + 2 * 4 modules in 64 pixel, one pixel per module
  CHECK(qr.set_text("https://github.com/mpaland/vic"));
  CHECK_EQ(qr.get_version(), 3U);
  CHECK_EQ(h.pixel_set_count(), 64U * 64U + qr_dark_modules(qr));
  CHECK_EQ(h.present_count(), 1U);
}


// an e-paper head must not swap the dark and the light modules, neither in a whole code nor in the changed modules
TEST_CASE(widget_qrcode_picture_mode)
{
  picture_spy h;
  qr_type qr(h, qr_config({ 0, 0, 32, 32 }, qr_type::ecc_medium, 4U));
  qr.init();                                                // the background
  CHECK(h.only(true));
  CHECK(qr.set_text("HELLO WORLD"));
  CHECK(h.only(true));
  CHECK(qr.set_text("HELLO VIC"));
  CHECK(h.only(true));
}


TEST_CASE(widget_qrcode_delta_equals_redraw)
{
  // the delta drawing must produce the same pixels as a full redraw, also over version changes
  const char* texts[] = { "1", "HELLO", "hello", "HELLO VIC", "https://vic", "1234567890", "", "WIFI:S:vic;T:WPA;P:x;;",
                          "WIFI:S:vic;T:WPA;P:y;;", "0", "https://github.com/mpaland/vic" };
  head::memory<64, 64> a, b;
  qr_type qa(a, qr_config({ 0, 0, 64, 64 }, qr_type::ecc_quartile, 2U));
  qr_type qb(b, qr_config({ 0, 0, 64, 64 }, qr_type::ecc_quartile, 2U));
  qa.init();
  qb.init();
  for (std::size_t n = 0U; n < sizeof(texts) / sizeof(texts[0]); ++n) {
    CHECK(qa.set_text(texts[n]));
    CHECK(qb.set_text(texts[n]));
    qb.redraw();
    CHECK_SAME_BUFFER(a, b);
  }
}


namespace {

// count the pixels of a color in a rect of a memory head
template<typename Head>
std::size_t count_in(const Head& h, rect_type r, color::value_type c)
{
  std::size_t n = 0U;
  for (std::int16_t y = r.top; y < r.bottom; ++y) {
    for (std::int16_t x = r.left; x < r.right; ++x) {
      n += (h.pixel({ x, y }) == c) ? 1U : 0U;
    }
  }
  return n;
}

} // namespace


TEST_CASE(widget_focus)
{
  head::memory<64, 24> h;
  const widget::button::config_type b1_cfg = { { 0, 0, 20, 10 },  0U, &test_font, nullptr, color::white, color::gray, color::red, color::none, nullptr, color::none };
  const widget::button::config_type b2_cfg = { { 30, 0, 50, 10 }, 0U, &test_font, nullptr, color::white, color::gray, color::red, color::none, nullptr, color::none };
  const widget::label::config_type  lb_cfg = { { 0, 12 }, 20U, 10U, &test_font, widget::label::align_left, color::white, color::black, color::none };
  const widget::checkbox::config_type cb_cfg = { { 30, 12 }, 8U, &test_font, nullptr, color::white, color::green, color::gray, color::none };
  widget::button   b1(h, b1_cfg);
  widget::label    lb(h, lb_cfg);       // not focusable
  widget::checkbox cb(h, cb_cfg);
  widget::button   b2(h, b2_cfg);
  b1.init(); lb.init(); cb.init(); b2.init();
  event_count_type cnt = { 0, 0, 0, 0 };
  cb.set_event_handler(count_event, &cnt);

  // no focus yet: ENTER goes nowhere, NEXT focuses the first focusable widget
  CHECK(widget::base::focus(widget::event_tap) == nullptr);
  CHECK(widget::base::focus(widget::event_next) == &b1);
  CHECK(b1.has_focus());
  CHECK_EQ(count_in(h, { 0, 0, 20, 10 }, color::white), 2U * 16U + 2U * 4U);    // focus ring in color_text
  CHECK(widget::base::focus(widget::event_next) == &cb);                         // the label is skipped
  CHECK(!b1.has_focus());
  CHECK_EQ(count_in(h, { 0, 0, 20, 10 }, color::white), 0U);                     // ring removed
  CHECK_EQ(count_in(h, { 30, 12, 38, 20 }, color::white), 12U);
  CHECK(widget::base::focus(widget::event_next) == &b2);
  CHECK(widget::base::focus(widget::event_next) == &b1);                         // wraps
  CHECK(widget::base::focus(widget::event_prev) == &b2);
  CHECK(widget::base::focus(widget::event_prev) == &cb);

  // ENTER toggles the checkbox and reaches its handler, the focus stays
  CHECK(widget::base::focus(widget::event_tap) == &cb);
  CHECK(cb.is_checked());
  CHECK_EQ(cnt.tap, 1);
  CHECK(cb.has_focus());

  // ENTER down / up on a button shows the pressed look
  widget::base::focus(widget::event_next);
  CHECK(b2.has_focus());
  widget::base::focus(widget::event_down);
  CHECK(b2.is_pressed());
  widget::base::focus(widget::event_up);
  CHECK(!b2.is_pressed());

  // a disabled widget is skipped
  cb.event_enable(false);
  CHECK(widget::base::focus(widget::event_prev) == &b1);
  cb.event_enable(true);

  // a disabled focused widget (e.g. covered by a page) takes no ENTER and passes NEXT on, it isn't redrawn
  CHECK(widget::base::focus(widget::event_next) == &cb);
  cb.event_enable(false);
  CHECK(widget::base::focus(widget::event_tap) == nullptr);
  CHECK(cb.is_checked());                                        // unchanged
  h.reset_counters();
  CHECK(widget::base::focus(widget::event_next) == &b2);
  CHECK(count_in(h, { 30, 12, 38, 20 }, color::white) > 0U);      // the old ring stays, the box is covered
  cb.event_enable(true);
  widget::base::focus(widget::event_prev);
  CHECK(widget::base::focus(widget::event_prev) == &b1);

  // a destroyed widget drops the focus
  {
    widget::button b3(h, b1_cfg);                               // last in the chain
    widget::base::focus(widget::event_prev);
    CHECK(b3.has_focus());
  }
  CHECK(widget::base::focus(widget::event_tap) == nullptr);
  CHECK(widget::base::focus(widget::event_next) == &b1);
}


TEST_CASE(widget_focus_value)
{
  head::memory<64, 40> h;
  const widget::slider::config_type  sl_cfg = { { 0, 0 }, 60U, 10U, widget::slider::horizontal, 0, 100, 2U, 3U,
                                                color::gray, color::none, color::white, color::black };
  const widget::spinbox::config_type sb_cfg = { { 0, 12, 40, 22 }, 0U, &test_font, 0, 100, 10, 0, color::white, color::black, color::gray, color::none };
  const widget::button::config_type  bt_cfg = { { 0, 24, 20, 34 }, 0U, &test_font, nullptr, color::white, color::gray, color::red, color::none, nullptr, color::none };
  widget::slider  sl(h, sl_cfg);
  widget::spinbox sb(h, sb_cfg);
  widget::button  bt(h, bt_cfg);
  sl.init(); sb.init(); bt.init();
  event_count_type cnt = { 0, 0, 0, 0 };
  sl.set_event_handler(count_event, &cnt);

  // slider: NEXT / PREV step by 5 % of the range, NEXT wraps at the upper end
  CHECK(widget::base::focus(widget::event_next) == &sl);
  CHECK_EQ(sl.get_value(), 0);
  widget::base::focus(widget::event_next);
  CHECK_EQ(sl.get_value(), 5);
  widget::base::focus(widget::event_prev);
  widget::base::focus(widget::event_prev);
  CHECK_EQ(sl.get_value(), 0);
  sl.set_value(98);
  widget::base::focus(widget::event_next);
  CHECK_EQ(sl.get_value(), 100);
  widget::base::focus(widget::event_next);
  CHECK_EQ(sl.get_value(), 0);
  CHECK_EQ(cnt.long_tap + cnt.tap, 0);

  // ENTER (down, up, tap) accepts: the handler gets the tap, the focus moves on
  CHECK(widget::base::focus(widget::event_down) == &sl);
  CHECK(widget::base::focus(widget::event_up) == &sl);
  CHECK(widget::base::focus(widget::event_tap) == &sb);
  CHECK_EQ(cnt.tap, 1);

  // spinbox: steps by step, focus frame in color_text around the value cell, a long ENTER moves on too
  CHECK_EQ(count_in(h, { 0, 12, 40, 13 }, color::white), 18U);
  widget::base::focus(widget::event_next);
  widget::base::focus(widget::event_next);
  CHECK_EQ(sb.get_value(), 20);
  CHECK_EQ(count_in(h, { 0, 12, 40, 13 }, color::white), 18U);   // the value stays inside the frame
  widget::base::focus(widget::event_prev);
  CHECK_EQ(sb.get_value(), 10);
  CHECK(widget::base::focus(widget::event_long_tap) == &bt);
  CHECK_EQ(count_in(h, { 0, 12, 40, 13 }, color::white), 0U);
}


TEST_CASE(widget_keyboard_focus)
{
  // numeric pad, 3 x 4 keys of 10 x 10 pixel, between a text field and a button
  head::memory<96, 30> t;
  widget::editfield ti(t, editfield_config(&test_font, 0U, 0U));
  head::memory<30, 40> h;
  const kb_type::layout_type* layouts[] = { &kb_type::layout_numeric() };
  kb_type kb(h, keyboard_config(layouts, 1U, { 0, 0, 30, 40 }));
  const widget::button::config_type bt_cfg = { { 0, 0, 20, 10 }, 0U, &test_font, nullptr, color::white, color::gray, color::red, color::none, nullptr, color::none };
  head::memory<20, 10> hb;
  widget::button bt(hb, bt_cfg);
  ti.init(); kb.init(); bt.init();
  const widget::editor::config_type ed_cfg = { &kb, &ti };
  widget::editor ed(t, ed_cfg);

  // the editfield is not focusable, the keyboard takes the focus at its first key, drawn like pressed
  CHECK(widget::base::focus(widget::event_next) == &kb);
  CHECK(count_in(h, { 0, 0, 10, 10 }, color::red) > 50U);
  CHECK_EQ(count_in(h, { 10, 0, 30, 40 }, color::red), 0U);
  widget::base::focus(widget::event_tap);                       // '1'
  widget::base::focus(widget::event_next);
  CHECK_EQ(count_in(h, { 0, 0, 10, 10 }, color::red), 0U);      // only the focused key is highlighted
  CHECK(count_in(h, { 10, 0, 20, 10 }, color::red) > 50U);
  widget::base::focus(widget::event_down);                      // '2' with a full ENTER
  widget::base::focus(widget::event_up);
  widget::base::focus(widget::event_tap);
  CHECK(strcmp(ti.get_text(), "12") == 0);
  CHECK(count_in(h, { 10, 0, 20, 10 }, color::red) > 50U);      // still focused after the release
  for (int i = 0; i < 8; ++i) {                                 // over the row ends to backspace
    widget::base::focus(widget::event_next);
  }
  widget::base::focus(widget::event_tap);
  CHECK(strcmp(ti.get_text(), "1") == 0);
  CHECK_EQ(kb.get_key(), kb_type::KEY_BACKSPACE);
  CHECK(widget::base::focus(widget::event_next) == &kb);        // '0'
  CHECK(widget::base::focus(widget::event_next) == &kb);        // enter

  // enter ends the entry: the focus moves on, PREV comes back at the last key
  CHECK(widget::base::focus(widget::event_tap) == &bt);
  CHECK_EQ(kb.get_key(), kb_type::KEY_ENTER);
  CHECK_EQ(vic_test::count_pixels(h, color::red), 0U);
  CHECK(widget::base::focus(widget::event_prev) == &kb);
  CHECK(count_in(h, { 20, 30, 30, 40 }, color::red) > 50U);
  widget::base::focus(widget::event_prev);                      // '0'
  widget::base::focus(widget::event_tap);
  CHECK(strcmp(ti.get_text(), "10") == 0);
}


TEST_CASE(widget_editor)
{
  // qwerty, 10 units of 10 pixel, 4 rows: the bottom row is switch 2, cancel, left, space 2, right, '.', enter 2
  head::memory<96, 30> t;
  widget::editfield field(t, editfield_config(&test_font, 0U, 0U));
  head::memory<100, 40> h;
  const kb_type::layout_type* layouts[] = { &kb_type::layout_qwerty() };
  kb_type kb(h, keyboard_config(layouts, 1U, { 0, 0, 100, 40 }));
  field.init(); kb.init();
  field.set_text("ab");
  const widget::editor::config_type cfg = { &kb, &field };
  widget::editor ed(t, cfg);
  ed.init();
  event_count_type cnt = { 0, 0, 0, 0 };
  ed.set_event_handler(count_event, &cnt);
  const vertex_type key_q = { 5, 5 }, key_shift = { 5, 25 }, key_bs = { 90, 25 }, key_cancel = { 25, 35 },
                    key_left = { 35, 35 }, key_space = { 45, 35 }, key_right = { 65, 35 }, key_enter = { 90, 35 };

  // chars insert at the cursor, shift is applied by the keyboard
  tap(key_left);
  tap(key_shift);
  tap(key_q);
  CHECK(strcmp(field.get_text(), "aQb") == 0);
  tap(key_right);
  tap(key_space);
  CHECK(strcmp(field.get_text(), "aQb ") == 0);
  tap(key_bs);
  tap(key_left);
  tap(key_left);
  tap(key_bs);                                               // erases the 'a' before the cursor
  CHECK(strcmp(field.get_text(), "Qb") == 0);
  CHECK_EQ(cnt.tap + cnt.long_tap, 0);                       // keys are not reported, only the end

  // a tap on the field places the cursor (the keyboard on its own test head covers the same area)
  kb.event_enable(false);
  widget::base::event({ 90, 10 }, widget::event_tap);
  CHECK_EQ(field.get_cursor(), 2U);
  widget::base::event({ 2, 10 }, widget::event_tap);
  CHECK_EQ(field.get_cursor(), 0U);
  kb.event_enable(true);

  // cancel restores the text of the session start
  tap(key_cancel);
  CHECK(strcmp(field.get_text(), "ab") == 0);
  CHECK_EQ(cnt.long_tap, 1);
  tap(key_q);
  tap(key_enter, widget::event_long_tap);                    // long enter cancels too
  CHECK(strcmp(field.get_text(), "ab") == 0);
  CHECK_EQ(cnt.long_tap, 2);

  // enter accepts, the accepted text is the start of the next session
  tap(key_q);
  tap(key_enter);
  CHECK(strcmp(field.get_text(), "abq") == 0);
  CHECK_EQ(cnt.tap, 1);
  tap(key_bs, widget::event_long_tap);                       // long backspace clears
  CHECK_EQ(field.get_length(), 0U);
  ed.cancel();
  CHECK(strcmp(field.get_text(), "abq") == 0);
  CHECK_EQ(cnt.long_tap, 3);
  ed.accept();
  CHECK_EQ(cnt.tap, 2);

  // a second field: the cursor is shown only in the active field
  head::memory<96, 30> t2;
  widget::editfield field2(t2, editfield_config(&test_font, 0U, 0U));
  field2.init();
  ed.set_field(&field2);
  CHECK(!field.is_cursor_shown());
  CHECK(field2.is_cursor_shown());
  field2.event_enable(false);                                // created last, it would cover the keyboard of the test
  tap(key_q);
  CHECK(strcmp(field2.get_text(), "q") == 0);
  CHECK(strcmp(field.get_text(), "abq") == 0);
  ed.set_field(nullptr);                                     // field2 is destroyed before the editor
}


TEST_CASE(widget_editor_buttons_only)
{
  // a PIN entered with NEXT and ENTER only: numeric pad 1 2 3 / 4 5 6 / 7 8 9 / backspace 0 enter
  head::memory<96, 30> t;
  widget::editfield field(t, editfield_config(&test_font, 6U, '*'));
  head::memory<30, 40> h;
  const kb_type::layout_type* layouts[] = { &kb_type::layout_numeric() };
  kb_type kb(h, keyboard_config(layouts, 1U, { 0, 0, 30, 40 }));
  const widget::button::config_type ok_cfg = { { 0, 0, 20, 10 }, 0U, &test_font, nullptr, color::white, color::gray, color::red, color::none, nullptr, color::none };
  head::memory<20, 10> hb;
  widget::button ok(hb, ok_cfg);
  field.init(); kb.init(); ok.init();
  const widget::editor::config_type cfg = { &kb, &field };
  widget::editor ed(t, cfg);
  event_count_type cnt = { 0, 0, 0, 0 };
  ed.set_event_handler(count_event, &cnt);

  // key index 0..11 in reading order, NEXT walks there from the current key
  std::size_t at = 0U;
  CHECK(widget::base::focus(widget::event_next) == &kb);
  const std::size_t pin[] = { 3U, 6U, 1U, 9U, 10U };       // 4 7 2 backspace 0
  for (std::size_t i = 0U; i < sizeof(pin) / sizeof(pin[0]); ++i) {
    while (at != pin[i]) {
      widget::base::focus(at < pin[i] ? widget::event_next : widget::event_prev);
      at = at < pin[i] ? at + 1U : at - 1U;
    }
    widget::base::focus(widget::event_down);
    widget::base::focus(widget::event_up);
    widget::base::focus(widget::event_tap);
  }
  CHECK(strcmp(field.get_text(), "470") == 0);
  widget::base::focus(widget::event_next);                   // enter
  CHECK(widget::base::focus(widget::event_tap) == &ok);      // accepted, the focus moves on to OK
  CHECK_EQ(cnt.tap, 1);
  CHECK(strcmp(field.get_text(), "470") == 0);

  // back to the keyboard: a long ENTER on enter cancels and restores "470"
  CHECK(widget::base::focus(widget::event_prev) == &kb);    // at the last key, enter
  widget::base::focus(widget::event_prev);                   // '0'
  widget::base::focus(widget::event_tap);
  CHECK(strcmp(field.get_text(), "4700") == 0);
  widget::base::focus(widget::event_next);
  CHECK(widget::base::focus(widget::event_long_tap) == &ok);
  CHECK_EQ(cnt.long_tap, 1);
  CHECK(strcmp(field.get_text(), "470") == 0);
}


TEST_CASE(widget_keyboard_mono)
{
  // a 1 bit display: every key must show its caption or symbol in normal, focused and pressed state
  head::memory<30, 40> m;
  head::framebuffer<30, 40, 1, color::format_L1> fb(m);
  fb.init();
  const kb_type::layout_type* layouts[] = { &kb_type::layout_numeric() };
  const kb_type::config_type cfg = { { 0, 0, 30, 40 }, 0U, 0U, &test_font, layouts, 1U,
                                     color::white, color::black, color::black, color::black, color::white, color::black, color::white };
  kb_type kb(fb, cfg);
  kb.init();
  for (std::int16_t r = 0; r < 4; ++r) {
    for (std::int16_t c = 0; c < 3; ++c) {
      const rect_type in = { static_cast<std::int16_t>(c * 10 + 1), static_cast<std::int16_t>(r * 10 + 1),
                             static_cast<std::int16_t>(c * 10 + 9), static_cast<std::int16_t>(r * 10 + 9) };   // inside the border
      CHECK(count_in(m, in, color::white) > 0U);     // caption
      CHECK(count_in(m, in, color::black) > 0U);     // key
      widget::base::focus(widget::event_next);       // focus this key: inverted
      CHECK(count_in(m, in, color::white) > 0U);
      CHECK(count_in(m, in, color::black) > 0U);
      CHECK(count_in(m, in, color::white) > count_in(m, in, color::black));
    }
  }
  // pressed by touch
  widget::base::event({ 15, 15 }, widget::event_down);
  const rect_type in5 = { 11, 11, 19, 19 };
  CHECK(count_in(m, in5, color::black) > 0U);
  CHECK(count_in(m, in5, color::white) > count_in(m, in5, color::black));
  widget::base::event({ 15, 15 }, widget::event_up);
}


namespace {

typedef widget::list list_type;

// 64 x 44, no border, scrollbar 3: rows area { 1, 1, 60, 43 }, 4 rows of 10 pixel (LCD_6x8 + 2)
list_type::config_type list_config(rect_type rect = { 0, 0, 64, 44 }, color::value_type border = color::none)
{
  const list_type::config_type cfg = { rect, &test_font, 0U, 3U, color::white, color::black, color::yellow, color::blue, border };
  return cfg;
}

const list_type::row_type list_rows[] = {
  { "One",   nullptr, list_type::MARK_NONE },
  { "Two",   "2",     list_type::MARK_NONE },
  { "Three", nullptr, list_type::MARK_CHECK_ON },
  { "Four",  nullptr, list_type::MARK_RADIO_OFF },
  { "Five",  "5 %",   list_type::MARK_NONE },
  { "Six",   nullptr, list_type::MARK_NONE }
};

// row rect of the visible row v of the list_config() list
rect_type list_row(std::int16_t v)
{
  return { 1, static_cast<std::int16_t>(1 + v * 10), 60, static_cast<std::int16_t>(11 + v * 10) };
}

struct list_events_type {
  int next, prev, tap, long_tap;
};

void count_list_event(widget::base& w, vertex_type v, widget::event_type ev, void* arg)
{
  (void)w; (void)v;
  list_events_type* c = static_cast<list_events_type*>(arg);
  c->next     += ev == widget::event_next ? 1 : 0;
  c->prev     += ev == widget::event_prev ? 1 : 0;
  c->tap      += ev == widget::event_tap ? 1 : 0;
  c->long_tap += ev == widget::event_long_tap ? 1 : 0;
}

} // namespace


TEST_CASE(widget_list_select_and_scroll)
{
  head::memory<64, 44> h;
  list_type lst(h, list_config());
  lst.init();
  lst.set_rows(list_rows, 6U);
  CHECK_EQ(lst.get_count(), 6U);
  CHECK_EQ(lst.get_selected(), 0U);
  CHECK(count_in(h, list_row(0), color::blue) > 400U);          // selected row
  CHECK(count_in(h, list_row(0), color::yellow) > 0U);          // its text
  CHECK_EQ(count_in(h, list_row(1), color::blue), 0U);
  CHECK(count_in(h, list_row(1), color::white) > 0U);
  CHECK(count_in(h, { 61, 1, 63, 43 }, color::white) > 0U);     // scrollbar thumb, 6 rows, 4 visible
  CHECK(count_in(h, { 61, 1, 63, 3 }, color::white) > 0U);      // at the top

  // a new selection draws two rows
  h.reset_counters();
  lst.set_selected(1U);
  CHECK(h.pixel_set_count() > 0U);
  CHECK(h.pixel_set_count() <= 2U * 2U * 10U * 59U);
  CHECK_EQ(count_in(h, list_row(0), color::blue), 0U);
  CHECK(count_in(h, list_row(1), color::blue) > 400U);

  // scrolling: the last row at the bottom, the thumb at the bottom
  lst.set_selected(5U);
  CHECK_EQ(lst.get_first(), 2U);
  CHECK(count_in(h, list_row(3), color::blue) > 400U);
  CHECK(count_in(h, { 61, 41, 63, 43 }, color::white) > 0U);
  CHECK_EQ(count_in(h, { 61, 1, 63, 3 }, color::white), 0U);
  lst.set_selected(99U);                                          // clamped
  CHECK_EQ(lst.get_selected(), 5U);
  lst.set_selected(0U);
  CHECK_EQ(lst.get_first(), 0U);

  // row_at
  CHECK_EQ(lst.row_at({ 10, 5 }), 0U);
  CHECK_EQ(lst.row_at({ 10, 35 }), 3U);
  CHECK_EQ(lst.row_at({ 62, 35 }), list_type::NONE);             // scrollbar
  lst.set_rows(list_rows, 2U);
  CHECK_EQ(lst.row_at({ 10, 35 }), list_type::NONE);             // no row there
  CHECK_EQ(count_in(h, list_row(3), color::white), 0U);          // empty space cleared
  CHECK_EQ(count_in(h, { 61, 1, 63, 43 }, color::white), 0U);    // all rows visible: no thumb
}


TEST_CASE(widget_list_delta_equals_redraw)
{
  // selection, scrolling, edit mode and refresh equal a full redraw, also with border and marks
  head::memory<64, 44> a, b;
  list_type la(a, list_config({ 0, 0, 64, 44 }, color::gray));
  list_type lb(b, list_config({ 0, 0, 64, 44 }, color::gray));
  la.init(); lb.init();
  la.set_rows(list_rows, 6U);
  lb.set_rows(list_rows, 6U);
  const std::uint16_t walk[] = { 1U, 2U, 3U, 4U, 5U, 3U, 0U, 5U, 1U };
  for (std::size_t i = 0U; i < sizeof(walk) / sizeof(walk[0]); ++i) {
    la.set_selected(walk[i]);
    lb.set_selected(walk[i]);
    lb.redraw();
    CHECK_SAME_BUFFER(a, b);
  }
  la.set_edit(true);
  lb.set_edit(true);
  lb.redraw();
  CHECK_SAME_BUFFER(a, b);
  la.set_edit(false);
  lb.set_edit(false);
  lb.redraw();
  CHECK_SAME_BUFFER(a, b);
}


namespace {

const char* list_values[3] = { "10", "20", "30" };

void list_values_cb(std::uint16_t index, list_type::row_type& row, void* arg)
{
  (void)arg;
  static const char* const text[] = { "A", "B", "C" };
  row.text  = text[index];
  row.value = list_values[index];
}

} // namespace


TEST_CASE(widget_list_refresh_and_edit)
{
  head::memory<64, 44> h;
  list_type lst(h, list_config());
  lst.init();
  lst.set_source(3U, list_values_cb);
  CHECK(count_in(h, list_row(1), color::white) > 0U);

  // refresh draws only the changed row
  h.reset_counters();
  lst.refresh();
  CHECK_EQ(h.pixel_set_count(), 0U);
  list_values[1] = "25";
  lst.refresh();
  CHECK(h.pixel_set_count() > 0U);
  CHECK(h.pixel_set_count() <= 2U * 10U * 59U);

  // edit mode: the row is normal, its value cell in the sel colors
  lst.set_selected(1U);
  lst.set_edit(true);
  CHECK(lst.is_edit());
  CHECK(count_in(h, list_row(1), color::blue) > 0U);
  CHECK(count_in(h, list_row(1), color::blue) < 300U);
  CHECK(count_in(h, { 1, 11, 30, 21 }, color::white) > 0U);      // the text "B" in the text color

  // edit mode: NEXT / PREV and taps don't move the selection, they go to the handler
  list_events_type cnt = { 0, 0, 0, 0 };
  lst.set_event_handler(count_list_event, &cnt);
  CHECK(widget::base::focus(widget::event_next) == &lst);         // takes the focus at the first row
  lst.set_selected(1U);
  widget::base::focus(widget::event_next);
  widget::base::focus(widget::event_next);
  widget::base::focus(widget::event_prev);
  CHECK_EQ(lst.get_selected(), 1U);
  CHECK_EQ(cnt.next, 2);
  CHECK_EQ(cnt.prev, 1);
  widget::base::event({ 10, 25 }, widget::event_tap);
  CHECK_EQ(lst.get_selected(), 1U);
  CHECK_EQ(cnt.tap, 1);
  lst.set_edit(false);
  list_values[1] = "20";
}


TEST_CASE(widget_list_touch_and_focus)
{
  head::memory<64, 44> h;
  list_type lst(h, list_config());
  lst.init();
  lst.set_rows(list_rows, 6U);
  list_events_type cnt = { 0, 0, 0, 0 };
  lst.set_event_handler(count_list_event, &cnt);

  // a tap selects the row and is reported
  widget::base::event({ 10, 25 }, widget::event_down);
  widget::base::event({ 10, 25 }, widget::event_up);
  widget::base::event({ 10, 25 }, widget::event_tap);
  CHECK_EQ(lst.get_selected(), 2U);
  CHECK_EQ(cnt.tap, 1);
  // dragging over the bottom row scrolls one row per move
  widget::base::event({ 10, 25 }, widget::event_down);
  widget::base::event({ 10, 38 }, widget::event_down);
  CHECK_EQ(lst.get_selected(), 4U);
  CHECK_EQ(lst.get_first(), 1U);
  widget::base::event({ 10, 38 }, widget::event_down);
  CHECK_EQ(lst.get_selected(), 5U);
  CHECK_EQ(lst.get_first(), 2U);
  widget::base::event({ 10, 38 }, widget::event_up);

  // focus: frame in the text color, NEXT walks the rows, ENTER is reported, the focus stays
  CHECK(widget::base::focus(widget::event_next) == &lst);
  CHECK_EQ(lst.get_selected(), 0U);
  CHECK_EQ(h.pixel({ 0, 20 }), color::white);                     // frame
  for (int i = 0; i < 5; ++i) {
    widget::base::focus(widget::event_next);
  }
  CHECK_EQ(lst.get_selected(), 5U);
  CHECK(widget::base::focus(widget::event_tap) == &lst);
  CHECK_EQ(cnt.tap, 2);
  // past the last row the focus passes on, the list is alone: it wraps to the first row
  CHECK(widget::base::focus(widget::event_next) == &lst);
  CHECK_EQ(lst.get_selected(), 0U);
  CHECK(widget::base::focus(widget::event_prev) == &lst);
  CHECK_EQ(lst.get_selected(), 5U);

  // with a second widget the focus moves on
  const widget::button::config_type bt_cfg = { { 0, 0, 20, 10 }, 0U, &test_font, nullptr, color::white, color::gray, color::red, color::none, nullptr, color::none };
  head::memory<20, 10> hb;
  widget::button bt(hb, bt_cfg);
  bt.init();
  CHECK(widget::base::focus(widget::event_next) == &bt);
  CHECK_EQ(h.pixel({ 0, 20 }), color::black);                     // frame removed
}


TEST_CASE(widget_list_mono)
{
  // 1 bit display: the selected row is inverted, marks and texts show in both states
  head::memory<64, 44> m;
  head::framebuffer<64, 44, 1, color::format_L1> fb(m);
  fb.init();
  const list_type::config_type cfg = { { 0, 0, 64, 44 }, &test_font, 0U, 3U, color::white, color::black, color::black, color::white, color::none };
  list_type lst(fb, cfg);
  lst.init();
  lst.set_rows(list_rows, 6U);
  for (std::uint16_t i = 0U; i < 4U; ++i) {
    const rect_type r = list_row(static_cast<std::int16_t>(i));
    CHECK(count_in(m, r, color::white) > 0U);
    CHECK(count_in(m, r, color::black) > 0U);
    if (i == 0U) {
      CHECK(count_in(m, r, color::white) > count_in(m, r, color::black));   // inverted
    }
    else {
      CHECK(count_in(m, r, color::white) < count_in(m, r, color::black));
    }
  }
  lst.set_selected(2U);                                            // the check mark row inverted
  const rect_type r2 = list_row(2);
  CHECK(count_in(m, r2, color::white) > count_in(m, r2, color::black));
  CHECK(count_in(m, { 3, 22, 11, 30 }, color::black) > 0U);       // the mark inside the inverted row
}


namespace {

typedef widget::menu menu_type;

// the menu state: variables of the application
bool          mn_beep   = true;
std::int32_t  mn_volume = 40;
std::int32_t  mn_lang   = 0;
std::int32_t  mn_temp   = 215;
char          mn_name[]  = "VIC";

enum : std::uint16_t { ID_BEEP = 1U, ID_VOL, ID_TEMP, ID_AUDIO_OK, ID_AUDIO_CANCEL, ID_EN, ID_DE, ID_NAME, ID_INFO };

// the tree: everything static const
const char* const    MN_LANGS[] = { "English", "Deutsch" };
const menu_type::value_type  MN_VOLUME = { &mn_volume, 0, 100, 10, 0U, " %", nullptr };
const menu_type::value_type  MN_TEMP   = { &mn_temp, 150, 300, 5, 1U, "C", nullptr };
const menu_type::radio_type  MN_EN     = { &mn_lang, 0 };
const menu_type::radio_type  MN_DE     = { &mn_lang, 1 };
const menu_type::item_type   mn_lang_items[] = {
  { "English", menu_type::ITEM_RADIO, ID_EN, &MN_EN },
  { "Deutsch", menu_type::ITEM_RADIO, ID_DE, &MN_DE },
  { "Back",    menu_type::ITEM_BACK,  0U,    nullptr } };
const menu_type::node_type   mn_lang_node = { "Language", mn_lang_items, 3U };
const menu_type::item_type   mn_audio_items[] = {
  { "Beep",   menu_type::ITEM_CHECK,  ID_BEEP,         &mn_beep },
  { "Volume", menu_type::ITEM_VALUE,  ID_VOL,          &MN_VOLUME },
  { "OK",     menu_type::ITEM_OK,     ID_AUDIO_OK,     nullptr },
  { "Cancel", menu_type::ITEM_CANCEL, ID_AUDIO_CANCEL, nullptr } };
const menu_type::node_type   mn_audio_node = { "Audio", mn_audio_items, 4U };
const menu_type::item_type   mn_root_items[] = {
  { "Audio",    menu_type::ITEM_SUB,    0U,      &mn_audio_node },
  { "Language", menu_type::ITEM_SUB,    0U,      &mn_lang_node },
  { "Temp",     menu_type::ITEM_VALUE,  ID_TEMP, &MN_TEMP },
  { "Name",     menu_type::ITEM_TEXT,   ID_NAME, mn_name },
  { "Info",     menu_type::ITEM_ACTION, ID_INFO, nullptr } };
const menu_type::node_type   mn_root = { "Settings", mn_root_items, 5U };

// 64 x 54 with a title row: 4 rows of 10 pixel below it
menu_type::config_type menu_config()
{
  const menu_type::config_type cfg = { { { 0, 0, 64, 54 }, &test_font, 0U, 3U, color::white, color::black, color::yellow, color::blue, color::none }, true };
  return cfg;
}

struct menu_log_type {
  int tap, long_tap;
  std::uint16_t id;
};

void on_menu_test(widget::base& w, vertex_type v, widget::event_type ev, void* arg)
{
  (void)v;
  menu_log_type* log = static_cast<menu_log_type*>(arg);
  log->tap      += ev == widget::event_tap ? 1 : 0;
  log->long_tap += ev == widget::event_long_tap ? 1 : 0;
  log->id        = static_cast<menu_type&>(w).get_item()->id;
}

// press n times NEXT, then ENTER (short or long)
void next_enter(int n, bool long_enter = false)
{
  for (int i = 0; i < n; ++i) {
    widget::base::focus(widget::event_next);
  }
  widget::base::focus(widget::event_down);
  widget::base::focus(widget::event_up);
  widget::base::focus(long_enter ? widget::event_long_tap : widget::event_tap);
}

} // namespace


TEST_CASE(widget_menu_navigation)
{
  head::memory<64, 54> h;
  menu_type mn(h, menu_config());
  mn.init();
  mn.set_root(mn_root);
  menu_log_type log = { 0, 0, 0U };
  mn.set_event_handler(on_menu_test, &log);
  CHECK(mn.get_node() == &mn_root);
  CHECK(count_in(h, { 0, 0, 64, 10 }, color::blue) > 300U);       // title row
  CHECK(count_in(h, { 0, 0, 64, 10 }, color::yellow) > 0U);
  CHECK(widget::base::focus(widget::event_next) == &mn.get_list());

  // Language: the radio items, the old one is cleared with the new one
  next_enter(1);
  CHECK(mn.get_node() == &mn_lang_node);
  next_enter(1);                                                  // Deutsch
  CHECK_EQ(mn_lang, 1);
  CHECK_EQ(log.tap, 1);
  CHECK_EQ(log.id, ID_DE);
  next_enter(1);                                                  // Back
  CHECK(mn.get_node() == &mn_root);
  CHECK_EQ(mn.get_list().get_selected(), 1U);                     // the selection is restored
  next_enter(0);
  next_enter(0);                                                  // English
  CHECK_EQ(mn_lang, 0);
  next_enter(0, true);                                            // long ENTER goes up (no cancel item)
  CHECK(mn.get_node() == &mn_root);

  // value edit mode: NEXT steps and wraps, ENTER accepts, long ENTER cancels
  next_enter(1);                                                  // Temp 21.5C
  CHECK(mn.get_list().is_edit());
  for (int i = 0; i < 18; ++i) {                                  // 215 + 85 = 300, then 150
    widget::base::focus(widget::event_next);
  }
  CHECK_EQ(mn_temp, 150);
  widget::base::focus(widget::event_prev);                        // wraps down
  CHECK_EQ(mn_temp, 300);
  CHECK_EQ(mn.get_list().get_selected(), 2U);                     // the selection holds in edit mode
  next_enter(0, true);                                            // cancel
  CHECK_EQ(mn_temp, 215);
  CHECK_EQ(log.long_tap, 1);
  CHECK(!mn.get_list().is_edit());
  next_enter(0);
  next_enter(2);                                                  // 225, accept
  CHECK_EQ(mn_temp, 225);
  CHECK_EQ(log.id, ID_TEMP);
  CHECK_EQ(log.tap, 3);

  // text and action items are reported
  next_enter(1);
  CHECK_EQ(log.id, ID_NAME);
  next_enter(1);
  CHECK_EQ(log.id, ID_INFO);
  CHECK_EQ(log.tap, 5);
  mn_temp = 215;
}


TEST_CASE(widget_menu_ok_cancel)
{
  head::memory<64, 54> h;
  menu_type mn(h, menu_config());
  mn.init();
  mn.set_root(mn_root);
  menu_log_type log = { 0, 0, 0U };
  mn.set_event_handler(on_menu_test, &log);
  widget::base::focus(widget::event_next);

  // Audio: change beep and volume, Cancel restores both
  next_enter(0);
  CHECK(mn.get_node() == &mn_audio_node);
  next_enter(0);                                                  // beep off
  CHECK(!mn_beep);
  next_enter(1);                                                  // volume edit
  next_enter(2);                                                  // 60, accepted
  CHECK_EQ(mn_volume, 60);
  next_enter(2);                                                  // Cancel
  CHECK(mn.get_node() == &mn_root);
  CHECK(mn_beep);
  CHECK_EQ(mn_volume, 40);
  CHECK_EQ(log.id, ID_AUDIO_CANCEL);
  CHECK_EQ(log.long_tap, 1);

  // again, OK keeps the changes
  next_enter(0);
  next_enter(0);                                                  // beep off
  next_enter(2);                                                  // OK
  CHECK(mn.get_node() == &mn_root);
  CHECK(!mn_beep);
  CHECK_EQ(log.id, ID_AUDIO_OK);

  // a long ENTER on a page with a cancel item cancels it
  next_enter(0);
  next_enter(0);                                                  // beep on
  CHECK(mn_beep);
  next_enter(0, true);
  CHECK(mn.get_node() == &mn_root);
  CHECK(!mn_beep);
  CHECK_EQ(log.id, ID_AUDIO_CANCEL);
  mn_beep = true;
}


TEST_CASE(widget_menu_delta)
{
  // own changes and refresh() draw only the changed rows, the result equals a redraw
  head::memory<64, 54> a, b;
  menu_type ma(a, menu_config());
  menu_type mb(b, menu_config());
  ma.init(); mb.init();
  ma.set_root(mn_audio_node);
  mb.set_root(mn_audio_node);
  a.reset_counters();
  mn_volume = 70;
  ma.refresh();
  CHECK(a.pixel_set_count() > 0U);
  CHECK(a.pixel_set_count() <= 2U * 10U * 59U);                  // one row
  mb.redraw();
  CHECK_SAME_BUFFER(a, b);
  a.reset_counters();
  ma.refresh();
  CHECK_EQ(a.pixel_set_count(), 0U);
  mn_volume = 40;

}


TEST_CASE(widget_menu_touch)
{
  // title row 0..10, rows from y = 11 in steps of 10: Audio, Language, Temp, Name
  head::memory<64, 54> h;
  menu_type mn(h, menu_config());
  mn.init();
  mn.set_root(mn_root);
  menu_log_type log = { 0, 0, 0U };
  mn.set_event_handler(on_menu_test, &log);
  widget::base::event({ 10, 35 }, widget::event_tap);             // Temp: edit mode
  CHECK(mn.get_list().is_edit());
  widget::base::event({ 50, 35 }, widget::event_tap);             // right half: up
  widget::base::event({ 50, 35 }, widget::event_tap);
  CHECK_EQ(mn_temp, 225);
  widget::base::event({ 10, 35 }, widget::event_tap);             // left half: down
  CHECK_EQ(mn_temp, 220);
  widget::base::event({ 10, 15 }, widget::event_tap);             // another row: accept
  CHECK(!mn.get_list().is_edit());
  CHECK_EQ(log.tap, 1);
  CHECK_EQ(log.id, ID_TEMP);
  CHECK_EQ(mn_temp, 220);
  widget::base::event({ 10, 35 }, widget::event_tap);
  widget::base::event({ 50, 35 }, widget::event_tap);
  widget::base::event({ 50, 35 }, widget::event_long_tap);        // cancel
  CHECK_EQ(mn_temp, 220);
  CHECK_EQ(log.long_tap, 1);
  widget::base::event({ 10, 15 }, widget::event_tap);             // Audio
  CHECK(mn.get_node() == &mn_audio_node);
  widget::base::event({ 62, 15 }, widget::event_tap);             // on the scrollbar, beside the rows: nothing
  CHECK(mn.get_node() == &mn_audio_node);
  widget::base::event({ 10, 45 }, widget::event_tap);             // Cancel
  CHECK(mn.get_node() == &mn_root);
  mn_temp = 215;
}


TEST_CASE(widget_menu_label_value)
{
  // a value with labels is a choice: ENTER edits, NEXT cycles through the labels
  static const menu_type::value_type lang = { &mn_lang, 0, 1, 1, 0U, nullptr, MN_LANGS };
  static const menu_type::item_type items[] = { { "Lang", menu_type::ITEM_VALUE, 1U, &lang } };
  static const menu_type::node_type node = { "Choice", items, 1U };
  head::memory<64, 54> a, b;
  menu_type ma(a, menu_config());
  ma.init();
  ma.set_root(node);
  const std::size_t english = count_in(a, { 30, 11, 60, 21 }, color::yellow);
  CHECK(english > 0U);
  widget::base::focus(widget::event_next);
  next_enter(0);
  widget::base::focus(widget::event_next);
  CHECK_EQ(mn_lang, 1);
  next_enter(0);
  CHECK(count_in(a, { 30, 11, 60, 21 }, color::yellow) != english);   // "Deutsch"
  widget::base::focus(widget::event_next);                              // the focus stays: one item, wraps
  next_enter(0);
  widget::base::focus(widget::event_next);                              // wraps to English
  next_enter(0);
  CHECK_EQ(mn_lang, 0);
  CHECK_EQ(count_in(a, { 30, 11, 60, 21 }, color::yellow), english);
}


namespace {

typedef widget::roller roller_type;

// 40 x 62, no border: slots area { 1, 1, 39, 61 }, 5 slots of 12 pixel (LCD_6x8 + 4), the center slot y 25 .. 37
roller_type::config_type roller_config(bool wrap = false, bool fade = false, color::value_type border = color::none, rect_type rect = { 0, 0, 40, 62 })
{
  const roller_type::config_type cfg = { rect, &test_font, 0U, 0U, wrap, fade, color::white, color::black, color::yellow, color::blue, border };
  return cfg;
}

const char* const roller_options[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun" };

// rect of the slot k (-2 .. 2) of the roller_config() roller
rect_type roller_slot(std::int16_t k)
{
  return { 1, static_cast<std::int16_t>(25 + k * 12), 39, static_cast<std::int16_t>(37 + k * 12) };
}

// y in the middle of the slot k
std::int16_t roller_y(std::int16_t k)
{
  return static_cast<std::int16_t>(31 + k * 12);
}

struct roller_events_type {
  int down, tap;
};

void count_roller_event(widget::base& w, vertex_type v, widget::event_type ev, void* arg)
{
  (void)w; (void)v;
  roller_events_type* c = static_cast<roller_events_type*>(arg);
  c->down += ev == widget::event_down ? 1 : 0;
  c->tap  += ev == widget::event_tap ? 1 : 0;
}

} // namespace


TEST_CASE(widget_roller_select_and_wrap)
{
  head::memory<40, 62> h;
  {
    roller_type rol(h, roller_config());
    rol.init();
    rol.set_options(roller_options, 6U);
    CHECK_EQ(rol.get_count(), 6U);
    CHECK_EQ(rol.get_selected(), 0U);
    CHECK(count_in(h, roller_slot(0), color::blue) > 300U);       // center slot
    CHECK(count_in(h, roller_slot(0), color::yellow) > 0U);       // its text
    CHECK_EQ(count_in(h, roller_slot(-1), color::white), 0U);     // nothing before the first option
    CHECK_EQ(count_in(h, roller_slot(-2), color::white), 0U);
    CHECK(count_in(h, roller_slot(1), color::white) > 0U);
    CHECK(count_in(h, roller_slot(2), color::white) > 0U);
    CHECK_EQ(count_in(h, roller_slot(1), color::blue), 0U);

    // a new selection draws only the slots whose text changes
    rol.set_selected(1U);
    CHECK(count_in(h, roller_slot(-1), color::white) > 0U);
    CHECK_EQ(count_in(h, roller_slot(-2), color::white), 0U);
    h.reset_counters();
    rol.refresh();                                                // nothing changed
    CHECK_EQ(h.pixel_set_count(), 0U);
    rol.set_selected(99U);                                        // clamped
    CHECK_EQ(rol.get_selected(), 5U);
    CHECK_EQ(count_in(h, roller_slot(1), color::white), 0U);      // nothing after the last option
    CHECK_EQ(rol.get_value(), 5);                                 // the index without a range
  }
  {
    // wrap: the last option before the first, fade: the outer slots are not in the text color
    roller_type rol(h, roller_config(true, true));
    rol.init();
    rol.set_options(roller_options, 6U);
    CHECK(count_in(h, roller_slot(0), color::yellow) > 0U);
    for (std::int16_t k = -2; k <= 2; ++k) {
      if (k != 0) {
        const rect_type r = roller_slot(k);
        CHECK_EQ(count_in(h, r, color::white), 0U);
        CHECK(count_in(h, r, color::black) < static_cast<std::size_t>(r.width() * r.height()));
      }
    }
  }
}


TEST_CASE(widget_roller_delta_equals_redraw)
{
  // selection changes, also wrapped, with fade and border, equal a full redraw
  for (int mode = 0; mode < 2; ++mode) {
    head::memory<40, 64> a, b;
    roller_type ra(a, roller_config(mode == 1, mode == 1, mode == 1 ? color::gray : color::none, { 0, 0, 40, 64 }));
    roller_type rb(b, roller_config(mode == 1, mode == 1, mode == 1 ? color::gray : color::none, { 0, 0, 40, 64 }));
    ra.init(); rb.init();
    ra.set_options(roller_options, 6U);
    rb.set_options(roller_options, 6U);
    CHECK_SAME_BUFFER(a, b);
    const std::uint16_t walk[] = { 1U, 2U, 5U, 4U, 0U, 3U, 5U, 0U };
    for (std::size_t i = 0U; i < sizeof(walk) / sizeof(walk[0]); ++i) {
      ra.set_selected(walk[i]);
      rb.set_selected(walk[i]);
      rb.redraw();
      CHECK_SAME_BUFFER(a, b);
    }
  }
}


TEST_CASE(widget_roller_range_format)
{
  // a range draws the same as the options with the expected texts
  static const char* const minutes[] = { "00", "01", "02", "03", "04", "05", "06", "07", "08", "09", "10" };
  static const char* const temps[]   = { "-01.5", "-01.0", "-00.5", "00.0", "00.5", "01.0", "01.5" };
  head::memory<40, 62> a, b;
  roller_type ra(a, roller_config());
  roller_type rb(b, roller_config());
  ra.init(); rb.init();
  ra.set_range(0, 10, 1, 0U, 2U);
  rb.set_options(minutes, 11U);
  CHECK_EQ(ra.get_count(), 11U);
  for (std::uint16_t i = 0U; i < 11U; ++i) {
    ra.set_selected(i);
    rb.set_selected(i);
    CHECK_SAME_BUFFER(a, b);
  }
  ra.set_range(-15, 15, 5, 1U, 2U);
  rb.set_options(temps, 7U);
  CHECK_EQ(ra.get_count(), 7U);
  for (std::uint16_t i = 0U; i < 7U; ++i) {
    ra.set_selected(i);
    rb.set_selected(i);
    CHECK_SAME_BUFFER(a, b);
  }

  // values: rounded to the nearest step and clamped
  ra.set_value(7);
  CHECK_EQ(ra.get_selected(), 4U);
  CHECK_EQ(ra.get_value(), 5);
  ra.set_value(-100);
  CHECK_EQ(ra.get_value(), -15);
  ra.set_value(100);
  CHECK_EQ(ra.get_value(), 15);
  ra.set_range(0, 10, 3);                                         // 0, 3, 6, 9
  CHECK_EQ(ra.get_count(), 4U);
  ra.set_value(10);
  CHECK_EQ(ra.get_value(), 9);
  ra.set_range(5, 4, 1);                                          // empty
  CHECK_EQ(ra.get_count(), 0U);
}


TEST_CASE(widget_roller_touch)
{
  head::memory<40, 62> h;
  roller_type rol(h, roller_config());
  rol.init();
  rol.set_options(roller_options, 6U);
  roller_events_type cnt = { 0, 0 };
  rol.set_event_handler(count_roller_event, &cnt);

  // dragging up selects the next options, one per line height, clamped at the ends
  widget::base::event({ 20, 30 }, widget::event_down);
  CHECK_EQ(rol.get_selected(), 0U);                               // the touch down selects nothing
  widget::base::event({ 20, 25 }, widget::event_down);
  CHECK_EQ(rol.get_selected(), 0U);
  widget::base::event({ 20, 18 }, widget::event_down);
  CHECK_EQ(rol.get_selected(), 1U);
  widget::base::event({ 20, 6 }, widget::event_down);
  CHECK_EQ(rol.get_selected(), 2U);
  widget::base::event({ 20, 55 }, widget::event_down);
  CHECK_EQ(rol.get_selected(), 0U);
  widget::base::event({ 20, 55 }, widget::event_up);
  CHECK_EQ(cnt.down, 5);

  // a tap on an outer slot selects its option, on the center or an empty slot nothing changes
  widget::base::event({ 20, roller_y(2) }, widget::event_tap);
  CHECK_EQ(rol.get_selected(), 2U);
  widget::base::event({ 20, roller_y(0) }, widget::event_tap);
  CHECK_EQ(rol.get_selected(), 2U);
  widget::base::event({ 20, roller_y(-1) }, widget::event_tap);
  CHECK_EQ(rol.get_selected(), 1U);
  widget::base::event({ 20, roller_y(-2) }, widget::event_tap);   // empty slot
  CHECK_EQ(rol.get_selected(), 1U);
  CHECK_EQ(cnt.tap, 4);
  CHECK(count_in(h, roller_slot(0), color::blue) > 300U);

  // a new drag starts at the actual selection
  widget::base::event({ 20, 30 }, widget::event_down);
  widget::base::event({ 20, 40 }, widget::event_down);
  CHECK_EQ(rol.get_selected(), 1U);
  widget::base::event({ 20, 50 }, widget::event_down);
  CHECK_EQ(rol.get_selected(), 0U);
  widget::base::event({ 20, 50 }, widget::event_up);
}


TEST_CASE(widget_roller_touch_wrap)
{
  head::memory<40, 62> h;
  roller_type rol(h, roller_config(true));
  rol.init();
  rol.set_options(roller_options, 6U);
  widget::base::event({ 20, 30 }, widget::event_down);
  widget::base::event({ 20, 42 }, widget::event_down);            // down: the previous option, wrapped
  CHECK_EQ(rol.get_selected(), 5U);
  widget::base::event({ 20, 58 }, widget::event_down);
  CHECK_EQ(rol.get_selected(), 4U);
  widget::base::event({ 20, 2 }, widget::event_down);             // up over the end
  CHECK_EQ(rol.get_selected(), 2U);
  widget::base::event({ 20, 2 }, widget::event_up);
  rol.set_selected(0U);
  widget::base::event({ 20, roller_y(-2) }, widget::event_tap);   // the slot shows the option 4
  CHECK_EQ(rol.get_selected(), 4U);
}


TEST_CASE(widget_roller_focus)
{
  head::memory<40, 62> h;
  roller_type rol(h, roller_config());
  rol.init();
  rol.set_options(roller_options, 6U);
  roller_events_type cnt = { 0, 0 };
  rol.set_event_handler(count_roller_event, &cnt);

  // focus: frame in the text color, NEXT walks the options and wraps, PREV stops at the first
  CHECK(widget::base::focus(widget::event_next) == &rol);
  CHECK_EQ(rol.get_selected(), 0U);
  CHECK_EQ(h.pixel({ 0, 10 }), color::white);                     // frame
  widget::base::focus(widget::event_next);
  CHECK_EQ(rol.get_selected(), 1U);
  for (int i = 0; i < 4; ++i) {
    widget::base::focus(widget::event_next);
  }
  CHECK_EQ(rol.get_selected(), 5U);
  CHECK(widget::base::focus(widget::event_next) == &rol);
  CHECK_EQ(rol.get_selected(), 0U);
  CHECK(widget::base::focus(widget::event_prev) == &rol);
  CHECK_EQ(rol.get_selected(), 0U);

  // ENTER accepts: reported, the focus moves on (alone: back to the roller)
  widget::base::focus(widget::event_next);
  CHECK(widget::base::focus(widget::event_tap) == &rol);
  CHECK_EQ(cnt.tap, 1);
  CHECK_EQ(rol.get_selected(), 1U);

  // with a second widget the focus moves on
  const widget::button::config_type bt_cfg = { { 0, 0, 20, 10 }, 0U, &test_font, nullptr, color::white, color::gray, color::red, color::none, nullptr, color::none };
  head::memory<20, 10> hb;
  widget::button bt(hb, bt_cfg);
  bt.init();
  CHECK(widget::base::focus(widget::event_tap) == &bt);
  CHECK_EQ(cnt.tap, 2);
  CHECK_EQ(h.pixel({ 0, 10 }), color::black);                     // frame removed
  CHECK_EQ(rol.get_selected(), 1U);
}


TEST_CASE(widget_roller_mono)
{
  // 1 bit display: the center slot is inverted, the texts show in both states
  head::memory<40, 62> m;
  head::framebuffer<40, 62, 1, color::format_L1> fb(m);
  fb.init();
  const roller_type::config_type cfg = { { 0, 0, 40, 62 }, &test_font, 0U, 3U, true, false, color::white, color::black, color::black, color::white, color::none };
  roller_type rol(fb, cfg);
  rol.init();
  rol.set_options(roller_options, 6U);
  // 3 slots, vertically centered: same rects as the slots -1 .. 1 of 5
  for (std::int16_t k = -1; k <= 1; ++k) {
    const rect_type r = roller_slot(k);
    CHECK(count_in(m, r, color::white) > 0U);
    CHECK(count_in(m, r, color::black) > 0U);
    if (k == 0) {
      CHECK(count_in(m, r, color::white) > count_in(m, r, color::black));   // inverted
    }
    else {
      CHECK(count_in(m, r, color::white) < count_in(m, r, color::black));
    }
  }
  CHECK_EQ(count_in(m, { 1, 1, 39, 13 }, color::white), 0U);     // empty space above the slots
}


///////////////////////////////////////////////////////////////////////////////
// C H A R T
//

namespace {

typedef widget::chart<> chart_t;    // the types of all charts

// deterministic pseudo random numbers of the chart tests
struct chart_rng
{
  std::uint32_t s;
  std::uint32_t next() { s = s * 1103515245U + 12345U; return (s >> 16) & 0x7FFFU; }
  std::int16_t  value(std::int16_t lower, std::int16_t upper)
  {
    // 1 / 8 NONE, some values outside the range
    if ((next() % 8U) == 0U) {
      return chart_t::NONE;
    }
    return static_cast<std::int16_t>(lower - 5 + static_cast<std::int32_t>(next() % static_cast<std::uint32_t>(upper - lower + 11)));
  }
};

typedef head::memory<64, 40> chart_head;

enum chart_op { chart_push, chart_set_value, chart_set_values };

// apply random changes to a chart (delta drawn) and its twin (redrawn after every step), both must be identical
template <std::uint16_t Points, std::uint8_t Series>
void chart_delta_check(const chart_t::config_type& cfg, chart_op op, bool aa, std::uint32_t seed, int steps)
{
  chart_head a, b;
  widget::chart<Points, Series> ca(a, cfg), cb(b, cfg);
  ca.anti_aliasing_enable(aa);
  cb.anti_aliasing_enable(aa);
  ca.init();
  cb.init();
  chart_rng rng = { seed };
  for (int n = 0; n < steps; ++n) {
    std::int16_t vals[Points];
    for (std::uint16_t i = 0U; i < Points; ++i) {
      vals[i] = rng.value(cfg.range_lower, cfg.range_upper);
    }
    const std::uint8_t series = static_cast<std::uint8_t>(rng.next() % cfg.series_count);
    switch (op) {
      case chart_push :
        ca.push(vals, cfg.series_count);
        cb.push(vals, cfg.series_count);
        break;
      case chart_set_value : {
        const std::uint16_t index = static_cast<std::uint16_t>(rng.next() % Points);
        ca.set_value(series, index, vals[0]);
        cb.set_value(series, index, vals[0]);
        break;
      }
      default : {
        // keep most values, change a few runs
        for (std::uint16_t i = 0U; i < Points; ++i) {
          if ((rng.next() % 3U) != 0U) {
            vals[i] = cb.get_value(series, i);
          }
        }
        ca.set_values(series, vals, Points);
        cb.set_values(series, vals, Points);
        break;
      }
    }
    for (std::uint16_t i = 0U; i < Points; ++i) {
      CHECK_EQ(ca.get_value(series, i), cb.get_value(series, i));
    }
    cb.redraw();
    if (!CHECK_SAME_BUFFER(a, b)) {
      std::printf("    step %d, op %d, aa %d\n", n, static_cast<int>(op), aa ? 1 : 0);
      return;
    }
  }
}

const chart_t::series_type chart_lines[] = {
  { chart_t::LINE | chart_t::AREA,  color::cyan,   1U },
  { chart_t::LINE | chart_t::POINT, color::yellow, 2U }
};

const chart_t::series_type chart_bars[] = {
  { chart_t::BAR,                   color::red,    0U },
  { chart_t::BAR | chart_t::LINE,   color::green,  2U },
  { chart_t::BAR,                   color::blue,   0U }
};

const chart_t::series_type chart_xy[] = {
  { 0U,                             color::none,   0U },    // x values
  { chart_t::LINE | chart_t::POINT, color::cyan,   1U },
  { chart_t::POINT,                 color::yellow, 3U }
};

const chart_t::threshold_type chart_limits[] = { { 30, color::red }, { 80, color::orange } };

const char* const chart_days[] = { "a", "b", "c" };

chart_t::config_type chart_config(chart_t::mode_type mode, const chart_t::series_type* series, std::uint8_t series_count, bool stacked,
                                  std::int16_t lower, std::int16_t upper, const font::font_type* font = nullptr)
{
  const chart_t::config_type cfg = { { 2, 1, 62, 38 }, mode, lower, upper, 0, 100, series, series_count, stacked, 3U, 2U,
                                     chart_limits, 2U, font, 1U, chart_days, 3U,
                                     color::gray04, color::white, color::black, color::gray08 };
  return cfg;
}

} // namespace


TEST_CASE(widget_chart_bars_grid_threshold)
{
  head::memory<12, 8> h;
  static const chart_t::series_type series[] = { { chart_t::BAR, color::red, 0U } };
  static const chart_t::threshold_type limits[] = { { 4, color::yellow } };
  const chart_t::config_type cfg = { { 0, 0, 12, 8 }, chart_t::sweep, 0, 5, 0, 0, series, 1U, false, 0U, 1U,
                                     limits, 1U, nullptr, 0U, nullptr, 0U, color::gray04, color::white, color::darkgray, color::none };
  const vic_test::palette pal = { { { 'B', color::red }, { 'G', color::darkgray }, { 'g', color::gray04 }, { 'T', color::yellow } }, 4U, color::none };
  widget::chart<4U, 1U> c(h, cfg);
  c.init();
  CHECK_EQ(c.get_value(0U, 0U), chart_t::NONE);
  static const std::int16_t v[] = { 5, 2, 0, 3 };
  c.set_values(0U, v, 4U);
  // slots of 2, 3, 2, 3 pixel, bars of 3/4 slot, the zero bar is one pixel on the baseline
  CHECK_RASTER(h, pal,
    "GGGGGGGGGGGG",
    "GBGGGGGGGGGG",
    "TBTTTTTTTTTT",
    "gBggggggBBgg",
    "GBGBBGGGBBGG",
    "GBGBBGGGBBGG",
    "GBGBBGBGBBGG",
    "GGGGGGGGGGGG");

  // only the changed part of the slot is drawn: background, grid, threshold and bar of 3 x 3 pixel
  h.reset_counters();
  c.set_value(0U, 1U, 4);
  CHECK_EQ(c.get_value(0U, 1U), 4);
  CHECK_EQ(h.pixel_set_count(), 21U);
  CHECK_RASTER(h, pal,
    "GGGGGGGGGGGG",
    "GBGGGGGGGGGG",
    "TBTBBTTTTTTT",
    "gBgBBgggBBgg",
    "GBGBBGGGBBGG",
    "GBGBBGGGBBGG",
    "GBGBBGBGBBGG",
    "GGGGGGGGGGGG");

  // same value: nothing is drawn, invalid indexes are ignored
  h.reset_counters();
  c.set_value(0U, 1U, 4);
  c.set_value(0U, 4U, 1);
  c.set_value(1U, 0U, 1);
  CHECK_EQ(h.pixel_set_count(), 0U);
  CHECK_EQ(c.get_value(0U, 4U), chart_t::NONE);
  CHECK_EQ(c.get_value(1U, 0U), chart_t::NONE);

  // clear() removes all bars
  c.clear();
  CHECK_EQ(vic_test::count_pixels(h, color::red), 0U);
  CHECK(c.find({ 11, 7 }) == &c);
  CHECK(c.find({ 12, 7 }) == nullptr);
}


TEST_CASE(widget_chart_stacked)
{
  head::memory<8, 8> h;
  static const chart_t::series_type series[] = { { chart_t::BAR, color::red, 0U }, { chart_t::BAR, color::green, 0U } };
  const chart_t::config_type cfg = { { 0, 0, 8, 8 }, chart_t::sweep, 0, 5, 0, 0, series, 2U, true, 0U, 0U,
                                     nullptr, 0U, nullptr, 0U, nullptr, 0U, color::none, color::white, color::black, color::none };
  const vic_test::palette pal = { { { 'R', color::red }, { 'N', color::green }, { 'K', color::black } }, 3U, color::none };
  widget::chart<2U, 2U> c(h, cfg);
  c.init();
  static const std::int16_t s0[] = { 2, 1 };
  static const std::int16_t s1[] = { 3, chart_t::NONE };
  c.set_values(0U, s0, 2U);
  c.set_values(1U, s1, 2U);
  CHECK_RASTER(h, pal,
    "KKKKKKKK",
    "KNNKKKKK",
    "KNNKKKKK",
    "KNNKKKKK",
    "KNNKKKKK",
    "KRRKRRKK",
    "KRRKRRKK",
    "KKKKKKKK");
  // the lower bar grows, the upper one moves up and is clamped at the range
  c.set_value(0U, 0U, 3);
  CHECK_RASTER(h, pal,
    "KKKKKKKK",
    "KNNKKKKK",
    "KNNKKKKK",
    "KNNKKKKK",
    "KRRKKKKK",
    "KRRKRRKK",
    "KRRKRRKK",
    "KKKKKKKK");
}


TEST_CASE(widget_chart_line_gap)
{
  // 5 points over an area of 11 x 5 pixel (one pixel halo): x = 1, 4, 6, 9, 11 and y = 5 - value
  head::memory<13, 7> h;
  static const chart_t::series_type series[] = { { chart_t::LINE, color::white, 1U } };
  const chart_t::config_type cfg = { { 0, 0, 13, 7 }, chart_t::sweep, 0, 4, 0, 0, series, 1U, false, 0U, 0U,
                                     nullptr, 0U, nullptr, 0U, nullptr, 0U, color::none, color::white, color::black, color::none };
  widget::chart<5U, 1U> c(h, cfg);
  c.init();
  static const std::int16_t v[] = { 0, 4, 2, 2, chart_t::NONE };
  c.set_values(0U, v, 5U);
  CHECK_PIXELS(h, { { 1, 5 }, color::white }, { { 4, 1 }, color::white }, { { 6, 3 }, color::white }, { { 7, 3 }, color::white },
                  { { 9, 3 }, color::white }, { { 10, 3 }, color::black }, { { 11, 1 }, color::black }, { { 0, 5 }, color::black });
  // the last point closes the gap
  c.set_value(0U, 4U, 4);
  CHECK_PIXELS(h, { { 9, 3 }, color::white }, { { 11, 1 }, color::white });
  // NONE in the middle breaks the line in two
  c.set_value(0U, 2U, chart_t::NONE);
  CHECK_PIXELS(h, { { 6, 3 }, color::black }, { { 7, 3 }, color::black }, { { 4, 1 }, color::white }, { { 9, 3 }, color::white });
}


TEST_CASE(widget_chart_sweep_and_shift)
{
  head::memory<13, 7> h;
  static const chart_t::series_type series[] = { { chart_t::POINT, color::white, 0U } };    // one pixel
  chart_t::config_type cfg = { { 0, 0, 13, 7 }, chart_t::sweep, 0, 4, 0, 0, series, 1U, false, 0U, 0U,
                               nullptr, 0U, nullptr, 0U, nullptr, 0U, color::none, color::white, color::black, color::none };
  {
    // sweep: written from left to right, the point after the newest one is the gap
    widget::chart<5U, 1U> c(h, cfg);
    c.init();
    for (std::int16_t n = 0; n < 7; ++n) {
      c.push(n);
    }
    // 0 1 2 3 4 5 6 -> slots 5 6 NONE 3 4
    CHECK_EQ(c.get_value(0U, 0U), 5);
    CHECK_EQ(c.get_value(0U, 1U), 6);
    CHECK_EQ(c.get_value(0U, 2U), chart_t::NONE);
    CHECK_EQ(c.get_value(0U, 3U), 3);
    CHECK_EQ(c.get_value(0U, 4U), 4);
    CHECK_EQ(vic_test::count_pixels(h, color::white), 4U);
  }
  {
    // shift: the newest value is the right one
    cfg.mode = chart_t::shift;
    widget::chart<5U, 1U> c(h, cfg);
    c.init();
    for (std::int16_t n = 0; n < 7; ++n) {
      c.push(n);
    }
    CHECK_EQ(c.get_value(0U, 0U), 2);
    CHECK_EQ(c.get_value(0U, 4U), 6);
    CHECK_PIXELS(h, { { 1, 3 }, color::white }, { { 11, 1 }, color::white });   // 2 and 6 (clamped to 4)
  }
}


TEST_CASE(widget_chart_xy)
{
  // series 0 holds the x values, the oldest point drops
  head::memory<13, 7> h;
  static const chart_t::series_type series[] = { { 0U, color::none, 0U }, { chart_t::POINT, color::white, 0U } };
  const chart_t::config_type cfg = { { 0, 0, 13, 7 }, chart_t::xy, 0, 4, 0, 10, series, 2U, false, 0U, 0U,
                                     nullptr, 0U, nullptr, 0U, nullptr, 0U, color::none, color::white, color::black, color::none };
  widget::chart<3U, 2U> c(h, cfg);
  c.init();
  const std::int16_t p0[] = { 0, 0 }, p1[] = { 10, 4 }, p2[] = { 5, 2 }, p3[] = { 10, 0 };
  c.push(p0, 2U);
  c.push(p1, 2U);
  c.push(p2, 2U);
  CHECK_PIXELS(h, { { 1, 5 }, color::white }, { { 11, 1 }, color::white }, { { 6, 3 }, color::white });
  c.push(p3, 2U);
  CHECK_EQ(c.get_value(0U, 0U), 10);
  CHECK_EQ(c.get_value(1U, 0U), 4);
  CHECK_PIXELS(h, { { 1, 5 }, color::black }, { { 11, 1 }, color::white }, { { 6, 3 }, color::white }, { { 11, 5 }, color::white });
}


TEST_CASE(widget_chart_labels)
{
  // value labels left of the plot, x labels below, the plot starts right of the widest value label
  chart_head h;
  chart_t::config_type cfg = chart_config(chart_t::sweep, chart_lines, 2U, false, 0, 100, &test_font);
  widget::chart<16U, 2U> c(h, cfg);
  c.init();
  // "10.0" is 4 chars of 6 pixel, 2 pixel gap: the frame is at x = 2 + 24 + 2
  CHECK_PIXELS(h, { { 28, 1 }, color::gray08 }, { { 61, 1 }, color::gray08 }, { { 28, 28 }, color::gray08 }, { { 28, 7 }, color::gray08 });
  CHECK(vic_test::count_pixels(h, color::white) > 0U);
  // a new range changes the labels and the layout
  c.set_range(0, 5);
  CHECK_PIXELS(h, { { 28, 7 }, color::black }, { { 22, 7 }, color::gray08 });
}


TEST_CASE(widget_chart_delta_equals_redraw)
{
  for (int aa = 0; aa < 2; ++aa) {
    // line, area and wide lines with points, labels
    chart_delta_check<16U, 2U>(chart_config(chart_t::sweep, chart_lines, 2U, false, 0, 100, &test_font), chart_push,       aa != 0, 1U, 40);
    chart_delta_check<16U, 2U>(chart_config(chart_t::sweep, chart_lines, 2U, false, 0, 100),             chart_set_value,  aa != 0, 2U, 40);
    chart_delta_check<16U, 2U>(chart_config(chart_t::sweep, chart_lines, 2U, false, -50, 50),            chart_set_values, aa != 0, 3U, 20);
    chart_delta_check<16U, 2U>(chart_config(chart_t::shift, chart_lines, 2U, false, 0, 100),             chart_push,       aa != 0, 4U, 20);
    // bars side by side with a line on the bars, negative values
    chart_delta_check<8U, 3U>(chart_config(chart_t::sweep, chart_bars, 3U, false, -40, 60),              chart_push,       aa != 0, 5U, 30);
    chart_delta_check<8U, 3U>(chart_config(chart_t::sweep, chart_bars, 3U, false, -40, 60),              chart_set_value,  aa != 0, 6U, 40);
    // stacked bars
    chart_delta_check<8U, 3U>(chart_config(chart_t::sweep, chart_bars, 3U, true, -40, 60),               chart_set_value,  aa != 0, 7U, 40);
    chart_delta_check<8U, 3U>(chart_config(chart_t::sweep, chart_bars, 3U, true, -40, 60),               chart_set_values, aa != 0, 8U, 20);
    // xy plot
    chart_delta_check<12U, 3U>(chart_config(chart_t::xy, chart_xy, 3U, false, 0, 100),                   chart_push,       aa != 0, 9U, 40);
    chart_delta_check<12U, 3U>(chart_config(chart_t::xy, chart_xy, 3U, false, 0, 100),                   chart_set_value,  aa != 0, 10U, 40);
  }
}


TEST_CASE(widget_chart_delta_pixels)
{
  // a sweep push draws only the region of the changed points, not the plot
  chart_head h;
  widget::chart<16U, 2U> c(h, chart_config(chart_t::sweep, chart_lines, 2U, false, 0, 100));
  c.init();
  for (std::int16_t n = 0; n < 10; ++n) {
    const std::int16_t v[2] = { static_cast<std::int16_t>(40 + n), static_cast<std::int16_t>(60 - n) };
    c.push(v, 2U);
  }
  h.reset_counters();
  c.redraw();
  const std::size_t full = h.pixel_set_count();
  h.reset_counters();
  const std::int16_t v[2] = { 52, 47 };
  c.push(v, 2U);
  CHECK(h.pixel_set_count() > 0U);
  CHECK(h.pixel_set_count() < full / 3U);
}


///////////////////////////////////////////////////////////////////////////////
// M E S S A G E   B O X
//

namespace {

typedef head::memory<128, 64> msgbox_head;

// sharp corners, no border, no caption font: LCD 6x8, a line is 8 pixel high, a char 6 pixel wide
widget::msgbox::config_type msgbox_config(std::uint16_t max_width = 0U, color::value_type icon = color::none)
{
  const widget::msgbox::config_type cfg = { max_width, 0U, 2U, &test_font, nullptr,
                                            color::white, color::gray, color::none,
                                            color::yellow, color::blue,
                                            color::green, color::red, icon };
  return cfg;
}

// the rect of all pixels which differ from bg
template<typename Head>
rect_type drawn_rect(const Head& h, color::value_type bg)
{
  rect_type r = { static_cast<std::int16_t>(h.screen_width()), static_cast<std::int16_t>(h.screen_height()), 0, 0 };
  for (std::int16_t y = 0; y < static_cast<std::int16_t>(h.screen_height()); ++y) {
    for (std::int16_t x = 0; x < static_cast<std::int16_t>(h.screen_width()); ++x) {
      if (h.pixel({ x, y }) != bg) {
        r.left   = (x < r.left)        ? x : r.left;
        r.top    = (y < r.top)         ? y : r.top;
        r.right  = (x + 1 > r.right)   ? static_cast<std::int16_t>(x + 1) : r.right;
        r.bottom = (y + 1 > r.bottom)  ? static_cast<std::int16_t>(y + 1) : r.bottom;
      }
    }
  }
  return r;
}

// close callback log
struct msgbox_log_type {
  int           count;    // calls
  std::uint8_t  result;   // last result
  bool          open;     // is_open() in the callback
  bool          chain;    // show the next message on result 0
};

void on_msgbox_close(widget::msgbox& box, std::uint8_t result, void* arg)
{
  msgbox_log_type* log = static_cast<msgbox_log_type*>(arg);
  log->count++;
  log->result = result;
  log->open   = box.is_open();
  if (log->chain && (result == 0U)) {
    log->chain = false;
    box.show(nullptr, "next");
  }
}

} // namespace


TEST_CASE(widget_msgbox_layout)
{
  {
    // closed: draws nothing, takes no events
    msgbox_head h;
    const color::value_type bg = h.pixel({ 0, 0 });
    widget::msgbox mb(h, msgbox_config());
    mb.init();
    CHECK_EQ(h.pixel_set_count(), 0U);
    CHECK(!mb.is_open());
    CHECK(widget::base::event({ 64, 32 }, widget::event_tap) == nullptr);

    // "Hi" (12 pixel) and an "OK" button (12 + 2 * 8 pixel): 28 + 2 * 2 wide, 2 + 8 + 2 + 10 + 2 high, centered
    mb.show(nullptr, "Hi");
    CHECK(mb.is_open());
    CHECK((drawn_rect(h, bg) == rect_type{ 48, 20, 80, 44 }));
    CHECK(count_in(h, { 50, 22, 62, 30 }, color::white) > 0U);              // the text
    // the button is selected: inverted, color_text with the caption in color_button
    CHECK(count_in(h, { 50, 32, 78, 42 }, color::white) > 200U);
    CHECK(count_in(h, { 50, 32, 78, 42 }, color::green) > 0U);
    CHECK_EQ(count_in(h, { 50, 32, 78, 42 }, color::white) + count_in(h, { 50, 32, 78, 42 }, color::green), 280U);
    // redraw() / init() of the open box draw it again
    h.reset_counters();
    mb.init();
    CHECK(h.pixel_set_count() >= 32U * 24U);
  }
  {
    // wrapped to max_width 40: "aa bb" (30 pixel) fits, "aa bb cc" (48) not: 2 lines, 34 x 32
    msgbox_head h;
    const color::value_type bg = h.pixel({ 0, 0 });
    widget::msgbox mb(h, msgbox_config(40U));
    mb.show(nullptr, "aa bb cc dd");
    CHECK((drawn_rect(h, bg) == rect_type{ 47, 16, 81, 48 }));
    CHECK(count_in(h, { 49, 18, 79, 26 }, color::white) > 0U);              // line 1
    CHECK(count_in(h, { 49, 26, 79, 34 }, color::white) > 0U);              // line 2
  }
  {
    // 10 lines don't fit: 6 lines fill the screen height, a line break at the end adds an empty line
    msgbox_head h;
    const color::value_type bg = h.pixel({ 0, 0 });
    widget::msgbox mb(h, msgbox_config());
    mb.show(nullptr, "1\n2\n3\n4\n5\n6\n7\n8\n9\n10");
    const rect_type r = drawn_rect(h, bg);
    CHECK_EQ(r.top, 0);
    CHECK_EQ(r.bottom, 64);
    // no text, no buttons: an empty box of 2 * padding
    mb.close();
    msgbox_head h2;
    widget::msgbox mb2(h2, msgbox_config());
    mb2.show(nullptr, nullptr, widget::msgbox::ICON_NONE, nullptr);
    CHECK((drawn_rect(h2, bg) == rect_type{ 62, 30, 66, 34 }));
  }
  {
    // caption bar, border and rounded corners: "Title" (30 pixel) is the widest part,
    // 1 + 2 + 30 + 2 + 1 wide, 1 + 10 (caption) + 2 + 8 + 2 + 10 + 2 + 1 high
    msgbox_head h;
    const color::value_type bg = h.pixel({ 0, 0 });
    widget::msgbox::config_type cfg = msgbox_config();
    cfg.radius       = 3U;
    cfg.color_border = color::cyan;
    widget::msgbox mb(h, cfg);
    mb.show("Title", "Hi");
    CHECK((drawn_rect(h, bg) == rect_type{ 46, 14, 82, 50 }));
    CHECK_PIXELS(h, { { 46, 14 }, bg }, { { 81, 49 }, bg }, { { 64, 14 }, color::cyan }, { { 46, 32 }, color::cyan });
    CHECK(count_in(h, { 47, 15, 81, 25 }, color::blue) > 150U);             // caption bar
    CHECK(count_in(h, { 47, 15, 81, 25 }, color::yellow) > 0U);             // caption
    CHECK_EQ(count_in(h, { 47, 25, 81, 49 }, color::blue), 0U);
    CHECK(count_in(h, { 47, 25, 81, 49 }, color::gray) > 0U);
    // anti aliased corners and icon stay inside the box
    msgbox_head h2;
    widget::msgbox mb2(h2, cfg);
    mb2.anti_aliasing_enable(true);
    mb2.show("Title", "Hi", widget::msgbox::ICON_QUESTION, "Yes\nNo");
    const rect_type r = drawn_rect(h2, bg);
    CHECK(r.left >= 0);
    CHECK_EQ(r.left + r.right, 128);
    CHECK_EQ(r.top + r.bottom, 64);
  }
}


TEST_CASE(widget_msgbox_touch)
{
  msgbox_head h;
  // a button below the box and one in a corner, the box is created last
  const widget::button::config_type under_cfg  = { { 40, 20, 88, 44 }, 0U, &test_font, nullptr, color::white, color::darkgray, color::magenta, color::none, nullptr, color::none };
  const widget::button::config_type corner_cfg = { { 0, 0, 10, 10 },   0U, &test_font, nullptr, color::white, color::darkgray, color::magenta, color::none, nullptr, color::none };
  widget::button under(h, under_cfg);
  widget::button corner(h, corner_cfg);
  under.init();
  corner.init();
  event_count_type cnt = { 0, 0, 0, 0 };
  corner.set_event_handler(count_event, &cnt);
  widget::msgbox mb(h, msgbox_config());
  msgbox_log_type log = { 0, 0xEEU, false, false };
  mb.set_on_close(on_msgbox_close, &log);

  // closed: transparent for events
  CHECK(widget::base::event({ 5, 5 }, widget::event_tap) == &corner);
  CHECK(widget::base::event({ 64, 32 }, widget::event_tap) == &under);
  CHECK_EQ(cnt.tap, 1);

  // "Yes" (18 + 16) and "No": 2 * 34 + 2 = 70 + 4 = 74 wide, buttons at x 29 and 65, y 32
  mb.show(nullptr, "Hi", widget::msgbox::ICON_NONE, "Yes\nNo", 1U);
  const rect_type b0 = { 29, 32, 63, 42 };
  const rect_type b1 = { 65, 32, 99, 42 };
  CHECK((mb.get_button_rect(0U) == b0));
  CHECK((mb.get_button_rect(1U) == b1));
  CHECK_EQ(mb.get_selected(), 1U);
  CHECK(count_in(h, b0, color::green) > 250U);                              // normal
  CHECK(count_in(h, b1, color::white) > 250U);                              // selected: inverted

  // the open box takes every event, also outside of it
  CHECK(widget::base::event({ 5, 5 }, widget::event_tap) == &mb);
  CHECK(widget::base::event({ 5, 5 }, widget::event_down) == &mb);
  CHECK(!corner.is_pressed());
  CHECK_EQ(cnt.tap, 1);
  CHECK(mb.is_open());

  // down / up on a button: pressed look, released, the selection stays
  CHECK(widget::base::event({ 40, 36 }, widget::event_down) == &mb);
  CHECK(count_in(h, b0, color::red) > 250U);
  widget::base::event({ 40, 36 }, widget::event_up);
  CHECK_EQ(count_in(h, b0, color::red), 0U);
  CHECK(count_in(h, b0, color::green) > 250U);
  CHECK_EQ(mb.get_selected(), 1U);

  // taps beside the buttons are ignored
  widget::base::event({ 64, 25 }, widget::event_tap);
  widget::base::event({ 64, 37 }, widget::event_tap);                     // between the buttons
  widget::base::event({ 5, 5 }, widget::event_tap);
  CHECK(mb.is_open());
  CHECK_EQ(log.count, 0);
  CHECK_EQ(mb.get_result(), widget::msgbox::RESULT_NONE);

  // a tap on button 0 closes the box with result 0, the callback runs with the box closed
  CHECK(widget::base::event({ 40, 36 }, widget::event_tap) == &mb);
  CHECK(!mb.is_open());
  CHECK_EQ(log.count, 1);
  CHECK_EQ(log.result, 0U);
  CHECK(!log.open);
  CHECK_EQ(mb.get_result(), 0U);

  // closed: the widgets get the events again
  CHECK(widget::base::event({ 64, 32 }, widget::event_tap) == &under);
  CHECK(widget::base::event({ 5, 5 }, widget::event_tap) == &corner);
  CHECK_EQ(cnt.tap, 2);

  // a long tap closes too
  mb.show(nullptr, "Hi", widget::msgbox::ICON_NONE, "Yes\nNo");
  CHECK_EQ(mb.get_selected(), 0U);
  widget::base::event({ 80, 36 }, widget::event_long_tap);
  CHECK(!mb.is_open());
  CHECK_EQ(log.count, 2);
  CHECK_EQ(log.result, 1U);
}


TEST_CASE(widget_msgbox_focus)
{
  msgbox_head h;
  const widget::button::config_type b_cfg = { { 0, 0, 10, 10 }, 0U, &test_font, nullptr, color::white, color::darkgray, color::magenta, color::none, nullptr, color::none };
  widget::button b(h, b_cfg);
  b.init();
  widget::msgbox mb(h, msgbox_config());
  msgbox_log_type log = { 0, 0xEEU, false, false };
  mb.set_on_close(on_msgbox_close, &log);

  // the closed box is not focusable
  CHECK(widget::base::focus(widget::event_next) == &b);
  CHECK(widget::base::focus(widget::event_next) == &b);

  // the open box takes the focus: NEXT / PREV select the buttons, wrapping around
  mb.show(nullptr, "Hi", widget::msgbox::ICON_NONE, "A\nB\nC", 1U);
  CHECK(mb.has_focus());
  CHECK(!b.has_focus());
  CHECK_EQ(mb.get_selected(), 1U);
  CHECK(widget::base::focus(widget::event_next) == &mb);
  CHECK_EQ(mb.get_selected(), 2U);
  CHECK(widget::base::focus(widget::event_next) == &mb);
  CHECK_EQ(mb.get_selected(), 0U);
  CHECK(widget::base::focus(widget::event_prev) == &mb);
  CHECK_EQ(mb.get_selected(), 2U);

  // ENTER down shows the pressed look, up releases it, the tap closes with the selected button
  widget::base::focus(widget::event_down);
  CHECK(vic_test::count_pixels(h, color::red) > 0U);
  widget::base::focus(widget::event_up);
  CHECK_EQ(vic_test::count_pixels(h, color::red), 0U);
  CHECK(mb.is_open());
  CHECK(widget::base::focus(widget::event_tap) == &mb);
  CHECK(!mb.is_open());
  CHECK_EQ(log.count, 1);
  CHECK_EQ(log.result, 2U);
  CHECK(b.has_focus());                                                    // the focus is back
  CHECK(widget::base::focus(widget::event_next) == &b);

  // a long ENTER closes too, a default button out of range selects the first one
  mb.show(nullptr, "Hi", widget::msgbox::ICON_NONE, "A\nB", 7U);
  CHECK_EQ(mb.get_selected(), 0U);
  widget::base::focus(widget::event_long_tap);
  CHECK_EQ(log.count, 2);
  CHECK_EQ(log.result, 0U);

  // a box without buttons takes all focus events, close() reports RESULT_NONE
  mb.show(nullptr, "Wait", widget::msgbox::ICON_NONE, nullptr);
  CHECK(widget::base::focus(widget::event_tap) == &mb);
  CHECK(widget::base::focus(widget::event_next) == &mb);
  CHECK(mb.is_open());
  mb.close();
  CHECK(!mb.is_open());
  CHECK_EQ(log.count, 3);
  CHECK_EQ(log.result, widget::msgbox::RESULT_NONE);
  CHECK(b.has_focus());

  // the destructor of an open box gives the focus back without the callback
  {
    widget::msgbox mb2(h, msgbox_config());
    mb2.set_on_close(on_msgbox_close, &log);
    mb2.show(nullptr, "Hi");
    CHECK(mb2.has_focus());
  }
  CHECK(b.has_focus());
  CHECK_EQ(log.count, 3);
}


TEST_CASE(widget_msgbox_close_and_chain)
{
  msgbox_head h;
  widget::msgbox mb(h, msgbox_config());
  msgbox_log_type log = { 0, 0xEEU, false, true };
  mb.set_on_close(on_msgbox_close, &log);

  // the close callback shows the next message: "first" (30 pixel) is 34 wide, the button at x 50
  mb.show(nullptr, "first");
  widget::base::event({ 64, 37 }, widget::event_tap);
  CHECK_EQ(log.count, 1);
  CHECK_EQ(log.result, 0U);
  CHECK(mb.is_open());
  CHECK(mb.has_focus());

  // a show() on an open box closes it first
  mb.show(nullptr, "third");
  CHECK_EQ(log.count, 2);
  CHECK_EQ(log.result, widget::msgbox::RESULT_NONE);
  CHECK(mb.is_open());

  // close() with an own result, a closed box isn't closed again
  mb.close(5U);
  CHECK_EQ(log.count, 3);
  CHECK_EQ(log.result, 5U);
  CHECK_EQ(mb.get_result(), 5U);
  mb.close();
  CHECK_EQ(log.count, 3);
  CHECK_EQ(mb.get_result(), 5U);
  CHECK(!mb.has_focus());

  // without a callback the box just closes
  mb.set_on_close(nullptr);
  mb.show(nullptr, "x");
  mb.close();
  CHECK(!mb.is_open());
  CHECK_EQ(log.count, 3);
}


TEST_CASE(widget_msgbox_icons)
{
  // the icon is two lines high (16 pixel), the disc has a radius of 7, the glyph has a 1 pixel stroke:
  // "x" (6 pixel) right of it, no buttons: 2 + 16 + 2 + 6 + 2 wide, 2 + 16 + 2 high, the icon at 52 / 24
  const color::value_type std_color[4] = { 0xFF1E88E5U, 0xFFFFB300U, 0xFFE53935U, 0xFF1E88E5U };
  for (std::uint8_t icon = widget::msgbox::ICON_INFO; icon <= widget::msgbox::ICON_QUESTION; ++icon) {
    msgbox_head h;
    const color::value_type bg = h.pixel({ 0, 0 });
    widget::msgbox mb(h, msgbox_config());
    mb.show(nullptr, "x", icon, nullptr);
    CHECK((drawn_rect(h, bg) == rect_type{ 50, 22, 78, 42 }));
    const color::value_type c = std_color[icon - 1U];
    CHECK(count_in(h, { 52, 24, 68, 40 }, c) > 70U);
    CHECK_EQ(vic_test::count_pixels(h, c), count_in(h, { 52, 24, 68, 40 }, c));
    // the glyph is cut out in the box color, at the center
    CHECK_PIXELS(h, { { 59, 31 }, color::gray }, { { 59, 25 }, c });
    // one color for all icons
    msgbox_head h2;
    widget::msgbox mb2(h2, msgbox_config(0U, color::magenta));
    mb2.show(nullptr, "x", icon, nullptr);
    CHECK_EQ(vic_test::count_pixels(h2, c), 0U);
    CHECK_EQ(vic_test::count_pixels(h2, color::magenta), count_in(h, { 52, 24, 68, 40 }, c));
  }
  {
    // XPM icon, 4 x 2: 2 + 4 + 2 + 6 + 2 wide, 2 + 8 + 2 high, the icon at the body top
    msgbox_head h;
    widget::msgbox mb(h, msgbox_config());
    static const char* xpm[] = { "4 2 2 1", "a c #FF0000", "  c None", "aaaa", " aa " };
    mb.show(nullptr, "x", xpm, nullptr);
    CHECK_EQ(vic_test::count_pixels(h, color::red), 6U);
    CHECK_PIXELS(h, { { 58, 28 }, color::red }, { { 61, 28 }, color::red }, { { 59, 29 }, color::red }, { { 58, 29 }, color::gray });
    // the XPM renderer takes no events
    CHECK(widget::base::event({ 58, 28 }, widget::event_tap) == &mb);
  }
  {
    // larger icons scale, the glyph stroke grows
    msgbox_head h;
    widget::msgbox::config_type cfg = msgbox_config();
    cfg.font = &ti_font_12;
    widget::msgbox mb(h, cfg);
    mb.anti_aliasing_enable(true);
    mb.show(nullptr, nullptr, widget::msgbox::ICON_ERROR, nullptr);
    CHECK(vic_test::count_pixels(h, std_color[2]) > 200U);
  }
}


TEST_CASE(widget_msgbox_delta)
{
  // the reference: the box drawn with button "B" selected
  msgbox_head ref;
  {
    widget::msgbox m(ref, msgbox_config());
    m.show(nullptr, "Hi", widget::msgbox::ICON_INFO, "A\nB", 1U);
  }
  msgbox_head h;
  widget::msgbox mb(h, msgbox_config());
  mb.show(nullptr, "Hi", widget::msgbox::ICON_INFO, "A\nB", 0U);
  CHECK_EQ(mb.get_selected(), 0U);

  // NEXT draws only the two buttons (22 x 10 each) and gives the same picture
  h.reset_counters();
  widget::base::focus(widget::event_next);
  CHECK_EQ(mb.get_selected(), 1U);
  CHECK(h.pixel_set_count() >= 2U * 22U * 10U);
  CHECK(h.pixel_set_count() <= 2U * (22U * 10U + 6U * 8U));
  CHECK_SAME_BUFFER(h, ref);

  // press and release draw one button
  h.reset_counters();
  widget::base::focus(widget::event_down);
  CHECK(h.pixel_set_count() >= 22U * 10U);
  CHECK(h.pixel_set_count() <= 22U * 10U + 6U * 8U);
  h.reset_counters();
  widget::base::event({ 0, 0 }, widget::event_up);
  CHECK(h.pixel_set_count() <= 22U * 10U + 6U * 8U);
  CHECK_SAME_BUFFER(h, ref);
  // a second up draws nothing
  h.reset_counters();
  widget::base::event({ 0, 0 }, widget::event_up);
  CHECK_EQ(h.pixel_set_count(), 0U);
}


TEST_CASE(widget_keyboard_keep_focus)
{
  // numeric pad, 3 x 4 keys of 10 x 10 pixel, the bottom row is '.', '0' and enter
  head::memory<96, 30> t;
  widget::editfield ti(t, editfield_config(&test_font, 0U, 0U));
  head::memory<30, 40> h;
  const kb_type::layout_type* layouts[] = { &kb_type::layout_numeric() };
  kb_type kb(h, keyboard_config(layouts, 1U, { 0, 0, 30, 40 }));
  const widget::button::config_type bt_cfg = { { 0, 0, 20, 10 }, 0U, &test_font, nullptr, color::white, color::gray, color::red, color::none, nullptr, color::none };
  head::memory<20, 10> hb;
  widget::button bt(hb, bt_cfg);
  ti.init(); kb.init(); bt.init();
  const widget::editor::config_type ed_cfg = { &kb, &ti };
  widget::editor ed(t, ed_cfg);
  event_count_type cnt = { 0, 0, 0, 0 };
  ed.set_event_handler(count_event, &cnt);
  kb.keep_focus();

  // PREV at the first key wraps to the last key, NEXT at the last key back to the first one
  CHECK(widget::base::focus(widget::event_next) == &kb);
  CHECK(widget::base::focus(widget::event_prev) == &kb);
  CHECK(count_in(h, { 20, 30, 30, 40 }, color::red) > 50U);
  CHECK_EQ(count_in(h, { 0, 0, 10, 10 }, color::red), 0U);
  CHECK(widget::base::focus(widget::event_next) == &kb);
  CHECK(count_in(h, { 0, 0, 10, 10 }, color::red) > 50U);
  widget::base::focus(widget::event_tap);                       // '1'
  CHECK(strcmp(ti.get_text(), "1") == 0);

  // enter keeps the focus, the editor reports the end
  widget::base::focus(widget::event_prev);
  CHECK(widget::base::focus(widget::event_tap) == &kb);
  CHECK_EQ(kb.get_key(), kb_type::KEY_ENTER);
  CHECK_EQ(cnt.tap, 1);
  CHECK(kb.has_focus());
  CHECK(!bt.has_focus());

  // without keep_focus() the focus passes on again
  kb.keep_focus(false);
  CHECK(widget::base::focus(widget::event_tap) == &bt);
}


///////////////////////////////////////////////////////////////////////////////
// T E X T   I N P U T
//

namespace {

// 104 x 64, sharp corners, no border, padding 2, LCD 6x8 (8 pixel high, 6 wide), QWERTY + symbols:
// caption bar 0..10, field 2..102 x 12..24, keyboard 2..102 x 26..62, 4 rows of 9 pixel, a unit is 10 pixel
typedef head::memory<104, 64> textinput_head;

widget::textinput::config_type textinput_config()
{
  const widget::textinput::config_type cfg = { { 0, 0, 0, 0 }, 0U, 2U, 0U, 0U, 0U, &test_font, nullptr, nullptr, 0U,
                                               color::white, color::gray, color::none,
                                               color::yellow, color::blue,
                                               color::black, color::cyan,
                                               color::darkgray, color::green, color::red, color::black };
  return cfg;
}

// close callback log
struct textinput_log_type {
  int   count;        // calls
  bool  accepted;     // last result
  bool  open;         // is_open() in the callback
  char  text[16];     // get_text() in the callback
};

void on_textinput_close(widget::textinput& box, bool accepted, void* arg)
{
  textinput_log_type* log = static_cast<textinput_log_type*>(arg);
  log->count++;
  log->accepted = accepted;
  log->open     = box.is_open();
  std::size_t n = 0U;
  for (const char* t = box.get_text(); (*t != 0) && (n < sizeof(log->text) - 1U); ++t) {
    log->text[n++] = *t;
  }
  log->text[n] = 0;
}

// key centers of the QWERTY layout in the textinput_head
const vertex_type ti_key_q      = { 7, 30 };
const vertex_type ti_key_w      = { 17, 30 };
const vertex_type ti_key_a      = { 12, 39 };
const vertex_type ti_key_shift  = { 9, 48 };
const vertex_type ti_key_bs     = { 94, 48 };
const vertex_type ti_key_switch = { 12, 57 };
const vertex_type ti_key_cancel = { 27, 57 };
const vertex_type ti_key_space  = { 52, 57 };
const vertex_type ti_key_enter  = { 92, 57 };

} // namespace


TEST_CASE(widget_textinput_layout)
{
  textinput_head h;
  const color::value_type bg = h.pixel({ 0, 0 });
  widget::textinput in(h, textinput_config());
  CHECK((in.get_field_rect() == rect_type{ 2, 12, 102, 24 }));
  CHECK((in.get_keyboard_rect() == rect_type{ 2, 26, 102, 62 }));

  // closed: draws nothing, takes no events
  in.init();
  CHECK_EQ(h.pixel_set_count(), 0U);
  CHECK(!in.is_open());
  CHECK(widget::base::event({ 50, 30 }, widget::event_tap) == nullptr);
  CHECK(widget::base::event({ 50, 18 }, widget::event_tap) == nullptr);

  // open: the whole screen, caption bar, field with the text, keys
  in.show("Find", "ab");
  CHECK(in.is_open());
  CHECK((drawn_rect(h, bg) == rect_type{ 0, 0, 104, 64 }));
  CHECK(count_in(h, { 0, 0, 104, 10 }, color::blue) > 600U);              // caption bar
  CHECK(count_in(h, { 2, 1, 40, 9 }, color::yellow) > 0U);               // caption
  CHECK_EQ(count_in(h, { 0, 10, 104, 64 }, color::blue), 0U);
  CHECK(count_in(h, { 2, 12, 102, 24 }, color::white) > 0U);             // the text in the field
  CHECK(count_in(h, { 2, 12, 102, 24 }, color::cyan) > 0U);              // the cursor
  CHECK(count_in(h, { 2, 26, 102, 44 }, color::darkgray) > 1000U);       // char keys
  CHECK(count_in(h, { 82, 53, 102, 62 }, color::green) > 100U);          // enter is a special key
  CHECK(strcmp(in.get_text(), "ab") == 0);

  // redraw() / init() of the open box draw it again
  h.reset_counters();
  in.init();
  CHECK(h.pixel_set_count() >= 104U * 64U);

  // a configured rect: the box stays inside it
  textinput_head h2;
  widget::textinput::config_type cfg = textinput_config();
  cfg.rect         = { 10, 4, 94, 60 };
  cfg.radius       = 3U;
  cfg.color_border = color::magenta;
  widget::textinput in2(h2, cfg);
  CHECK((in2.get_field_rect() == rect_type{ 13, 17, 91, 29 }));
  CHECK((in2.get_keyboard_rect() == rect_type{ 13, 31, 91, 57 }));
  in2.show(nullptr);
  CHECK((drawn_rect(h2, bg) == rect_type{ 10, 4, 94, 60 }));
  CHECK_PIXELS(h2, { { 10, 4 }, bg }, { { 93, 59 }, bg }, { { 50, 4 }, color::magenta }, { { 10, 30 }, color::magenta });
  CHECK_EQ(in2.get_text()[0], 0);
  in2.close();
  in.close();
}


TEST_CASE(widget_textinput_touch)
{
  textinput_head h;
  // a button below the box, the box is created last
  const widget::button::config_type under_cfg = { { 0, 0, 104, 64 }, 0U, &test_font, nullptr, color::white, color::darkgray, color::magenta, color::none, nullptr, color::none };
  widget::button under(h, under_cfg);
  under.init();
  event_count_type cnt = { 0, 0, 0, 0 };
  under.set_event_handler(count_event, &cnt);
  widget::textinput in(h, textinput_config());
  textinput_log_type log = { 0, false, false, "" };
  in.set_on_close(on_textinput_close, &log);

  // closed: transparent for events
  CHECK(widget::base::event({ 50, 30 }, widget::event_tap) == &under);
  CHECK_EQ(cnt.tap, 1);

  // typing: chars, shift, backspace, space
  in.show("Find", "ab");
  tap(ti_key_q);
  tap(ti_key_w);
  CHECK(strcmp(in.get_text(), "abqw") == 0);
  tap(ti_key_bs);
  tap(ti_key_shift);
  tap(ti_key_a);
  tap(ti_key_space);
  CHECK(strcmp(in.get_text(), "abqA ") == 0);
  CHECK_EQ(cnt.tap, 1);                                                   // nothing reached the button

  // the open box takes every event: caption, padding and the key gaps
  CHECK(widget::base::event({ 50, 5 }, widget::event_tap) == &in);
  CHECK(widget::base::event({ 1, 40 }, widget::event_tap) == &in);
  CHECK(widget::base::event({ 50, 18 }, widget::event_tap) != &under);   // the field
  CHECK_EQ(cnt.tap, 1);

  // enter accepts: closed in the callback, the text stays readable
  tap(ti_key_enter);
  CHECK(!in.is_open());
  CHECK_EQ(log.count, 1);
  CHECK(log.accepted);
  CHECK(!log.open);
  CHECK(strcmp(log.text, "abqA ") == 0);
  CHECK(in.is_accepted());
  CHECK(strcmp(in.get_text(), "abqA ") == 0);
  CHECK(widget::base::event({ 50, 30 }, widget::event_tap) == &under);

  // cancel restores the text of show()
  in.show(nullptr, "xy");
  tap(ti_key_q);
  tap(ti_key_cancel);
  CHECK_EQ(log.count, 2);
  CHECK(!log.accepted);
  CHECK(!in.is_accepted());
  CHECK(strcmp(log.text, "xy") == 0);

  // a long tap on enter cancels too
  in.show(nullptr, "xy");
  tap(ti_key_q);
  tap(ti_key_enter, widget::event_long_tap);
  CHECK_EQ(log.count, 3);
  CHECK(!log.accepted);
  CHECK(strcmp(log.text, "xy") == 0);

  // the next show() starts without shift and with the first layout
  in.show(nullptr, nullptr);
  tap(ti_key_shift);
  in.close(true);
  CHECK_EQ(log.count, 4);
  CHECK(log.accepted);
  in.show(nullptr, nullptr);
  tap(ti_key_q);
  CHECK(strcmp(in.get_text(), "q") == 0);
  tap(ti_key_switch);
  in.close();
  CHECK_EQ(log.count, 5);
  CHECK(strcmp(log.text, "") == 0);
  in.show(nullptr, nullptr);
  tap(ti_key_q);
  CHECK(strcmp(in.get_text(), "q") == 0);

  // show() on an open box closes it first, not accepted
  in.show("next", "z");
  CHECK_EQ(log.count, 6);
  CHECK(!log.accepted);
  CHECK(in.is_open());
  CHECK(strcmp(in.get_text(), "z") == 0);

  // close() cancels, a second close() does nothing
  in.close();
  in.close();
  CHECK_EQ(log.count, 7);
  CHECK(!log.accepted);
  CHECK(strcmp(in.get_text(), "z") == 0);
}


TEST_CASE(widget_textinput_focus)
{
  textinput_head h;
  const widget::button::config_type bt_cfg = { { 0, 0, 20, 10 }, 0U, &test_font, nullptr, color::white, color::darkgray, color::magenta, color::none, nullptr, color::none };
  widget::button bt(h, bt_cfg);
  bt.init();
  widget::textinput in(h, textinput_config());
  textinput_log_type log = { 0, false, false, "" };
  in.set_on_close(on_textinput_close, &log);

  // a touch application: nothing has the focus, the box takes none, no key is drawn focused
  in.show(nullptr, nullptr);
  CHECK(widget::base::focus(widget::event_tap) == nullptr);
  CHECK_EQ(count_in(h, in.get_keyboard_rect(), color::red), 0U);
  in.close();

  // with a focused widget the keyboard takes the focus at show()
  CHECK(widget::base::focus(widget::event_next) == &bt);
  in.show(nullptr, nullptr);
  CHECK(!bt.has_focus());
  CHECK(count_in(h, { 2, 26, 12, 35 }, color::red) > 50U);              // 'q' drawn focused
  widget::base* const kb = widget::base::focus(widget::event_tap);
  CHECK(kb != nullptr);
  CHECK(kb != &bt);
  CHECK(kb != &in);
  CHECK(strcmp(in.get_text(), "q") == 0);

  // PREV wraps to enter, NEXT back to 'q': the focus stays in the box
  CHECK(widget::base::focus(widget::event_prev) == kb);
  CHECK(count_in(h, { 82, 53, 102, 62 }, color::red) > 100U);
  CHECK(widget::base::focus(widget::event_next) == kb);
  widget::base::focus(widget::event_tap);
  CHECK(strcmp(in.get_text(), "qq") == 0);
  for (int i = 0; i < 40; ++i) {
    CHECK(widget::base::focus(widget::event_next) == kb);
  }
  CHECK(!bt.has_focus());

  // enter closes the box, the focus goes back to the button: 35 keys, 40 x NEXT from 'q' is 'y', 6 x PREV enter
  for (int i = 0; i < 6; ++i) {
    widget::base::focus(widget::event_prev);
  }
  CHECK(count_in(h, { 82, 53, 102, 62 }, color::red) > 100U);
  widget::base::focus(widget::event_down);
  widget::base::focus(widget::event_up);
  widget::base::focus(widget::event_tap);
  CHECK(!in.is_open());
  CHECK_EQ(log.count, 2);
  CHECK(log.accepted);
  CHECK(strcmp(log.text, "qq") == 0);
  CHECK(bt.has_focus());
  CHECK(widget::base::focus(widget::event_next) == &bt);                 // the closed box takes no focus
}
