///////////////////////////////////////////////////////////////////////////////
// \brief Compile and smoke tests for all heads in src/head
// Every head is instantiated with the io stub and the basic driver functions
// are called. This mainly guarantees that all heads compile against the
// current drv API.
///////////////////////////////////////////////////////////////////////////////

#include "vic_test.h"
#include "io_stub.h"
#include "helpers.h"

#include "dc.h"
#include "tc.h"
#include "head/memory.h"
#include "head/dummy.h"
#include "head/skeleton.h"
#include "head/framebuffer.h"
#include "head/seven_segment.h"
#include "head/STPxxP05.h"
#include "head/MAX7219.h"

using namespace vic;


TEST_CASE(heads_skeleton_framebuffer)
{
  head::skeleton<8, 4> sk(nullptr);
  sk.init();
  dc d(sk);
  d.set_color(color::white);
  d.line({ 0, 0 }, { 7, 3 });
  d.box({ 1, 1, 3, 3 });
  d.move({ 0, 0, 2, 2 }, { 4, 0 });
  CHECK(sk.version() != nullptr);
  CHECK(sk.is_graphic());

  // framebuffer with two planes over a memory head
  head::memory<8, 4> mem;
  head::framebuffer<8, 4, 2> fb(mem);
  fb.init();
  CHECK_EQ(fb.framebuffer_get_count(), 2U);
  dc df(fb);
  df.set_color(color::red);
  df.plot({ 1, 1 });
  CHECK_EQ(mem.pixel({ 1, 1 }), color::red);     // plane 0 is displayed
  CHECK(fb.framebuffer_set_access(1U));
  df.set_color(color::green);
  df.plot({ 2, 2 });
  CHECK_EQ(mem.pixel({ 2, 2 }), color::none);    // plane 1 is not displayed yet
  CHECK_EQ(df.pixel_get({ 2, 2 }), color::green);
  CHECK(fb.framebuffer_set_display(1U));
  CHECK_EQ(mem.pixel({ 2, 2 }), color::green);
  CHECK_EQ(mem.pixel({ 1, 1 }), color::none);    // plane 1 has no red pixel
  CHECK(!fb.framebuffer_set_display(2U));
  CHECK(!fb.framebuffer_set_access(2U));
}


TEST_CASE(heads_leds)
{
  io_stub::clear();
  head::MAX7219<8, 8> max(nullptr);
  max.init();
  CHECK(io_stub::write_calls() > 0U);
  dc d(max);
  d.set_color(color::white);
  d.plot({ 3, 2 });
  CHECK_EQ(d.pixel_get({ 3, 2 }), color::white);
  CHECK_EQ(d.pixel_get({ 4, 2 }), color::black);
  max.display_brightness(255U);

  io_stub::clear();
  head::STPxxP05<8, 1> stp(nullptr);
  dc ds(stp);
  ds.set_color(color::white);
  ds.plot({ 0, 0 });
  ds.plot({ 7, 0 });
  CHECK_EQ(stp.buffer()[0], 0x81U);
  CHECK_EQ(io_stub::written_size(), 2U);   // two presents of one byte
  CHECK_EQ(ds.pixel_get({ 7, 0 }), color::white);
  CHECK_EQ(ds.pixel_get({ 1, 0 }), color::black);

  io_stub::clear();
  head::seven_segment<4> seg(nullptr);
  tc t(seg);
  t.out({ 0, 0 }, reinterpret_cast<const std::uint8_t*>("1.2-"));
  CHECK_EQ(seg.segments(0U), 0x86U);   // '1' with decimal point
  CHECK_EQ(seg.segments(1U), 0x5BU);   // '2'
  CHECK_EQ(seg.segments(2U), 0x40U);   // '-'
  CHECK_EQ(seg.segments(3U), 0x00U);
  // the drv text_out fallback and the tc both present: two frames of 4 bytes
  CHECK_EQ(io_stub::written_size(), 8U);
  CHECK_EQ(io_stub::written()[1], 0x5BU);
  CHECK_EQ(io_stub::written()[5], 0x5BU);
}


TEST_CASE(heads_memory)
{
  head::memory<8, 4> h;
  CHECK_EQ(h.screen_width(),  8U);
  CHECK_EQ(h.screen_height(), 4U);
  CHECK_EQ(h.viewport_width(),  8U);
  CHECK_EQ(h.viewport_height(), 4U);
  CHECK(h.is_graphic());
  CHECK(h.version() != nullptr);
  CHECK_EQ(h.framebuffer_get_count(), 1U);

  h.init();
  CHECK_EQ(h.cls_count(), 1U);
  CHECK_EQ(h.cls_color(), color::none);

  dc _dc(h);
  _dc.set_color(color::red);
  _dc.plot({ 1, 1 });
  CHECK_EQ(h.pixel({ 1, 1 }), color::red);
  CHECK_EQ(h.pixel_set_count(), 1U);
  CHECK_EQ(h.present_count(), 1U);
  CHECK_EQ(h.buffer()[1U * 8U + 1U], color::red);

  // out of bounds is rejected and counted
  _dc.plot({ 8, 0 });
  _dc.plot({ 0, 4 });
  _dc.plot({ -1, 0 });
  _dc.plot({ 0, -1 });
  CHECK_EQ(h.oob_count(), 4U);
  CHECK_EQ(h.pixel_set_count(), 1U);
  CHECK_EQ(h.pixel({ 8, 0 }), color::none);
  CHECK_EQ(h.pixel({ -1, 0 }), color::none);

  // cls with color
  _dc.cls(color::blue);
  CHECK_EQ(h.cls_count(), 2U);
  CHECK_EQ(h.cls_color(), color::blue);
  CHECK_EQ(vic_test::count_pixels(h, color::blue), 32U);

  h.reset_counters();
  CHECK_EQ(h.present_count(), 0U);
  CHECK_EQ(h.oob_count(), 0U);
}


TEST_CASE(heads_memory_viewport)
{
  head::memory<16, 8, 8, 4> h(2, 1);
  CHECK_EQ(h.viewport_width(),  8U);
  CHECK_EQ(h.viewport_height(), 4U);
  CHECK((h.viewport_get() == vertex_type{ 2, 1 }));
  CHECK(h.viewport_is_inside({ 2, 1 }));
  CHECK(h.viewport_is_inside({ 9, 4 }));
  CHECK(!h.viewport_is_inside({ 10, 4 }));
  CHECK(!h.viewport_is_inside({ 1, 1 }));
  CHECK(h.screen_is_inside({ 15, 7 }));
  CHECK(!h.screen_is_inside({ 16, 7 }));

  h.viewport_set({ 4, 4 });
  CHECK((h.viewport_get() == vertex_type{ 4, 4 }));
  CHECK_EQ(h.present_count(), 1U);   // viewport_set presents
}


TEST_CASE(heads_dummy)
{
  head::dummy<10, 10> g;
  head::dummy<10, 10> t(0, 0, false);
  CHECK(g.is_graphic());
  CHECK(!t.is_graphic());
  CHECK(g.version() != nullptr);
  g.init();
  t.init();

  // drawing on a dummy is a no-op and must not crash
  dc _dc(g);
  _dc.cls();
  _dc.set_color(color::white);
  _dc.line({ 0, 0 }, { 9, 9 });
  _dc.box({ 1, 1, 5, 5 });
  _dc.circle({ 5, 5 }, 3);
  CHECK_EQ(_dc.pixel_get({ 0, 0 }), color::none);

  tc _tc(t);
  _tc.cls();
  _tc.set_pos({ 0, 0 });
  CHECK_EQ(_tc.out(reinterpret_cast<const std::uint8_t*>("Hello")), 5U);
  g.shutdown();
  t.shutdown();
}


#include "head/BA6x.h"
#include "head/Digole.h"
#include "head/ILI9325.h"
#include "head/SSD1306.h"
#include "head/SSD1331.h"
#include "head/HD44780.h"
#include "head/MIPI_DCS.h"
#include "head/PCD8544.h"
#include "head/ST7565.h"
#include "head/ST7920.h"
#include "head/SSD1680.h"
#include "head/IT8951.h"
#include "head/JD79667.h"
#include "head/SSD1322.h"
#include "head/SSD1351.h"
#include "head/SSD1327.h"
#include "head/UC8151.h"
#include "head/AMOLED.h"


// find a byte sequence in the recorded io stream, returns the index or -1
static long find_bytes(const std::uint8_t* data, std::size_t size, const std::uint8_t* seq, std::size_t len)
{
  for (std::size_t i = 0U; i + len <= size; ++i) {
    std::size_t j = 0U;
    while ((j < len) && (data[i + j] == seq[j])) {
      ++j;
    }
    if (j == len) {
      return static_cast<long>(i);
    }
  }
  return -1L;
}


TEST_CASE(heads_BA6x)
{
  io_stub::clear();
  head::BA6x<head::BA63> ba(nullptr);
  CHECK(!ba.is_graphic());
  CHECK_EQ(ba.screen_width(), 20U);
  CHECK_EQ(ba.screen_height(), 2U);
  ba.init();
  CHECK_EQ(io_stub::init_calls(), 1U);
  CHECK(io_stub::delay_total() >= 750U);
  // cls command: 02 00 04 1B 5B 32 4A
  REQUIRE(io_stub::written_size() >= 7U);
  CHECK_EQ(io_stub::written()[0], 0x02U);
  CHECK_EQ(io_stub::written()[2], 0x04U);
  CHECK_EQ(io_stub::written()[3], 0x1BU);
  CHECK_EQ(io_stub::written()[6], 0x4AU);

  // text output through a text context
  tc t(ba);
  io_stub::clear();
  t.set_pos({ 2, 1 });
  // cursor command: ESC [ 2 ; 3 H (1 based)
  REQUIRE(io_stub::written_size() == 3U + 6U);
  CHECK_EQ(io_stub::written()[3], 0x1BU);
  CHECK_EQ(io_stub::written()[4], 0x5BU);
  CHECK_EQ(io_stub::written()[5], '2');
  CHECK_EQ(io_stub::written()[6], ';');
  CHECK_EQ(io_stub::written()[7], '3');
  CHECK_EQ(io_stub::written()[8], 'H');
  io_stub::clear();
  CHECK_EQ(t.out(reinterpret_cast<const std::uint8_t*>("Hi")), 2U);
  REQUIRE(io_stub::written_size() == 3U + 2U);
  CHECK_EQ(io_stub::written()[2], 0x02U);
  CHECK_EQ(io_stub::written()[3], 'H');
  CHECK_EQ(io_stub::written()[4], 'i');
  // the string is clipped to the display
  io_stub::clear();
  t.set_pos({ 18, 0 });
  io_stub::clear();
  CHECK_EQ(t.out(reinterpret_cast<const std::uint8_t*>("Hello")), 2U);
  CHECK_EQ(io_stub::written_size(), 3U + 2U);
  io_stub::clear();
  t.set_pos({ -2, 0 });
  io_stub::clear();
  CHECK_EQ(t.out(reinterpret_cast<const std::uint8_t*>("Hello")), 3U);
  CHECK_EQ(io_stub::written()[3], 'l');
  // a string completely outside is not sent
  t.set_pos({ 0, 5 });
  io_stub::clear();
  CHECK_EQ(t.out(reinterpret_cast<const std::uint8_t*>("Hello")), 0U);
  CHECK_EQ(io_stub::written_size(), 0U);
  // model sizes
  head::BA6x<head::BA60> b60(nullptr);
  CHECK_EQ(b60.screen_width(), 16U);
  CHECK_EQ(b60.screen_height(), 1U);
  head::BA6x<head::BA66> b66(nullptr);
  CHECK_EQ(b66.screen_height(), 4U);
}


TEST_CASE(heads_Digole)
{
  io_stub::clear();
  head::digole<128, 64> dg(nullptr, 115200U);
  CHECK(dg.is_graphic());
  dg.init();
  CHECK_EQ(io_stub::init_calls(), 1U);
  // the init sequence contains the clear screen and the baudrate command
  const std::uint8_t* w = io_stub::written();
  const std::size_t n = io_stub::written_size();
  bool cls = false, baud = false;
  for (std::size_t i = 0U; i + 7U < n; ++i) {
    cls  |= (w[i] == 'C') && (w[i + 1] == 'L');
    baud |= (w[i] == 'S') && (w[i + 1] == 'B') && (w[i + 2] == '1') && (w[i + 3] == '1') && (w[i + 4] == '5') && (w[i + 5] == '2');
  }
  CHECK(cls);
  CHECK(baud);

  // a pixel: color setup + DP x y, the second pixel of the same color is just DP x y
  dc d(dg);
  d.set_color(color::argb(0x11U, 0x22U, 0x33U));
  io_stub::clear();
  d.plot({ 5, 7 });
  REQUIRE(io_stub::written_size() == 10U);
  CHECK_EQ(io_stub::written()[0], 'E');
  CHECK_EQ(io_stub::written()[3], 0x11U);
  CHECK_EQ(io_stub::written()[5], 0x33U);
  CHECK_EQ(io_stub::written()[6], 'D');
  CHECK_EQ(io_stub::written()[7], 'P');
  CHECK_EQ(io_stub::written()[8], 5U);
  CHECK_EQ(io_stub::written()[9], 7U);
  io_stub::clear();
  d.plot({ 6, 7 });
  CHECK_EQ(io_stub::written_size(), 4U);
  // a box is one native filled rectangle command with inclusive corners
  io_stub::clear();
  d.box({ 2, 3, 10, 8 });
  REQUIRE(io_stub::written_size() == 6U);
  CHECK_EQ(io_stub::written()[0], 'F');
  CHECK_EQ(io_stub::written()[2], 2U);
  CHECK_EQ(io_stub::written()[3], 3U);
  CHECK_EQ(io_stub::written()[4], 9U);
  CHECK_EQ(io_stub::written()[5], 7U);
  // a disc is a few line commands
  io_stub::clear();
  d.disc({ 20, 20 }, 3U);
  CHECK_EQ(io_stub::written_size(), 7U * 6U);
  // out of bounds pixels are not sent
  io_stub::clear();
  d.plot({ 200, 7 });
  CHECK_EQ(io_stub::written_size(), 0U);
  // I2C variant compiles
  head::digole<128, 64, 128, 64, drv::orientation_0, head::DIGOLE_I2C> i2c(reinterpret_cast<io::handle_type>(static_cast<std::uintptr_t>(0x3CU)));
  io_stub::clear();
  i2c.init();
  CHECK(io_stub::written_size() > 0U);
}


TEST_CASE(heads_ILI9325)
{
  io_stub::clear();
  head::ILI9325<240, 320> ili(nullptr, nullptr, nullptr, false);
  CHECK(ili.is_graphic());
  CHECK_EQ(ili.screen_width(), 240U);
  ili.init();
  CHECK_EQ(io_stub::init_calls(), 1U);
  CHECK(io_stub::write_calls() > 40U);
  CHECK(io_stub::delay_total() >= 300U);

  dc d(ili);
  d.set_color(color::red);
  io_stub::clear();
  d.plot({ 3, 4 });
  // index writes (2 bytes) and data writes, the pixel data is RGB565 red 0xF800 big endian
  REQUIRE(io_stub::written_size() >= 2U);
  CHECK_EQ(io_stub::written()[io_stub::written_size() - 2U], 0xF8U);
  CHECK_EQ(io_stub::written()[io_stub::written_size() - 1U], 0x00U);
  // a horizontal line is one address setup plus one data word per pixel
  io_stub::clear();
  d.line_horz({ 10, 5 }, { 19, 5 });
  CHECK_EQ(io_stub::write_calls(), 4U + 1U + 10U);   // 2 register writes (idx + data each), idx, 10 pixels
  // the next pixel right of the line needs no new address
  io_stub::clear();
  d.plot({ 20, 5 });
  CHECK_EQ(io_stub::write_calls(), 2U);
  // pixel_get without read support is unknown
  CHECK_EQ(d.pixel_get({ 3, 4 }), color::none);
  // a blit sets the GRAM window once (4 regs), the start address (2 regs), the data index and
  // streams the pixels, then restores the full window (4 regs): 10 * 2 + 1 + N write calls
  static const color::value_type block[6] = { color::red, color::green, color::blue, color::white, color::black, color::red };
  io_stub::clear();
  d.blit({ 5, 6, 8, 8 }, block, 3U);
  CHECK_EQ(io_stub::write_calls(), 21U + 6U);
  // register 0x50 (window start) with value 5, the data bytes of the first pixel are RGB565 red
  const std::uint8_t* w = io_stub::written();
  CHECK_EQ(w[1], 0x50U);
  CHECK_EQ(w[3], 0x05U);
  CHECK_EQ(w[26], 0xF8U);           // 6 register writes (idx 2 + data 2 bytes each) = 24 bytes, data idx (2 bytes), first pixel
  CHECK_EQ(w[27], 0x00U);
  // the next single pixel needs a new address
  io_stub::clear();
  d.plot({ 8, 6 });
  CHECK_EQ(io_stub::write_calls(), 4U + 2U);
  // a box is one GRAM window (4 regs), the start address (2 regs), the data index, one stream and the window restore (4 regs)
  io_stub::clear();
  d.box({ 10, 20, 14, 23 });
  CHECK_EQ(io_stub::write_calls(), 21U + 12U);
  static const std::uint8_t box_window[16] = { 0x00U, 0x50U, 0x00U, 0x0AU,  0x00U, 0x51U, 0x00U, 0x0DU,
                                               0x00U, 0x52U, 0x00U, 0x14U,  0x00U, 0x53U, 0x00U, 0x16U };
  CHECK_EQ(find_bytes(io_stub::written(), io_stub::written_size(), box_window, sizeof(box_window)), 0L);
  CHECK_EQ(io_stub::written()[26], 0xF8U);
  // a vertical line is a box of one column
  io_stub::clear();
  d.line_vert({ 7, 29 }, { 7, 10 });
  CHECK_EQ(io_stub::write_calls(), 21U + 20U);
  CHECK_EQ(io_stub::written()[3], 0x07U); CHECK_EQ(io_stub::written()[7], 0x07U);
  CHECK_EQ(io_stub::written()[11], 0x0AU); CHECK_EQ(io_stub::written()[15], 0x1DU);
  // clipped at the bottom: 4 pixels
  io_stub::clear();
  d.line_vert({ 7, 316 }, { 7, 400 });
  CHECK_EQ(io_stub::write_calls(), 21U + 4U);
  // short vertical lines are single pixels (address, index, pixel each)
  io_stub::clear();
  d.line_vert({ 7, 10 }, { 7, 11 });
  CHECK_EQ(io_stub::write_calls(), 2U * 6U);
  // a box of one row is a horizontal line, a box outside of the screen is nothing
  io_stub::clear();
  d.box({ 10, 5, 20, 6 });
  CHECK_EQ(io_stub::write_calls(), 4U + 1U + 10U);
  io_stub::clear();
  d.box({ 240, 0, 250, 10 });
  CHECK_EQ(io_stub::write_calls(), 0U);
  // 256k color variant with the 8 bit memory interface compiles
  std::uint8_t reg = 0U, data = 0U;
  head::ILI9325<240, 320, drv::orientation_0, 8U, true> mem(nullptr, &reg, &data, false);
  dc dm(mem);
  dm.set_color(color::blue);
  dm.plot({ 1, 1 });
  CHECK_EQ(data, 0x3FU);     // the last byte of RGB666 blue (RRRRRRGGGGGGBBBBBB)
  ili.display_enable(false);

  // landscape: the entry mode selects AM = 1, I/D = 10 and the pixel is written transposed into the 240 x 320 GRAM
  head::ILI9325<320, 240, drv::orientation_90> rot(nullptr, nullptr, nullptr, false);
  io_stub::clear();
  rot.init();
  static const std::uint8_t entry_90[4] = { 0x00U, 0x03U, 0x00U, 0x28U };
  CHECK(find_bytes(io_stub::written(), io_stub::written_size(), entry_90, 4U) >= 0L);
  dc dr(rot);
  dr.set_color(color::red);
  io_stub::clear();
  dr.plot({ 3, 4 });
  w = io_stub::written();
  CHECK_EQ(w[1], 0x20U);     // R20h horizontal GRAM address = 239 - y
  CHECK_EQ(w[3], 0xEBU);
  CHECK_EQ(w[5], 0x21U);     // R21h vertical GRAM address = x
  CHECK_EQ(w[6], 0x00U);
  CHECK_EQ(w[7], 0x03U);
  CHECK_EQ(w[10], 0xF8U);
  CHECK_EQ(w[11], 0x00U);
  // the full GRAM window is 240 x 320 regardless of the orientation
  static const std::uint8_t hea[4] = { 0x00U, 0x51U, 0x00U, 0xEFU };
  static const std::uint8_t vea[4] = { 0x00U, 0x53U, 0x01U, 0x3FU };
  io_stub::clear();
  rot.init();
  CHECK(find_bytes(io_stub::written(), io_stub::written_size(), hea, 4U) >= 0L);
  CHECK(find_bytes(io_stub::written(), io_stub::written_size(), vea, 4U) >= 0L);

  // 9 bit memory interface: registers are two bytes on DB17..DB10, pixels are two 9 bit transfers
  std::uint16_t reg16 = 0U, data16 = 0U;
  head::ILI9325<240, 320, drv::orientation_0, 9U> m9(nullptr, &reg16, &data16, false);
  m9.display_enable(true);
  CHECK_EQ(reg16, 0x000EU);   // index 07h << 1
  CHECK_EQ(data16, 0x0066U);  // low byte of 0x0133 << 1
  dc d9(m9);
  d9.set_color(color::blue);
  d9.plot({ 1, 1 });
  CHECK_EQ(reg16, 0x0044U);   // index 22h << 1
  CHECK_EQ(data16, 0x003FU);  // low 9 bits of RGB666 blue

  // 18 bit memory interface: index and register data on DB15..DB0, pixels are one 18 bit word
  std::uint32_t reg32 = 0U, data32 = 0U;
  head::ILI9325<240, 320, drv::orientation_0, 18U> m18(nullptr, &reg32, &data32, false);
  m18.display_enable(true);
  CHECK_EQ(reg32, 0x00000007UL);
  CHECK_EQ(data32, 0x00000133UL);
  dc d18(m18);
  d18.set_color(color::blue);
  d18.plot({ 1, 1 });
  CHECK_EQ(reg32, 0x00000022UL);
  CHECK_EQ(data32, 0x0000003FUL);
}


