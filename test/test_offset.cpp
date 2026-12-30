///////////////////////////////////////////////////////////////////////////////
// \brief Tests of the screen offset drv::set_offset()
// The MIPI DCS controllers are checked with a model of the controller (GRAM, address window, MADCTL and vertical
// scrolling): the test compares the visible picture and not only the commands
///////////////////////////////////////////////////////////////////////////////

#include <vector>

#include "vic_test.h"
#include "io_stub.h"

#include "dc.h"
#include "head/memory.h"
#include "head/dummy.h"
#include "head/skeleton.h"
#include "head/framebuffer.h"
#include "head/multihead.h"
#include "head/MIPI_DCS.h"
#include "head/ILI9325.h"
#include "head/SSD1306.h"
#include "head/SSD1322.h"
#include "head/SSD1327.h"
#include "head/SSD1331.h"
#include "head/SSD1351.h"
#include "head/ST7565.h"
#include "head/ST7920.h"
#include "head/PCD8544.h"
#include "head/RGB565.h"
#include "head/AMOLED.h"
#include "head/UC8151.h"

using namespace vic;

namespace {

// a color for every position, which survives the RGB565 format
color::value_type pattern(int x, int y, int width)
{
  return color::RGB565_to_color(static_cast<std::uint16_t>(1 + x + (y * width)));
}


// model of a MIPI DCS controller, fed by the write hook
struct mipi_model {
  int  lines, columns;              // GRAM size
  std::vector<std::uint16_t> gram;
  int  cmd, count;
  int  arg[8];
  int  c0, c1, r0, r1, c, r;        // address window and pointer, as the host sees it
  int  madctl, tfa, vsa, bfa, vsp;
  bool scroll, high;
  int  high_byte, definitions;

  void reset(int gram_lines, int gram_columns)
  {
    lines = gram_lines; columns = gram_columns;
    gram.assign(static_cast<std::size_t>(lines * columns), 0U);
    cmd = -1; count = 0; c0 = c1 = r0 = r1 = c = r = 0; madctl = 0; tfa = 0; vsa = lines; bfa = 0; vsp = 0;
    scroll = false; high = true; high_byte = 0; definitions = 0;
  }

  // GRAM cell of a host address
  std::uint16_t& cell(int column, int row)
  {
    int gc = ((madctl & 0x20) != 0) ? row : column;
    int gl = ((madctl & 0x20) != 0) ? column : row;
    gc = ((madctl & 0x40) != 0) ? (columns - 1 - gc) : gc;
    gl = ((madctl & 0x80) != 0) ? (lines - 1 - gl) : gl;
    return gram[static_cast<std::size_t>((gl * columns) + gc)];
  }

  // what the panel shows where the host address is without scrolling
  std::uint16_t shown(int column, int row)
  {
    int gc = ((madctl & 0x20) != 0) ? row : column;
    int gl = ((madctl & 0x20) != 0) ? column : row;
    gc = ((madctl & 0x40) != 0) ? (columns - 1 - gc) : gc;
    gl = ((madctl & 0x80) != 0) ? (lines - 1 - gl) : gl;
    if (scroll && (gl >= tfa) && (gl < (tfa + vsa))) {
      gl = tfa + ((((gl - tfa) + (vsp - tfa)) % vsa + vsa) % vsa);
    }
    return gram[static_cast<std::size_t>((gl * columns) + gc)];
  }

