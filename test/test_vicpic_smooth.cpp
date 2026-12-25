///////////////////////////////////////////////////////////////////////////////
// \brief Tests for the smooth scaling down of lib/vicpic.h (VICPIC_SUPPORT_SMOOTH)
// The other tests of vicpic take the decoders without it. To have both in one program, the library is
// taken here with another name of its namespace
///////////////////////////////////////////////////////////////////////////////

#include <cstring>

#include "vic_test.h"

#define vicpic      vicpic_smooth
#define vicpic_data vicpic_smooth_data
#include "lib/vicpic.h"
#include "vicpic_data.h"

namespace {

using vicpic_data::image_type;

// output which records the pixels
class canvas : public vicpic::output
{
public:
  enum { WIDTH = 128, HEIGHT = 96 };

  std::uint32_t       pixels[HEIGHT][WIDTH];    // colors
  std::uint8_t        hits[HEIGHT][WIDTH];      // how often a pixel is set
  vicpic::rect_type   limit;                    // box of the image
  unsigned            outside;                  // pixels outside of the box
  unsigned            dones;                    // calls of done()
  unsigned            boxes;                    // calls of box()

  void clear(const vicpic::rect_type& box)
  {
    std::memset(pixels, 0, sizeof(pixels));
    std::memset(hits, 0, sizeof(hits));
    limit   = box;
    outside = dones = boxes = 0U;
  }

  virtual void pixel(std::int16_t x, std::int16_t y, vicpic::color_type color) override
  {
    if ((x < limit.left) || (x >= limit.right) || (y < limit.top) || (y >= limit.bottom) ||
        (x < 0) || (x >= WIDTH) || (y < 0) || (y >= HEIGHT)) {
      ++outside;
      return;
    }
    pixels[y][x] = color;
    hits[y][x]   = static_cast<std::uint8_t>(hits[y][x] + 1U);
  }

  virtual void box(const vicpic::rect_type& rect, vicpic::color_type color) override
  {
    ++boxes;
    vicpic::output::box(rect, color);
  }

