#!/usr/bin/env python3
###############################################################################
# \author (c) Marco Paland (info@paland.com)
#             2014-2026, PALANDesign Hannover, Germany
#
# \license The MIT License (MIT)
#
# This file is part of the vic library.
#
# \brief TTF to vic font header generator
#
# Rasterizes a TrueType/OpenType font with FreeType (freetype-py) into a vic
# proportional UNICODE font header (font::prop_ext_type chain, 1/2/4 bit per
# pixel, see src/font.h and the rendering in src/txr.h).
# The glyphs are rendered with the FreeType auto hinter in normal mode, which
# snaps the stems to the pixel grid in both directions, so a 1 pixel stem is
# one pixel column and not two half gray ones (the default TrueType interpreter
# only hints vertically, which blurs small sizes). Stems thinner than a pixel
# are darkened so that they become solid pixels (--darken).
# The anti aliased glyphs are sharpened after the quantization: faint thin
# strokes get the full level, a stroke split over two pixels is merged into
# one, the gray pixels beside straight stems are rounded to whole pixels and
# the umlauts get solid dots with a gap to the letter (--no-sharpen).
#
# Usage:
#   python tools/fontgen.py src/font/ttf/Montserrat-Regular.ttf --size 12 --bpp 2
#   python tools/fontgen.py font.ttf --size 24 --bpp 4 --ranges 20-7E,A0-FF --name MyFont_24 --out src/font/MyFont_24.h
#   python tools/fontgen.py font.ttf --size 16 --bpp 4 --preview font16.png   (PNG sheet of the generated glyphs)
#   python tools/fontgen.py font.ttf --size 14 --bpp 4 --fixed --name MyFont_fixed_14_aa4   (monospaced)
#   python tools/fontgen.py --selftest
#
# The line height (--size) is the vic 'ysize' of the font. The largest FreeType
# pixel size whose ascent + descent fits into the line height is used, the
# baseline is reported in the header. Glyphs the TTF doesn't contain are skipped.
#
# --fixed makes a monospaced font out of a proportional one: every glyph gets the
# same advance (the cell width, default the advance of '0'). Glyphs wider than
# the cell are rendered horizontally condensed to fit, all glyphs are centered
# in the cell.
#
# Requires Python 3, freetype-py and Pillow (pip install freetype-py pillow),
# Pillow is only needed for the --preview PNG.
#
###############################################################################

import argparse
import math
import os
import random
import sys
import unicodedata

try:
    import freetype
except ImportError:
    sys.exit("fontgen needs freetype-py: pip install freetype-py")


LICENSE = """///////////////////////////////////////////////////////////////////////////////
// \\author (c) Marco Paland (info@paland.com)
//             2014-2026, PALANDesign Hannover, Germany
//
// \\license The MIT License (MIT)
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
"""



###############################################################################
# bit packing (the exact layout txr::out() expects)

def bytes_per_row(xsize, bpp):
    """bytes per glyph row: rows are byte aligned, 1 + (xsize - 1) * bpp / 8"""
    return 1 + ((xsize - 1) * bpp) // 8 if xsize > 0 else 1


def pack(levels, xsize, ysize, bpp):
    """pack a row major list of intensity levels (0 .. 2^bpp - 1) MSB first, byte aligned rows"""
    bpr = bytes_per_row(xsize, bpp)
    data = bytearray(bpr * ysize)
    for y in range(ysize):
        for x in range(xsize):
            v = levels[y * xsize + x]
            data[y * bpr + ((x * bpp) >> 3)] |= v << ((8 - (x + 1) * bpp) % 8)
    return bytes(data)


def unpack(data, xsize, ysize, bpp):
    """inverse of pack(), returns the intensity levels"""
    bpr = bytes_per_row(xsize, bpp)
    mask = (1 << bpp) - 1
    return [(data[y * bpr + ((x * bpp) >> 3)] >> ((8 - (x + 1) * bpp) % 8)) & mask
            for y in range(ysize) for x in range(xsize)]