  void write(std::uint32_t option, const std::uint8_t* data, std::size_t length)
  {
    if (option == 0U) {
      cmd   = data[length - 1U];
      count = 0;
      high  = true;
      if (cmd == 0x2C) { c = c0; r = r0; }
      if (cmd == 0x33) { ++definitions; }
      return;
    }
    for (std::size_t i = 0U; i < length; ++i) {
      const int b = data[i];
      if (cmd == 0x2C) {
        if (high) { high_byte = b; high = false; continue; }
        high = true;
        cell(c, r) = static_cast<std::uint16_t>((high_byte << 8) | b);
        if (++c > c1) { c = c0; if (++r > r1) { r = r0; } }
        continue;
      }
      if (count < 8) { arg[count] = b; }
      ++count;
      if ((cmd == 0x2A) && (count == 4)) { c0 = (arg[0] << 8) | arg[1]; c1 = (arg[2] << 8) | arg[3]; }
      if ((cmd == 0x2B) && (count == 4)) { r0 = (arg[0] << 8) | arg[1]; r1 = (arg[2] << 8) | arg[3]; }
      if ((cmd == 0x36) && (count == 1)) { madctl = b; }
      if ((cmd == 0x33) && (count == 4)) { tfa = (arg[0] << 8) | arg[1]; vsa = (arg[2] << 8) | arg[3]; bfa = lines - tfa - vsa; }
      if ((cmd == 0x33) && (count == 6)) { bfa = (arg[4] << 8) | arg[5]; }
      if ((cmd == 0x37) && (count == 2)) { vsp = (arg[0] << 8) | arg[1]; scroll = true; }
    }
  }
};

mipi_model model;

void model_write(io::handle_type, std::uint32_t option, const std::uint8_t* data, std::size_t length)
{
  if (length > 0U) {
    model.write(option, data, length);
  }
}


// fill the head with the pattern and compare the visible picture with some offsets
template<class Head>
void check_mipi(int lines, int columns, bool along_x, int offset_x, int offset_y)
{
  static const int steps[] = { 0, 1, 7, -1, 100, 0 };
  io_stub::clear();
  model.reset(lines, columns);
  io_stub::set_write_hook(model_write);
  Head h(nullptr);
  h.init();
  const int w = h.screen_width(), ht = h.screen_height();
  dc d(h);
  std::vector<color::value_type> row(static_cast<std::size_t>(w));
  for (int y = 0; y < ht; ++y) {
    for (int x = 0; x < w; ++x) { row[static_cast<std::size_t>(x)] = pattern(x, y, w); }
    d.blit({ 0, static_cast<std::int16_t>(y), static_cast<std::int16_t>(w), static_cast<std::int16_t>(y + 1) }, &row[0], static_cast<std::size_t>(w));
  }
  int wrong = 0;
  for (std::size_t s = 0U; s < sizeof(steps) / sizeof(steps[0]); ++s) {
    const std::int16_t o = static_cast<std::int16_t>(steps[s]);
    CHECK(h.set_offset(along_x ? vertex_type({ o, 0 }) : vertex_type({ 0, o })));
    CHECK_EQ(model.tfa + model.vsa + model.bfa, lines);
    for (int y = 0; y < ht; y += 3) {
      for (int x = 0; x < w; x += 3) {
        const int mx = along_x ? (((x + o) % w + w) % w) : x;
        const int my = along_x ? y : (((y + o) % ht + ht) % ht);
        wrong += (model.shown(x + offset_x, y + offset_y) != color::color_to_RGB565(pattern(mx, my, w))) ? 1 : 0;
      }
    }
  }
  CHECK_EQ(wrong, 0);
  CHECK_EQ(model.definitions, 1);         // the scrolling area is set once

  // the other direction is not possible and leaves the offset
  CHECK(h.set_offset(along_x ? vertex_type({ 5, 0 }) : vertex_type({ 0, 5 })));
  const int vsp = model.vsp;
  CHECK(!h.set_offset(along_x ? vertex_type({ 0, 5 }) : vertex_type({ 5, 0 })));
  CHECK(!h.set_offset({ 5, 5 }));
  CHECK_EQ(model.vsp, vsp);

  // drawing goes on in memory coordinates, also directly behind the command (the memory write has to be started again)
  d.set_color(color::white);
  d.plot({ 10, 10 });
  CHECK(h.set_offset(along_x ? vertex_type({ 6, 0 }) : vertex_type({ 0, 6 })));
  d.plot({ 11, 10 });
  CHECK_EQ(model.cell(10 + offset_x, 10 + offset_y), 0xFFFFU);
  CHECK_EQ(model.cell(11 + offset_x, 10 + offset_y), 0xFFFFU);

  // a new init sets the scrolling area again
  h.init();
  CHECK(h.set_offset({ 0, 0 }));
  CHECK_EQ(model.definitions, 2);
  io_stub::clear();
}


// the bytes which are written by an offset, -1 if the head returns false
template<class Head>
long written(Head& h, vertex_type position, const std::uint8_t* expected, std::size_t length)
{
  io_stub::clear();
  if (!h.set_offset(position)) {
    return (io_stub::written_size() == 0U) ? -1L : -2L;
  }
  if (io_stub::written_size() != length) {
    return -3L;
  }
  for (std::size_t i = 0U; i < length; ++i) {
    if (io_stub::written()[i] != expected[i]) {
      return -4L;
    }
  }
  return static_cast<long>(length);
}


// head without the function, or with the x direction only like a bar display, records what arrives
template<bool Along_X>
class panel : public head::memory<16, 8>
{
public:
  virtual bool set_offset(vertex_type position)
  {
    return (Along_X && (position.y == 0)) ? head::memory<16, 8>::set_offset(position) : false;
  }
};


// the visible picture behind a framebuffer has to be the pattern with the offset
template<class Head>
int wrong_pixels(const Head& h, int ox, int oy)
{
  int wrong = 0;
  for (int y = 0; y < 8; ++y) {
    for (int x = 0; x < 16; ++x) {
      wrong += (h.visible({ static_cast<std::int16_t>(x), static_cast<std::int16_t>(y) }) != pattern((x + ox) % 16, (y + oy) % 8, 16)) ? 1 : 0;
    }
  }
  return wrong;
}

template<class Head, color::format_type Format>
void check_framebuffer(bool hardware)
{
  Head h;
  head::framebuffer<16, 8, 2U, Format> fb(h);
  fb.init();
  dc d(fb);
  for (std::int16_t y = 0; y < 8; ++y) {
    for (std::int16_t x = 0; x < 16; ++x) {
      d.set_color(pattern(x, y, 16));
      d.plot({ x, y });
    }
  }
  CHECK_EQ(wrong_pixels(h, 0, 0), 0);
  static const vertex_type o[] = { { 3, 0 }, { 4, 0 }, { 4, 5 }, { 0, 7 }, { 15, 0 }, { 0, 0 }, { 15, 7 }, { 2, 0 } };
  for (std::size_t i = 0U; i < sizeof(o) / sizeof(o[0]); ++i) {
    h.reset_counters();
    CHECK(fb.set_offset(o[i]));
    d.present();
    CHECK_EQ(wrong_pixels(h, o[i].x, o[i].y), 0);
    if (hardware && (i == 1U)) {
      CHECK_EQ(h.blit_pixels(), 0U);        // from { 3, 0 } to { 4, 0 }: the display does it, nothing is transferred
    }
  }
  // a pixel is drawn in memory coordinates and appears at its place on the screen, only this pixel is transferred
  h.reset_counters();
  d.set_color(color::white);
  d.plot({ 1, 3 });                         // offset { 2, 0 }: wrapped around to the right edge
  CHECK_EQ(color::color_to_RGB565(h.visible({ 15, 3 })), 0xFFFFU);
  CHECK_EQ(h.blit_pixels(), 1U);
}

} // namespace