TEST_CASE(heads_SSD1306)
{
  io_stub::clear();
  head::SSD1306<128, 64> oled(nullptr);
  CHECK(oled.is_graphic());
  oled.init();
  CHECK_EQ(io_stub::init_calls(), 1U);
  // the init sequence is an I2C command stream starting with the control byte and display off
  CHECK_EQ(io_stub::written()[0], 0x00U);
  CHECK_EQ(io_stub::written()[1], 0xAEU);
  // the framebuffer is sent with present(): control byte 0x40 followed by 1024 bytes
  io_stub::clear();
  dc d(oled);
  d.set_color(color::white);
  d.plot({ 3, 5 });
  CHECK_EQ(oled.framebuffer()[3], 0x20U);        // page 0, bit 5
  CHECK_EQ(d.pixel_get({ 3, 5 }), color::white);
  CHECK_EQ(d.pixel_get({ 3, 6 }), color::black);
  const std::uint8_t* w = io_stub::written();
  const std::size_t n = io_stub::written_size();
  REQUIRE(n >= 1025U);
  CHECK_EQ(w[n - 1025U], 0x40U);
  CHECK_EQ(w[n - 1024U + 3U], 0x20U);
  // clearing
  d.cls();
  CHECK_EQ(oled.framebuffer()[3], 0x00U);
  d.plot({ 127, 63 });
  CHECK_EQ(oled.framebuffer()[7U * 128U + 127U], 0x80U);
  // a vertical line sets bits in one column
  d.line_vert({ 10, 0 }, { 10, 15 });
  CHECK_EQ(oled.framebuffer()[10], 0xFFU);
  CHECK_EQ(oled.framebuffer()[128U + 10U], 0xFFU);
  CHECK_EQ(oled.framebuffer()[256U + 10U], 0x00U);
  // native lines: a vertical line is a byte fill with partial first and last page (reversed end points)
  d.present_lock();
  d.line({ 20, 21 }, { 20, 3 });
  CHECK_EQ(oled.framebuffer()[20], 0xF8U); CHECK_EQ(oled.framebuffer()[128U + 20U], 0xFFU);
  CHECK_EQ(oled.framebuffer()[256U + 20U], 0x3FU); CHECK_EQ(oled.framebuffer()[384U + 20U], 0x00U);
  CHECK_EQ(oled.framebuffer()[19], 0x00U); CHECK_EQ(oled.framebuffer()[21], 0x00U);
  d.line({ 21, 9 }, { 21, 10 });                  // inside one page
  CHECK_EQ(oled.framebuffer()[21], 0x00U); CHECK_EQ(oled.framebuffer()[128U + 21U], 0x06U);
  d.line({ 22, -5 }, { 22, 2 });                  // clipped at the top and at the bottom
  d.line({ 22, 61 }, { 22, 100 });
  CHECK_EQ(oled.framebuffer()[22], 0x07U); CHECK_EQ(oled.framebuffer()[7U * 128U + 22U], 0xE0U);
  d.line({ 128, 0 }, { 128, 63 });                // outside
  d.line({ -1, 0 }, { -1, 63 });
  CHECK_EQ(oled.framebuffer()[0], 0x00U); CHECK_EQ(oled.framebuffer()[127], 0x00U);
  d.set_color(color::black);
  d.line({ 20, 6 }, { 20, 17 });                  // pixels off
  CHECK_EQ(oled.framebuffer()[20], 0x38U); CHECK_EQ(oled.framebuffer()[128U + 20U], 0x00U); CHECK_EQ(oled.framebuffer()[256U + 20U], 0x3CU);
  // a horizontal line is one bit per column
  d.set_color(color::white);
  d.line({ 34, 42 }, { 30, 42 });
  CHECK_EQ(oled.framebuffer()[5U * 128U + 29U], 0x00U); CHECK_EQ(oled.framebuffer()[5U * 128U + 30U], 0x04U);
  CHECK_EQ(oled.framebuffer()[5U * 128U + 34U], 0x04U); CHECK_EQ(oled.framebuffer()[5U * 128U + 35U], 0x00U);
  d.line({ 125, 43 }, { 300, 43 });               // clipped at the right, no wrap into the next page
  d.line({ -9, 43 }, { 1, 43 });
  CHECK_EQ(oled.framebuffer()[5U * 128U + 127U], 0x08U); CHECK_EQ(oled.framebuffer()[5U * 128U + 124U], 0x00U);
  CHECK_EQ(oled.framebuffer()[5U * 128U + 0U], 0x08U);   CHECK_EQ(oled.framebuffer()[5U * 128U + 2U], 0x00U);
  CHECK_EQ(oled.framebuffer()[6U * 128U + 0U], 0x00U);
  // the box uses the native horizontal line, right and bottom are outside
  d.box({ 40, 6, 43, 10 });
  CHECK_EQ(oled.framebuffer()[39], 0x00U); CHECK_EQ(oled.framebuffer()[40], 0xC0U); CHECK_EQ(oled.framebuffer()[42], 0xC0U);
  CHECK_EQ(oled.framebuffer()[43], 0x00U); CHECK_EQ(oled.framebuffer()[128U + 40U], 0x03U); CHECK_EQ(oled.framebuffer()[128U + 42U], 0x03U);
  d.present_lock(false);
  oled.display_contrast(100U);
  oled.display_enable(false);

  // 32 line SPI variant without framebuffer: every pixel is a read-modify-write on the display
  head::SSD1306<128, 32, drv::orientation_0, head::SSD1306_SPI4, false> spi(nullptr);
  spi.init();
  dc ds(spi);
  ds.set_color(color::white);
  io_stub::clear();
  ds.plot({ 1, 1 });
  CHECK(io_stub::read_calls() == 1U);
  CHECK(io_stub::write_calls() >= 3U);
  CHECK_EQ(io_stub::written()[io_stub::written_size() - 1U], 0x02U);   // page byte with bit 1

  // the charge pump command 8Dh 14h is sent by default and omitted for SSD1309 / external VCC
  static const std::uint8_t charge_pump[2] = { 0x8DU, 0x14U };
  io_stub::clear();
  oled.init();
  CHECK(find_bytes(io_stub::written(), 40U, charge_pump, 2U) >= 0L);
  head::SSD1306<128, 64, drv::orientation_0, head::SSD1306_I2C, true, false> nocp(nullptr);
  io_stub::clear();
  nocp.init();
  CHECK(find_bytes(io_stub::written(), 40U, charge_pump, 2U) < 0L);
}


TEST_CASE(heads_SSD1331)
{
  io_stub::clear();
  head::SSD1331<96, 64> oled(nullptr);
  CHECK(oled.is_graphic());
  CHECK_EQ(oled.screen_width(), 96U);
  oled.init();
  CHECK_EQ(io_stub::init_calls(), 1U);
  // init: unlock, display off, remap = 65k format 1 + COM split (no mirror), ..., display on, then the GAC clear window
  const std::uint8_t* w = io_stub::written();
  std::size_t n = io_stub::written_size();
  CHECK_EQ(w[0], 0xFDU);
  CHECK_EQ(w[1], 0x12U);
  CHECK_EQ(w[2], 0xAEU);
  CHECK_EQ(w[3], 0xA0U);
  CHECK_EQ(w[4], 0x60U);
  CHECK_EQ(w[n - 6U], 0xAFU);
  CHECK_EQ(w[n - 5U], 0x25U);     // clear window 0,0 .. 95,63
  CHECK_EQ(w[n - 2U], 0x5FU);
  CHECK_EQ(w[n - 1U], 0x3FU);
  CHECK_EQ(io_stub::write_calls(), 2U);

  // a single pixel: column/row window from the pixel to the screen end, then RGB565 big endian
  dc d(oled);
  d.set_color(color::red);
  io_stub::clear();
  d.plot({ 3, 4 });
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 8U);
  CHECK_EQ(w[0], 0x15U); CHECK_EQ(w[1], 0x03U); CHECK_EQ(w[2], 0x5FU);
  CHECK_EQ(w[3], 0x75U); CHECK_EQ(w[4], 0x04U); CHECK_EQ(w[5], 0x3FU);
  CHECK_EQ(w[6], 0xF8U); CHECK_EQ(w[7], 0x00U);
  // the next pixel to the right needs no address
  io_stub::clear();
  d.plot({ 4, 4 });
  CHECK_EQ(io_stub::write_calls(), 1U);
  CHECK_EQ(io_stub::written_size(), 2U);
  // a horizontal line is one window and one data block
  io_stub::clear();
  d.line_horz({ 10, 5 }, { 19, 5 });
  CHECK_EQ(io_stub::write_calls(), 2U);
  CHECK_EQ(io_stub::written_size(), 6U + 20U);
  io_stub::clear();
  d.plot({ 20, 5 });
  CHECK_EQ(io_stub::write_calls(), 1U);
  // a vertical line uses a one column wide window
  io_stub::clear();
  d.line_vert({ 10, 0 }, { 10, 15 });
  w = io_stub::written();
  CHECK_EQ(io_stub::written_size(), 6U + 32U);
  CHECK_EQ(w[1], 0x0AU); CHECK_EQ(w[2], 0x0AU);
  CHECK_EQ(w[4], 0x00U); CHECK_EQ(w[5], 0x3FU);
  // a box is one GAC draw rectangle with outline and fill color: C B A = red 5 bit in bits 5:1, 0, 0
  io_stub::clear();
  d.box({ 5, 6, 8, 8 });
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 11U);
  CHECK_EQ(w[0], 0x22U);
  CHECK_EQ(w[1], 0x05U); CHECK_EQ(w[2], 0x06U); CHECK_EQ(w[3], 0x07U); CHECK_EQ(w[4], 0x07U);
  CHECK_EQ(w[5], 0x3EU); CHECK_EQ(w[6], 0x00U); CHECK_EQ(w[7], 0x00U);
  CHECK_EQ(w[8], 0x3EU); CHECK_EQ(w[9], 0x00U); CHECK_EQ(w[10], 0x00U);
  // a non black cls is a filled rectangle over the whole RAM
  io_stub::clear();
  d.cls(color::white);
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 11U);
  CHECK_EQ(w[0], 0x22U);
  CHECK_EQ(w[3], 0x5FU); CHECK_EQ(w[4], 0x3FU);
  CHECK_EQ(w[5], 0x3EU); CHECK_EQ(w[6], 0x3FU); CHECK_EQ(w[7], 0x3EU);
  // move is a GAC copy, source and destination are clipped to the screen
  io_stub::clear();
  d.move({ 0, 0, 6, 6 }, { 3, 3 });
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 7U);
  CHECK_EQ(w[0], 0x23U);
  CHECK_EQ(w[1], 0x00U); CHECK_EQ(w[2], 0x00U); CHECK_EQ(w[3], 0x05U); CHECK_EQ(w[4], 0x05U);
  CHECK_EQ(w[5], 0x03U); CHECK_EQ(w[6], 0x03U);
  io_stub::clear();
  d.move({ 90, 0, 100, 10 }, { 92, 0 });
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 7U);
  CHECK_EQ(w[1], 0x5AU); CHECK_EQ(w[3], 0x5DU); CHECK_EQ(w[4], 0x09U); CHECK_EQ(w[5], 0x5CU);
  // blit sets the window to the block and streams it
  static const color::value_type block[6] = { color::red, color::green, color::blue, color::white, color::black, color::red };
  io_stub::clear();
  d.blit({ 5, 6, 8, 8 }, block, 3U);
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 6U + 12U);
  CHECK_EQ(w[1], 0x05U); CHECK_EQ(w[2], 0x07U); CHECK_EQ(w[4], 0x06U); CHECK_EQ(w[5], 0x07U);
  CHECK_EQ(w[6], 0xF8U); CHECK_EQ(w[7], 0x00U);
  CHECK_EQ(w[8], 0x07U); CHECK_EQ(w[9], 0xE0U);
  // out of bounds pixels are not sent, SPI can't read back
  io_stub::clear();
  d.plot({ 200, 7 });
  CHECK_EQ(io_stub::written_size(), 0U);
  CHECK_EQ(d.pixel_get({ 3, 4 }), color::none);
  CHECK_EQ(io_stub::read_calls(), 0U);
  oled.display_brightness(255U);
  oled.display_contrast(128U);
  oled.display_inverse(false);
  oled.display_enable(false);

  // parallel bus: pixel read back of RGB565
  head::SSD1331<96, 64, drv::orientation_0, head::SSD1331_PAR8> par(nullptr);
  par.init();
  dc dp(par);
  static const std::uint8_t pixel_red[2] = { 0xF8U, 0x00U };
  io_stub::clear();
  io_stub::set_read_data(pixel_red, 2U);
  CHECK_EQ(dp.pixel_get({ 1, 1 }), color::RGB565_to_color(0xF800U));
  CHECK_EQ(io_stub::read_calls(), 1U);

  // rotated: 64 x 96 screen, remap has vertical increment and column remap, addresses are transposed
  head::SSD1331<64, 96, drv::orientation_90> rot(nullptr);
  io_stub::clear();
  rot.init();
  CHECK_EQ(io_stub::written()[4], 0x63U);
  dc dr(rot);
  dr.set_color(color::red);
  io_stub::clear();
  dr.plot({ 3, 4 });
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 8U);
  CHECK_EQ(w[0], 0x15U); CHECK_EQ(w[1], 0x04U); CHECK_EQ(w[2], 0x5FU);
  CHECK_EQ(w[3], 0x75U); CHECK_EQ(w[4], 0x03U); CHECK_EQ(w[5], 0x3FU);
  io_stub::clear();
  dr.box({ 1, 2, 3, 5 });
  w = io_stub::written();
  CHECK_EQ(w[1], 0x02U); CHECK_EQ(w[2], 0x01U); CHECK_EQ(w[3], 0x04U); CHECK_EQ(w[4], 0x02U);

  // without GAC everything is streamed, the GAC delay is applied after every GAC command
  head::SSD1331<96, 64, drv::orientation_0, head::SSD1331_SPI, false, false> plain(nullptr);
  io_stub::clear();
  plain.init();
  CHECK_EQ(io_stub::written_size(), 42U + 6U + 96U * 64U * 2U);   // init commands, window, pixel stream
  dc dn(plain);
  dn.set_color(color::blue);
  io_stub::clear();
  dn.box({ 0, 0, 2, 2 });
  CHECK_EQ(io_stub::written_size(), 6U + 8U);
  head::SSD1331<96, 64, drv::orientation_0, head::SSD1331_SPI, false, true, 2U> delayed(nullptr);
  io_stub::clear();
  delayed.init();
  CHECK_EQ(io_stub::delay_total(), 2U);
}