def expand(level, bpp):
    """8 bit intensity of a level, like txr: ((v + 1) << (8 - bpp)) - 1"""
    return ((level + 1) << (8 - bpp)) - 1 if level else 0


def quantize(coverage, bpp):
    """8 bit coverage to a bpp level, rounded"""
    levels = (1 << bpp) - 1
    return (coverage * levels + 127) // 255


###############################################################################
# rasterization

class Glyph(object):
    def __init__(self, code, xsize, ysize, xpos, ypos, xdist, data):
        self.code, self.xsize, self.ysize, self.xpos, self.ypos, self.xdist, self.data = code, xsize, ysize, xpos, ypos, xdist, data


class Face(object):
    """a FreeType face at one pixel size"""
    def __init__(self, path, px, bpp):
        self.face = freetype.Face(path)
        self.face.set_pixel_sizes(0, px)
        self.px = px
        self.family = (self.face.family_name or b'font').decode('latin-1').replace(' ', '')
        self.ascent = self.face.size.ascender // 64              # ascender line above the baseline
        # the auto hinter in normal mode snaps stems horizontally and vertically, mono rendering for 1 bpp
        self.flags = freetype.FT_LOAD_RENDER | freetype.FT_LOAD_FORCE_AUTOHINT | \
                     (freetype.FT_LOAD_TARGET_MONO if bpp == 1 else freetype.FT_LOAD_TARGET_NORMAL)

    def has(self, code):
        return self.face.get_char_index(code) != 0

    def advance(self, code):
        """unscaled advance of a char in 1/64 pixel"""
        self.face.set_transform(freetype.Matrix(0x10000, 0, 0, 0x10000), freetype.Vector(0, 0))
        self.face.load_char(code, self.flags)
        return self.face.glyph.advance.x

    def render(self, code, xscale=1.0):
        """render one char, returns (xsize, ysize, xpos, ypos, coverage, xdist). xpos/ypos are relative to the
        cursor at the top/left of the line (the ascender line is the top), coverage is 0 .. 255 row major,
        xsize/ysize are 0 for an empty glyph. xscale < 1 condenses the glyph horizontally"""
        self.face.set_transform(freetype.Matrix(int(round(xscale * 0x10000)), 0, 0, 0x10000), freetype.Vector(0, 0))
        self.face.load_char(code, self.flags)
        g = self.face.glyph
        bmp = g.bitmap
        xdist = int(round(g.advance.x / 64.0))
        if (bmp.width == 0) or (bmp.rows == 0):
            return 0, 0, 0, 0, [], xdist
        cov = []
        for y in range(bmp.rows):
            row = bmp.buffer[y * bmp.pitch:(y + 1) * bmp.pitch]
            if bmp.pixel_mode == freetype.FT_PIXEL_MODE_MONO:
                cov.extend(255 if (row[x >> 3] >> (7 - (x & 7))) & 1 else 0 for x in range(bmp.width))
            else:
                cov.extend(row[:bmp.width])
        return bmp.width, bmp.rows, g.bitmap_left, self.ascent - g.bitmap_top, cov, xdist


def ink_box(face, codes):
    """vertical ink extent (top, bottom) of the chars relative to the ascender line"""
    top, bottom = None, None
    for code in codes:
        if not face.has(code):
            continue
        xsize, ysize, xpos, ypos, cov, xdist = face.render(code)
        if ysize == 0:
            continue
        top = ypos if top is None else min(top, ypos)
        bottom = ypos + ysize if bottom is None else max(bottom, ypos + ysize)
    return top, bottom


def fit_font(path, size, bpp, codes):
    """largest FreeType pixel size whose glyphs (ink of the whole charset) fit into the line height.
    The font metrics (ascent + descent) of many TTFs contain a lot of leading, fitting the real ink
    gives considerably bigger glyphs for a given line height.
    Returns (face, pad): pad is the offset of the ascender line from the top of the line box"""
    for px in range(size * 2, 3, -1):
        face = Face(path, px, bpp)
        top, bottom = ink_box(face, codes)
        if (top is not None) and (bottom - top <= size):
            # center the ink in the line box
            pad = (size - (bottom - top)) // 2 - top
            return face, pad
    sys.exit("font doesn't fit into %d pixel" % size)


