///////////////////////////////////////////////////////////////////////////////
// \brief Frame tests of the heads: models of the controller RAM receive the io stream, the picture on the panel is
//        compared with the picture of the memory head, pixel by pixel and in all orientations
///////////////////////////////////////////////////////////////////////////////

#include <cstring>

#include "vic_test.h"
#include "io_stub.h"

#include "dc.h"
#include "head/memory.h"
#include "head/AMOLED.h"
#include "head/burnin_guard.h"
#include "head/MIPI_DCS.h"
#include "head/SSD1306.h"
#include "head/SSD1327.h"
#include "head/SSD1680.h"
#include "head/UC8151.h"

using namespace vic;


namespace {

// panel position (column, row) of a logical vertex, written down independently of the heads
struct panel_pos { std::size_t x, y; };

panel_pos on_panel(drv::orientation_type o, std::size_t px, std::size_t py, std::size_t x, std::size_t y)
{
  switch (o) {
    case drv::orientation_0m   : return { x, py - 1U - y };
    case drv::orientation_180  : return { px - 1U - x, py - 1U - y };
    case drv::orientation_180m : return { px - 1U - x, y };
    case drv::orientation_90   : return { px - 1U - y, x };
    case drv::orientation_90m  : return { px - 1U - y, py - 1U - x };
    case drv::orientation_270  : return { y, py - 1U - x };
    case drv::orientation_270m : return { y, x };
    default                    : return { x, y };
  }
}

constexpr bool rotated(drv::orientation_type o)
{
  return (o == drv::orientation_90) || (o == drv::orientation_90m) || (o == drv::orientation_270) || (o == drv::orientation_270m);
}


// lines in both directions with all bit positions, clipped lines, areas and single pixels
void draw(dc& d, const color::value_type* colors, std::size_t count)
{
  const std::int16_t w = static_cast<std::int16_t>(d.screen_width());
  const std::int16_t h = static_cast<std::int16_t>(d.screen_height());
  d.present_lock();
  d.cls();
  for (std::int16_t i = 0; i < 12; ++i) {
    d.set_color(colors[static_cast<std::size_t>(i) % count]);
    d.line_horz({ static_cast<std::int16_t>(3 + i), static_cast<std::int16_t>(2 * i) }, { static_cast<std::int16_t>(w - 2 - 2 * i), static_cast<std::int16_t>(2 * i) });
    d.line_vert({ static_cast<std::int16_t>(1 + 2 * i), static_cast<std::int16_t>(h - 2 - i) }, { static_cast<std::int16_t>(1 + 2 * i), static_cast<std::int16_t>(h / 2 - i) });
  }
  d.set_color(colors[0]);
  d.line_horz({ -5, static_cast<std::int16_t>(h - 1) }, { static_cast<std::int16_t>(w + 5), static_cast<std::int16_t>(h - 1) });
  d.line_vert({ static_cast<std::int16_t>(w - 1), -5 }, { static_cast<std::int16_t>(w - 1), static_cast<std::int16_t>(h + 5) });
  d.set_color(colors[1U % count]);
  d.box({ static_cast<std::int16_t>(w / 2), static_cast<std::int16_t>(h / 3) }, { static_cast<std::int16_t>(w / 2 + 9), static_cast<std::int16_t>(h / 3 + 11) });
  d.set_color(colors[2U % count]);
  d.disc({ static_cast<std::int16_t>(w / 3), static_cast<std::int16_t>(h / 2) }, 5U);
  for (std::int16_t i = 0; i < 16; ++i) {
    d.plot({ static_cast<std::int16_t>((i * 7) % w), static_cast<std::int16_t>((i * 5) % h) }, colors[static_cast<std::size_t>(i) % count]);
  }
  d.present_lock(false);
}


// single primitives, every one is presented on its own
void draw_more(dc& d, const color::value_type* colors, std::size_t count)
{
  const std::int16_t w = static_cast<std::int16_t>(d.screen_width());
  const std::int16_t h = static_cast<std::int16_t>(d.screen_height());
  for (std::int16_t i = 0; i < 6; ++i) {
    d.set_color(colors[static_cast<std::size_t>(i + 1) % count]);
    d.plot({ static_cast<std::int16_t>(w - 3 - 5 * i), static_cast<std::int16_t>(h - 2 - 3 * i) });
    d.line_vert({ static_cast<std::int16_t>(2 + 3 * i), static_cast<std::int16_t>(5 + i) }, { static_cast<std::int16_t>(2 + 3 * i), static_cast<std::int16_t>(15 + 2 * i) });
    d.line_horz({ static_cast<std::int16_t>(4 + i), static_cast<std::int16_t>(h / 2 + 2 * i) }, { static_cast<std::int16_t>(w / 2 + i), static_cast<std::int16_t>(h / 2 + 2 * i) });
  }
  d.plot({ 0, 0 }, colors[1U % count]);
  d.plot({ static_cast<std::int16_t>(w - 1), static_cast<std::int16_t>(h - 1) }, colors[1U % count]);
}


// draw on the head and on a memory head and count the pixels which differ on the panel
template<std::uint16_t PX, std::uint16_t PY, drv::orientation_type O, typename Head, typename Expected, typename Panel>
std::size_t differences(Head& h, const color::value_type* colors, std::size_t count, Expected expected, Panel panel, bool more = false)
{
  static const std::uint16_t W = rotated(O) ? PY : PX;
  static const std::uint16_t H = rotated(O) ? PX : PY;
  static head::memory<W, H> mem;
  dc dh(h), dm(mem);
  draw(dm, colors, count);
  draw(dh, colors, count);
  if (more) {
    draw_more(dm, colors, count);
    draw_more(dh, colors, count);
  }
  std::size_t errors = 0U, inked = 0U;
  for (std::size_t y = 0U; y < H; ++y) {
    for (std::size_t x = 0U; x < W; ++x) {
      const vertex_type v = { static_cast<std::int16_t>(x), static_cast<std::int16_t>(y) };
      const panel_pos   p = on_panel(O, PX, PY, x, y);
      const std::uint32_t e = expected(dm.pixel_get(v));
      errors += (panel(p.x, p.y) != e) ? 1U : 0U;
      inked  += (e != expected(color::none)) ? 1U : 0U;
    }
  }
  CHECK(inked > 100U);    // the scene is on the screen
  return errors;
}


///////////////////////////////////////////////////////////////////////////////
// SSD1306 family: pages of 8 rows

std::uint8_t g_pages[16][256];
std::size_t  g_page, g_col, g_col0, g_col1, g_page0, g_page1;
bool         g_horizontal;          // horizontal addressing mode (SSD1306), else page addressing mode
std::size_t  g_line;                // display start line (SSD1306, SSD1327)
std::uint8_t g_level;               // brightness

void hook_ssd1306(io::handle_type, std::uint32_t option, const std::uint8_t* data, std::size_t length)
{
  if (option == 1U) {
    for (std::size_t i = 0U; i < length; ++i) {
      g_pages[g_page & 15U][g_col & 255U] = data[i];
      ++g_col;
      if (g_horizontal && (g_col > g_col1)) {
        g_col  = g_col0;
        g_page = (g_page >= g_page1) ? g_page0 : g_page + 1U;
      }
    }
    return;
  }
  for (std::size_t i = 0U; i < length; ++i) {
    const std::uint8_t c = data[i];
    if (g_horizontal) {
      if (c == 0x21U) { g_col0 = data[i + 1U]; g_col1 = data[i + 2U]; g_col = g_col0; i += 2U; }
      else if (c == 0x22U) { g_page0 = data[i + 1U]; g_page1 = data[i + 2U]; g_page = g_page0; i += 2U; }
      else if (c == 0x20U) { CHECK_EQ(data[i + 1U], 0x00U); ++i; }
      else if (c == 0x81U) { g_level = data[i + 1U]; ++i; }
      else if ((c & 0xC0U) == 0x40U) { g_line = c & 0x3FU; }
    }
    else if ((c & 0xF0U) == 0xB0U) { g_page = c & 0x0FU; }
    else if (c < 0x10U) { g_col = (g_col & 0xF0U) | c; }
    else if (c < 0x20U) { g_col = (g_col & 0x0FU) | static_cast<std::size_t>((c & 0x0FU) << 4U); }
  }
}

// the RAM byte at the address pointer, for the read-modify-write without framebuffer
bool read_ssd1306(io::handle_type, std::uint32_t option, std::uint8_t* data, std::size_t& length)
{
  CHECK_EQ(option, 1U);
  data[0] = g_pages[g_page & 15U][g_col & 255U];
  length  = 1U;
  return true;
}

template<std::uint16_t PX, std::uint16_t PY, head::SSD1306_controller_type C, std::uint8_t Offset, bool Framebuffer, drv::orientation_type O>
void frame_ssd1306()
{
  static head::SSD1306<rotated(O) ? PY : PX, rotated(O) ? PX : PY, O, Framebuffer ? head::SSD1306_SPI4 : head::SSD1306_MEM, Framebuffer, true, C, Offset> oled(nullptr);
  io_stub::clear();
  oled.init();
  std::memset(g_pages, 0xA5, sizeof(g_pages));
  g_horizontal = (C == head::SSD1306_CTRL_SSD1306);
  g_page = g_col = 0U;
  io_stub::set_write_hook(hook_ssd1306);
  io_stub::set_read_hook(read_ssd1306);
  static const color::value_type colors[3] = { color::white, color::black, color::yellow };
  // the controller mirrors 0m, 180 and 180m itself, the RAM is in the logical orientation then
  static const bool hardware = (C != head::SSD1306_CTRL_SH1107) && !rotated(O);
  const std::size_t errors = differences<PX, PY, O>(oled, colors, 3U,
    [](color::value_type c) { return static_cast<std::uint32_t>(color::color_to_L1(c)); },
    [](std::size_t x, std::size_t y) {
      if (hardware) {
        const panel_pos p = on_panel(O, PX, PY, x, y);    // its own inverse
        x = p.x; y = p.y;
      }
      return (static_cast<unsigned>(g_pages[y >> 3U][x + Offset]) >> (y & 7U)) & 1U;
    }, true);
  CHECK_EQ(errors, 0U);
  io_stub::clear();
}


///////////////////////////////////////////////////////////////////////////////
// SSD1327: two pixels per byte, high nibble = left pixel

std::uint8_t g_gray[128][64];
std::size_t  g_win[4], g_x, g_y;    // columns, rows

void hook_ssd1327(io::handle_type, std::uint32_t option, const std::uint8_t* data, std::size_t length)
{
  if ((option == 0U) && (length == 2U)) {
    if (data[0] == 0xA1U) { g_line = data[1]; }
    if (data[0] == 0x81U) { g_level = data[1]; }
    return;
  }
  if (option == 0U) {
    REQUIRE((length == 6U) && (data[0] == 0x15U) && (data[3] == 0x75U));
    g_win[0] = g_x = data[1]; g_win[1] = data[2]; g_win[2] = g_y = data[4]; g_win[3] = data[5];
    return;
  }
  for (std::size_t i = 0U; i < length; ++i) {
    g_gray[g_y & 127U][g_x & 63U] = data[i];
    if (++g_x > g_win[1]) {
      g_x = g_win[0];
      g_y = (g_y >= g_win[3]) ? g_win[2] : g_y + 1U;
    }
  }
}

template<std::uint16_t PX, std::uint16_t PY, std::uint8_t Offset, drv::orientation_type O>
void frame_ssd1327()
{
  static head::SSD1327<rotated(O) ? PY : PX, rotated(O) ? PX : PY, O, head::SSD1327_SPI4, Offset> oled(nullptr);
  io_stub::clear();
  oled.init();
  std::memset(g_gray, 0xA5, sizeof(g_gray));
  io_stub::set_write_hook(hook_ssd1327);
  static const color::value_type colors[4] = { color::white, color::argb(0x40U, 0x40U, 0x40U), color::argb(0x90U, 0x90U, 0x90U), color::black };
  const std::size_t errors = differences<PX, PY, O>(oled, colors, 4U,
    [](color::value_type c) { return static_cast<std::uint32_t>(color::color_to_L4(c)); },
    [](std::size_t x, std::size_t y) {
      const unsigned b = g_gray[y][x / 2U + Offset];
      return static_cast<std::uint32_t>((x & 1U) ? (b & 0x0FU) : (b >> 4U));
    }, true);
  CHECK_EQ(errors, 0U);
  io_stub::clear();
}


///////////////////////////////////////////////////////////////////////////////
// e-paper controllers: two bit planes

const std::size_t PLANE_X = 120U, PLANE_Y = 700U;
std::uint8_t  g_plane[2][PLANE_Y][PLANE_X];    // SSD16xx: 24h, 26h; UC81xx: 10h, 13h
std::size_t   g_epd_stride;                    // UC81xx: bytes per row
std::size_t   g_epd_pos, g_epd_args;
std::uint8_t  g_epd_cmd;
std::uint8_t  g_epd_arg[8];
bool          g_epd_pixel_x;                   // SSD1677: X addresses in pixels, 16 bit
bool          g_epd_swap;                      // UC8253: the memories are exchanged with every refresh
bool          g_epd_power;                     // UC81xx: the supplies are on
std::size_t   g_epd_refresh;

void hook_ssd16xx(io::handle_type, std::uint32_t option, const std::uint8_t* data, std::size_t length)
{
  if (option == 0U) {
    REQUIRE(length == 1U);
    g_epd_cmd  = data[0];
    g_epd_args = 0U;
    g_epd_refresh += (data[0] == 0x20U) ? 1U : 0U;
    return;
  }
  for (std::size_t i = 0U; i < length; ++i) {
    if ((g_epd_cmd == 0x24U) || (g_epd_cmd == 0x26U)) {
      REQUIRE((g_y < PLANE_Y) && (g_x < PLANE_X));
      g_plane[(g_epd_cmd - 0x24U) / 2U][g_y][g_x] = data[i];
      if (++g_x > g_win[1]) {
        g_x = g_win[0];
        g_y = (g_y >= g_win[3]) ? g_win[2] : g_y + 1U;
      }
      continue;
    }
    if (g_epd_args < sizeof(g_epd_arg)) { g_epd_arg[g_epd_args++] = data[i]; }
  }
  const std::uint8_t* a = g_epd_arg;
  if (g_epd_pixel_x) {
    if (g_epd_cmd == 0x44U) {
      CHECK_EQ(g_epd_args, 4U);
      CHECK_EQ((a[0] | (a[1] << 8U)) & 7, 0); CHECK_EQ((a[2] | (a[3] << 8U)) & 7, 7);
      g_win[0] = static_cast<std::size_t>(a[0] | (a[1] << 8U)) / 8U; g_win[1] = static_cast<std::size_t>(a[2] | (a[3] << 8U)) / 8U;
    }
    if (g_epd_cmd == 0x4EU) { CHECK_EQ(g_epd_args, 2U); g_x = static_cast<std::size_t>(a[0] | (a[1] << 8U)) / 8U; }
  }
  else {
    if (g_epd_cmd == 0x44U) { CHECK_EQ(g_epd_args, 2U); g_win[0] = a[0]; g_win[1] = a[1]; }
    if (g_epd_cmd == 0x4EU) { CHECK_EQ(g_epd_args, 1U); g_x = a[0]; }
  }
  if (g_epd_cmd == 0x45U) { CHECK_EQ(g_epd_args, 4U); g_win[2] = static_cast<std::size_t>(a[0] | (a[1] << 8U)); g_win[3] = static_cast<std::size_t>(a[2] | (a[3] << 8U)); }
  if (g_epd_cmd == 0x4FU) { CHECK_EQ(g_epd_args, 2U); g_y = static_cast<std::size_t>(a[0] | (a[1] << 8U)); }
}

void hook_uc81xx(io::handle_type, std::uint32_t option, const std::uint8_t* data, std::size_t length)
{
  if (option == 0U) {
    REQUIRE(length == 1U);
    g_epd_cmd = data[0];
    g_epd_pos = 0U;
    g_epd_power = (data[0] == 0x04U) || (g_epd_power && (data[0] != 0x02U));
    if (data[0] == 0x12U) {
      CHECK(g_epd_power);
      ++g_epd_refresh;
    }
    return;
  }
  if ((g_epd_cmd != 0x10U) && (g_epd_cmd != 0x13U)) {
    return;
  }
  for (std::size_t i = 0U; i < length; ++i, ++g_epd_pos) {
    REQUIRE(g_epd_pos / g_epd_stride < PLANE_Y);
    g_plane[((g_epd_cmd == 0x10U) == (g_epd_swap && (g_epd_refresh & 1U))) ? 1U : 0U][g_epd_pos / g_epd_stride][g_epd_pos % g_epd_stride] = data[i];
  }
}

std::uint32_t plane_bit(std::size_t plane, std::size_t x, std::size_t y)
{
  return (static_cast<unsigned>(g_plane[plane][y][x / 8U]) >> (7U - (x & 7U))) & 1U;
}

// 0 = black, 1 = white, 2 = red; the head swaps black and white
std::uint32_t paper_color(color::value_type c)
{
  return (c == color::red) ? 2U : ((c == color::none) || (color::color_to_L8(c) < 128U)) ? 1U : 0U;
}

const color::value_type epd_colors[3] = { color::white, color::black, color::yellow };
const color::value_type epd_red[3]    = { color::white, color::red, color::black };

template<std::uint16_t PX, std::uint16_t PY, head::SSD1680_controller_type C, bool Tri, drv::orientation_type O>
void frame_ssd1680()
{
  static head::SSD1680<rotated(O) ? PY : PX, rotated(O) ? PX : PY, O, Tri, false, 10U, 127U, C> epd(nullptr);
  io_stub::clear();
  std::memset(g_plane, 0xA5, sizeof(g_plane));
  g_epd_pixel_x = (C == head::SSD1680_SSD1677);
  g_epd_refresh = 0U;
  io_stub::set_write_hook(hook_ssd16xx);
  epd.init();
  const std::size_t errors = differences<PX, PY, O>(epd, Tri ? epd_red : epd_colors, 3U, paper_color,
    [](std::size_t x, std::size_t y) { return (Tri && plane_bit(1U, x, y)) ? 2U : plane_bit(0U, x, y); });
  CHECK_EQ(errors, 0U);
  CHECK_EQ(g_epd_refresh, 1U);
  io_stub::clear();
}

template<std::uint16_t PX, std::uint16_t PY, head::UC8151_controller_type C, bool Tri, drv::orientation_type O>
void frame_uc8151()
{
  static head::UC8151<C, rotated(O) ? PY : PX, rotated(O) ? PX : PY, O, Tri, 10U> epd(nullptr);
  io_stub::clear();
  std::memset(g_plane, 0xA5, sizeof(g_plane));
  g_epd_stride  = PX / 8U;
  g_epd_refresh = 0U;
  g_epd_power   = false;
  g_epd_swap    = (C == head::UC8151_UC8253);
  io_stub::set_write_hook(hook_uc81xx);
  epd.init();
  std::size_t transitions = 0U;
  const std::size_t errors = differences<PX, PY, O>(epd, Tri ? epd_red : epd_colors, 3U, paper_color,
    [&transitions](std::size_t x, std::size_t y) {
      if (Tri) {
        return plane_bit(1U, x, y) ? 2U : plane_bit(0U, x, y);
      }
      transitions += (plane_bit(0U, x, y) != plane_bit(1U, x, y)) ? 1U : 0U;
      return plane_bit(1U, x, y);
    });
  CHECK_EQ(errors, 0U);
  CHECK_EQ(g_epd_refresh, 1U);
  CHECK(!g_epd_power);
  // black / white: the old frame is the inverted new one, every pixel is driven; the UC8253 gets the same frame twice
  CHECK_EQ(transitions, (Tri || g_epd_swap) ? 0U : static_cast<std::size_t>(PX) * PY);
  // the second refresh, the UC8253 has exchanged its memories
  dc d(epd);
  d.plot({ 9, 3 }, color::white);
  CHECK_EQ(g_epd_refresh, 2U);
  const panel_pos p = on_panel(O, PX, PY, 9U, 3U);
  CHECK_EQ(plane_bit(Tri ? 0U : 1U, p.x, p.y), 0U);
  std::size_t white = 0U;
  for (std::size_t y = 0U; y < PY; ++y) {
    for (std::size_t x = 0U; x < PX; ++x) {
      white += plane_bit(Tri ? 0U : 1U, x, y);
    }
  }
  CHECK(white > (static_cast<std::size_t>(PX) * PY) / 2U);      // not a negative picture
  io_stub::clear();
}


///////////////////////////////////////////////////////////////////////////////
// AMOLED: QSPI packets, the windows have to be even

std::uint16_t g_oled[64][64];
std::size_t   g_oled_packets;
bool          g_oled_start;

void hook_amoled(io::handle_type, std::uint32_t option, const std::uint8_t* data, std::size_t length)
{
  REQUIRE(length >= 4U);
  CHECK_EQ(data[1], 0x00U); CHECK_EQ(data[3], 0x00U);
  if (option == 0U) {
    CHECK_EQ(data[0], 0x02U);
    if ((data[2] == 0x2AU) || (data[2] == 0x2BU)) {
      REQUIRE(length == 8U);
      const std::size_t a = static_cast<std::size_t>((data[4] << 8U) | data[5]), b = static_cast<std::size_t>((data[6] << 8U) | data[7]);
      CHECK_EQ(a % 2U, 0U); CHECK_EQ((b - a + 1U) % 2U, 0U); CHECK(b >= a);
      const std::size_t i = (data[2] == 0x2AU) ? 0U : 2U;
      g_win[i] = a; g_win[i + 1U] = b;
      g_oled_start = true;
    }
    return;
  }
  CHECK_EQ(option, 1U);
  CHECK_EQ(data[0], 0x32U);
  CHECK_EQ(data[2], g_oled_start ? 0x2CU : 0x3CU);     // memory write, then memory write continue
  if (g_oled_start) { g_x = g_win[0]; g_y = g_win[2]; }
  g_oled_start = false;
  ++g_oled_packets;
  for (std::size_t i = 4U; i < length; i += 2U) {
    REQUIRE((g_x < 64U) && (g_y < 64U));
    g_oled[g_y][g_x] = static_cast<std::uint16_t>((data[i] << 8U) | data[i + 1U]);
    if (++g_x > g_win[1]) {
      g_x = g_win[0];
      g_y = (g_y >= g_win[3]) ? g_win[2] : g_y + 1U;
    }
  }
}

template<std::uint16_t PX, std::uint16_t PY, drv::orientation_type O>
void frame_amoled()
{
  static std::uint16_t buffer[static_cast<std::size_t>(PX) * PY];
  static head::AMOLED<head::AMOLED_CO5300, rotated(O) ? PY : PX, rotated(O) ? PX : PY, O, 6U, 2U> oled(nullptr, buffer);
  io_stub::clear();
  std::memset(g_oled, 0xA5, sizeof(g_oled));
  g_oled_packets = 0U;
  io_stub::set_write_hook(hook_amoled);
  oled.init();
  CHECK_EQ(g_oled_packets, (static_cast<std::size_t>(PX) * PY + 255U) / 256U);
  static const color::value_type colors[4] = { color::white, color::red, color::blue, color::argb(0x10U, 0x80U, 0x30U) };
  const std::size_t errors = differences<PX, PY, O>(oled, colors, 4U,
    [](color::value_type c) { return static_cast<std::uint32_t>(color::color_to_RGB565(c)); },
    [](std::size_t x, std::size_t y) { return static_cast<std::uint32_t>(g_oled[y + 2U][x + 6U]); }, true);
  CHECK_EQ(errors, 0U);
  // a single pixel is an even window: two lines
  dc d(oled);
  const std::size_t calls = io_stub::write_calls();
  d.plot({ 5, 7 }, color::green);
  CHECK_EQ(io_stub::write_calls() - calls, 3U);
  CHECK_EQ((g_win[3] - g_win[2] + 1U), 2U);
  const panel_pos p = on_panel(O, PX, PY, 5U, 7U);
  CHECK_EQ(g_oled[p.y + 2U][p.x + 6U], color::color_to_RGB565(color::green));
  io_stub::clear();
}

} // namespace