  virtual void done(vicpic::result_type) override
  {
    ++dones;
  }
};


canvas       screen;
std::uint8_t ram[64U * 1024U];

// how an image is expected
enum { NEAREST = 0, ROWS, FULL };


// feed a file in packets of random sizes
vicpic::result_type feed(vicpic::decoder& dec, const std::uint8_t* data, std::size_t size)
{
  std::uint32_t       seed = 4711U;
  vicpic::result_type r    = vicpic::need_data;
  for (std::size_t pos = 0U; (pos < size) && (r == vicpic::need_data);) {
    seed = seed * 1103515245U + 12345U;
    std::size_t n = 1U + ((seed >> 16U) % 41U);
    n = n < size - pos ? n : size - pos;
    r = dec.write(data + pos, n);
    pos += n;
  }
  return r;
}


// decode an image into a box and compare it with the mean of the source area which a target pixel covers
// \param kind FULL: the area of the target pixel is averaged, ROWS: its columns in the row under the center
//             of the target pixel, NEAREST: not averaged. An image which is not scaled down is never averaged
// \return Width of the target
unsigned check_smooth(vicpic::decoder& dec, const image_type& img, const vicpic::rect_type& box, vicpic::scale_type mode, int kind)
{
  screen.clear(box);
  dec.begin(box, mode);
  CHECK_MSG(feed(dec, img.data, img.size) == vicpic::complete, img.name);
  CHECK_MSG(screen.outside == 0U, img.name);
  CHECK_MSG(screen.dones == 1U, img.name);

  // size and position of the target
  const int w = img.width, h = img.height, bw = box.right - box.left, bh = box.bottom - box.top;
  int       dw = w, dh = h;
  vicpic::scale_type s = mode;
  if (s == vicpic::fit) {
    s = (bw * h <= bh * w) ? vicpic::fit_width : vicpic::fit_height;
  }
  if (s == vicpic::stretch) {
    dw = bw;
    dh = bh;
  }
  else if (s == vicpic::fit_width) {
    dw = bw;
    dh = (h * bw + w / 2) / w;
  }
  else if (s == vicpic::fit_height) {
    dh = bh;
    dw = (w * bh + h / 2) / h;
  }
  dw = dw ? dw : 1;
  dh = dh ? dh : 1;
  const int ox = box.left + (bw - dw) / 2, oy = box.top + (bh - dh) / 2;
  if ((dw > w) || (dh > h) || ((dw == w) && (dh == h))) {
    kind = NEAREST;
  }
  CHECK_MSG((kind == NEAREST) || (screen.boxes == 0U), img.name);

  unsigned bad = 0U;
  for (int y = 0; y < canvas::HEIGHT; ++y) {
    for (int x = 0; x < canvas::WIDTH; ++x) {
      const bool inside = (x >= box.left) && (x < box.right) && (y >= box.top) && (y < box.bottom) &&
                          (x >= ox) && (x < ox + dw) && (y >= oy) && (y < oy + dh);
      if (!inside) {
        bad += screen.hits[y][x] ? 1U : 0U;
        continue;
      }
      const int tx = x - ox, ty = y - oy;
      if (kind == NEAREST) {
        const std::uint32_t ref = img.ref[(((2 * ty + 1) * h) / (2 * dh)) * w + ((2 * tx + 1) * w) / (2 * dw)];
        bad += (screen.pixels[y][x] != ref) || (screen.hits[y][x] != (ref ? 1U : 0U)) ? 1U : 0U;
        continue;
      }
      // the sums of the source area of the target pixel, the colors are weighted by alpha.
      // A source pixel has dw x dh units, the target pixel w x h
      unsigned long long sum[4] = { 0ULL, 0ULL, 0ULL, 0ULL };
      unsigned long long n      = 0ULL;
      for (int sy = 0; sy < h; ++sy) {
        const int top    = sy * dh > ty * h ? sy * dh : ty * h;
        const int bottom = (sy + 1) * dh < (ty + 1) * h ? (sy + 1) * dh : (ty + 1) * h;
        const int wy     = kind == FULL ? bottom - top : (sy == ((2 * ty + 1) * h) / (2 * dh) ? 1 : 0);
        for (int sx = 0; (wy > 0) && (sx < w); ++sx) {
          const int left  = sx * dw > tx * w ? sx * dw : tx * w;
          const int right = (sx + 1) * dw < (tx + 1) * w ? (sx + 1) * dw : (tx + 1) * w;
          if (right > left) {
            const std::uint32_t      c = img.ref[sy * w + sx];
            const unsigned long long u = static_cast<unsigned long long>(right - left) * static_cast<unsigned long long>(wy);
            const unsigned long long a = (c >> 24U) * u;
            sum[0] += a;
            sum[1] += ((c >> 16U) & 0xFFU) * a;
            sum[2] += ((c >> 8U) & 0xFFU) * a;
            sum[3] += (c & 0xFFU) * a;
            n      += u;
          }
        }
      }
      bad += n ? 0U : 1U;
      const std::uint32_t got   = screen.pixels[y][x];
      const long          alpha = static_cast<long>((sum[0] + n / 2ULL) / (n ? n : 1ULL));
      const long          da    = static_cast<long>(got >> 24U) - alpha;
      // an opaque image stays opaque, a transparent pixel is not drawn
      bad += (sum[0] == 255ULL * n) && ((got >> 24U) != 255U) ? 1U : 0U;
      bad += (da < -3) || (da > 3) ? 1U : 0U;
      bad += (screen.hits[y][x] > 1U) || (!sum[0] && screen.hits[y][x]) || ((alpha > 3) && !screen.hits[y][x]) ? 1U : 0U;
      if (alpha >= 32) {
        for (unsigned i = 1U; i < 4U; ++i) {
          const long ref = static_cast<long>((sum[i] + sum[0] / 2ULL) / sum[0]);
          const long d   = static_cast<long>((got >> (24U - 8U * i)) & 0xFFU) - ref;
          bad += (d < -(4 + img.tolerance)) || (d > (4 + img.tolerance)) ? 1U : 0U;
        }
      }
    }
  }
  CHECK_MSG(bad == 0U, img.name);
  return static_cast<unsigned>(dw);
}


const image_type& find(const image_type* images, std::size_t count, const char* name)
{
  for (std::size_t i = 0U; i < count; ++i) {
    if (!std::strcmp(images[i].name, name)) {
      return images[i];
    }
  }
  CHECK_MSG(false, name);
  return images[0];
}


const vicpic::rect_type  BOX[]  = { { 10, 10, 31, 23 }, { 3, 4, 45, 30 }, { 0, 0, 128, 96 }, { 20, 8, 27, 13 }, { 5, 5, 6, 6 }, { 30, 10, 37, 90 },
                                    { 2, 40, 126, 45 }, { 9, 9, 9, 30 }, { 40, 30, 50, 36 }, { 60, 20, 73, 21 }, { 1, 1, 12, 8 } };
const vicpic::scale_type MODE[] = { vicpic::original, vicpic::fit, vicpic::fit_width, vicpic::fit_height, vicpic::stretch };


// all boxes and scale modes of an image
template<typename Decoder>
void check_boxes(const image_type& img, int kind)
{
  Decoder dec(screen, ram, sizeof(ram));
  for (std::size_t b = 0U; b < sizeof(BOX) / sizeof(BOX[0]); ++b) {
    for (std::size_t m = 0U; m < sizeof(MODE) / sizeof(MODE[0]); ++m) {
      (void)check_smooth(dec, img, BOX[b], MODE[m], kind);
    }
  }
}


canvas reduced;

// decode a JPEG into a box and compare it with the mean of the area which a target pixel covers of the image
// as the decoder reduces it (1/2, 1/4 or 1/8 as long as that is not smaller than the target)
// \param carry True for a RAM buffer which has the row of the target: all of the area is averaged. False for
//              one which has it not: the rows of a pixel are limited to the MCU row which has its center
// \param tolerance Steps which a color may differ: the weights have 1/64 pixel and Y, Cb and Cr are averaged
void check_jpeg(const image_type& img, const vicpic::rect_type& box, vicpic::scale_type mode, bool carry, long tolerance)
{
  const std::size_t size = carry ? sizeof(ram) : static_cast<std::size_t>(vicpic::jpeg::RAM_SIZE);
  vicpic::jpeg dec(screen, ram, size);
  screen.clear(box);
  dec.begin(box, mode);
  CHECK_MSG(feed(dec, img.data, img.size) == vicpic::complete, img.name);
  CHECK_MSG(screen.outside == 0U, img.name);
  CHECK_MSG(screen.dones == 1U, img.name);
  CHECK_MSG(screen.boxes == 0U || (mode != vicpic::original), img.name);
  const std::size_t need = dec.ram_needed();

  // size and position of the target
  const int w = img.width, h = img.height, bw = box.right - box.left, bh = box.bottom - box.top;
  int       dw = w, dh = h;
  vicpic::scale_type s = mode;
  if (s == vicpic::fit) {
    s = (bw * h <= bh * w) ? vicpic::fit_width : vicpic::fit_height;
  }
  if (s == vicpic::stretch) {
    dw = bw;
    dh = bh;
  }
  else if (s == vicpic::fit_width) {
    dw = bw;
    dh = (h * bw + w / 2) / w;
  }
  else if (s == vicpic::fit_height) {
    dh = bh;
    dw = (w * bh + h / 2) / h;
  }
  dw = dw ? dw : 1;
  dh = dh ? dh : 1;
  const int ox = box.left + (bw - dw) / 2, oy = box.top + (bh - dh) / 2;

  // the image as the decoder reduces it
  int n = 0;
  for (; (n < 3) && (((w + (2 << n) - 1) >> (n + 1)) >= dw) && (((h + (2 << n) - 1) >> (n + 1)) >= dh); ++n) { }
  const int rw = (w + (1 << n) - 1) >> n, rh = (h + (1 << n) - 1) >> n;
  const vicpic::rect_type all = { 0, 0, static_cast<std::int16_t>(rw), static_cast<std::int16_t>(rh) };
  vicpic::jpeg ref(reduced, ram, sizeof(ram));
  reduced.clear(all);
  ref.begin(all, vicpic::stretch);
  CHECK_MSG(feed(ref, img.data, img.size) == vicpic::complete, img.name);
  CHECK_EQ(ref.ram_needed(), static_cast<std::size_t>(vicpic::jpeg::RAM_SIZE));

  // averaged if it is scaled down, the row of the target is taken if there are less rows
  const bool averaged = (dw <= rw) && (dh <= rh) && ((dw < rw) || (dh < rh));
  CHECK_EQ(need, static_cast<std::size_t>(vicpic::jpeg::RAM_SIZE) + ((averaged && (dh < rh)) ? 4U * static_cast<std::size_t>(dw) : 0U));
  CHECK_MSG(!averaged || (screen.boxes == 0U), img.name);

  unsigned bad = 0U;
  for (int y = 0; y < canvas::HEIGHT; ++y) {
    for (int x = 0; x < canvas::WIDTH; ++x) {
      const bool inside = (x >= box.left) && (x < box.right) && (y >= box.top) && (y < box.bottom) &&
                          (x >= ox) && (x < ox + dw) && (y >= oy) && (y < oy + dh);
      // every pixel of the target is drawn once and opaque
      bad += (screen.hits[y][x] != (inside ? 1U : 0U)) ? 1U : 0U;
      if (!inside || (dw > rw) || (dh > rh)) {
        continue;
      }
      bad += ((screen.pixels[y][x] >> 24U) != 0xFFU) ? 1U : 0U;
      // the area of the pixel: a source pixel has dw x dh units, the target pixel rw x rh
      const int tx = x - ox, ty = y - oy;
      unsigned long long sum[3] = { 0ULL, 0ULL, 0ULL };
      long               lo[3]  = { 255L, 255L, 255L }, hi[3] = { 0L, 0L, 0L };
      for (int sy = (ty * rh) / dh; sy * dh < (ty + 1) * rh; ++sy) {
        const int wy = ((sy + 1) * dh < (ty + 1) * rh ? (sy + 1) * dh : (ty + 1) * rh) - (sy * dh > ty * rh ? sy * dh : ty * rh);
        for (int sx = (tx * rw) / dw; sx * dw < (tx + 1) * rw; ++sx) {
          const int wx = ((sx + 1) * dw < (tx + 1) * rw ? (sx + 1) * dw : (tx + 1) * rw) - (sx * dw > tx * rw ? sx * dw : tx * rw);
          for (unsigned i = 0U; i < 3U; ++i) {
            const long v = static_cast<long>((reduced.pixels[sy][sx] >> (16U - 8U * i)) & 0xFFU);
            sum[i] += static_cast<unsigned long long>(v) * static_cast<unsigned long long>(wx) * static_cast<unsigned long long>(wy);
            lo[i]   = v < lo[i] ? v : lo[i];
            hi[i]   = v > hi[i] ? v : hi[i];
          }
        }
      }
      const unsigned long long area = static_cast<unsigned long long>(rw) * static_cast<unsigned long long>(rh);
      for (unsigned i = 0U; i < 3U; ++i) {
        const long got  = static_cast<long>((screen.pixels[y][x] >> (16U - 8U * i)) & 0xFFU);
        const long mean = static_cast<long>((sum[i] + area / 2ULL) / area);
        if (carry || (dh == rh)) {
          bad += (got < mean - tolerance) || (got > mean + tolerance) ? 1U : 0U;
        }
        else {
          // a part of the area: not outside of its colors
          bad += (got < lo[i] - tolerance) || (got > hi[i] + tolerance) ? 1U : 0U;
        }
      }
    }
  }
  CHECK_MSG(bad == 0U, img.name);
}

} // namespace