def stem_darkening(face, darken):
    """coverage scale factor so that a vertical stem becomes a solid pixel.
    At small sizes the stems of a regular weight are thinner than a pixel (e.g. 0.7 px), the hinter puts
    them into one pixel column but the coverage stays at 70 %, which quantizes to a dimmed gray level.
    The factor is the inverse of the peak coverage of the 'l' (or 'I', '|') stem, max 2.0; 1.0 for fonts
    whose stems already fill a pixel"""
    if darken != 'auto':
        return float(darken)
    for code in (ord('l'), ord('I'), ord('|'), ord('1')):
        if face.has(code):
            xsize, ysize, xpos, ypos, cov, xdist = face.render(code)
            if cov and max(cov) > 0:
                return min(2.0, 255.0 / max(cov))
    return 1.0


def fixed_cell(face, fixed):
    """cell width of a monospaced font: the advance of '0' (or the given width), 0 = proportional"""
    if not fixed:
        return 0
    if fixed != 'auto':
        return int(fixed)
    code = ord('0') if face.has(ord('0')) else ord('M')
    return int(round(face.advance(code) / 64.0))


def rasterize(path, size, bpp, ranges, darken='auto', fixed=None, sharp=True):
    codes = [c for lo, hi in ranges for c in range(lo, hi + 1)]
    face, pad = fit_font(path, size, bpp, codes)
    factor = stem_darkening(face, darken)
    cell = fixed_cell(face, fixed)
    glyphs = []
    missing = []
    clipped = 0
    for code in codes:
        if not face.has(code):
            missing.append(code)    # glyph not in the font
            continue
        if cell:
            # monospaced: condense glyphs wider than the cell, center the glyph in the cell
            adv = face.advance(code) / 64.0
            scale = min(1.0, cell / adv) if adv > 0 else 1.0
            xsize, ysize, xpos, ypos, cov, xdist = face.render(code, scale)
            for _ in range(4):
                if xsize <= cell:
                    break
                # the ink is still wider than the cell (negative side bearings, rounding), condense further
                scale *= (cell - 0.25) / xsize
                xsize, ysize, xpos, ypos, cov, xdist = face.render(code, scale)
            if xsize > 0:
                xpos = (cell - xsize) // 2
            xdist = cell
        else:
            xsize, ysize, xpos, ypos, cov, xdist = face.render(code)
        if factor != 1.0:
            cov = [min(255, int(c * factor + 0.5)) for c in cov]
        if ysize == 0:
            if (code not in (0x20, 0xA0)) and (xdist == 0):
                # not a space, no ink and no advance: an empty glyph, skip it (a blank with an advance stays,
                # like the all segments off '!' of DSEG)
                missing.append(code)
                continue
            glyphs.append(Glyph(code, 0, 0, 0, 0, xdist, b'\x00'))
            continue
        ypos += pad
        # clip rows outside the line box (accents above the ascender, deep descenders)
        rows = [cov[y * xsize:(y + 1) * xsize] for y in range(ysize)]
        if ypos < 0:
            rows = rows[-ypos:]
            ypos = 0
            clipped += 1
        if ypos + len(rows) > size:
            rows = rows[:size - ypos]
            clipped += 1
        ysize = len(rows)
        if ysize == 0:
            glyphs.append(Glyph(code, 0, 0, 0, 0, xdist, b'\x00'))
            continue
        if (xpos < -128) or (xpos + xsize > 127):
            sys.exit("glyph %04X exceeds the int8 x range" % code)
        if xdist > 255:
            sys.exit("glyph %04X advance %d exceeds 255" % (code, xdist))
        levels = [quantize(c, bpp) for row in rows for c in row]
        glyphs.append(Glyph(code, xsize, ysize, xpos, ypos, xdist, pack(levels, xsize, ysize, bpp)))
    if sharp and (bpp > 1):
        sharpen(glyphs, bpp)
    return glyphs, face.ascent + pad, clipped, missing, face, factor


