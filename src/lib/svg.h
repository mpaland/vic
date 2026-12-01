///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2026, paland consult, Hannover, Germany
//
// \license The MIT License (MIT)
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
// \brief svg renderer
// This is a renderer for the static and secure subset of SVG Tiny 1.2, designed
// for embedded systems. It uses no heap, no floating point and no library
// function. The document is a constant memory buffer which is rendered in
// document order without building a tree, all working memory is one buffer
// given by the caller. The drawing is done by an output interface, where only
// the pixel function is mandatory.
//
// usage:
// #include "svg.h"
// class display : public svg::output { void pixel(std::int16_t x, std::int16_t y, svg::color_type color) { ... } };
// static std::uint8_t ram[2048];
// svg::renderer renderer(display, ram, sizeof(ram));
// renderer.render(document, document_size, 10, 20, svg::scale(3U, 2U));
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _SVG_H_
#define _SVG_H_

#include <cstddef>
#include <cstdint>


// define this globally (e.g. gcc -DSVG_INCLUDE_CONFIG_H ...) to include the
// svg_cfg.h header file
// default: undefined
#ifdef SVG_INCLUDE_CONFIG_H
#include "svg_cfg.h"
#endif


// maximum nesting depth of rendered elements, deeper elements are left out
// default: 12
#ifndef SVG_CFG_MAX_DEPTH
#define SVG_CFG_MAX_DEPTH             12U
#endif

// number of colors of a gradient, every color takes 4 byte of the RAM buffer
// default: 64
#ifndef SVG_CFG_GRADIENT_LUT_SIZE
#define SVG_CFG_GRADIENT_LUT_SIZE     64U
#endif

// number of cached element ids, every id takes 8 byte of the RAM buffer, 0 for no cache
// default: 8
#ifndef SVG_CFG_ID_CACHE_SIZE
#define SVG_CFG_ID_CACHE_SIZE         8U
#endif

// maximum number of values of a dash array, longer arrays are drawn as solid stroke
// default: 12
#ifndef SVG_CFG_MAX_DASHES
#define SVG_CFG_MAX_DASHES            12U
#endif

// work limit of a rendering: how many times every byte of the document may be
// parsed and every pixel of the target may be covered, rendering stops beyond
// default: 256
#ifndef SVG_CFG_WORK_BUDGET
#define SVG_CFG_WORK_BUDGET           256U
#endif

// maximum distance of a flattened curve to the true curve in 1/64 pixel
// default: 16 (1/4 pixel)
#ifndef SVG_CFG_FLATNESS
#define SVG_CFG_FLATNESS              16
#endif

// resolution for the unit conversion of the document size in dots per inch
// default: 96
#ifndef SVG_CFG_DPI
#define SVG_CFG_DPI                   96
#endif

// language of the user for the systemLanguage attribute
// default: "en"
#ifndef SVG_CFG_LANGUAGE
#define SVG_CFG_LANGUAGE              "en"
#endif


// micro profile: define this for the smallest renderer, which has 4 to 5 KB of code. It renders the
// filled paths of an icon and nothing else: the elements svg, g and path with a fill color, fill rule and
// opacity. No strokes, no basic shapes, no transformations, no gradients and no style attribute, see
// the class micro. Of the switches below only the ones for arcs, color names and anti aliasing have an effect.
// Icons with strokes, shapes or transformations need the icon profile below, or are converted once into
// filled paths (e.g. by SVGO and an outline of the strokes)
// default: undefined


// profile for small icons: the complete renderer, but without all what icons normally don't use: the
// switches below which are marked with 'icon profile: disabled'. It renders icons as they come, also
// stroked line icons with circles and transformations, in 20 to 27 KB of code: paths, basic shapes,
// groups and transformations with fills and strokes of one color are left. The other switches can be set in addition, like SVG_DISABLE_SUPPORT_STROKE for filled icons
// default: undefined


// support for linear and radial gradients
// default: activated, icon profile: disabled
#if !defined(SVG_DISABLE_SUPPORT_GRADIENT) && !defined(SVG_PROFILE_ICON)
#define SVG_SUPPORT_GRADIENT
#endif

// support for the solidColor element
// default: activated, icon profile: disabled
#if !defined(SVG_DISABLE_SUPPORT_SOLID_COLOR) && !defined(SVG_PROFILE_ICON)
#define SVG_SUPPORT_SOLID_COLOR
#endif

// support for strokes, without it only fills are rendered
// default: activated
#ifndef SVG_DISABLE_SUPPORT_STROKE
#define SVG_SUPPORT_STROKE
#endif

// support for dashed strokes, without it all strokes are solid
// default: activated, icon profile: disabled
#if !defined(SVG_DISABLE_SUPPORT_DASH) && !defined(SVG_PROFILE_ICON) && defined(SVG_SUPPORT_STROKE)
#define SVG_SUPPORT_DASH
#endif

// support for the elliptical arc path command, without it an arc is a line
// default: activated
#ifndef SVG_DISABLE_SUPPORT_ARC
#define SVG_SUPPORT_ARC
#endif

// support for the basic shapes rect, circle, ellipse, line, polyline and polygon, without it only paths are rendered
// default: activated
#ifndef SVG_DISABLE_SUPPORT_SHAPES
#define SVG_SUPPORT_SHAPES
#endif

// support for the native shapes of the output: line(), circle() and disc()
// default: activated, icon profile: disabled
#if !defined(SVG_DISABLE_SUPPORT_NATIVE_SHAPES) && !defined(SVG_PROFILE_ICON) && defined(SVG_SUPPORT_SHAPES)
#define SVG_SUPPORT_NATIVE_SHAPES
#endif

// support for the transform attribute
// default: activated
#ifndef SVG_DISABLE_SUPPORT_TRANSFORM
#define SVG_SUPPORT_TRANSFORM
#endif

// support for anti aliasing
// default: activated
#ifndef SVG_DISABLE_SUPPORT_ANTIALIASING
#define SVG_SUPPORT_ANTIALIASING
#endif

// support for the style attribute
// default: activated, icon profile: disabled
#if !defined(SVG_DISABLE_SUPPORT_STYLE_ATTR) && !defined(SVG_PROFILE_ICON)
#define SVG_SUPPORT_STYLE_ATTR
#endif

// support for the extended color keywords, the 16 basic keywords are always supported
// default: activated, icon profile: disabled
#if !defined(SVG_DISABLE_SUPPORT_COLOR_NAMES) && !defined(SVG_PROFILE_ICON)
#define SVG_SUPPORT_COLOR_NAMES
#endif

// support for the use element
// default: activated, icon profile: disabled
#if !defined(SVG_DISABLE_SUPPORT_USE) && !defined(SVG_PROFILE_ICON)
#define SVG_SUPPORT_USE
#endif

// support for conditional processing: the switch element and the attributes requiredFeatures, requiredExtensions,
// requiredFormats, requiredFonts and systemLanguage. Without it a switch element is rendered like a g element
// default: activated, icon profile: disabled
#if !defined(SVG_DISABLE_SUPPORT_CONDITIONAL) && !defined(SVG_PROFILE_ICON)
#define SVG_SUPPORT_CONDITIONAL
#endif

// support for the units pt, pc, mm, cm and in of the document size, without it the size is taken as pixel
// default: activated, icon profile: disabled
#if !defined(SVG_DISABLE_SUPPORT_UNITS) && !defined(SVG_PROFILE_ICON)
#define SVG_SUPPORT_UNITS
#endif

// support for the preserveAspectRatio attribute, without it a viewBox is always fitted and centered
// default: activated, icon profile: disabled
#if !defined(SVG_DISABLE_SUPPORT_ASPECT_RATIO) && !defined(SVG_PROFILE_ICON)
#define SVG_SUPPORT_ASPECT_RATIO
#endif

// paint servers and references to elements are compiled if an activated feature needs them
#if defined(SVG_SUPPORT_GRADIENT) || defined(SVG_SUPPORT_SOLID_COLOR)
#define SVG_SUPPORT_SERVER
#endif
#if defined(SVG_SUPPORT_SERVER) || defined(SVG_SUPPORT_USE)
#define SVG_SUPPORT_REFERENCE
#endif


namespace svg {


///////////////////////////////////////////////////////////////////////////////
// T Y P E S

// color in ARGB format, alpha 255 is opaque
typedef std::uint32_t color_type;

// scale factor in 16.16 fixed point format
typedef std::uint32_t scale_type;

// scale factor 1:1
static const scale_type scale_one = 65536U;

// result of a rendering, a bit mask of the result values, 0 if the document is rendered completely
typedef std::uint8_t result_type;

enum {
  complete     = 0x00U,   // document is rendered completely
  limit_ram    = 0x01U,   // elements are left out, the RAM buffer is too small for them
  limit_depth  = 0x02U,   // elements are left out, they are nested too deep
  limit_dash   = 0x04U,   // strokes are drawn solid, their dash array is too long
  limit_work   = 0x08U,   // rendering is stopped, the work budget is spent
  aborted      = 0x10U,   // rendering is stopped by the progress function of the output
  no_document  = 0x80U    // nothing is rendered, the buffer has no svg element
};

// rectangle, right and bottom are outside of the rectangle
typedef struct tag_rect_type {
  std::int16_t left;
  std::int16_t top;
  std::int16_t right;
  std::int16_t bottom;
} rect_type;

// document information
typedef struct tag_info_type {
  std::uint16_t width;    // width  in pixel at a scale of 1:1, 0 if the document has no size
  std::uint16_t height;   // height in pixel at a scale of 1:1, 0 if the document has no size
} info_type;


/**
 * Get a scale factor from a ratio
 * \param num Numerator
 * \param den Denominator
 * \return Scale factor num / den, 1:1 if the denominator is 0
 */
inline scale_type scale(std::uint16_t num, std::uint16_t den)
{
  return den ? (((static_cast<std::uint32_t>(num) << 16U) + den / 2U) / den) : scale_one;
}


///////////////////////////////////////////////////////////////////////////////
// O U T P U T
//
// The drawing interface of the renderer. Only pixel() is mandatory, all other
// functions are fallbacks which should be overridden by faster implementations

class output
{
public:

  /**
   * Set a pixel
   * \param x X coordinate
   * \param y Y coordinate
   * \param color Color of the pixel in ARGB format, the alpha channel is the coverage of the pixel and
   *              needs to be blended with the background if it is not opaque
   */
  virtual void pixel(std::int16_t x, std::int16_t y, color_type color) = 0;


  /**
   * Draw a horizontal line, the width is one pixel
   * \param x0 Start X coordinate, included in the line
   * \param x1 End X coordinate, included in the line, x1 >= x0
   * \param y Y coordinate
   * \param color Color of the line in ARGB format
   */
  virtual void span(std::int16_t x0, std::int16_t x1, std::int16_t y, color_type color)
  {
    for (std::int32_t x = x0; x <= x1; ++x) {
      pixel(static_cast<std::int16_t>(x), y, color);
    }
  }


  /**
   * Draw a box (filled rectangle)
   * \param rect Box bounding, right and bottom are outside of the box
   * \param color Color of the box in ARGB format
   */
  virtual void box(const rect_type& rect, color_type color)
  {
    for (std::int32_t y = rect.top; y < rect.bottom; ++y) {
      span(rect.left, static_cast<std::int16_t>(rect.right - 1), static_cast<std::int16_t>(y), color);
    }
  }


  /**
   * Draw a line with a width of one pixel
   * This is an optional native shape of the output, like circle() and disc(). Native shapes are used instead of
   * the rasterizer of the renderer for elements which fit to them, if they are enabled by renderer::native_shapes().
   * They are positioned on whole pixels and their anti aliasing is the matter of the output
   * \param x0 Start X coordinate, included in the line
   * \param y0 Start Y coordinate
   * \param x1 End X coordinate, included in the line
   * \param y1 End Y coordinate
   * \param color Color of the line in ARGB format
   * \return True if the line is drawn, false to let the renderer draw it
   */
  virtual bool line(std::int16_t x0, std::int16_t y0, std::int16_t x1, std::int16_t y1, color_type color)
  {
    (void)x0; (void)y0; (void)x1; (void)y1; (void)color;
    return false;
  }


  /**
   * Draw a circle with a line width of one pixel, an optional native shape
   * \param x X coordinate of the center
   * \param y Y coordinate of the center
   * \param radius Radius in pixel
   * \param color Color of the circle in ARGB format
   * \return True if the circle is drawn, false to let the renderer draw it
   */
  virtual bool circle(std::int16_t x, std::int16_t y, std::uint16_t radius, color_type color)
  {
    (void)x; (void)y; (void)radius; (void)color;
    return false;
  }


  /**
   * Draw a disc (filled circle), an optional native shape
   * \param x X coordinate of the center
   * \param y Y coordinate of the center
   * \param radius Radius in pixel
   * \param color Color of the disc in ARGB format
   * \return True if the disc is drawn, false to let the renderer draw it
   */
  virtual bool disc(std::int16_t x, std::int16_t y, std::uint16_t radius, color_type color)
  {
    (void)x; (void)y; (void)radius; (void)color;
    return false;
  }


  /**
   * Progress of the rendering, called before every element is rendered
   * This is the place to trigger a watchdog or to limit the rendering time
   * \return True to continue, false to abort the rendering
   */
  virtual bool progress()
  {
    return true;
  }

protected:

  // an output is never destroyed by the renderer
  ~output()
  { }
};


namespace detail {


///////////////////////////////////////////////////////////////////////////////
// F I X E D   P O I N T
//
// Numbers of the document are in 16.16 format, device coordinates in 26.6 format.
// All functions saturate, there's no overflow and no division by zero

// number in 16.16 fixed point format
typedef std::int32_t fix_type;

static const fix_type FIX_ONE = 65536;
static const fix_type FIX_MAX = 0x7FFFFFFF;

// device point in 26.6 fixed point format
typedef struct tag_point_type {
  std::int32_t x;
  std::int32_t y;
} point_type;

// negative values are shifted right, this is an arithmetic shift on every known compiler
static_assert((-1 >> 1) == -1, "arithmetic shift right is expected");


/**
 * Saturate a value to 32 bit, the range is symmetric so the result can always be negated
 * \param value Value
 * \return Value in the range -FIX_MAX to FIX_MAX
 */
inline std::int32_t sat(std::int64_t value)
{
  return static_cast<std::int32_t>(value > FIX_MAX ? FIX_MAX : (value < -FIX_MAX ? -FIX_MAX : value));
}


/**
 * Shift left of a signed value without undefined behavior
 * \param value Value, may be negative
 * \param shift Shift count, 0 to 63
 * \return value * 2^shift, there's no overflow check
 */
inline std::int64_t shl(std::int64_t value, std::uint32_t shift)
{
  return static_cast<std::int64_t>(static_cast<std::uint64_t>(value) << shift);
}


/**
 * Absolute value
 * \param value Value, not INT32_MIN
 * \return Absolute value
 */
inline std::int32_t abs32(std::int32_t value)
{
  return value < 0 ? -value : value;
}


/**
 * Add two numbers
 * \param a Number in 16.16 format
 * \param b Number in 16.16 format
 * \return a + b in 16.16 format
 */
inline fix_type fix_add(fix_type a, fix_type b)
{
  return sat(static_cast<std::int64_t>(a) + b);
}


/**
 * Subtract two numbers
 * \param a Number in 16.16 format
 * \param b Number in 16.16 format
 * \return a - b in 16.16 format
 */
inline fix_type fix_sub(fix_type a, fix_type b)
{
  return sat(static_cast<std::int64_t>(a) - b);
}


/**
 * Multiply two numbers
 * \param a Number in 16.16 format
 * \param b Number in 16.16 format
 * \return a * b in 16.16 format
 */
inline fix_type fix_mul(fix_type a, fix_type b)
{
  return sat((static_cast<std::int64_t>(a) * b + 0x8000) >> 16U);
}


/**
 * Divide two numbers
 * \param a Number in 16.16 format
 * \param b Number in 16.16 format
 * \return a / b in 16.16 format, saturated if b is 0
 */
inline fix_type fix_div(fix_type a, fix_type b)
{
  if (b == 0) {
    return a < 0 ? -FIX_MAX : FIX_MAX;
  }
  return sat(shl(a, 16U) / b);
}


/**
 * Number of significant bits
 * \param value Value
 * \return Number of bits, 0 for value 0
 */
inline std::uint32_t bits(std::uint64_t value)
{
  std::uint32_t n = 0U;
  for (; value >= 256U; value >>= 8U) {
    n += 8U;
  }
  for (; value; value >>= 1U) {
    ++n;
  }
  return n;
}


/**
 * Integer square root
 * \param value Value
 * \return Square root, rounded down
 */
inline std::uint32_t isqrt(std::uint32_t value)
{
  std::uint32_t root = 0U;
  std::uint32_t bit  = 1UL << 30U;
  while (bit > value) {
    bit >>= 2U;
  }
  for (; bit; bit >>= 2U) {
    if (value >= root + bit) {
      value -= root + bit;
      root   = (root >> 1U) + bit;
    }
    else {
      root >>= 1U;
    }
  }
  return root;
}


/**
 * floor(n * a / d) in 64 bit
 * \param n Factor
 * \param a Factor
 * \param d Divisor, > 0
 * \return Result, rounded down
 */
inline std::int64_t floor_muldiv(std::int64_t n, std::int64_t a, std::int64_t d)
{
  const std::int64_t p = n * a;
  return (p >= 0 ? p : p - d + 1) / d;
}


///////////////////////////////////////////////////////////////////////////////
// C O R D I C
//
// Angles are binary angles, a full turn is 2^32. Unit vectors are in 2.30 format

static const std::int32_t UNIT = 1L << 30U;


/**
 * Get the binary angle of an angle in degree
 * \param degree Angle in degree, 16.16 format
 * \return Binary angle
 */
inline std::uint32_t angle(fix_type degree)
{
  // 2^32 / 360 / 2^16 in 8.24 format
  return static_cast<std::uint32_t>((static_cast<std::int64_t>(degree) * 3054198966LL) >> 24U);
}


// the larger functions are members of a struct: other than functions which are marked as inline,
// they are not inlined at every call, which keeps the code small
struct math
{
  /**
   * Integer square root of a 64 bit value
   * \param value Value
   * \return Square root, may be one too low
   */
  static std::uint32_t isqrt64(std::uint64_t value)
  {
    if (value <= 0xFFFFFFFFU) {
      return isqrt(static_cast<std::uint32_t>(value));
    }
    // the root of the upper 32 bit is an estimation with 16 bit, every Newton step doubles the precision
    const std::uint32_t shift = (bits(value) - 31U) & ~1U;
    std::uint64_t root = static_cast<std::uint64_t>(isqrt(static_cast<std::uint32_t>(value >> shift))) << (shift / 2U);
    root = (root + value / root) >> 1U;
    root = (root + value / root) >> 1U;
    return root > 0xFFFFFFFFU ? 0xFFFFFFFFU : static_cast<std::uint32_t>(root);
  }


  /**
   * CORDIC rotation
   * \param x Vector, is rotated by the angle and scaled by the CORDIC gain 1.6468 (rotate) or to (length * gain, 0) (vector)
   * \param y Vector
   * \param z Angle to rotate in rotation mode, 0 in vectoring mode
   * \param vectoring False to rotate the vector by z, true to rotate the vector to the x axis
   * \return Remaining angle in rotation mode, angle of the vector in vectoring mode
   */
  static std::int32_t cordic(std::int32_t& x, std::int32_t& y, std::int32_t z, bool vectoring)
  {
    // atan(2^-i) as binary angle
    static const std::int32_t ATAN[30] = {
      0x20000000, 0x12E4051E, 0x09FB385B, 0x051111D4, 0x028B0D43, 0x0145D7E1, 0x00A2F61E, 0x00517C55,
      0x0028BE53, 0x00145F2F, 0x000A2F98, 0x000517CC, 0x00028BE6, 0x000145F3, 0x0000A2FA, 0x0000517D,
      0x000028BE, 0x0000145F, 0x00000A30, 0x00000518, 0x0000028C, 0x00000146, 0x000000A3, 0x00000051,
      0x00000029, 0x00000014, 0x0000000A, 0x00000005, 0x00000003, 0x00000001
    };
    for (std::uint32_t i = 0U; i < 30U; ++i) {
      const std::int32_t xs = x >> i;
      const std::int32_t ys = y >> i;
      if (vectoring ? (y < 0) : (z >= 0)) {
        x -= ys;
        y += xs;
        z -= ATAN[i];
      }
      else {
        x += ys;
        y -= xs;
        z += ATAN[i];
      }
    }
    return z;
  }


  /**
   * Sine and cosine
   * \param a Binary angle
   * \param s Sine in 2.30 format
   * \param c Cosine in 2.30 format
   */
  static void sincos(std::uint32_t a, std::int32_t& s, std::int32_t& c)
  {
    // the CORDIC covers -90 to 90 degree, the other half is the negative vector
    const bool flip = ((a + 0x40000000U) & 0x80000000U) != 0U;
    c = 0x26DD3B6A;   // 1 / gain
    s = 0;
    (void)cordic(c, s, static_cast<std::int32_t>(flip ? a + 0x80000000U : a), false);
    if (flip) {
      c = -c;
      s = -s;
    }
  }


  /**
   * Angle and length of a vector
   * \param x X component, any scale
   * \param y Y component, any scale
   * \param length Length of the vector in the scale of the components, nullptr if not needed
   * \return Binary angle, 0 for the null vector
   */
  static std::uint32_t polar(std::int64_t x, std::int64_t y, std::int64_t* length)
  {
    // scale the vector to 28 bit for the best resolution
    const std::uint32_t n = bits(static_cast<std::uint64_t>((x < 0 ? -x : x) | (y < 0 ? -y : y)));
    if (n == 0U) {
      if (length) {
        *length = 0;
      }
      return 0U;
    }
    std::int32_t vx = static_cast<std::int32_t>(n > 28U ? x >> (n - 28U) : shl(x, 28U - n));
    std::int32_t vy = static_cast<std::int32_t>(n > 28U ? y >> (n - 28U) : shl(y, 28U - n));
    const bool flip = vx < 0;
    if (flip) {
      vx = -vx;
      vy = -vy;
    }
    const std::uint32_t a = static_cast<std::uint32_t>(cordic(vx, vy, 0, true));
    if (length) {
      // the vector is rotated to the x axis and scaled by the CORDIC gain
      const std::int64_t len = (static_cast<std::int64_t>(vx) * 0x26DD3B6A) >> 30U;
      *length = n > 28U ? shl(len, n - 28U) : len >> (28U - n);
    }
    return flip ? a + 0x80000000U : a;
  }


  /**
   * Number of chords to draw an arc within the flatness
   * \param sweep Sweep of the arc as binary angle, may be more than one turn
   * \param radius Radius of the arc in 26.6 format
   * \return Number of chords, 1 to 255
   */
  static std::uint32_t arc_steps(std::uint64_t sweep, std::int32_t radius)
  {
    // the chord angle is sqrt(8 * flatness / radius), q is its reciprocal in 28.4 format, rounded up
    const std::uint32_t q = isqrt((static_cast<std::uint32_t>(radius > 0x00FFFFFF ? 0x00FFFFFF : (radius < 0 ? 0 : radius)) << 5U) / SVG_CFG_FLATNESS) + 1U;
    // sweep * q * 2 pi (25736 in 20.12 format)
    std::uint64_t n = ((sweep >> 8U) * q * 25736U) >> 40U;
    // at least one chord for 90 degree
    const std::uint64_t quarters = (sweep + 0x3FFFFFFFU) >> 30U;
    n = n < quarters ? quarters : n + 1U;
    return n > 255U ? 255U : (n ? static_cast<std::uint32_t>(n) : 1U);
  }
};


///////////////////////////////////////////////////////////////////////////////
// B U D G E T
//
// The work limit of a rendering, see SVG_CFG_WORK_BUDGET

class budget
{
  std::uint32_t left_;    // units left

public:

  budget()
    : left_(0U)
  { }


  /**
   * Set the budget
   * \param units Work units
   */
  inline void set(std::uint32_t units)
  {
    left_ = units;
  }


  /**
   * Spend work units
   * \param units Work units
   * \return True if the budget is not spent
   */
  inline bool spend(std::uint32_t units)
  {
    left_ = left_ > units ? left_ - units : 0U;
    return left_ != 0U;
  }


  /**
   * Check if the budget is spent
   * \return True if spent
   */
  inline bool spent() const
  {
    return left_ == 0U;
  }
};


///////////////////////////////////////////////////////////////////////////////
// P A I N T E R
//
// Colors the pixel runs of the rasterizer and sends them to the output.
// A gradient is a table of colors and a linear function of the device
// coordinates, which is stepped from pixel to pixel

class painter
{
  output&           out_;       // output
  color_type        color_;     // solid color, its alpha includes the opacity
#ifdef SVG_SUPPORT_GRADIENT
  const color_type* lut_;       // colors of the gradient, nullptr for a solid color
  std::uint32_t     opacity_;   // opacity of the gradient, 0 to 256
  std::int32_t      ox_, oy_;   // origin of the gradient in device space, 26.6 format
  std::int32_t      c_[4];      // steps per pixel in 8.24 format: offset by x, offset by y, radial: second axis by x, by y
  bool              radial_;    // true for a radial gradient: the offset is the distance to the origin
#endif


  /**
   * Send a run of pixels of one color to the output
   * \param x0 Start X coordinate, included
   * \param x1 End X coordinate, not included
   * \param y Y coordinate
   * \param color Color in ARGB format
   */
  inline void emit(std::int32_t x0, std::int32_t x1, std::int32_t y, color_type color)
  {
    if ((color >> 24U) == 0U) {
      return;
    }
    if (x1 - x0 == 1) {
      out_.pixel(static_cast<std::int16_t>(x0), static_cast<std::int16_t>(y), color);
    }
    else {
      out_.span(static_cast<std::int16_t>(x0), static_cast<std::int16_t>(x1 - 1), static_cast<std::int16_t>(y), color);
    }
  }


#ifdef SVG_SUPPORT_GRADIENT

  /**
   * Get a step of the gradient
   * \param n Numerator in 26.6 format
   * \param d Denominator, not 0
   * \return n / d per pixel in 8.24 format
   */
  static inline std::int32_t step(std::int32_t n, std::int64_t d)
  {
    return sat(shl(n, 30U) / d);
  }


  /**
   * Get the value of a gradient function at the center of a pixel
   * \param cx Step by x
   * \param cy Step by y
   * \param x X coordinate of the pixel
   * \param y Y coordinate of the pixel
   * \return Value in 8.24 format
   */
  inline std::int32_t at(std::int32_t cx, std::int32_t cy, std::int32_t x, std::int32_t y) const
  {
    const std::int64_t dx = static_cast<std::int64_t>(x) * 64 + 32 - ox_;
    const std::int64_t dy = static_cast<std::int64_t>(y) * 64 + 32 - oy_;
    return sat((cx * dx + cy * dy) >> 6U);
  }


  /**
   * Get the color of a gradient offset
   * \param t Offset in 8.24 format, limited to 0 to 1
   * \param cover Coverage of the pixel, 1 to 256
   * \return Color in ARGB format, alpha includes the opacity and the coverage
   */
  inline color_type shade(std::int32_t t, std::uint32_t cover) const
  {
    const std::uint32_t u = t < 0 ? 0U : (t > (1L << 24U) ? (1UL << 24U) : static_cast<std::uint32_t>(t));
    const color_type    c = lut_[(u * (SVG_CFG_GRADIENT_LUT_SIZE - 1U) + (1UL << 23U)) >> 24U];
    return (c & 0x00FFFFFFU) | ((((c >> 24U) * cover * opacity_) >> 16U) << 24U);
  }

#endif

public:

  /**
   * ctor
   * \param out Output
   */
  explicit painter(output& out)
    : out_(out)
    , color_(0U)
#ifdef SVG_SUPPORT_GRADIENT
    , lut_(nullptr)
    , opacity_(0U)
    , ox_(0), oy_(0)
    , c_()
    , radial_(false)
#endif
  { }


  /**
   * Get the output
   * \return Output
   */
  inline output& out()
  {
    return out_;
  }


  /**
   * Set a solid color
   * \param color Color in ARGB format
   * \param opacity Opacity, 0 to 256
   */
  inline void solid(color_type color, std::uint32_t opacity = 256U)
  {
    color_ = (color & 0x00FFFFFFU) | ((((color >> 24U) * opacity + 128U) >> 8U) << 24U);
#ifdef SVG_SUPPORT_GRADIENT
    lut_   = nullptr;
#endif
  }


#ifdef SVG_SUPPORT_GRADIENT

  /**
   * Set a gradient
   * \param lut Colors of the gradient offsets 0 to 1, SVG_CFG_GRADIENT_LUT_SIZE colors
   * \param opacity Opacity, 0 to 256
   * \param radial True for a radial, false for a linear gradient
   * \param origin Device point of the offset 0: the start of the gradient vector or the center, 26.6 format
   * \param e Linear: device vector of the gradient vector. Radial: device vector of the radius in x direction
   * \param f Linear: device vector of the normal of the gradient vector. Radial: device vector of the radius in y direction
   * \return False if the vectors don't span an area, nothing is set
   */
  bool gradient(const color_type* lut, std::uint32_t opacity, bool radial, const point_type& origin, const point_type& e, const point_type& f)
  {
    const std::int64_t cross = static_cast<std::int64_t>(e.x) * f.y - static_cast<std::int64_t>(e.y) * f.x;
    if (cross == 0) {
      return false;
    }
    lut_     = lut;
    opacity_ = opacity;
    radial_  = radial;
    ox_      = origin.x;
    oy_      = origin.y;
    // the inverse of the matrix (e f) maps a device vector to the gradient: linear to the offset on the vector,
    // radial to the unit circle
    c_[0] = step(f.y, cross);
    c_[1] = step(-f.x, cross);
    c_[2] = step(-e.y, cross);
    c_[3] = step(e.x, cross);
    return true;
  }

#endif


  /**
   * Check if the paint is visible
   * \return True if anything is painted
   */
  inline bool visible() const
  {
#ifdef SVG_SUPPORT_GRADIENT
    if (lut_) {
      return opacity_ != 0U;
    }
#endif
    return (color_ >> 24U) != 0U;
  }


  /**
   * Get the solid color
   * \return Color in ARGB format, its alpha includes the opacity
   */
  inline color_type color() const
  {
    return color_;
  }


  /**
   * Check if the paint is one color
   * \return True for a solid color
   */
  inline bool plain() const
  {
#ifdef SVG_SUPPORT_GRADIENT
    return lut_ == nullptr;
#else
    return true;
#endif
  }