TEST_CASE(offset_default)
{
  // heads without the function
  head::dummy<8, 8> du;
  CHECK(!du.set_offset({ 0, 0 }));
  CHECK(!du.set_offset({ 1, 0 }));
  head::skeleton<8, 8> sk(nullptr);
  CHECK(!sk.set_offset({ 1, 0 }));
  head::PCD8544<> pcd(nullptr);
  CHECK(!pcd.set_offset({ 0, 1 }));
  head::ST7920<> st(nullptr);
  CHECK(!st.set_offset({ 0, 1 }));
  static std::uint16_t raw[8 * 8];
  head::RGB565<8, 8> rgb(raw);
  CHECK(!rgb.set_offset({ 0, 1 }));
  head::memory<8, 8> m;
  head::multihead<8, 8, 1> multi = { { m, { 0, 0 } } };
  CHECK(!multi.set_offset({ 1, 0 }));
}


TEST_CASE(offset_memory)
{
  head::memory<16, 8> m;
  dc d(m);
  for (std::int16_t y = 0; y < 8; ++y) {
    for (std::int16_t x = 0; x < 16; ++x) {
      d.set_color(pattern(x, y, 16));
      d.plot({ x, y });
    }
  }
  CHECK_EQ(wrong_pixels(m, 0, 0), 0);
  CHECK(m.set_offset({ 5, 0 }));    CHECK_EQ(wrong_pixels(m, 5, 0), 0);
  CHECK(m.set_offset({ 0, 3 }));    CHECK_EQ(wrong_pixels(m, 0, 3), 0);
  CHECK(m.set_offset({ 5, 3 }));    CHECK_EQ(wrong_pixels(m, 5, 3), 0);
  CHECK(m.set_offset({ -1, -1 }));  CHECK_EQ(wrong_pixels(m, 15, 7), 0);
  CHECK(m.set_offset({ 37, 17 }));  CHECK_EQ(wrong_pixels(m, 5, 1), 0);
  CHECK_EQ(m.pixel({ 0, 0 }), pattern(0, 0, 16));     // the memory itself is unchanged
  CHECK_EQ(m.visible({ 16, 0 }), color::none);
  CHECK(m.set_offset({ 0, 0 }));    CHECK_EQ(wrong_pixels(m, 0, 0), 0);
}