###############################################################################
# sharpening of the quantized anti aliased glyphs (--no-sharpen switches it off)

UMLAUTS = { 0xC4: 0x41, 0xD6: 0x4F, 0xDC: 0x55, 0xE4: 0x61, 0xF6: 0x6F, 0xFC: 0x75 }    # umlaut: base letter


def sharpen_strokes(rows, bpp):
    """thin strokes of the level rows: a partial pixel of at least half intensity that is brighter than both
    neighbours across a stroke (a local maximum vertically or horizontally) gets the full level, a stroke split
    over two partial pixels (with darker outer neighbours) is merged into the brighter one, the coverage stays.
    Faint 1 pixel lines of the small sizes become solid"""
    full = (1 << bpp) - 1
    boost = (full + 1) // 2
    h, w = len(rows), len(rows[0]) if rows else 0
    at = lambda g, y, x: g[y][x] if 0 <= y < h and 0 <= x < w else 0
    out = [r[:] for r in rows]
    for y in range(h):
        for x in range(w):
            p = rows[y][x]
            if boost <= p < full and ((at(rows, y - 1, x) < p and at(rows, y + 1, x) < p) or
                                      (at(rows, y, x - 1) < p and at(rows, y, x + 1) < p)):
                out[y][x] = full
    for dy, dx in ((1, 0), (0, 1)):    # pixel pairs of a horizontal stroke, then of a vertical stroke
        g = [r[:] for r in out]
        for y in range(h - dy):
            for x in range(w - dx):
                y2, x2 = y + dy, x + dx
                a, b = g[y][x], g[y2][x2]
                if not (0 < a < full and 0 < b < full) or a + b < full:
                    continue
                lo = min(a, b)
                if at(g, y - dy, x - dx) < lo and at(g, y2 + dy, x2 + dx) < lo and out[y][x] == a and out[y2][x2] == b:
                    out[y][x], out[y2][x2] = (full, a + b - full) if a >= b else (a + b - full, full)
    return out


def snap_edges(rows, bpp):
    """straight stem edges: a partial pixel between a full pixel and a darker one is rounded to full or empty when
    it is part of a straight edge (at least 2 such pixels along the edge, all with the same level: the level of a
    curved side changes along it, curves stay anti-aliased), the stem width is a whole number of pixels: a 1.3 pixel
    stem is one solid column and not a solid column with a gray one beside.
    A partial pixel in the corner of two straight solid strokes (a bar above or below it, a stem beside it) is rounded
    too, the steps of diagonal strokes stay anti-aliased"""
    full = (1 << bpp) - 1
    tol = full // 7                                         # level difference along a straight edge
    h, w = len(rows), len(rows[0]) if rows else 0
    at = lambda y, x: rows[y][x] if 0 <= y < h and 0 <= x < w else 0
    out = [r[:] for r in rows]
    for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0)):      # side of the full neighbour
        sy, sx = abs(dx), abs(dy)                           # step along the edge
        edge = lambda y, x: 0 < at(y, x) < full and at(y + dy, x + dx) == full and at(y - dy, x - dx) < at(y, x)
        for y in range(h):
            for x in range(w):
                if not edge(y, x) or edge(y - sy, x - sx):
                    continue                                # no edge pixel or not the start of a run
                run = [(y, x)]
                while edge(run[-1][0] + sy, run[-1][1] + sx):
                    run.append((run[-1][0] + sy, run[-1][1] + sx))
                levels = [rows[ry][rx] for ry, rx in run]
                if (len(run) >= 2) and (max(levels) - min(levels) <= tol):
                    for ry, rx in run:
                        out[ry][rx] = full if 2 * rows[ry][rx] > full else 0
    for y in range(h):
        for x in range(w):
            p, u, d, l, r = rows[y][x], at(y - 1, x), at(y + 1, x), at(y, x - 1), at(y, x + 1)
            if 0 < p < full and (u == full) != (d == full) and (l == full) != (r == full) and \
               min(u, d) < p and min(l, r) < p:
                vy, hx = (-1 if u == full else 1), (-1 if l == full else 1)
                if at(y + vy, x - 1) == at(y + vy, x + 1) == full and at(y - 1, x + hx) == at(y + 1, x + hx) == full:
                    out[y][x] = full if 2 * p > full else 0
    # again until nothing changes: a stem with two gray columns beside it (a pixel becomes an edge after the first)
    return out if out == rows else snap_edges(out, bpp)


