///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2014-2026, PALANDesign Hannover, Germany
//
// \license The MIT License (MIT), see vic_test.h
//
// \brief Test of the EPD_1IN69E head
// The head is included with its own io layer: a model of the two controllers (chip selects, command and
// data bytes, RST_N and MS, BUSY_N, the OTP bytes of the primary one). Checked are the sequence of init(),
// refresh and shutdown(), the split of the columns between the controllers, the eight orientations against
// the memory head, the colors, the dither pattern and that a panel whose voltages can't be read or which
// stays busy is not refreshed.
//
///////////////////////////////////////////////////////////////////////////////

#include <cstdio>
#include <string>
#include <vector>

#include "vic_test.h"
#include "dc.h"
#include "head/memory.h"


// the io layer of the head under test
namespace vic {
namespace epd_test_io {

typedef const void* handle_type;

void init(handle_type device_handle);
void delay(std::uint32_t time_to_delay);
bool write(handle_type device_handle, std::uint32_t option, const std::uint8_t* data_out, std::size_t data_out_length,
           std::uint8_t* data_in, std::size_t data_in_length, std::uint32_t timeout = 0U);
bool read(handle_type device_handle, std::uint32_t option, std::uint8_t* data_in, std::size_t& data_in_length,
          std::uint32_t timeout = 0U);

} // namespace epd_test_io
} // namespace vic

#define io epd_test_io
#include "head/EPD_1IN69E.h"
#undef io


namespace {

typedef vic::head::EPD_1IN69E<> epd_type;

const std::uint8_t PRIMARY = 1U;       // the chip of a command: 1 primary, 2 secondary, 3 both

// one command with its data
struct command {
  std::uint8_t              chip;       // 1 primary, 2 secondary, 3 both
  std::uint8_t              code;
  bool                      ms;         // level of the MS pin
  std::vector<std::uint8_t> data;
};

struct model {
  std::vector<command> commands;
  std::size_t   inits;
  std::size_t   resets;           // rising edges of RST_N
  bool          rst_n;
  bool          ms;
  std::uint32_t time;             // ms, the sum of the delays
  std::uint32_t busy_end;         // busy until this time
  std::uint32_t refresh_ms;       // time of a refresh
  std::uint32_t power_on_ms;      // time of a power on
  bool          line_high;        // the data line always reads FFh
  std::size_t   fail_write;       // the n-th data write fails, 0 = none
  std::size_t   reads;            // data bytes read since the last command
  std::size_t   refused;          // transfers while a controller was busy, or with a wrong option

  void clear()
  {
    commands.clear();
    inits = resets = reads = refused = fail_write = 0U;
    rst_n = true;
    ms = line_high = false;
    time = busy_end = 0U;
    refresh_ms = 18000U;
    power_on_ms = 120U;
  }