  /**
   * Paint a horizontal run of pixels with the same coverage
   * \param x0 Start X coordinate, included
   * \param x1 End X coordinate, not included
   * \param y Y coordinate
   * \param cover Coverage of the pixels, 1 to 256
   */
  void run(std::int32_t x0, std::int32_t x1, std::int32_t y, std::uint32_t cover)
  {
#ifdef SVG_SUPPORT_GRADIENT
    if (lut_) {
      // pixels of the same color leave as one run
      std::int32_t u = at(c_[0], c_[1], x0, y);
      std::int32_t v = radial_ ? at(c_[2], c_[3], x0, y) : 0;
      std::int32_t start = x0;
      color_type   last  = 0U;
      for (std::int32_t x = x0; x < x1; ++x) {
        std::int32_t t = u;
        if (radial_) {
          // distance to the center in 2.14 format, 1 beyond the radius
          const std::int32_t a = abs32(u) >> 10U;
          const std::int32_t b = abs32(v) >> 10U;
          t = ((a >= 16384) || (b >= 16384)) ? (1L << 24U) : static_cast<std::int32_t>(isqrt(static_cast<std::uint32_t>(a * a + b * b)) << 10U);
          v = sat(static_cast<std::int64_t>(v) + c_[2]);
        }
        u = sat(static_cast<std::int64_t>(u) + c_[0]);
        const color_type color = shade(t, cover);
        if (color != last) {
          emit(start, x, y, last);
          start = x;
          last  = color;
        }
      }
      emit(start, x1, y, last);
      return;
    }
#endif
    emit(x0, x1, y, (color_ & 0x00FFFFFFU) | ((((color_ >> 24U) * cover) >> 8U) << 24U));
  }


  /**
   * Paint a box with full coverage
   * \param rect Box in pixel
   */
  void box(const rect_type& rect)
  {
    if ((rect.right <= rect.left) || (rect.bottom <= rect.top)) {
      return;
    }
#ifdef SVG_SUPPORT_GRADIENT
    if (lut_) {
      for (std::int32_t y = rect.top; y < rect.bottom; ++y) {
        run(rect.left, rect.right, y, 256U);
      }
      return;
    }
#endif
    if (color_ >> 24U) {
      out_.box(rect, color_);
    }
  }
};


///////////////////////////////////////////////////////////////////////////////
// R A S T E R I Z E R
//
// Scanline rasterizer with exact area coverage. The edges of a shape are given
// in any order, each edge adds its signed coverage to a row of cells, where a
// cell is the difference of the coverage of a pixel to its left neighbour: the
// running sum of a row is the winding of the pixels in 1/256 steps.
// A shape is rasterized in bands of as many rows as the memory can hold. The
// edges are cached as long as they fit into the memory, a shape with more
// edges is walked again for every band.

class raster
{
  // cached edge in 26.6 format relative to the clip, from point 0 to point 1
  typedef struct tag_edge_type {
    std::uint16_t x0;
    std::uint16_t y0;
    std::uint16_t x1;
    std::uint16_t y1;
  } edge_type;

  // maximum clip size in pixel, the clipped edges need to fit into 16 bit
  static const std::int32_t CLIP_MAX = 1023;

  painter&       paint_;      // painter of the pixel runs
  budget&        work_;       // work limit
  edge_type*     edge_;       // edge cache, starts at the memory
  std::uint16_t* cell_;       // cells of the actual band
  std::size_t    size_;       // size of the memory in bytes
  std::size_t    count_;      // number of cached edges
  std::int32_t   ox_, oy_;    // clip origin in 26.6
  std::int32_t   cw_, ch_;    // clip size in 26.6
  std::int32_t   x0_, y0_;    // bounding box of the shape in 26.6 relative to the clip
  std::int32_t   x1_, y1_;
  std::int32_t   col_, cols_; // left column and number of columns of the shape
  std::int32_t   row_, rows_; // top row and number of rows of the actual band
  std::int32_t   end_;        // row after the last row of the shape
  std::int32_t   band_;       // maximum number of rows of a band
  bool           evenodd_;    // fill rule
  bool           collect_;    // true: first walk, edges are collected, false: edges are added to the band
  bool           overflow_;   // edges don't fit into the cache
  bool           skipped_;    // a shape didn't fit into the memory


  /**
   * Add the coverage of an edge inside of one row to the cells
   * \param cell Cells of the row
   * \param xa X coordinate of one end in 26.6, relative to the first cell
   * \param xb X coordinate of the other end
   * \param dy Height of the edge inside the row, 1 to 64
   * \param sign Direction of the edge, 1 or -1
   */
  static void cover(std::uint16_t* cell, std::int32_t xa, std::int32_t xb, std::int32_t dy, std::int32_t sign)
  {
    const std::int32_t lo = xa < xb ? xa : xb;
    const std::int32_t hi = xa < xb ? xb : xa;
    std::int32_t       i  = lo >> 6U;
    const std::int32_t j  = hi >> 6U;
    const std::int32_t fl = lo & 63;
    const std::int32_t fh = hi & 63;
    if (i == j) {
      // the edge is inside of one pixel, the area right of the edge is a trapezoid
      const std::int32_t c = (dy * (128 - fl - fh) + 16) >> 5U;
      cell[i]      = static_cast<std::uint16_t>(cell[i] + sign * c);
      cell[i + 1]  = static_cast<std::uint16_t>(cell[i + 1] + sign * (4 * dy - c));
      return;
    }
    // the edge crosses pixels, the height is distributed to the pixels by their part of the width
    const std::int32_t dx   = hi - lo;
    const std::int32_t lift = (64 * dy) / dx;
    const std::int32_t rem  = (64 * dy) % dx;
    std::int32_t       d    = ((64 - fl) * dy) / dx;    // height inside the first pixel
    std::int32_t       m    = ((64 - fl) * dy) % dx;
    std::int32_t       used = d;
    std::int32_t       c    = (d * (64 - fl) + 16) >> 5U;
    cell[i]     = static_cast<std::uint16_t>(cell[i] + sign * c);
    cell[i + 1] = static_cast<std::uint16_t>(cell[i + 1] + sign * (4 * d - c));
    for (++i; i < j; ++i) {
      d  = lift;
      m += rem;
      if (m >= dx) {
        m -= dx;
        ++d;
      }
      used += d;
      cell[i]     = static_cast<std::uint16_t>(cell[i] + sign * 2 * d);
      cell[i + 1] = static_cast<std::uint16_t>(cell[i + 1] + sign * 2 * d);
    }
    // the last pixel takes the rest, so the sum is exactly the height
    d = dy - used;
    c = (d * (128 - fh) + 16) >> 5U;
    cell[j]     = static_cast<std::uint16_t>(cell[j] + sign * c);
    cell[j + 1] = static_cast<std::uint16_t>(cell[j + 1] + sign * (4 * d - c));
  }


  /**
   * Add the coverage of an edge to the cells of the actual band
   * \param x0 Start of the edge in 26.6, relative to the clip
   * \param y0 Start of the edge
   * \param x1 End of the edge
   * \param y1 End of the edge, not equal y0
   */
  void accumulate(std::int32_t x0, std::int32_t y0, std::int32_t x1, std::int32_t y1)
  {
    // an edge and its reverse are processed in the same direction, so they cancel each other exactly
    std::int32_t sign = 1;
    if (y0 > y1) {
      std::int32_t t = x0; x0 = x1; x1 = t;
      t = y0; y0 = y1; y1 = t;
      sign = -1;
    }
    const std::int32_t top    = row_ * 64;
    const std::int32_t bottom = top + rows_ * 64;
    if ((y1 <= top) || (y0 >= bottom)) {
      return;
    }
    const std::uint32_t dy   = static_cast<std::uint32_t>(y1 - y0);
    const std::uint32_t dx   = static_cast<std::uint32_t>(x1 < x0 ? x0 - x1 : x1 - x0);
    const std::int32_t  left = col_ * 64;
    const std::int32_t  ye   = y1 > bottom ? bottom : y1;
    std::int32_t        y    = y0 < top ? top : y0;
    std::int32_t        x    = cross(x0, x1, dx, dy, static_cast<std::uint32_t>(y - y0));
    std::uint16_t*      cell = cell_ + ((y - top) >> 6U) * (cols_ + 1);
    while (y < ye) {
      // the part of the edge inside of the row
      std::int32_t yn = (y | 63) + 1;
      if (yn > ye) {
        yn = ye;
      }
      const std::int32_t xn = cross(x0, x1, dx, dy, static_cast<std::uint32_t>(yn - y0));
      cover(cell, x - left, xn - left, yn - y, sign);
      x     = xn;
      y     = yn;
      cell += cols_ + 1;
    }
  }


  /**
   * Get the X coordinate of an edge at a distance to its start, the coordinates are below 2^16, so 32 bit do
   * \param x0 Start of the edge
   * \param x1 End of the edge
   * \param dx Absolute width of the edge
   * \param dy Height of the edge, > 0
   * \param n Vertical distance to the start, 0 to dy
   * \return X coordinate, rounded down
   */
  static inline std::int32_t cross(std::int32_t x0, std::int32_t x1, std::uint32_t dx, std::uint32_t dy, std::uint32_t n)
  {
    if (n == dy) {
      return x1;
    }
    return x1 < x0 ? x0 - static_cast<std::int32_t>((n * dx + dy - 1U) / dy) : x0 + static_cast<std::int32_t>((n * dx) / dy);
  }


  /**
   * Take a clipped edge: collect it in the first walk, add it to the band after
   * \param xa Start of the edge in 26.6, relative to the clip and inside of the clip
   * \param ya Start of the edge
   * \param xb End of the edge
   * \param yb End of the edge
   */
  void put(std::int32_t xa, std::int32_t ya, std::int32_t xb, std::int32_t yb)
  {
    if (ya == yb) {
      // horizontal edges have no coverage
      return;
    }
    if (!collect_) {
      accumulate(xa, ya, xb, yb);
      return;
    }
    x0_ = xa < x0_ ? xa : x0_;
    x0_ = xb < x0_ ? xb : x0_;
    x1_ = xa > x1_ ? xa : x1_;
    x1_ = xb > x1_ ? xb : x1_;
    y0_ = ya < y0_ ? ya : y0_;
    y0_ = yb < y0_ ? yb : y0_;
    y1_ = ya > y1_ ? ya : y1_;
    y1_ = yb > y1_ ? yb : y1_;
    if (!overflow_) {
      if ((count_ + 1U) * sizeof(edge_type) <= size_) {
        edge_type& e = edge_[count_++];
        e.x0 = static_cast<std::uint16_t>(xa);
        e.y0 = static_cast<std::uint16_t>(ya);
        e.x1 = static_cast<std::uint16_t>(xb);
        e.y1 = static_cast<std::uint16_t>(yb);
      }
      else {
        overflow_ = true;
      }
    }
  }


  /**
   * Take a clipped piece of an edge in its original direction
   * \param xa Upper end of the piece
   * \param ya Upper end of the piece
   * \param xb Lower end of the piece
   * \param yb Lower end of the piece
   * \param up True if the edge runs from the lower to the upper end
   */
  inline void piece(std::int32_t xa, std::int32_t ya, std::int32_t xb, std::int32_t yb, bool up)
  {
    if (up) {
      put(xb, yb, xa, ya);
    }
    else {
      put(xa, ya, xb, yb);
    }
  }


  /**
   * An edge is right of the clip: the shape reaches the right border
   */
  inline void right()
  {
    if (collect_) {
      x1_ = cw_;
    }
  }


  /**
   * Get the coverage of a pixel out of its winding
   * \param sum Running sum of the cells, the winding in 1/256
   * \return Coverage, 0 to 256
   */
  inline std::uint32_t coverage(std::uint16_t sum) const
  {
    std::uint32_t c;
    if (evenodd_) {
      c = sum & 511U;
      c = c > 256U ? 512U - c : c;
    }
    else {
      c = (sum & 0x8000U) ? 0x10000U - sum : sum;
      c = c > 256U ? 256U : c;
    }
#ifdef SVG_SUPPORT_ANTIALIASING
    return c;
#else
    return c >= 128U ? 256U : 0U;
#endif
  }


  /**
   * Paint the actual band and clear its cells
   */
  void sweep()
  {
    const std::int32_t width   = cols_ + 1;
    const std::int32_t inside  = (cw_ >> 6U) - col_;                  // columns inside of the clip
    const std::int32_t visible = cols_ < inside ? cols_ : inside;
    const std::int32_t x       = (ox_ >> 6U) + col_;
    const std::int32_t y       = (oy_ >> 6U) + row_;
    std::uint16_t*     cell    = cell_;
    for (std::int32_t r = 0; r < rows_; ++r, cell += width) {
      std::uint16_t sum = 0U;
      std::int32_t  i   = 0;
      while (i < visible) {
        sum     = static_cast<std::uint16_t>(sum + cell[i]);
        cell[i] = 0U;
        // pixels without a cell value have the coverage of their left neighbour
        std::int32_t j = i + 1;
        while ((j < visible) && (cell[j] == 0U)) {
          ++j;
        }
        const std::uint32_t c = coverage(sum);
        if (c) {
          paint_.run(x + i, x + j, y + r, c);
        }
        i = j;
      }
      for (; i < width; ++i) {
        cell[i] = 0U;
      }
    }
    (void)work_.spend(static_cast<std::uint32_t>(rows_ * width));
  }


  /**
   * Set the next band
   * \return True if there's a band, false if the shape is done
   */
  inline bool next()
  {
    row_ += rows_;
    rows_ = end_ - row_ < band_ ? end_ - row_ : band_;
    return (rows_ > 0) && !work_.spent();
  }

public:

  /**
   * ctor
   * \param paint Painter of the pixel runs
   * \param work Work limit
   */
  raster(painter& paint, budget& work)
    : paint_(paint)
    , work_(work)
    , edge_(nullptr)
    , cell_(nullptr)
    , size_(0U)
    , count_(0U)
    , ox_(0), oy_(0)
    , cw_(0), ch_(0)
    , x0_(0), y0_(0)
    , x1_(0), y1_(0)
    , col_(0), cols_(0)
    , row_(0), rows_(0)
    , end_(0)
    , band_(0)
    , evenodd_(false)
    , collect_(true)
    , overflow_(false)
    , skipped_(false)
  { }


  /**
   * Set the working memory
   * \param memory Memory, may be nullptr
   * \param size Size of the memory in bytes
   */
  void memory(void* memory, std::size_t size)
  {
    // the edges and the cells are 16 bit values
    std::uint8_t* m = static_cast<std::uint8_t*>(memory);
    if ((reinterpret_cast<std::uintptr_t>(m) & 1U) && size) {
      ++m;
      --size;
    }
    edge_ = reinterpret_cast<edge_type*>(m);
    size_ = m ? size : 0U;
  }


  /**
   * Set the clipping
   * \param clip Clipping in pixel, the size is limited to 1023 x 1023 pixel
   */
  void clip(const rect_type& clip)
  {
    const std::int32_t w = clip.right  - clip.left;
    const std::int32_t h = clip.bottom - clip.top;
    ox_ = clip.left * 64;
    oy_ = clip.top  * 64;
    cw_ = (w < 0 ? 0 : (w > CLIP_MAX ? CLIP_MAX : w)) * 64;
    ch_ = (h < 0 ? 0 : (h > CLIP_MAX ? CLIP_MAX : h)) * 64;
  }


  /**
   * Check if a shape was left out because it didn't fit into the memory, the state is cleared
   * \return True if a shape was left out
   */
  inline bool skipped()
  {
    const bool s = skipped_;
    skipped_ = false;
    return s;
  }


  /**
   * Check if a box is hidden: nothing inside of it has an effect on the pixels of the clip, except its winding,
   * so any geometry inside of the box can be replaced by a line between its ends
   * \param x0 Left of the box in 26.6 format
   * \param y0 Top of the box
   * \param x1 Right of the box
   * \param y1 Bottom of the box
   * \return True if the box is hidden
   */
  inline bool hidden(std::int32_t x0, std::int32_t y0, std::int32_t x1, std::int32_t y1) const
  {
    return (x1 <= ox_) || (x0 >= ox_ + cw_) || (y1 <= oy_) || (y0 >= oy_ + ch_);
  }


  /**
   * Get the clip
   * \param box Left, top, right and bottom of the clip in 26.6 format
   */
  inline void window(std::int32_t box[4]) const
  {
    box[0] = ox_;
    box[1] = oy_;
    box[2] = ox_ + cw_;
    box[3] = oy_ + ch_;
  }


  /**
   * Begin a shape
   * \param evenodd Fill rule, true for even-odd, false for nonzero
   */
  void begin(bool evenodd)
  {
    evenodd_  = evenodd;
    collect_  = true;
    overflow_ = false;
    count_    = 0U;
    x0_ = y0_ = FIX_MAX;
    x1_ = y1_ = -FIX_MAX;
  }


  /**
   * Add an edge of the shape, the edges of a shape are closed contours in any order
   * \param p0 Start of the edge in 26.6 format, within +-2^28
   * \param p1 End of the edge
   */
  void edge(const point_type& p0, const point_type& p1)
  {
    std::int32_t xa = p0.x - ox_, ya = p0.y - oy_;
    std::int32_t xb = p1.x - ox_, yb = p1.y - oy_;
    const bool up = ya > yb;
    if (up) {
      std::int32_t t = xa; xa = xb; xb = t;
      t = ya; ya = yb; yb = t;
    }
    if ((ya == yb) || (yb <= 0) || (ya >= ch_)) {
      // horizontal or not inside of the clip
      return;
    }
    // clip the edge to the top and the bottom
    const std::int32_t x0 = xa, y0 = ya;
    const std::int32_t dx = xb - xa, dy = yb - ya;
    if (ya < 0) {
      xa = x0 + static_cast<std::int32_t>(floor_muldiv(-y0, dx, dy));
      ya = 0;
    }
    if (yb > ch_) {
      xb = x0 + static_cast<std::int32_t>(floor_muldiv(ch_ - y0, dx, dy));
      yb = ch_;
    }
    // the part left of the clip becomes a vertical edge at the left border to keep the winding,
    // the part right of the clip has no effect on the pixels inside
    if ((xa <= 0) && (xb <= 0)) {
      piece(0, ya, 0, yb, up);
      return;
    }
    if ((xa >= cw_) && (xb >= cw_)) {
      right();
      return;
    }
    // the edge crosses a border, dx is not 0
    const std::int32_t adx = dx < 0 ? -dx : dx;
    std::int32_t yl = ya, yr = yb;
    if ((xa < 0) != (xb < 0)) {
      yl = y0 + static_cast<std::int32_t>(floor_muldiv(dx < 0 ? x0 : -x0, dy, adx));
      yl = yl < ya ? ya : (yl > yb ? yb : yl);
    }
    if ((xa > cw_) != (xb > cw_)) {
      yr = y0 + static_cast<std::int32_t>(floor_muldiv(dx < 0 ? x0 - cw_ : cw_ - x0, dy, adx));
      yr = yr < ya ? ya : (yr > yb ? yb : yr);
    }
    if (xa < 0) {
      piece(0, ya, 0, yl, up);
      ya = yl;
      xa = 0;
    }
    else if (xa > cw_) {
      right();
      ya = yr;
      xa = cw_;
    }
    if (xb < 0) {
      piece(0, yl, 0, yb, up);
      yb = yl;
      xb = 0;
    }
    else if (xb > cw_) {
      right();
      yb = yr;
      xb = cw_;
    }
    piece(xa, ya, xb, yb, up);
  }


  /**
   * End the walk of the shape and paint it
   * \return True if the shape needs to be walked again: begin() is not called again, only the edges are given again
   */
  bool end()
  {
    if (!collect_) {
      // edges of the band are given by the walk
      sweep();
      return next();
    }
    collect_ = false;
    if ((x1_ < x0_) || (y1_ <= y0_) || work_.spent()) {
      return false;
    }
    col_  = x0_ >> 6U;
    cols_ = (x1_ >> 6U) - col_ + 1;
    row_  = y0_ >> 6U;
    end_  = (y1_ + 63) >> 6U;
    // the cells are placed behind the cached edges, without a cache the shape is walked for every band
    const std::size_t width = static_cast<std::size_t>(cols_ + 1) * sizeof(std::uint16_t);
    std::size_t       used  = count_ * sizeof(edge_type);
    if (overflow_ || (size_ - used < width)) {
      overflow_ = true;
      used      = 0U;
    }
    const std::size_t rows = (size_ - used) / width;
    if (rows == 0U) {
      skipped_ = true;
      return false;
    }
    cell_ = reinterpret_cast<std::uint16_t*>(edge_) + used / sizeof(std::uint16_t);
    band_ = rows > static_cast<std::size_t>(CLIP_MAX) ? CLIP_MAX : static_cast<std::int32_t>(rows);
    rows_ = 0;
    (void)next();
    for (std::int32_t i = 0; i < rows_ * (cols_ + 1); ++i) {
      cell_[i] = 0U;
    }
    if (overflow_) {
      return true;
    }
    do {
      for (std::size_t i = 0U; i < count_; ++i) {
        const edge_type& e = edge_[i];
        accumulate(e.x0, e.y0, e.x1, e.y1);
      }
      (void)work_.spend(static_cast<std::uint32_t>(count_));
      sweep();
    } while (next());
    return false;
  }
};


///////////////////////////////////////////////////////////////////////////////
// M A T R I X
//
// Transformation of the user space (16.16) to the device space (26.6):
//   x' = a * x + c * y + e
//   y' = b * x + d * y + f
// The linear part has 30 significant bits with a common exponent, so small
// and big scale factors keep their precision

typedef struct tag_matrix_type {
  std::int32_t a, b, c, d;    // linear part, the values are a * 2^-shift
  std::int32_t e, f;          // translation in device space, 26.6 format
  std::int32_t shift;         // exponent of the linear part, 0 to 52
} matrix_type;

// device coordinates are limited to this range, so their differences and products are safe
static const std::int32_t DEVICE_MAX = 1L << 27U;


/**
 * Limit a device coordinate
 * \param value Coordinate in 26.6 format
 * \return Coordinate in the range -DEVICE_MAX to DEVICE_MAX
 */
inline std::int32_t device(std::int64_t value)
{
  return static_cast<std::int32_t>(value > DEVICE_MAX ? DEVICE_MAX : (value < -DEVICE_MAX ? -DEVICE_MAX : value));
}


struct matrix
{
  /**
   * Set the identity: one user unit is one pixel
   * \param m Matrix
   */
  static void identity(matrix_type& m)
  {
    m.a = m.d = UNIT;
    m.b = m.c = 0;
    m.e = m.f = 0;
    m.shift = 30;
  }


  /**
   * Transform a vector by the linear part
   * \param m Matrix
   * \param x X component in 16.16 format
   * \param y Y component in 16.16 format
   * \param ox X component in device space, 26.6 format, not limited
   * \param oy Y component in device space
   */
  static void linear(const matrix_type& m, fix_type x, fix_type y, std::int64_t& ox, std::int64_t& oy)
  {
    // 16.16 to 26.6 are 10 bits
    const std::uint32_t s = static_cast<std::uint32_t>(m.shift) + 10U;
    const std::int64_t  h = 1LL << (s - 1U);
    ox = (static_cast<std::int64_t>(m.a) * x + static_cast<std::int64_t>(m.c) * y + h) >> s;
    oy = (static_cast<std::int64_t>(m.b) * x + static_cast<std::int64_t>(m.d) * y + h) >> s;
  }


  /**
   * Transform a vector, the translation is not applied
   * \param m Matrix
   * \param x X component in 16.16 format
   * \param y Y component in 16.16 format
   * \return Vector in device space, 26.6 format
   */
  static point_type vector(const matrix_type& m, fix_type x, fix_type y)
  {
    std::int64_t ox, oy;
    linear(m, x, y, ox, oy);
    const point_type p = { device(ox), device(oy) };
    return p;
  }


  /**
   * Transform a point
   * \param m Matrix
   * \param x X coordinate in 16.16 format
   * \param y Y coordinate in 16.16 format
   * \return Point in device space, 26.6 format
   */
  static point_type map(const matrix_type& m, fix_type x, fix_type y)
  {
    std::int64_t ox, oy;
    linear(m, x, y, ox, oy);
    const point_type p = { device(ox + m.e), device(oy + m.f) };
    return p;
  }


  /**
   * Translate: m = m * translate(x, y)
   * \param m Matrix
   * \param x X translation in 16.16 format
   * \param y Y translation in 16.16 format
   */
  static void translate(matrix_type& m, fix_type x, fix_type y)
  {
    std::int64_t ox, oy;
    linear(m, x, y, ox, oy);
    m.e = sat(m.e + ox);
    m.f = sat(m.f + oy);
  }


  /**
   * Get the determinant of the linear part
   * \param m Matrix
   * \return Determinant of the mantissas, 0 if the matrix is singular. The sign is negative if the matrix mirrors
   */
  static std::int64_t det(const matrix_type& m)
  {
    return static_cast<std::int64_t>(m.a) * m.d - static_cast<std::int64_t>(m.b) * m.c;
  }


  /**
   * Multiply a matrix with a transformation: m = m * t, t is applied first
   * \param m Matrix
   * \param a Linear part of t, the values are a * 2^-shift
   * \param b Linear part of t
   * \param c Linear part of t
   * \param d Linear part of t
   * \param shift Exponent of the linear part of t, 0 to 30
   * \param e Translation of t in user space, 16.16 format
   * \param f Translation of t in user space, 16.16 format
   */
  static void multiply(matrix_type& m, std::int32_t a, std::int32_t b, std::int32_t c, std::int32_t d, std::int32_t shift,
                              fix_type e, fix_type f)
  {
    // the translation of t is a vector of the old user space
    translate(m, e, f);

    std::int64_t v[4] = { static_cast<std::int64_t>(m.a) * a + static_cast<std::int64_t>(m.c) * b,
                          static_cast<std::int64_t>(m.b) * a + static_cast<std::int64_t>(m.d) * b,
                          static_cast<std::int64_t>(m.a) * c + static_cast<std::int64_t>(m.c) * d,
                          static_cast<std::int64_t>(m.b) * c + static_cast<std::int64_t>(m.d) * d };
    std::uint64_t mag = 0U;
    for (std::uint32_t i = 0U; i < 4U; ++i) {
      mag |= static_cast<std::uint64_t>(v[i] < 0 ? -v[i] : v[i]);
    }
    // normalize the mantissas to 30 bit
    const std::int32_t n = static_cast<std::int32_t>(bits(mag));
    std::int32_t sh = n - 30;                   // shift right of the products
    std::int32_t s  = m.shift + shift - sh;     // exponent of the mantissas
    if (s > 52) {
      // tiny values lose their bits
      sh += s - 52;
      s   = 52;
    }
    for (std::uint32_t i = 0U; i < 4U; ++i) {
      if (s < 0) {
        // huge values saturate
        v[i] = v[i] > 0 ? UNIT : (v[i] < 0 ? -UNIT : 0);
      }
      else if (sh >= 0) {
        v[i] = sh < 63 ? v[i] >> static_cast<std::uint32_t>(sh) : 0;
      }
      else {
        v[i] = shl(v[i], static_cast<std::uint32_t>(-sh));
      }
    }
    m.a = static_cast<std::int32_t>(v[0]);
    m.b = static_cast<std::int32_t>(v[1]);
    m.c = static_cast<std::int32_t>(v[2]);
    m.d = static_cast<std::int32_t>(v[3]);
    m.shift = s < 0 ? 0 : (n ? s : 30);
  }


  /**
   * Scale: m = m * scale(x, y)
   * \param m Matrix
   * \param x X scale in 16.16 format
   * \param y Y scale in 16.16 format
   */
  static void scale(matrix_type& m, fix_type x, fix_type y)
  {
    multiply(m, x, 0, 0, y, 16, 0, 0);
  }


  /**
   * Rotate: m = m * rotate(angle)
   * \param m Matrix
   * \param a Binary angle
   */
  static void rotate(matrix_type& m, std::uint32_t a)
  {
    std::int32_t s, c;
    math::sincos(a, s, c);
    multiply(m, c, s, -s, c, 30, 0, 0);
  }


  /**
   * Skew: m = m * skewX(angle) or m * skewY(angle)
   * \param m Matrix
   * \param a Binary angle
   * \param y True for skewY, false for skewX
   */
  static void skew(matrix_type& m, std::uint32_t a, bool y)
  {
    std::int32_t s, c;
    math::sincos(a, s, c);
    // tangent in 16.16 format, saturated at 90 degree
    const fix_type t = c ? sat(shl(s, 16U) / c) : (s < 0 ? -FIX_MAX : FIX_MAX);
    multiply(m, FIX_ONE, y ? t : 0, y ? 0 : t, FIX_ONE, 16, 0, 0);
  }
};


///////////////////////////////////////////////////////////////////////////////
// T R A C E R
//
// Traces the geometry of a shape: lines, curves and arcs in user space become
// the edges of the fill or of the stroke outline in device space.
// Curves are flattened by forward differences, arcs by a rotating unit vector,
// both without recursion and with a number of steps out of the device size.
//
// The outline of a stroke is made in the stroke space, this is the user space
// or the device space for a non scaling stroke. Every segment of the path has
// a unit normal n in stroke space, its two sides are the segment moved by
// +o and -o, where o is the device offset of n. The left side (+o) is traced
// forward and the right side (-o) backward, joins and caps connect them to
// closed contours. The edges are emitted as they come, nothing is stored.

// line caps and line joins
enum {
  cap_butt = 0,
  cap_round,
  cap_square
};

enum {
  join_miter = 0,
  join_round,
  join_bevel
};

// parameters of a stroke
typedef struct tag_stroke_type {
  fix_type     width;                       // width in user units, in pixel for a non scaling stroke
  fix_type     miter;                       // miter limit
  fix_type     offset;                      // dash offset
  fix_type     dash[SVG_CFG_MAX_DASHES];    // dash and gap lengths
  std::uint8_t dashes;                      // number of dash lengths, 0 for a solid stroke
  std::uint8_t cap;                         // line cap
  std::uint8_t join;                        // line join
  bool         fixed;                       // non scaling stroke
} stroke_type;


class tracer
{
  raster&       ras_;       // rasterizer which takes the edges
  matrix_type   m_;         // user space to device space
  point_type    first_;     // first point of the subpath in device space
  point_type    cur_;       // actual point in device space
  point_type    sfirst_;    // first point of the subpath in stroke space
  point_type    scur_;      // actual point in stroke space
  bool          device_;    // the stroke space is the device space: fills and non scaling strokes
  bool          sub_;       // the subpath has a segment
#ifdef SVG_SUPPORT_GRADIENT
  bool          measure_;   // the geometry is not rendered, its bounding box in user space is measured
  std::int32_t  box_[4];    // bounding box: left, top, right, bottom
#endif
#ifdef SVG_SUPPORT_STROKE
  bool          stroke_;    // true: the outline of a stroke is traced, false: a fill
  bool          fresh_;     // the subpath is begun by a move and not finished
  bool          dot_;       // the subpath has a segment without length
  bool          body_;      // the outline has a segment
  bool          smooth_;    // the end of the outline is inside of a curve
  std::uint8_t  cap_;       // line cap
  std::uint8_t  join_;      // line join
  std::int32_t  l_[4];      // device offset of a unit normal: x = l0 * nx + l2 * ny, y = l1 * nx + l3 * ny
  std::int32_t  radius_;    // upper bound of the device offset, 26.6 format
  std::int32_t  reach_;     // upper bound of the distance of the outline to the path, 26.6 format
  std::int64_t  half_;      // half stroke width in stroke space
  std::int64_t  limit_;     // square of the miter limit, 16.16 format
  std::int32_t  cap_s_;     // rotation step of a round cap, sine and cosine
  std::int32_t  cap_c_;
  std::uint32_t cap_n_;     // number of steps of a round cap
  point_type    pen_;       // end of the outline in device space
  point_type    pn_;        // normal of the last segment of the outline
  point_type    po_;        // device offset of the last segment
  std::int64_t  pl_;        // length of the last segment in stroke space
  point_type    head_;      // start of the outline in device space
  point_type    hn_;        // normal of the first segment of the outline
  point_type    ho_;        // device offset of the first segment
  std::int64_t  hl_;        // length of the first segment in stroke space
#ifdef SVG_SUPPORT_DASH
  std::int32_t  dash_[SVG_CFG_MAX_DASHES];    // dash and gap lengths in stroke space
  std::int64_t  period_;    // length of the dash pattern
  std::int64_t  phase_;     // start of the path inside of the dash pattern
  std::int64_t  left_;      // rest of the actual dash or gap
  std::uint8_t  dashes_;    // number of dash lengths, 0 for a solid stroke
  std::uint8_t  index_;     // actual dash length
  bool          on_;        // true inside of a dash, false inside of a gap
#endif
#endif