def solid_dots(g, base, bpp):
    """rebuild the dots of the umlaut glyph g = (xsize, ysize, xpos, ypos, rows) over its base letter: two solid
    square dots, symmetric to the center of the letter, with a 1 pixel gap to the letter and between the dots,
    the size from the coverage of the rendered dots. Small sizes render faint gray specks touching the letter"""
    full = (1 << bpp) - 1
    xsize, ysize, xpos, ypos, rows = g
    bxpos, bypos, brows = base[2], base[3], base[4]
    body_top = bypos + [i for i, r in enumerate(brows) if any(r)][0]
    ink = [bxpos + x for r in brows for x, v in enumerate(r) if v]
    c2 = min(ink) + max(ink)                                 # 2 * center of the letter
    dots = [(xpos + x, ypos + y, v) for y, r in enumerate(rows) for x, v in enumerate(r) if v and ypos + y < body_top]
    if not dots:
        return g
    half = lambda x, v: v * (0.5 if 2 * x == c2 else 1.0)    # a pixel on the center counts half for both dots
    left = [(x, half(x, v)) for x, y, v in dots if 2 * x <= c2]
    right = [(x, half(x, v)) for x, y, v in dots if 2 * x >= c2]
    if not left or not right:
        return g
    cx = lambda d: sum(x * v for x, v in d) / sum(v for _, v in d)
    cover = (sum(v for _, v in left) + sum(v for _, v in right)) / (2.0 * full)
    cy = sum(y * v for _, y, v in dots) / float(sum(v for _, _, v in dots))
    n = max(1, int(math.floor(math.sqrt(cover) + 0.5)))      # dot size in pixel
    s = (cx(right) - cx(left)) / 2
    xl = int(math.floor(c2 / 2.0 - s - (n - 1) / 2.0 + 0.5))
    while c2 - xl - (n - 1) - (xl + n) < 1:                  # 1 pixel gap between the dots
        xl -= 1
    xr = c2 - xl - (n - 1)
    bottom = min(int(math.floor(cy + (n - 1) / 2.0 + 0.5)), body_top - 2)
    top = max(0, bottom - n + 1)
    if bottom < top:
        return g                                             # no room above the letter
    cells = {}
    for y, r in enumerate(rows):
        for x, v in enumerate(r):
            if v and ypos + y >= body_top:
                cells[(xpos + x, ypos + y)] = v
    for y in range(top, bottom + 1):
        for x in list(range(xl, xl + n)) + list(range(xr, xr + n)):
            cells[(x, y)] = full
    x0 = min(xpos, min(x for x, _ in cells))
    x1 = max(xpos + xsize - 1, max(x for x, _ in cells))
    y0 = min(y for _, y in cells)
    y1 = max(ypos + ysize - 1, max(y for _, y in cells))
    return (x1 - x0 + 1, y1 - y0 + 1, x0, y0, [[cells.get((x, y), 0) for x in range(x0, x1 + 1)] for y in range(y0, y1 + 1)])


def sharpen(glyphs, bpp):
    """sharpen the thin strokes and the straight stem edges of all glyphs, solid umlaut dots"""
    grids = {}
    for g in glyphs:
        if g.xsize:
            levels = unpack(g.data, g.xsize, g.ysize, bpp)
            rows = sharpen_strokes([levels[y * g.xsize:(y + 1) * g.xsize] for y in range(g.ysize)], bpp)
            grids[g.code] = (g.xsize, g.ysize, g.xpos, g.ypos, rows)
    # the dots before the stem edges: a faint dot on top of a letter would look like the gray edge of its stem
    for umlaut, letter in UMLAUTS.items():
        if (umlaut in grids) and (letter in grids):
            grids[umlaut] = solid_dots(grids[umlaut], grids[letter], bpp)
    for g in glyphs:
        if g.code in grids:
            g.xsize, g.ysize, g.xpos, g.ypos, rows = grids[g.code]
            g.data = pack([v for r in snap_edges(rows, bpp) for v in r], g.xsize, g.ysize, bpp)
    return glyphs