TEST_CASE(offset_framebuffer)
{
  check_framebuffer<panel<false>, color::format_ARGB8888>(false);
  check_framebuffer<panel<false>, color::format_RGB565>(false);
  check_framebuffer<panel<true>,  color::format_ARGB8888>(true);
  check_framebuffer<panel<true>,  color::format_RGB565>(true);

  // another plane is shown with the offset, too
  panel<false> h;
  head::framebuffer<16, 8, 2U> fb(h);
  dc d(fb);
  CHECK(fb.set_offset({ 3, 2 }));
  CHECK(fb.framebuffer_set_access(1U));
  d.set_color(color::red);
  d.plot({ 3, 2 });
  CHECK(fb.framebuffer_set_display(1U));
  CHECK_EQ(h.pixel({ 0, 0 }), color::red);
}


TEST_CASE(offset_MIPI_DCS)
{
  using namespace head;
  // the bar display in all orientations, 142 of 168 columns
  check_mipi<MIPI_DCS<MIPI_DCS_NV3007, 142, 428, drv::orientation_0,    false, false, false, 12U, 0U>>(428, 168, false, 12, 0);
  check_mipi<MIPI_DCS<MIPI_DCS_NV3007, 142, 428, drv::orientation_0m,   false, false, false, 12U, 0U>>(428, 168, false, 12, 0);
  check_mipi<MIPI_DCS<MIPI_DCS_NV3007, 142, 428, drv::orientation_180,  false, false, false, 14U, 0U>>(428, 168, false, 14, 0);
  check_mipi<MIPI_DCS<MIPI_DCS_NV3007, 142, 428, drv::orientation_180m, false, false, false, 14U, 0U>>(428, 168, false, 14, 0);
  check_mipi<MIPI_DCS<MIPI_DCS_NV3007, 428, 142, drv::orientation_90,   false, false, false, 0U, 14U>>(428, 168, true, 0, 14);
  check_mipi<MIPI_DCS<MIPI_DCS_NV3007, 428, 142, drv::orientation_90m,  false, false, false, 0U, 14U>>(428, 168, true, 0, 14);
  check_mipi<MIPI_DCS<MIPI_DCS_NV3007, 428, 142, drv::orientation_270,  false, false, false, 0U, 12U>>(428, 168, true, 0, 12);
  check_mipi<MIPI_DCS<MIPI_DCS_NV3007_165, 428, 142, drv::orientation_270m, false, false, false, 0U, 12U>>(428, 168, true, 0, 12);
  // panels which are smaller than the GRAM: the lines beside the panel are fixed
  check_mipi<MIPI_DCS<MIPI_DCS_ST7789, 240, 240, drv::orientation_0>>(320, 240, false, 0, 0);
  check_mipi<MIPI_DCS<MIPI_DCS_ST7789, 240, 240, drv::orientation_180, false, true, false, 0U, 80U>>(320, 240, false, 0, 80);
  check_mipi<MIPI_DCS<MIPI_DCS_ST7789, 240, 240, drv::orientation_270, false, true, false, 80U, 0U>>(320, 240, true, 80, 0);
  // the other controllers
  check_mipi<MIPI_DCS<MIPI_DCS_ILI9341, 320, 240, drv::orientation_90>>(320, 240, true, 0, 0);
  check_mipi<MIPI_DCS<MIPI_DCS_ILI9342C, 320, 240, drv::orientation_0>>(240, 320, false, 0, 0);
  check_mipi<MIPI_DCS<MIPI_DCS_ILI9342E, 240, 320, drv::orientation_270>>(240, 320, true, 0, 0);
  check_mipi<MIPI_DCS<MIPI_DCS_GC9A01, 240, 240, drv::orientation_180>>(240, 240, false, 0, 0);
  check_mipi<MIPI_DCS<MIPI_DCS_JD9853, 320, 172, drv::orientation_270, true, true, false, 0U, 34U>>(320, 240, true, 0, 34);
  check_mipi<MIPI_DCS<MIPI_DCS_ST7796, 320, 480, drv::orientation_0>>(480, 320, false, 0, 0);
  check_mipi<MIPI_DCS<MIPI_DCS_ILI9488, 480, 320, drv::orientation_90, true, false, false>>(480, 320, true, 0, 0);

  // GC9107: the scrolling area is the panel, 128 or 160 lines
  check_mipi<MIPI_DCS<MIPI_DCS_GC9107, 128, 128, drv::orientation_0>>(128, 128, false, 0, 0);
  check_mipi<MIPI_DCS<MIPI_DCS_GC9107, 128, 160, drv::orientation_180>>(160, 128, false, 0, 0);
  check_mipi<MIPI_DCS<MIPI_DCS_GC9107, 160, 128, drv::orientation_270>>(160, 128, true, 0, 0);
  MIPI_DCS<MIPI_DCS_GC9107, 128, 128, drv::orientation_0, true, true, false, 2U, 1U> atom(nullptr);
  static const std::uint8_t small[] = { 0x33U, 0x00U, 0x00U, 0x00U, 0x80U, 0x00U, 0x00U, 0x37U, 0x00U, 0x05U };
  CHECK_EQ(written(atom, { 0, 5 }, small, sizeof(small)), 10L);

  // the bytes of the bar display in landscape: 33h with the whole GRAM, 37h, the area only once
  MIPI_DCS<MIPI_DCS_NV3007, 428, 142, drv::orientation_90, false, false, false, 0U, 14U> bar(nullptr);
  static const std::uint8_t first[]  = { 0x33U, 0x00U, 0x00U, 0x01U, 0xACU, 0x00U, 0x00U, 0x37U, 0x01U, 0x2CU };
  static const std::uint8_t second[] = { 0x37U, 0x00U, 0x00U };
  CHECK_EQ(written(bar, { 300, 0 }, first, sizeof(first)), 10L);
  CHECK_EQ(written(bar, { 428, 0 }, second, sizeof(second)), 3L);
  CHECK_EQ(written(bar, { 0, 1 }, second, sizeof(second)), -1L);
  // the GC9A01 has no bottom area
  MIPI_DCS<MIPI_DCS_GC9A01, 240, 240> gc(nullptr);
  static const std::uint8_t round[] = { 0x33U, 0x00U, 0x00U, 0x00U, 0xF0U, 0x37U, 0x00U, 0x02U };
  CHECK_EQ(written(gc, { 0, 2 }, round, sizeof(round)), 8L);
  // no scrolling
  MIPI_DCS<MIPI_DCS_ST7735, 128, 160> st(nullptr);
  CHECK_EQ(written(st, { 0, 0 }, nullptr, 0U), -1L);
  CHECK_EQ(written(st, { 0, 1 }, nullptr, 0U), -1L);
}