TEST_CASE(heads_HD44780)
{
  io_stub::clear();
  head::HD44780<16, 2> lcd(nullptr);
  CHECK(!lcd.is_graphic());
  CHECK_EQ(lcd.screen_width(), 16U);
  CHECK_EQ(lcd.screen_height(), 2U);
  lcd.init();
  CHECK_EQ(io_stub::init_calls(), 1U);
  CHECK(io_stub::delay_total() >= 57U);
  // init by instruction: 3 x function set 8 bit, function set 8 bit / 2 lines / 5x8, display off, clear, entry mode, display on
  static const std::uint8_t init8[8] = { 0x30U, 0x30U, 0x30U, 0x38U, 0x08U, 0x01U, 0x06U, 0x0CU };
  REQUIRE(io_stub::written_size() == 8U);
  CHECK_EQ(find_bytes(io_stub::written(), io_stub::written_size(), init8, 8U), 0L);
  CHECK_EQ(io_stub::write_calls(), 8U);

  // text output through a text context: set DDRAM address of line 2 column 2, then the characters
  tc t(lcd);
  io_stub::clear();
  t.set_pos({ 2, 1 });
  REQUIRE(io_stub::written_size() == 1U);
  CHECK_EQ(io_stub::written()[0], 0xC2U);
  io_stub::clear();
  CHECK_EQ(t.out(reinterpret_cast<const std::uint8_t*>("Hi")), 2U);
  REQUIRE(io_stub::written_size() == 2U);
  CHECK_EQ(io_stub::written()[0], 'H');
  CHECK_EQ(io_stub::written()[1], 'i');
  // the next character continues without a new address
  io_stub::clear();
  t.out(reinterpret_cast<const std::uint8_t*>("!"));
  CHECK_EQ(io_stub::written_size(), 1U);
  // a string is clipped at the end of the line
  t.set_pos({ 14, 0 });
  io_stub::clear();
  CHECK_EQ(t.out(reinterpret_cast<const std::uint8_t*>("Hello")), 5U);
  REQUIRE(io_stub::written_size() == 2U);
  CHECK_EQ(io_stub::written()[0], 'H');
  CHECK_EQ(io_stub::written()[1], 'e');
  // a string starting left of the screen: the first visible character sets the address
  t.set_pos({ -2, 0 });
  io_stub::clear();
  CHECK_EQ(t.out(reinterpret_cast<const std::uint8_t*>("Hello")), 5U);
  REQUIRE(io_stub::written_size() == 4U);
  CHECK_EQ(io_stub::written()[0], 0x80U);
  CHECK_EQ(io_stub::written()[1], 'l');
  CHECK_EQ(io_stub::written()[3], 'o');
  // a position outside the screen is not sent, the string neither
  io_stub::clear();
  t.set_pos({ 0, 5 });
  CHECK_EQ(t.out(reinterpret_cast<const std::uint8_t*>("Hello")), 5U);
  CHECK_EQ(io_stub::written_size(), 0U);
  // clear to the end of the line: spaces and the cursor address again
  t.set_pos({ 14, 0 });
  io_stub::clear();
  t.clear_eol();
  REQUIRE(io_stub::written_size() == 3U);
  CHECK_EQ(io_stub::written()[0], 0x20U);
  CHECK_EQ(io_stub::written()[1], 0x20U);
  CHECK_EQ(io_stub::written()[2], 0x8EU);
  io_stub::clear();
  t.clear_sol();
  CHECK_EQ(io_stub::written_size(), 1U + 15U + 1U);   // address 80h, 15 spaces, address 8Eh
  CHECK_EQ(io_stub::written()[0], 0x80U);
  io_stub::clear();
  t.clear_line();
  CHECK_EQ(io_stub::written_size(), 1U + 16U + 1U);
  // cls clears and homes
  io_stub::clear();
  t.cls();
  CHECK_EQ(io_stub::written_size(), 1U);
  CHECK_EQ(io_stub::written()[0], 0x01U);
  // user character: CGRAM address, 8 rows, DDRAM address of the cursor
  static const std::uint8_t heart[8] = { 0x00U, 0x0AU, 0x1FU, 0x1FU, 0x0EU, 0x04U, 0x00U, 0x00U };
  io_stub::clear();
  lcd.char_define(1U, heart);
  REQUIRE(io_stub::written_size() == 10U);
  CHECK_EQ(io_stub::written()[0], 0x48U);
  CHECK_EQ(io_stub::written()[3], 0x1FU);
  CHECK_EQ(io_stub::written()[9], 0x80U);
  io_stub::clear();
  t.out(1U);                                           // the CGRAM character is sent as its code
  CHECK_EQ(io_stub::written_size(), 1U);
  CHECK_EQ(io_stub::written()[0], 0x01U);
  // display control
  io_stub::clear();
  lcd.cursor_set(true, true);
  CHECK_EQ(io_stub::written()[0], 0x0FU);
  lcd.display_enable(false);
  CHECK_EQ(io_stub::written()[1], 0x0BU);
  lcd.display_shift(true);
  CHECK_EQ(io_stub::written()[2], 0x1CU);
  lcd.display_home();
  CHECK_EQ(io_stub::written()[3], 0x02U);
  // ROM A00 character mapping: a umlaut (UTF-8 C3 A4) is E1h, unknown characters are '?'
  t.set_pos({ 0, 0 });
  io_stub::clear();
  CHECK_EQ(t.out(reinterpret_cast<const std::uint8_t*>("\xC3\xA4\xE2\x82\xAC")), 2U);
  REQUIRE(io_stub::written_size() == 2U);
  CHECK_EQ(io_stub::written()[0], 0xE1U);
  CHECK_EQ(io_stub::written()[1], '?');

  // 20 x 4: lines 3 and 4 continue lines 1 and 2 in the DDRAM
  head::HD44780<20, 4> big(nullptr);
  big.init();
  tc tb(big);
  io_stub::clear();
  tb.set_pos({ 0, 2 });
  CHECK_EQ(io_stub::written()[0], 0x94U);
  tb.set_pos({ 3, 3 });
  CHECK_EQ(io_stub::written()[1], 0xD7U);

  // 4 bit bus: the reset function sets are single nibble transfers, then the 4 bit function set
  head::HD44780<16, 2, head::HD44780_BUS4, head::HD44780_WAIT_IO, head::HD44780_ROM_A02> lcd4(nullptr);
  io_stub::clear();
  lcd4.init();
  static const std::uint8_t init4[9] = { 0x30U, 0x30U, 0x30U, 0x20U, 0x28U, 0x08U, 0x01U, 0x06U, 0x0CU };
  REQUIRE(io_stub::written_size() == 9U);
  CHECK_EQ(find_bytes(io_stub::written(), io_stub::written_size(), init4, 9U), 0L);
  CHECK_EQ(io_stub::delay_total(), 50U + 5U + 1U + 1U + 1U + 3U);   // reset waits and the clear, the io layer waits otherwise
  // ROM A02: ISO 8859-1 characters pass through
  tc t4(lcd4);
  io_stub::clear();
  t4.out(reinterpret_cast<const std::uint8_t*>("\xC3\xA4"));
  CHECK_EQ(io_stub::written()[0], 0xE4U);

  // ROM 0B (ST7066): code page 437 style Latin letters and Greek, a umlaut 84h, n tilde 9Bh, Omega DEh, euro unknown
  head::HD44780<16, 2, head::HD44780_BUS8, head::HD44780_WAIT_IO, head::HD44780_ROM_0B> lcd0b(nullptr);
  tc t0b(lcd0b);
  t0b.set_pos({ 0, 0 });
  io_stub::clear();
  CHECK_EQ(t0b.out(reinterpret_cast<const std::uint8_t*>("\xC3\xA4\xC3\xB1\xCE\xA9\xE2\x82\xAC")), 4U);
  REQUIRE(io_stub::written_size() == 4U);
  CHECK_EQ(io_stub::written()[0], 0x84U);
  CHECK_EQ(io_stub::written()[1], 0x9BU);
  CHECK_EQ(io_stub::written()[2], 0xDEU);
  CHECK_EQ(io_stub::written()[3], '?');

  // busy flag polling: one io::read() per byte when the controller reports not busy
  head::HD44780<16, 2, head::HD44780_BUS8, head::HD44780_WAIT_BUSY> lcdb(nullptr);
  lcdb.init();
  tc tbf(lcdb);
  tbf.set_pos({ 0, 0 });
  static const std::uint8_t not_busy[1] = { 0x00U };
  io_stub::clear();
  io_stub::set_read_data(not_busy, 1U);
  tbf.out(reinterpret_cast<const std::uint8_t*>("H"));
  CHECK_EQ(io_stub::write_calls(), 1U);
  CHECK_EQ(io_stub::read_calls(), 1U);
  CHECK_EQ(io_stub::delay_total(), 0U);
  // without read support the busy mode falls back to the delay
  io_stub::clear();
  tbf.out(reinterpret_cast<const std::uint8_t*>("i"));
  CHECK_EQ(io_stub::read_calls(), 1U);
  CHECK_EQ(io_stub::delay_total(), 1U);
}


TEST_CASE(heads_MIPI_DCS_solid_stream)
{
  // 513 pixels: two full blocks and a one-pixel tail.
  head::MIPI_DCS<head::MIPI_DCS_ILI9341, 19, 27> lcd(nullptr);
  dc d(lcd);
  io_stub::clear();
  d.cls(color::red);
  REQUIRE(io_stub::written_size() == 11U + 513U * 2U);
  CHECK_EQ(io_stub::write_calls(), 5U + 3U);
  for (std::size_t i = 11U; i < io_stub::written_size(); i += 2U) {
    CHECK_EQ(io_stub::written()[i], 0xF8U);
    CHECK_EQ(io_stub::written()[i + 1U], 0U);
  }

  head::MIPI_DCS<head::MIPI_DCS_ILI9488, 320, 480> big(nullptr);
  dc db(big);
  io_stub::clear();
  db.set_color(color::blue);
  db.box({ 1, 2, 20, 29 });
  REQUIRE(io_stub::written_size() == 11U + 513U * 3U);
  CHECK_EQ(io_stub::write_calls(), 5U + 3U);
  for (std::size_t i = 11U; i < io_stub::written_size(); i += 3U) {
    CHECK_EQ(io_stub::written()[i], 0U);
    CHECK_EQ(io_stub::written()[i + 1U], 0U);
    CHECK_EQ(io_stub::written()[i + 2U], 0xFCU);
  }
}


// checksum of an init table as it was sent
static std::uint32_t checksum(const std::uint8_t* data, std::size_t length)
{
  std::uint32_t sum = 0U;
  for (std::size_t i = 0U; i < length; ++i) {
    sum = sum * 31U + data[i];
  }
  return sum;
}


TEST_CASE(heads_MIPI_DCS)
{
  io_stub::clear();
  head::MIPI_DCS<head::MIPI_DCS_ILI9341, 240, 320> tft(nullptr);
  CHECK(tft.is_graphic());
  tft.init();
  CHECK_EQ(io_stub::init_calls(), 1U);
  CHECK(io_stub::delay_total() >= 140U);
  // vendor table first, then MADCTL (BGR, no mirror), pixel format RGB565 and inversion off
  const std::uint8_t* w = io_stub::written();
  CHECK_EQ(w[0], 0xEFU);
  CHECK_EQ(w[1], 0x03U);
  static const std::uint8_t madctl_0[5] = { 0x36U, 0x08U, 0x3AU, 0x55U, 0x20U };
  CHECK(find_bytes(w, 300U, madctl_0, 5U) >= 0L);

  // a pixel: column / row window from the pixel to the screen end, memory write, RGB565 big endian
  dc d(tft);
  d.set_color(color::red);
  io_stub::clear();
  d.plot({ 3, 4 });
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 13U);
  CHECK_EQ(w[0], 0x2AU); CHECK_EQ(w[1], 0x00U); CHECK_EQ(w[2], 0x03U); CHECK_EQ(w[3], 0x00U); CHECK_EQ(w[4], 0xEFU);
  CHECK_EQ(w[5], 0x2BU); CHECK_EQ(w[6], 0x00U); CHECK_EQ(w[7], 0x04U); CHECK_EQ(w[8], 0x01U); CHECK_EQ(w[9], 0x3FU);
  CHECK_EQ(w[10], 0x2CU);
  CHECK_EQ(w[11], 0xF8U); CHECK_EQ(w[12], 0x00U);
  CHECK_EQ(io_stub::write_calls(), 6U);
  io_stub::clear();
  d.plot({ 4, 4 });
  CHECK_EQ(io_stub::written_size(), 2U);
  // a box is one window and a stream
  io_stub::clear();
  d.box({ 5, 6, 8, 8 });
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 11U + 12U);
  CHECK_EQ(w[2], 0x05U); CHECK_EQ(w[4], 0x07U); CHECK_EQ(w[7], 0x06U); CHECK_EQ(w[9], 0x07U);
  // read back: unknown without read support, 18 bit pixels otherwise
  CHECK_EQ(d.pixel_get({ 3, 4 }), color::none);
  static const std::uint8_t pixel_read[3] = { 0xF8U, 0x00U, 0x00U };
  io_stub::set_read_data(pixel_read, 3U);
  CHECK_EQ(d.pixel_get({ 3, 4 }), color::argb(0xF8U, 0x00U, 0x00U));
  tft.display_brightness(128U);
  tft.display_inverse(true);
  tft.display_enable(false);
  // shutdown: display off, sleep in and 120 ms for the sleep mode
  io_stub::clear();
  tft.shutdown();
  CHECK_EQ(io_stub::written()[0], 0x28U);
  CHECK_EQ(io_stub::written()[1], 0x10U);
  CHECK_EQ(io_stub::delay_total(), 120U);

  // landscape: MADCTL MX | MV | BGR, the window is given in logical coordinates
  head::MIPI_DCS<head::MIPI_DCS_ILI9341, 320, 240, drv::orientation_90> land(nullptr);
  io_stub::clear();
  land.init();
  static const std::uint8_t madctl_90[2] = { 0x36U, 0x68U };
  CHECK(find_bytes(io_stub::written(), 300U, madctl_90, 2U) >= 0L);
  dc dl(land);
  dl.set_color(color::red);
  io_stub::clear();
  dl.plot({ 3, 4 });
  w = io_stub::written();
  CHECK_EQ(w[2], 0x03U); CHECK_EQ(w[3], 0x01U); CHECK_EQ(w[4], 0x3FU);
  CHECK_EQ(w[7], 0x04U); CHECK_EQ(w[8], 0x00U); CHECK_EQ(w[9], 0xEFU);

  // ILI9488: 18 bit pixels (3Ah = 66h, three bytes per pixel)
  head::MIPI_DCS<head::MIPI_DCS_ILI9488, 320, 480> big(nullptr);
  io_stub::clear();
  big.init();
  static const std::uint8_t colmod_18[2] = { 0x3AU, 0x66U };
  CHECK(find_bytes(io_stub::written(), 300U, colmod_18, 2U) >= 0L);
  dc db(big);
  db.set_color(color::red);
  io_stub::clear();
  db.plot({ 1, 1 });
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 14U);
  CHECK_EQ(w[11], 0xFCU); CHECK_EQ(w[12], 0x00U); CHECK_EQ(w[13], 0x00U);   // 6 bit components left aligned

  // ST7789 240 x 240 panel rotated by 180 degree: GRAM row offset 80, MADCTL MX | MY without BGR, inversion on
  head::MIPI_DCS<head::MIPI_DCS_ST7789, 240, 240, drv::orientation_180, false, true, false, 0U, 80U> square(nullptr);
  io_stub::clear();
  square.init();
  static const std::uint8_t madctl_180[5] = { 0x36U, 0xC0U, 0x3AU, 0x55U, 0x21U };
  CHECK(find_bytes(io_stub::written(), 100U, madctl_180, 5U) >= 0L);
  dc ds(square);
  ds.set_color(color::red);
  io_stub::clear();
  ds.plot({ 3, 4 });
  w = io_stub::written();
  CHECK_EQ(w[5], 0x2BU); CHECK_EQ(w[6], 0x00U); CHECK_EQ(w[7], 0x54U); CHECK_EQ(w[8], 0x01U); CHECK_EQ(w[9], 0x3FU);
  // GRAM read on the ST7789: 18 bit pixel format (3Ah = 66h) for RAMRD, then back to RGB565
  io_stub::clear();
  CHECK_EQ(ds.pixel_get({ 3, 4 }), color::none);
  static const std::uint8_t read_18[6] = { 0x2CU, 0x3AU, 0x66U, 0x2EU, 0x3AU, 0x55U };
  CHECK_EQ(find_bytes(io_stub::written(), io_stub::written_size(), read_18, 6U), 10L);

  // the other controllers compile and init
  head::MIPI_DCS<head::MIPI_DCS_ST7735, 128, 160> small(nullptr);
  small.init();
  // the ST7735 has no brightness commands
  io_stub::clear();
  small.display_brightness(128U);
  CHECK_EQ(io_stub::written_size(), 0U);
  head::MIPI_DCS<head::MIPI_DCS_ST7796, 320, 480> st96(nullptr);
  st96.init();
  head::MIPI_DCS<head::MIPI_DCS_GC9A01, 240, 240> round(nullptr);
  io_stub::clear();
  round.init();
  CHECK_EQ(io_stub::written()[0], 0xEFU);

  // JD9853 1.47" 172 x 320 panel: OTP init (reset, sleep out, normal mode, display on), RGB order, no inversion,
  // the panel is centred on the 240 GRAM columns (offset 34)
  head::MIPI_DCS<head::MIPI_DCS_JD9853, 172, 320, drv::orientation_0, false, false, false, 34U, 0U> jd(nullptr);
  io_stub::clear();
  jd.init();
  w = io_stub::written();
  CHECK_EQ(w[0], 0x01U); CHECK_EQ(w[1], 0x11U); CHECK_EQ(w[2], 0x13U); CHECK_EQ(w[3], 0x29U);
  static const std::uint8_t madctl_jd[5] = { 0x36U, 0x00U, 0x3AU, 0x55U, 0x20U };
  CHECK(find_bytes(w, 20U, madctl_jd, 5U) >= 0L);
  CHECK(io_stub::delay_total() >= 260U);    // 120 ms after the reset and the sleep out, 20 ms after display on
  dc dj(jd);
  dj.set_color(color::red);
  io_stub::clear();
  dj.plot({ 3, 4 });
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 13U);
  CHECK_EQ(w[0], 0x2AU); CHECK_EQ(w[1], 0x00U); CHECK_EQ(w[2], 0x25U); CHECK_EQ(w[3], 0x00U); CHECK_EQ(w[4], 0xCDU);
  CHECK_EQ(w[5], 0x2BU); CHECK_EQ(w[6], 0x00U); CHECK_EQ(w[7], 0x04U); CHECK_EQ(w[8], 0x01U); CHECK_EQ(w[9], 0x3FU);

  // NV3007 2.79" 142 x 428 panel: the vendor registers are opened and closed, sleep out, display on, RGB order, 3Ah
  // without the upper bits, no inversion, no software reset (its delay would add up), the panel starts at GRAM column 12
  head::MIPI_DCS<head::MIPI_DCS_NV3007, 142, 428, drv::orientation_0, false, false, false, 12U, 0U> bar(nullptr);
  io_stub::clear();
  bar.init();
  w = io_stub::written();
  static const std::uint8_t nv_open[3] = { 0xFFU, 0xA5U, 0x9AU };
  static const std::uint8_t nv_tail[20] = { 0xFFU, 0x00U, 0x11U, 0x29U, 0x36U, 0x00U, 0x3AU, 0x05U, 0x20U,
                                            0x2AU, 0x00U, 0x0CU, 0x00U, 0x99U, 0x2BU, 0x00U, 0x00U, 0x01U, 0xABU, 0x2CU };
  static const std::uint8_t nv_vgh[4] = { 0x9DU, 0x16U, 0x9EU, 0xC4U };
  CHECK_EQ(find_bytes(w, 500U, nv_open, 3U), 0L);
  CHECK(find_bytes(w, 500U, nv_vgh, 4U) >= 0L);
  // the vendor registers, checksum calculated from the values of the reference driver (Arduino_GFX)
  CHECK_EQ(find_bytes(w, 500U, nv_tail, 20U), 242L);
  CHECK_EQ(checksum(w, 244U), 0x367C8EA2U);
  CHECK_EQ(io_stub::delay_total(), 140U);
  // no brightness commands, 53h is a timing register
  io_stub::clear();
  bar.display_brightness(128U);
  CHECK_EQ(io_stub::written_size(), 0U);
  // the 1.65" panel in landscape: MX mirrors the GRAM columns, so 14 of the 168 columns are left in front of the panel
  head::MIPI_DCS<head::MIPI_DCS_NV3007_165, 428, 142, drv::orientation_90, false, false, false, 0U, 14U> bar_90(nullptr);
  io_stub::clear();
  bar_90.init();
  w = io_stub::written();
  static const std::uint8_t nv_vgh_165[4] = { 0x9DU, 0x17U, 0x9EU, 0xC2U };
  static const std::uint8_t nv_tail_90[20] = { 0xFFU, 0x00U, 0x11U, 0x29U, 0x36U, 0x60U, 0x3AU, 0x05U, 0x20U,
                                               0x2AU, 0x00U, 0x00U, 0x01U, 0xABU, 0x2BU, 0x00U, 0x0EU, 0x00U, 0x9BU, 0x2CU };
  CHECK_EQ(find_bytes(w, 500U, nv_open, 3U), 0L);
  CHECK(find_bytes(w, 500U, nv_vgh_165, 4U) >= 0L);
  CHECK_EQ(find_bytes(w, 500U, nv_tail_90, 20U), 231L);
  CHECK_EQ(checksum(w, 233U), 0x6CFFF3A7U);
  // the defaults of both panels (RGB order, no inversion) and 18 bit pixels
  head::MIPI_DCS<head::MIPI_DCS_NV3007, 168, 428> full(nullptr);
  io_stub::clear();
  full.init();
  CHECK(find_bytes(io_stub::written(), 500U, &nv_tail[2], 7U) >= 0L);
  head::MIPI_DCS<head::MIPI_DCS_NV3007_165, 168, 428> full_165(nullptr);
  io_stub::clear();
  full_165.init();
  CHECK(find_bytes(io_stub::written(), 500U, &nv_tail[2], 7U) >= 0L);
  head::MIPI_DCS<head::MIPI_DCS_NV3007_165, 142, 428, drv::orientation_0, false, false, true, 12U, 0U> bar_18(nullptr);
  io_stub::clear();
  bar_18.init();
  static const std::uint8_t colmod_nv_18[5] = { 0x36U, 0x00U, 0x3AU, 0x06U, 0x20U };
  CHECK(find_bytes(io_stub::written(), 500U, colmod_nv_18, 5U) >= 0L);

  // GC9107 0.85" 128 x 128 panel with an offset: vendor registers on, sleep out, display on, BGR, 3Ah without the upper
  // bits, inversion on; checksum calculated from the values of the reference drivers (Espressif, GC9107_LTSM)
  head::MIPI_DCS<head::MIPI_DCS_GC9107, 128, 128, drv::orientation_0, true, true, false, 2U, 1U> gc(nullptr);
  io_stub::clear();
  gc.init();
  w = io_stub::written();
  static const std::uint8_t gc_open[4] = { 0xFEU, 0xEFU, 0xB0U, 0xC0U };
  static const std::uint8_t gc_tail[18] = { 0x11U, 0x29U, 0x36U, 0x08U, 0x3AU, 0x05U, 0x21U,
                                            0x2AU, 0x00U, 0x02U, 0x00U, 0x81U, 0x2BU, 0x00U, 0x01U, 0x00U, 0x80U, 0x2CU };
  CHECK_EQ(find_bytes(w, 200U, gc_open, 4U), 0L);
  CHECK_EQ(find_bytes(w, 200U, gc_tail, 18U), 62L);
  CHECK_EQ(checksum(w, 62U), 0x0654A030U);
  CHECK_EQ(io_stub::delay_total(), 140U);
  // no brightness and no memory read command, also with an io layer which could read
  io_stub::clear();
  gc.display_brightness(128U);
  dc dgc(gc);
  static const std::uint8_t any[3] = { 0x80U, 0x80U, 0x80U };
  io_stub::set_read_data(any, 3U);
  CHECK_EQ(dgc.pixel_get({ 1, 1 }), color::none);
  CHECK_EQ(io_stub::written_size(), 0U);
  CHECK_EQ(io_stub::read_calls(), 0U);
  // the defaults: BGR and inversion on
  head::MIPI_DCS<head::MIPI_DCS_GC9107, 128, 160> gc_160(nullptr);
  io_stub::clear();
  gc_160.init();
  CHECK_EQ(find_bytes(io_stub::written(), 200U, gc_tail, 7U), 62L);
}