namespace {

///////////////////////////////////////////////////////////////////////////////
// NV3007: a GRAM of 168 x 428, the panel starts at column 12. The real controller spoils pixels if a command comes before
// the address window is filled, the model counts these windows

std::uint16_t g_nv[428][168];
std::uint8_t  g_nv_cmd, g_nv_madctl;
std::uint8_t  g_nv_args[4];
std::size_t   g_nv_count;           // bytes after the command
std::size_t   g_nv_partial;         // windows which are not filled

// the window is filled
bool nv3007_filled()
{
  return (g_nv_cmd != 0x2CU) || (g_nv_count == (2U * (g_win[1] - g_win[0] + 1U) * (g_win[3] - g_win[2] + 1U)));
}

void hook_nv3007(io::handle_type, std::uint32_t option, const std::uint8_t* data, std::size_t length)
{
  if (option == 0U) {
    REQUIRE(length == 1U);
    g_nv_partial += nv3007_filled() ? 0U : 1U;
    g_nv_cmd   = data[0];
    g_nv_count = 0U;
    g_x = g_win[0];
    g_y = g_win[2];
    return;
  }
  for (std::size_t i = 0U; i < length; ++i) {
    g_nv_args[g_nv_count % 4U] = data[i];
    ++g_nv_count;
    if ((g_nv_cmd == 0x36U) && (g_nv_count == 1U)) {
      g_nv_madctl = data[i];
    }
    else if (((g_nv_cmd == 0x2AU) || (g_nv_cmd == 0x2BU)) && (g_nv_count == 4U)) {
      const std::size_t k = (g_nv_cmd == 0x2AU) ? 0U : 2U;
      g_win[k]      = static_cast<std::size_t>((g_nv_args[0] << 8U) | g_nv_args[1]);
      g_win[k + 1U] = static_cast<std::size_t>((g_nv_args[2] << 8U) | g_nv_args[3]);
      REQUIRE(g_win[k + 1U] >= g_win[k]);
    }
    else if ((g_nv_cmd == 0x2CU) && ((g_nv_count % 2U) == 0U)) {
      // MV exchanges the axes, MX and MY mirror the GRAM
      std::size_t col = ((g_nv_madctl & 0x20U) != 0U) ? g_y : g_x, row = ((g_nv_madctl & 0x20U) != 0U) ? g_x : g_y;
      REQUIRE((col < 168U) && (row < 428U));
      if ((g_nv_madctl & 0x40U) != 0U) { col = 167U - col; }
      if ((g_nv_madctl & 0x80U) != 0U) { row = 427U - row; }
      const std::size_t high = (g_nv_count - 2U) % 4U;
      g_nv[row][col] = static_cast<std::uint16_t>((g_nv_args[high] << 8U) | g_nv_args[high + 1U]);
      if (++g_x > g_win[1]) {
        g_x = g_win[0];
        g_y = (g_y >= g_win[3]) ? g_win[2] : g_y + 1U;
      }
    }
  }
}

template<head::MIPI_DCS_controller_type Controller, drv::orientation_type O>
void frame_nv3007()
{
  static const std::uint16_t border = ((O == drv::orientation_90) || (O == drv::orientation_90m) || (O == drv::orientation_180) || (O == drv::orientation_180m)) ? 14U : 12U;
  static head::MIPI_DCS<Controller, rotated(O) ? 428 : 142, rotated(O) ? 142 : 428, O, false, false, false,
                        rotated(O) ? 0U : border, rotated(O) ? border : 0U> lcd(nullptr);
  io_stub::clear();
  std::memset(g_nv, 0xA5, sizeof(g_nv));
  g_nv_cmd = 0U; g_nv_madctl = 0U; g_nv_count = 0U; g_nv_partial = 0U;
  io_stub::set_write_hook(hook_nv3007);
  lcd.init();
  static const color::value_type colors[4] = { color::white, color::red, color::blue, color::argb(0x10U, 0x80U, 0x30U) };
  const std::size_t errors = differences<142, 428, O>(lcd, colors, 4U,
    [](color::value_type c) { return static_cast<std::uint32_t>(color::color_to_RGB565(c)); },
    [](std::size_t x, std::size_t y) { return static_cast<std::uint32_t>(g_nv[y][x + 12U]); }, true);
  CHECK_EQ(errors, 0U);
  // drawing which starts where the pointer of the last window is: at the origin of a filled box, one pixel after the other
  dc d(lcd);
  d.set_color(color::red);
  d.box({ 20, 30, 40, 50 });
  d.plot({ 20, 30 }, color::white);
  d.box({ 20, 30, 40, 50 });
  d.line_horz({ 20, 30 }, { 25, 30 });
  d.plot({ 26, 30 }, color::white);
  d.plot({ 27, 30 }, color::white);
  const color::value_type block[6] = { color::red, color::green, color::blue, color::white, color::red, color::green };
  d.blit({ -1, 60, 2, 62 }, block, 3U);
  d.line_vert({ 20, 30 }, { 20, 33 });
  // numbers of colors: the same as the colors, clipped at the left edge, and longer than the buffer of the head
  static std::uint8_t      numbers[40U * 20U];
  static color::value_type plain[40U * 20U];
  for (std::size_t i = 0U; i < sizeof(numbers); ++i) {
    numbers[i] = static_cast<std::uint8_t>((i * 7U + i / 40U) % 6U);
    plain[i]   = block[numbers[i]];
  }
  d.blit({ -3, 80, 35, 100 }, plain, 40U);
  static std::uint16_t before[428][168];
  std::memcpy(before, g_nv, sizeof(before));
  d.box({ 0, 80, 35, 100 });
  CHECK(std::memcmp(before, g_nv, sizeof(before)) != 0);
  d.alpha_blending_enable(false);
  d.blit_palette({ -3, 80, 35, 100 }, numbers, 40U, block, 6U);
  CHECK(std::memcmp(before, g_nv, sizeof(before)) == 0);
  d.box({ 0, 80, 35, 100 });
  d.alpha_blending_enable(true);
  d.blit_palette({ -3, 80, 35, 100 }, numbers, 40U, block, 6U);       // pixel by pixel
  CHECK(std::memcmp(before, g_nv, sizeof(before)) == 0);
  d.box({ 0, 80, 35, 100 });
  d.alpha_blending_enable(false);
  color::value_type many[200] = { color::none };                  // a palette too large to be converted at once
  for (std::size_t i = 0U; i < 6U; ++i) { many[i] = block[i]; }
  d.blit_palette({ -3, 80, 35, 100 }, numbers, 40U, many, 200U);
  CHECK(std::memcmp(before, g_nv, sizeof(before)) == 0);
  static head::memory<64, 24> mem;                                // the default of the base class
  dc dm(mem);
  dm.alpha_blending_enable(false);
  dm.blit_palette({ -3, 2, 37, 22 }, numbers, 40U, block, 6U);
  std::size_t other = 0U;
  for (std::int16_t y = 0; y < 20; ++y) {
    for (std::int16_t x = 0; x < 37; ++x) {
      other += (dm.pixel_get({ x, static_cast<std::int16_t>(y + 2) }) != plain[static_cast<std::size_t>(y * 40 + x + 3)]) ? 1U : 0U;
    }
  }
  CHECK_EQ(other, 0U);
  // no memory read, also with an io layer which could read
  static const std::uint8_t any[3] = { 0x80U, 0x80U, 0x80U };
  io_stub::set_read_data(any, 3U);
  CHECK_EQ(d.pixel_get({ 5, 5 }), color::none);
  d.plot({ 5, 5 }, color::argb(0x80U, 0xFFU, 0x00U, 0x00U));
  CHECK_EQ(io_stub::read_calls(), 0U);
  CHECK(nv3007_filled());
  CHECK_EQ(g_nv_partial, 0U);
  io_stub::clear();
}


///////////////////////////////////////////////////////////////////////////////
// Burn-in protection head in front of the controllers: the picture on the panel at every shift position

// count the panel pixels which differ from the picture of the application, shifted and with a dark border
template<typename Guard, typename Expected, typename Panel>
void frame_guard(Guard& guard, std::uint16_t panel_x, std::uint16_t panel_y, const color::value_type* colors, std::size_t count, Expected expected, Panel panel)
{
  static head::memory<Guard::width, Guard::height> mem;
  dc dg(guard), dm(mem);
  draw(dm, colors, count);
  draw(dg, colors, count);
  const std::int16_t bx = static_cast<std::int16_t>((panel_x - Guard::width) / 2U), by = static_cast<std::int16_t>((panel_y - Guard::height) / 2U);
  bool seen[7][7] = { };
  const int positions = (2 * bx + 1) * (2 * by + 1);
  for (int i = 0; i < 2 * positions; ++i) {
    const vertex_type s = guard.shift();
    REQUIRE((s.x >= -bx) && (s.x <= bx) && (s.y >= -by) && (s.y <= by));
    seen[s.y + by][s.x + bx] = true;
    std::size_t errors = 0U;
    for (std::int16_t y = 0; y < static_cast<std::int16_t>(panel_y); ++y) {
      for (std::int16_t x = 0; x < static_cast<std::int16_t>(panel_x); ++x) {
        const color::value_type c = mem.pixel({ static_cast<std::int16_t>(x - bx - s.x), static_cast<std::int16_t>(y - by - s.y) });
        errors += (panel(static_cast<std::size_t>(x), static_cast<std::size_t>(y)) != expected(c)) ? 1U : 0U;
      }
    }
    CHECK_EQ(errors, 0U);
    // go on with drawing at the new position
    const vertex_type v = { static_cast<std::int16_t>((i * 7) % Guard::width), static_cast<std::int16_t>((i * 3) % Guard::height) };
    dg.set_color(colors[0]);
    dm.set_color(colors[0]);
    dg.line(v, { 0, 0 });
    dm.line(v, { 0, 0 });
    guard.step();
  }
  int reached = 0;
  for (int i = 0; i < 49; ++i) { reached += seen[i / 7][i % 7] ? 1 : 0; }
  CHECK_EQ(reached, positions);
}

} // namespace