TEST_CASE(offset_start_line)
{
  using namespace head;
  // SSD1306 / SH1106 on SPI: the orientation mirrors the COM outputs, so the line is the same
  SSD1306<128, 64, drv::orientation_0,   SSD1306_SPI4> oled(nullptr);
  SSD1306<128, 64, drv::orientation_180, SSD1306_SPI4> oled_180(nullptr);
  SSD1306<128, 32, drv::orientation_0,   SSD1306_SPI4> oled_32(nullptr);
  static const std::uint8_t ssd_5[]  = { 0x45U };
  static const std::uint8_t ssd_63[] = { 0x7FU };
  CHECK_EQ(written(oled,     { 0, 5 },  ssd_5,  1U), 1L);
  CHECK_EQ(written(oled,     { 0, -1 }, ssd_63, 1U), 1L);
  CHECK_EQ(written(oled_180, { 0, 5 },  ssd_5,  1U), 1L);
  CHECK_EQ(written(oled,     { 5, 0 },  nullptr, 0U), -1L);
  CHECK_EQ(written(oled_32,  { 0, 5 },  nullptr, 0U), -1L);

  // turned by 90 / 270 degrees the rows are the logical columns, the head mirrors the RAM address then
  SSD1306<64, 128, drv::orientation_90,   SSD1306_SPI4> oled_90(nullptr);
  SSD1306<64, 128, drv::orientation_270,  SSD1306_SPI4> oled_270(nullptr);
  static const std::uint8_t ssd_59[] = { 0x7BU };
  CHECK_EQ(written(oled_90,  { 5, 0 }, ssd_5,  1U), 1L);
  CHECK_EQ(written(oled_270, { 5, 0 }, ssd_59, 1U), 1L);
  CHECK_EQ(written(oled_90,  { 0, 5 }, nullptr, 0U), -1L);
  // SH1107: the start line moves the columns, all orientations are done by the head
  SSD1306<128, 128, drv::orientation_0,   SSD1306_SPI4, true, true, SSD1306_CTRL_SH1107> sh(nullptr);
  SSD1306<128, 128, drv::orientation_180, SSD1306_SPI4, true, true, SSD1306_CTRL_SH1107> sh_180(nullptr);
  SSD1306<128, 128, drv::orientation_90,  SSD1306_SPI4, true, true, SSD1306_CTRL_SH1107> sh_90(nullptr);
  SSD1306<128, 128, drv::orientation_270, SSD1306_SPI4, true, true, SSD1306_CTRL_SH1107> sh_270(nullptr);
  SSD1306<64, 128,  drv::orientation_0,   SSD1306_SPI4, true, true, SSD1306_CTRL_SH1107> sh_64(nullptr);
  static const std::uint8_t dc_5[]   = { 0xDCU, 0x05U };
  static const std::uint8_t dc_123[] = { 0xDCU, 0x7BU };
  CHECK_EQ(written(sh,     { 5, 0 }, dc_5,   2U), 2L);
  CHECK_EQ(written(sh_180, { 5, 0 }, dc_123, 2U), 2L);
  CHECK_EQ(written(sh_90,  { 0, 5 }, dc_123, 2U), 2L);
  CHECK_EQ(written(sh_270, { 0, 5 }, dc_5,   2U), 2L);
  CHECK_EQ(written(sh,     { 0, 5 }, nullptr, 0U), -1L);
  CHECK_EQ(written(sh_64,  { 5, 0 }, nullptr, 0U), -1L);

  // ST7565: the head mirrors and rotates the memory address itself
  ST7565<ST7565_ST7565, 128, 64, drv::orientation_0>   lcd(nullptr);
  ST7565<ST7565_ST7565, 128, 64, drv::orientation_180> lcd_180(nullptr);
  ST7565<ST7565_ST7565, 64, 128, drv::orientation_90>  lcd_90(nullptr);
  ST7565<ST7565_ST7565, 64, 128, drv::orientation_270> lcd_270(nullptr);
  ST7565<ST7565_ST7565, 128, 32>                       lcd_32(nullptr);
  static const std::uint8_t st_59[] = { 0x7BU };
  static const std::uint8_t st_0[]  = { 0x40U };
  CHECK_EQ(written(lcd,     { 0, 5 }, ssd_5, 1U), 1L);
  CHECK_EQ(written(lcd_180, { 0, 5 }, st_59, 1U), 1L);
  CHECK_EQ(written(lcd_180, { 0, 0 }, st_0,  1U), 1L);
  CHECK_EQ(written(lcd_90,  { 5, 0 }, ssd_5, 1U), 1L);
  CHECK_EQ(written(lcd_270, { 5, 0 }, st_59, 1U), 1L);
  CHECK_EQ(written(lcd_90,  { 0, 5 }, nullptr, 0U), -1L);
  CHECK_EQ(written(lcd_32,  { 0, 5 }, nullptr, 0U), -1L);

  // SSD1322: 128 rows only
  SSD1322<256, 64>                            gray(nullptr);
  SSD1322<256, 128>                           gray_128(nullptr);
  SSD1322<256, 128, drv::orientation_0m>      gray_0m(nullptr);
  static const std::uint8_t a1_5[]   = { 0xA1U, 0x05U };
  static const std::uint8_t a1_123[] = { 0xA1U, 0x7BU };
  CHECK_EQ(written(gray,     { 0, 5 }, nullptr, 0U), -1L);
  CHECK_EQ(written(gray_128, { 0, 5 }, a1_5, 2U), 2L);
  CHECK_EQ(written(gray_0m,  { 0, 5 }, a1_123, 2U), 2L);

  // SSD1327: 128 rows
  SSD1327<>                             gs(nullptr);
  SSD1327<128, 128, drv::orientation_180> gs_180(nullptr);
  SSD1327<128, 128, drv::orientation_90>  gs_90(nullptr);
  SSD1327<128, 96>                      gs_96(nullptr);
  CHECK_EQ(written(gs,     { 0, 5 }, a1_5, 2U), 2L);
  CHECK_EQ(written(gs_180, { 0, 5 }, a1_123, 2U), 2L);
  CHECK_EQ(written(gs_90,  { 5, 0 }, a1_5, 2U), 2L);
  CHECK_EQ(written(gs_90,  { 0, 5 }, nullptr, 0U), -1L);
  CHECK_EQ(written(gs_96,  { 0, 5 }, nullptr, 0U), -1L);

  // SSD1331 and SSD1351: mirrored by the COM outputs, rotated by the address increment
  SSD1331<>                               rgb(nullptr);
  SSD1331<96, 64, drv::orientation_180>   rgb_180(nullptr);
  SSD1331<64, 96, drv::orientation_90>    rgb_90(nullptr);
  CHECK_EQ(written(rgb,     { 0, 5 }, a1_5, 2U), 2L);
  CHECK_EQ(written(rgb_180, { 0, 5 }, a1_5, 2U), 2L);
  CHECK_EQ(written(rgb_90,  { 5, 0 }, a1_5, 2U), 2L);
  CHECK_EQ(written(rgb_90,  { 0, 5 }, nullptr, 0U), -1L);
  SSD1351<>        big(nullptr);
  SSD1351<128, 96> big_96(nullptr);
  CHECK_EQ(written(big,    { 0, 133 }, a1_5, 2U), 2L);
  CHECK_EQ(written(big,    { 1, 0 },   nullptr, 0U), -1L);
  CHECK_EQ(written(big_96, { 0, 5 },   nullptr, 0U), -1L);
}