TEST_CASE(heads_SH1106)
{
  // SH1106 variant of the SSD1306 head: DC-DC command ADh 8Bh, no addressing mode, page addressing with column offset 2
  head::SSD1306<128, 64, drv::orientation_0, head::SSD1306_I2C, true, true, head::SSD1306_CTRL_SH1106> sh(nullptr);
  io_stub::clear();
  sh.init();
  const std::uint8_t* w = io_stub::written();
  static const std::uint8_t dcdc[2] = { 0xADU, 0x8BU };
  static const std::uint8_t pump[2] = { 0x8DU, 0x14U };
  static const std::uint8_t mode[2] = { 0x20U, 0x00U };
  CHECK(find_bytes(w, 40U, dcdc, 2U) >= 0L);
  CHECK(find_bytes(w, 40U, pump, 2U) < 0L);
  CHECK(find_bytes(w, 40U, mode, 2U) < 0L);
  // present: every page is addressed (control byte, page, column low 2, column high 0) and sent in 33 byte I2C blocks
  dc d(sh);
  d.set_color(color::white);
  io_stub::clear();
  d.plot({ 3, 5 });
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 8U * (4U + 4U * 33U));
  CHECK_EQ(w[0], 0x00U); CHECK_EQ(w[1], 0xB0U); CHECK_EQ(w[2], 0x02U); CHECK_EQ(w[3], 0x10U);
  CHECK_EQ(w[4], 0x40U);
  CHECK_EQ(w[4U + 1U + 3U], 0x20U);
  CHECK_EQ(w[136U + 1U], 0xB1U);
  // SH1106 with external VPP: the DC-DC (on after reset) is switched off with ADh 8Ah
  head::SSD1306<128, 64, drv::orientation_0, head::SSD1306_I2C, true, false, head::SSD1306_CTRL_SH1106> shx(nullptr);
  io_stub::clear();
  shx.init();
  static const std::uint8_t dcdc_off[2] = { 0xADU, 0x8AU };
  CHECK(find_bytes(io_stub::written(), 40U, dcdc_off, 2U) >= 0L);
  // SSD1309: no charge pump command at all
  head::SSD1306<128, 64, drv::orientation_0, head::SSD1306_SPI4, true, true, head::SSD1306_CTRL_SSD1309> s09(nullptr);
  io_stub::clear();
  s09.init();
  CHECK(find_bytes(io_stub::written(), 40U, pump, 2U) < 0L);
  // SSD1306 with a 64 x 48 panel at column 32
  head::SSD1306<64, 48, drv::orientation_0, head::SSD1306_SPI4, true, true, head::SSD1306_CTRL_SSD1306, 32U> narrow(nullptr);
  io_stub::clear();
  narrow.init();
  static const std::uint8_t cols[3] = { 0x21U, 0x20U, 0x5FU };
  CHECK(find_bytes(io_stub::written(), 60U, cols, 3U) >= 0L);
}


TEST_CASE(heads_SH1107)
{
  // the 64 x 128 panel of the 128 x 64 modules: mux ratio and display offset belong to the 64 columns (COM lines), start
  // line DCh, page addressing mode 20h without parameter, no COM pin command DAh, no remap (orientation in software)
  head::SSD1306<128, 64, drv::orientation_90, head::SSD1306_SPI4, true, true, head::SSD1306_CTRL_SH1107> sh(nullptr);
  io_stub::clear();
  sh.init();
  static const std::uint8_t init[] = { 0xAEU, 0xA8U, 0x3FU, 0xD3U, 0x60U, 0xDCU, 0x00U, 0xA0U, 0xC0U, 0x81U, 0x7FU, 0xA4U, 0xA6U,
                                       0xD5U, 0x50U, 0xADU, 0x8BU, 0xD9U, 0x22U, 0xDBU, 0x35U, 0x20U };
  const std::uint8_t* w = io_stub::written();
  CHECK_EQ(find_bytes(w, 40U, init, sizeof(init)), 0L);
  // 16 pages with 64 bytes each: page, column low, column high; the display is switched on when the RAM is clear
  REQUIRE(io_stub::written_size() == sizeof(init) + 16U * (3U + 64U) + 1U);
  CHECK_EQ(w[22], 0xB0U); CHECK_EQ(w[23], 0x00U); CHECK_EQ(w[24], 0x10U);
  CHECK_EQ(w[22U + 15U * 67U], 0xBFU);
  CHECK_EQ(w[22U + 16U * 67U], 0xAFU);
  // only changed pages are sent: logical (9, 3) is column 60, row 9
  dc d(sh);
  d.set_color(color::white);
  io_stub::clear();
  d.plot({ 9, 3 });
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 3U + 64U);
  CHECK_EQ(w[0], 0xB1U); CHECK_EQ(w[3U + 60U], 0x02U);
  io_stub::clear();
  d.present_lock();
  d.present_lock(false);
  CHECK_EQ(io_stub::written_size(), 0U);
  // 80 x 128 panels have the display offset 68h
  head::SSD1306<80, 128, drv::orientation_0, head::SSD1306_SPI4, true, true, head::SSD1306_CTRL_SH1107> mid(nullptr);
  io_stub::clear();
  mid.init();
  static const std::uint8_t mid_mux[4] = { 0xA8U, 0x4FU, 0xD3U, 0x68U };
  CHECK_EQ(find_bytes(io_stub::written(), 40U, mid_mux, 4U), 1L);
  // 128 x 128: no display offset, I2C control bytes, external VPP
  head::SSD1306<128, 128, drv::orientation_0, head::SSD1306_I2C, true, false, head::SSD1306_CTRL_SH1107> big(nullptr);
  io_stub::clear();
  big.init();
  static const std::uint8_t big_mux[6]  = { 0x00U, 0xAEU, 0xA8U, 0x7FU, 0xD3U, 0x00U };
  static const std::uint8_t big_dcdc[2] = { 0xADU, 0x8AU };
  CHECK_EQ(find_bytes(io_stub::written(), 40U, big_mux, 6U), 0L);
  CHECK(find_bytes(io_stub::written(), 40U, big_dcdc, 2U) >= 0L);
  // the display offset can be given, SSD1306 panels too
  head::SSD1306<96, 96, drv::orientation_0, head::SSD1306_SPI4, true, true, head::SSD1306_CTRL_SH1107, 0U, 127U, 0x10U> grove(nullptr);
  io_stub::clear();
  grove.init();
  static const std::uint8_t grove_mux[4] = { 0xA8U, 0x5FU, 0xD3U, 0x10U };
  CHECK_EQ(find_bytes(io_stub::written(), 40U, grove_mux, 4U), 1L);
  // the SSD1306 with 90 degree: 64 x 128 screen on the 128 x 64 panel, the remap commands stay at their defaults
  head::SSD1306<64, 128, drv::orientation_90, head::SSD1306_SPI4> upright(nullptr);
  io_stub::clear();
  upright.init();
  static const std::uint8_t up_mux[8] = { 0xA8U, 0x3FU, 0xD3U, 0x00U, 0x40U, 0xA0U, 0xC0U, 0xDAU };
  CHECK_EQ(find_bytes(io_stub::written(), 40U, up_mux, 8U), 1L);
}


TEST_CASE(heads_PCD8544)
{
  io_stub::clear();
  head::PCD8544<84, 48> lcd(nullptr);
  lcd.init();
  // extended set, Vop, temperature, bias, basic set, display normal, then address (0, 0) and the 504 byte frame
  const std::uint8_t* w = io_stub::written();
  REQUIRE(io_stub::written_size() == 6U + 2U + 504U);
  CHECK_EQ(w[0], 0x21U); CHECK_EQ(w[1], 0xB8U); CHECK_EQ(w[2], 0x04U); CHECK_EQ(w[3], 0x14U); CHECK_EQ(w[4], 0x20U); CHECK_EQ(w[5], 0x0CU);
  CHECK_EQ(w[6], 0x40U); CHECK_EQ(w[7], 0x80U);
  dc d(lcd);
  d.set_color(color::white);
  d.plot({ 3, 5 });
  CHECK_EQ(lcd.framebuffer()[3], 0x20U);
  CHECK_EQ(d.pixel_get({ 3, 5 }), color::white);
  CHECK_EQ(d.pixel_get({ 4, 5 }), color::black);
  io_stub::clear();
  lcd.display_contrast(0x80U);
  w = io_stub::written();
  CHECK_EQ(w[0], 0x21U); CHECK_EQ(w[1], 0xC0U); CHECK_EQ(w[2], 0x20U);
  // rotated: logical (3, 4) is physical column 79, row 3
  head::PCD8544<48, 84, drv::orientation_90> rot(nullptr);
  rot.init();
  dc dr(rot);
  dr.set_color(color::white);
  dr.plot({ 3, 4 });
  CHECK_EQ(rot.framebuffer()[79], 0x08U);
  CHECK_EQ(dr.pixel_get({ 3, 4 }), color::white);
}


// native lines of a rotated framebuffer head, checked with pixel_get()
template<typename Head>
static void check_rotated_lines(Head& head)
{
  dc d(head);
  d.present_lock();
  d.set_color(color::white);
  d.line({ 9, 5 }, { 2, 5 });
  d.line({ 7, 10 }, { 7, 20 });
  CHECK_EQ(d.pixel_get({ 2, 5 }), color::white);  CHECK_EQ(d.pixel_get({ 9, 5 }), color::white);
  CHECK(d.pixel_get({ 1, 5 }) != color::white);   CHECK(d.pixel_get({ 10, 5 }) != color::white);
  CHECK(d.pixel_get({ 5, 4 }) != color::white);   CHECK(d.pixel_get({ 5, 6 }) != color::white);
  CHECK_EQ(d.pixel_get({ 7, 10 }), color::white); CHECK_EQ(d.pixel_get({ 7, 20 }), color::white);
  CHECK(d.pixel_get({ 7, 9 }) != color::white);   CHECK(d.pixel_get({ 7, 21 }) != color::white);
  CHECK(d.pixel_get({ 6, 15 }) != color::white);  CHECK(d.pixel_get({ 8, 15 }) != color::white);
  std::size_t count = 0U;
  for (std::int16_t y = 0; y < static_cast<std::int16_t>(head.screen_height()); ++y) {
    for (std::int16_t x = 0; x < static_cast<std::int16_t>(head.screen_width()); ++x) {
      count += (d.pixel_get({ x, y }) == color::white) ? 1U : 0U;
    }
  }
  CHECK_EQ(count, 8U + 11U);
}


TEST_CASE(heads_ST7565)
{
  io_stub::clear();
  head::ST7565<head::ST7565_ST7565, 128, 64> lcd(nullptr);
  lcd.init();
  const std::uint8_t* w = io_stub::written();
  REQUIRE(io_stub::written_size() == 16U + 8U * (3U + 128U));
  CHECK(io_stub::delay_total() >= 115U);
  CHECK_EQ(w[0], 0xE2U); CHECK_EQ(w[1], 0xA2U); CHECK_EQ(w[2], 0xA0U); CHECK_EQ(w[3], 0xC0U); CHECK_EQ(w[4], 0x40U);
  CHECK_EQ(w[5], 0xF8U); CHECK_EQ(w[6], 0x00U);
  CHECK_EQ(w[7], 0x2CU); CHECK_EQ(w[8], 0x2EU); CHECK_EQ(w[9], 0x2FU); CHECK_EQ(w[10], 0x26U);
  CHECK_EQ(w[11], 0x81U); CHECK_EQ(w[12], 0x20U); CHECK_EQ(w[15], 0xAFU);
  CHECK_EQ(w[16], 0xB0U); CHECK_EQ(w[17], 0x10U); CHECK_EQ(w[18], 0x00U);
  CHECK_EQ(w[16U + 131U], 0xB1U);
  dc d(lcd);
  d.set_color(color::white);
  d.plot({ 3, 5 });
  CHECK_EQ(lcd.framebuffer()[3], 0x20U);
  // native lines: a vertical line is a byte fill with partial first and last page (reversed end points)
  d.present_lock();
  d.line({ 20, 21 }, { 20, 3 });
  CHECK_EQ(lcd.framebuffer()[20], 0xF8U); CHECK_EQ(lcd.framebuffer()[128U + 20U], 0xFFU);
  CHECK_EQ(lcd.framebuffer()[256U + 20U], 0x3FU); CHECK_EQ(lcd.framebuffer()[384U + 20U], 0x00U);
  CHECK_EQ(lcd.framebuffer()[19], 0x00U); CHECK_EQ(lcd.framebuffer()[21], 0x00U);
  d.line({ 21, 9 }, { 21, 10 });                  // inside one page
  CHECK_EQ(lcd.framebuffer()[128U + 21U], 0x06U);
  d.line({ 22, -5 }, { 22, 2 });                  // clipped at the top and at the bottom
  d.line({ 22, 61 }, { 22, 100 });
  CHECK_EQ(lcd.framebuffer()[22], 0x07U); CHECK_EQ(lcd.framebuffer()[7U * 128U + 22U], 0xE0U);
  d.set_color(color::black);
  d.line({ 20, 6 }, { 20, 17 });                  // pixels off
  CHECK_EQ(lcd.framebuffer()[20], 0x38U); CHECK_EQ(lcd.framebuffer()[128U + 20U], 0x00U); CHECK_EQ(lcd.framebuffer()[256U + 20U], 0x3CU);
  // a horizontal line is one bit per column
  d.set_color(color::white);
  d.line({ 34, 42 }, { 30, 42 });
  CHECK_EQ(lcd.framebuffer()[5U * 128U + 29U], 0x00U); CHECK_EQ(lcd.framebuffer()[5U * 128U + 30U], 0x04U);
  CHECK_EQ(lcd.framebuffer()[5U * 128U + 34U], 0x04U); CHECK_EQ(lcd.framebuffer()[5U * 128U + 35U], 0x00U);
  d.line({ 125, 43 }, { 300, 43 });               // clipped at the right, no wrap into the next page
  CHECK_EQ(lcd.framebuffer()[5U * 128U + 127U], 0x08U); CHECK_EQ(lcd.framebuffer()[5U * 128U + 124U], 0x00U);
  CHECK_EQ(lcd.framebuffer()[6U * 128U + 0U], 0x00U);
  // the box uses the native horizontal line, right and bottom are outside
  d.box({ 40, 6, 43, 10 });
  CHECK_EQ(lcd.framebuffer()[39], 0x00U); CHECK_EQ(lcd.framebuffer()[40], 0xC0U); CHECK_EQ(lcd.framebuffer()[42], 0xC0U);
  CHECK_EQ(lcd.framebuffer()[43], 0x00U); CHECK_EQ(lcd.framebuffer()[128U + 40U], 0x03U);
  d.present_lock(false);
  head::ST7565<head::ST7565_ST7565, 64, 128, drv::orientation_90> rot(nullptr);
  check_rotated_lines(rot);
  io_stub::clear();
  lcd.display_contrast(0x80U);
  CHECK_EQ(io_stub::written()[1], 0x20U);
  // ST7567 has no booster command, UC1701 with a column offset of 4
  head::ST7565<head::ST7565_ST7567, 128, 64> st67(nullptr);
  io_stub::clear();
  st67.init();
  CHECK_EQ(io_stub::written()[5], 0x2CU);
  head::ST7565<head::ST7565_UC1701, 128, 64, drv::orientation_0, 4U> uc(nullptr);
  io_stub::clear();
  uc.init();
  CHECK_EQ(io_stub::written()[18], 0x04U);
}