  /**
   * Get a point of the stroke space
   * \param x X coordinate in user space
   * \param y Y coordinate in user space
   * \return Point in stroke space
   */
  inline point_type space(fix_type x, fix_type y) const
  {
    const point_type p = { x, y };
    return device_ ? matrix::map(m_, x, y) : p;
  }


  /**
   * Get a vector of the stroke space
   * \param x X component in user space
   * \param y Y component in user space
   * \return Vector in stroke space
   */
  inline point_type vector(fix_type x, fix_type y) const
  {
    const point_type p = { x, y };
    return device_ ? matrix::vector(m_, x, y) : p;
  }


  /**
   * Get the size of a vector of the stroke space in device space
   * \param v Vector in stroke space
   * \return Upper bound of the length in 26.6 format
   */
  inline std::int32_t size(const point_type& v) const
  {
    const point_type d = device_ ? v : matrix::vector(m_, v.x, v.y);
    return abs32(d.x) + abs32(d.y);
  }


#ifdef SVG_SUPPORT_STROKE

  /**
   * Get the unit normal and the length of a segment
   * \param dx Direction of the segment in stroke space, scaled by 2^scale
   * \param dy Direction of the segment
   * \param scale Scale of the direction
   * \param n Unit normal on the left of the direction, 2.14 format
   * \param len Length of the segment in stroke space
   * \return False if the segment has no length
   */
  static bool normal(std::int64_t dx, std::int64_t dy, std::uint32_t scale, point_type& n, std::int64_t& len)
  {
    const std::int32_t b = static_cast<std::int32_t>(bits(static_cast<std::uint64_t>((dx < 0 ? -dx : dx) | (dy < 0 ? -dy : dy))));
    if (b == 0) {
      return false;
    }
    // 15 bit are the resolution of the normal, the square root is done in 32 bit
    const std::int32_t  vx = static_cast<std::int32_t>(b > 15 ? dx >> static_cast<std::uint32_t>(b - 15) : shl(dx, static_cast<std::uint32_t>(15 - b)));
    const std::int32_t  vy = static_cast<std::int32_t>(b > 15 ? dy >> static_cast<std::uint32_t>(b - 15) : shl(dy, static_cast<std::uint32_t>(15 - b)));
    // the components are down to -32768, so the sum of the squares needs all 32 bit
    const std::int32_t  l  = static_cast<std::int32_t>(isqrt(static_cast<std::uint32_t>(vx * vx) + static_cast<std::uint32_t>(vy * vy)));
    n.x = (-vy * 16384) / l;
    n.y = ( vx * 16384) / l;
    const std::int32_t s = b - 15 - static_cast<std::int32_t>(scale);
    len = s >= 0 ? shl(l, static_cast<std::uint32_t>(s)) : (s > -31 ? l >> static_cast<std::uint32_t>(-s) : 0);
    return true;
  }


  /**
   * Get the device offset of a vector of the unit circle in stroke space
   * \param x X component
   * \param y Y component
   * \param shift Fraction bits of the components: 14 or 30
   * \return Offset in device space, 26.6 format
   */
  inline point_type offset(std::int32_t x, std::int32_t y, std::uint32_t shift) const
  {
    const std::int64_t h = 1LL << (shift - 1U);
    const point_type o = { static_cast<std::int32_t>((static_cast<std::int64_t>(l_[0]) * x + static_cast<std::int64_t>(l_[2]) * y + h) >> shift),
                           static_cast<std::int32_t>((static_cast<std::int64_t>(l_[1]) * x + static_cast<std::int64_t>(l_[3]) * y + h) >> shift) };
    return o;
  }


  /**
   * Add an edge of the outline, relative to a point
   * \param v Point in device space
   * \param a Start of the edge, relative to the point
   * \param b End of the edge, relative to the point
   * \param forward True for an edge from a to b, false for an edge from b to a
   */
  inline void link(const point_type& v, const point_type& a, const point_type& b, bool forward)
  {
    const point_type p = { v.x + a.x, v.y + a.y };
    const point_type q = { v.x + b.x, v.y + b.y };
    if (forward) {
      ras_.edge(p, q);
    }
    else {
      ras_.edge(q, p);
    }
  }


  /**
   * Add the arc of a round join or cap: the outline from offset a to offset b around a point
   * \param v Center in device space
   * \param a Start of the arc, device offset of the unit vector u
   * \param b End of the arc, device offset of the rotated unit vector
   * \param ux Unit vector of the start in stroke space, 2.30 format
   * \param uy Unit vector of the start
   * \param s Rotation of one step, sine in 2.30 format
   * \param c Rotation of one step, cosine
   * \param steps Number of steps to the end of the arc
   * \param forward Direction of the edges
   */
  void round(const point_type& v, point_type a, const point_type& b, std::int32_t ux, std::int32_t uy, std::int32_t s, std::int32_t c,
             std::uint32_t steps, bool forward)
  {
    for (; steps > 1U; --steps) {
      const std::int32_t x = static_cast<std::int32_t>((static_cast<std::int64_t>(ux) * c - static_cast<std::int64_t>(uy) * s + (UNIT >> 1U)) >> 30U);
      uy = static_cast<std::int32_t>((static_cast<std::int64_t>(ux) * s + static_cast<std::int64_t>(uy) * c + (UNIT >> 1U)) >> 30U);
      ux = x;
      const point_type o = offset(ux, uy, 30U);
      link(v, a, o, forward);
      a = o;
    }
    link(v, a, b, forward);
  }


  /**
   * Add the join of two segments of the outline
   * \param v Vertex of the join in device space
   * \param n1 Normal of the segment which ends at the vertex
   * \param o1 Device offset of this segment
   * \param len1 Length of this segment in stroke space
   * \param n2 Normal of the segment which starts at the vertex
   * \param o2 Device offset of this segment
   * \param len2 Length of this segment in stroke space
   * \param smooth True if the vertex is inside of a curve: the outer side is round
   */
  void join(const point_type& v, const point_type& n1, const point_type& o1, std::int64_t len1,
            const point_type& n2, const point_type& o2, std::int64_t len2, bool smooth)
  {
    // sine and cosine of the turn in 4.28 format
    const std::int32_t cross = n1.x * n2.y - n1.y * n2.x;
    const std::int32_t dot   = n1.x * n2.x + n1.y * n2.y;
    // the left side is the outer side of a turn to the right
    const bool left = cross < 0;
    const point_type a  = { left ? o1.x : -o1.x, left ? o1.y : -o1.y };     // outer side
    const point_type b  = { left ? o2.x : -o2.x, left ? o2.y : -o2.y };
    const point_type ia = { -a.x, -a.y };                                   // inner side
    const point_type ib = { -b.x, -b.y };
    const point_type z  = { 0, 0 };

    // inner side: the sides of the two segments cross each other
    const std::int64_t chord = (half_ * (abs32(n2.x - n1.x) + abs32(n2.y - n1.y))) >> 14U;
    if ((chord <= len1) && (chord <= len2)) {
      // both segments cover the triangle between the vertex and their ends, so the direct way is exact
      link(v, ia, ib, !left);
    }
    else {
      // short segments, as in a tight curve: the sides are connected through the vertex and the triangle, which the
      // normal sweeps by its turn, is added in the same direction. There's no hole in any case
      link(v, ia, z, !left);
      link(v, z, ib, !left);
      link(v, ia, z, !left);
      link(v, z, ib, !left);
      link(v, ib, ia, !left);
    }

    // outer side
    // the arc is within the flatness if (1 - cos) * radius <= 4 * flatness
    const bool flat = static_cast<std::int64_t>((1L << 28U) - dot) * radius_ <= (static_cast<std::int64_t>(4 * SVG_CFG_FLATNESS) << 28U);
    if (!flat && (smooth || (join_ == join_round))) {
      const std::uint32_t turn = math::polar(dot, cross, nullptr);
      const std::int64_t  phi  = static_cast<std::int32_t>(turn);
      const std::uint32_t n    = math::arc_steps(static_cast<std::uint64_t>(phi < 0 ? -phi : phi), radius_);
      std::int32_t s, c;
      math::sincos(static_cast<std::uint32_t>(phi / static_cast<std::int64_t>(n)), s, c);
      round(v, a, b, (left ? n1.x : -n1.x) * 65536, (left ? n1.y : -n1.y) * 65536, s, c, n, left);
    }
    else if (!flat && !smooth && (join_ == join_miter) && (limit_ * ((1LL << 28U) + dot) >= (2LL << 44U))) {
      // the tip of the miter is (n1 + n2) / (1 + cos)
      const std::int64_t d  = (1LL << 28U) + dot;
      const std::int32_t mx = static_cast<std::int32_t>(shl(n1.x + n2.x, 28U) / d);
      const std::int32_t my = static_cast<std::int32_t>(shl(n1.y + n2.y, 28U) / d);
      const point_type   t  = offset(left ? mx : -mx, left ? my : -my, 14U);
      link(v, a, t, left);
      link(v, t, b, left);
    }
    else {
      link(v, a, b, left);
    }
  }


  /**
   * Add a cap of the outline
   * \param v End point of the outline in device space
   * \param n Normal of the segment at the end
   * \param o Device offset of the segment
   * \param start True for the cap at the start, false for the cap at the end of the outline
   */
  void cap(const point_type& v, const point_type& n, const point_type& o, bool start)
  {
    // the cap runs from the right side to the left side at the start, from the left to the right at the end
    const point_type a = { start ? -o.x : o.x, start ? -o.y : o.y };
    const point_type b = { -a.x, -a.y };
    if (cap_ == cap_round) {
      round(v, a, b, (start ? -n.x : n.x) * 65536, (start ? -n.y : n.y) * 65536, cap_s_, cap_c_, cap_n_, true);
    }
    else if (cap_ == cap_square) {
      // the tangent out of the outline is the normal turned by 90 degree
      const point_type t  = offset(start ? -n.y : n.y, start ? n.x : -n.x, 14U);
      const point_type at = { a.x + t.x, a.y + t.y };
      const point_type bt = { b.x + t.x, b.y + t.y };
      link(v, a, at, true);
      link(v, at, bt, true);
      link(v, bt, b, true);
    }
    else {
      link(v, a, b, true);
    }
  }


  /**
   * Start an outline
   * \param p Start point in device space
   * \param n Normal of the direction at the start
   */
  inline void start(const point_type& p, const point_type& n)
  {
    pen_  = head_ = p;
    hn_   = n;
    body_ = false;
  }


  /**
   * Add a segment to the outline
   * \param p End of the segment in device space
   * \param n Normal of the segment
   * \param len Length of the segment in stroke space
   * \param smooth True if the end of the segment is inside of a curve
   */
  void segment(const point_type& p, const point_type& n, std::int64_t len, bool smooth)
  {
    const point_type o = offset(n.x, n.y, 14U);
    if (body_) {
      join(pen_, pn_, po_, pl_, n, o, len, smooth_);
    }
    else {
      hn_ = n;
      ho_ = o;
      hl_ = len;
    }
    // the left side forward, the right side backward
    const point_type a = { pen_.x + o.x, pen_.y + o.y };
    const point_type b = { p.x + o.x, p.y + o.y };
    const point_type c = { p.x - o.x, p.y - o.y };
    const point_type d = { pen_.x - o.x, pen_.y - o.y };
    ras_.edge(a, b);
    ras_.edge(c, d);
    pen_    = p;
    pn_     = n;
    po_     = o;
    pl_     = len;
    smooth_ = smooth;
    body_   = true;
  }


  /**
   * End the outline
   * \param closed True to join the end with the start, false for caps
   * \param dot True to draw the caps of an outline without a segment
   */
  void stop(bool closed, bool dot)
  {
    if (body_) {
      if (closed) {
        join(head_, pn_, po_, pl_, hn_, ho_, hl_, false);
      }
      else {
        cap(head_, hn_, ho_, true);
        cap(pen_, pn_, po_, false);
      }
    }
    else if (dot && (cap_ != cap_butt)) {
      const point_type o = offset(hn_.x, hn_.y, 14U);
      cap(head_, hn_, o, true);
      cap(head_, hn_, o, false);
    }
    body_ = false;
  }


#ifdef SVG_SUPPORT_DASH

  /**
   * Go to the next dash or gap of the pattern
   */
  inline void next()
  {
    index_ = static_cast<std::uint8_t>(index_ + 1U < dashes_ ? index_ + 1U : 0U);
    left_  = dash_[index_];
    on_    = !on_;
  }


  /**
   * Skip a length of the path in the dash pattern, nothing is drawn
   * \param len Length in stroke space
   */
  void skip(std::int64_t len)
  {
    // the pattern repeats
    len %= period_;
    while (len > 0) {
      if (len < left_) {
        left_ -= len;
        return;
      }
      len -= left_;
      next();
    }
  }


  /**
   * Get the part of a segment which may be visible
   * \param a Start of the segment in device space
   * \param b End of the segment in device space
   * \param len Length of the segment in stroke space
   * \param from Start of the part, 0 to len
   * \param to End of the part, below from if nothing is visible
   */
  void visible(const point_type& a, const point_type& b, std::int64_t len, std::int64_t& from, std::int64_t& to) const
  {
    std::int32_t box[4];
    ras_.window(box);
    from = 0;
    to   = len;
    for (std::uint32_t i = 0U; i < 2U; ++i) {
      const std::int64_t lo = static_cast<std::int64_t>(box[i]) - reach_;
      const std::int64_t hi = static_cast<std::int64_t>(box[i + 2U]) + reach_;
      const std::int64_t s  = i ? a.y : a.x;
      const std::int64_t d  = (i ? b.y : b.x) - s;
      if (d == 0) {
        if ((s < lo) || (s > hi)) {
          to = -1;
        }
        continue;
      }
      // positions where the segment enters and leaves the range
      const std::int64_t t0 = ((d > 0 ? lo : hi) - s) * len / d;
      const std::int64_t t1 = ((d > 0 ? hi : lo) - s) * len / d + 1;
      from = t0 > from ? t0 : from;
      to   = t1 < to ? t1 : to;
    }
  }


  /**
   * Add a segment of the path to the dashes
   * \param p End of the segment in device space
   * \param n Normal of the segment
   * \param len Length of the segment in stroke space
   * \param smooth True if the end of the segment is inside of a curve
   */
  void dash(const point_type& p, const point_type& n, std::int64_t len, bool smooth)
  {
    const point_type a = cur_;
    std::int64_t from, to;
    visible(a, p, len, from, to);
    if (from >= to) {
      from = to = len;
    }
    std::int64_t pos = 0;
    while (pos < len) {
      if ((pos < from) || (pos >= to)) {
        // a part which is not visible is skipped without its dashes
        const std::int64_t to_pos = pos < from ? from : len;
        stop(false, false);
        skip(to_pos - pos);
        pos = to_pos;
        if (on_) {
          start(at(a, p, pos, len), n);
        }
        continue;
      }
      const std::int64_t take = left_ < to - pos ? left_ : to - pos;
      pos   += take;
      left_ -= take;
      if (on_ && take) {
        segment(at(a, p, pos, len), n, take, smooth && (pos == len));
      }
      if (left_ == 0) {
        // end of the dash or of the gap
        if (on_) {
          stop(false, true);
        }
        next();
        if (on_) {
          start(at(a, p, pos, len), n);
        }
      }
    }
  }


  /**
   * Get a point of a segment
   * \param a Start of the segment in device space
   * \param b End of the segment in device space
   * \param pos Position of the point, 0 to len
   * \param len Length of the segment
   * \return Point in device space
   */
  static inline point_type at(const point_type& a, const point_type& b, std::int64_t pos, std::int64_t len)
  {
    const point_type p = { a.x + static_cast<std::int32_t>((static_cast<std::int64_t>(b.x) - a.x) * pos / len),
                           a.y + static_cast<std::int32_t>((static_cast<std::int64_t>(b.y) - a.y) * pos / len) };
    return pos >= len ? b : p;
  }

#endif  // SVG_SUPPORT_DASH
#endif  // SVG_SUPPORT_STROKE


#ifdef SVG_SUPPORT_STROKE

  /**
   * Enter the subpath of a stroke with its first direction
   * \param n Normal of the direction
   */
  inline void enter(const point_type& n)
  {
    if (!sub_) {
      sub_ = true;
      start(cur_, n);
#ifdef SVG_SUPPORT_DASH
      if (dashes_) {
        index_ = 0U;
        left_  = dash_[0];
        on_    = true;
        skip(phase_);
      }
#endif
    }
  }


  /**
   * Set the tangent of the path at the actual point, where a curve starts or ends.
   * The chords of a curve differ from its tangents at the ends by half a step, but the caps and the
   * joins at the ends of a curve are made with the true direction of the path
   * \param dx Direction of the path in stroke space, any scale
   * \param dy Direction of the path
   * \param first True at the start of a curve, false at its end
   */
  void tangent(std::int64_t dx, std::int64_t dy, bool first)
  {
    point_type   n;
    std::int64_t len;
    if (!stroke_ || !normal(dx, dy, 0U, n, len)) {
      return;
    }
    if (first) {
      enter(n);
    }
#ifdef SVG_SUPPORT_DASH
    if (dashes_ && !on_) {
      return;
    }
#endif
    if (!sub_) {
      return;
    }
    // the direction of the outline turns without a segment: a join to the curve is round, a join to the path is a corner
    const point_type o = offset(n.x, n.y, 14U);
    if (body_) {
      join(pen_, pn_, po_, pl_, n, o, 0, first ? smooth_ : true);
    }
    else {
      hn_ = n;
      ho_ = o;
      hl_ = 0;
    }
    pn_     = n;
    po_     = o;
    pl_     = 0;
    smooth_ = first;
    body_   = true;
  }

#endif  // SVG_SUPPORT_STROKE


  /**
   * Take the next vertex of the subpath
   * \param s Vertex in stroke space
   * \param dx Direction of the segment to the vertex in stroke space, scaled by 2^scale
   * \param dy Direction of the segment
   * \param scale Scale of the direction
   * \param smooth True if the vertex is inside of a curve, false if it is a corner of the path
   */
  void vertex(const point_type& s, std::int64_t dx, std::int64_t dy, std::uint32_t scale, bool smooth)
  {
#ifdef SVG_SUPPORT_GRADIENT
    if (measure_) {
      // both ends of the segment are inside of the box
      const point_type* p = &scur_;
      for (std::uint32_t i = 0U; i < 2U; ++i, p = &s) {
        box_[0] = p->x < box_[0] ? p->x : box_[0];
        box_[1] = p->y < box_[1] ? p->y : box_[1];
        box_[2] = p->x > box_[2] ? p->x : box_[2];
        box_[3] = p->y > box_[3] ? p->y : box_[3];
      }
      scur_ = s;
      return;
    }
#endif
    const point_type p = device_ ? s : matrix::map(m_, s.x, s.y);
#ifdef SVG_SUPPORT_STROKE
    if (stroke_) {
      point_type   n;
      std::int64_t len;
      if (!normal(dx, dy, scale, n, len)) {
        dot_ = true;
      }
      else {
        enter(n);
#ifdef SVG_SUPPORT_DASH
        if (dashes_) {
          dash(p, n, len, smooth);
        }
        else
#endif
        {
          segment(p, n, len, smooth);
        }
      }
      cur_  = p;
      scur_ = s;
      return;
    }
#else
    (void)dx; (void)dy; (void)scale; (void)smooth;
#endif
    sub_ = true;
    ras_.edge(cur_, p);
    cur_  = p;
    scur_ = s;
  }


  /**
   * Finish the subpath
   * \param closed True if the subpath is closed by the path, false if it is open
   */
  void finish(bool closed)
  {
#ifdef SVG_SUPPORT_GRADIENT
    if (measure_) {
      scur_ = sfirst_;
      return;
    }
#endif
#ifdef SVG_SUPPORT_STROKE
    if (stroke_) {
      if (closed && sub_ && ((scur_.x != sfirst_.x) || (scur_.y != sfirst_.y))) {
        // the closing segment
        vertex(sfirst_, static_cast<std::int64_t>(sfirst_.x) - scur_.x, static_cast<std::int64_t>(sfirst_.y) - scur_.y, 0U, false);
      }
      if (sub_) {
#ifdef SVG_SUPPORT_DASH
        // the first and the last dash of a closed subpath are not joined
        stop(closed && !dashes_, false);
#else
        stop(closed, false);
#endif
      }
      else if (fresh_ && (dot_ || closed)) {
        // a subpath without length is a dot, if the cap is not butt: its direction is the x axis
        const point_type n = { 0, 16384 };
        start(cur_, n);
        stop(false, true);
      }
      dot_   = false;
      fresh_ = false;
    }
    else
#else
    (void)closed;
#endif
    if (sub_) {
      // a fill is always closed
      ras_.edge(cur_, first_);
    }
    // the next subpath starts at the first point, if it has no own
    cur_  = first_;
    scur_ = sfirst_;
    sub_  = false;
  }


  /**
   * Trace a cubic bezier curve from the actual point
   * \param p1 First control point in stroke space
   * \param p2 Second control point in stroke space
   * \param p3 End point in stroke space
   */
  void curve(const point_type& p1, const point_type& p2, const point_type& p3)
  {
    const point_type p0 = scur_;
    // second differences of the control points
    const std::int64_t ax = static_cast<std::int64_t>(p0.x) - 2 * static_cast<std::int64_t>(p1.x) + p2.x;
    const std::int64_t ay = static_cast<std::int64_t>(p0.y) - 2 * static_cast<std::int64_t>(p1.y) + p2.y;
    const std::int64_t bx = static_cast<std::int64_t>(p1.x) - 2 * static_cast<std::int64_t>(p2.x) + p3.x;
    const std::int64_t by = static_cast<std::int64_t>(p1.y) - 2 * static_cast<std::int64_t>(p2.y) + p3.y;

    // n = 2^k steps, the distance of the chords to the curve is 3/4 * dd / n^2 at most
    std::uint32_t k = 0U;
    if (!hidden(p0, p1, p2, p3)) {
      const point_type a = { sat(ax), sat(ay) };
      const point_type b = { sat(bx), sat(by) };
      const std::int32_t da = size(a);
      const std::int32_t db = size(b);
      k = (bits((3ULL * static_cast<std::uint32_t>(da > db ? da : db)) / (4U * SVG_CFG_FLATNESS)) + 1U) / 2U;
      k = k > 10U ? 10U : k;
    }

    // forward differences with 3 * k fraction bits, they are exact and end exactly at the end point
    const std::int64_t c1x = 3 * (static_cast<std::int64_t>(p1.x) - p0.x);
    const std::int64_t c1y = 3 * (static_cast<std::int64_t>(p1.y) - p0.y);
    const std::int64_t c3x = static_cast<std::int64_t>(p3.x) - p0.x - 3 * (static_cast<std::int64_t>(p2.x) - p1.x);
    const std::int64_t c3y = static_cast<std::int64_t>(p3.y) - p0.y - 3 * (static_cast<std::int64_t>(p2.y) - p1.y);
    std::int64_t d1x = shl(c1x, 2U * k) + shl(3 * ax, k) + c3x;
    std::int64_t d1y = shl(c1y, 2U * k) + shl(3 * ay, k) + c3y;
    std::int64_t d2x = shl(6 * ax, k) + 6 * c3x;
    std::int64_t d2y = shl(6 * ay, k) + 6 * c3y;
    std::int64_t x   = shl(p0.x, 3U * k);
    std::int64_t y   = shl(p0.y, 3U * k);
    const std::int64_t half = (1LL << (3U * k)) >> 1U;
#ifdef SVG_SUPPORT_STROKE
    // the tangents at the ends are the first control points which differ from the end points
    const point_type& t0 = ((p1.x != p0.x) || (p1.y != p0.y)) ? p1 : (((p2.x != p0.x) || (p2.y != p0.y)) ? p2 : p3);
    const point_type& t3 = ((p2.x != p3.x) || (p2.y != p3.y)) ? p2 : (((p1.x != p3.x) || (p1.y != p3.y)) ? p1 : p0);
    tangent(static_cast<std::int64_t>(t0.x) - p0.x, static_cast<std::int64_t>(t0.y) - p0.y, true);
#endif
    for (std::uint32_t i = (1U << k) - 1U; i; --i) {
      const std::int64_t dx = d1x, dy = d1y;
      x   += d1x;
      y   += d1y;
      d1x += d2x;
      d1y += d2y;
      d2x += 6 * c3x;
      d2y += 6 * c3y;
      const point_type p = { static_cast<std::int32_t>((x + half) >> (3U * k)), static_cast<std::int32_t>((y + half) >> (3U * k)) };
      // the difference is the chord with all its bits
      vertex(p, dx, dy, 3U * k, true);
    }
    vertex(p3, d1x, d1y, 3U * k, false);
#ifdef SVG_SUPPORT_STROKE
    tangent(static_cast<std::int64_t>(p3.x) - t3.x, static_cast<std::int64_t>(p3.y) - t3.y, false);
#endif
  }


  /**
   * Check if a curve is hidden, so it can be replaced by a line
   * \param p0 Control points in stroke space, the curve is inside of their bounding box
   * \param p1 Control point
   * \param p2 Control point
   * \param p3 Control point
   * \return True if the curve is hidden
   */
  inline bool hidden(const point_type& p0, const point_type& p1, const point_type& p2, const point_type& p3) const
  {
#ifdef SVG_SUPPORT_STROKE
    if (stroke_) {
      // the outline of a stroke has its own geometry
      return false;
    }
#endif
    if (!device_) {
      return false;
    }
    const std::int32_t x0 = p0.x < p1.x ? p0.x : p1.x, x1 = p0.x < p1.x ? p1.x : p0.x;
    const std::int32_t x2 = p2.x < p3.x ? p2.x : p3.x, x3 = p2.x < p3.x ? p3.x : p2.x;
    const std::int32_t y0 = p0.y < p1.y ? p0.y : p1.y, y1 = p0.y < p1.y ? p1.y : p0.y;
    const std::int32_t y2 = p2.y < p3.y ? p2.y : p3.y, y3 = p2.y < p3.y ? p3.y : p2.y;
    return ras_.hidden(x0 < x2 ? x0 : x2, y0 < y2 ? y0 : y2, x1 > x3 ? x1 : x3, y1 > y3 ? y1 : y3);
  }


  /**
   * Trace an elliptical arc from the actual point: center + u * cos(angle) + v * sin(angle)
   * \param c Center in stroke space
   * \param u First axis of the ellipse in stroke space
   * \param v Second axis of the ellipse in stroke space
   * \param start Binary angle of the actual point
   * \param sweep Angle of the arc as binary angle, negative for the other direction
   * \param end End point in stroke space, the arc ends exactly here
   */
  void arc(const point_type& c, const point_type& u, const point_type& v, std::uint32_t start, std::int64_t sweep, const point_type& end)
  {
    const std::int32_t  ru = size(u);
    const std::int32_t  rv = size(v);
#ifdef SVG_SUPPORT_STROKE
    // the outer side of a stroke has a bigger radius
    const std::int32_t  r  = (ru > rv ? ru : rv) + (stroke_ ? radius_ : 0);
#else
    const std::int32_t  r  = ru > rv ? ru : rv;
#endif
    const std::int64_t  n  = math::arc_steps(static_cast<std::uint64_t>(sweep < 0 ? -sweep : sweep), r);
    std::int32_t ss, sc, rs, rc;
    math::sincos(start, ss, sc);
    math::sincos(static_cast<std::uint32_t>(sweep / n), rs, rc);
#ifdef SVG_SUPPORT_STROKE
    // the tangent is the derivative of the ellipse in the direction of the arc
    const std::int64_t dir = sweep < 0 ? -1 : 1;
    tangent(dir * (static_cast<std::int64_t>(v.x) * sc - static_cast<std::int64_t>(u.x) * ss),
            dir * (static_cast<std::int64_t>(v.y) * sc - static_cast<std::int64_t>(u.y) * ss), true);
#endif
    for (std::int64_t i = n; i; --i) {
      // rotate the unit vector by one step
      const std::int32_t nc = static_cast<std::int32_t>((static_cast<std::int64_t>(sc) * rc - static_cast<std::int64_t>(ss) * rs + (UNIT >> 1U)) >> 30U);
      const std::int32_t ns = static_cast<std::int32_t>((static_cast<std::int64_t>(sc) * rs + static_cast<std::int64_t>(ss) * rc + (UNIT >> 1U)) >> 30U);
      // the chord with all its bits is the direction
      const std::int64_t dx = static_cast<std::int64_t>(u.x) * (nc - sc) + static_cast<std::int64_t>(v.x) * (ns - ss);
      const std::int64_t dy = static_cast<std::int64_t>(u.y) * (nc - sc) + static_cast<std::int64_t>(v.y) * (ns - ss);
      sc = nc;
      ss = ns;
      if (i == 1) {
        vertex(end, dx, dy, 30U, false);
      }
      else {
        const point_type p = { sat(c.x + ((static_cast<std::int64_t>(u.x) * sc + static_cast<std::int64_t>(v.x) * ss + (UNIT >> 1U)) >> 30U)),
                               sat(c.y + ((static_cast<std::int64_t>(u.y) * sc + static_cast<std::int64_t>(v.y) * ss + (UNIT >> 1U)) >> 30U)) };
        vertex(p, dx, dy, 30U, true);
      }
    }
#ifdef SVG_SUPPORT_STROKE
    tangent(dir * (static_cast<std::int64_t>(v.x) * sc - static_cast<std::int64_t>(u.x) * ss),
            dir * (static_cast<std::int64_t>(v.y) * sc - static_cast<std::int64_t>(u.y) * ss), false);
#endif
  }