// a command between two pixels of a row ends the memory write of the controller: the second pixel needs a new address
TEST_CASE(offset_write_position)
{
  io_stub::clear();
  model.reset(320, 240);
  io_stub::set_write_hook(model_write);
  head::MIPI_DCS<head::MIPI_DCS_ST7789, 240, 320> tft(nullptr);
  tft.init();
  dc d(tft);
  d.set_color(color::white);
  d.plot({ 10, 10 });
  tft.display_enable(true);
  d.plot({ 11, 10 });
  tft.display_brightness(100U);
  d.plot({ 12, 10 });
  tft.display_inverse(true);
  d.plot({ 13, 10 });
  for (int x = 10; x < 14; ++x) {
    CHECK_EQ(model.cell(x, 10), 0xFFFFU);
  }

  // SSD1351: 15h, 75h and 5Ch are sent again, without a command between the pixels only the pixel
  io_stub::clear();
  head::SSD1351<> oled(nullptr);
  dc o(oled);
  o.set_color(color::white);
  o.plot({ 10, 10 });
  io_stub::clear();
  o.plot({ 11, 10 });
  CHECK_EQ(io_stub::written_size(), 2U);
  oled.display_enable(true);
  io_stub::clear();
  o.plot({ 12, 10 });
  CHECK_EQ(io_stub::written_size(), 9U);
  oled.display_brightness(100U);
  io_stub::clear();
  o.plot({ 13, 10 });
  CHECK_EQ(io_stub::written_size(), 9U);
  oled.display_contrast(100U);
  io_stub::clear();
  o.plot({ 14, 10 });
  CHECK_EQ(io_stub::written_size(), 9U);
}


