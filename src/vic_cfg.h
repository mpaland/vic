///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2001-2016, PALANDesign Hannover, Germany
//
// \license The MIT License (MIT)
//
// This file is part of the vic library.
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
// \brief Global library configuration
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_CFG_H_
#define _VIC_CFG_H_

// defines the internal working stack size of the fill function
// the size is dynamically allocated on the cpu stack for the runtime of the fill function 
// a default of 64 should be okay, but if the fill of complex objects is incomplete,
// increase this value
#define VIC_GPR_FILL_STACK_SIZE   64

// max width in pixel of a rendered vector font glyph, wider glyphs are clipped
// the text renderer allocates a row buffer of (VIC_TXR_VECTOR_MAX_WIDTH + 1) * 2 byte on the cpu stack
#define VIC_TXR_VECTOR_MAX_WIDTH  128

// 1 keeps the ASCII chars (20-7E) of the vector fonts (src/font/*_vec.h) only, without the chars beyond ASCII
// (Latin-1: umlauts, accents, symbols), that is less than half of the font data, e.g. 11 KB instead of 27 KB
#define VIC_FONT_VECTOR_ASCII_ONLY  0

// Micro profile: the smallest renderer with 4 to 5 KB of code, for the filled paths of
// an icon. Of the switches below only the ones for arcs, for color keywords and for anti aliasing have an effect
// If this doesn't render all parts, use the SVG_PROFILE_ICON profile
// All other options are default
#define SVG_PROFILE_MICRO

// Profile for small icons: the complete renderer with all switches which are marked with (icon) set.
// Paths, basic shapes, groups and transformations with fills and strokes of one color are left, more switches can be set in addition
// This is not used as default here
//#define SVG_PROFILE_ICON

// Image decoders (lib/vicpic.h) of the image widget
// The decoders of the arrays of a program are switched on: raw pixels (render_raw()) and XPM (render_xpm(), also the
// icons of the button and the message box). To take them out, define VICPIC_DISABLE_SUPPORT_RAW / _XPM
// The decoders of the image files are switched off by default, so the image widget has no code for them
// To switch a decoder on, remove its define. ICO takes the decoder of PNG and / or BMP, one of them has to be on with it
// The code size is about 9 KB for JPEG, 10 KB for PNG, 6 KB for BMP, 4 KB for XPM and 4.5 KB for GIF (x86-64, -Os)
#define VICPIC_DISABLE_SUPPORT_JPEG
#define VICPIC_DISABLE_SUPPORT_PNG
#define VICPIC_DISABLE_SUPPORT_BMP
#define VICPIC_DISABLE_SUPPORT_ICO
#define VICPIC_DISABLE_SUPPORT_GIF

// Smooth scaling of images: the source area of a target pixel is averaged if an image is scaled down, and a target
// pixel is mixed out of the four pixels around it if the image is scaled up, instead of taking the nearest pixel.
// That makes a scaled image look much better. It is slower, takes about 3 KB of code (5 KB with JPEG)
// and 4 byte per pixel of the target width out of the RAM buffer of the decoder (without them only the pixels of a row
// are averaged, and an image which is scaled up takes the nearest pixel)
// Switched off by default, remove the define to switch it on
#define VICPIC_DISABLE_SUPPORT_SMOOTH

// define this globally (e.g. gcc -DVIC_INCLUDE_CONFIG_H ...) to include the
// vic_config.h header file of the application, it has only what differs from the defaults above (#undef and #define)
// default: undefined
#ifdef VIC_INCLUDE_CONFIG_H
#include "vic_config.h"
#endif

#endif  // _VIC_CFG_H_