  /**
   * Trace a part of an axis aligned ellipse from the actual point
   * \param cx Center in user space
   * \param cy Center in user space
   * \param rx X radius
   * \param ry Y radius
   * \param start Binary angle of the actual point
   * \param quarters Number of quarters of the ellipse
   * \param x End point in user space
   * \param y End point in user space
   */
  void turn(fix_type cx, fix_type cy, fix_type rx, fix_type ry, std::uint32_t start, std::uint32_t quarters, fix_type x, fix_type y)
  {
    arc(space(cx, cy), vector(rx, 0), vector(0, ry), start, static_cast<std::int64_t>(quarters) << 30U, space(x, y));
  }

public:

  /**
   * ctor
   * \param ras Rasterizer which takes the edges
   */
  explicit tracer(raster& ras)
    : ras_(ras)
    , m_()
    , first_()
    , cur_()
    , sfirst_()
    , scur_()
    , device_(true)
    , sub_(false)
#ifdef SVG_SUPPORT_GRADIENT
    , measure_(false)
    , box_()
#endif
#ifdef SVG_SUPPORT_STROKE
    , stroke_(false)
    , fresh_(false)
    , dot_(false)
    , body_(false)
    , smooth_(false)
    , cap_(cap_butt)
    , join_(join_miter)
    , l_()
    , radius_(0)
    , reach_(0)
    , half_(0)
    , limit_(0)
    , cap_s_(0)
    , cap_c_(0)
    , cap_n_(1U)
    , pen_()
    , pn_()
    , po_()
    , pl_(0)
    , head_()
    , hn_()
    , ho_()
    , hl_(0)
#ifdef SVG_SUPPORT_DASH
    , dash_()
    , period_(0)
    , phase_(0)
    , left_(0)
    , dashes_(0U)
    , index_(0U)
    , on_(false)
#endif
#endif
  { }


  /**
   * Begin the geometry of a fill
   * \param m Matrix of the user space
   */
  void begin(const matrix_type& m)
  {
    m_      = m;
    device_ = true;
    sub_    = false;
#ifdef SVG_SUPPORT_GRADIENT
    measure_ = false;
#endif
#ifdef SVG_SUPPORT_STROKE
    stroke_ = false;
#endif
    first_  = cur_ = sfirst_ = scur_ = space(0, 0);
  }


#ifdef SVG_SUPPORT_GRADIENT

  /**
   * Begin the geometry to measure its bounding box, nothing is rendered
   * \param m Matrix of the user space, it gives the steps of the curves
   */
  void measure(const matrix_type& m)
  {
    begin(m);
    device_  = false;
    measure_ = true;
    box_[0]  = box_[1] = FIX_MAX;
    box_[2]  = box_[3] = -FIX_MAX;
    sfirst_  = scur_ = space(0, 0);
  }


  /**
   * Get the measured bounding box
   * \return Left, top, right and bottom in user space, right is below left if the geometry is empty
   */
  inline const std::int32_t* box() const
  {
    return box_;
  }

#endif


#ifdef SVG_SUPPORT_STROKE

  /**
   * Begin the geometry of a stroke
   * \param m Matrix of the user space
   * \param stroke Parameters of the stroke, the width is > 0
   */
  void begin(const matrix_type& m, const stroke_type& stroke)
  {
    m_      = m;
    device_ = stroke.fixed;
    sub_    = false;
#ifdef SVG_SUPPORT_GRADIENT
    measure_ = false;
#endif
    stroke_ = true;
    fresh_  = false;
    dot_    = false;
    body_   = false;
    cap_    = stroke.cap;
    join_   = stroke.join;
    first_  = cur_ = matrix::map(m_, 0, 0);
    sfirst_ = scur_ = space(0, 0);

    // the device offsets of the unit normals (1, 0) and (0, 1)
    const fix_type half = stroke.width / 2;
    const point_type ox = matrix::vector(m_, half, 0);
    const point_type oy = matrix::vector(m_, 0, half);
    l_[0] = device_ ? half >> 10U : ox.x;
    l_[1] = device_ ? 0 : ox.y;
    l_[2] = device_ ? 0 : oy.x;
    l_[3] = device_ ? half >> 10U : oy.y;
    half_ = device_ ? half >> 10U : half;
    const std::int32_t rx = abs32(l_[0]) + abs32(l_[1]);
    const std::int32_t ry = abs32(l_[2]) + abs32(l_[3]);
    radius_ = rx > ry ? rx : ry;

    // the miter limit is 1 at least, the stroke reaches the tip of a miter or the corner of a square cap
    const fix_type limit = stroke.miter < FIX_ONE ? FIX_ONE : (stroke.miter > 100 * FIX_ONE ? 100 * FIX_ONE : stroke.miter);
    limit_ = fix_mul(limit, limit);
    const std::int64_t reach = (static_cast<std::int64_t>(radius_) * (join_ == join_miter ? (limit < 2 * FIX_ONE ? 2 * FIX_ONE : limit) : 2 * FIX_ONE)) >> 16U;
    reach_ = device(reach + 64);

    // a round cap is a half turn
    cap_n_ = math::arc_steps(0x80000000U, radius_);
    math::sincos(0U - 0x80000000U / cap_n_, cap_s_, cap_c_);

#ifdef SVG_SUPPORT_DASH
    // an odd number of dash lengths is repeated to get an even number
    dashes_ = stroke.dashes;
    period_ = 0;
    for (std::uint32_t i = 0U; i < dashes_; ++i) {
      dash_[i] = device_ ? stroke.dash[i] >> 10U : stroke.dash[i];
      period_ += dash_[i];
      if (dash_[i] < 0) {
        // not a valid pattern
        dashes_ = 0U;
      }
    }
    period_ *= (dashes_ & 1U) ? 2 : 1;
    if (!dashed(m_, stroke)) {
      dashes_ = 0U;
    }
    else {
      phase_ = (device_ ? stroke.offset >> 10U : stroke.offset) % period_;
      phase_ = phase_ < 0 ? phase_ + period_ : phase_;
    }
#endif
  }


  /**
   * Check if a stroke is drawn with dashes: the dash pattern needs a length of one pixel at least,
   * a shorter pattern is drawn as solid stroke, which also limits the number of dashes
   * \param m Matrix of the user space
   * \param stroke Parameters of the stroke
   * \return True if the stroke is dashed
   */
  static bool dashed(const matrix_type& m, const stroke_type& stroke)
  {
    std::int64_t period = 0;
    for (std::uint32_t i = 0U; i < stroke.dashes; ++i) {
      period += stroke.dash[i];
    }
    if (stroke.fixed) {
      return period >= FIX_ONE;
    }
    const point_type x = matrix::vector(m, sat(period), 0);
    const point_type y = matrix::vector(m, 0, sat(period));
    return (abs32(x.x) + abs32(x.y) >= 64) || (abs32(y.x) + abs32(y.y) >= 64);
  }

#endif  // SVG_SUPPORT_STROKE


  /**
   * End the geometry
   */
  inline void end()
  {
    finish(false);
  }


  /**
   * Begin a new subpath
   * \param x Start point in user space
   * \param y Start point in user space
   */
  void move_to(fix_type x, fix_type y)
  {
    finish(false);
    sfirst_ = scur_ = space(x, y);
    first_  = cur_  = device_ ? scur_ : matrix::map(m_, x, y);
#ifdef SVG_SUPPORT_STROKE
    fresh_  = true;
#endif
  }


  /**
   * Line from the actual point
   * \param x End point in user space
   * \param y End point in user space
   */
  void line_to(fix_type x, fix_type y)
  {
    const point_type s = space(x, y);
    vertex(s, static_cast<std::int64_t>(s.x) - scur_.x, static_cast<std::int64_t>(s.y) - scur_.y, 0U, false);
  }


  /**
   * Cubic bezier curve from the actual point
   * \param x1 First control point in user space
   * \param y1 First control point
   * \param x2 Second control point in user space
   * \param y2 Second control point
   * \param x End point in user space
   * \param y End point
   */
  void cubic_to(fix_type x1, fix_type y1, fix_type x2, fix_type y2, fix_type x, fix_type y)
  {
    curve(space(x1, y1), space(x2, y2), space(x, y));
  }


  /**
   * Quadratic bezier curve from the actual point
   * \param x1 Control point in user space
   * \param y1 Control point
   * \param x End point in user space
   * \param y End point
   */
  void quad_to(fix_type x1, fix_type y1, fix_type x, fix_type y)
  {
    // the same curve as cubic: the control points are at 2/3 of the way to the control point
    const point_type q  = space(x1, y1);
    const point_type p3 = space(x, y);
    const point_type p1 = { static_cast<std::int32_t>((scur_.x + 2 * static_cast<std::int64_t>(q.x) + 1) / 3),
                            static_cast<std::int32_t>((scur_.y + 2 * static_cast<std::int64_t>(q.y) + 1) / 3) };
    const point_type p2 = { static_cast<std::int32_t>((p3.x + 2 * static_cast<std::int64_t>(q.x) + 1) / 3),
                            static_cast<std::int32_t>((p3.y + 2 * static_cast<std::int64_t>(q.y) + 1) / 3) };
    curve(p1, p2, p3);
  }


  /**
   * Elliptical arc of a path
   * \param x0 Actual point in user space
   * \param y0 Actual point
   * \param rx X radius
   * \param ry Y radius
   * \param rotation Rotation of the ellipse as binary angle
   * \param large True for the large arc
   * \param sweep True for the positive angle direction
   * \param x End point in user space
   * \param y End point
   */
  void arc_to(fix_type x0, fix_type y0, fix_type rx, fix_type ry, std::uint32_t rotation, bool large, bool sweep, fix_type x, fix_type y)
  {
#ifdef SVG_SUPPORT_ARC
    rx = abs32(rx);
    ry = abs32(ry);
    if ((x0 == x) && (y0 == y)) {
      // no arc at all
      return;
    }
    if ((rx == 0) || (ry == 0)) {
      line_to(x, y);
      return;
    }
    // half of the chord in the unrotated ellipse
    std::int32_t rs, rc;
    math::sincos(rotation, rs, rc);
    const std::int64_t hx = (static_cast<std::int64_t>(x0) - x) / 2;
    const std::int64_t hy = (static_cast<std::int64_t>(y0) - y) / 2;
    const std::int64_t px = ( rc * hx + rs * hy) >> 30U;
    const std::int64_t py = (-rs * hx + rc * hy) >> 30U;
    // the ellipse scaled to the unit circle: angle and half length of the chord, 2.30 format
    std::int64_t len;
    const std::uint32_t alpha = math::polar(shl(px, 30U) / rx, shl(py, 30U) / ry, &len);
    std::int64_t  dist  = 0;              // distance of the center to the chord
    std::uint32_t beta  = 0x40000000U;    // half of the angle of the small arc
    if (len >= UNIT) {
      // the radii are too small for the chord, they are scaled up to an ellipse with the chord as diameter
      const std::int64_t limit = static_cast<std::int64_t>(FIX_MAX) << 30U;
      rx = len > limit / rx ? FIX_MAX : static_cast<fix_type>((rx * len) >> 30U);
      ry = len > limit / ry ? FIX_MAX : static_cast<fix_type>((ry * len) >> 30U);
    }
    else {
      dist = math::isqrt64(static_cast<std::uint64_t>((1LL << 60U) - len * len));
      beta = math::polar(dist, len, nullptr);
    }
    // the center is on the left or on the right of the chord
    const bool left = large != sweep;
    std::int32_t as, ac;
    math::sincos(alpha, as, ac);
    const std::int64_t ux = ((left ? dist : -dist) * as) >> 30U;
    const std::int64_t uy = ((left ? -dist : dist) * ac) >> 30U;
    const std::int64_t ex = (rx * ux) >> 30U;
    const std::int64_t ey = (ry * uy) >> 30U;
    const fix_type cx = sat(((rc * ex - rs * ey) >> 30U) + (static_cast<std::int64_t>(x0) + x) / 2);
    const fix_type cy = sat(((rs * ex + rc * ey) >> 30U) + (static_cast<std::int64_t>(y0) + y) / 2);
    // angles of the start point and of the arc
    const std::uint32_t start = left ? alpha + 0x40000000U - beta : alpha - 0x40000000U + beta;
    std::int64_t angle = left ? 2LL * beta : -2LL * beta;
    if (!sweep && (angle > 0)) {
      angle -= 1LL << 32U;
    }
    else if (sweep && (angle < 0)) {
      angle += 1LL << 32U;
    }
    arc(space(cx, cy),
        vector(static_cast<fix_type>((static_cast<std::int64_t>(rx) * rc) >> 30U), static_cast<fix_type>((static_cast<std::int64_t>(rx) * rs) >> 30U)),
        vector(static_cast<fix_type>((static_cast<std::int64_t>(ry) * -rs) >> 30U), static_cast<fix_type>((static_cast<std::int64_t>(ry) * rc) >> 30U)),
        start, angle, space(x, y));
#else
    (void)x0; (void)y0; (void)rx; (void)ry; (void)rotation; (void)large; (void)sweep;
    line_to(x, y);
#endif
  }


  /**
   * Close the subpath
   */
  inline void close()
  {
    finish(true);
  }


  /**
   * Rectangle with optional round corners as closed subpath
   * \param x Left in user space
   * \param y Top in user space
   * \param w Width, > 0
   * \param h Height, > 0
   * \param rx X radius of the corners, 0 to w / 2
   * \param ry Y radius of the corners, 0 to h / 2
   */
  void rect(fix_type x, fix_type y, fix_type w, fix_type h, fix_type rx, fix_type ry)
  {
    const fix_type r = fix_add(x, w);
    const fix_type b = fix_add(y, h);
    if ((rx <= 0) || (ry <= 0)) {
      move_to(x, y);
      line_to(r, y);
      line_to(r, b);
      line_to(x, b);
    }
    else {
      // the centers of the corners
      const fix_type xl = fix_add(x, rx), xr = fix_sub(r, rx);
      const fix_type yt = fix_add(y, ry), yb = fix_sub(b, ry);
      move_to(xl, y);
      line_to(xr, y);
      turn(xr, yt, rx, ry, 0xC0000000U, 1U, r, yt);
      line_to(r, yb);
      turn(xr, yb, rx, ry, 0x00000000U, 1U, xr, b);
      line_to(xl, b);
      turn(xl, yb, rx, ry, 0x40000000U, 1U, x, yb);
      line_to(x, yt);
      turn(xl, yt, rx, ry, 0x80000000U, 1U, xl, y);
    }
    close();
  }


  /**
   * Ellipse as closed subpath
   * \param cx Center in user space
   * \param cy Center in user space
   * \param rx X radius, > 0
   * \param ry Y radius, > 0
   */
  void ellipse(fix_type cx, fix_type cy, fix_type rx, fix_type ry)
  {
    const fix_type x = fix_add(cx, rx);
    move_to(x, cy);
    turn(cx, cy, rx, ry, 0U, 4U, x, cy);
    close();
  }
};


///////////////////////////////////////////////////////////////////////////////
// X M L
//
// Pull tokenizer for the tags and attributes of a document. The document is
// not copied and not modified, names and values are slices of it. Text,
// comments, processing instructions, CDATA and the document type are skipped,
// entities are not expanded. Any input is accepted, the tokenizer always
// makes progress and never reads beyond the end

// a part of the document
typedef struct tag_slice_type {
  const char* begin;
  const char* end;
} slice_type;


/**
 * Check a character for white space
 * \param c Character
 * \return True for space, tab, line feed and carriage return
 */
inline bool is_space(char c)
{
  return (c == ' ') || (c == '\t') || (c == '\n') || (c == '\r');
}


/**
 * Check a character for a digit
 * \param c Character
 * \return True for 0 to 9
 */
inline bool is_digit(char c)
{
  return (c >= '0') && (c <= '9');
}


/**
 * Compare a slice with a text
 * \param s Slice
 * \param text Text, zero terminated
 * \return True if the slice is the text
 */
inline bool equal(const slice_type& s, const char* text)
{
  const char* p = s.begin;
  for (; (p < s.end) && *text; ++p, ++text) {
    if (*p != *text) {
      return false;
    }
  }
  return (p == s.end) && !*text;
}


/**
 * Compare two slices
 * \param a Slice
 * \param b Slice
 * \return True if the slices have the same content
 */
inline bool equal(const slice_type& a, const slice_type& b)
{
  if (a.end - a.begin != b.end - b.begin) {
    return false;
  }
  for (const char* p = a.begin, * q = b.begin; p < a.end; ++p, ++q) {
    if (*p != *q) {
      return false;
    }
  }
  return true;
}


/**
 * Remove the white space at both ends of a slice
 * \param s Slice
 * \return Slice without leading and trailing white space
 */
inline slice_type trim(slice_type s)
{
  while ((s.begin < s.end) && is_space(*s.begin)) {
    ++s.begin;
  }
  while ((s.begin < s.end) && is_space(s.end[-1])) {
    --s.end;
  }
  return s;
}


class xml
{
  const char* pos_;     // actual position
  const char* end_;     // end of the document
  const char* tag_;     // start of the last tag
  budget&     work_;    // work limit, a unit is a byte of the document
  bool        inside_;  // inside of a start tag, the attributes are not read completely
  bool        empty_;   // the last start tag was an empty element tag


  /**
   * Check the text at the actual position
   * \param text Text, zero terminated
   * \return True if the document goes on with the text
   */
  inline bool match(const char* text) const
  {
    const char* p = pos_;
    for (; *text; ++p, ++text) {
      if ((p >= end_) || (*p != *text)) {
        return false;
      }
    }
    return true;
  }


  /**
   * Skip all up to the end of a text
   * \param text Text, zero terminated
   */
  inline void behind(const char* text)
  {
    for (; pos_ < end_; ++pos_) {
      if (match(text)) {
        while (*text++) {
          ++pos_;
        }
        return;
      }
    }
  }


  /**
   * Skip a declaration like the document type, it may have quoted strings and an internal subset in brackets
   */
  void declaration()
  {
    std::uint32_t depth = 0U;
    char          quote = 0;
    for (; pos_ < end_; ++pos_) {
      const char c = *pos_;
      if (quote) {
        quote = c == quote ? 0 : quote;
      }
      else if ((c == '"') || (c == '\'')) {
        quote = c;
      }
      else if (c == '[') {
        ++depth;
      }
      else if (c == ']') {
        depth -= depth ? 1U : 0U;
      }
      else if ((c == '>') && !depth) {
        ++pos_;
        return;
      }
    }
  }


  /**
   * Charge the read bytes to the work limit
   * \param from Position before the bytes were read
   * \return True if the limit is not reached, at the limit the document is at its end
   */
  inline bool charge(const char* from)
  {
    if (!work_.spend(static_cast<std::uint32_t>(pos_ - from) + 1U)) {
      pos_    = end_;
      inside_ = false;
      return false;
    }
    return true;
  }

public:

  // tokens
  enum {
    tag_open = 0,   // start tag or empty element tag, its attributes follow
    tag_close,      // end tag
    tag_end         // end of the document
  };


  /**
   * ctor
   * \param work Work limit
   */
  explicit xml(budget& work)
    : pos_(nullptr)
    , end_(nullptr)
    , tag_(nullptr)
    , work_(work)
    , inside_(false)
    , empty_(false)
  { }


  /**
   * Set the document or a part of it
   * \param begin Start, the position is set to it
   * \param end End
   */
  inline void set(const char* begin, const char* end)
  {
    pos_    = begin;
    end_    = begin ? end : nullptr;
    tag_    = begin;
    inside_ = false;
    empty_  = false;
  }


  /**
   * Get the position: the start of the last tag, or behind the last tag if it is read completely
   * \return Position
   */
  inline const char* tell() const
  {
    return inside_ ? tag_ : pos_;
  }


  /**
   * Get the start of the last tag
   * \return Position of the '<' of the tag
   */
  inline const char* tag() const
  {
    return tag_;
  }


  /**
   * Set the position
   * \param pos Position inside of the document, outside of a tag
   */
  inline void seek(const char* pos)
  {
    pos_    = pos;
    inside_ = false;
    empty_  = false;
  }


  /**
   * Get the next tag
   * \param name Name of the element
   * \return tag_open, tag_close or tag_end
   */
  int next(slice_type& name)
  {
    slice_type a, v;
    while (inside_ && attr(a, v)) {
      // the rest of the last start tag is skipped
    }
    for (;;) {
      const char* from = pos_;
      while ((pos_ < end_) && (*pos_ != '<')) {
        ++pos_;
      }
      tag_ = pos_;
      if ((end_ - pos_ < 2) || !charge(from)) {
        pos_ = end_;
        return tag_end;
      }
      ++pos_;
      if (*pos_ == '!') {
        if (match("!--")) {
          pos_ += 3;
          behind("-->");
        }
        else if (match("![CDATA[")) {
          behind("]]>");
        }
        else {
          declaration();
        }
      }
      else if (*pos_ == '?') {
        behind("?>");
      }
      else {
        const bool close = *pos_ == '/';
        pos_ += close ? 1 : 0;
        name.begin = pos_;
        while ((pos_ < end_) && !is_space(*pos_) && (*pos_ != '/') && (*pos_ != '>') && (*pos_ != '<')) {
          ++pos_;
        }
        name.end = pos_;
        if (close) {
          // an end tag has no attributes
          while ((pos_ < end_) && (*pos_ != '>') && (*pos_ != '<')) {
            ++pos_;
          }
          pos_ += ((pos_ < end_) && (*pos_ == '>')) ? 1 : 0;
          (void)charge(tag_);
          return tag_close;
        }
        if (name.begin < name.end) {
          inside_ = true;
          empty_  = false;
          (void)charge(tag_);
          return tag_open;
        }
        // a '<' without a name is text
      }
      (void)charge(tag_);
    }
  }


  /**
   * Get the next attribute of the last start tag
   * \param name Name of the attribute
   * \param value Value of the attribute without its quotes, empty if the attribute has no value
   * \return True if there's an attribute, false at the end of the tag
   */
  bool attr(slice_type& name, slice_type& value)
  {
    const char* from = pos_;
    while (inside_) {
      while ((pos_ < end_) && is_space(*pos_)) {
        ++pos_;
      }
      if ((pos_ >= end_) || (*pos_ == '<')) {
        // the tag is not closed
        inside_ = false;
      }
      else if (*pos_ == '>') {
        ++pos_;
        inside_ = false;
      }
      else if (*pos_ == '/') {
        ++pos_;
        if ((pos_ < end_) && (*pos_ == '>')) {
          ++pos_;
          inside_ = false;
          empty_  = true;
        }
      }
      else {
        name.begin = pos_;
        while ((pos_ < end_) && !is_space(*pos_) && (*pos_ != '=') && (*pos_ != '>') && (*pos_ != '/') && (*pos_ != '<')) {
          ++pos_;
        }
        name.end = pos_;
        while ((pos_ < end_) && is_space(*pos_)) {
          ++pos_;
        }
        value.begin = value.end = pos_;
        if ((pos_ < end_) && (*pos_ == '=')) {
          ++pos_;
          while ((pos_ < end_) && is_space(*pos_)) {
            ++pos_;
          }
          const char quote = (pos_ < end_) && ((*pos_ == '"') || (*pos_ == '\'')) ? *pos_++ : 0;
          value.begin = pos_;
          while ((pos_ < end_) && (quote ? (*pos_ != quote) : (!is_space(*pos_) && (*pos_ != '>')))) {
            ++pos_;
          }
          value.end = pos_;
          pos_ += (quote && (pos_ < end_)) ? 1 : 0;
        }
        return charge(from);
      }
    }
    (void)charge(from);
    return false;
  }


  /**
   * Check if the last start tag was an empty element tag, valid after all attributes are read
   * \return True if the element has no content and no end tag
   */
  inline bool empty() const
  {
    return empty_;
  }


  /**
   * Skip the content of the element of the last start tag, the position is behind its end tag
   */
  void skip()
  {
    slice_type name, value;
    while (inside_ && attr(name, value)) {
    }
    std::uint32_t depth = empty_ ? 0U : 1U;
    while (depth) {
      const int token = next(name);
      if (token == tag_end) {
        return;
      }
      if (token == tag_close) {
        --depth;
      }
      else {
        while (attr(name, value)) {
        }
        depth += empty_ ? 0U : 1U;
      }
    }
  }
};


///////////////////////////////////////////////////////////////////////////////
// V A L U E S
//
// Parsers for the values of attributes. All parsers take the actual position
// and the end of the value, the position is moved behind the parsed part.
// A parser which fails doesn't move the position

struct parse
{
  /**
   * Skip white space
   * \param p Position
   * \param end End of the value
   */
  static void space(const char*& p, const char* end)
  {
    while ((p < end) && is_space(*p)) {
      ++p;
    }
  }


  /**
   * Skip the separator of a list: white space with one optional comma
   * \param p Position
   * \param end End of the value
   */
  static void separator(const char*& p, const char* end)
  {
    space(p, end);
    if ((p < end) && (*p == ',')) {
      ++p;
      space(p, end);
    }
  }


  /**
   * Parse a number
   * \param p Position
   * \param end End of the value
   * \param value Number in 16.16 format, saturated
   * \return True if there's a number
   */
  static bool number(const char*& p, const char* end, fix_type& value)
  {
    // 2^32 / 10^i
    static const std::uint32_t TENTH[9] = { 429496729U, 42949672U, 4294967U, 429496U, 42949U, 4294U, 429U, 42U, 4U };
    const char* s = p;
    const bool negative = (s < end) && (*s == '-');
    s += ((s < end) && ((*s == '-') || (*s == '+'))) ? 1 : 0;
    // the number in 32.32 format
    std::uint64_t v = 0U;
    bool digits = false;
    for (; (s < end) && is_digit(*s); ++s) {
      v = v < (100000ULL << 32U) ? v * 10U + (static_cast<std::uint64_t>(*s - '0') << 32U) : v;
      digits = true;
    }
    if ((s < end) && (*s == '.')) {
      const char* f = s + 1;
      for (std::uint32_t i = 0U; (f < end) && is_digit(*f); ++f, ++i) {
        v += i < 9U ? static_cast<std::uint32_t>(*f - '0') * TENTH[i] : 0U;
        digits = true;
      }
      s = digits ? f : s;
    }
    if (!digits) {
      return false;
    }
    if ((s < end) && ((*s == 'e') || (*s == 'E'))) {
      const char* e = s + 1;
      const bool down = (e < end) && (*e == '-');
      e += ((e < end) && ((*e == '-') || (*e == '+'))) ? 1 : 0;
      if ((e < end) && is_digit(*e)) {
        // an exponent, not a unit like em
        std::uint32_t exp = 0U;
        for (; (e < end) && is_digit(*e); ++e) {
          exp = exp < 100U ? exp * 10U + static_cast<std::uint32_t>(*e - '0') : exp;
        }
        for (; exp && v; --exp) {
          if (down) {
            v = (v + 5U) / 10U;
          }
          else if (v < (1ULL << 59U)) {
            v *= 10U;
          }
        }
        s = e;
      }
    }
    const std::int64_t r = static_cast<std::int64_t>((v + 0x8000U) >> 16U);
    value = sat(negative ? -r : r);
    p     = s;
    return true;
  }


  /**
   * Parse a list of numbers
   * \param p Position
   * \param end End of the value
   * \param values Numbers in 16.16 format
   * \param count Maximum number of numbers
   * \return Number of numbers
   */
  static std::uint32_t numbers(const char*& p, const char* end, fix_type* values, std::uint32_t count)
  {
    std::uint32_t n = 0U;
    for (; n < count; ++n) {
      const char* s = p;
      if (n) {
        separator(s, end);
      }
      else {
        space(s, end);
      }
      if (!number(s, end, values[n])) {
        break;
      }
      p = s;
    }
    return n;
  }


  /**
   * Parse a length with an optional unit
   * \param p Position
   * \param end End of the value
   * \param value Length in pixel, 16.16 format, or the percentage
   * \param percent True if the length is a percentage
   * \return True if there's a length
   */
  static bool length(const char*& p, const char* end, fix_type& value, bool& percent)
  {
    space(p, end);
    if (!number(p, end, value)) {
      return false;
    }
    percent = (p < end) && (*p == '%');
#ifdef SVG_SUPPORT_UNITS
    if (end - p >= 2) {
      // units per inch in 16.16 format, 0 for pixel
      const slice_type unit = { p, p + 2 };
      const fix_type per = equal(unit, "pt") ? 72 * FIX_ONE : (equal(unit, "pc") ? 6 * FIX_ONE : (equal(unit, "mm") ? 1664614 :
                          (equal(unit, "cm") ? 166461 : (equal(unit, "in") ? FIX_ONE : 0))));
      if (per) {
        value = sat(static_cast<std::int64_t>(value) * (SVG_CFG_DPI * FIX_ONE) / per);
      }
    }
#endif
    return true;
  }


  /**
   * Compare a slice with a keyword without case
   * \param s Slice
   * \param keyword Keyword in lower case, zero terminated
   * \return Negative, 0 or positive if the slice is before, equal to or behind the keyword
   */
  static std::int32_t compare(const slice_type& s, const char* keyword)
  {
    const char* p = s.begin;
    for (; (p < s.end) && *keyword; ++p, ++keyword) {
      const char c = ((*p >= 'A') && (*p <= 'Z')) ? static_cast<char>(*p + ('a' - 'A')) : *p;
      if (c != *keyword) {
        return c < *keyword ? -1 : 1;
      }
    }
    return p < s.end ? 1 : (*keyword ? -1 : 0);
  }


  // color keyword
  typedef struct tag_keyword_type {
    const char*   name;
    std::uint32_t color;
  } keyword_type;