// all orientations of a frame test, the last template parameter is the orientation
#define ALL_ORIENTATIONS(...) \
  __VA_ARGS__, drv::orientation_0>();    __VA_ARGS__, drv::orientation_0m>();   \
  __VA_ARGS__, drv::orientation_90>();   __VA_ARGS__, drv::orientation_90m>();  \
  __VA_ARGS__, drv::orientation_180>();  __VA_ARGS__, drv::orientation_180m>(); \
  __VA_ARGS__, drv::orientation_270>();  __VA_ARGS__, drv::orientation_270m>()


TEST_CASE(heads_frame_SSD1306)
{
  ALL_ORIENTATIONS(frame_ssd1306<128, 64, head::SSD1306_CTRL_SSD1306, 0U, true);
  ALL_ORIENTATIONS(frame_ssd1306<72, 40, head::SSD1306_CTRL_SSD1306, 28U, true);
  ALL_ORIENTATIONS(frame_ssd1306<128, 64, head::SSD1306_CTRL_SH1106, 2U, true);
  // without framebuffer
  ALL_ORIENTATIONS(frame_ssd1306<128, 64, head::SSD1306_CTRL_SSD1306, 0U, false);
  ALL_ORIENTATIONS(frame_ssd1306<128, 64, head::SSD1306_CTRL_SH1106, 2U, false);
}