  bool busy() const { return time < busy_end; }
} mdl;


// the OTP bytes of the model: F0h: a dummy byte, 207 others, VCOM; 94h: a dummy byte, five voltages
std::uint8_t answer(std::uint8_t code, std::size_t pos)
{
  static const std::uint8_t power[6] = { 0xEEU, 0x11U, 0x12U, 0x13U, 0x14U, 0x15U };
  switch (code) {
    case 0x40U : return (pos == 0U) ? 23U : 128U;                         // 23.5 degree
    case 0xF0U : return (pos == 208U) ? 0x2AU : static_cast<std::uint8_t>(pos | 0x80U);
    case 0x94U : return (pos < 6U) ? power[pos] : 0x99U;
    default    : return 0x77U;
  }
}


// the commands without the frame data as text: "chip/ms code:data"
std::string text(std::size_t first = 0U)
{
  std::string s;
  char buf[16];
  for (std::size_t i = first; i < mdl.commands.size(); ++i) {
    const command& c = mdl.commands[i];
    std::snprintf(buf, sizeof(buf), "%s%u%s %02X", s.empty() ? "" : " | ", static_cast<unsigned>(c.chip), c.ms ? "m" : "", static_cast<unsigned>(c.code));
    s += buf;
    if (c.data.size() > 8U) {
      std::snprintf(buf, sizeof(buf), ":#%u", static_cast<unsigned>(c.data.size()));
      s += buf;
      continue;
    }
    for (std::size_t k = 0U; k < c.data.size(); ++k) {
      std::snprintf(buf, sizeof(buf), "%s%02X", (k == 0U) ? ":" : " ", static_cast<unsigned>(c.data[k]));
      s += buf;
    }
  }
  return s;
}


#define CHECK_TEXT(is, want)                                                                     \
  do {                                                                                           \
    const std::string is_ = (is);                                                                \
    const std::string want_ = (want);                                                            \
    CHECK(is_ == want_);                                                                         \
    if (is_ != want_) { std::printf("  is   %s\n  want %s\n", is_.c_str(), want_.c_str()); }   \
  } while (0)


// the pixel codes of the panel as a refresh shows them, from the data of the last two 10h commands
std::vector<std::uint8_t> shown()
{
  std::vector<std::uint8_t> panel(400U * 400U, 0xFFU);
  for (std::size_t i = 0U; i < mdl.commands.size(); ++i) {
    const command& c = mdl.commands[i];
    if ((c.code != 0x10U) || (c.data.size() != 40000U)) {
      continue;
    }
    const std::size_t odd = (c.chip == PRIMARY) ? 1U : 0U;
    for (std::size_t k = 0U; k < 40000U; ++k) {
      const std::size_t at = (k / 100U) * 400U + (k % 100U) * 4U + odd;
      panel[at]      = static_cast<std::uint8_t>(c.data[k] >> 4U);
      panel[at + 2U] = static_cast<std::uint8_t>(c.data[k] & 0x0FU);
    }
  }
  return panel;
}


// one head for all tests with orientation 0: 80 KB
epd_type& head()
{
  static epd_type h(nullptr);
  return h;
}


// panel place of a logical vertex
template<vic::drv::orientation_type O>
std::size_t place(std::int16_t x, std::int16_t y)
{
  std::int16_t px = x, py = y;
  switch (O) {
    case vic::drv::orientation_0    : break;
    case vic::drv::orientation_0m   : py = static_cast<std::int16_t>(399 - y); break;
    case vic::drv::orientation_180  : px = static_cast<std::int16_t>(399 - x); py = static_cast<std::int16_t>(399 - y); break;
    case vic::drv::orientation_180m : px = static_cast<std::int16_t>(399 - x); break;
    case vic::drv::orientation_90   : px = static_cast<std::int16_t>(399 - y); py = x; break;
    case vic::drv::orientation_90m  : px = static_cast<std::int16_t>(399 - y); py = static_cast<std::int16_t>(399 - x); break;
    case vic::drv::orientation_270  : px = y; py = static_cast<std::int16_t>(399 - x); break;
    default                         : px = y; py = x; break;
  }
  return static_cast<std::size_t>(py) * 400U + static_cast<std::size_t>(px);
}


void picture(vic::dc& dc)
{
  static const vic::color::value_type colors[6] = {
    vic::color::argb(0U, 0U, 0U),     vic::color::argb(255U, 0U, 0U), vic::color::argb(0U, 0U, 255U),
    vic::color::argb(255U, 255U, 0U), vic::color::argb(0U, 255U, 0U), vic::color::argb(255U, 255U, 255U)
  };
  dc.present_lock();
  dc.cls(colors[3]);
  for (std::int16_t i = 0; i < 40; ++i) {
    // boxes of every width and phase, partly outside
    dc.set_color(colors[static_cast<std::size_t>(i) % 6U]);
    dc.box({ static_cast<std::int16_t>(i * 11 - 5), static_cast<std::int16_t>(i * 9 - 7),
             static_cast<std::int16_t>(i * 11 - 5 + i), static_cast<std::int16_t>(i * 9 + 13) });
    dc.line({ i, static_cast<std::int16_t>(300 + i) }, { static_cast<std::int16_t>(2 * i + 3), static_cast<std::int16_t>(300 + i) });
    dc.line({ static_cast<std::int16_t>(200 + i), i }, { static_cast<std::int16_t>(200 + i), static_cast<std::int16_t>(50 + 3 * i) });
    dc.pixel_set({ static_cast<std::int16_t>(i * 7), static_cast<std::int16_t>(399 - i) });
  }
  dc.set_color(colors[0]);
  dc.box({ -20, 390, 500, 500 });
  dc.present_lock(false);
}


std::uint8_t code_of(vic::color::value_type c)
{
  if (c == vic::color::argb(0U, 0U, 0U))     { return 0U; }
  if (c == vic::color::argb(255U, 255U, 0U)) { return 2U; }
  if (c == vic::color::argb(255U, 0U, 0U))   { return 3U; }
  if (c == vic::color::argb(0U, 0U, 255U))   { return 5U; }
  if (c == vic::color::argb(0U, 255U, 0U))   { return 6U; }
  return 1U;
}


// what the panel shows for a pixel code which is not part of a picture: black and white are swapped
std::uint8_t swapped(std::uint8_t code)
{
  return (code < 2U) ? static_cast<std::uint8_t>(code ^ 1U) : code;
}


template<vic::drv::orientation_type O>
void check_orientation()
{
  static vic::head::EPD_1IN69E<O> epd(nullptr);
  static vic::head::memory<400U, 400U> mem;
  mdl.clear();
  mem.init();
  epd.init();
  REQUIRE(epd.ready());
  vic::dc epd_dc(epd), mem_dc(mem);
  picture(mem_dc);
  mdl.commands.clear();
  picture(epd_dc);
  const std::vector<std::uint8_t> panel = shown();
  std::size_t wrong = 0U, back = 0U;
  for (std::int16_t y = 0; y < 400; ++y) {
    for (std::int16_t x = 0; x < 400; ++x) {
      const vic::color::value_type want = mem.pixel({ x, y }) | 0xFF000000UL;
      if (panel[place<O>(x, y)] != swapped(code_of(want))) {
        ++wrong;
      }
      if (epd_dc.pixel_get({ x, y }) != want) {
        ++back;
      }
    }
  }
  CHECK_EQ(wrong, 0U);
  CHECK_EQ(back, 0U);
}

} // namespace


