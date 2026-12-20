///////////////////////////////////////////////////////////////////////////////
// \brief Tests for head/RGB565.h, the RGB565 scan-out frame buffer head
// The same picture goes to the memory head (the logical screen, ARGB) and to the
// RGB565 head on a panel buffer in each of the eight orientations; every logical
// pixel must sit at its panel place, the mapping of the ILI9325 head
// (orientation_0 identity, 'm' = the panel mirrored top / bottom after the
// rotation). Also checked: the panel lines handed to flush() at present(), and
// that the head draws nothing without a buffer. The panel is 48 x 80 (portrait).
///////////////////////////////////////////////////////////////////////////////

#include "vic_test.h"
#include "dc.h"
#include "head/memory.h"
#include "head/RGB565.h"

#include <vector>


namespace {

const std::int16_t PANEL_X = 48;    // panel pixels per line
const std::int16_t PANEL_Y = 80;    // panel lines

// the head with the lines of its flushes recorded
template<std::uint16_t W, std::uint16_t H, vic::drv::orientation_type O>
class recorder final : public vic::head::RGB565<W, H, O>
{
public:
  explicit recorder(std::uint16_t* buffer)
    : vic::head::RGB565<W, H, O>(buffer)
    , flushes(0U), first(0U), end(0U)
  { }