TEST_CASE(heads_frame_SH1107)
{
  ALL_ORIENTATIONS(frame_ssd1306<64, 128, head::SSD1306_CTRL_SH1107, 0U, true);
  ALL_ORIENTATIONS(frame_ssd1306<128, 128, head::SSD1306_CTRL_SH1107, 0U, true);
  ALL_ORIENTATIONS(frame_ssd1306<80, 128, head::SSD1306_CTRL_SH1107, 0U, true);
  ALL_ORIENTATIONS(frame_ssd1306<96, 96, head::SSD1306_CTRL_SH1107, 16U, true);
  ALL_ORIENTATIONS(frame_ssd1306<64, 128, head::SSD1306_CTRL_SH1107, 0U, false);
}


TEST_CASE(heads_frame_SSD1327)
{
  ALL_ORIENTATIONS(frame_ssd1327<128, 128, 0U);
  ALL_ORIENTATIONS(frame_ssd1327<96, 64, 8U);
}


TEST_CASE(heads_frame_SSD1680)
{
  ALL_ORIENTATIONS(frame_ssd1680<122, 250, head::SSD1680_SSD1680, false);
  ALL_ORIENTATIONS(frame_ssd1680<200, 200, head::SSD1680_SSD1680, true);
}


TEST_CASE(heads_frame_SSD1683)
{
  ALL_ORIENTATIONS(frame_ssd1680<400, 300, head::SSD1680_SSD1683, false);
  frame_ssd1680<400, 300, head::SSD1680_SSD1683, true, drv::orientation_0>();
}