TEST_CASE(vicpic_smooth_raw)
{
  // an image of 97 x 61 pixel with noise, which the nearest neighbor would not survive
  enum { W = 97, H = 61 };
  static std::uint8_t  bytes[W * H * 4];
  static std::uint32_t ref[W * H];
  std::uint32_t seed = 1234U;
  for (unsigned n = 0U; n < W * H; ++n) {
    seed = seed * 1103515245U + 12345U;
    ref[n] = 0xFF000000U | ((seed >> 8U) & 0xFFFFFFU);
    bytes[3U * n]      = static_cast<std::uint8_t>(ref[n]);
    bytes[3U * n + 1U] = static_cast<std::uint8_t>(ref[n] >> 8U);
    bytes[3U * n + 2U] = static_cast<std::uint8_t>(ref[n] >> 16U);
  }
  const image_type img = { "raw_noise", bytes, W * H * 3U, W, H, ref, 0U, 0U, vicpic::complete };

  // with a RAM buffer all source pixels are averaged, without one the pixels of a row
  vicpic::raw full(screen, ram, sizeof(ram));
  vicpic::raw rows(screen);
  full.set(W, H, vicpic::raw::RGB888);
  rows.set(W, H, vicpic::raw::RGB888);
  for (std::size_t b = 0U; b < sizeof(BOX) / sizeof(BOX[0]); ++b) {
    for (std::size_t m = 0U; m < sizeof(MODE) / sizeof(MODE[0]); ++m) {
      const unsigned dw   = check_smooth(full, img, BOX[b], MODE[m], FULL);
      const bool     down = (m != 0U) && (full.ram_needed() != 0U);
      // the row of the target is all what is taken
      CHECK(!down || (full.ram_needed() == 4U * dw));
      (void)check_smooth(rows, img, BOX[b], MODE[m], ROWS);
      CHECK_EQ(rows.ram_needed(), full.ram_needed());
    }
  }

  // a RAM buffer which has the row exactly, also if it is not aligned, and one which is too small
  const vicpic::rect_type box = { 4, 4, 44, 60 };
  vicpic::raw exact(screen, ram + 1U, 160U + 3U);
  exact.set(W, H, vicpic::raw::RGB888);
  CHECK_EQ(check_smooth(exact, img, box, vicpic::fit, FULL), 40U);
  CHECK_EQ(exact.ram_needed(), 160U);
  vicpic::raw less(screen, ram, 159U);
  less.set(W, H, vicpic::raw::RGB888);
  (void)check_smooth(less, img, box, vicpic::fit, ROWS);
  CHECK_EQ(less.ram_needed(), 160U);
  CHECK(less.result() == vicpic::complete);

  // pixels with alpha: the colors are weighted by it, and a pixel which is transparent at all is not drawn
  for (unsigned n = 0U; n < W * H; ++n) {
    seed = seed * 1103515245U + 12345U;
    const std::uint32_t a = ((n % W) < 30U) ? 0U : (((n % W) < 60U) ? 255U : ((seed >> 20U) & 0xFFU));
    ref[n] = (a << 24U) | (a ? ((seed >> 4U) & 0xFFFFFFU) : 0U);
    bytes[4U * n]      = static_cast<std::uint8_t>(ref[n]);
    bytes[4U * n + 1U] = static_cast<std::uint8_t>(ref[n] >> 8U);
    bytes[4U * n + 2U] = static_cast<std::uint8_t>(ref[n] >> 16U);
    bytes[4U * n + 3U] = static_cast<std::uint8_t>(a);
  }
  const image_type alpha = { "raw_alpha", bytes, W * H * 4U, W, H, ref, 0U, 0U, vicpic::complete };
  full.set(W, H, vicpic::raw::ARGB8888);
  rows.set(W, H, vicpic::raw::ARGB8888);
  for (std::size_t b = 0U; b < sizeof(BOX) / sizeof(BOX[0]); ++b) {
    (void)check_smooth(full, alpha, BOX[b], vicpic::fit, FULL);
    (void)check_smooth(full, alpha, BOX[b], vicpic::stretch, FULL);
    (void)check_smooth(rows, alpha, BOX[b], vicpic::fit, ROWS);
  }

  // one opaque pixel of four
  static const std::uint8_t  ONE[16]    = { 0x10U, 0x20U, 0xF0U, 0xFFU };
  static const std::uint32_t ONE_REF[4] = { 0xFFF02010U, 0U, 0U, 0U };
  const image_type one = { "raw_one", ONE, sizeof(ONE), 2U, 2U, ONE_REF, 0U, 0U, vicpic::complete };
  const vicpic::rect_type pixel = { 3, 3, 4, 4 };
  full.set(2U, 2U, vicpic::raw::ARGB8888);
  (void)check_smooth(full, one, pixel, vicpic::fit, FULL);
  CHECK_EQ(screen.pixels[3][3], 0x40F02010U);
}