TEST_CASE(heads_ST7920)
{
  io_stub::clear();
  head::ST7920<128, 64> lcd(nullptr);
  lcd.init();
  const std::uint8_t* w = io_stub::written();
  REQUIRE(io_stub::written_size() == 7U + 32U * 34U);
  CHECK(io_stub::delay_total() >= 53U);
  CHECK_EQ(w[0], 0x30U); CHECK_EQ(w[2], 0x0CU); CHECK_EQ(w[3], 0x01U); CHECK_EQ(w[4], 0x06U); CHECK_EQ(w[5], 0x34U); CHECK_EQ(w[6], 0x36U);
  CHECK_EQ(w[7], 0x80U); CHECK_EQ(w[8], 0x80U);
  CHECK_EQ(w[7U + 34U], 0x81U);
  dc d(lcd);
  d.set_color(color::white);
  io_stub::clear();
  d.plot({ 0, 0 });
  d.plot({ 127, 63 });
  CHECK_EQ(lcd.framebuffer()[0], 0x80U);
  CHECK_EQ(lcd.framebuffer()[63U * 16U + 15U], 0x01U);
  CHECK_EQ(d.pixel_get({ 127, 63 }), color::white);
  // the last present carries row 0 in the first upper half block and row 63 as the last byte of the last lower half block
  w = io_stub::written();
  const std::size_t n = io_stub::written_size();
  CHECK_EQ(w[n - 1088U + 2U], 0x80U);
  CHECK_EQ(w[n - 1U], 0x01U);
  // native lines: a run along the columns is a byte fill with partial first and last byte (reversed end points)
  d.present_lock();
  d.line({ 9, 10 }, { 3, 10 });
  CHECK_EQ(lcd.framebuffer()[160], 0x1FU); CHECK_EQ(lcd.framebuffer()[161], 0xC0U); CHECK_EQ(lcd.framebuffer()[162], 0x00U);
  d.line({ 1, 11 }, { 2, 11 });                   // inside one byte
  CHECK_EQ(lcd.framebuffer()[176], 0x60U);
  d.line({ 8, 12 }, { 23, 12 });                  // exactly two bytes
  CHECK_EQ(lcd.framebuffer()[192], 0x00U); CHECK_EQ(lcd.framebuffer()[193], 0xFFU);
  CHECK_EQ(lcd.framebuffer()[194], 0xFFU); CHECK_EQ(lcd.framebuffer()[195], 0x00U);
  d.line({ -5, 13 }, { 2, 13 });                  // clipped left and right
  d.line({ 125, 13 }, { 300, 13 });
  CHECK_EQ(lcd.framebuffer()[208], 0xE0U); CHECK_EQ(lcd.framebuffer()[223], 0x07U); CHECK_EQ(lcd.framebuffer()[224], 0x00U);
  d.set_color(color::black);
  d.line({ 4, 10 }, { 8, 10 });                   // pixels off
  CHECK_EQ(lcd.framebuffer()[160], 0x10U); CHECK_EQ(lcd.framebuffer()[161], 0x40U);
  // a run along the rows is one bit per row
  d.set_color(color::white);
  d.line({ 5, 22 }, { 5, 20 });
  CHECK_EQ(lcd.framebuffer()[304], 0x00U); CHECK_EQ(lcd.framebuffer()[320], 0x04U); CHECK_EQ(lcd.framebuffer()[336], 0x04U);
  CHECK_EQ(lcd.framebuffer()[352], 0x04U); CHECK_EQ(lcd.framebuffer()[368], 0x00U);
  // the box uses the native horizontal line, right and bottom are outside
  d.box({ 8, 30, 13, 32 });
  CHECK_EQ(lcd.framebuffer()[480], 0x00U); CHECK_EQ(lcd.framebuffer()[481], 0xF8U);
  CHECK_EQ(lcd.framebuffer()[497], 0xF8U); CHECK_EQ(lcd.framebuffer()[513], 0x00U);
  head::ST7920<64, 128, drv::orientation_90> rot(nullptr);
  check_rotated_lines(rot);
}


TEST_CASE(heads_SSD1680)
{
  io_stub::clear();
  head::SSD1680<122, 250> epd(nullptr);
  epd.init();
  // software reset (BUSY not readable: fallback delay), gate driver 250 lines, data entry, RAM window, border, update control, sensor
  const std::uint8_t* w = io_stub::written();
  REQUIRE(io_stub::written_size() == 22U);
  CHECK_EQ(io_stub::delay_total(), 10U + 200U);
  CHECK_EQ(w[0], 0x12U);
  CHECK_EQ(w[1], 0x01U); CHECK_EQ(w[2], 0xF9U); CHECK_EQ(w[3], 0x00U); CHECK_EQ(w[4], 0x00U);
  CHECK_EQ(w[5], 0x11U); CHECK_EQ(w[6], 0x03U);
  CHECK_EQ(w[7], 0x44U); CHECK_EQ(w[8], 0x00U); CHECK_EQ(w[9], 0x0FU);
  CHECK_EQ(w[10], 0x45U); CHECK_EQ(w[13], 0xF9U); CHECK_EQ(w[14], 0x00U);
  CHECK_EQ(w[15], 0x3CU); CHECK_EQ(w[16], 0x05U);
  CHECK_EQ(w[17], 0x21U); CHECK_EQ(w[18], 0x00U); CHECK_EQ(w[19], 0x80U);
  CHECK_EQ(w[20], 0x18U); CHECK_EQ(w[21], 0x80U);
  // present: counters, 4000 byte white frame, update sequence F7h, master activation, busy wait
  dc d(epd);
  d.present_lock();
  io_stub::clear();
  d.present_lock(false);
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 6U + 4000U + 3U);
  CHECK_EQ(w[0], 0x4EU); CHECK_EQ(w[2], 0x4FU); CHECK_EQ(w[5], 0x24U); CHECK_EQ(w[6], 0xFFU);
  CHECK_EQ(w[4006], 0x22U); CHECK_EQ(w[4007], 0xF7U); CHECK_EQ(w[4008], 0x20U);
  CHECK_EQ(io_stub::delay_total(), 3000U);
  // nothing changed: no refresh
  io_stub::clear();
  d.present_lock();
  d.present_lock(false);
  CHECK_EQ(io_stub::written_size(), 0U);
  // black and white are swapped: white is ink and clears the bit, black and color::none are paper and set it
  d.set_color(color::white);
  io_stub::clear();
  d.plot({ 0, 0 });
  CHECK_EQ(epd.framebuffer()[0], 0x7FU);
  CHECK_EQ(d.pixel_get({ 0, 0 }), color::white);
  CHECK_EQ(d.pixel_get({ 1, 0 }), color::black);
  CHECK_EQ(io_stub::written()[6], 0x7FU);
  // the BUSY pin can be polled: one read when it reports idle
  static const std::uint8_t idle[1] = { 0x00U };
  io_stub::clear();
  io_stub::set_read_data(idle, 1U);
  d.plot({ 1, 1 });
  CHECK_EQ(io_stub::read_calls(), 1U);
  CHECK_EQ(io_stub::delay_total(), 0U);

  // picture mode: dark is ink and light is paper, also for lines, for cls() and in what is read back
  d.present_lock();
  d.picture_mode();
  d.set_color(color::black);
  d.plot({ 16, 0 });
  d.line({ 24, 0 }, { 27, 0 });
  d.set_color(color::white);
  d.plot({ 17, 0 });
  CHECK_EQ(epd.framebuffer()[2], 0x7FU); CHECK_EQ(epd.framebuffer()[3], 0x0FU);
  CHECK_EQ(d.pixel_get({ 16, 0 }), color::black);
  CHECK_EQ(d.pixel_get({ 17, 0 }), color::white);
  d.picture_mode(false);
  CHECK_EQ(d.pixel_get({ 16, 0 }), color::white);
  CHECK_EQ(d.pixel_get({ 17, 0 }), color::black);
  d.cls(color::white);
  CHECK_EQ(epd.framebuffer()[0], 0x00U);
  d.picture_mode();
  d.cls(color::white);
  CHECK_EQ(epd.framebuffer()[0], 0xFFU);
  d.cls(color::black);
  CHECK_EQ(epd.framebuffer()[0], 0x00U);
  d.cls();                                        // color::none is paper in both modes
  CHECK_EQ(epd.framebuffer()[0], 0xFFU);
  d.picture_mode(false);
  d.cls();
  CHECK_EQ(epd.framebuffer()[0], 0xFFU);
  d.present_lock(false);

  // tri color: red plane, red pixels are white in the black/white plane
  head::SSD1680<122, 250, drv::orientation_0, true> tri(nullptr);
  tri.init();
  dc dt(tri);
  dt.set_color(color::red);
  io_stub::clear();
  dt.plot({ 0, 0 });
  CHECK_EQ(dt.pixel_get({ 0, 0 }), color::red);
  CHECK_EQ(tri.framebuffer()[0], 0xFFU);
  REQUIRE(io_stub::written_size() == 6U + 4000U + 6U + 4000U + 3U);
  CHECK_EQ(io_stub::written()[4006U + 5U], 0x26U);
  CHECK_EQ(io_stub::written()[4006U + 6U], 0x80U);
  // native lines on both planes: red is paper in the black/white plane, ink clears the red plane
  dt.present_lock();
  dt.line({ 1, 5 }, { 10, 5 });
  CHECK_EQ(tri.framebuffer()[80], 0xFFU); CHECK_EQ(tri.framebuffer()[81], 0xFFU);
  CHECK_EQ(dt.pixel_get({ 0, 5 }), color::black); CHECK_EQ(dt.pixel_get({ 1, 5 }), color::red);
  CHECK_EQ(dt.pixel_get({ 10, 5 }), color::red);  CHECK_EQ(dt.pixel_get({ 11, 5 }), color::black);
  dt.set_color(color::white);
  dt.line({ 4, 5 }, { 6, 5 });
  CHECK_EQ(tri.framebuffer()[80], 0xF1U);
  CHECK_EQ(dt.pixel_get({ 3, 5 }), color::red); CHECK_EQ(dt.pixel_get({ 4, 5 }), color::white);
  CHECK_EQ(dt.pixel_get({ 6, 5 }), color::white); CHECK_EQ(dt.pixel_get({ 7, 5 }), color::red);

  // 1.54 inch 200 x 200 panel: all 200 sources, X range 25 bytes
  head::SSD1680<200, 200> square(nullptr);
  io_stub::clear();
  square.init();
  CHECK_EQ(io_stub::written()[9], 0x18U);
  CHECK_EQ(io_stub::written()[19], 0x00U);
  // native lines: a run along the sources is a byte fill with partial first and last byte (reversed end points)
  dc ds(square);
  ds.present_lock();
  ds.set_color(color::white);
  ds.line({ 9, 10 }, { 3, 10 });
  CHECK_EQ(square.framebuffer()[250], 0xE0U); CHECK_EQ(square.framebuffer()[251], 0x3FU); CHECK_EQ(square.framebuffer()[252], 0xFFU);
  ds.line({ 1, 11 }, { 2, 11 });                  // inside one byte
  CHECK_EQ(square.framebuffer()[275], 0x9FU);
  ds.line({ 8, 12 }, { 23, 12 });                 // exactly two bytes
  CHECK_EQ(square.framebuffer()[300], 0xFFU); CHECK_EQ(square.framebuffer()[301], 0x00U);
  CHECK_EQ(square.framebuffer()[302], 0x00U); CHECK_EQ(square.framebuffer()[303], 0xFFU);
  ds.line({ -5, 13 }, { 2, 13 });                 // clipped left and right
  ds.line({ 197, 13 }, { 300, 13 });
  CHECK_EQ(square.framebuffer()[325], 0x1FU); CHECK_EQ(square.framebuffer()[349], 0xF8U); CHECK_EQ(square.framebuffer()[350], 0xFFU);
  ds.line({ 0, 200 }, { 50, 200 });               // outside
  ds.line({ 0, -1 }, { 50, -1 });
  CHECK_EQ(square.framebuffer()[0], 0xFFU); CHECK_EQ(square.framebuffer()[4999], 0xFFU);
  ds.set_color(color::black);
  ds.line({ 4, 10 }, { 8, 10 });                  // paper over ink
  CHECK_EQ(square.framebuffer()[250], 0xEFU); CHECK_EQ(square.framebuffer()[251], 0xBFU);
  // a run along the gates is one bit per row
  ds.set_color(color::white);
  ds.line({ 5, 22 }, { 5, 20 });
  CHECK_EQ(square.framebuffer()[475], 0xFFU); CHECK_EQ(square.framebuffer()[500], 0xFBU); CHECK_EQ(square.framebuffer()[525], 0xFBU);
  CHECK_EQ(square.framebuffer()[550], 0xFBU); CHECK_EQ(square.framebuffer()[575], 0xFFU);
  ds.line({ 6, 198 }, { 6, 250 });                // clipped at the bottom
  CHECK_EQ(square.framebuffer()[4925], 0xFFU); CHECK_EQ(square.framebuffer()[4950], 0xFDU); CHECK_EQ(square.framebuffer()[4975], 0xFDU);
  // the box uses the native horizontal line, right and bottom are outside
  ds.box({ 8, 30, 13, 32 });
  CHECK_EQ(square.framebuffer()[750], 0xFFU); CHECK_EQ(square.framebuffer()[751], 0x07U);
  CHECK_EQ(square.framebuffer()[776], 0x07U); CHECK_EQ(square.framebuffer()[801], 0xFFU);

  // landscape 2.13 inch: logical (0, 0) is source 121, gate 0
  head::SSD1680<250, 122, drv::orientation_90> land(nullptr);
  land.init();
  dc dn(land);
  dn.set_color(color::white);
  dn.plot({ 0, 0 });
  CHECK_EQ(land.framebuffer()[15], 0xBFU);
  // a horizontal line runs along the gates (source 121), a vertical line along the sources (gate 0, sources 121 .. 114)
  dn.present_lock();
  dn.line({ 0, 0 }, { 3, 0 });
  CHECK_EQ(land.framebuffer()[15], 0xBFU); CHECK_EQ(land.framebuffer()[31], 0xBFU); CHECK_EQ(land.framebuffer()[47], 0xBFU);
  CHECK_EQ(land.framebuffer()[63], 0xBFU); CHECK_EQ(land.framebuffer()[79], 0xFFU);
  dn.line({ 0, 0 }, { 0, 7 });
  CHECK_EQ(land.framebuffer()[13], 0xFFU); CHECK_EQ(land.framebuffer()[14], 0xC0U); CHECK_EQ(land.framebuffer()[15], 0x3FU);
  CHECK_EQ(land.framebuffer()[30], 0xFFU);
}


TEST_CASE(heads_SSD1683)
{
  // 4.2" 400 x 300: X addresses in bytes, the red RAM is ignored (21h = 40h) on a black / white panel
  static head::SSD1680<400, 300, drv::orientation_0, false, false, 4000U, 127U, head::SSD1680_SSD1683> epd(nullptr);
  io_stub::clear();
  epd.init();
  static const std::uint8_t init[] = { 0x12U, 0x01U, 0x2BU, 0x01U, 0x00U, 0x11U, 0x03U, 0x44U, 0x00U, 0x31U, 0x45U, 0x00U, 0x00U, 0x2BU, 0x01U,
                                       0x3CU, 0x05U, 0x21U, 0x40U, 0x00U, 0x18U, 0x80U };
  REQUIRE(io_stub::written_size() == sizeof(init));
  CHECK_EQ(find_bytes(io_stub::written(), sizeof(init), init, sizeof(init)), 0L);
  // black/white/red: the red RAM is used
  static head::SSD1680<400, 300, drv::orientation_0, true, false, 25000U, 127U, head::SSD1680_SSD1683> red(nullptr);
  io_stub::clear();
  red.init();
  CHECK_EQ(io_stub::written()[18], 0x00U);
}


TEST_CASE(heads_SSD1677)
{
  // 4.26" 800 x 480: soft start, gates not interlaced, X addresses in pixels (0 .. 799), border 01h, two byte X counter
  static head::SSD1680<800, 480, drv::orientation_0m, false, false, 4000U, 127U, head::SSD1680_SSD1677, 0x02U> epd(nullptr);
  io_stub::clear();
  epd.init();
  static const std::uint8_t init[] = { 0x12U, 0x0CU, 0xAEU, 0xC7U, 0xC3U, 0xC0U, 0x80U, 0x01U, 0xDFU, 0x01U, 0x02U, 0x11U, 0x03U,
                                       0x44U, 0x00U, 0x00U, 0x1FU, 0x03U, 0x45U, 0x00U, 0x00U, 0xDFU, 0x01U,
                                       0x3CU, 0x01U, 0x21U, 0x40U, 0x00U, 0x18U, 0x80U };
  REQUIRE(io_stub::written_size() == sizeof(init));
  CHECK_EQ(find_bytes(io_stub::written(), sizeof(init), init, sizeof(init)), 0L);
  io_stub::clear();
  dc d(epd);
  d.plot({ 0, 0 }, color::white);
  static const std::uint8_t counters[7] = { 0x4EU, 0x00U, 0x00U, 0x4FU, 0x00U, 0x00U, 0x24U };
  CHECK_EQ(find_bytes(io_stub::written(), 20U, counters, 7U), 0L);
  // deep sleep has only the mode 11b
  io_stub::clear();
  epd.shutdown();
  CHECK_EQ(io_stub::written()[0], 0x10U); CHECK_EQ(io_stub::written()[1], 0x03U);
}