namespace vic {
namespace epd_test_io {

void init(handle_type)
{
  ++mdl.inits;
  mdl.rst_n = true;
  mdl.ms    = false;
}


void delay(std::uint32_t time_to_delay)
{
  mdl.time += time_to_delay;
}


bool write(handle_type, std::uint32_t option, const std::uint8_t* data_out, std::size_t data_out_length,
           std::uint8_t*, std::size_t, std::uint32_t)
{
  if (option == 2U) {
    const bool rst_n = (data_out[0] & 1U) != 0U;
    mdl.ms = (data_out[0] & 2U) != 0U;
    if (rst_n && !mdl.rst_n) {
      ++mdl.resets;
      mdl.busy_end = mdl.time + 5U;
    }
    mdl.rst_n = rst_n;
    return data_out_length == 1U;
  }
  const std::uint8_t chip = static_cast<std::uint8_t>((option >> 4U) & 3U);
  if ((chip == 0U) || ((option & 0x0EU) != 0U) || mdl.busy()) {
    // no chip selected, an unknown option or a controller which still works
    ++mdl.refused;
    return false;
  }
  if ((option & 1U) == 0U) {
    command c;
    c.chip = chip;
    c.code = data_out[0];
    c.ms   = mdl.ms;
    mdl.commands.push_back(c);
    mdl.reads = 0U;
    if (c.code == 0x40U) {
      mdl.busy_end = mdl.time + 120U;
    }
    if (c.code == 0x04U) {
      mdl.busy_end = mdl.time + mdl.power_on_ms;
    }
    return data_out_length == 1U;
  }
  if (mdl.commands.empty() || (mdl.commands.back().chip != chip)) {
    return false;
  }
  if ((mdl.fail_write != 0U) && (--mdl.fail_write == 0U)) {
    return false;
  }
  command& c = mdl.commands.back();
  c.data.insert(c.data.end(), data_out, data_out + data_out_length);
  if (c.code == 0x02U) {
    mdl.busy_end = mdl.time + 50U;
  }
  if (c.code == 0x12U) {
    mdl.busy_end = mdl.time + mdl.refresh_ms;
  }
  return true;
}


bool read(handle_type, std::uint32_t option, std::uint8_t* data_in, std::size_t& data_in_length, std::uint32_t)
{
  if (data_in_length != 1U) {
    return false;
  }
  if (option == 2U) {
    data_in[0] = mdl.busy() ? 1U : 0U;
    return true;
  }
  if ((option != 0x11U) || mdl.commands.empty()) {
    return false;
  }
  data_in[0] = mdl.line_high ? 0xFFU : answer(mdl.commands.back().code, mdl.reads);
  ++mdl.reads;
  return true;
}

} // namespace epd_test_io
} // namespace vic