  /**
   * Parse a color
   * \param s Value of the color: #rgb, #rrggbb, rgb(r, g, b) with integers or percentages, or a keyword
   * \param color Opaque color in ARGB format
   * \return True if the value is a color
   */
  static bool color(slice_type s, color_type& color)
  {
    // keywords in alphabetical order
    static const keyword_type KEYWORD[] = {
#ifdef SVG_SUPPORT_COLOR_NAMES
      { "aliceblue", 0xF0F8FFU }, { "antiquewhite", 0xFAEBD7U }, { "aqua", 0x00FFFFU }, { "aquamarine", 0x7FFFD4U },
      { "azure", 0xF0FFFFU }, { "beige", 0xF5F5DCU }, { "bisque", 0xFFE4C4U }, { "black", 0x000000U },
      { "blanchedalmond", 0xFFEBCDU }, { "blue", 0x0000FFU }, { "blueviolet", 0x8A2BE2U }, { "brown", 0xA52A2AU },
      { "burlywood", 0xDEB887U }, { "cadetblue", 0x5F9EA0U }, { "chartreuse", 0x7FFF00U }, { "chocolate", 0xD2691EU },
      { "coral", 0xFF7F50U }, { "cornflowerblue", 0x6495EDU }, { "cornsilk", 0xFFF8DCU }, { "crimson", 0xDC143CU },
      { "cyan", 0x00FFFFU }, { "darkblue", 0x00008BU }, { "darkcyan", 0x008B8BU }, { "darkgoldenrod", 0xB8860BU },
      { "darkgray", 0xA9A9A9U }, { "darkgreen", 0x006400U }, { "darkgrey", 0xA9A9A9U }, { "darkkhaki", 0xBDB76BU },
      { "darkmagenta", 0x8B008BU }, { "darkolivegreen", 0x556B2FU }, { "darkorange", 0xFF8C00U }, { "darkorchid", 0x9932CCU },
      { "darkred", 0x8B0000U }, { "darksalmon", 0xE9967AU }, { "darkseagreen", 0x8FBC8FU }, { "darkslateblue", 0x483D8BU },
      { "darkslategray", 0x2F4F4FU }, { "darkslategrey", 0x2F4F4FU }, { "darkturquoise", 0x00CED1U }, { "darkviolet", 0x9400D3U },
      { "deeppink", 0xFF1493U }, { "deepskyblue", 0x00BFFFU }, { "dimgray", 0x696969U }, { "dimgrey", 0x696969U },
      { "dodgerblue", 0x1E90FFU }, { "firebrick", 0xB22222U }, { "floralwhite", 0xFFFAF0U }, { "forestgreen", 0x228B22U },
      { "fuchsia", 0xFF00FFU }, { "gainsboro", 0xDCDCDCU }, { "ghostwhite", 0xF8F8FFU }, { "gold", 0xFFD700U },
      { "goldenrod", 0xDAA520U }, { "gray", 0x808080U }, { "green", 0x008000U }, { "greenyellow", 0xADFF2FU },
      { "grey", 0x808080U }, { "honeydew", 0xF0FFF0U }, { "hotpink", 0xFF69B4U }, { "indianred", 0xCD5C5CU },
      { "indigo", 0x4B0082U }, { "ivory", 0xFFFFF0U }, { "khaki", 0xF0E68CU }, { "lavender", 0xE6E6FAU },
      { "lavenderblush", 0xFFF0F5U }, { "lawngreen", 0x7CFC00U }, { "lemonchiffon", 0xFFFACDU }, { "lightblue", 0xADD8E6U },
      { "lightcoral", 0xF08080U }, { "lightcyan", 0xE0FFFFU }, { "lightgoldenrodyellow", 0xFAFAD2U }, { "lightgray", 0xD3D3D3U },
      { "lightgreen", 0x90EE90U }, { "lightgrey", 0xD3D3D3U }, { "lightpink", 0xFFB6C1U }, { "lightsalmon", 0xFFA07AU },
      { "lightseagreen", 0x20B2AAU }, { "lightskyblue", 0x87CEFAU }, { "lightslategray", 0x778899U }, { "lightslategrey", 0x778899U },
      { "lightsteelblue", 0xB0C4DEU }, { "lightyellow", 0xFFFFE0U }, { "lime", 0x00FF00U }, { "limegreen", 0x32CD32U },
      { "linen", 0xFAF0E6U }, { "magenta", 0xFF00FFU }, { "maroon", 0x800000U }, { "mediumaquamarine", 0x66CDAAU },
      { "mediumblue", 0x0000CDU }, { "mediumorchid", 0xBA55D3U }, { "mediumpurple", 0x9370DBU }, { "mediumseagreen", 0x3CB371U },
      { "mediumslateblue", 0x7B68EEU }, { "mediumspringgreen", 0x00FA9AU }, { "mediumturquoise", 0x48D1CCU }, { "mediumvioletred", 0xC71585U },
      { "midnightblue", 0x191970U }, { "mintcream", 0xF5FFFAU }, { "mistyrose", 0xFFE4E1U }, { "moccasin", 0xFFE4B5U },
      { "navajowhite", 0xFFDEADU }, { "navy", 0x000080U }, { "oldlace", 0xFDF5E6U }, { "olive", 0x808000U },
      { "olivedrab", 0x6B8E23U }, { "orange", 0xFFA500U }, { "orangered", 0xFF4500U }, { "orchid", 0xDA70D6U },
      { "palegoldenrod", 0xEEE8AAU }, { "palegreen", 0x98FB98U }, { "paleturquoise", 0xAFEEEEU }, { "palevioletred", 0xDB7093U },
      { "papayawhip", 0xFFEFD5U }, { "peachpuff", 0xFFDAB9U }, { "peru", 0xCD853FU }, { "pink", 0xFFC0CBU },
      { "plum", 0xDDA0DDU }, { "powderblue", 0xB0E0E6U }, { "purple", 0x800080U }, { "red", 0xFF0000U },
      { "rosybrown", 0xBC8F8FU }, { "royalblue", 0x4169E1U }, { "saddlebrown", 0x8B4513U }, { "salmon", 0xFA8072U },
      { "sandybrown", 0xF4A460U }, { "seagreen", 0x2E8B57U }, { "seashell", 0xFFF5EEU }, { "sienna", 0xA0522DU },
      { "silver", 0xC0C0C0U }, { "skyblue", 0x87CEEBU }, { "slateblue", 0x6A5ACDU }, { "slategray", 0x708090U },
      { "slategrey", 0x708090U }, { "snow", 0xFFFAFAU }, { "springgreen", 0x00FF7FU }, { "steelblue", 0x4682B4U },
      { "tan", 0xD2B48CU }, { "teal", 0x008080U }, { "thistle", 0xD8BFD8U }, { "tomato", 0xFF6347U },
      { "turquoise", 0x40E0D0U }, { "violet", 0xEE82EEU }, { "wheat", 0xF5DEB3U }, { "white", 0xFFFFFFU },
      { "whitesmoke", 0xF5F5F5U }, { "yellow", 0xFFFF00U }, { "yellowgreen", 0x9ACD32U }
#else
      { "aqua", 0x00FFFFU }, { "black", 0x000000U }, { "blue", 0x0000FFU }, { "fuchsia", 0xFF00FFU },
      { "gray", 0x808080U }, { "green", 0x008000U }, { "lime", 0x00FF00U }, { "maroon", 0x800000U },
      { "navy", 0x000080U }, { "olive", 0x808000U }, { "purple", 0x800080U }, { "red", 0xFF0000U },
      { "silver", 0xC0C0C0U }, { "teal", 0x008080U }, { "white", 0xFFFFFFU }, { "yellow", 0xFFFF00U }
#endif
    };

    s = trim(s);
    if (s.begin >= s.end) {
      return false;
    }
    if (*s.begin == '#') {
      // 3 or 6 hex digits
      std::uint32_t v = 0U;
      const std::size_t n = static_cast<std::size_t>(s.end - s.begin) - 1U;
      if ((n != 3U) && (n != 6U)) {
        return false;
      }
      for (const char* p = s.begin + 1; p < s.end; ++p) {
        const char c = *p;
        const std::uint32_t d = is_digit(c) ? static_cast<std::uint32_t>(c - '0')
                              : (((c >= 'a') && (c <= 'f')) ? static_cast<std::uint32_t>(c - 'a') + 10U
                              : (((c >= 'A') && (c <= 'F')) ? static_cast<std::uint32_t>(c - 'A') + 10U : 16U));
        if (d > 15U) {
          return false;
        }
        // a digit of the short form is doubled
        v = n == 3U ? (v << 8U) | (d * 17U) : (v << 4U) | d;
      }
      color = 0xFF000000U | v;
      return true;
    }
    const slice_type func = { s.begin, s.end - s.begin >= 4 ? s.begin + 4 : s.end };
    if (compare(func, "rgb(") == 0) {
      const char* p = s.begin + 4;
      std::uint32_t v = 0U;
      for (std::uint32_t i = 0U; i < 3U; ++i) {
        fix_type c;
        if (i) {
          separator(p, s.end);
        }
        else {
          space(p, s.end);
        }
        if (!number(p, s.end, c)) {
          return false;
        }
        if ((p < s.end) && (*p == '%')) {
          // 100% is 255
          ++p;
          c = fix_mul(c, 167117);
        }
        c = c < 0 ? 0 : (c > 255 * FIX_ONE ? 255 * FIX_ONE : c);
        v = (v << 8U) | static_cast<std::uint32_t>((c + FIX_ONE / 2) >> 16U);
      }
      space(p, s.end);
      if ((p + 1 != s.end) || (*p != ')')) {
        return false;
      }
      color = 0xFF000000U | v;
      return true;
    }
    // binary search of the keyword
    std::uint32_t lo = 0U, hi = sizeof(KEYWORD) / sizeof(KEYWORD[0]);
    while (lo < hi) {
      const std::uint32_t mid = (lo + hi) / 2U;
      const std::int32_t  c   = compare(s, KEYWORD[mid].name);
      if (c == 0) {
        color = 0xFF000000U | KEYWORD[mid].color;
        return true;
      }
      if (c < 0) {
        hi = mid;
      }
      else {
        lo = mid + 1U;
      }
    }
    return false;
  }


  /**
   * Parse a list of transformations and apply it to a matrix
   * \param s Value: matrix(), translate(), scale(), rotate(), skewX() and skewY()
   * \param m Matrix, not changed if the value is not valid
   * \return True if the value is valid
   */
  static bool transform(slice_type s, matrix_type& m)
  {
    matrix_type t = m;
    const char* p = s.begin;
    for (;;) {
      separator(p, s.end);
      if (p >= s.end) {
        m = t;
        return true;
      }
      slice_type name = { p, p };
      while ((p < s.end) && (*p != '(') && !is_space(*p)) {
        ++p;
      }
      name.end = p;
      space(p, s.end);
      if ((p >= s.end) || (*p != '(')) {
        return false;
      }
      ++p;
      fix_type v[6];
      const std::uint32_t n = numbers(p, s.end, v, 6U);
      space(p, s.end);
      if ((p >= s.end) || (*p != ')')) {
        return false;
      }
      ++p;
      if (equal(name, "matrix") && (n == 6U)) {
        matrix::multiply(t, v[0], v[1], v[2], v[3], 16, v[4], v[5]);
      }
      else if (equal(name, "translate") && ((n == 1U) || (n == 2U))) {
        matrix::translate(t, v[0], n == 2U ? v[1] : 0);
      }
      else if (equal(name, "scale") && ((n == 1U) || (n == 2U))) {
        matrix::scale(t, v[0], n == 2U ? v[1] : v[0]);
      }
      else if (equal(name, "rotate") && ((n == 1U) || (n == 3U))) {
        // rotation around a point
        if (n == 3U) {
          matrix::translate(t, v[1], v[2]);
        }
        matrix::rotate(t, angle(v[0]));
        if (n == 3U) {
          matrix::translate(t, -v[1], -v[2]);
        }
      }
      else if ((equal(name, "skewX") || equal(name, "skewY")) && (n == 1U)) {
        matrix::skew(t, angle(v[0]), name.end[-1] == 'Y');
      }
      else {
        return false;
      }
    }
  }


  /**
   * Parse path data and trace it
   * \param s Path data
   * \param t Tracer
   * \return True if the path is valid, an invalid path is traced up to the error
   */
  static bool path(slice_type s, tracer& t)
  {
    const char* p = s.begin;
    fix_type x = 0, y = 0;          // actual point
    fix_type sx = 0, sy = 0;        // start of the subpath
    fix_type cx = 0, cy = 0;        // last control point
    char     cmd = 0, last = 0;
    for (;;) {
      separator(p, s.end);
      if (p >= s.end) {
        return true;
      }
      if (((*p >= 'A') && (*p <= 'Z')) || ((*p >= 'a') && (*p <= 'z'))) {
        cmd = *p++;
      }
      else if (cmd == 'M') {
        // more coordinates behind a move are lines
        cmd = 'L';
      }
      else if (cmd == 'm') {
        cmd = 'l';
      }
      else if ((cmd == 0) || (cmd == 'Z') || (cmd == 'z')) {
        return false;
      }
      if ((last == 0) && (cmd != 'M') && (cmd != 'm')) {
        // a path begins with a move
        return false;
      }
      const bool rel = cmd >= 'a';
      const char c   = rel ? static_cast<char>(cmd - ('a' - 'A')) : cmd;
      fix_type v[7];
      if (c == 'Z') {
        t.close();
        x = sx;
        y = sy;
      }
      else if (c == 'A') {
        // the flags are single digits which need no separator
        bool ok = numbers(p, s.end, v, 3U) == 3U;
        for (std::uint32_t i = 3U; ok && (i < 5U); ++i) {
          separator(p, s.end);
          ok   = (p < s.end) && ((*p == '0') || (*p == '1'));
          v[i] = ok ? *p++ - '0' : 0;
        }
        separator(p, s.end);
        if (!ok || (numbers(p, s.end, v + 5, 2U) != 2U)) {
          return false;
        }
        const fix_type ex = rel ? fix_add(x, v[5]) : v[5];
        const fix_type ey = rel ? fix_add(y, v[6]) : v[6];
        t.arc_to(x, y, v[0], v[1], angle(v[2]), v[3] != 0, v[4] != 0, ex, ey);
        x = ex;
        y = ey;
      }
      else {
        const std::uint32_t n = (c == 'M') || (c == 'L') || (c == 'T') ? 2U : ((c == 'H') || (c == 'V') ? 1U :
                                ((c == 'C') ? 6U : ((c == 'S') || (c == 'Q') ? 4U : 0U)));
        if ((n == 0U) || (numbers(p, s.end, v, n) != n)) {
          return false;
        }
        if (rel) {
          // relative to the actual point
          for (std::uint32_t i = 0U; i < n; ++i) {
            v[i] = fix_add(v[i], (c == 'V') || (i & 1U) ? y : x);
          }
        }
        // the reflection of the last control point, if the last command was a curve of the same kind
        const bool cubic = (last == 'C') || (last == 'S');
        const bool quad  = (last == 'Q') || (last == 'T');
        const fix_type rx = sat(2 * static_cast<std::int64_t>(x) - cx);
        const fix_type ry = sat(2 * static_cast<std::int64_t>(y) - cy);
        switch (c) {
          case 'M' :
            t.move_to(v[0], v[1]);
            sx = x = v[0];
            sy = y = v[1];
            break;
          case 'L' :
            t.line_to(v[0], v[1]);
            x = v[0];
            y = v[1];
            break;
          case 'H' :
            t.line_to(v[0], y);
            x = v[0];
            break;
          case 'V' :
            t.line_to(x, v[0]);
            y = v[0];
            break;
          case 'C' :
            t.cubic_to(v[0], v[1], v[2], v[3], v[4], v[5]);
            cx = v[2];
            cy = v[3];
            x  = v[4];
            y  = v[5];
            break;
          case 'S' :
            t.cubic_to(cubic ? rx : x, cubic ? ry : y, v[0], v[1], v[2], v[3]);
            cx = v[0];
            cy = v[1];
            x  = v[2];
            y  = v[3];
            break;
          case 'Q' :
            t.quad_to(v[0], v[1], v[2], v[3]);
            cx = v[0];
            cy = v[1];
            x  = v[2];
            y  = v[3];
            break;
          default :   // T
            cx = quad ? rx : x;
            cy = quad ? ry : y;
            t.quad_to(cx, cy, v[0], v[1]);
            x = v[0];
            y = v[1];
            break;
        }
      }
      last = c;
    }
  }


  /**
   * Parse a list of points and trace it as polyline
   * \param s List of points
   * \param t Tracer
   * \param close True to close the polyline to a polygon
   * \return True if the list is valid, an invalid list is traced up to the error
   */
  static bool points(slice_type s, tracer& t, bool close)
  {
    const char* p = s.begin;
    fix_type v[2];
    for (std::uint32_t n = 0U; ; n = 1U) {
      separator(p, s.end);
      if (p >= s.end) {
        break;
      }
      if (numbers(p, s.end, v, 2U) != 2U) {
        return false;
      }
      if (n) {
        t.line_to(v[0], v[1]);
      }
      else {
        t.move_to(v[0], v[1]);
      }
    }
    if (close) {
      t.close();
    }
    return true;
  }
};


///////////////////////////////////////////////////////////////////////////////
// D O C U M E N T
//
// Renders a document in document order without building a tree. The state of
// the open elements is a stack at the end of the RAM buffer, the rest of the
// buffer is the working memory of the rasterizer. References are resolved by
// a scan of the document, the positions of the last found ids are cached.

// elements
enum {
  el_other = 0,
  el_svg, el_g, el_a, el_switch, el_defs, el_use,
  el_path, el_rect, el_circle, el_ellipse, el_line, el_polyline, el_polygon,
  el_linear, el_radial, el_stop, el_solid
};

// attributes and properties
enum {
  at_other = 0,
  at_x, at_y, at_width, at_height, at_rx, at_ry,          // the order of the values of a shape: 0 to 5
  at_cx, at_cy, at_r, at_x1, at_y1, at_x2, at_y2,
  at_d, at_points, at_transform, at_href, at_style, at_viewbox, at_aspect,
  at_fill, at_fill_rule, at_fill_opacity,
  at_stroke, at_stroke_width, at_stroke_linecap, at_stroke_linejoin, at_stroke_miterlimit,
  at_stroke_dasharray, at_stroke_dashoffset, at_stroke_opacity,
  at_color, at_opacity, at_display, at_visibility, at_vector_effect,
  at_viewport_fill, at_viewport_fill_opacity,
  at_stop_color, at_stop_opacity, at_solid_color, at_solid_opacity, at_offset, at_units,
  at_features, at_extensions, at_formats, at_fonts, at_language
};

// name of an element or attribute
typedef struct tag_name_type {
  const char*  name;
  std::uint8_t id;
} name_type;


struct names
{
  /**
   * Get the id of a name
   * \param s Name
   * \param table Table of names
   * \param count Number of names of the table
   * \return Id of the name, 0 if the name is not in the table
   */
  static std::uint32_t lookup(const slice_type& s, const name_type* table, std::size_t count)
  {
    for (std::size_t i = 0U; i < count; ++i) {
      if (equal(s, table[i].name)) {
        return table[i].id;
      }
    }
    return 0U;
  }


  /**
   * Get the element of a tag name
   * \param name Tag name, the namespace prefix svg is accepted
   * \return Element, el_other if it is not known
   */
  static std::uint32_t element(slice_type name)
  {
    static const name_type NAME[] = {
      { "path", el_path }, { "g", el_g }, { "svg", el_svg }, { "defs", el_defs }, { "use", el_use }, { "a", el_a }, { "switch", el_switch },
#ifdef SVG_SUPPORT_SHAPES
      { "rect", el_rect }, { "circle", el_circle }, { "polygon", el_polygon }, { "line", el_line }, { "ellipse", el_ellipse },
      { "polyline", el_polyline },
#endif
#ifdef SVG_SUPPORT_GRADIENT
      { "stop", el_stop }, { "linearGradient", el_linear }, { "radialGradient", el_radial },
#endif
#ifdef SVG_SUPPORT_SOLID_COLOR
      { "solidColor", el_solid },
#endif
    };
    if ((name.end - name.begin > 4) && (name.begin[0] == 's') && (name.begin[1] == 'v') && (name.begin[2] == 'g') && (name.begin[3] == ':')) {
      name.begin += 4;
    }
    return lookup(name, NAME, sizeof(NAME) / sizeof(NAME[0]));
  }


  /**
   * Get the attribute or property of a name
   * \param name Name
   * \return Attribute, at_other if it is not known
   */
  static std::uint32_t attribute(const slice_type& name)
  {
    static const name_type NAME[] = {
      { "d", at_d }, { "fill", at_fill }, { "transform", at_transform }, { "x", at_x }, { "y", at_y }, { "width", at_width },
      { "height", at_height }, { "cx", at_cx }, { "cy", at_cy }, { "r", at_r }, { "points", at_points }, { "style", at_style },
      { "x1", at_x1 }, { "y1", at_y1 }, { "x2", at_x2 }, { "y2", at_y2 }, { "rx", at_rx }, { "ry", at_ry }, { "opacity", at_opacity },
      { "fill-rule", at_fill_rule }, { "fill-opacity", at_fill_opacity }, { "color", at_color }, { "display", at_display },
      { "visibility", at_visibility }, { "viewBox", at_viewbox }, { "preserveAspectRatio", at_aspect },
      { "viewport-fill", at_viewport_fill }, { "viewport-fill-opacity", at_viewport_fill_opacity },
#ifdef SVG_SUPPORT_STROKE
      { "stroke", at_stroke }, { "stroke-width", at_stroke_width }, { "stroke-linecap", at_stroke_linecap },
      { "stroke-linejoin", at_stroke_linejoin }, { "stroke-miterlimit", at_stroke_miterlimit },
      { "stroke-opacity", at_stroke_opacity }, { "vector-effect", at_vector_effect },
#endif
#ifdef SVG_SUPPORT_DASH
      { "stroke-dasharray", at_stroke_dasharray }, { "stroke-dashoffset", at_stroke_dashoffset },
#endif
#ifdef SVG_SUPPORT_USE
      { "xlink:href", at_href }, { "href", at_href },
#endif
#ifdef SVG_SUPPORT_GRADIENT
      { "offset", at_offset }, { "stop-color", at_stop_color }, { "stop-opacity", at_stop_opacity }, { "gradientUnits", at_units },
#endif
#ifdef SVG_SUPPORT_SOLID_COLOR
      { "solid-color", at_solid_color }, { "solid-opacity", at_solid_opacity },
#endif
#ifdef SVG_SUPPORT_CONDITIONAL
      { "requiredFeatures", at_features }, { "requiredExtensions", at_extensions }, { "requiredFormats", at_formats },
      { "requiredFonts", at_fonts }, { "systemLanguage", at_language },
#endif
    };
    return lookup(name, NAME, sizeof(NAME) / sizeof(NAME[0]));
  }
};


class document
{
  // paint of a fill or a stroke
  typedef struct tag_paint_type {
    color_type color;     // color, or the color which is used if the reference is not valid, alpha 0 for none
#ifdef SVG_SUPPORT_SERVER
    slice_type ref;       // id of the referenced paint server, begin is nullptr for a color
#endif
  } paint_type;

  // state of an element: the transformation and the inherited properties
  typedef struct tag_state_type {
    matrix_type  matrix;            // user space to device space
    paint_type   fill;
    color_type   color;             // value of currentColor
#ifdef SVG_SUPPORT_STROKE
    paint_type   stroke;
    fix_type     width;             // stroke width
    fix_type     miter;             // miter limit
#endif
#ifdef SVG_SUPPORT_DASH
    fix_type     dash_offset;
    slice_type   dash;              // value of the dash array, empty for a solid stroke
#endif
    const char*  element;           // start tag of the element, to detect a reference to itself
    const char*  resume;            // use element: position behind the element, where the rendering goes on. Else nullptr
    std::uint8_t fill_opacity;      // opacity of the fill, 0 to 255
    std::uint8_t opacity;           // product of the opacity of the element and of all its parents
    bool         evenodd;           // fill rule
    bool         fill_current;      // fill is currentColor, only while the attributes are read
    bool         none;              // display is none
    bool         hidden;            // visibility
    bool         select;            // switch element: only one child is rendered
    bool         chosen;            // switch element: a child is rendered
#ifdef SVG_SUPPORT_STROKE
    std::uint8_t stroke_opacity;    // opacity of the stroke, 0 to 255
    std::uint8_t cap;               // line cap
    std::uint8_t join;              // line join
    bool         stroke_current;    // stroke is currentColor, only while the attributes are read
    bool         fixed;             // non scaling stroke
#endif
  } state_type;

  // geometry of a shape
  typedef struct tag_shape_type {
    fix_type      v[6];             // x y width height rx ry, cx cy r, x1 y1 x2 y2: see the order of the attributes
    slice_type    data;             // path data or points
    std::uint32_t given;            // bit mask of the given values
    std::uint32_t kind;             // element
  } shape_type;

#ifdef SVG_SUPPORT_REFERENCE
  // cached position of an id
  typedef struct tag_entry_type {
    std::uint32_t hash;             // hash of the id, 0 if the entry is not used
    std::uint32_t pos;              // position of the start tag of the element in the document
  } entry_type;
#endif

  budget        work_;        // work limit
  painter       paint_;       // painter
  raster        ras_;         // rasterizer
  tracer        tr_;          // tracer
  xml           x_;           // tokenizer of the document
  const char*   doc_;         // document
  const char*   end_;
  const char*   body_;        // position behind the start tag of the root element, nullptr if it has no content
  std::uint8_t* low_;         // start of the free RAM buffer: working memory of the rasterizer
  std::uint8_t* high_;        // end of the RAM buffer: the states are stacked from here
#ifdef SVG_SUPPORT_REFERENCE
  entry_type*   cache_;       // cache of id positions, nullptr if there's no memory for it
#endif
#ifdef SVG_SUPPORT_GRADIENT
  color_type*   lut_;         // colors of a gradient, nullptr if not allocated
  const char*   lut_of_;      // gradient element of the colors
  color_type    lut_solid_;   // color to use instead of the gradient, if it has less than two stops
  std::uint32_t lut_stops_;   // number of stops of the gradient
#endif
  state_type    root_;        // state of the root element
  state_type*   top_;         // state of the innermost open element
  std::uint32_t depth_;       // number of states in the RAM buffer
  fix_type      width_;       // width  of the document in pixel, 0 if it has none
  fix_type      height_;      // height of the document in pixel, 0 if it has none
  fix_type      box_[4];      // viewBox: x, y, width, height
  std::uint8_t  align_x_;     // preserveAspectRatio: 0 min, 1 mid, 2 max
  std::uint8_t  align_y_;
  bool          has_box_;     // the document has a viewBox
  bool          stretch_;     // preserveAspectRatio is none
  bool          slice_;       // preserveAspectRatio is slice
  color_type    back_;        // viewport fill, alpha 0 for none
  rect_type     view_;        // viewport in device pixel
  result_type   result_;      // result of the rendering
#ifdef SVG_SUPPORT_NATIVE_SHAPES
  bool          native_;      // native shapes of the output are used
#endif
  std::uint16_t skipped_;     // number of elements which are left out


  ///////////////////////////////////////////////////////////////////////////////
  // V A L U E S

  /**
   * Parse a number
   * \param s Value
   * \param value Number in 16.16 format, a percentage is divided by 100
   * \return True if the value is a number
   */
  static bool scalar(const slice_type& s, fix_type& value)
  {
    const char* p = s.begin;
    fix_type v;
    parse::space(p, s.end);
    if (!parse::number(p, s.end, v)) {
      return false;
    }
    value = ((p < s.end) && (*p == '%')) ? v / 100 : v;
    return true;
  }


  /**
   * Parse an opacity
   * \param s Value
   * \param value Opacity, 0 to 255, not changed if the value is not valid
   */
  static void alpha(const slice_type& s, std::uint8_t& value)
  {
    fix_type v;
    if (scalar(s, v)) {
      v = v < 0 ? 0 : (v > FIX_ONE ? FIX_ONE : v);
      value = static_cast<std::uint8_t>((v * 255 + FIX_ONE / 2) >> 16U);
    }
  }


  /**
   * Parse a paint
   * \param p Paint, not changed if the value is not valid
   * \param current True if the paint, or the color behind a reference, is currentColor
   * \param s Value
   */
  static void paint(paint_type& p, bool& current, slice_type s)
  {
    s = trim(s);
    color_type c;
    if (equal(s, "inherit")) {
      return;
    }
    slice_type ref = { nullptr, nullptr };
    if ((s.end - s.begin >= 4) && (s.begin[0] == 'u') && (s.begin[1] == 'r') && (s.begin[2] == 'l') && (s.begin[3] == '(')) {
      // reference to a paint server with an optional color, if the reference is not valid
      const char* q = s.begin + 4;
      parse::space(q, s.end);
      q += ((q < s.end) && (*q == '#')) ? 1 : 0;
      ref.begin = q;
      while ((q < s.end) && (*q != ')')) {
        ++q;
      }
      ref.end = q;
      ref     = trim(ref);
      s.begin = q < s.end ? q + 1 : q;
      s       = trim(s);
      p.color = parse::color(s, c) ? c : 0U;
      current = equal(s, "currentColor");
    }
    else if (equal(s, "none")) {
      p.color = 0U;
      current = false;
    }
    else if (equal(s, "currentColor")) {
      current = true;
    }
    else if (parse::color(s, c)) {
      p.color = c;
      current = false;
    }
    else {
      return;
    }
#ifdef SVG_SUPPORT_SERVER
    p.ref = ref;
#else
    // without paint servers a reference is not valid, its color is used
    (void)ref;
#endif
  }


  /**
   * Get the number of a keyword
   * \param s Value
   * \param a Keyword 0
   * \param b Keyword 1
   * \param c Keyword 2
   * \param other Result if the value is none of the keywords
   * \return 0, 1, 2 or other
   */
  static inline std::uint8_t choice(const slice_type& s, const char* a, const char* b, const char* c, std::uint8_t other)
  {
    return equal(s, a) ? 0U : (equal(s, b) ? 1U : (equal(s, c) ? 2U : other));
  }


#ifdef SVG_SUPPORT_CONDITIONAL

  /**
   * Check a list of words for a word
   * \param s List, separated by white space or commas
   * \param word Word
   * \param prefix True if a word of the list may be longer, like en-US for en
   * \return True if the word is in the list
   */
  static bool listed(const slice_type& s, const char* word, bool prefix)
  {
    const char* p = s.begin;
    for (;;) {
      parse::separator(p, s.end);
      if (p >= s.end) {
        return false;
      }
      const char* w = word;
      while ((p < s.end) && *w && (*p == *w)) {
        ++p;
        ++w;
      }
      if (!*w && ((p >= s.end) || is_space(*p) || (*p == ',') || (prefix && (*p == '-')))) {
        return true;
      }
      while ((p < s.end) && !is_space(*p) && (*p != ',')) {
        ++p;
      }
    }
  }


  /**
   * Check a list of required features
   * \param s List of feature strings, separated by white space
   * \return True if the list is not empty and all features are supported
   */
  static bool features(const slice_type& s)
  {
    static const char* const BASE = "http://www.w3.org/Graphics/SVG/feature/1.2/#";
    static const char* const FEATURE[] = {
      "CoreAttribute", "Structure", "ConditionalProcessing", "ConditionalProcessingAttribute", "Shape", "PaintAttribute",
      "OpacityAttribute", "GraphicsAttribute", "Gradient", "SolidColor", "XlinkAttribute", "Hyperlinking"
    };
    const char* p = s.begin;
    bool any = false;
    for (;;) {
      parse::space(p, s.end);
      if (p >= s.end) {
        return any;
      }
      const char* base = BASE;
      while ((p < s.end) && *base && (*p == *base)) {
        ++p;
        ++base;
      }
      slice_type word = { p, p };
      while ((p < s.end) && !is_space(*p)) {
        ++p;
      }
      word.end = p;
      bool known = false;
      for (std::size_t i = 0U; !*base && (i < sizeof(FEATURE) / sizeof(FEATURE[0])); ++i) {
        known = known || equal(word, FEATURE[i]);
      }
      if (!known) {
        return false;
      }
      any = true;
    }
  }

#endif  // SVG_SUPPORT_CONDITIONAL