def blocks_of(glyphs):
    """consecutive codes form one prop_ext block, returns [(first_index, last_index)]"""
    blocks = []
    start = 0
    for i in range(1, len(glyphs) + 1):
        if (i == len(glyphs)) or (glyphs[i].code != glyphs[i - 1].code + 1):
            blocks.append((start, i - 1))
            start = i
    return blocks


###############################################################################
# header output

def char_name(code):
    try:
        return unicodedata.name(chr(code))
    except ValueError:
        return ''


def write_header(path, name, glyphs, size, bpp, baseline, ttf, family, cell=0):
    aa = { 1: 'AA_NONE', 2: 'AA_2', 4: 'AA_4' }[bpp]
    guard = '_VIC_FONT_%s_H_' % name.upper()
    out = []
    w = out.append
    w(LICENSE)
    pitch = ('monospaced (%d pixel cell)' % cell) if cell else 'proportional'
    w('// \\brief %s, %d pixel line height, %s, UNICODE, %d bit per pixel\n' % (family, size, pitch, bpp))
    w('// Generated by tools/fontgen.py from %s, do not edit. The license of the\n' % os.path.basename(ttf))
    w('// font file applies to the glyph data.\n')
    w('//\n')
    w('///////////////////////////////////////////////////////////////////////////////\n\n')
    w('#ifndef %s\n#define %s\n\n#include "../font.h"\n\n\nnamespace vic {\nnamespace font {\n\n\n' % (guard, guard))
    w('class %s final : public font_type\n{\n  virtual const info_type& info() const\n  {\n' % name)
    # glyph data
    w('    static const std::uint8_t %s_none[1] = { 0x00 };\n\n' % name)
    for g in glyphs:
        if g.xsize == 0:
            continue
        w('    static const std::uint8_t %s_%04X[%d] = { /* code %04X, %s */\n' % (name, g.code, len(g.data), g.code, char_name(g.code)))
        bpr = bytes_per_row(g.xsize, bpp)
        for y in range(g.ysize):
            row = g.data[y * bpr:(y + 1) * bpr]
            w('      ' + ', '.join('0x%02X' % b for b in row) + (',' if y < g.ysize - 1 else '') + '\n')
        w('    };\n\n')
    # char info
    w('    static const charinfo_ext_type %s_charinfo[%d] = {\n' % (name, len(glyphs)))
    for i, g in enumerate(glyphs):
        data = ('%s_%04X' % (name, g.code)) if g.xsize else ('%s_none' % name)
        w('      { %3d, %3d, %4d, %4d, %3d, %s }%s /* code %04X, %s */\n' %
          (g.xsize, g.ysize, g.xpos, g.ypos, g.xdist, data, ',' if i < len(glyphs) - 1 else ' ', g.code, char_name(g.code)))
    w('    };\n\n')
    # blocks, the last block first so that the next pointers are defined
    blocks = blocks_of(glyphs)
    for k in range(len(blocks), 0, -1):
        first, last = blocks[k - 1]
        nxt = ('&%s_block%d' % (name, k + 1)) if k < len(blocks) else 'nullptr'
        w('    static const prop_ext_type %s_block%d = {\n' % (name, k))
        w('      0x%04X,                            // first character\n' % glyphs[first].code)
        w('      0x%04X,                            // last character\n' % glyphs[last].code)
        w('      &%s_charinfo[%d],%s// address of the first character\n' % (name, first, ' ' * max(1, 20 - len(name) - len(str(first)))))
        w('      %s%s// next block\n' % (nxt, ' ' * max(1, 35 - len(nxt))))
        w('    };\n\n')
    w('    static const info_type %s_info = {\n' % name)
    w('      %s | ENCODING_UNICODE | TYPE_PROP,%s// type of font\n' % (aa, ' ' * max(1, 11 - len(aa))))
    w('      %dU,%s// height of font (line)\n' % (size, ' ' * (37 - len(str(size)))))
    w('      %dU,%s// y distance (line advance)\n' % (size, ' ' * (37 - len(str(size)))))
    w('      %dU,%s// baseline\n' % (baseline, ' ' * (37 - len(str(baseline)))))
    w('      &%s_block1\n' % name)
    w('    };\n\n')
    w('    return %s_info;\n  }\n};\n\n\n} // namespace font\n} // namespace vic\n\n#endif  // %s\n' % (name, guard))
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(''.join(out))