TEST_CASE(epd_1in69e_init)
{
  mdl.clear();
  head().init();
  CHECK(head().ready());
  CHECK_EQ(mdl.inits, 1U);
  CHECK_EQ(mdl.resets, 3U);
  CHECK_EQ(mdl.refused, 0U);
  CHECK(!mdl.ms);
  CHECK_EQ(static_cast<unsigned>(head().otp_vcom()), 0x2AU);
  CHECK_EQ(static_cast<unsigned>(head().otp_power()[0]), 0x11U);
  CHECK_EQ(static_cast<unsigned>(head().otp_power()[4]), 0x15U);
  // the sequence of EPD_1IN69E_Init(): the temperature with MS low, the forced temperature with MS high
  CHECK_TEXT(text(), "3 00:0F 69 | 1 40 | "
                     "3m 00:0F 69 | 3m 01:00 | 3m E0:03 | 3m E5:17 | 3m 04 | 3m 02:00 | "
                     "3 F0 | 3 F5:A5 | 3 94 | 3 F5:00 | "
                     "3 66:49 55 13 5D 05 10 | 3 13:00 00 | 3 E0:01 | 3 00:13 E9 | 1 01:0F 11 12 13 14 15 | 2 01:00 00 | "
                     "3 06:D7 DE 12 | 3 61:00 C8 01 90 | 3 82:2A | 3 E3:01 | 3 E9:01");
}


TEST_CASE(epd_1in69e_refresh)
{
  mdl.clear();
  head().init();
  REQUIRE(head().ready());
  vic::dc dc(head());
  mdl.commands.clear();
  dc.present_lock();
  dc.cls(vic::color::argb(255U, 0U, 0U));
  CHECK(mdl.commands.empty());
  dc.present_lock(false);
  const char* const sequence = "1 00:13 E9 | 1 10:#40000 | 2 00:17 E9 | 2 10:#40000 | 3 04 | 3 12:00 | 3 02:00";
  CHECK_TEXT(text(), sequence);
  CHECK_EQ(static_cast<unsigned>(head().framebuffer(0U)[0]), 0x33U);

  // nothing changed: no refresh
  mdl.commands.clear();
  dc.present();
  CHECK(mdl.commands.empty());

  // the columns: 0 and 2 on the secondary controller, 1 and 3 on the primary one, left pixel in the high nibble; white is drawn black
  dc.present_lock();
  dc.cls();
  const vic::color::value_type c[4] = { vic::color::argb(255U, 255U, 255U), vic::color::argb(255U, 255U, 0U),
                                        vic::color::argb(0U, 0U, 255U), vic::color::argb(0U, 255U, 0U) };
  for (std::int16_t x = 0; x < 4; ++x) {
    dc.pixel_set({ static_cast<std::int16_t>(x + 4), 1 }, c[x]);
  }
  dc.present_lock(false);
  CHECK_TEXT(text(), sequence);
  REQUIRE(mdl.commands.size() == 7U);
  CHECK_EQ(static_cast<unsigned>(mdl.commands[1].data[101]), 0x26U);
  CHECK_EQ(static_cast<unsigned>(mdl.commands[3].data[101]), 0x05U);
  CHECK_EQ(static_cast<unsigned>(mdl.commands[1].data[100]), 0x11U);
  CHECK_EQ(static_cast<unsigned>(mdl.commands[3].data[102]), 0x11U);

  CHECK_EQ(mdl.refused, 0U);

  // deep sleep: the secondary controller first, both behind a reset; then nothing is sent until init()
  mdl.commands.clear();
  mdl.resets = 0U;
  head().shutdown();
  CHECK_TEXT(text(), "2 07:A5 | 1 07:A5");
  CHECK_EQ(mdl.resets, 1U);
  CHECK(!head().ready());
  mdl.commands.clear();
  dc.pixel_set({ 0, 0 }, c[0]);
  dc.present();
  CHECK(mdl.commands.empty());
  head().init();
  CHECK(head().ready());
  CHECK_EQ(mdl.refused, 0U);
}