  std::size_t   flushes;
  std::uint16_t first;
  std::uint16_t end;

protected:
  virtual void flush(std::uint16_t f, std::uint16_t e)
  {
    ++flushes;
    first = f;
    end   = e;
  }
};


// expected panel place of a logical vertex (ILI9325 head, to_gram())
vic::vertex_type expected(vic::drv::orientation_type o, vic::vertex_type v)
{
  const std::int16_t mx = static_cast<std::int16_t>(PANEL_X - 1);
  const std::int16_t my = static_cast<std::int16_t>(PANEL_Y - 1);
  switch (o) {
    case vic::drv::orientation_0    : return { v.x, v.y };
    case vic::drv::orientation_0m   : return { v.x, static_cast<std::int16_t>(my - v.y) };
    case vic::drv::orientation_180  : return { static_cast<std::int16_t>(mx - v.x), static_cast<std::int16_t>(my - v.y) };
    case vic::drv::orientation_180m : return { static_cast<std::int16_t>(mx - v.x), v.y };
    case vic::drv::orientation_90   : return { static_cast<std::int16_t>(mx - v.y), v.x };
    case vic::drv::orientation_90m  : return { static_cast<std::int16_t>(mx - v.y), static_cast<std::int16_t>(my - v.x) };
    case vic::drv::orientation_270  : return { v.y, static_cast<std::int16_t>(my - v.x) };
    case vic::drv::orientation_270m :
    default                         : return { v.y, v.x };
  }
}


// solid primitives only (no read-back: the memory head keeps ARGB, the scan-out head RGB565)
void picture(vic::dc& dc, std::int16_t w, std::int16_t h)
{
  dc.present_lock();
  dc.cls(vic::color::argb(0x10U, 0x20U, 0x40U));
  for (std::int16_t i = 0; i < 6; ++i) {
    dc.set_color(vic::color::argb(static_cast<std::uint8_t>(i * 40), static_cast<std::uint8_t>(255 - i * 30), static_cast<std::uint8_t>(i * 9 + 40)));
    dc.box({ static_cast<std::int16_t>(2 + i * 5), static_cast<std::int16_t>(3 + i * 4),
             static_cast<std::int16_t>(2 + i * 5 + 13), static_cast<std::int16_t>(3 + i * 4 + 9) });
  }
  dc.set_color(vic::color::argb(0xFFU, 0xFFU, 0x00U));
  dc.line({ 1, 2 }, { static_cast<std::int16_t>(w - 2), 2 });                      // horizontal
  dc.line({ 5, 0 }, { 5, static_cast<std::int16_t>(h - 1) });                      // vertical
  dc.set_color(vic::color::argb(0xFFU, 0xFFU, 0xFFU));
  dc.pixel_set({ 0, 0 });
  dc.pixel_set({ static_cast<std::int16_t>(w - 1), static_cast<std::int16_t>(h - 1) });
  dc.pixel_set({ static_cast<std::int16_t>(w - 1), 0 });
  dc.present_lock(false);
}


// one orientation: picture on both heads, every logical pixel at its panel place, flushed lines
template<std::uint16_t W, std::uint16_t H, vic::drv::orientation_type O>
void check_orientation()
{
  std::vector<std::uint16_t> panel(static_cast<std::size_t>(PANEL_X) * PANEL_Y, 0U);
  static vic::head::memory<W, H> mem;
  static recorder<W, H, O> fb(panel.data());
  fb.set_buffer(panel.data());
  CHECK_EQ(static_cast<int>(fb.Native_X), static_cast<int>(PANEL_X));
  CHECK_EQ(static_cast<int>(fb.Native_Y), static_cast<int>(PANEL_Y));
  mem.init();
  fb.init();
  vic::dc mem_dc(mem), fb_dc(fb);
  picture(mem_dc, static_cast<std::int16_t>(W), static_cast<std::int16_t>(H));
  picture(fb_dc, static_cast<std::int16_t>(W), static_cast<std::int16_t>(H));

  std::size_t wrong = 0U, place = 0U;
  for (std::int16_t y = 0; y < static_cast<std::int16_t>(H); ++y) {
    for (std::int16_t x = 0; x < static_cast<std::int16_t>(W); ++x) {
      const vic::vertex_type v = { x, y };
      const vic::vertex_type p = expected(O, v);
      const vic::vertex_type q = fb.to_panel(v);
      if ((p.x != q.x) || (p.y != q.y)) {
        ++place;
      }
      const std::uint16_t want = vic::color::color_to_RGB565(mem.pixel(v));
      if (panel[static_cast<std::size_t>(p.y) * PANEL_X + static_cast<std::size_t>(p.x)] != want) {
        ++wrong;
      }
    }
  }
  CHECK_EQ(place, 0U);
  CHECK_EQ(wrong, 0U);

  // a small box after the picture: one flush with exactly the panel lines it covers
  fb.flushes = 0U;
  fb_dc.set_color(vic::color::argb(0x00U, 0xC0U, 0x30U));
  fb_dc.box({ 3, 7, 11, 10 });                       // x 3 .. 10, y 7 .. 9
  CHECK_EQ(fb.flushes, 1U);
  const vic::vertex_type a = expected(O, { 3, 7 });
  const vic::vertex_type b = expected(O, { 10, 9 });
  const std::uint16_t first = static_cast<std::uint16_t>((a.y < b.y) ? a.y : b.y);
  const std::uint16_t last  = static_cast<std::uint16_t>((a.y < b.y) ? b.y : a.y);
  CHECK_EQ(fb.first, first);
  CHECK_EQ(fb.end, static_cast<std::uint16_t>(last + 1U));
  CHECK_EQ(panel[static_cast<std::size_t>(a.y) * PANEL_X + static_cast<std::size_t>(a.x)],
           vic::color::color_to_RGB565(vic::color::argb(0x00U, 0xC0U, 0x30U)));
}

} // namespace


TEST_CASE(rgb565_portrait_orientations)
{
  check_orientation<48U, 80U, vic::drv::orientation_0>();
  check_orientation<48U, 80U, vic::drv::orientation_0m>();
  check_orientation<48U, 80U, vic::drv::orientation_180>();
  check_orientation<48U, 80U, vic::drv::orientation_180m>();
}


TEST_CASE(rgb565_landscape_orientations)
{
  check_orientation<80U, 48U, vic::drv::orientation_90>();
  check_orientation<80U, 48U, vic::drv::orientation_90m>();
  check_orientation<80U, 48U, vic::drv::orientation_270>();
  check_orientation<80U, 48U, vic::drv::orientation_270m>();
}


TEST_CASE(rgb565_without_buffer)
{
  static vic::head::RGB565<48U, 80U> fb;
  fb.init();                                          // no buffer: nothing is drawn, nothing crashes
  vic::dc dc(fb);
  dc.set_color(vic::color::argb(0xFFU, 0x00U, 0x00U));
  dc.box({ 0, 0, 48, 80 });
  CHECK(fb.get_buffer() == nullptr);
}