###############################################################################
# preview

def write_preview(path, glyphs, size, bpp, baseline, scale=3, per_row=32):
    """PNG sheet of the glyphs decoded from the packed data, so it shows exactly what the header holds"""
    try:
        from PIL import Image
    except ImportError:
        sys.exit("the preview needs Pillow: pip install pillow")
    cell_w = max([g.xdist for g in glyphs] + [1]) + 2
    rows = (len(glyphs) + per_row - 1) // per_row
    im = Image.new('L', (per_row * cell_w, rows * (size + 2)), 40)
    px = im.load()
    for i, g in enumerate(glyphs):
        cx = (i % per_row) * cell_w + 1
        cy = (i // per_row) * (size + 2) + 1
        for x in range(g.xdist):            # line box of the glyph
            for y in range(size):
                px[cx + x, cy + y] = 64 if y != baseline else 96
        if g.xsize:
            levels = unpack(g.data, g.xsize, g.ysize, bpp)
            for y in range(g.ysize):
                for x in range(g.xsize):
                    v = expand(levels[y * g.xsize + x], bpp)
                    if v:
                        X, Y = cx + g.xpos + x, cy + g.ypos + y
                        if 0 <= X < im.width and 0 <= Y < im.height:
                            px[X, Y] = max(px[X, Y], v)
    im = im.resize((im.width * scale, im.height * scale), Image.NEAREST)
    im.save(path)


###############################################################################
# self test

def selftest():
    rnd = random.Random(1)
    for bpp in (1, 2, 4):
        for _ in range(200):
            xsize, ysize = rnd.randint(1, 40), rnd.randint(1, 40)
            levels = [rnd.randint(0, (1 << bpp) - 1) for _ in range(xsize * ysize)]
            assert unpack(pack(levels, xsize, ysize, bpp), xsize, ysize, bpp) == levels
            assert len(pack(levels, xsize, ysize, bpp)) == bytes_per_row(xsize, bpp) * ysize
    # the expansion matches txr: full level is 255, zero stays zero
    for bpp in (1, 2, 4):
        assert expand((1 << bpp) - 1, bpp) == 255 and expand(0, bpp) == 0
    assert quantize(255, 2) == 3 and quantize(0, 4) == 0 and quantize(128, 1) == 1 and quantize(100, 1) == 0
    # the Arial_std_12_aa2 '"' glyph: 3 x 2 pixel, rows 0xCC 0xC8 decode to 3,0,3 / 3,0,2
    assert unpack(b'\xCC\xC8', 3, 2, 2) == [3, 0, 3, 3, 0, 2]
    # sharpening: a faint 1 pixel line becomes solid, a line split over two pixels is merged into the brighter one
    assert sharpen_strokes([[0, 0, 0], [2, 2, 2], [0, 0, 0]], 2) == [[0, 0, 0], [3, 3, 3], [0, 0, 0]]
    assert sharpen_strokes([[0, 0, 0], [8, 8, 8], [8, 8, 8], [0, 0, 0]], 4) == [[0, 0, 0], [15, 15, 15], [1, 1, 1], [0, 0, 0]]
    assert sharpen_strokes([[1, 3, 3, 1]], 2) == [[1, 3, 3, 1]]
    # straight stem edges: the gray columns beside a stem are rounded to whole pixels, a lone gray pixel stays
    assert snap_edges([[4, 15, 9, 0]] * 3, 4) == [[0, 15, 15, 0]] * 3
    assert snap_edges([[4, 15, 1]], 4) == [[4, 15, 1]]
    assert snap_edges([[0, 15, 14, 2, 0]] * 2, 4) == [[0, 15, 15, 0, 0]] * 2
    curve = [[15, v, 0] for v in (9, 9, 6, 6, 6, 9, 9)]     # the inner side of a round '0'
    assert snap_edges(curve, 4) == curve
    assert snap_edges([[15, 15, 15], [15, 7, 0], [15, 0, 0]], 4) == [[15, 15, 15], [15, 0, 0], [15, 0, 0]]
    assert snap_edges([[15, 15, 0, 0], [7, 15, 15, 0], [0, 0, 15, 15]], 4) == [[15, 15, 0, 0], [7, 15, 15, 0], [0, 0, 15, 15]]
    print('selftest ok')


###############################################################################

def parse_ranges(text):
    ranges = []
    for part in text.split(','):
        lo, hi = part.split('-') if '-' in part else (part, part)
        ranges.append((int(lo, 16), int(hi, 16)))
    return ranges


def main():
    ap = argparse.ArgumentParser(description='TTF to vic font header generator')
    ap.add_argument('ttf', nargs='?', help='TrueType/OpenType font file')
    ap.add_argument('--size', type=int, help='line height in pixel (vic ysize)')
    ap.add_argument('--bpp', type=int, choices=(1, 2, 4), default=2, help='bit per pixel: 1 (mono), 2 or 4 (anti aliased)')
    ap.add_argument('--ranges', default='20-7E,A0-FF', help='hex code point ranges, default ASCII + Latin-1')
    ap.add_argument('--name', help='class name, default <Family>_<size>_aa<bpp>')
    ap.add_argument('--out', help='output header, default src/font/<name>.h')
    ap.add_argument('--darken', default='auto', help='stem darkening factor: auto (default, stems become solid pixels), 1 = off, or a factor like 1.5')
    ap.add_argument('--fixed', nargs='?', const='auto', help='monospaced: every glyph gets the same advance, the cell width in pixel, default the advance of \'0\'')
    ap.add_argument('--no-sharpen', dest='sharpen', action='store_false', help='keep the plain anti aliased glyphs: no solid thin strokes and umlaut dots')
    ap.add_argument('--preview', help='write a PNG preview sheet of the generated glyphs')
    ap.add_argument('--selftest', action='store_true', help='run the pack/unpack self test')
    args = ap.parse_args()

    if args.selftest:
        selftest()
        return
    if not args.ttf or not args.size:
        ap.error('ttf and --size are required')

    glyphs, baseline, clipped, missing, face, factor = rasterize(args.ttf, args.size, args.bpp, parse_ranges(args.ranges), args.darken, args.fixed, args.sharpen)
    cell = fixed_cell(face, args.fixed)
    name = args.name or '%s_%s%d_aa%d' % (face.family, 'fixed_' if cell else '', args.size, args.bpp)
    out = args.out or os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src', 'font', name + '.h')
    write_header(out, name, glyphs, args.size, args.bpp, baseline, args.ttf, face.family, cell)
    data = sum(len(g.data) for g in glyphs if g.xsize) + 8 * len(glyphs)
    print('%s: %d glyphs in %d blocks, baseline %d, FreeType size %d, stem darkening %.2f, %d clipped, about %d bytes -> %s' %
          (name, len(glyphs), len(blocks_of(glyphs)), baseline, face.px, factor, clipped, data, os.path.normpath(out)))
    if missing:
        print('  missing in the font, skipped: ' + ' '.join('%04X' % c for c in missing))
    if args.preview:
        write_preview(args.preview, glyphs, args.size, args.bpp, baseline)


if __name__ == '__main__':
    main()