TEST_CASE(offset_ILI9325)
{
  using namespace head;
  ILI9325<240, 320, drv::orientation_0>   up(nullptr, nullptr, nullptr, false);
  ILI9325<240, 320, drv::orientation_180> up_180(nullptr, nullptr, nullptr, false);
  ILI9325<320, 240, drv::orientation_90>  side(nullptr, nullptr, nullptr, false);
  io_stub::clear();
  CHECK(up.set_offset({ 0, 5 }));
  const std::vector<std::uint8_t> a(io_stub::written(), io_stub::written() + io_stub::written_size());
  io_stub::clear();
  CHECK(up_180.set_offset({ 0, 315 }));     // mirrored by the head: 320 - 315 = 5
  const std::vector<std::uint8_t> b(io_stub::written(), io_stub::written() + io_stub::written_size());
  io_stub::clear();
  CHECK(side.set_offset({ 5, 0 }));
  const std::vector<std::uint8_t> c(io_stub::written(), io_stub::written() + io_stub::written_size());
  CHECK(a == b);
  CHECK(a == c);
  // index and value of two registers: 5 lines, scrolling on
  static const std::uint8_t expected[] = { 0x00U, 0x6AU, 0x00U, 0x05U, 0x00U, 0x61U, 0x00U, 0x03U };
  CHECK(a == std::vector<std::uint8_t>(expected, expected + sizeof(expected)));
  CHECK(!up.set_offset({ 5, 0 }));
  CHECK(!side.set_offset({ 0, 5 }));
}