TEST_CASE(vicpic_smooth_decoders)
{
  // decoders which give their rows in order: from the top, and the bitmap from the bottom
  check_boxes<vicpic::bmp>(find(vicpic_data::BMP, vicpic_data::BMP_COUNT, "bmp_24"), FULL);
  check_boxes<vicpic::bmp>(find(vicpic_data::BMP, vicpic_data::BMP_COUNT, "bmp_24_topdown"), FULL);
  check_boxes<vicpic::bmp>(find(vicpic_data::BMP, vicpic_data::BMP_COUNT, "bmp_32"), FULL);
  check_boxes<vicpic::bmp>(find(vicpic_data::BMP, vicpic_data::BMP_COUNT, "bmp_8"), FULL);
  check_boxes<vicpic::bmp>(find(vicpic_data::BMP, vicpic_data::BMP_COUNT, "bmp_rle8"), FULL);
  check_boxes<vicpic::png>(find(vicpic_data::PNG, vicpic_data::PNG_COUNT, "png_rgb8"), FULL);
  check_boxes<vicpic::png>(find(vicpic_data::PNG, vicpic_data::PNG_COUNT, "png_rgba8"), FULL);
  check_boxes<vicpic::png>(find(vicpic_data::PNG, vicpic_data::PNG_COUNT, "png_palette8_alpha"), FULL);
  check_boxes<vicpic::png>(find(vicpic_data::PNG, vicpic_data::PNG_COUNT, "png_gray1"), FULL);
  check_boxes<vicpic::xpm>(find(vicpic_data::XPM, vicpic_data::XPM_COUNT, "xpm_1"), FULL);
  check_boxes<vicpic::xpm>(find(vicpic_data::XPM, vicpic_data::XPM_COUNT, "xpm_300"), FULL);
  check_boxes<vicpic::gif>(find(vicpic_data::GIF, vicpic_data::GIF_COUNT, "gif_transparent"), FULL);

  // images which leave pixels and rows out: they are transparent parts of the area
  check_boxes<vicpic::bmp>(find(vicpic_data::BMP, vicpic_data::BMP_COUNT, "bmp_rle8_delta"), FULL);
  check_boxes<vicpic::bmp>(find(vicpic_data::BMP, vicpic_data::BMP_COUNT, "bmp_rle4_delta"), FULL);
  check_boxes<vicpic::gif>(find(vicpic_data::GIF, vicpic_data::GIF_COUNT, "gif_offset"), FULL);

  // an interlaced image has its rows in another order, an icon has them twice: not averaged
  check_boxes<vicpic::png>(find(vicpic_data::PNG, vicpic_data::PNG_COUNT, "png_rgb8_interlace"), NEAREST);
  check_boxes<vicpic::png>(find(vicpic_data::PNG, vicpic_data::PNG_COUNT, "png_rgba16_interlace"), NEAREST);
  check_boxes<vicpic::ico>(find(vicpic_data::ICO, vicpic_data::ICO_COUNT, "ico_32"), NEAREST);

  // a RAM buffer which has just what the image needs without its row: the rows are taken by the nearest neighbor
  const image_type&       xpm = find(vicpic_data::XPM, vicpic_data::XPM_COUNT, "xpm_1");
  const vicpic::rect_type box = { 20, 8, 27, 13 };
  vicpic::xpm big(screen, ram, sizeof(ram));
  CHECK_EQ(check_smooth(big, xpm, box, vicpic::fit, FULL), 7U);
  const std::size_t need = big.ram_needed();
  CHECK(need > 28U);
  vicpic::xpm exact(screen, ram, need);
  (void)check_smooth(exact, xpm, box, vicpic::fit, FULL);
  CHECK_EQ(exact.ram_needed(), need);
  vicpic::xpm less(screen, ram, need - 4U);
  (void)check_smooth(less, xpm, box, vicpic::fit, ROWS);
  CHECK_EQ(less.ram_needed(), need);
  vicpic::xpm table(screen, ram, need - 28U);
  (void)check_smooth(table, xpm, box, vicpic::fit, ROWS);
  // the same decoder draws an image in its size after an averaged one
  (void)check_smooth(big, xpm, BOX[0], vicpic::original, NEAREST);
  CHECK_EQ(big.ram_needed(), need - 28U);

  // a PNG and a GIF keep what they need of a RAM buffer which has not all
  const image_type& png = find(vicpic_data::PNG, vicpic_data::PNG_COUNT, "png_rgb8");
  vicpic::png png_big(screen, ram, sizeof(ram));
  (void)check_smooth(png_big, png, box, vicpic::fit, FULL);
  vicpic::png png_less(screen, ram, png_big.ram_needed() - 4U);
  (void)check_smooth(png_less, png, box, vicpic::fit, ROWS);
  const image_type& gif = find(vicpic_data::GIF, vicpic_data::GIF_COUNT, "gif_transparent");
  vicpic::gif gif_big(screen, ram, sizeof(ram));
  (void)check_smooth(gif_big, gif, box, vicpic::fit, FULL);
  vicpic::gif gif_less(screen, ram, gif_big.ram_needed() - 4U);
  (void)check_smooth(gif_less, gif, box, vicpic::fit, ROWS);

  // and the images with gaps without the row of the target, which has 7 pixel here
  const image_type& delta = find(vicpic_data::BMP, vicpic_data::BMP_COUNT, "bmp_rle8_delta");
  vicpic::bmp delta_big(screen, ram, sizeof(ram));
  (void)check_smooth(delta_big, delta, box, vicpic::fit, FULL);
  vicpic::bmp delta_less(screen, ram, delta_big.ram_needed() - 28U);
  const image_type& offset = find(vicpic_data::GIF, vicpic_data::GIF_COUNT, "gif_offset");
  vicpic::gif offset_big(screen, ram, sizeof(ram));
  (void)check_smooth(offset_big, offset, box, vicpic::fit, FULL);
  vicpic::gif offset_less(screen, ram, offset_big.ram_needed() - 28U);
  for (std::size_t b = 0U; b < sizeof(BOX) / sizeof(BOX[0]); ++b) {
    (void)check_smooth(delta_less, delta, BOX[b], vicpic::fit, ROWS);
    (void)check_smooth(offset_less, offset, BOX[b], vicpic::stretch, ROWS);
  }
}