  /**
   * Set a property
   * \param st State of the element
   * \param parent State of the parent element, for the inherit value of not inherited properties
   * \param id Property
   * \param s Value
   * \return False if a condition of the element is not met: it is not rendered and not the choice of a switch
   */
  static bool property(state_type& st, const state_type& parent, std::uint32_t id, slice_type s)
  {
    s = trim(s);
    switch (id) {
      case at_fill :
        paint(st.fill, st.fill_current, s);
        break;
      case at_color :
        (void)parse::color(s, st.color);
        break;
      case at_fill_rule :
        st.evenodd = equal(s, "evenodd") ? true : (equal(s, "nonzero") ? false : st.evenodd);
        break;
      case at_fill_opacity :
        alpha(s, st.fill_opacity);
        break;
      case at_opacity : {
        // the opacity of a group is given to its content
        std::uint8_t a = 255U;
        alpha(s, a);
        st.opacity = static_cast<std::uint8_t>((parent.opacity * a + 127U) / 255U);
        break;
      }
      case at_visibility :
        st.hidden = equal(s, "visible") ? false : (equal(s, "inherit") ? st.hidden : true);
        break;
      case at_display :
        st.none = equal(s, "none");
        break;
#ifdef SVG_SUPPORT_STROKE
      case at_stroke :
        paint(st.stroke, st.stroke_current, s);
        break;
      case at_stroke_opacity :
        alpha(s, st.stroke_opacity);
        break;
      case at_stroke_width :
      case at_stroke_miterlimit : {
        // a width is not negative, a miter limit is 1 at least
        fix_type v;
        if (scalar(s, v) && (v >= (id == at_stroke_width ? 0 : FIX_ONE))) {
          (id == at_stroke_width ? st.width : st.miter) = v;
        }
        break;
      }
      case at_stroke_linecap :
        st.cap = choice(s, "butt", "round", "square", st.cap);
        break;
      case at_stroke_linejoin :
        st.join = choice(s, "miter", "round", "bevel", st.join);
        break;
      case at_vector_effect :
        st.fixed = equal(s, "non-scaling-stroke") ? true : (equal(s, "inherit") ? parent.fixed : false);
        break;
#endif
#ifdef SVG_SUPPORT_DASH
      case at_stroke_dashoffset :
        (void)scalar(s, st.dash_offset);
        break;
      case at_stroke_dasharray :
        if (!equal(s, "inherit")) {
          st.dash = s;
          if (equal(s, "none")) {
            st.dash.end = st.dash.begin;
          }
        }
        break;
#endif
#ifdef SVG_SUPPORT_CONDITIONAL
      case at_features :
        return features(s);
      case at_extensions :
      case at_formats :
      case at_fonts :
        // nothing of it is supported
        return false;
      case at_language :
        return listed(s, SVG_CFG_LANGUAGE, true);
#endif
      default :
        break;
    }
    return true;
  }


  /**
   * Set the properties of a style attribute
   * \param st State of the element
   * \param parent State of the parent element
   * \param s Value: declarations name:value, separated by semicolons
   * \return False if the element is not rendered
   */
  static bool style(state_type& st, const state_type& parent, const slice_type& s)
  {
    bool render = true;
#ifdef SVG_SUPPORT_STYLE_ATTR
    const char* p = s.begin;
    while (p < s.end) {
      slice_type name = { p, p };
      while ((p < s.end) && (*p != ':') && (*p != ';')) {
        ++p;
      }
      name.end = p;
      slice_type value = { p, p };
      if ((p < s.end) && (*p == ':')) {
        value.begin = ++p;
        while ((p < s.end) && (*p != ';')) {
          ++p;
        }
        value.end = p;
      }
      p += p < s.end ? 1 : 0;
      const std::uint32_t id = names::attribute(trim(name));
      if (id >= at_fill) {
        // only properties, no geometry
        render = property(st, parent, id, value) && render;
      }
    }
#else
    (void)st; (void)parent; (void)s;
#endif
    return render;
  }


  /**
   * Set the paints which are currentColor to the color of the element: the color is inherited, not the keyword
   * \param st State of the element with all its properties
   */
  static inline void resolve(state_type& st)
  {
    if (st.fill_current) {
      st.fill.color   = st.color;
      st.fill_current = false;
    }
#ifdef SVG_SUPPORT_STROKE
    if (st.stroke_current) {
      st.stroke.color   = st.color;
      st.stroke_current = false;
    }
#endif
  }


  /**
   * Read the attributes of the actual start tag
   * \param x Tokenizer, behind the name of the start tag
   * \param st State of the element, a copy of the state of the parent
   * \param sh Geometry of the element, nullptr if it has none
   * \param href Value of the reference, nullptr if it has none
   * \return False if a condition of the element is not met: it is not rendered and not the choice of a switch
   */
  bool attributes(xml& x, state_type& st, shape_type* sh, slice_type* href)
  {
    // the not inherited properties start with their initial value, the parent is needed for the value inherit
    const state_type& parent = *top_;
    st.none  = false;
#ifdef SVG_SUPPORT_STROKE
    st.fixed = false;
#endif
    bool render = true;
    slice_type name, value;
    slice_type css = { nullptr, nullptr };
    while (x.attr(name, value)) {
      const std::uint32_t id = names::attribute(name);
      if (id == at_other) {
        continue;
      }
      if (id <= at_y2) {
        // a value of the geometry
        fix_type v;
        const std::uint32_t slot = id <= at_ry ? id - at_x : (id <= at_r ? id - at_cx : id - at_x1);
        if (sh && scalar(value, v)) {
          sh->v[slot]  = v;
          sh->given   |= 1U << slot;
        }
      }
      else if ((id == at_d) || (id == at_points)) {
        if (sh) {
          sh->data = value;
        }
      }
#ifdef SVG_SUPPORT_TRANSFORM
      else if (id == at_transform) {
        (void)parse::transform(value, st.matrix);
      }
#endif
      else if (id == at_href) {
        if (href) {
          *href = trim(value);
        }
      }
      else if (id == at_style) {
        css = value;
      }
      else {
        render = property(st, parent, id, value) && render;
      }
    }
    // a style has a higher priority than the attributes
    render = style(st, parent, css) && render;
    resolve(st);
    return render;
  }


  ///////////////////////////////////////////////////////////////////////////////
  // R E F E R E N C E S

#ifdef SVG_SUPPORT_REFERENCE

  /**
   * Find the element of an id
   * \param id Id
   * \return Position of the start tag of the element, nullptr if there's no element with this id
   */
  const char* find(const slice_type& id)
  {
    if (id.begin >= id.end) {
      return nullptr;
    }
    // FNV-1a hash
    std::uint32_t hash = 2166136261UL;
    for (const char* p = id.begin; p < id.end; ++p) {
      hash = (hash ^ static_cast<std::uint8_t>(*p)) * 16777619UL;
    }
    hash = hash ? hash : 1U;
    entry_type* entry = cache_ ? &cache_[hash % SVG_CFG_ID_CACHE_SIZE] : nullptr;
    xml x(work_);
    slice_type name, value;
    if (entry && (entry->hash == hash)) {
      // the hash is not unique, check the id of the cached element
      x.set(doc_ + entry->pos, end_);
      if (x.next(name) == xml::tag_open) {
        while (x.attr(name, value)) {
          if ((equal(name, "id") || equal(name, "xml:id")) && equal(value, id)) {
            return doc_ + entry->pos;
          }
        }
      }
    }
    x.set(doc_, end_);
    for (int token = x.next(name); token != xml::tag_end; token = x.next(name)) {
      const char* pos = x.tag();
      while ((token == xml::tag_open) && x.attr(name, value)) {
        if ((equal(name, "id") || equal(name, "xml:id")) && equal(value, id)) {
          if (entry) {
            entry->hash = hash;
            entry->pos  = static_cast<std::uint32_t>(pos - doc_);
          }
          return pos;
        }
      }
    }
    return nullptr;
  }

#endif  // SVG_SUPPORT_REFERENCE


  /**
   * Get the free RAM buffer below the states
   * \return End of the free buffer
   */
  inline std::uint8_t* free_end() const
  {
    return depth_ ? reinterpret_cast<std::uint8_t*>(top_) : high_;
  }


  /**
   * Push a state for an element with content, a copy of the actual state
   * \return False if the RAM buffer is full or the element is nested too deep, the element is left out
   */
  bool push()
  {
    if ((depth_ >= SVG_CFG_MAX_DEPTH) || (static_cast<std::size_t>(free_end() - low_) < sizeof(state_type))) {
      result_ |= depth_ >= SVG_CFG_MAX_DEPTH ? limit_depth : limit_ram;
      skipped_ = static_cast<std::uint16_t>(skipped_ + (skipped_ < 0xFFFFU ? 1U : 0U));
      return false;
    }
    state_type* st = reinterpret_cast<state_type*>(free_end()) - 1;
    *st  = *top_;
    top_ = st;
    ++depth_;
    return true;
  }


  /**
   * Pop the state of the innermost element
   */
  inline void pop()
  {
    --depth_;
    top_ = depth_ ? top_ + 1 : &root_;
  }


  ///////////////////////////////////////////////////////////////////////////////
  // P A I N T

#ifdef SVG_SUPPORT_GRADIENT

  /**
   * Get the mix of two colors
   * \param a Color at 0
   * \param b Color at 1
   * \param t Position, 0 to 1 in 16.16 format
   * \return Color, all four channels are mixed
   */
  static inline color_type mix(color_type a, color_type b, fix_type t)
  {
    color_type c = 0U;
    for (std::uint32_t shift = 0U; shift < 32U; shift += 8U) {
      const std::int32_t ca = static_cast<std::int32_t>((a >> shift) & 0xFFU);
      const std::int32_t cb = static_cast<std::int32_t>((b >> shift) & 0xFFU);
      c |= static_cast<color_type>(ca + (((cb - ca) * t + FIX_ONE / 2) >> 16U)) << shift;
    }
    return c;
  }


  /**
   * Read the stops of a gradient into the color table
   * \param x Tokenizer, behind the start tag of the gradient
   * \param gradient Start tag of the gradient
   * \param lut Color table, nullptr to count the stops only
   */
  void stops(xml& x, const char* gradient, color_type* lut)
  {
    const fix_type last = (SVG_CFG_GRADIENT_LUT_SIZE - 1U) * FIX_ONE;
    fix_type   offset = 0;          // offset of the last stop
    color_type prev   = 0U;         // color of the last stop
    std::uint32_t i   = 0U;         // next color of the table
    server_type ctx = { 0xFF000000U, 0xFF000000U, 255U };     // inherited properties, read only if a stop needs them
    bool known = false;
    lut_stops_ = 0U;
    slice_type name, value;
    std::uint32_t depth = x.empty() ? 0U : 1U;
    while (depth) {
      const int token = x.next(name);
      if (token == xml::tag_end) {
        break;
      }
      if (token == xml::tag_close) {
        --depth;
        continue;
      }
      const bool stop = (depth == 1U) && (names::element(name) == el_stop);
      // offset, stop-color, stop-opacity and color of the stop, attributes and style
      slice_type v[4] = { { nullptr, nullptr }, { nullptr, nullptr }, { nullptr, nullptr }, { nullptr, nullptr } };
      slice_type css  = { nullptr, nullptr };
      while (x.attr(name, value)) {
        const std::uint32_t id = names::attribute(name);
        if (id == at_style) {
          css = value;
        }
        else if ((id == at_offset) || (id == at_stop_color) || (id == at_stop_opacity) || (id == at_color)) {
          v[id == at_offset ? 0U : (id == at_stop_color ? 1U : (id == at_stop_opacity ? 2U : 3U))] = trim(value);
        }
      }
      depth += x.empty() ? 0U : 1U;
      if (!stop) {
        continue;
      }
#ifdef SVG_SUPPORT_STYLE_ATTR
      for (const char* p = css.begin; p < css.end; ) {
        slice_type n = { p, p };
        while ((p < css.end) && (*p != ':') && (*p != ';')) {
          ++p;
        }
        n.end = p;
        slice_type d = { p, p };
        if ((p < css.end) && (*p == ':')) {
          d.begin = ++p;
          while ((p < css.end) && (*p != ';')) {
            ++p;
          }
          d.end = p;
        }
        p += p < css.end ? 1 : 0;
        const std::uint32_t id = names::attribute(trim(n));
        if ((id == at_stop_color) || (id == at_stop_opacity) || (id == at_color)) {
          v[id == at_stop_color ? 1U : (id == at_stop_opacity ? 2U : 3U)] = trim(d);
        }
      }
#else
      (void)css;
#endif
      // the properties of the parents are needed for the values inherit and currentColor only
      if (!known && (equal(v[1], "inherit") || equal(v[1], "currentColor") || equal(v[2], "inherit"))) {
        context(gradient, ctx);
        known = true;
      }
      fix_type     o = 0;
      color_type   c = 0xFF000000U;
      std::uint8_t a = 255U;
      (void)scalar(v[0], o);
      if (equal(v[1], "inherit")) {
        c = ctx.stop;
      }
      else if (equal(v[1], "currentColor")) {
        c = parse::color(v[3], c) ? c : ctx.color;
      }
      else {
        (void)parse::color(v[1], c);
      }
      if (equal(v[2], "inherit")) {
        a = ctx.opacity;
      }
      else {
        alpha(v[2], a);
      }
      c = (c & 0x00FFFFFFU) | (static_cast<color_type>(a) << 24U);
      // the offsets are 0 to 1 and never decrease
      o = o < offset ? offset : (o > FIX_ONE ? FIX_ONE : o);
      if (lut) {
        // the colors up to the offset of the stop
        const std::uint32_t n = static_cast<std::uint32_t>((static_cast<std::int64_t>(o) * (SVG_CFG_GRADIENT_LUT_SIZE - 1U) + FIX_ONE / 2) >> 16U);
        for (; i <= n; ++i) {
          const fix_type t = static_cast<fix_type>(i) * FIX_ONE;      // offset of the color, scaled by the table size
          fix_type part = (lut_stops_ && (o > offset)) ? fix_div(t - fix_mul(offset, last), fix_mul(o - offset, last)) : FIX_ONE;
          part   = part < 0 ? 0 : (part > FIX_ONE ? FIX_ONE : part);
          lut[i] = mix(prev, c, part);
        }
      }
      lut_solid_ = c;
      offset     = o;
      prev       = c;
      ++lut_stops_;
    }
    if (lut) {
      for (; i < SVG_CFG_GRADIENT_LUT_SIZE; ++i) {
        lut[i] = prev;
      }
    }
  }


  /**
   * Set the painter to a gradient
   * \param x Tokenizer, behind the name of the start tag of the gradient
   * \param radial True for a radial, false for a linear gradient
   * \param st State of the painted element
   * \param sh Geometry of the painted element
   * \param opacity Opacity, 0 to 256
   * \param other Color to paint, if the gradient can't be used for the element, alpha 0 for none
   * \return False if nothing is painted
   */
  bool gradient(xml& x, bool radial, const state_type& st, const shape_type& sh, std::uint32_t opacity, color_type other)
  {
    // x1 y1 x2 y2 or cx cy r, units of the bounding box
    fix_type v[4] = { radial ? FIX_ONE / 2 : 0, radial ? FIX_ONE / 2 : 0, radial ? FIX_ONE / 2 : FIX_ONE, 0 };
    bool user = false;
    const char* start = x.tag();
    slice_type name, value;
    while (x.attr(name, value)) {
      const std::uint32_t id = names::attribute(name);
      if (radial ? ((id >= at_cx) && (id <= at_r)) : ((id >= at_x1) && (id <= at_y2))) {
        (void)scalar(value, v[id - (radial ? at_cx : at_x1)]);
      }
      else if (id == at_units) {
        user = equal(trim(value), "userSpaceOnUse");
      }
    }
    // the color table is kept as long as the same gradient is used
    if (!lut_ && (static_cast<std::size_t>(free_end() - low_) >= 2U * SVG_CFG_GRADIENT_LUT_SIZE * sizeof(color_type))) {
      lut_    = reinterpret_cast<color_type*>(low_);
      low_   += SVG_CFG_GRADIENT_LUT_SIZE * sizeof(color_type);
      lut_of_ = nullptr;
    }
    if (!lut_ || (lut_of_ != start)) {
      stops(x, start, lut_);
      lut_of_ = start;
    }
    if (lut_stops_ == 0U) {
      return false;
    }
    paint_.solid(lut_solid_, opacity);
    if (!lut_) {
      // no memory for the colors: the last color is used
      result_ |= limit_ram;
      return paint_.visible();
    }
    if (lut_stops_ == 1U) {
      return paint_.visible();
    }
    // the bounding box of the element is the unit square of the gradient
    fix_type b[4] = { 0, 0, FIX_ONE, FIX_ONE };
    if (!user && !bounds(st, sh, b)) {
      // an element without width or height has no bounding box
      paint_.solid(other, opacity);
      return paint_.visible();
    }
    const fix_type ox = fix_add(b[0], fix_mul(v[0], b[2]));
    const fix_type oy = fix_add(b[1], fix_mul(v[1], b[3]));
    point_type e, f;
    if (radial) {
      if (v[2] <= 0) {
        return paint_.visible();
      }
      e = matrix::vector(st.matrix, fix_mul(v[2], b[2]), 0);
      f = matrix::vector(st.matrix, 0, fix_mul(v[2], b[3]));
    }
    else {
      // the gradient vector and its normal
      const fix_type dx = fix_sub(v[2], v[0]);
      const fix_type dy = fix_sub(v[3], v[1]);
      e = matrix::vector(st.matrix, fix_mul(dx, b[2]), fix_mul(dy, b[3]));
      f = matrix::vector(st.matrix, fix_mul(-dy, b[2]), fix_mul(dx, b[3]));
    }
    // a gradient without an area is the last color
    (void)paint_.gradient(lut_, opacity, radial, matrix::map(st.matrix, ox, oy), e, f);
    return paint_.visible();
  }


  /**
   * Get the bounding box of a shape in user space
   * \param st State of the element
   * \param sh Geometry of the element
   * \param b Bounding box: x, y, width, height
   * \return False if the box has no width or no height
   */
  bool bounds(const state_type& st, const shape_type& sh, fix_type b[4])
  {
    tr_.measure(st.matrix);
    walk(sh);
    tr_.end();
    const std::int32_t* box = tr_.box();
    b[0] = box[0];
    b[1] = box[1];
    b[2] = fix_sub(box[2], box[0]);
    b[3] = fix_sub(box[3], box[1]);
    return (b[2] > 0) && (b[3] > 0);
  }

#endif  // SVG_SUPPORT_GRADIENT


  /**
   * Set the painter to the paint of an element
   * \param st State of the element
   * \param sh Geometry of the element
   * \param p Paint
   * \param opacity Opacity, 0 to 255
   * \return False if there's nothing to paint
   */
  bool setup(const state_type& st, const shape_type& sh, const paint_type& p, std::uint32_t opacity)
  {
    // 0 to 256, combined with the opacity of the groups
    opacity = (opacity * st.opacity * 256U + 32512U) / 65025U;
    color_type c = p.color;
#ifdef SVG_SUPPORT_SERVER
    const char* pos = p.ref.begin ? find(p.ref) : nullptr;
    if (pos) {
      xml x(work_);
      slice_type name;
      x.set(pos, end_);
      (void)x.next(name);
      const std::uint32_t kind = names::element(name);
#ifdef SVG_SUPPORT_SOLID_COLOR
      if (kind == el_solid) {
        // solid color: a paint server with one color
        std::uint8_t a = 255U;
        slice_type value;
        c = 0xFF000000U;
        while (x.attr(name, value)) {
          const std::uint32_t id = names::attribute(name);
          if (id == at_solid_color) {
            if (equal(trim(value), "currentColor")) {
              server_type ctx;
              context(pos, ctx);
              c = ctx.color;
            }
            else {
              (void)parse::color(value, c);
            }
          }
          else if (id == at_solid_opacity) {
            alpha(value, a);
          }
        }
        opacity = (opacity * a + 127U) / 255U;
      }
#endif
#ifdef SVG_SUPPORT_GRADIENT
      if ((kind == el_linear) || (kind == el_radial)) {
        return gradient(x, kind == el_radial, st, sh, opacity, c);
      }
#endif
    }
#endif
#ifndef SVG_SUPPORT_GRADIENT
    (void)sh;
#endif
    paint_.solid(c, opacity);
    return paint_.visible();
  }


#ifdef SVG_SUPPORT_SERVER

  // properties of a paint server which are given by its parents
  typedef struct tag_server_type {
    color_type   color;       // color: value of currentColor
    color_type   stop;        // stop-color, for the value inherit
    std::uint8_t opacity;     // stop-opacity, for the value inherit
  } server_type;


  /**
   * Get the properties of a paint server
   * The values currentColor and inherit of a paint server refer to the paint server and its parents in the
   * document, not to the element which is painted. So the document is read from its start to the paint server
   * \param server Start tag of the paint server
   * \param ctx Properties of the paint server
   */
  void context(const char* server, server_type& ctx)
  {
    server_type stack[SVG_CFG_MAX_DEPTH + 1U];
    std::uint32_t depth = 0U, deeper = 0U;
    stack[0].color   = 0xFF000000U;
    stack[0].stop    = 0xFF000000U;
    stack[0].opacity = 255U;
    ctx = stack[0];
    xml x(work_);
    slice_type name, value;
    x.set(doc_, end_);
    for (int token = x.next(name); token != xml::tag_end; token = x.next(name)) {
      if (token == xml::tag_close) {
        if (deeper) {
          --deeper;
        }
        else if (depth) {
          --depth;
        }
        continue;
      }
      // color is inherited, stop-color and stop-opacity are not
      const server_type& parent = stack[depth];
      const bool found = x.tag() == server;
      ctx.color   = parent.color;
      ctx.stop    = 0xFF000000U;
      ctx.opacity = 255U;
      while (x.attr(name, value)) {
        const std::uint32_t id = names::attribute(name);
        value = trim(value);
        if (id == at_color) {
          (void)parse::color(value, ctx.color);
        }
        else if (id == at_stop_color) {
          ctx.stop = equal(value, "inherit") ? parent.stop : (parse::color(value, ctx.stop) ? ctx.stop : ctx.stop);
        }
        else if (id == at_stop_opacity) {
          ctx.opacity = parent.opacity;
          if (!equal(value, "inherit")) {
            ctx.opacity = 255U;
            alpha(value, ctx.opacity);
          }
        }
      }
      if (found) {
        return;
      }
      if (!x.empty()) {
        if (depth < SVG_CFG_MAX_DEPTH) {
          stack[++depth] = ctx;
        }
        else {
          ++deeper;
        }
      }
    }
  }

#endif  // SVG_SUPPORT_SERVER


  ///////////////////////////////////////////////////////////////////////////////
  // S H A P E S

  /**
   * Trace the geometry of a shape
   * \param sh Geometry
   */
  void walk(const shape_type& sh)
  {
#ifdef SVG_SUPPORT_SHAPES
    const fix_type* v = sh.v;
    switch (sh.kind) {
      case el_rect : {
        // one radius given: the other is the same, both are half of the size at most
        fix_type rx = (sh.given & 0x10U) ? v[4] : ((sh.given & 0x20U) ? v[5] : 0);
        fix_type ry = (sh.given & 0x20U) ? v[5] : rx;
        rx = rx > v[2] / 2 ? v[2] / 2 : rx;
        ry = ry > v[3] / 2 ? v[3] / 2 : ry;
        tr_.rect(v[0], v[1], v[2], v[3], rx, ry);
        break;
      }
      case el_circle :
        tr_.ellipse(v[0], v[1], v[2], v[2]);
        break;
      case el_ellipse :
        tr_.ellipse(v[0], v[1], v[4], v[5]);
        break;
      case el_line :
        tr_.move_to(v[0], v[1]);
        tr_.line_to(v[2], v[3]);
        break;
      case el_path :
        (void)parse::path(sh.data, tr_);
        break;
      default :
        (void)parse::points(sh.data, tr_, sh.kind == el_polygon);
        break;
    }
#else
    (void)parse::path(sh.data, tr_);
#endif
  }


  /**
   * Rasterize the traced geometry of the fill or of the stroke of a shape
   * \param st State of the element
   * \param sh Geometry of the element
   * \param stroke Parameters of the stroke, nullptr for the fill
   */
  void fill(const state_type& st, const shape_type& sh, const stroke_type* stroke)
  {
    ras_.memory(low_, static_cast<std::size_t>(free_end() - low_));
    ras_.begin(stroke ? false : st.evenodd);
    do {
#ifdef SVG_SUPPORT_STROKE
      if (stroke) {
        tr_.begin(st.matrix, *stroke);
      }
      else
#endif
      {
        tr_.begin(st.matrix);
      }
      walk(sh);
      tr_.end();
    } while (ras_.end());
    if (ras_.skipped()) {
      result_ |= limit_ram;
      skipped_ = static_cast<std::uint16_t>(skipped_ + (skipped_ < 0xFFFFU ? 1U : 0U));
    }
  }


  /**
   * Draw a rectangle as box of the output, if all its edges are on the pixel grid: this needs no rasterizer
   * and no memory, and the result is the same
   * \param st State of the element
   * \param sh Geometry of the element
   * \return True if the rectangle is drawn
   */
  bool box(const state_type& st, const shape_type& sh)
  {
#ifdef SVG_SUPPORT_SHAPES
    const matrix_type& m = st.matrix;
    if ((sh.kind != el_rect) || (sh.given & 0x30U) || (m.b != 0) || (m.c != 0)) {
      return false;
    }
    const point_type p = matrix::map(m, sh.v[0], sh.v[1]);
    const point_type q = matrix::map(m, fix_add(sh.v[0], sh.v[2]), fix_add(sh.v[1], sh.v[3]));
    if ((p.x | p.y | q.x | q.y) & 63) {
      return false;
    }
    std::int32_t clip[4];
    ras_.window(clip);
    // the box is clipped in device space, the pixel coordinates of the clipped box are inside of the clipping
    std::int32_t l = p.x < q.x ? p.x : q.x, r = p.x < q.x ? q.x : p.x;
    std::int32_t t = p.y < q.y ? p.y : q.y, b = p.y < q.y ? q.y : p.y;
    l = l > clip[0] ? l : clip[0];
    t = t > clip[1] ? t : clip[1];
    r = r < clip[2] ? r : clip[2];
    b = b < clip[3] ? b : clip[3];
    if ((r > l) && (b > t)) {
      const rect_type area = { static_cast<std::int16_t>(l / 64), static_cast<std::int16_t>(t / 64),
                               static_cast<std::int16_t>(r / 64), static_cast<std::int16_t>(b / 64) };
      (void)work_.spend(static_cast<std::uint32_t>(area.right - area.left) * static_cast<std::uint32_t>(area.bottom - area.top));
      paint_.box(area);
    }
    return true;
#else
    (void)st; (void)sh;
    return false;
#endif
  }


  /**
   * Draw a shape as native shape of the output: a line, a circle or a disc
   * \param st State of the element
   * \param sh Geometry of the element
   * \param stroke Parameters of the stroke, nullptr for the fill
   * \return True if the shape is drawn by the output
   */
  bool native(const state_type& st, const shape_type& sh, const stroke_type* stroke)
  {
#ifdef SVG_SUPPORT_NATIVE_SHAPES
    const matrix_type& m = st.matrix;
    const fix_type*    v = sh.v;
    if (!native_ || !paint_.plain()) {
      return false;
    }
    if (stroke) {
      // a native outline is one pixel wide and solid
      const point_type w = matrix::vector(m, stroke->width, stroke->width);
      const std::int32_t width = stroke->fixed ? stroke->width >> 10U : (abs32(w.x) > abs32(w.y) ? abs32(w.x) : abs32(w.y));
      if (stroke->dashes || (width > 96)) {
        return false;
      }
    }
    std::int32_t clip[4];
    ras_.window(clip);
    if ((sh.kind == el_line) && stroke) {
      const point_type p = matrix::map(m, v[0], v[1]);
      const point_type q = matrix::map(m, v[2], v[3]);
      // native shapes are not clipped
      if ((p.x < clip[0]) || (p.x >= clip[2]) || (p.y < clip[1]) || (p.y >= clip[3]) ||
          (q.x < clip[0]) || (q.x >= clip[2]) || (q.y < clip[1]) || (q.y >= clip[3])) {
        return false;
      }
      return paint_.out().line(static_cast<std::int16_t>(p.x >> 6U), static_cast<std::int16_t>(p.y >> 6U),
                               static_cast<std::int16_t>(q.x >> 6U), static_cast<std::int16_t>(q.y >> 6U), paint_.color());
    }
    const bool circle = (sh.kind == el_circle) || ((sh.kind == el_ellipse) && (v[4] == v[5]));
    // a circle stays a circle with a rotation and a uniform scale only
    if (circle && (((m.a == m.d) && (m.b == -m.c)) || ((m.a == -m.d) && (m.b == m.c)))) {
      const fix_type   r = sh.kind == el_circle ? v[2] : v[4];
      const point_type c = matrix::map(m, v[0], v[1]);
      const point_type e = matrix::vector(m, r, 0);
      const std::int32_t radius = static_cast<std::int32_t>(math::isqrt64(static_cast<std::uint64_t>(static_cast<std::int64_t>(e.x) * e.x + static_cast<std::int64_t>(e.y) * e.y)));
      if ((c.x - radius < clip[0]) || (c.x + radius >= clip[2]) || (c.y - radius < clip[1]) || (c.y + radius >= clip[3]) || (radius >= 65535 * 64)) {
        return false;
      }
      const std::int16_t  x = static_cast<std::int16_t>(c.x >> 6U);
      const std::int16_t  y = static_cast<std::int16_t>(c.y >> 6U);
      const std::uint16_t n = static_cast<std::uint16_t>((radius + 32) >> 6U);
      return stroke ? paint_.out().circle(x, y, n, paint_.color()) : paint_.out().disc(x, y, n, paint_.color());
    }
#else
    (void)st; (void)sh; (void)stroke;
#endif
    return false;
  }


  /**
   * Check a list of points
   * \param s List of points
   * \return True if the list is nothing but pairs of numbers
   */
  static bool pairs(const slice_type& s)
  {
    const char* p = s.begin;
    fix_type v[2];
    for (;;) {
      parse::separator(p, s.end);
      if (p >= s.end) {
        return true;
      }
      if (parse::numbers(p, s.end, v, 2U) != 2U) {
        return false;
      }
    }
  }