TEST_CASE(heads_UC8151)
{
  // 2.9" 128 x 296 black / white: panel setting, resolution in 3 bytes, white border; the power stays off
  static head::UC8151<head::UC8151_UC8151, 128, 296> epd(nullptr);
  io_stub::clear();
  epd.init();
  static const std::uint8_t init[] = { 0x00U, 0x1FU, 0x61U, 0x80U, 0x01U, 0x28U, 0x50U, 0x97U };
  REQUIRE(io_stub::written_size() == sizeof(init));
  CHECK_EQ(find_bytes(io_stub::written(), sizeof(init), init, sizeof(init)), 0L);
  CHECK_EQ(io_stub::delay_total(), 10U + 1U + 200U);          // BUSY not readable: fallback delay
  // present: the inverted frame as the old one, the frame, power on, refresh, power off
  dc d(epd);
  d.present_lock();
  d.set_color(color::white);
  d.plot({ 0, 0 });
  io_stub::clear();
  d.present_lock(false);
  const std::uint8_t* w = io_stub::written();
  REQUIRE(io_stub::written_size() == 2U * (1U + 4736U) + 3U);
  CHECK_EQ(w[0], 0x10U);    CHECK_EQ(w[1], 0x80U);    CHECK_EQ(w[2], 0x00U);    CHECK_EQ(w[4736], 0x00U);
  CHECK_EQ(w[4737], 0x13U); CHECK_EQ(w[4738], 0x7FU); CHECK_EQ(w[4739], 0xFFU); CHECK_EQ(w[9474], 0x04U);
  CHECK_EQ(w[9475], 0x12U); CHECK_EQ(w[9476], 0x02U);
  CHECK_EQ(io_stub::delay_total(), 3U + 200U + 5000U + 200U);
  // nothing changed: no refresh
  io_stub::clear();
  d.present_lock();
  d.present_lock(false);
  CHECK_EQ(io_stub::written_size(), 0U);
  // the BUSY pin is polled: no fallback delay for the power on, the stub has no data for the other two
  static const std::uint8_t idle[1] = { 0x00U };
  io_stub::set_read_data(idle, 1U);
  d.plot({ 1, 0 });
  CHECK_EQ(io_stub::read_calls(), 3U);
  CHECK_EQ(io_stub::delay_total(), 3U + 5000U + 200U);
  // a controller which stays busy: one timeout of 40 s, no refresh command after it
  struct stuck {
    static bool read(io::handle_type, std::uint32_t, std::uint8_t* data, std::size_t& length) { data[0] = 0x01U; length = 1U; return true; }
  };
  io_stub::clear();
  io_stub::set_read_hook(stuck::read);
  d.plot({ 2, 0 });
  CHECK_EQ(io_stub::delay_total(), 1U + 40000U);
  CHECK_EQ(io_stub::written_size(), 2U * (1U + 4736U) + 1U);
  io_stub::clear();
  // picture mode: black is ink
  d.present_lock();
  d.picture_mode();
  d.plot({ 8, 0 }, color::black);
  d.plot({ 9, 0 }, color::white);
  CHECK_EQ(epd.framebuffer()[1], 0x7FU);
  d.picture_mode(false);
  d.present_lock(false);
  // shutdown: border floating, deep sleep with the check code
  io_stub::clear();
  epd.shutdown();
  static const std::uint8_t sleep[] = { 0x50U, 0xD7U, 0x07U, 0xA5U };
  REQUIRE(io_stub::written_size() == sizeof(sleep));
  CHECK_EQ(find_bytes(io_stub::written(), sizeof(sleep), sleep, sizeof(sleep)), 0L);

  // 4.2" black/white/red in portrait: resolution in 4 bytes, red mode; the planes are sent as they are
  static head::UC8151<head::UC8151_UC8176, 300, 400, drv::orientation_90, true> red(nullptr);
  io_stub::clear();
  red.init();
  static const std::uint8_t init_red[] = { 0x00U, 0x0FU, 0x61U, 0x01U, 0x90U, 0x01U, 0x2CU, 0x50U, 0x57U };
  REQUIRE(io_stub::written_size() == sizeof(init_red));
  CHECK_EQ(find_bytes(io_stub::written(), sizeof(init_red), init_red, sizeof(init_red)), 0L);
  dc dr(red);
  CHECK_EQ(dr.pixel_get({ 3, 3 }), color::black);
  dr.plot({ 3, 3 }, color::red);
  CHECK_EQ(dr.pixel_get({ 3, 3 }), color::red);
  CHECK_EQ(io_stub::delay_total(), 10U + 1U + 200U + 3U + 200U + 25000U + 200U);

  // 7.5" 800 x 480: power, booster, two byte data interval
  static head::UC8151<head::UC8151_UC8179, 800, 480> big(nullptr);
  io_stub::clear();
  big.init();
  static const std::uint8_t init_big[] = { 0x01U, 0x07U, 0x07U, 0x3FU, 0x3FU, 0x06U, 0x17U, 0x17U, 0x28U, 0x17U, 0x00U, 0x1FU,
                                           0x61U, 0x03U, 0x20U, 0x01U, 0xE0U, 0x15U, 0x00U, 0x60U, 0x22U, 0x50U, 0x21U, 0x07U };
  REQUIRE(io_stub::written_size() == sizeof(init_big));
  CHECK_EQ(find_bytes(io_stub::written(), sizeof(init_big), init_big, sizeof(init_big)), 0L);
  io_stub::clear();
  big.shutdown();
  CHECK_EQ(io_stub::written()[1], 0xA1U);

  // 3.7" 240 x 416: two byte panel setting
  static head::UC8151<head::UC8151_UC8253, 240, 416> tall(nullptr);
  io_stub::clear();
  tall.init();
  static const std::uint8_t init_tall[] = { 0x00U, 0x1FU, 0x0DU, 0x61U, 0xF0U, 0x01U, 0xA0U, 0x50U, 0x97U };
  REQUIRE(io_stub::written_size() == sizeof(init_tall));
  CHECK_EQ(find_bytes(io_stub::written(), sizeof(init_tall), init_tall, sizeof(init_tall)), 0L);
}


TEST_CASE(heads_JD79667)
{
  io_stub::clear();
  head::JD79667<> epd(nullptr);
  epd.init();
  // init sequence of the reference drivers, resolution 200 x 384, power on (BUSY not readable: fallback delays)
  static const std::uint8_t init[43] = { 0x4DU, 0x78U,  0x00U, 0x0FU, 0x29U,  0x01U, 0x07U, 0x00U,  0x03U, 0x10U, 0x54U, 0x44U,
                                         0x06U, 0x05U, 0x00U, 0x3FU, 0x0AU, 0x25U, 0x12U, 0x1AU,  0x50U, 0x37U,  0x60U, 0x02U, 0x02U,
                                         0x61U, 0x00U, 0xC8U, 0x01U, 0x80U,  0xE7U, 0x1CU,  0xE3U, 0x22U,  0xB4U, 0xD0U,  0xB5U, 0x03U,
                                         0xE9U, 0x01U,  0x30U, 0x08U,  0x04U };
  REQUIRE(io_stub::written_size() == sizeof(init));
  CHECK_EQ(find_bytes(io_stub::written(), io_stub::written_size(), init, sizeof(init)), 0L);
  CHECK_EQ(io_stub::init_calls(), 1U);
  CHECK_EQ(io_stub::delay_total(), 10U + 200U + 200U);

  // 1.54 inch 200 x 200 panel, present: 10000 byte white frame, refresh, busy wait
  head::JD79667<200, 200> square(nullptr);
  io_stub::clear();
  square.init();
  CHECK_EQ(io_stub::written()[26], 0x00U); CHECK_EQ(io_stub::written()[27], 0xC8U);
  CHECK_EQ(io_stub::written()[28], 0x00U); CHECK_EQ(io_stub::written()[29], 0xC8U);
  dc d(square);
  d.present_lock();
  io_stub::clear();
  d.present_lock(false);
  const std::uint8_t* w = io_stub::written();
  REQUIRE(io_stub::written_size() == 1U + 10000U + 2U);
  CHECK_EQ(w[0], 0x10U); CHECK_EQ(w[1], 0x55U); CHECK_EQ(w[10000], 0x55U);
  CHECK_EQ(w[10001], 0x12U); CHECK_EQ(w[10002], 0x00U);
  CHECK_EQ(io_stub::delay_total(), 25000U);
  // nothing changed: no refresh
  io_stub::clear();
  d.present_lock();
  d.present_lock(false);
  CHECK_EQ(io_stub::written_size(), 0U);
  // 2 bit per pixel, left pixel in bits 7:6: black 00, white 01, yellow 10, red 11; black and white are swapped
  d.present_lock();
  d.set_color(color::white);
  d.plot({ 0, 0 });
  d.set_color(color::yellow);
  d.plot({ 1, 0 });
  d.set_color(color::red);
  d.plot({ 2, 0 });
  d.plot({ 199, 199 });
  CHECK_EQ(square.framebuffer()[0], 0x2DU);
  CHECK_EQ(square.framebuffer()[9999], 0x57U);
  CHECK_EQ(d.pixel_get({ 0, 0 }), color::white);
  CHECK_EQ(d.pixel_get({ 1, 0 }), color::yellow);
  CHECK_EQ(d.pixel_get({ 2, 0 }), color::red);
  CHECK_EQ(d.pixel_get({ 3, 0 }), color::black);
  d.set_color(color::black);
  d.plot({ 2, 0 });
  CHECK_EQ(square.framebuffer()[0], 0x25U);
  // native lines: a run along the sources is a byte fill with partial first and last byte (reversed end points)
  d.set_color(color::red);
  d.line({ 9, 10 }, { 1, 10 });
  CHECK_EQ(square.framebuffer()[500], 0x7FU); CHECK_EQ(square.framebuffer()[501], 0xFFU);
  CHECK_EQ(square.framebuffer()[502], 0xF5U); CHECK_EQ(square.framebuffer()[503], 0x55U);
  CHECK_EQ(d.pixel_get({ 0, 10 }), color::black); CHECK_EQ(d.pixel_get({ 1, 10 }), color::red);
  CHECK_EQ(d.pixel_get({ 9, 10 }), color::red);   CHECK_EQ(d.pixel_get({ 10, 10 }), color::black);
  d.set_color(color::yellow);
  d.line({ 1, 11 }, { 2, 11 });                   // inside one byte
  CHECK_EQ(square.framebuffer()[550], 0x69U);
  d.set_color(color::white);
  d.line({ 4, 12 }, { 7, 12 });                   // exactly one byte
  CHECK_EQ(square.framebuffer()[600], 0x55U); CHECK_EQ(square.framebuffer()[601], 0x00U); CHECK_EQ(square.framebuffer()[602], 0x55U);
  d.line({ -5, 13 }, { 2, 13 });                  // clipped left and right
  d.line({ 197, 13 }, { 300, 13 });
  CHECK_EQ(square.framebuffer()[650], 0x01U); CHECK_EQ(square.framebuffer()[699], 0x40U); CHECK_EQ(square.framebuffer()[700], 0x55U);
  d.line({ 0, 200 }, { 50, 200 });                // outside
  d.line({ 0, -1 }, { 50, -1 });
  CHECK_EQ(square.framebuffer()[0], 0x25U); CHECK_EQ(square.framebuffer()[9999], 0x57U);
  // a run along the gates is one pixel per row
  d.set_color(color::red);
  d.line({ 5, 22 }, { 5, 20 });
  CHECK_EQ(square.framebuffer()[951], 0x55U);  CHECK_EQ(square.framebuffer()[1001], 0x75U); CHECK_EQ(square.framebuffer()[1051], 0x75U);
  CHECK_EQ(square.framebuffer()[1101], 0x75U); CHECK_EQ(square.framebuffer()[1151], 0x55U);
  d.set_color(color::white);
  d.line({ 6, 198 }, { 6, 250 });                 // clipped at the bottom
  CHECK_EQ(square.framebuffer()[9851], 0x55U); CHECK_EQ(square.framebuffer()[9901], 0x51U); CHECK_EQ(square.framebuffer()[9951], 0x51U);
  // the box uses the native horizontal line, right and bottom are outside
  d.set_color(color::yellow);
  d.box({ 8, 30, 13, 32 });
  CHECK_EQ(square.framebuffer()[1501], 0x55U); CHECK_EQ(square.framebuffer()[1502], 0xAAU); CHECK_EQ(square.framebuffer()[1503], 0x95U);
  CHECK_EQ(square.framebuffer()[1552], 0xAAU); CHECK_EQ(square.framebuffer()[1553], 0x95U); CHECK_EQ(square.framebuffer()[1602], 0x55U);
  // the BUSY_N pin can be polled: one read when the controller reports idle
  static const std::uint8_t idle[1] = { 0x00U };
  io_stub::clear();
  io_stub::set_read_data(idle, 1U);
  d.present_lock(false);
  CHECK_EQ(io_stub::read_calls(), 1U);
  CHECK_EQ(io_stub::delay_total(), 0U);
  CHECK_EQ(io_stub::written()[1], 0x25U);
  // picture mode: black and white are not swapped, the pigments are the same in both modes
  d.present_lock();
  d.picture_mode();
  d.set_color(color::black);
  d.line({ 8, 0 }, { 8, 0 });
  d.set_color(color::white);
  d.plot({ 9, 0 });
  d.set_color(color::yellow);
  d.plot({ 10, 0 });
  d.set_color(color::red);
  d.plot({ 11, 0 });
  CHECK_EQ(square.framebuffer()[2], 0x1BU);
  CHECK_EQ(d.pixel_get({ 8, 0 }), color::black);
  CHECK_EQ(d.pixel_get({ 9, 0 }), color::white);
  d.picture_mode(false);
  CHECK_EQ(d.pixel_get({ 8, 0 }), color::white);
  CHECK_EQ(d.pixel_get({ 9, 0 }), color::black);
  CHECK_EQ(d.pixel_get({ 10, 0 }), color::yellow);
  CHECK_EQ(d.pixel_get({ 11, 0 }), color::red);
  d.present_lock(false);
  // shutdown: power off, deep sleep with the check code
  io_stub::clear();
  square.shutdown();
  static const std::uint8_t off[4] = { 0x02U, 0x00U, 0x07U, 0xA5U };
  REQUIRE(io_stub::written_size() == sizeof(off));
  CHECK_EQ(find_bytes(io_stub::written(), io_stub::written_size(), off, sizeof(off)), 0L);

  // landscape 2.66 inch 184 x 360 panel: logical (0, 0) is source 183, gate 0
  head::JD79667<360, 184, drv::orientation_90> land(nullptr);
  io_stub::clear();
  land.init();
  CHECK_EQ(io_stub::written()[27], 0xB8U); CHECK_EQ(io_stub::written()[28], 0x01U); CHECK_EQ(io_stub::written()[29], 0x68U);
  dc dn(land);
  dn.present_lock();
  dn.set_color(color::white);
  dn.plot({ 0, 0 });
  CHECK_EQ(land.framebuffer()[45], 0x54U);
  // a horizontal line runs along the gates (source 183), a vertical line along the sources (gate 0, sources 183 .. 176)
  dn.line({ 0, 0 }, { 3, 0 });
  CHECK_EQ(land.framebuffer()[45], 0x54U);  CHECK_EQ(land.framebuffer()[91], 0x54U); CHECK_EQ(land.framebuffer()[137], 0x54U);
  CHECK_EQ(land.framebuffer()[183], 0x54U); CHECK_EQ(land.framebuffer()[229], 0x55U);
  dn.line({ 0, 0 }, { 0, 7 });
  CHECK_EQ(land.framebuffer()[43], 0x55U); CHECK_EQ(land.framebuffer()[44], 0x00U); CHECK_EQ(land.framebuffer()[45], 0x00U);
  CHECK_EQ(land.framebuffer()[90], 0x55U);
}