TEST_CASE(heads_frame_SSD1677)
{
  ALL_ORIENTATIONS(frame_ssd1680<280, 480, head::SSD1680_SSD1677, false);
  frame_ssd1680<960, 680, head::SSD1680_SSD1677, true, drv::orientation_0>();
}


TEST_CASE(heads_frame_UC8151)
{
  ALL_ORIENTATIONS(frame_uc8151<104, 212, head::UC8151_UC8151, false);
  ALL_ORIENTATIONS(frame_uc8151<128, 296, head::UC8151_UC8151, true);
  frame_uc8151<400, 300, head::UC8151_UC8176, true, drv::orientation_90>();
  frame_uc8151<800, 480, head::UC8151_UC8179, false, drv::orientation_180>();
  frame_uc8151<240, 416, head::UC8151_UC8253, false, drv::orientation_270>();
}


TEST_CASE(heads_frame_AMOLED)
{
  ALL_ORIENTATIONS(frame_amoled<36, 50);
}


TEST_CASE(heads_frame_NV3007)
{
  ALL_ORIENTATIONS(frame_nv3007<head::MIPI_DCS_NV3007);
  frame_nv3007<head::MIPI_DCS_NV3007_165, drv::orientation_0>();
  frame_nv3007<head::MIPI_DCS_NV3007_165, drv::orientation_90>();
}