  /**
   * Render a shape
   * \param st State of the element
   * \param sh Geometry of the element
   */
  void shape(const state_type& st, const shape_type& sh)
  {
    if (st.hidden || (matrix::det(st.matrix) == 0)) {
      return;
    }
#ifdef SVG_SUPPORT_SHAPES
    const fix_type* v = sh.v;
    // shapes without a size are not rendered
    if (((sh.kind == el_rect) && ((v[2] <= 0) || (v[3] <= 0))) || ((sh.kind == el_circle) && (v[2] <= 0)) ||
        ((sh.kind == el_ellipse) && ((v[4] <= 0) || (v[5] <= 0)))) {
      return;
    }
    if (((sh.kind == el_polyline) || (sh.kind == el_polygon)) && !pairs(sh.data)) {
      // a polyline with a point list which is not valid is not rendered at all, other than a path
      return;
    }
#endif
    if ((sh.kind != el_line) && setup(st, sh, st.fill, st.fill_opacity) && !box(st, sh) && !native(st, sh, nullptr)) {
      fill(st, sh, nullptr);
    }
#ifdef SVG_SUPPORT_STROKE
    if (st.width > 0) {
      stroke_type s;
      s.width  = st.width;
      s.miter  = st.miter;
      s.offset = 0;
      s.dashes = 0U;
      s.cap    = st.cap;
      s.join   = st.join;
      s.fixed  = st.fixed;
      std::uint32_t opacity = st.stroke_opacity;
#ifdef SVG_SUPPORT_DASH
      if (st.dash.begin < st.dash.end) {
        fix_type more;
        const char* p = st.dash.begin;
        s.offset = st.dash_offset;
        s.dashes = static_cast<std::uint8_t>(parse::numbers(p, st.dash.end, s.dash, SVG_CFG_MAX_DASHES));
        parse::separator(p, st.dash.end);
        if (parse::number(p, st.dash.end, more)) {
          // too many values
          result_ |= limit_dash;
          s.dashes = 0U;
        }
        std::int64_t on = 0, sum = 0;
        for (std::uint32_t i = 0U; i < s.dashes; ++i) {
          on  += (i & 1U) ? 0 : s.dash[i];
          sum += s.dash[i];
        }
        if ((sum > 0) && !tracer::dashed(st.matrix, s)) {
          // a pattern below one pixel is a solid stroke with the opacity of its dashes
          opacity  = static_cast<std::uint32_t>((s.dashes & 1U) ? opacity / 2U : (opacity * on) / sum);
          s.dashes = 0U;
        }
      }
#endif
      if (setup(st, sh, st.stroke, opacity) && !native(st, sh, &s)) {
        fill(st, sh, &s);
      }
    }
#endif
  }


  ///////////////////////////////////////////////////////////////////////////////
  // S T R U C T U R E

  /**
   * End of an element: a used element returns to the use element
   */
  inline void done()
  {
    while (top_->resume) {
      x_.seek(top_->resume);
      pop();
    }
  }


  /**
   * Render the content of the root element
   */
  void content()
  {
    root_.resume = nullptr;
    top_   = &root_;
    depth_ = 0U;
    x_.seek(body_);
    slice_type name;
    while (!work_.spent()) {
      const int token = x_.next(name);
      if (token == xml::tag_end) {
        break;
      }
      if (token == xml::tag_close) {
        if (top_->resume) {
          // an end tag without a start tag inside of a used element
          done();
          continue;
        }
        if (depth_) {
          pop();
          done();
        }
        else if (names::element(name) == el_svg) {
          // end of the root element, other end tags without a start tag are ignored
          break;
        }
        continue;
      }
      if (!paint_.out().progress()) {
        result_ |= aborted;
        break;
      }
      const std::uint32_t kind = names::element(name);
      if (top_->select && top_->chosen) {
        // a switch renders one child only
        x_.skip();
      }
      else if (kind >= el_path) {
        if (kind <= el_polygon) {
          state_type st = *top_;
          shape_type sh = shape_type();
          sh.kind = kind;
          if (attributes(x_, st, &sh, nullptr)) {
            top_->chosen = true;
            if (!st.none) {
              shape(st, sh);
            }
          }
        }
        // the content of a shape and paint servers are not rendered
        x_.skip();
      }
      else if ((kind == el_other) || (kind == el_defs)) {
        x_.skip();
      }
      else {
        group(kind);
        continue;
      }
      done();
    }
  }


  /**
   * Begin an element with content: g, a, switch, svg and use
   * \param kind Element
   */
  void group(std::uint32_t kind)
  {
    const char* tag = x_.tag();
    state_type* parent = top_;
    slice_type href = { nullptr, nullptr };
    shape_type sh = shape_type();
    if (!push()) {
      x_.skip();
      done();
      return;
    }
    top_->element = tag;
    top_->resume  = nullptr;
    top_->select  = kind == el_switch;
    top_->chosen  = false;
    state_type* st = top_;
    // the attributes are read with the parent as actual state
    top_ = parent;
    const bool valid = attributes(x_, *st, kind == el_use ? &sh : nullptr, &href);
    top_ = st;
    parent->chosen = parent->chosen || valid;
    if (!valid || st->none) {
      x_.skip();
      pop();
      done();
      return;
    }
    if (kind != el_use) {
      if (x_.empty()) {
        pop();
        done();
      }
      return;
    }
#ifdef SVG_SUPPORT_USE
    // the used element is rendered as the content of the use element, moved by x and y
    x_.skip();
    const char* target = nullptr;
    if ((href.begin < href.end) && (*href.begin == '#')) {
      // only elements of the document can be used
      ++href.begin;
      target = find(href);
    }
    // an element can't use itself or one of its parents, the states are stacked from the innermost to the outermost
    bool usable = target && (target != root_.element);
    for (std::uint32_t i = 0U; usable && (i < depth_); ++i) {
      usable = st[i].element != target;
    }
    if (usable) {
      matrix::translate(st->matrix, sh.v[0], sh.v[1]);
      st->resume = x_.tell();
      x_.seek(target);
      return;
    }
#else
    x_.skip();
#endif
    pop();
    done();
  }

public:

  /**
   * ctor
   * \param out Output
   * \param ram RAM buffer
   * \param size Size of the RAM buffer in bytes
   * \param native True to use the native shapes of the output
   */
  document(output& out, void* ram, std::size_t size, bool native)
    : work_()
    , paint_(out)
    , ras_(paint_, work_)
    , tr_(ras_)
    , x_(work_)
    , doc_(nullptr)
    , end_(nullptr)
    , body_(nullptr)
    , low_(nullptr)
    , high_(nullptr)
#ifdef SVG_SUPPORT_REFERENCE
    , cache_(nullptr)
#endif
#ifdef SVG_SUPPORT_GRADIENT
    , lut_(nullptr)
    , lut_of_(nullptr)
    , lut_solid_(0U)
    , lut_stops_(0U)
#endif
    , root_()
    , top_(&root_)
    , depth_(0U)
    , width_(0)
    , height_(0)
    , box_()
    , align_x_(1U)
    , align_y_(1U)
    , has_box_(false)
    , stretch_(false)
    , slice_(false)
    , back_(0U)
    , view_()
    , result_(complete)
#ifdef SVG_SUPPORT_NATIVE_SHAPES
    , native_(native)
#endif
    , skipped_(0U)
  {
#ifndef SVG_SUPPORT_NATIVE_SHAPES
    (void)native;
#endif
    // the buffer is used in units of the alignment of a state
    const std::size_t   align = sizeof(void*) > 4U ? sizeof(void*) : 4U;
    const std::size_t   skew  = (align - (reinterpret_cast<std::uintptr_t>(ram) & (align - 1U))) & (align - 1U);
    if (ram && (size > skew)) {
      low_  = static_cast<std::uint8_t*>(ram) + skew;
      high_ = low_ + ((size - skew) & ~(align - 1U));
    }
#ifdef SVG_SUPPORT_REFERENCE
    // the cache of the ids takes an eighth of the buffer at most
    if ((SVG_CFG_ID_CACHE_SIZE > 0U) && (static_cast<std::size_t>(high_ - low_) >= 8U * SVG_CFG_ID_CACHE_SIZE * sizeof(entry_type))) {
      cache_ = reinterpret_cast<entry_type*>(low_);
      low_  += SVG_CFG_ID_CACHE_SIZE * sizeof(entry_type);
      for (std::uint32_t i = 0U; i < SVG_CFG_ID_CACHE_SIZE; ++i) {
        cache_[i].hash = 0U;
      }
    }
#endif
  }


  /**
   * Open a document: read its root element
   * \param doc Document
   * \param len Length of the document in bytes
   * \return False if the document has no svg element as root
   */
  bool open(const char* doc, std::size_t len)
  {
    doc_ = doc;
    end_ = doc ? doc + len : nullptr;
    work_.set(0xFFFFFFFFU);
    x_.set(doc_, end_);
    slice_type name, value;
    if ((x_.next(name) != xml::tag_open) || (names::element(name) != el_svg)) {
      result_ |= no_document;
      return false;
    }
    // initial values of the properties
    matrix::identity(root_.matrix);
    root_.fill           = paint_type();
    root_.fill.color     = 0xFF000000U;
    root_.color          = 0xFF000000U;
    root_.element        = x_.tag();
    root_.resume         = nullptr;
    root_.fill_opacity   = root_.opacity = 255U;
    root_.evenodd        = root_.fill_current = root_.none = root_.hidden = root_.select = root_.chosen = false;
#ifdef SVG_SUPPORT_STROKE
    root_.stroke         = paint_type();
    root_.width          = FIX_ONE;
    root_.miter          = 4 * FIX_ONE;
    root_.stroke_opacity = 255U;
    root_.cap            = cap_butt;
    root_.join           = join_miter;
    root_.stroke_current = root_.fixed = false;
#endif
#ifdef SVG_SUPPORT_DASH
    root_.dash_offset    = 0;
    root_.dash.begin     = root_.dash.end = nullptr;
#endif
    const state_type initial = root_;
    std::uint8_t back_opacity = 255U;
    bool render = true;
    slice_type css = { nullptr, nullptr };
    while (x_.attr(name, value)) {
      const std::uint32_t id = names::attribute(name);
      const char* p = value.begin;
      fix_type    v;
      bool        percent = false;
      if ((id == at_width) || (id == at_height)) {
        if (parse::length(p, value.end, v, percent)) {
          // a size which is not positive disables the rendering, a percentage is no size
          render = render && (v > 0);
          if (!percent && (v > 0)) {
            (id == at_width ? width_ : height_) = v;
          }
        }
      }
      else if (id == at_viewbox) {
        has_box_ = (parse::numbers(p, value.end, box_, 4U) == 4U) && (box_[2] > 0) && (box_[3] > 0);
      }
#ifdef SVG_SUPPORT_ASPECT_RATIO
      else if (id == at_aspect) {
        aspect(trim(value));
      }
#endif
      else if (id == at_viewport_fill) {
        back_ = parse::color(value, back_) ? back_ : 0U;
      }
      else if (id == at_viewport_fill_opacity) {
        alpha(value, back_opacity);
      }
      else if (id == at_style) {
        css = value;
      }
      else if (id >= at_fill) {
        render = property(root_, initial, id, value) && render;
      }
    }
    render = style(root_, initial, css) && render && !root_.none;
    resolve(root_);
    back_  = (back_ & 0x00FFFFFFU) | ((((back_ >> 24U) * back_opacity + 127U) / 255U) << 24U);
    body_  = (render && !x_.empty()) ? x_.tell() : nullptr;
    return true;
  }


  /**
   * Get the size of the document
   * \param info Width and height in pixel at a scale of 1:1: the size of the root element or of its viewBox
   */
  void info(info_type& info) const
  {
    const fix_type w = width_  ? width_  : (has_box_ ? box_[2] : 0);
    const fix_type h = height_ ? height_ : (has_box_ ? box_[3] : 0);
    info.width  = static_cast<std::uint16_t>((static_cast<std::int64_t>(w) + FIX_ONE / 2) >> 16U);
    info.height = static_cast<std::uint16_t>((static_cast<std::int64_t>(h) + FIX_ONE / 2) >> 16U);
  }


  /**
   * Render the document at a position with a scale
   * \param x X position of the left of the document in device pixel
   * \param y Y position of the top of the document in device pixel
   * \param scale Scale factor in 16.16 format
   * \param clip Clipping in device pixel, nullptr for the size of the document
   */
  void render(std::int16_t x, std::int16_t y, scale_type scale, const rect_type* clip)
  {
    const fix_type s  = scale > static_cast<scale_type>(FIX_MAX) ? FIX_MAX : static_cast<fix_type>(scale);
    const fix_type dw = width_  ? width_  : (has_box_ ? box_[2] : 0);
    const fix_type dh = height_ ? height_ : (has_box_ ? box_[3] : 0);
    if ((dw <= 0) || (dh <= 0)) {
      // a document without a size takes the clipping as its viewport
      if (!clip) {
        result_ |= no_document;
        return;
      }
      matrix::identity(root_.matrix);
      root_.matrix.e = x * 64;
      root_.matrix.f = y * 64;
      matrix::multiply(root_.matrix, s, 0, 0, s, 16, 0, 0);
      view_ = *clip;
      draw(clip);
      return;
    }
    // the scaled size in 26.6 format, rounded to hit the pixel grid
    const std::int64_t w = (static_cast<std::int64_t>(dw) * s + (1L << 25U)) >> 26U;
    const std::int64_t h = (static_cast<std::int64_t>(dh) * s + (1L << 25U)) >> 26U;
    if ((w > 0) && (h > 0)) {
      place(static_cast<std::int64_t>(x) * 64, static_cast<std::int64_t>(y) * 64, w, h, s);
      draw(clip);
    }
  }


  /**
   * Render the document into a rectangle
   * \param target Rectangle in device pixel
   * \param clip Clipping in device pixel, nullptr for the rectangle
   */
  void render(const rect_type& target, const rect_type* clip)
  {
    place(static_cast<std::int64_t>(target.left) * 64, static_cast<std::int64_t>(target.top) * 64,
          (static_cast<std::int64_t>(target.right) - target.left) * 64, (static_cast<std::int64_t>(target.bottom) - target.top) * 64, 0);
    draw(clip);
  }


  /**
   * Get the result of the rendering
   * \return Result
   */
  inline result_type result() const
  {
    return static_cast<result_type>(result_ | (work_.spent() ? limit_work : complete));
  }


  /**
   * Get the number of elements which are left out
   * \return Number of elements
   */
  inline std::uint16_t skipped() const
  {
    return skipped_;
  }

private:

#ifdef SVG_SUPPORT_ASPECT_RATIO

  /**
   * Parse the preserveAspectRatio attribute
   * \param s Value
   */
  void aspect(slice_type s)
  {
    const char* p = s.begin;
    if ((s.end - p > 5) && (p[0] == 'd') && (p[1] == 'e') && (p[2] == 'f') && (p[3] == 'e') && (p[4] == 'r')) {
      p += 5;
      parse::space(p, s.end);
    }
    const slice_type none = { p, s.end - p >= 4 ? p + 4 : s.end };
    stretch_ = equal(none, "none");
    if (!stretch_ && (s.end - p >= 8)) {
      // xMinYMid and so on
      align_x_ = p[2] == 'i' ? (p[3] == 'n' ? 0U : 1U) : 2U;
      align_y_ = p[6] == 'i' ? (p[7] == 'n' ? 0U : 1U) : 2U;
      p += 8;
    }
    const slice_type rest = { p, s.end };
    slice_ = equal(trim(rest), "slice");
  }

#endif


  /**
   * Set the viewport and the matrix of the root element
   * \param x Left of the viewport in device space, 26.6 format
   * \param y Top of the viewport
   * \param w Width of the viewport, > 0
   * \param h Height of the viewport, > 0
   * \param scale Scale of a document without a viewBox in 16.16 format, 0 to fit its size into the viewport
   */
  void place(std::int64_t x, std::int64_t y, std::int64_t w, std::int64_t h, fix_type scale)
  {
    w = w > (32767LL * 64) ? (32767LL * 64) : w;
    h = h > (32767LL * 64) ? (32767LL * 64) : h;
    view_.left   = static_cast<std::int16_t>(x >> 6U);
    view_.top    = static_cast<std::int16_t>(y >> 6U);
    view_.right  = static_cast<std::int16_t>(sat16(((x + w + 32) >> 6U)));
    view_.bottom = static_cast<std::int16_t>(sat16(((y + h + 32) >> 6U)));
    matrix::identity(root_.matrix);
    root_.matrix.e = static_cast<std::int32_t>(x);
    root_.matrix.f = static_cast<std::int32_t>(y);
    // without a viewBox the size of the document is fitted, if it has one
    const fix_type bw = has_box_ ? box_[2] : width_;
    const fix_type bh = has_box_ ? box_[3] : height_;
    if (!has_box_ && (scale || (bw <= 0) || (bh <= 0))) {
      if (scale) {
        matrix::multiply(root_.matrix, scale, 0, 0, scale, 16, 0, 0);
      }
      return;
    }
    // scale factors in 34.30 format: device pixel per user unit
    std::int64_t sx = shl(w, 40U) / bw;
    std::int64_t sy = shl(h, 40U) / bh;
    if (!stretch_) {
      sx = sy = (sx < sy) != slice_ ? sx : sy;
    }
    const std::uint32_t n     = bits(static_cast<std::uint64_t>(sx > sy ? sx : sy));
    const std::uint32_t shift = n > 30U ? n - 30U : 0U;
    matrix::multiply(root_.matrix, static_cast<std::int32_t>(sx >> shift), 0, 0, static_cast<std::int32_t>(sy >> shift),
                    shift > 30U ? 0 : static_cast<std::int32_t>(30U - shift), 0, 0);
    // align the scaled box in the viewport
    const point_type size = matrix::vector(root_.matrix, bw, bh);
    root_.matrix.e = sat(root_.matrix.e + ((w - size.x) * align_x_) / 2);
    root_.matrix.f = sat(root_.matrix.f + ((h - size.y) * align_y_) / 2);
    if (has_box_) {
      matrix::translate(root_.matrix, -box_[0], -box_[1]);
    }
  }


  /**
   * Limit a value to 16 bit
   * \param value Value
   * \return Value in the range of int16
   */
  static inline std::int64_t sat16(std::int64_t value)
  {
    return value > 32767 ? 32767 : (value < -32768 ? -32768 : value);
  }


  /**
   * Render the document inside of its viewport
   * \param clip Clipping in device pixel, nullptr for no additional clipping
   */
  void draw(const rect_type* clip)
  {
    rect_type area = view_;
    if (clip) {
      area.left   = area.left   > clip->left   ? area.left   : clip->left;
      area.top    = area.top    > clip->top    ? area.top    : clip->top;
      area.right  = area.right  < clip->right  ? area.right  : clip->right;
      area.bottom = area.bottom < clip->bottom ? area.bottom : clip->bottom;
    }
    if ((area.right <= area.left) || (area.bottom <= area.top)) {
      return;
    }
    // the work limit is given by the size of the document and of the area
    const std::uint64_t units = (static_cast<std::uint64_t>(end_ - doc_) +
                                 static_cast<std::uint64_t>(area.right - area.left) * static_cast<std::uint64_t>(area.bottom - area.top)) * SVG_CFG_WORK_BUDGET;
    work_.set(units > 0xFFFFFFFFU ? 0xFFFFFFFFU : static_cast<std::uint32_t>(units));
    // the rasterizer takes 1023 pixel in both directions, a bigger area is rendered in tiles
    for (std::int32_t ty = area.top; ty < area.bottom; ty += 1023) {
      for (std::int32_t tx = area.left; tx < area.right; tx += 1023) {
        const rect_type tile = { static_cast<std::int16_t>(tx), static_cast<std::int16_t>(ty),
                                 static_cast<std::int16_t>(tx + 1023 < area.right ? tx + 1023 : area.right),
                                 static_cast<std::int16_t>(ty + 1023 < area.bottom ? ty + 1023 : area.bottom) };
        ras_.clip(tile);
        if (back_ >> 24U) {
          paint_.solid(back_);
          paint_.box(tile);
        }
        if (body_) {
          content();
        }
      }
    }
  }
};


///////////////////////////////////////////////////////////////////////////////
// M I C R O
//
// The renderer of the micro profile (SVG_PROFILE_MICRO): filled paths in 4 to
// 5 KB of code. It has the interface of the document renderer above, but none
// of its code: every part is reduced to what an icon needs.
// - Elements: svg, g, a and path. Any other element is left out with its content
// - Properties: fill, fill-rule, opacity, fill-opacity, color and display.
//   Colors are #rgb, #rrggbb, the 16 basic keywords, none and currentColor.
//   All opacities of an element and of its parents are multiplied
// - The viewBox is fitted and centered, there are no transformations
// - A path is traced once for its size and once for every band of rows which
//   fits into the RAM buffer, nothing is stored. The cells of a row take the
//   complete width of the path, so no edge needs to be clipped
// - Curves are evaluated at 2^k positions, arcs are traced by a rotating vector.
//   The math is 32 bit with 64 bit products, no 64 bit value is divided
// - Points are arrays of x and y, so both coordinates take the same code

class micro
{
  // inherited properties of an element
  typedef struct tag_style_type {
    color_type   fill;            // fill color, alpha 0 for none
    color_type   color;           // value of currentColor
    std::uint8_t opacity;         // product of the opacities of the element and of all its parents, 0 to 255
    bool         evenodd;         // fill rule
    bool         none;            // display is none, this is not inherited
  } style_type;

  // the scaled user coordinates are limited to this range, 26.6 format
  static const std::int32_t LIMIT = 1L << 24U;

  output&        out_;        // output
  std::uint16_t* cell_;       // cells of the rows of a band, this is the RAM buffer
  std::size_t    cells_;      // number of cells
  const char*    pos_;        // position in the document
  const char*    end_;        // end of the document
  const char*    body_;       // position behind the start tag of the root element, nullptr if nothing is rendered
  style_type     root_;       // properties of the root element
  fix_type       box_[4];     // viewBox: x, y, width, height
  fix_type       size_[2];    // width and height of the document, the size of the viewBox if they are not given
  std::int32_t   scale_;      // device pixel per user unit, 16.16 format
  std::int32_t   origin_[2];  // device position of the origin of the user space, 26.6 format
  std::int32_t   clip_[4];    // clipping in device pixel: left, top, right, bottom
  std::int32_t   first_[2];   // first point of the subpath in device space
  std::int32_t   cur_[2];     // actual point in device space
  std::int32_t   bound_[4];   // bounding box of the path in device space: left, top, right, bottom
  std::int32_t   left_;       // pixel column of the first cell of a row
  std::int32_t   cols_;       // width of the path in pixel, a row has two cells more
  std::int32_t   row_;        // first row of the band
  std::int32_t   rows_;       // number of rows of the band
  bool           measure_;    // the path is traced for its bounding box only
  bool           empty_;      // the last start tag was an empty element tag
  result_type    result_;     // result of the rendering
  std::uint16_t  skipped_;    // number of paths which are left out


  ///////////////////////////////////////////////////////////////////////////////
  // V A L U E S

  /**
   * Find a word in a list
   * \param s Word
   * \param list Words of the list, every word is zero terminated
   * \return Index of the word in the list, 255 if it is not in the list
   */
  static std::uint32_t find(const slice_type& s, const char* list)
  {
    for (std::uint32_t i = 0U; *list; ++i, ++list) {
      // compare up to the zero of the word of the list
      const char* p = s.begin;
      bool same = true;
      for (; *list; ++list) {
        same = same && (p < s.end) && (*p++ == *list);
      }
      if (same && (p == s.end)) {
        return i;
      }
    }
    return 255U;
  }


  /**
   * Parse a number
   * \param p Position, it is moved behind the number
   * \param end End of the value
   * \param value Number in 16.16 format, saturated. Four decimal places are read
   * \return False if there's no number
   */
  static bool number(const char*& p, const char* end, fix_type& value)
  {
    // 65536 / 10^i
    static const std::uint16_t TENTH[4] = { 6554U, 655U, 66U, 7U };
    const char* s = p;
    while ((s < end) && (is_space(*s) || (*s == ','))) {
      ++s;
    }
    const bool negative = (s < end) && (*s == '-');
    s += ((s < end) && ((*s == '-') || (*s == '+'))) ? 1 : 0;
    std::uint32_t v      = 0U;
    std::uint32_t place  = 0U;     // 0 for the integer part, else the decimal place
    bool          digits = false;
    for (; s < end; ++s) {
      const std::uint32_t digit = static_cast<std::uint32_t>(*s) - '0';
      if (digit <= 9U) {
        if (place == 0U) {
          v = v < 0x0CCCCCCCU ? v * 10U + (digit << 16U) : 0x7FFFFFFFU;
        }
        else if (place <= 4U) {
          v += digit * TENTH[place++ - 1U];
        }
        digits = true;
      }
      else if ((*s == '.') && (place == 0U)) {
        place = 1U;
      }
      else {
        break;
      }
    }
    if (!digits) {
      return false;
    }
    if ((end - s > 1) && ((*s | 0x20) == 'e')) {
      const char* e = s + 1;
      const bool  down = *e == '-';
      e += ((*e == '-') || (*e == '+')) ? 1 : 0;
      if ((e < end) && is_digit(*e)) {
        // an exponent, not a unit like em
        std::uint32_t exp = 0U;
        for (; (e < end) && is_digit(*e); ++e) {
          exp = exp * 10U + static_cast<std::uint32_t>(*e - '0');
        }
        for (; exp && v && (v < 0x7FFFFFFFU); --exp) {
          v = down ? v / 10U : (v < 0x0CCCCCCCU ? v * 10U : 0x7FFFFFFFU);
        }
        s = e;
      }
    }
    v     = v > 0x7FFFFFFFU ? 0x7FFFFFFFU : v;
    value = negative ? -static_cast<fix_type>(v) : static_cast<fix_type>(v);
    p     = s;
    return true;
  }


  /**
   * Parse an opacity
   * \param s Value
   * \return Opacity, 0 to 255. A value which is not valid is opaque
   */
  static std::uint32_t alpha(const slice_type& s)
  {
    const char* p = s.begin;
    fix_type v = FIX_ONE;
    (void)number(p, s.end, v);
    v = v < 0 ? 0 : (v > FIX_ONE ? FIX_ONE : v);
    return (static_cast<std::uint32_t>(v) * 255U + 32768U) >> 16U;
  }


  /**
   * Parse a color
   * \param s Value of the color: #rgb, #rrggbb or a basic keyword
   * \param color Opaque color in ARGB format, not changed if the value is no color
   */
  static void color(const slice_type& s, color_type& color)
  {
#ifdef SVG_SUPPORT_COLOR_NAMES
    static const char          NAME[]  = "black\0white\0red\0green\0blue\0yellow\0gray\0silver\0maroon\0purple\0fuchsia\0lime\0olive\0navy\0teal\0aqua\0";
    static const std::uint32_t VALUE[] = { 0x000000U, 0xFFFFFFU, 0xFF0000U, 0x008000U, 0x0000FFU, 0xFFFF00U, 0x808080U, 0xC0C0C0U,
                                           0x800000U, 0x800080U, 0xFF00FFU, 0x00FF00U, 0x808000U, 0x000080U, 0x008080U, 0x00FFFFU };
#else
    // black and white are always known
    static const char          NAME[]  = "black\0white\0";
    static const std::uint32_t VALUE[] = { 0x000000U, 0xFFFFFFU };
#endif
    const std::size_t n = static_cast<std::size_t>(s.end - s.begin);
    std::uint32_t v = 0U;
    if (((n == 4U) || (n == 7U)) && (*s.begin == '#')) {
      for (const char* p = s.begin + 1; p < s.end; ++p) {
        std::uint32_t d = static_cast<std::uint32_t>(*p) - '0';
        if (d > 9U) {
          // a to f in both cases
          d = (static_cast<std::uint32_t>(*p) | 0x20U) - 'a' + 10U;
          if (d - 10U > 5U) {
            return;
          }
        }
        // a digit of the short form is doubled
        v = n == 4U ? (v << 8U) | (d * 17U) : (v << 4U) | d;
      }
    }
    else {
      const std::uint32_t i = find(s, NAME);
      if (i >= sizeof(VALUE) / sizeof(VALUE[0])) {
        return;
      }
      v = VALUE[i];
    }
    color = 0xFF000000U | v;
  }


  /**
   * Divide two values to a fixed point quotient, without a division of 64 bit values
   * \param n Dividend
   * \param d Divisor, < 2^31
   * \param bits Number of fraction bits of the quotient
   * \return n / d * 2^bits, limited to 2^31 - 1
   */
  static std::uint32_t divide(std::uint32_t n, std::uint32_t d, std::uint32_t bits)
  {
    std::uint32_t q = 0U, r = 0U;
    for (std::uint32_t i = 32U + bits; i; --i) {
      if (q >= 0x40000000U) {
        return 0x7FFFFFFFU;
      }
      r   = (r << 1U) | (n >> 31U);
      n <<= 1U;
      q <<= 1U;
      if (r >= d) {
        r -= d;
        ++q;
      }
    }
    return q;
  }


  /**
   * Multiply a value by a factor in 2.30 format
   * \param a Factor in 2.30 format
   * \param b Value
   * \return Product
   */
  static inline std::int32_t mul(std::int32_t a, std::int32_t b)
  {
    return static_cast<std::int32_t>((static_cast<std::int64_t>(a) * b) >> 30U);
  }


  ///////////////////////////////////////////////////////////////////////////////
  // R A S T E R
  //
  // Every edge adds the area on its right to the cells of the rows it crosses:
  // the cell of its pixel gets the covered area of this pixel, the next cell
  // the rest up to the complete height of the edge in this row. The sum of the
  // cells from the left is the coverage of a pixel, 256 is a covered pixel

  /**
   * Add a part of an edge which is inside of one row
   * \param cell Cells of the row
   * \param xa X coordinate of one end, 26.6 format relative to the first cell
   * \param xb X coordinate of the other end
   * \param dy Height of the part in 1/64 pixel, negative for an edge which goes up
   */
  static void cover(std::uint16_t* cell, std::int32_t xa, std::int32_t xb, std::int32_t dy)
  {
    if (xa > xb) {
      const std::int32_t x = xa;
      xa = xb;
      xb = x;
    }
    // the part is divided at the borders of the pixel columns
    for (cell += xa >> 6U; ; ++cell) {
      const std::int32_t xc   = (xa | 63) + 1;
      const bool         last = xb <= xc;
      const std::int32_t xe   = last ? xb : xc;
      const std::int32_t part = last ? dy : (dy * (xc - xa)) / (xb - xa);
      // the mean distance to the right border of the pixel is its covered width
      const std::int32_t area = (part * (2 * xc - xa - xe)) / 32;
      cell[0] = static_cast<std::uint16_t>(cell[0] + static_cast<std::uint32_t>(area));
      cell[1] = static_cast<std::uint16_t>(cell[1] + static_cast<std::uint32_t>(4 * part - area));
      if (last) {
        return;
      }
      dy -= part;
      xa  = xc;
    }
  }