TEST_CASE(heads_IT8951)
{
  // 32 x 16 panel, no read support: no HRDY wait, no device info, fixed refresh delays
  io_stub::clear();
  head::IT8951<32, 16> epd(nullptr);
  CHECK(epd.is_graphic());
  epd.init();
  // run, device info, packed parameters, clear load (16 rows of 16 bytes white), end, INIT refresh of the screen, status read
  static const std::uint8_t init_head[48] = { 0x60U, 0x00U, 0x00U, 0x01U,  0x60U, 0x00U, 0x03U, 0x02U,
                                              0x60U, 0x00U, 0x00U, 0x11U,  0x00U, 0x00U, 0x00U, 0x04U,  0x00U, 0x00U, 0x00U, 0x01U,
                                              0x60U, 0x00U, 0x00U, 0x21U,  0x00U, 0x00U, 0x01U, 0x20U,  0x00U, 0x00U, 0x00U, 0x00U,
                                              0x00U, 0x00U, 0x00U, 0x00U,  0x00U, 0x00U, 0x00U, 0x20U,  0x00U, 0x00U, 0x00U, 0x10U,
                                              0x00U, 0x00U, 0xFFU, 0xFFU };
  static const std::uint8_t init_tail[38] = { 0xFFU, 0xFFU,  0x60U, 0x00U, 0x00U, 0x22U,
                                              0x60U, 0x00U, 0x00U, 0x34U,  0x00U, 0x00U, 0x00U, 0x00U,  0x00U, 0x00U, 0x00U, 0x00U,
                                              0x00U, 0x00U, 0x00U, 0x20U,  0x00U, 0x00U, 0x00U, 0x10U,  0x00U, 0x00U, 0x00U, 0x00U,
                                              0x60U, 0x00U, 0x00U, 0x10U,  0x00U, 0x00U, 0x12U, 0x24U };
  REQUIRE(io_stub::written_size() == 20U + 24U + 258U + 4U + 24U + 8U);
  CHECK_EQ(find_bytes(io_stub::written(), io_stub::written_size(), init_head, sizeof(init_head)), 0L);
  CHECK_EQ(find_bytes(io_stub::written(), io_stub::written_size(), init_tail, sizeof(init_tail)), 338L - 38L);
  CHECK_EQ(io_stub::init_calls(), 1U);
  CHECK_EQ(io_stub::delay_total(), 200U + 2000U);
  CHECK(!epd.device_info().valid);

  // a pixel is a load of 1 x 1: one dummy pixel in front (x % 4), padded to one word
  dc d(epd);
  d.present_lock();
  d.set_color(color::black);
  io_stub::clear();
  d.plot({ 5, 3 });
  static const std::uint8_t pixel[32] = { 0x60U, 0x00U, 0x00U, 0x21U,  0x00U, 0x00U, 0x01U, 0x20U,  0x00U, 0x00U, 0x00U, 0x05U,
                                          0x00U, 0x00U, 0x00U, 0x03U,  0x00U, 0x00U, 0x00U, 0x01U,  0x00U, 0x00U, 0x00U, 0x01U,
                                          0x00U, 0x00U, 0x00U, 0x00U,  0x60U, 0x00U, 0x00U, 0x22U };
  REQUIRE(io_stub::written_size() == sizeof(pixel));
  CHECK_EQ(find_bytes(io_stub::written(), io_stub::written_size(), pixel, sizeof(pixel)), 0L);
  CHECK_EQ(io_stub::write_calls(), 8U);
  // an unaligned horizontal line in gray level 8: 3 dummy pixels + 7 pixels, padded to 3 words (reversed end points)
  d.set_color(color::argb(0x80U, 0x80U, 0x80U));
  io_stub::clear();
  d.line({ 9, 2 }, { 3, 2 });
  const std::uint8_t* w = io_stub::written();
  REQUIRE(io_stub::written_size() == 24U + 8U + 4U);
  CHECK_EQ(w[11], 0x03U); CHECK_EQ(w[15], 0x02U); CHECK_EQ(w[19], 0x07U); CHECK_EQ(w[23], 0x01U);
  CHECK_EQ(w[26], 0x88U); CHECK_EQ(w[31], 0x88U); CHECK_EQ(w[35], 0x22U);
  // present: the changed area (3, 2) 7 x 2 is refreshed with GC16, the status can't be read: fixed delay
  io_stub::clear();
  d.present_lock(false);
  static const std::uint8_t dpy[24] = { 0x60U, 0x00U, 0x00U, 0x34U,  0x00U, 0x00U, 0x00U, 0x03U,  0x00U, 0x00U, 0x00U, 0x02U,
                                        0x00U, 0x00U, 0x00U, 0x07U,  0x00U, 0x00U, 0x00U, 0x02U,  0x00U, 0x00U, 0x00U, 0x02U };
  REQUIRE(io_stub::written_size() == sizeof(dpy) + 8U);
  CHECK_EQ(find_bytes(io_stub::written(), io_stub::written_size(), dpy, sizeof(dpy)), 0L);
  CHECK_EQ(io_stub::delay_total(), 500U);
  // nothing changed: no refresh
  io_stub::clear();
  d.present_lock();
  d.present_lock(false);
  CHECK_EQ(io_stub::written_size(), 0U);
  // a vertical line and a box are one load each, clipped to the screen; the box is 5 x 2 at (30, 14) -> 2 x 2
  d.present_lock();
  io_stub::clear();
  d.line({ 8, 10 }, { 8, 40 });
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 24U + 2U + 6U * 2U + 4U);
  CHECK_EQ(w[11], 0x08U); CHECK_EQ(w[15], 0x0AU); CHECK_EQ(w[19], 0x01U); CHECK_EQ(w[23], 0x06U);
  io_stub::clear();
  d.box({ 30, 14, 35, 20 });
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 24U + 2U + 2U * 2U + 4U);
  CHECK_EQ(w[11], 0x1EU); CHECK_EQ(w[15], 0x0EU); CHECK_EQ(w[19], 0x02U); CHECK_EQ(w[23], 0x02U);
  io_stub::clear();
  d.box({ 32, 0, 40, 8 });
  d.line({ 0, 16 }, { 31, 16 });
  CHECK_EQ(io_stub::written_size(), 0U);
  // a pixel block: one dummy pixel in front, the rows are padded to a word
  static const color::value_type block[4] = { color::black, color::white, color::white, color::black };
  io_stub::clear();
  d.blit({ 1, 0, 3, 2 }, block, 2U);
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 24U + 2U + 4U + 4U);
  CHECK_EQ(w[11], 0x01U); CHECK_EQ(w[15], 0x00U); CHECK_EQ(w[19], 0x02U); CHECK_EQ(w[23], 0x02U);
  CHECK_EQ(w[26], 0xF0U); CHECK_EQ(w[27], 0xFFU); CHECK_EQ(w[28], 0xFFU); CHECK_EQ(w[29], 0x0FU);
  // the waveform mode of present() can be changed, the area is the union of the loads above: (1, 0) .. (31, 15)
  epd.refresh_mode(epd.MODE_DU);
  io_stub::clear();
  d.present_lock(false);
  w = io_stub::written();
  CHECK_EQ(w[7], 0x01U); CHECK_EQ(w[11], 0x00U); CHECK_EQ(w[15], 0x1FU); CHECK_EQ(w[19], 0x10U); CHECK_EQ(w[23], 0x01U);
  // the data of a load is sent in packets of 128 words: 16 rows of 16 bytes are one packet
  d.present_lock();
  io_stub::clear();
  d.cls();
  CHECK_EQ(io_stub::write_calls(), 6U + 1U + 1U);
  // without device info (image buffer address) there is no read back
  io_stub::clear();
  CHECK_EQ(d.pixel_get({ 0, 0 }), color::none);
  CHECK_EQ(io_stub::read_calls(), 0U);
  // shutdown: sleep
  io_stub::clear();
  epd.shutdown();
  static const std::uint8_t sleep[4] = { 0x60U, 0x00U, 0x00U, 0x03U };
  REQUIRE(io_stub::written_size() == sizeof(sleep));
  CHECK_EQ(find_bytes(io_stub::written(), io_stub::written_size(), sleep, sizeof(sleep)), 0L);

  // device info: 800 x 600, image buffer 001236E0h, versions (low byte of a word first); the load address is set
  static const std::uint8_t info[40] = { 0x03U, 0x20U,  0x02U, 0x58U,  0x36U, 0xE0U,  0x00U, 0x12U,
                                         '6', 'M', '1', '4', 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U,
                                         '8', 'M', '1', '4', 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U };
  head::IT8951<32, 16> dev(nullptr);
  io_stub::clear();
  io_stub::set_read_option(1U);
  io_stub::set_read_data(info, sizeof(info));
  dev.init();
  CHECK(dev.device_info().valid);
  CHECK_EQ(dev.device_info().width, 800U);
  CHECK_EQ(dev.device_info().height, 600U);
  CHECK(dev.device_info().image_buffer == 0x001236E0UL);
  CHECK_EQ(dev.device_info().firmware[0], 'M'); CHECK_EQ(dev.device_info().firmware[1], '6');
  CHECK_EQ(dev.device_info().firmware[3], '1'); CHECK_EQ(dev.device_info().firmware[4], '\0');
  CHECK_EQ(dev.device_info().lut[1], '8');
  static const std::uint8_t lisar[24] = { 0x60U, 0x00U, 0x00U, 0x11U,  0x00U, 0x00U, 0x02U, 0x0AU,  0x00U, 0x00U, 0x00U, 0x12U,
                                          0x60U, 0x00U, 0x00U, 0x11U,  0x00U, 0x00U, 0x02U, 0x08U,  0x00U, 0x00U, 0x36U, 0xE0U };
  CHECK_EQ(find_bytes(io_stub::written(), io_stub::written_size(), lisar, sizeof(lisar)), 20L);
  // read back of pixel (5, 1): one word at buffer + 1 * 32 + 4, the odd pixel is the high byte, gray level in the upper nibble
  static const std::uint8_t mem[2] = { 0xA0U, 0x30U };
  dc dd(dev);
  io_stub::clear();
  io_stub::set_read_option(1U);
  io_stub::set_read_data(mem, sizeof(mem));
  CHECK_EQ(dd.pixel_get({ 5, 1 }), color::L4_to_color(10U));
  static const std::uint8_t burst[28] = { 0x60U, 0x00U, 0x00U, 0x12U,  0x00U, 0x00U, 0x37U, 0x04U,  0x00U, 0x00U, 0x00U, 0x12U,
                                          0x00U, 0x00U, 0x00U, 0x01U,  0x00U, 0x00U, 0x00U, 0x00U,  0x60U, 0x00U, 0x00U, 0x13U,
                                          0x60U, 0x00U, 0x00U, 0x15U };
  REQUIRE(io_stub::written_size() == sizeof(burst));
  CHECK_EQ(find_bytes(io_stub::written(), io_stub::written_size(), burst, sizeof(burst)), 0L);
  io_stub::set_read_option(1U);
  io_stub::set_read_data(mem, sizeof(mem));
  CHECK_EQ(dd.pixel_get({ 4, 1 }), color::L4_to_color(3U));

  // HRDY: one busy read in front of every packet when the controller is ready (the stub answers one read)
  static const std::uint8_t ready[1] = { 0x00U };
  head::IT8951<32, 16> rdy(nullptr);
  io_stub::clear();
  io_stub::set_read_data(ready, 1U);
  rdy.shutdown();
  CHECK_EQ(io_stub::read_calls(), 1U);
  CHECK_EQ(io_stub::delay_total(), 0U);

  // VCOM -1.50 V: the value can't be read, so it is set
  head::IT8951<32, 16, drv::orientation_0, 2U, 1500U> vc(nullptr);
  io_stub::clear();
  vc.init();
  static const std::uint8_t vcom[24] = { 0x60U, 0x00U, 0x00U, 0x39U,  0x00U, 0x00U, 0x00U, 0x00U,
                                         0x60U, 0x00U, 0x00U, 0x39U,  0x00U, 0x00U, 0x00U, 0x01U,  0x00U, 0x00U, 0x05U, 0xDCU,
                                         0x60U, 0x00U, 0x00U, 0x21U };
  CHECK_EQ(find_bytes(io_stub::written(), io_stub::written_size(), vcom, sizeof(vcom)), 20L);

  // portrait on the 32 x 16 panel: logical (0, 0) is physical (31, 0), a vertical line runs along the physical row 0
  head::IT8951<16, 32, drv::orientation_90> rot(nullptr);
  rot.init();
  dc dr(rot);
  dr.present_lock();
  dr.set_color(color::black);
  io_stub::clear();
  dr.plot({ 0, 0 });
  w = io_stub::written();
  CHECK_EQ(w[11], 0x1FU); CHECK_EQ(w[15], 0x00U); CHECK_EQ(w[19], 0x01U); CHECK_EQ(w[23], 0x01U);
  io_stub::clear();
  dr.line({ 0, 7 }, { 0, 0 });
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 24U + 2U + 4U + 4U);
  CHECK_EQ(w[11], 0x18U); CHECK_EQ(w[15], 0x00U); CHECK_EQ(w[19], 0x08U); CHECK_EQ(w[23], 0x01U);
  // a block of 2 x 1 logical pixels (black, white) at logical (0, 2): physical column 29, rows 0 .. 1
  static const color::value_type pair[2] = { color::black, color::white };
  io_stub::clear();
  dr.blit({ 0, 2, 2, 3 }, pair, 2U);
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 24U + 2U + 4U + 4U);
  CHECK_EQ(w[11], 0x1DU); CHECK_EQ(w[15], 0x00U); CHECK_EQ(w[19], 0x01U); CHECK_EQ(w[23], 0x02U);
  CHECK_EQ(w[26], 0xF0U); CHECK_EQ(w[28], 0xFFU);

  // color filter panel, layout 1: the first row is R G B .., every row is shifted one pixel to the left. A red box of
  // 6 x 2: level 15 for the pixels under a red filter, 0 for the others, the rows are padded to 2 words with the pattern
  static const color::value_type rgb[3] = { color::argb(0xFFU, 0x00U, 0x00U), color::argb(0x00U, 0xFFU, 0x00U), color::argb(0x00U, 0x00U, 0xFFU) };
  head::IT8951<32, 16, drv::orientation_0, 2U, 0U, 1U> cf(nullptr);
  cf.init();
  dc dcf(cf);
  dcf.present_lock();
  dcf.set_color(rgb[0]);
  io_stub::clear();
  dcf.box({ 0, 0, 6, 2 });
  static const std::uint8_t red_box[8] = { 0xF0U, 0x0FU, 0x00U, 0xF0U,  0x00U, 0xF0U, 0x0FU, 0x00U };
  REQUIRE(io_stub::written_size() == 24U + 2U + 8U + 4U);
  CHECK_EQ(find_bytes(io_stub::written(), io_stub::written_size(), red_box, sizeof(red_box)), 26L);
  // a green pixel under a green filter (4, 3) is level 15, under a blue filter (5, 3) level 0 (low nibble of the first byte)
  dcf.set_color(rgb[1]);
  io_stub::clear();
  dcf.plot({ 4, 3 });
  w = io_stub::written();
  CHECK_EQ(w[11], 0x04U); CHECK_EQ(w[26], 0xF0U); CHECK_EQ(w[27], 0x0FU);
  io_stub::clear();
  dcf.plot({ 5, 3 });
  w = io_stub::written();
  CHECK_EQ(w[11], 0x05U); CHECK_EQ(w[26], 0xF0U); CHECK_EQ(w[27], 0x0FU);
  // a gray has the same level under every filter
  dcf.set_color(color::argb(0x80U, 0x80U, 0x80U));
  io_stub::clear();
  dcf.box({ 0, 0, 4, 1 });
  w = io_stub::written();
  CHECK_EQ(w[26], 0x88U); CHECK_EQ(w[27], 0x88U);
  // a block of a red, a green and a blue pixel: all on at (0, 0), where the filters match, all off one pixel to the right
  io_stub::clear();
  dcf.blit({ 0, 0, 3, 1 }, rgb, 3U);
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 24U + 2U + 2U + 4U);
  CHECK_EQ(w[26], 0xFFU); CHECK_EQ(w[27], 0xFFU);
  io_stub::clear();
  dcf.blit({ 1, 0, 4, 1 }, rgb, 3U);
  w = io_stub::written();
  CHECK_EQ(w[26], 0xF0U); CHECK_EQ(w[27], 0x00U);
  // layout 5: the first row is G B R .., every row is shifted to the right; a red box of 4 x 2
  head::IT8951<32, 16, drv::orientation_0, 2U, 0U, 5U> cf5(nullptr);
  cf5.init();
  dc dcf5(cf5);
  dcf5.present_lock();
  dcf5.set_color(rgb[0]);
  io_stub::clear();
  dcf5.box({ 0, 0, 4, 2 });
  w = io_stub::written();
  CHECK_EQ(w[26], 0x00U); CHECK_EQ(w[27], 0xF0U); CHECK_EQ(w[28], 0xF0U); CHECK_EQ(w[29], 0x0FU);
  // layout 12: red and blue swapped, the first row is R B G .., shifted to the right
  head::IT8951<32, 16, drv::orientation_0, 2U, 0U, 12U> cf12(nullptr);
  cf12.init();
  dc dcf12(cf12);
  dcf12.present_lock();
  dcf12.set_color(rgb[0]);
  io_stub::clear();
  dcf12.box({ 0, 0, 4, 2 });
  w = io_stub::written();
  CHECK_EQ(w[26], 0xF0U); CHECK_EQ(w[27], 0x0FU); CHECK_EQ(w[28], 0x0FU); CHECK_EQ(w[29], 0x00U);
  // the filter belongs to the physical panel: in portrait the logical pixel (0, 0) is the physical (31, 0), a green filter
  head::IT8951<16, 32, drv::orientation_90, 2U, 0U, 1U> cfr(nullptr);
  cfr.init();
  dc dcfr(cfr);
  dcfr.present_lock();
  dcfr.set_color(rgb[1]);
  io_stub::clear();
  dcfr.plot({ 0, 0 });
  w = io_stub::written();
  CHECK_EQ(w[11], 0x1FU); CHECK_EQ(w[26], 0xF0U); CHECK_EQ(w[27], 0x0FU);
}


TEST_CASE(heads_SSD1322)
{
  io_stub::clear();
  head::SSD1322<256, 64> oled(nullptr);
  oled.init();
  const std::uint8_t* w = io_stub::written();
  REQUIRE(io_stub::written_size() == 40U + 7U + 8192U);
  CHECK_EQ(w[0], 0xFDU); CHECK_EQ(w[1], 0x12U); CHECK_EQ(w[2], 0xAEU); CHECK_EQ(w[3], 0xB3U);
  CHECK_EQ(w[11], 0xA0U); CHECK_EQ(w[12], 0x04U); CHECK_EQ(w[13], 0x11U);
  CHECK_EQ(w[40], 0x15U); CHECK_EQ(w[41], 0x1CU); CHECK_EQ(w[42], 0x5BU);
  CHECK_EQ(w[43], 0x75U); CHECK_EQ(w[45], 0x3FU); CHECK_EQ(w[46], 0x5CU);
  dc d(oled);
  d.set_color(color::white);
  d.plot({ 0, 0 });
  d.set_color(color::argb(0x80U, 0x80U, 0x80U));
  d.plot({ 1, 0 });
  CHECK_EQ(oled.framebuffer()[0], 0xF8U);
  CHECK_EQ(d.pixel_get({ 0, 0 }), color::white);
  CHECK_EQ(d.pixel_get({ 1, 0 }), color::L4_to_color(8U));
  // native lines: a run along the columns is a byte fill (two pixels) with single nibbles at the ends (reversed end points)
  d.present_lock();
  d.set_color(color::white);
  d.line({ 8, 2 }, { 3, 2 });
  CHECK_EQ(oled.framebuffer()[256], 0x00U); CHECK_EQ(oled.framebuffer()[257], 0x0FU); CHECK_EQ(oled.framebuffer()[258], 0xFFU);
  CHECK_EQ(oled.framebuffer()[259], 0xFFU); CHECK_EQ(oled.framebuffer()[260], 0xF0U); CHECK_EQ(oled.framebuffer()[261], 0x00U);
  d.set_color(color::argb(0x80U, 0x80U, 0x80U));
  d.line({ 5, 2 }, { 6, 2 });                     // two nibbles in two bytes, gray level 8
  CHECK_EQ(oled.framebuffer()[258], 0xF8U); CHECK_EQ(oled.framebuffer()[259], 0x8FU);
  d.line({ 12, 3 }, { 15, 3 });                   // exactly two bytes
  CHECK_EQ(oled.framebuffer()[384U + 5U], 0x00U); CHECK_EQ(oled.framebuffer()[384U + 6U], 0x88U);
  CHECK_EQ(oled.framebuffer()[384U + 7U], 0x88U); CHECK_EQ(oled.framebuffer()[384U + 8U], 0x00U);
  d.set_color(color::white);
  d.line({ -4, 7 }, { 1, 7 });                    // clipped left and right
  d.line({ 254, 7 }, { 400, 7 });
  CHECK_EQ(oled.framebuffer()[896], 0xFFU); CHECK_EQ(oled.framebuffer()[897], 0x00U);
  CHECK_EQ(oled.framebuffer()[1023], 0xFFU); CHECK_EQ(oled.framebuffer()[1024], 0x00U);
  // a run along the rows is one nibble per row
  d.line({ 9, 6 }, { 9, 4 });
  CHECK_EQ(oled.framebuffer()[3U * 128U + 4U], 0x00U); CHECK_EQ(oled.framebuffer()[4U * 128U + 4U], 0x0FU);
  CHECK_EQ(oled.framebuffer()[5U * 128U + 4U], 0x0FU); CHECK_EQ(oled.framebuffer()[6U * 128U + 4U], 0x0FU);
  // the box uses the native horizontal line, right and bottom are outside
  d.box({ 20, 10, 23, 12 });
  CHECK_EQ(oled.framebuffer()[10U * 128U + 10U], 0xFFU); CHECK_EQ(oled.framebuffer()[10U * 128U + 11U], 0xF0U);
  CHECK_EQ(oled.framebuffer()[11U * 128U + 10U], 0xFFU); CHECK_EQ(oled.framebuffer()[12U * 128U + 10U], 0x00U);
  d.present_lock(false);
  head::SSD1322<64, 256, drv::orientation_90> rot(nullptr);
  check_rotated_lines(rot);
  io_stub::clear();
  oled.display_contrast(0x80U);
  oled.display_brightness(0xFFU);
  CHECK_EQ(io_stub::written()[0], 0xC1U);
  CHECK_EQ(io_stub::written()[2], 0xC7U);
  CHECK_EQ(io_stub::written()[3], 0x0FU);
}