// a panel which does not give its voltages, or does not answer, is never refreshed
TEST_CASE(epd_1in69e_faults)
{
  vic::dc dc(head());

  // the data line stuck high
  mdl.clear();
  mdl.line_high = true;
  head().init();
  CHECK(!head().ready());
  mdl.commands.clear();
  dc.cls(vic::color::argb(0U, 0U, 0U));
  dc.present();
  CHECK(mdl.commands.empty());

  // every transfer of the setup may fail
  std::size_t n = 1U;
  for (; n < 100U; ++n) {
    mdl.clear();
    mdl.fail_write = n;
    head().init();
    if (mdl.fail_write != 0U) {
      break;
    }
    CHECK(!head().ready());
  }
  CHECK_EQ(n, 20U);                                   // 19 commands have parameters
  CHECK(head().ready());

  // busy for ever: the waits end, the supplies are switched off as far as the controllers listen
  mdl.clear();
  mdl.busy_end = 0xFFFFFFFFUL;
  head().init();
  CHECK(head().ready());                              // the reset ends BUSY
  mdl.refresh_ms = 100000U;
  const std::uint32_t begin = mdl.time;
  mdl.commands.clear();
  dc.cls(vic::color::argb(0U, 0U, 255U));
  dc.present();
  CHECK(!head().ready());
  CHECK(mdl.time - begin >= 45000U);
  CHECK(mdl.time - begin < 46000U);
  CHECK_EQ(mdl.refused, 1U);                          // the power off

  // a power on that takes too long: no refresh, but the supplies are switched off (5 s of the wait + 10 ms, then free)
  mdl.clear();
  head().init();
  mdl.power_on_ms = 5005U;
  mdl.commands.clear();
  dc.cls(vic::color::argb(255U, 0U, 0U));
  dc.present();
  CHECK(!head().ready());
  CHECK_TEXT(text(4U), "3 04 | 3 02:00");

  // a refresh of 40 s (a cold panel) is fine
  mdl.clear();
  head().init();
  mdl.refresh_ms = 40000U;
  mdl.commands.clear();
  dc.cls(vic::color::argb(0U, 0U, 255U));
  dc.present();
  CHECK(head().ready());
  CHECK_EQ(mdl.commands.size(), 7U);
}