TEST_CASE(heads_frame_burnin_guard_SSD1306)
{
  // vertical by the start line, horizontal by moving the framebuffer
  static head::SSD1306<128, 64, drv::orientation_0, head::SSD1306_SPI4, true> oled(nullptr);
  typedef head::burnin_guard<128, 64, 2, 2> guard_type;
  guard_type::config_type cfg;
  cfg.shift_interval = 1U;
  static guard_type guard(oled, cfg);
  io_stub::clear();
  std::memset(g_pages, 0x00, sizeof(g_pages));
  g_horizontal = true;
  g_page = g_col = g_line = 0U;
  g_level = 0U;
  io_stub::set_write_hook(hook_ssd1306);
  guard.init();
  CHECK_EQ(g_level, 128U);
  static const color::value_type colors[3] = { color::white, color::black, color::yellow };
  frame_guard(guard, 128U, 64U, colors, 3U,
    [](color::value_type c) { return static_cast<std::uint32_t>(color::color_to_L1(c)); },
    [](std::size_t x, std::size_t y) {
      const std::size_t row = (y + g_line) % 64U;
      return static_cast<std::uint32_t>((static_cast<unsigned>(g_pages[row >> 3U][x]) >> (row & 7U)) & 1U);
    });
  io_stub::clear();
}


