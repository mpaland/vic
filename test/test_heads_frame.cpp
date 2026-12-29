///////////////////////////////////////////////////////////////////////////////
// \brief Frame tests of the heads: models of the controller RAM receive the io stream, the picture on the panel is
//        compared with the picture of the memory head, pixel by pixel and in all orientations
///////////////////////////////////////////////////////////////////////////////

#include <cstring>

#include "vic_test.h"
#include "io_stub.h"

#include "dc.h"
#include "head/memory.h"
#include "head/MIPI_DCS.h"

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
// NV3007: a GRAM of 168 x 428, the panel starts at column 12. The real controller spoils pixels if a command comes before
// the address window is filled, the model counts these windows

std::size_t   g_win[4], g_x, g_y;   // columns, rows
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

} // namespace


// all orientations of a frame test, the last template parameter is the orientation
#define ALL_ORIENTATIONS(...) \
  __VA_ARGS__, drv::orientation_0>();    __VA_ARGS__, drv::orientation_0m>();   \
  __VA_ARGS__, drv::orientation_90>();   __VA_ARGS__, drv::orientation_90m>();  \
  __VA_ARGS__, drv::orientation_180>();  __VA_ARGS__, drv::orientation_180m>(); \
  __VA_ARGS__, drv::orientation_270>();  __VA_ARGS__, drv::orientation_270m>()


TEST_CASE(heads_frame_NV3007)
{
  ALL_ORIENTATIONS(frame_nv3007<head::MIPI_DCS_NV3007);
  frame_nv3007<head::MIPI_DCS_NV3007_165, drv::orientation_0>();
  frame_nv3007<head::MIPI_DCS_NV3007_165, drv::orientation_90>();
}