  /**
   * Add an edge to the cells of the band, or to the bounding box of the path
   * \param a Start of the edge in device space
   * \param b End of the edge in device space
   */
  void edge(const std::int32_t* a, const std::int32_t* b)
  {
    if (measure_) {
      // a path is closed, so every vertex is the end of an edge
      for (std::uint32_t i = 0U; i < 2U; ++i) {
        bound_[i]      = b[i] < bound_[i] ? b[i] : bound_[i];
        bound_[i + 2U] = b[i] > bound_[i + 2U] ? b[i] : bound_[i + 2U];
      }
      return;
    }
    // from the upper to the lower end, relative to the band
    const bool          down = a[1] < b[1];
    const std::int32_t* p    = down ? a : b;
    const std::int32_t* q    = down ? b : a;
    const std::int32_t  x0   = p[0] - left_ * 64;
    const std::int32_t  y0   = p[1] - row_ * 64;
    const std::int32_t  x1   = q[0] - left_ * 64;
    const std::int32_t  y1   = q[1] - row_ * 64;
    const std::int32_t  end  = y1 < rows_ * 64 ? y1 : rows_ * 64;
    std::int32_t y = y0 < 0 ? 0 : y0;
    if (y >= end) {
      return;
    }
    // x step of a y step in 17.15 format, a row is 1023 pixel wide at most
    const std::int32_t slope = ((x1 - x0) * 32768) / (y1 - y0);
    std::int32_t x = x0 + static_cast<std::int32_t>((static_cast<std::int64_t>(y - y0) * slope) >> 15U);
    while (y < end) {
      // the part of the edge inside of the row
      const std::int32_t yr = (y | 63) + 1;
      const std::int32_t yn = yr < end ? yr : end;
      const std::int32_t xn = yn == y1 ? x1 : x0 + static_cast<std::int32_t>((static_cast<std::int64_t>(yn - y0) * slope) >> 15U);
      cover(cell_ + static_cast<std::size_t>(y >> 6U) * static_cast<std::size_t>(cols_ + 2), x, xn, down ? yn - y : y - yn);
      x = xn;
      y = yn;
    }
  }


  /**
   * Draw the rows of the band and clear its cells
   * \param color Color of the path
   * \param evenodd Fill rule
   */
  void sweep(color_type color, bool evenodd)
  {
    std::uint16_t* cell = cell_;
    for (std::int32_t y = row_; y < row_ + rows_; ++y) {
      std::int32_t  sum   = 0;
      std::int32_t  start = 0;
      std::uint32_t last  = 0U;
      for (std::int32_t x = left_; x < left_ + cols_ + 2; ++x, ++cell) {
        sum  += static_cast<std::int16_t>(*cell);
        *cell = 0U;
        // coverage of the pixel by the fill rule, 0 to 256
        std::uint32_t c = static_cast<std::uint32_t>(evenodd ? sum & 511 : abs32(sum));
        c = c > 256U ? (evenodd ? 512U - c : 256U) : c;
#ifndef SVG_SUPPORT_ANTIALIASING
        c = c < 128U ? 0U : 256U;
#endif
        c = ((x < clip_[0]) || (x >= clip_[2])) ? 0U : c;
        if (c != last) {
          // pixels of the same coverage are one span
          if (last) {
            out_.span(static_cast<std::int16_t>(start), static_cast<std::int16_t>(x - 1), static_cast<std::int16_t>(y),
                      (color & 0x00FFFFFFU) | ((((color >> 24U) * last) >> 8U) << 24U));
          }
          start = x;
          last  = c;
        }
      }
    }
  }


  ///////////////////////////////////////////////////////////////////////////////
  // P A T H

  /**
   * Get a coordinate in device space
   * \param value Coordinate or length in user space
   * \param offset Device position of the origin, 0 for a length
   * \return Coordinate in 26.6 format, limited
   */
  std::int32_t device(fix_type value, std::int32_t offset) const
  {
    // 16.16 * 16.16 is 32.32, rounded to 26.6. The upper half tells if the product is in the range
    const std::int64_t product = static_cast<std::int64_t>(value) * scale_ + (1L << 25U);
    const std::int32_t upper   = static_cast<std::int32_t>(product >> 32U);
    return offset + (upper >= (LIMIT >> 6U) ? LIMIT : (upper < -(LIMIT >> 6U) ? -LIMIT : static_cast<std::int32_t>(product >> 26U)));
  }


  /**
   * Line from the actual point
   * \param p End point in device space
   */
  void line(const std::int32_t* p)
  {
    if ((p[0] != cur_[0]) || (p[1] != cur_[1])) {
      edge(cur_, p);
      cur_[0] = p[0];
      cur_[1] = p[1];
    }
  }


  /**
   * Trace a cubic bezier curve
   * \param p Start point, both control points and the end point in device space
   */
  void curve(const std::int32_t (*p)[2])
  {
    // 2^k steps: the distance of the chords to the curve is the second difference of the control points / 4^k at most
    std::int32_t bend = 0;
    for (std::uint32_t i = 0U; i < 4U; ++i) {
      bend |= abs32(p[i >> 1U][i & 1U] - 2 * p[(i >> 1U) + 1U][i & 1U] + p[(i >> 1U) + 2U][i & 1U]);
    }
    std::int32_t step = UNIT;
    for (; (bend > SVG_CFG_FLATNESS) && (step > (UNIT >> 10U)); bend >>= 2U) {
      step >>= 1U;
    }
    for (std::int32_t t = step; t < UNIT; t += step) {
      // the polynomial of the curve for both coordinates
      std::int32_t q[2];
      for (std::uint32_t i = 0U; i < 2U; ++i) {
        const std::int32_t a = p[0][i], b = p[1][i], c = p[2][i], d = p[3][i];
        q[i] = a + mul(t, 3 * (b - a) + mul(t, 3 * (a - 2 * b + c) + mul(t, d - a + 3 * (b - c))));
      }
      line(q);
    }
    line(p[3]);
  }


#ifdef SVG_SUPPORT_ARC

  /**
   * Square root of a 64 bit value
   * \param value Value
   * \return Square root, rounded down
   */
  static std::uint32_t root(std::uint64_t value)
  {
    std::uint64_t r = 0U;
    for (std::uint64_t bit = 1ULL << 62U; bit; bit >>= 2U) {
      if (value >= r + bit) {
        value -= r + bit;
        r = (r >> 1U) + bit;
      }
      else {
        r >>= 1U;
      }
    }
    return static_cast<std::uint32_t>(r);
  }


  /**
   * Divide two values to a quotient in 2.30 format
   * \param n Dividend
   * \param d Divisor, > 0
   * \return n / d, limited to the range -2 to 2
   */
  static std::int32_t fraction(std::int32_t n, std::uint32_t d)
  {
    const std::int32_t q = static_cast<std::int32_t>(divide(static_cast<std::uint32_t>(abs32(n)), d, 30U));
    return n < 0 ? -q : q;
  }


  /**
   * Trace an elliptical arc from the actual point. The axes of the ellipse are the axes of the document:
   * an ellipse which is rotated is not supported
   * \param radius X and y radius in user space
   * \param large True for the arc of more than a half turn
   * \param sweep True for the positive angle direction
   * \param end End point in device space
   */
  void arc(const fix_type* radius, bool large, bool sweep, const std::int32_t* end)
  {
    // radii in device space, and half of the chord in the space where the ellipse is the unit circle, 2.30 format
    std::int32_t  r[2], u[2], v[2];
    std::uint64_t square = 0U;
    for (std::uint32_t i = 0U; i < 2U; ++i) {
      r[i]    = abs32(device(radius[i], 0));
      u[i]    = fraction(cur_[i] - end[i], static_cast<std::uint32_t>(2 * r[i]));
      square += static_cast<std::uint64_t>(static_cast<std::int64_t>(u[i]) * u[i]);
    }
    if ((r[0] == 0) || (r[1] == 0) || (square == 0U)) {
      // no ellipse is a line, no chord is no arc
      line(end);
      return;
    }
    // The length of the half chord is the sine of the half angle of the arc, the distance of the center to the chord
    // is the cosine. Radii which are too small for the chord give a half turn, they are not scaled up
    const bool    half   = square >= (1ULL << 60U);
    std::uint32_t sine   = half ? static_cast<std::uint32_t>(UNIT) : root(square);
    std::int32_t  cosine = half ? 0 : static_cast<std::int32_t>(root((1ULL << 60U) - square));
    // the vector from the center to the start point: the center is on the left or on the right of the chord
    std::int32_t side = large != sweep ? -1 : 1;
    for (std::uint32_t i = 0U; i < 2U; ++i, side = -side) {
      v[i] = u[i] + side * mul(fraction(u[1U - i], sine), cosine);
    }
    const std::int32_t center[2] = { cur_[0] - mul(v[0], r[0]), cur_[1] - mul(v[1], r[1]) };
    // two steps of the half angle, which is halved until the chords of the steps are flat enough
    std::int32_t  s = static_cast<std::int32_t>(sine);
    std::int32_t  c = large ? -cosine : cosine;
    std::uint32_t steps = 2U;
    for (std::int32_t bend = r[0] | r[1]; (bend > SVG_CFG_FLATNESS) && (steps < 512U); bend >>= 2U) {
      s = static_cast<std::int32_t>(root(static_cast<std::uint64_t>(static_cast<std::int64_t>(UNIT) - c) << 29U));
      c = static_cast<std::int32_t>(root(static_cast<std::uint64_t>(static_cast<std::int64_t>(UNIT) + c) << 29U));
      steps *= 2U;
    }
    s = sweep ? s : -s;
    while (--steps) {
      // rotate the vector by one step, the sums are 64 bit: a vector of radii which are far too small is longer than 1
      const std::int64_t x = static_cast<std::int64_t>(v[0]) * c - static_cast<std::int64_t>(v[1]) * s;
      const std::int64_t y = static_cast<std::int64_t>(v[0]) * s + static_cast<std::int64_t>(v[1]) * c;
      v[0] = static_cast<std::int32_t>(x >> 30U);
      v[1] = static_cast<std::int32_t>(y >> 30U);
      const std::int32_t p[2] = { center[0] + mul(v[0], r[0]), center[1] + mul(v[1], r[1]) };
      line(p);
    }
    line(end);
  }

#endif


  /**
   * Trace the path
   * \param d Path data, a path which is not valid is traced up to the error
   */
  void trace(const slice_type& d)
  {
    // commands with the number of their values, the curves are the last: C S Q T
    static const char         COMMAND[] = "MLHVZACSQT";
    static const std::uint8_t COUNT[]   = { 2U, 2U, 1U, 1U, 0U, 7U, 6U, 4U, 4U, 2U };
    const char*   p = d.begin;
    fix_type      at[2]    = { 0, 0 };    // actual point
    fix_type      start[2] = { 0, 0 };    // start of the subpath
    fix_type      ctrl[2]  = { 0, 0 };    // last control point
    std::uint32_t last = 10U;             // last command, 10 for none
    char          cmd  = 0;
    for (;;) {
      while ((p < d.end) && (is_space(*p) || (*p == ','))) {
        ++p;
      }
      if (p >= d.end) {
        break;
      }
      const bool letter = static_cast<std::uint8_t>((*p | 0x20) - 'a') < 26U;
      if (letter) {
        cmd = *p++;
      }
      else if ((cmd | 0x20) == 'm') {
        // more coordinates behind a move are lines
        cmd = static_cast<char>(cmd - 1);
      }
      std::uint32_t i = 0U;
      while (COMMAND[i] && (COMMAND[i] != (cmd & ~0x20))) {
        ++i;
      }
      // a command which is not known, values behind a close or a path which doesn't begin with a move
      if (!COMMAND[i] || (!letter && (i == 4U)) || ((last == 10U) && (i != 0U))) {
        break;
      }
      // The values are read to the end of the array, so the end point is always the last pair and the control
      // points are in front of it. X coordinates have an even index, the value of a horizontal line too
      const bool arc_to = i == 5U;
      fix_type v[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
      std::uint32_t n = i == 2U ? 6U : 8U - COUNT[i];
      for (std::uint32_t end = n + COUNT[i]; n < end; ++n) {
#ifdef SVG_SUPPORT_ARC
        if (arc_to && ((n | 1U) == 5U)) {
          // the flags of an arc are single digits, which need no separator
          while ((p < d.end) && (is_space(*p) || (*p == ','))) {
            ++p;
          }
          if ((p >= d.end) || ((*p | 1) != '1')) {
            break;
          }
          v[n] = *p++ - '0';
        }
        else
#endif
        if (!number(p, d.end, v[n])) {
          break;
        }
        else if ((cmd & 0x20) && (!arc_to || (n > 5U))) {
          // relative to the actual point
          v[n] = static_cast<fix_type>(static_cast<std::uint32_t>(v[n]) + static_cast<std::uint32_t>(at[n & 1U]));
        }
      }
      if (n < (i == 2U ? 7U : 8U)) {
        // a value is missing
        break;
      }
      for (std::uint32_t j = 0U; j < 2U; ++j) {
        if ((i + j == 3U) || (i == 4U)) {
          // the coordinate which a horizontal or a vertical line doesn't have, and the end of a closed subpath
          v[j + 6U] = i == 4U ? start[j] : at[j];
        }
        if ((i == 7U) || (i == 9U)) {
          // S and T: the first control point is the reflection of the last one, if the last command was a curve of the same kind
          v[(i == 7U ? 2U : 4U) + j] = (last >> 1U) == (i >> 1U) ? static_cast<fix_type>(2U * static_cast<std::uint32_t>(at[j]) - static_cast<std::uint32_t>(ctrl[j])) : at[j];
        }
      }
      // the points in device space: the actual point, two control points and the end point
      std::int32_t q[4][2];
      for (std::uint32_t j = 0U; j < 2U; ++j) {
        q[0][j] = cur_[j];
        for (std::uint32_t k = 1U; k < 4U; ++k) {
          q[k][j] = device(v[2U * k + j], origin_[j]);
        }
        if (i > 7U) {
          // a quadratic curve is the cubic curve with the control points at 2/3 of the way to its control point
          q[1][j] = (q[0][j] + 2 * q[2][j]) / 3;
          q[2][j] = (q[3][j] + 2 * q[2][j]) / 3;
        }
        ctrl[j] = v[j + 4U];
        at[j]   = v[j + 6U];
      }
      if (i > 5U) {
        curve(q);
      }
      else if ((i == 0U) || (i == 4U)) {
        // a fill is always closed, a move begins the next subpath. Behind the last path the actual point is its first point
        line(first_);
        for (std::uint32_t j = 0U; j < 2U; ++j) {
          first_[j] = cur_[j] = q[3][j];
          start[j]  = at[j];
        }
      }
#ifdef SVG_SUPPORT_ARC
      else if (arc_to) {
        arc(v + 1, v[4] != 0, v[5] != 0, q[3]);
      }
#endif
      else {
        line(q[3]);
      }
      last = i;
    }
    line(first_);
  }


  /**
   * Render a path
   * \param d Path data
   * \param color Color of the path, alpha is its opacity
   * \param evenodd Fill rule
   */
  void fill(const slice_type& d, color_type color, bool evenodd)
  {
    // the first trace gives the bounding box
    measure_  = true;
    bound_[0] = bound_[1] = 8 * LIMIT;
    bound_[2] = bound_[3] = -8 * LIMIT;
    trace(d);
    measure_ = false;
    left_ = bound_[0] >> 6U;
    cols_ = ((bound_[2] + 63) >> 6U) - left_;
    const std::int32_t top    = (bound_[1] >> 6U) > clip_[1] ? (bound_[1] >> 6U) : clip_[1];
    const std::int32_t bottom = ((bound_[3] + 63) >> 6U) < clip_[3] ? ((bound_[3] + 63) >> 6U) : clip_[3];
    if ((cols_ <= 0) || (bottom <= top) || (left_ >= clip_[2]) || (left_ + cols_ <= clip_[0])) {
      // nothing of the path is visible
      return;
    }
    // the rows are rendered in bands, as many rows at once as the memory takes
    const std::size_t rows = cells_ / static_cast<std::size_t>(cols_ + 2);
    if ((cols_ > 1023) || (rows == 0U)) {
      result_ |= limit_ram;
      ++skipped_;
      return;
    }
    for (row_ = top; row_ < bottom; row_ += rows_) {
      rows_ = static_cast<std::size_t>(bottom - row_) < rows ? bottom - row_ : static_cast<std::int32_t>(rows);
      trace(d);
      sweep(color, evenodd);
    }
  }


  ///////////////////////////////////////////////////////////////////////////////
  // D O C U M E N T

  /**
   * Go to the next tag
   * \param name Name of the element of a start tag
   * \return 0 at the end of the document, 1 for a start tag, 2 for an end tag
   */
  std::uint32_t tag(slice_type& name)
  {
    for (;;) {
      while ((pos_ < end_) && (*pos_ != '<')) {
        ++pos_;
      }
      if (end_ - pos_ < 2) {
        return 0U;
      }
      const char c = *++pos_;
      if ((c != '!') && (c != '?') && (c != '/')) {
        name.begin = pos_;
        while ((pos_ < end_) && !is_space(*pos_) && (*pos_ != '>') && (*pos_ != '/')) {
          ++pos_;
        }
        name.end = pos_;
        return 1U;
      }
      // a comment ends with -->, anything else with >
      const bool comment = (c == '!') && (end_ - pos_ > 2) && (pos_[1] == '-');
      while ((pos_ < end_) && ((*pos_ != '>') || (comment && ((pos_[-1] != '-') || (pos_[-2] != '-'))))) {
        ++pos_;
      }
      if (c == '/') {
        return 2U;
      }
    }
  }


  /**
   * Get the next attribute of the actual start tag
   * \param name Name of the attribute
   * \param value Value of the attribute without its quotes, empty if it has none
   * \return False at the end of the tag
   */
  bool attr(slice_type& name, slice_type& value)
  {
    while ((pos_ < end_) && is_space(*pos_)) {
      ++pos_;
    }
    if ((pos_ >= end_) || (*pos_ == '>') || (*pos_ == '/')) {
      empty_ = (pos_ < end_) && (*pos_ == '/');
      return false;
    }
    // the name ends at the equals sign, the value is in single or double quotes
    name.begin = pos_;
    while ((pos_ < end_) && (*pos_ != '=') && (*pos_ != '>') && (*pos_ != '/')) {
      ++pos_;
    }
    name.end = value.begin = value.end = pos_;
    while ((name.end > name.begin) && is_space(name.end[-1])) {
      --name.end;
    }
    while ((pos_ < end_) && ((*pos_ == '=') || is_space(*pos_))) {
      ++pos_;
    }
    if ((pos_ < end_) && ((*pos_ == '"') || (*pos_ == '\''))) {
      const char quote = *pos_++;
      value.begin = pos_;
      while ((pos_ < end_) && (*pos_ != quote)) {
        ++pos_;
      }
      value.end = pos_;
      pos_ += pos_ < end_ ? 1 : 0;
    }
    return true;
  }


  /**
   * Read the attributes of the actual start tag
   * \param st Properties of the element, the properties of its parent on entry
   * \param d Path data of the element
   * \param root True for the root element, which has the size and the viewBox of the document
   */
  void attributes(style_type& st, slice_type& d, bool root)
  {
    static const char NAME[] = "d\0fill\0fill-rule\0color\0opacity\0fill-opacity\0display\0viewBox\0width\0height\0";
    bool       current = false;       // fill is currentColor, the color may be set behind it
    slice_type name    = { nullptr, nullptr };
    slice_type value   = { nullptr, nullptr };
    st.none = false;
    while (attr(name, value)) {
      const char* p = value.begin;
      const std::uint32_t id = find(name, NAME);
      if (id == 0U) {
        d = value;
      }
      else if (id == 1U) {
        const std::uint32_t keyword = find(value, "none\0currentColor\0");
        current = keyword == 1U;
        if (keyword == 0U) {
          st.fill = 0U;
        }
        else {
          color(value, st.fill);
        }
      }
      else if (id == 2U) {
        st.evenodd = find(value, "evenodd\0") == 0U;
      }
      else if (id == 3U) {
        color(value, st.color);
      }
      else if (id <= 5U) {
        // opacity and fill-opacity: the opacity of a group is given to its content
        st.opacity = static_cast<std::uint8_t>((st.opacity * (alpha(value) + 1U)) >> 8U);
      }
      else if (id == 6U) {
        st.none = find(value, "none\0") == 0U;
      }
      else if (root && (id <= 9U)) {
        // viewBox, width and height: four numbers or one number
        for (std::uint32_t i = 0U; i < (id == 7U ? 4U : 1U); ++i) {
          if (!number(p, value.end, id == 7U ? box_[i] : size_[id - 8U])) {
            box_[2] = id == 7U ? 0 : box_[2];
          }
        }
      }
    }
    if (current) {
      st.fill = st.color;
    }
  }


  /**
   * Render the content of the root element
   */
  void content()
  {
    style_type    stack[SVG_CFG_MAX_DEPTH + 1U];    // properties of the open elements
    std::uint32_t depth = 0U;                       // number of open elements
    std::uint32_t hide  = 0U;                       // depth of an open element which is left out with its content, 0 for none
    slice_type    name;
    stack[0] = root_;
    pos_     = body_;
    for (;;) {
      const std::uint32_t kind = tag(name);
      if ((kind == 0U) || ((kind == 2U) && (depth == 0U))) {
        // end of the document or of the root element
        break;
      }
      if (kind == 2U) {
        hide = hide == depth ? 0U : hide;
        --depth;
        continue;
      }
      if (!out_.progress()) {
        result_ |= aborted;
        break;
      }
      // path is rendered, g, svg and a are groups with content
      const std::uint32_t el = hide ? 255U : find(name, "path\0g\0svg\0a\0");
      slice_type d  = { nullptr, nullptr };
      style_type st = stack[hide ? 0U : depth];
      attributes(st, d, false);
      if ((el == 0U) && !st.none && (st.fill >> 24U) && st.opacity) {
        fill(d, (st.fill & 0x00FFFFFFU) | (static_cast<color_type>(st.opacity) << 24U), st.evenodd);
      }
      if (empty_) {
        continue;
      }
      ++depth;
      if (hide) {
        continue;
      }
      if ((el < 1U) || (el > 3U) || st.none) {
        hide = depth;
      }
      else if (depth > SVG_CFG_MAX_DEPTH) {
        hide     = depth;
        result_ |= limit_depth;
      }
      else {
        stack[depth] = st;
      }
    }
  }

public:

  /**
   * ctor
   * \param out Output
   * \param ram RAM buffer
   * \param size Size of the RAM buffer in bytes
   * \param native Not used, there are no native shapes
   */
  micro(output& out, void* ram, std::size_t size, bool native)
    : out_(out)
    , cell_(nullptr)
    , cells_(0U)
    , pos_(nullptr)
    , end_(nullptr)
    , body_(nullptr)
    , root_()
    , box_()
    , size_()
    , scale_(0)
    , origin_()
    , clip_()
    , first_()
    , cur_()
    , bound_()
    , left_(0)
    , cols_(0)
    , row_(0)
    , rows_(0)
    , measure_(false)
    , empty_(false)
    , result_(complete)
    , skipped_(0U)
  {
    (void)native;
    // a cell is 16 bit
    const std::size_t skew = static_cast<std::size_t>(reinterpret_cast<std::uintptr_t>(ram) & 1U);
    if (ram && (size > skew)) {
      cell_  = reinterpret_cast<std::uint16_t*>(static_cast<std::uint8_t*>(ram) + skew);
      cells_ = (size - skew) / 2U;
    }
  }


  /**
   * Open a document: read its root element
   * \param doc Document
   * \param len Length of the document in bytes
   * \return False if the document has no svg element as root
   */
  bool open(const char* doc, std::size_t len)
  {
    pos_ = doc;
    end_ = doc ? doc + len : doc;
    slice_type name;
    slice_type d = { nullptr, nullptr };
    if ((tag(name) != 1U) || (find(name, "svg\0") != 0U)) {
      result_ |= no_document;
      return false;
    }
    // initial values of the properties
    root_.fill    = root_.color = 0xFF000000U;
    root_.opacity = 255U;
    root_.evenodd = false;
    box_[2] = size_[0] = size_[1] = 0;
    attributes(root_, d, true);
    if ((box_[2] <= 0) || (box_[3] <= 0)) {
      // without a viewBox the size of the document is fitted
      box_[0] = box_[1] = 0;
      box_[2] = size_[0];
      box_[3] = size_[1];
    }
    for (std::uint32_t i = 0U; i < 2U; ++i) {
      // without a size the document has the size of its viewBox
      size_[i] = size_[i] > 0 ? size_[i] : box_[i + 2U];
    }
    body_ = (empty_ || root_.none) ? nullptr : pos_;
    return true;
  }


  /**
   * Get the size of the document
   * \param info Width and height in pixel at a scale of 1:1: the size of the root element or of its viewBox
   */
  void info(info_type& info) const
  {
    info.width  = static_cast<std::uint16_t>(size_[0] > 0 ? (static_cast<std::uint32_t>(size_[0]) + 0x8000U) >> 16U : 0U);
    info.height = static_cast<std::uint16_t>(size_[1] > 0 ? (static_cast<std::uint32_t>(size_[1]) + 0x8000U) >> 16U : 0U);
  }


  /**
   * Render the document into a rectangle
   * \param target Rectangle in device pixel, the viewBox is fitted into it and centered
   * \param clip Clipping in device pixel, nullptr for the rectangle
   */
  void render(const rect_type& target, const rect_type* clip)
  {
    // left, top, right and bottom of the rectangle and of the clipping
    const std::int32_t t[4] = { target.left, target.top, target.right, target.bottom };
    std::int32_t       c[4] = { t[0], t[1], t[2], t[3] };
    if (clip) {
      c[0] = clip->left;
      c[1] = clip->top;
      c[2] = clip->right;
      c[3] = clip->bottom;
    }
    if ((box_[2] <= 0) || (box_[3] <= 0)) {
      // a document without a size
      result_ |= no_document;
      return;
    }
    std::uint32_t scale = 0x7FFFFFFFU;
    for (std::uint32_t i = 0U; i < 2U; ++i) {
      if (t[i + 2U] <= t[i]) {
        return;
      }
      const std::uint32_t s = divide(static_cast<std::uint32_t>(t[i + 2U] - t[i]), static_cast<std::uint32_t>(box_[i + 2U]), 32U);
      scale         = s < scale ? s : scale;
      clip_[i]      = c[i] > t[i] ? c[i] : t[i];
      clip_[i + 2U] = c[i + 2U] < t[i + 2U] ? c[i + 2U] : t[i + 2U];
    }
    scale_ = static_cast<std::int32_t>(scale);
    for (std::uint32_t i = 0U; i < 2U; ++i) {
      // the middle of the viewBox is the middle of the rectangle
      origin_[i] = (t[i] + t[i + 2U]) * 32 - device(static_cast<fix_type>(static_cast<std::uint32_t>(box_[i]) + static_cast<std::uint32_t>(box_[i + 2U] / 2)), 0);
    }
    // the cells are cleared once, every band clears the cells it has used
    for (std::size_t i = 0U; i < cells_; ++i) {
      cell_[i] = 0U;
    }
    if (body_) {
      content();
    }
  }


  /**
   * Render the document at a position with a scale
   * \param x X position of the left of the document in device pixel
   * \param y Y position of the top of the document in device pixel
   * \param scale Scale factor in 16.16 format
   * \param clip Clipping in device pixel, nullptr for the size of the document
   */
  void render(std::int16_t x, std::int16_t y, scale_type scale, const rect_type* clip)
  {
    // the rectangle of the scaled document, its size is rounded to pixel
    std::int32_t end[2];
    scale_ = static_cast<std::int32_t>(scale < 0x7FFFFFFFU ? scale : 0x7FFFFFFFU);
    for (std::uint32_t i = 0U; i < 2U; ++i) {
      end[i] = (i ? y : x) + ((device(size_[i], 0) + 32) >> 6U);
      end[i] = end[i] < 32767 ? end[i] : 32767;
    }
    const rect_type target = { x, y, static_cast<std::int16_t>(end[0]), static_cast<std::int16_t>(end[1]) };
    render(target, clip);
  }


  /**
   * Get the result of the rendering
   * \return Result
   */
  inline result_type result() const
  {
    return result_;
  }


  /**
   * Get the number of paths which are left out
   * \return Number of paths
   */
  inline std::uint16_t skipped() const
  {
    return skipped_;
  }
};


} // namespace detail


///////////////////////////////////////////////////////////////////////////////
// R E N D E R E R

class renderer
{
#ifdef SVG_PROFILE_MICRO
  typedef detail::micro    engine_type;
#else
  typedef detail::document engine_type;
#endif

  output&       out_;       // output
  void*         ram_;       // RAM buffer
  std::size_t   size_;      // size of the RAM buffer in bytes
  std::uint16_t skipped_;   // number of elements which were left out by the last rendering
  bool          native_;    // native shapes of the output are used

public:

  /**
   * ctor
   * \param out Output which draws the document
   * \param ram RAM buffer, all memory which is needed for a rendering is taken from it. May be nullptr
   * \param ram_size Size of the RAM buffer in bytes. A document is rendered with any size, elements which need
   *                 more memory are left out. More memory makes the rendering faster
   */
  renderer(output& out, void* ram, std::size_t ram_size)
    : out_(out)
    , ram_(ram)
    , size_(ram_size)
    , skipped_(0U)
    , native_(false)
  { }


  /**
   * Get the size of a document
   * \param doc Document, it needs no terminating zero
   * \param len Length of the document in bytes
   * \param info Size of the document in pixel at a scale of 1:1
   * \return complete, or no_document if the buffer has no svg element
   */
  result_type info(const char* doc, std::size_t len, info_type& info)
  {
    engine_type d(out_, nullptr, 0U, false);
    info.width = info.height = 0U;
    if (d.open(doc, len)) {
      d.info(info);
    }
    return d.result();
  }


  /**
   * Render a document at a position with a scale factor
   * \param doc Document, it needs no terminating zero and is not modified
   * \param len Length of the document in bytes
   * \param x X position of the left of the document in device pixel
   * \param y Y position of the top of the document in device pixel
   * \param scale Scale factor in 16.16 format, see scale(). 1:1 is the size given by info()
   * \param clip Clipping in device pixel, nullptr to draw the complete document. A document without a size needs it
   * \return complete if the document is rendered completely, else a bit mask of the result values
   */
  result_type render(const char* doc, std::size_t len, std::int16_t x, std::int16_t y, scale_type scale = scale_one, const rect_type* clip = nullptr)
  {
    engine_type d(out_, ram_, size_, native_);
    if (d.open(doc, len)) {
      d.render(x, y, scale, clip);
    }
    skipped_ = d.skipped();
    return d.result();
  }


  /**
   * Render a document into a rectangle
   * The viewBox of the document is fitted into the rectangle as given by its preserveAspectRatio attribute
   * \param doc Document, it needs no terminating zero and is not modified
   * \param len Length of the document in bytes
   * \param target Rectangle in device pixel
   * \param clip Clipping in device pixel, nullptr to draw the complete document
   * \return complete if the document is rendered completely, else a bit mask of the result values
   */
  result_type render(const char* doc, std::size_t len, const rect_type& target, const rect_type* clip = nullptr)
  {
    engine_type d(out_, ram_, size_, native_);
    if (d.open(doc, len)) {
      d.render(target, clip);
    }
    skipped_ = d.skipped();
    return d.result();
  }


  /**
   * Enable the native shapes of the output: line(), circle() and disc()
   * Lines, circles and discs which fit to a native shape are offered to the output, see output::line().
   * Without native shapes all outputs get exactly the same pixels, this is the default
   * \param enable True to use native shapes
   */
  inline void native_shapes(bool enable = true)
  {
    native_ = enable;
  }


  /**
   * Get the number of elements which were left out by the last rendering, because of the limits of
   * the RAM buffer or of the nesting depth
   * \return Number of elements
   */
  inline std::uint16_t skipped() const
  {
    return skipped_;
  }
};


} // namespace svg

#endif  // _SVG_H_