TEST_CASE(heads_SSD1327)
{
  // init: all bytes are commands, the RAM is cleared before the display is switched on
  head::SSD1327<> oled(nullptr);
  io_stub::clear();
  oled.init();
  static const std::uint8_t init[] = { 0xFDU, 0x12U, 0xAEU, 0xA8U, 0x7FU, 0xA1U, 0x00U, 0xA2U, 0x00U, 0xA0U, 0x42U, 0xABU, 0x01U, 0x81U, 0x7FU,
                                       0xB1U, 0x51U, 0xB3U, 0x00U, 0xB5U, 0x03U, 0xB9U, 0xBCU, 0x08U, 0xBEU, 0x07U, 0xB6U, 0x04U, 0xD5U, 0x62U, 0xA4U,
                                       0x15U, 0x00U, 0x3FU, 0x75U, 0x00U, 0x7FU };
  const std::uint8_t* w = io_stub::written();
  REQUIRE(io_stub::written_size() == sizeof(init) + 8192U + 1U);
  CHECK_EQ(find_bytes(w, sizeof(init), init, sizeof(init)), 0L);
  CHECK_EQ(w[sizeof(init) + 8192U], 0xAFU);
  CHECK_EQ(io_stub::write_calls(), 4U);
  // gray levels, high nibble = left pixel
  dc d(oled);
  d.present_lock();
  d.plot({ 0, 0 }, color::white);
  d.plot({ 1, 0 }, color::argb(0x80U, 0x80U, 0x80U));
  CHECK_EQ(oled.framebuffer()[0], 0xF8U);
  CHECK_EQ(d.pixel_get({ 0, 0 }), color::white);
  d.present_lock(false);
  io_stub::clear();
  oled.display_contrast(0x20U);
  oled.display_inverse(true);
  w = io_stub::written();
  CHECK_EQ(w[0], 0x81U); CHECK_EQ(w[1], 0x20U); CHECK_EQ(w[2], 0xA7U);
  // 96 x 96 panel on I2C: column offset 8, display offset 60h, control bytes in front of the command and data blocks
  head::SSD1327<96, 96, drv::orientation_0, head::SSD1327_I2C, 8U, 0x60U> grove(nullptr);
  io_stub::clear();
  grove.init();
  w = io_stub::written();
  static const std::uint8_t grove_init[10] = { 0x00U, 0xFDU, 0x12U, 0xAEU, 0xA8U, 0x5FU, 0xA1U, 0x00U, 0xA2U, 0x60U };
  static const std::uint8_t grove_win[8]   = { 0x00U, 0x15U, 0x08U, 0x37U, 0x75U, 0x00U, 0x5FU, 0x40U };
  CHECK_EQ(find_bytes(w, 80U, grove_init, 10U), 0L);
  CHECK_EQ(find_bytes(w, 80U, grove_win, 8U), 32L);
  REQUIRE(io_stub::written_size() == 32U + 7U + 1U + 4608U + 2U);
  // one changed row: window, control byte and 48 data bytes; the byte in front of the row is as before
  dc dg(grove);
  dg.set_color(color::white);
  dg.present_lock();
  dg.plot({ 95, 4 });
  dg.present_lock(false);
  io_stub::clear();
  dg.plot({ 0, 5 });
  static const std::uint8_t grove_row[9] = { 0x00U, 0x15U, 0x08U, 0x37U, 0x75U, 0x05U, 0x05U, 0x40U, 0xF0U };
  REQUIRE(io_stub::written_size() == 7U + 49U);
  CHECK_EQ(find_bytes(io_stub::written(), 9U, grove_row, 9U), 0L);
  CHECK_EQ(grove.framebuffer()[4U * 48U + 47U], 0x0FU);
}


TEST_CASE(heads_AMOLED)
{
  // CO5300 1.75" 466 x 466 round: command packets 02h 00h cmd 00h, sleep out first, RGB565, the RAM is cleared before the
  // display is switched on
  static std::uint16_t buffer[466U * 466U];
  static head::AMOLED<head::AMOLED_CO5300, 466, 466, drv::orientation_0, 6U, 0U> oled(nullptr, buffer);
  io_stub::clear();
  oled.init();
  static const std::uint8_t init[] = { 0x02U, 0x00U, 0x11U, 0x00U,  0x02U, 0x00U, 0xFEU, 0x00U, 0x00U,  0x02U, 0x00U, 0xC4U, 0x00U, 0x80U,
                                       0x02U, 0x00U, 0x53U, 0x00U, 0x20U,  0x02U, 0x00U, 0x35U, 0x00U, 0x00U,  0x02U, 0x00U, 0x63U, 0x00U, 0xFFU,  0x02U, 0x00U, 0x58U, 0x00U, 0x00U,
                                       0x02U, 0x00U, 0x36U, 0x00U, 0x00U,  0x02U, 0x00U, 0x3AU, 0x00U, 0x55U,
                                       0x02U, 0x00U, 0x2AU, 0x00U, 0x00U, 0x06U, 0x01U, 0xD7U,  0x02U, 0x00U, 0x2BU, 0x00U, 0x00U, 0x00U, 0x01U, 0xD1U,
                                       0x32U, 0x00U, 0x2CU, 0x00U };
  const std::uint8_t* w = io_stub::written();
  CHECK_EQ(find_bytes(w, sizeof(init), init, sizeof(init)), 0L);
  CHECK_EQ(w[60U + 516U], 0x32U); CHECK_EQ(w[60U + 516U + 2U], 0x3CU);
  CHECK_EQ(io_stub::delay_total(), 120U);
  CHECK_EQ(io_stub::write_calls(), 11U + 849U + 2U);
  // one changed line: two lines are sent, the pixel has the high byte first
  dc d(oled);
  io_stub::clear();
  d.plot({ 0, 7 }, color::red);
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 8U + 8U + 4U * 4U + 2U * 466U * 2U);
  CHECK_EQ(w[13], 0x06U); CHECK_EQ(w[15], 0x07U);
  CHECK_EQ(w[16U + 4U + 512U], 0x32U);
  CHECK_EQ(w[16U + 4U + 512U + 4U + (466U - 256U) * 2U], 0xF8U);
  CHECK_EQ(d.pixel_get({ 0, 7 }), color::RGB565_to_color(0xF800U));
  // nothing changed: nothing is sent
  io_stub::clear();
  d.present_lock();
  d.present_lock(false);
  CHECK_EQ(io_stub::written_size(), 0U);
  oled.display_brightness(0x40U);
  oled.display_enable(false);
  static const std::uint8_t control[] = { 0x02U, 0x00U, 0x51U, 0x00U, 0x40U, 0x02U, 0x00U, 0x28U, 0x00U };
  REQUIRE(io_stub::written_size() == sizeof(control));
  CHECK_EQ(find_bytes(io_stub::written(), sizeof(control), control, sizeof(control)), 0L);
  // without a buffer nothing is drawn, the controller is set up all the same
  static head::AMOLED<head::AMOLED_SH8601, 368, 448> no_buffer(nullptr);
  io_stub::clear();
  no_buffer.init();
  dc dn(no_buffer);
  dn.plot({ 1, 1 }, color::red);
  CHECK_EQ(dn.pixel_get({ 1, 1 }), color::none);
  CHECK_EQ(io_stub::write_calls(), 5U + 2U + 2U);
  static const std::uint8_t sh_init[] = { 0x02U, 0x00U, 0x11U, 0x00U,  0x02U, 0x00U, 0x13U, 0x00U,  0x02U, 0x00U, 0x35U, 0x00U, 0x00U,
                                          0x02U, 0x00U, 0x53U, 0x00U, 0x20U,  0x02U, 0x00U, 0x58U, 0x00U, 0x00U };
  CHECK_EQ(find_bytes(io_stub::written(), io_stub::written_size(), sh_init, sizeof(sh_init)), 0L);
  // the buffer is taken away after the drawing: nothing is sent
  d.present_lock();
  d.plot({ 1, 1 }, color::red);
  oled.set_buffer(nullptr);
  io_stub::clear();
  d.present_lock(false);
  CHECK_EQ(io_stub::write_calls(), 0U);
  // the other init tables: memory writes of the SPI enabled (C4h 80h), page 0 at the end
  static const std::uint8_t wram[10] = { 0x02U, 0x00U, 0xFEU, 0x00U, 0x00U, 0x02U, 0x00U, 0xC4U, 0x00U, 0x80U };
  static head::AMOLED<head::AMOLED_RM67162, 536, 240, drv::orientation_90> rm(nullptr);
  io_stub::clear();
  rm.init();
  CHECK(find_bytes(io_stub::written(), 90U, wram, 10U) >= 0L);
  // the panel supplies on the vendor pages (values of LilyGO)
  static const std::uint8_t rm_supply[] = { 0x02U, 0x00U, 0xFEU, 0x00U, 0x05U,  0x02U, 0x00U, 0x05U, 0x00U, 0x05U,
                                            0x02U, 0x00U, 0xFEU, 0x00U, 0x01U,  0x02U, 0x00U, 0x73U, 0x00U, 0x25U };
  CHECK_EQ(find_bytes(io_stub::written(), 90U, rm_supply, sizeof(rm_supply)), 9L);
  static head::AMOLED<head::AMOLED_RM690B0, 450, 600, drv::orientation_0, 16U> rm6(nullptr);
  io_stub::clear();
  rm6.init();
  static const std::uint8_t page20[] = { 0x02U, 0x00U, 0xFEU, 0x00U, 0x20U,  0x02U, 0x00U, 0x26U, 0x00U, 0x0AU,  0x02U, 0x00U, 0x24U, 0x00U, 0x80U,
                                         0x02U, 0x00U, 0x5AU, 0x00U, 0x51U,  0x02U, 0x00U, 0x5BU, 0x00U, 0x2EU,  0x02U, 0x00U, 0xFEU, 0x00U, 0x00U,
                                         0x02U, 0x00U, 0xC2U, 0x00U, 0x00U };
  CHECK_EQ(find_bytes(io_stub::written(), 90U, page20, sizeof(page20)), 0L);
  CHECK_EQ(io_stub::delay_total(), 130U);
}


TEST_CASE(heads_SSD1351)
{
  io_stub::clear();
  head::SSD1351<128, 128> oled(nullptr);
  oled.init();
  const std::uint8_t* w = io_stub::written();
  CHECK_EQ(w[0], 0xFDU); CHECK_EQ(w[1], 0x12U); CHECK_EQ(w[2], 0xFDU); CHECK_EQ(w[3], 0xB1U); CHECK_EQ(w[4], 0xAEU);
  CHECK_EQ(w[9], 0xA0U); CHECK_EQ(w[10], 0x64U);     // 65k, COM split, color swap
  dc d(oled);
  d.set_color(color::red);
  io_stub::clear();
  d.plot({ 3, 4 });
  w = io_stub::written();
  REQUIRE(io_stub::written_size() == 9U);
  CHECK_EQ(w[0], 0x15U); CHECK_EQ(w[1], 0x03U); CHECK_EQ(w[2], 0x7FU);
  CHECK_EQ(w[3], 0x75U); CHECK_EQ(w[4], 0x04U); CHECK_EQ(w[5], 0x7FU);
  CHECK_EQ(w[6], 0x5CU); CHECK_EQ(w[7], 0xF8U); CHECK_EQ(w[8], 0x00U);
  io_stub::clear();
  d.plot({ 4, 4 });
  CHECK_EQ(io_stub::written_size(), 2U);
  CHECK_EQ(d.pixel_get({ 3, 4 }), color::none);
  // the common modules: orientation_0m gives the reference remap value 74h
  head::SSD1351<128, 128, drv::orientation_0m> mod(nullptr);
  io_stub::clear();
  mod.init();
  CHECK_EQ(io_stub::written()[10], 0x74U);
}


///////////////////////////////////////////////////////////////////////////////
// The pixel density: the last template parameter of every graphic head which is a screen of its own.
// Every head is taken once without it (the declarations of today, 127 pixels per inch) and once with it.

#include "head/RGB565.h"

namespace {

// the constants of the head type and what the head tells at run time
template<typename Head>
void check_facts(const Head& h, std::uint16_t width, std::uint16_t height, std::uint16_t density)
{
  const std::uint16_t w = Head::width, ht = Head::height, d = Head::density;    // by value
  CHECK_EQ(w, width);
  CHECK_EQ(ht, height);
  CHECK_EQ(d, density);
  CHECK_EQ(h.screen_width(), width);
  CHECK_EQ(h.screen_height(), height);
  CHECK_EQ(h.screen_density(), density);
}

static_assert((head::MIPI_DCS<head::MIPI_DCS_ST7789, 240U, 240U>::density == 127U), "the default density");
static_assert((head::MIPI_DCS<head::MIPI_DCS_ST7789, 240U, 240U, drv::orientation_0, false, true, false, 0U, 0U, 261U>::density == 261U), "");
static_assert((head::MIPI_DCS<head::MIPI_DCS_ST7789, 240U, 320U>::width == 240U) && (head::MIPI_DCS<head::MIPI_DCS_ST7789, 240U, 320U>::height == 320U), "");
static_assert((head::framebuffer<8U, 4U, 2U>::width == 8U) && (head::framebuffer<8U, 4U, 2U>::height == 4U), "");

} // namespace


TEST_CASE(heads_density)
{
  { head::skeleton<8, 4> h(nullptr);                                                   check_facts(h, 8U, 4U, 127U); }
  { head::skeleton<8, 4, 8, 4, drv::orientation_0, 200U> h(nullptr);                   check_facts(h, 8U, 4U, 200U); }
  { head::memory<8, 4> h;                                                              check_facts(h, 8U, 4U, 127U); }
  { head::memory<8, 4, 8, 4, 200U> h;                                                  check_facts(h, 8U, 4U, 200U); }
  { head::dummy<10, 10> h;                                                             check_facts(h, 10U, 10U, 127U); }
  { head::dummy<10, 10, 10, 10, 200U> h;                                               check_facts(h, 10U, 10U, 200U); }
  { head::RGB565<16, 8> h;                                                             check_facts(h, 16U, 8U, 127U); }
  { head::RGB565<16, 8, drv::orientation_0, 200U> h;                                   check_facts(h, 16U, 8U, 200U); }
  { head::MAX7219<8, 8> h(nullptr);                                                    check_facts(h, 8U, 8U, 127U); }
  { head::MAX7219<8, 8, drv::orientation_0, 200U> h(nullptr);                          check_facts(h, 8U, 8U, 200U); }
  { head::STPxxP05<8, 1> h(nullptr);                                                   check_facts(h, 8U, 1U, 127U); }
  { head::STPxxP05<8, 1, 1U, 200U> h(nullptr);                                         check_facts(h, 8U, 1U, 200U); }
  { head::digole<128, 64> h(nullptr, 115200U);                                         check_facts(h, 128U, 64U, 127U); }
  { head::digole<128, 64, 128, 64, drv::orientation_0, head::DIGOLE_UART, 200U> h(nullptr, 115200U);
                                                                                       check_facts(h, 128U, 64U, 200U); }
  { head::ILI9325<240, 320> h(nullptr, nullptr, nullptr, false);                       check_facts(h, 240U, 320U, 127U); }
  { head::ILI9325<240, 320, drv::orientation_0, 0U, false, false, 200U> h(nullptr, nullptr, nullptr, false);
                                                                                       check_facts(h, 240U, 320U, 200U); }
  { head::SSD1306<128, 64> h(nullptr);                                                 check_facts(h, 128U, 64U, 127U); }
  { head::SSD1306<128, 64, drv::orientation_0, head::SSD1306_I2C, true, true, head::SSD1306_CTRL_SSD1306, 0U, 200U> h(nullptr);
                                                                                       check_facts(h, 128U, 64U, 200U); }
  { head::SSD1331<96, 64> h(nullptr);                                                  check_facts(h, 96U, 64U, 127U); }
  { head::SSD1331<96, 64, drv::orientation_0, head::SSD1331_SPI, false, true, 0U, 200U> h(nullptr);
                                                                                       check_facts(h, 96U, 64U, 200U); }
  { head::MIPI_DCS<head::MIPI_DCS_ILI9341, 19, 27> h(nullptr);                         check_facts(h, 19U, 27U, 127U); }
  { head::MIPI_DCS<head::MIPI_DCS_ST7789, 240U, 240U, drv::orientation_0, false, true, false, 0U, 0U, 261U> h(nullptr);
                                                                                       check_facts(h, 240U, 240U, 261U); }
  { head::PCD8544<84, 48> h(nullptr);                                                  check_facts(h, 84U, 48U, 127U); }
  { head::PCD8544<84, 48, drv::orientation_0, 0x38U, 0x04U, 200U> h(nullptr);          check_facts(h, 84U, 48U, 200U); }
  { head::ST7565<head::ST7565_ST7565, 128, 64> h(nullptr);                             check_facts(h, 128U, 64U, 127U); }
  { head::ST7565<head::ST7565_ST7565, 128, 64, drv::orientation_0, 0U, 0x20U, 0x06U, false, 200U> h(nullptr);
                                                                                       check_facts(h, 128U, 64U, 200U); }
  { head::ST7920<128, 64> h(nullptr);                                                  check_facts(h, 128U, 64U, 127U); }
  { head::ST7920<128, 64, drv::orientation_0, 200U> h(nullptr);                        check_facts(h, 128U, 64U, 200U); }
  { head::SSD1680<122, 250> h(nullptr);                                                check_facts(h, 122U, 250U, 127U); }
  { head::SSD1680<122, 250, drv::orientation_0, false, true, 3000U, 200U> h(nullptr);  check_facts(h, 122U, 250U, 200U); }
  { head::SSD1680<800, 480, drv::orientation_0, false, false, 3000U, 218U, head::SSD1680_SSD1677> h(nullptr);
                                                                                       check_facts(h, 800U, 480U, 218U); }
  { head::UC8151<head::UC8151_UC8151, 296, 128, drv::orientation_90> h(nullptr);       check_facts(h, 296U, 128U, 127U); }
  { head::UC8151<head::UC8151_UC8151, 296, 128, drv::orientation_90, false, 5000U, 112U> h(nullptr);
                                                                                       check_facts(h, 296U, 128U, 112U); }
  { head::SSD1327<> h(nullptr);                                                        check_facts(h, 128U, 128U, 127U); }
  { head::SSD1327<128, 128, drv::orientation_0, head::SSD1327_I2C, 0U, 0U, 0x7FU, 121U> h(nullptr);
                                                                                       check_facts(h, 128U, 128U, 121U); }
  { head::AMOLED<head::AMOLED_RM67162, 240, 536> h(nullptr);                           check_facts(h, 240U, 536U, 127U); }
  { head::AMOLED<head::AMOLED_RM67162, 240, 536, drv::orientation_0, 0U, 0U, 307U> h(nullptr);
                                                                                       check_facts(h, 240U, 536U, 307U); }
  { head::JD79667<> h(nullptr);                                                        check_facts(h, 200U, 384U, 127U); }
  { head::JD79667<200, 384, drv::orientation_0, 25000U, 200U> h(nullptr);              check_facts(h, 200U, 384U, 200U); }
  { head::IT8951<32, 16> h(nullptr);                                                   check_facts(h, 32U, 16U, 127U); }
  { head::IT8951<32, 16, drv::orientation_0, 2U, 0U, 0U, 200U> h(nullptr);             check_facts(h, 32U, 16U, 200U); }
  { head::SSD1322<256, 64> h(nullptr);                                                 check_facts(h, 256U, 64U, 127U); }
  { head::SSD1322<256, 64, drv::orientation_0, 0x1CU, 0x9FU, 200U> h(nullptr);         check_facts(h, 256U, 64U, 200U); }
  { head::SSD1351<128, 128> h(nullptr);                                                check_facts(h, 128U, 128U, 127U); }
  { head::SSD1351<128, 128, drv::orientation_0, true, 200U> h(nullptr);                check_facts(h, 128U, 128U, 200U); }

  // a turned display: width and height are those of the screen as it is used
  { head::MIPI_DCS<head::MIPI_DCS_ST7789, 320U, 172U, drv::orientation_90, false, true, false, 0U, 34U, 247U> h(nullptr);
                                                                                       check_facts(h, 320U, 172U, 247U); }

  // the text heads have no density of their own: the default
  { head::seven_segment<4> h(nullptr);                                                 CHECK_EQ(h.screen_density(), 127U); }
  { head::HD44780<16, 2> h(nullptr);                                                   CHECK_EQ(h.screen_density(), 127U); }
  { head::BA6x<head::BA63> h(nullptr);                                                 CHECK_EQ(h.screen_density(), 127U); }
}