TEST_CASE(heads_frame_burnin_guard_SSD1327)
{
  static head::SSD1327<128, 128, drv::orientation_0, head::SSD1327_SPI4> oled(nullptr);
  typedef head::burnin_guard<128, 128, 3, 1> guard_type;
  guard_type::config_type cfg;
  cfg.shift_interval = 1U;
  static guard_type guard(oled, cfg);
  io_stub::clear();
  guard.init();
  std::memset(g_gray, 0x00, sizeof(g_gray));
  g_line = 0U;
  io_stub::set_write_hook(hook_ssd1327);
  static const color::value_type colors[4] = { color::white, color::argb(0x40U, 0x40U, 0x40U), color::argb(0x90U, 0x90U, 0x90U), color::black };
  frame_guard(guard, 128U, 128U, colors, 4U,
    [](color::value_type c) { return static_cast<std::uint32_t>(color::color_to_L4(c)); },
    [](std::size_t x, std::size_t y) {
      const unsigned b = g_gray[(y + g_line) % 128U][x / 2U];
      return static_cast<std::uint32_t>((x & 1U) ? (b & 0x0FU) : (b >> 4U));
    });
  guard.display_brightness(77U);
  CHECK_EQ(g_level, 77U);
  io_stub::clear();
}


TEST_CASE(heads_frame_burnin_guard_AMOLED)
{
  // both directions by moving the framebuffer of the application, only even windows
  static std::uint16_t buffer[36U * 50U];
  static head::AMOLED<head::AMOLED_CO5300, 36, 50, drv::orientation_0, 6U, 2U> oled(nullptr, buffer);
  typedef head::burnin_guard<36, 50, 2, 3> guard_type;
  guard_type::config_type cfg;
  cfg.shift_interval = 1U;
  static guard_type guard(oled, cfg);
  io_stub::clear();
  std::memset(g_oled, 0xA5, sizeof(g_oled));
  io_stub::set_write_hook(hook_amoled);
  guard.init();
  static const color::value_type colors[4] = { color::white, color::red, color::blue, color::argb(0x10U, 0x80U, 0x30U) };
  frame_guard(guard, 36U, 50U, colors, 4U,
    [](color::value_type c) { return static_cast<std::uint32_t>(color::color_to_RGB565(c)); },
    [](std::size_t x, std::size_t y) { return static_cast<std::uint32_t>(g_oled[y + 2U][x + 6U]); });
  io_stub::clear();
}
