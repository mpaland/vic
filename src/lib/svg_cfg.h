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
// \brief svg renderer configuration of vic
// This is the configuration template of SVGIN (https://github.com/mpaland/svgin)
// with the micro profile set: the smallest renderer for icons out of filled paths.
// widget/svg.h defines SVG_INCLUDE_CONFIG_H and so takes this file. Set another
// profile below for more sophisticated icons at a bigger code footprint, see
// https://github.com/mpaland/svgin#icon-or-micro-profile
// All settings are optional, a setting which is not defined has its default.
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _SVG_CFG_H_
#define _SVG_CFG_H_


///////////////////////////////////////////////////////////////////////////////
// L I M I T S

// maximum nesting depth of rendered elements, deeper elements are left out
// every level in use takes one state out of the RAM buffer
// default: 12
//#define SVG_CFG_MAX_DEPTH             12U

// number of colors of a gradient, 2 to 256, every color takes 4 byte of the RAM buffer
// default: 64
//#define SVG_CFG_GRADIENT_LUT_SIZE     64U

// number of cached element ids, every id takes 8 byte of the RAM buffer, 0 for no cache
// default: 8
//#define SVG_CFG_ID_CACHE_SIZE         8U

// maximum number of values of a dash array, longer arrays are drawn as solid stroke
// default: 12
//#define SVG_CFG_MAX_DASHES            12U

// work limit of a rendering: how many times every byte of the document may be
// parsed and every pixel of the target may be covered, rendering stops beyond
// default: 256
//#define SVG_CFG_WORK_BUDGET           256U


///////////////////////////////////////////////////////////////////////////////
// R E N D E R I N G

// maximum distance of a flattened curve to the true curve in 1/64 pixel
// default: 16 (1/4 pixel)
//#define SVG_CFG_FLATNESS              16

// resolution for the unit conversion of the document size in dots per inch
// default: 96
//#define SVG_CFG_DPI                   96

// language of the user for the systemLanguage attribute
// default: "en"
//#define SVG_CFG_LANGUAGE              "en"


///////////////////////////////////////////////////////////////////////////////
// F E A T U R E S
//
// every switch removes the according code, see doc/features.md for the sizes

// Both profiles render icons, they differ in what an icon may contain:
//
//                    SVG_PROFILE_ICON               SVG_PROFILE_MICRO
//   renderer         the complete one, reduced      an own small one
//   code             20 to 27 KB                    4 to 5 KB
//   elements         paths, shapes, groups          paths and groups
//   paint            fill and stroke, one color     fill, one color
//   transform        yes                            no
//   icons            as they come, e.g. stroked     prepared once: shapes, transformations
//                    line icons                     and strokes converted to filled paths
//
// So take the icon profile for icons as they come out of an icon set or a drawing
// program, and the micro profile if the icons are filled paths or are prepared once
// with an optimizer (e.g. SVGO) and an outline of the strokes. Anything which a
// profile can't render is left out, the rest of the icon is drawn.

// micro profile: the smallest renderer with 4 to 5 KB of code, for the filled paths of
// an icon. Of the switches below only the ones for arcs, for color keywords and for
// anti aliasing have an effect
#define SVG_PROFILE_MICRO

// profile for small icons: the complete renderer with all switches which are marked
// with (icon) set. Paths, basic shapes, groups and transformations with fills and
// strokes of one color are left, more switches can be set in addition
//#define SVG_PROFILE_ICON

// (icon) linear and radial gradients, the color behind the reference is painted
//#define SVG_DISABLE_SUPPORT_GRADIENT

// (icon) solidColor element, the color behind the reference is painted
//#define SVG_DISABLE_SUPPORT_SOLID_COLOR

// strokes, only fills are rendered
//#define SVG_DISABLE_SUPPORT_STROKE

// (icon) dashed strokes, strokes are solid
//#define SVG_DISABLE_SUPPORT_DASH

// elliptical arc path command, an arc is a line
//#define SVG_DISABLE_SUPPORT_ARC

// basic shapes rect, circle, ellipse, line, polyline and polygon, only paths are rendered
//#define SVG_DISABLE_SUPPORT_SHAPES

// (icon) native shapes of the output: line(), circle() and disc()
//#define SVG_DISABLE_SUPPORT_NATIVE_SHAPES

// transform attribute
//#define SVG_DISABLE_SUPPORT_TRANSFORM

// anti aliasing, pixels are opaque
//#define SVG_DISABLE_SUPPORT_ANTIALIASING

// (icon) style attribute
//#define SVG_DISABLE_SUPPORT_STYLE_ATTR

// (icon) extended color keywords, the 16 basic keywords stay
//#define SVG_DISABLE_SUPPORT_COLOR_NAMES

// (icon) use element
//#define SVG_DISABLE_SUPPORT_USE

// (icon) conditional processing, a switch element renders its first child
//#define SVG_DISABLE_SUPPORT_CONDITIONAL

// (icon) units of the document size, the size is taken as pixel
//#define SVG_DISABLE_SUPPORT_UNITS

// (icon) preserveAspectRatio attribute, a viewBox is fitted and centered
//#define SVG_DISABLE_SUPPORT_ASPECT_RATIO


#endif  // _SVG_CFG_H_