TEST_CASE(epd_1in69e_colors)
{
  mdl.clear();
  head().init();
  vic::dc dc(head());
  dc.present_lock();
  const struct { vic::color::value_type color; std::uint8_t code; } map[] = {
    { vic::color::none, 1U },                      { vic::color::black, 0U },
    { vic::color::white, 1U },                     { vic::color::red, 3U },
    { vic::color::yellow, 2U },                    { vic::color::blue, 5U },
    { vic::color::green, 6U },                     { vic::color::argb(127U, 127U, 127U), 0U },
    { vic::color::argb(128U, 128U, 128U), 1U },    { vic::color::argb(255U, 165U, 0U), 2U },
    { vic::color::argb(200U, 30U, 30U), 3U },      { vic::color::argb(0U, 255U, 255U), 5U },
    { vic::color::argb(255U, 0U, 255U), 5U },      { vic::color::argb(20U, 20U, 180U), 5U },
    { vic::color::argb(240U, 240U, 220U), 1U },    { vic::color::argb(30U, 160U, 40U), 6U }
  };
  for (std::size_t i = 0U; i < sizeof(map) / sizeof(map[0]); ++i) {
    // the colors of a picture are taken as they are
    dc.picture_mode();
    dc.pixel_set({ 1, 0 }, map[i].color);
    CHECK_EQ(static_cast<unsigned>(head().framebuffer(0U)[0] >> 4U), static_cast<unsigned>(map[i].code));
    CHECK_EQ(static_cast<unsigned>(code_of(dc.pixel_get({ 1, 0 }))), static_cast<unsigned>(map[i].code));
    dc.set_color(map[i].color);
    if (map[i].color != vic::color::none) {
      dc.box({ 1, 0, 2, 1 });
      CHECK_EQ(static_cast<unsigned>(head().framebuffer(0U)[0] >> 4U), static_cast<unsigned>(map[i].code));
    }
    // black and white of all other output are swapped, but color::none is always paper
    const std::uint8_t code = (map[i].color == vic::color::none) ? map[i].code : swapped(map[i].code);
    dc.picture_mode(false);
    dc.pixel_set({ 1, 0 }, map[i].color);
    CHECK_EQ(static_cast<unsigned>(head().framebuffer(0U)[0] >> 4U), static_cast<unsigned>(code));
    CHECK_EQ(static_cast<unsigned>(code_of(dc.pixel_get({ 1, 0 }))), static_cast<unsigned>(swapped(code)));
  }

  // dither: a gray level becomes black and white in its ratio, the six colors stay as they are
  head().set_dither(true);
  for (unsigned gray = 0U; gray < 256U; gray += 15U) {
    const std::uint8_t g = static_cast<std::uint8_t>(gray);
    dc.set_color(vic::color::argb(g, g, g));
    dc.box({ 0, 0, 64, 64 });
    unsigned white = 0U, other = 0U;
    for (std::int16_t y = 0; y < 64; ++y) {
      for (std::int16_t x = 0; x < 64; ++x) {
        const std::uint8_t code = code_of(dc.pixel_get({ x, y }));
        white += (code == 1U) ? 1U : 0U;
        other += (code > 1U) ? 1U : 0U;
      }
    }
    CHECK_EQ(other, 0U);
    const double ratio = static_cast<double>(white) / 4096.0 - static_cast<double>(gray) / 255.0;
    CHECK((ratio > -0.02) && (ratio < 0.02));
  }
  for (std::size_t i = 1U; i < 7U; ++i) {
    dc.set_color(vic::color::argb(((i & 1U) != 0U) ? 255U : 0U, ((i & 2U) != 0U) ? 255U : 0U, (i == 4U) ? 255U : 0U));
    dc.box({ 0, 0, 16, 16 });
    const vic::color::value_type first = dc.pixel_get({ 0, 0 });
    unsigned other = 0U;
    for (std::int16_t y = 0; y < 16; ++y) {
      for (std::int16_t x = 0; x < 16; ++x) {
        other += (dc.pixel_get({ x, y }) != first) ? 1U : 0U;
      }
    }
    CHECK_EQ(other, 0U);
  }

  // a filled area has the pattern of single pixels, in every phase
  const vic::color::value_type orange = vic::color::argb(255U, 140U, 60U);
  dc.set_color(orange);
  dc.box({ 3, 5, 58, 41 });
  std::vector<vic::color::value_type> area;
  for (std::int16_t y = 5; y < 41; ++y) {
    for (std::int16_t x = 3; x < 58; ++x) {
      area.push_back(dc.pixel_get({ x, y }));
    }
  }
  std::size_t k = 0U;
  unsigned differ = 0U, yellow = 0U, red = 0U;
  for (std::int16_t y = 5; y < 41; ++y) {
    for (std::int16_t x = 3; x < 58; ++x, ++k) {
      dc.pixel_set({ x, y }, orange);
      differ += (dc.pixel_get({ x, y }) != area[k]) ? 1U : 0U;
      yellow += (code_of(area[k]) == 2U) ? 1U : 0U;
      red    += (code_of(area[k]) == 3U) ? 1U : 0U;
    }
  }
  CHECK_EQ(differ, 0U);
  CHECK(yellow > 200U);
  CHECK(red > 200U);
  head().set_dither(false);
  dc.cls();
  // the lock of this context stays: no refresh at its end
}


TEST_CASE(epd_1in69e_orientations)
{
  check_orientation<vic::drv::orientation_0>();
  check_orientation<vic::drv::orientation_0m>();
  check_orientation<vic::drv::orientation_90>();
  check_orientation<vic::drv::orientation_90m>();
  check_orientation<vic::drv::orientation_180>();
  check_orientation<vic::drv::orientation_180m>();
  check_orientation<vic::drv::orientation_270>();
  check_orientation<vic::drv::orientation_270m>();
}


// the screen as constants of the head type, the density is the last template parameter
TEST_CASE(epd_1in69e_density)
{
  static_assert((epd_type::width == 400U) && (epd_type::height == 400U), "the panel size");
  static_assert((epd_type::density == 127U), "the default density");
  static_assert((vic::head::EPD_1IN69E<vic::drv::orientation_90, 335U>::density == 335U), "");
  CHECK_EQ(head().screen_density(), 127U);
  static vic::head::EPD_1IN69E<vic::drv::orientation_90, 335U> dense(nullptr);
  CHECK_EQ(dense.screen_density(), 335U);
  CHECK_EQ(dense.screen_width(), 400U);
  CHECK_EQ(dense.screen_height(), 400U);
}