TEST_CASE(vicpic_smooth_jpeg)
{
  // a JPEG comes MCU by MCU: its decoder averages the parts of a pixel in the MCUs and carries them on.
  // Boxes which take the image in 1/1, 1/2, 1/4 and 1/8 and less, one which clips it, and the ones of the other images.
  // The colors are within 4 steps of the exact mean, most at a hard edge which is scaled down a little
  const long TOL = 6L;
  static const vicpic::rect_type JPEG_BOX[] = { { 4, 4, 30, 20 }, { 50, 3, 79, 21 }, { 7, 30, 23, 40 }, { 90, 60, 93, 62 }, { 100, 10, 106, 30 } };
  static const char* const       NAME[]     = { "jpeg_gray_soft", "jpeg_444_soft", "jpeg_422", "jpeg_420", "jpeg_411", "jpeg_440", "jpeg_410",
                                                "jpeg_mixed", "jpeg_luma_half", "jpeg_restart_3", "jpeg_restart_gray", "jpeg_420_small", "jpeg_fine" };
  for (std::size_t i = 0U; i < sizeof(NAME) / sizeof(NAME[0]); ++i) {
    const image_type& img = find(vicpic_data::JPEG, vicpic_data::JPEG_COUNT, NAME[i]);
    for (std::size_t m = 0U; m < sizeof(MODE) / sizeof(MODE[0]); ++m) {
      for (std::size_t b = 0U; b < sizeof(JPEG_BOX) / sizeof(JPEG_BOX[0]); ++b) {
        check_jpeg(img, JPEG_BOX[b], MODE[m], true, TOL);
        check_jpeg(img, JPEG_BOX[b], MODE[m], false, TOL);
      }
      for (std::size_t b = 0U; b < sizeof(BOX) / sizeof(BOX[0]); ++b) {
        check_jpeg(img, BOX[b], MODE[m], true, TOL);
        check_jpeg(img, BOX[b], MODE[m], false, TOL);
      }
    }
  }
}
