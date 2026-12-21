#!/usr/bin/env python3
"""Generates test/vicpic_data.h, the test images of the vicpic decoders (src/lib/vicpic.h).

Every image is a small file of one format variant together with its expected pixels.
BMP, PNG, ICO, XPM and GIF are written by this script, so the expected pixels are known by
construction. JPEG is written and decoded by Pillow, its expected pixels have a tolerance.

Run from anywhere: python tools/vicpicgen.py
"""

import struct
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / 'test' / 'vicpic_data.h'

COMPLETE, NEED_DATA, UNSUPPORTED, CORRUPT, LIMIT_RAM = range(5)
RESULT = ['vicpic::complete', 'vicpic::need_data', 'vicpic::unsupported', 'vicpic::corrupt', 'vicpic::limit_ram']

W, H = 21, 13       # size of the standard test image, odd to get padded rows


###############################################################################
# source images: lists of (r, g, b, a), row by row from the top

def rgb_image(w=W, h=H):
    px = []
    for y in range(h):
        for x in range(w):
            r = x * 255 // max(w - 1, 1)
            g = y * 255 // max(h - 1, 1)
            b = (x * 37 + y * 91) & 255
            if (x // 3 + y // 2) % 5 == 0:
                r, b = 255 - r, 255 - b
            px.append((r, g, b, 255))
    return px


def rgba_image(w=W, h=H):
    px = []
    for i, (r, g, b, _) in enumerate(rgb_image(w, h)):
        x, y = i % w, i // w
        a = (0, 255, 128, x * 255 // max(w - 1, 1))[(x // 4 + y // 3) % 4]
        px.append((r, g, b, a))
    return px


def gray_image(w=W, h=H):
    return [((x * 13 + y * 29 + (x * y) // 2) & 255,) * 3 + (255,) for y in range(h) for x in range(w)]


def palette(n):
    return [((i * 67) & 255, (i * 151 + 40) & 255, (255 - i * 29) & 255) for i in range(n)]


def index_image(n, w=W, h=H):
    return [(x + 2 * y + (x * y) // 3) % n for y in range(h) for x in range(w)]


def argb(px):
    """Expected pixels, a transparent pixel is not drawn."""
    return [((a << 24) | (r << 16) | (g << 8) | b) if a else 0 for (r, g, b, a) in px]


###############################################################################
# BMP

def bmp_rows(w, h, bpp, values):
    """Pack the pixel values into rows of 4 byte alignment, in the order of the values."""
    stride = ((w * bpp + 31) // 32) * 4
    out = bytearray()
    for y in range(h):
        row = bytearray(stride)
        for x in range(w):
            v = values[y * w + x]
            if bpp <= 8:
                bit = x * bpp
                row[bit // 8] |= v << (8 - bpp - bit % 8)
            else:
                row[x * bpp // 8:(x + 1) * bpp // 8] = v.to_bytes(bpp // 8, 'little')
        out += row
    return bytes(out)


def bmp_file(w, h, bpp, body, pal=None, compression=0, masks=None, topdown=False, core=False, size=40, used=0, gap=0):
    if core:
        info = struct.pack('<IHHHH', 12, w, h, 1, bpp)
        table = b''.join(bytes((b, g, r)) for (r, g, b) in pal or [])
    else:
        info = struct.pack('<IiiHHIIiiII', size, w, -h if topdown else h, 1, bpp, compression, len(body), 2835, 2835, used, 0)
        if masks:
            info += b''.join(struct.pack('<I', m) for m in masks)
        if size > 40:
            info = info.ljust(size, b'\0')
        table = b''.join(bytes((b, g, r, 0)) for (r, g, b) in pal or [])
    offset = 14 + len(info) + len(table) + gap
    return b'BM' + struct.pack('<IHHI', offset + len(body), 0, 0, offset) + info + table + bytes(gap) + body


def flip(values, w, h):
    return [v for y in reversed(range(h)) for v in values[y * w:(y + 1) * w]]


def bmp_indexed(bpp, **kw):
    n = 1 << bpp
    pal = palette(n)
    idx = index_image(n)
    ref = argb([pal[i] + (255,) for i in idx])
    used = kw.pop('used', 0)
    if used:
        # less colors in the file than the bit depth has: the missing ones are black
        ref = argb([(pal[i] if i < used else (0, 0, 0)) + (255,) for i in idx])
        pal = pal[:used]
    return bmp_file(W, H, bpp, bmp_rows(W, H, bpp, flip(idx, W, H)), pal, used=used, **kw), ref


def bmp_true(bpp, topdown=False, **kw):
    px = rgb_image()
    values = [(r << 16) | (g << 8) | b | ((x * 7 & 255) << 24 if bpp == 32 else 0) for x, (r, g, b, a) in enumerate(px)]
    body = bmp_rows(W, H, bpp, values if topdown else flip(values, W, H))
    return bmp_file(W, H, bpp, body, topdown=topdown, **kw), argb(px)


def to_bits(v, bits):
    """Channel value of 8 bit as a bit field."""
    return v >> (8 - bits) if bits <= 8 else (v << (bits - 8)) | (v & ((1 << (bits - 8)) - 1))


def from_bits(v, bits):
    """Expected channel value of a bit field: small fields are repeated to fill the byte."""
    if bits >= 8:
        return v >> (bits - 8)
    v <<= 8 - bits
    s = bits
    while s < 8:
        v |= v >> s
        s += bits
    return v & 255


def bmp_fields(bpp, bits, alpha=0, **kw):
    """Bit fields of red, green and blue with the given bits each, alpha above them."""
    px = rgba_image() if alpha else rgb_image()
    rb, gb, bb = bits
    values, ref = [], []
    for (r, g, b, a) in px:
        r, g, b, a = to_bits(r, rb), to_bits(g, gb), to_bits(b, bb), to_bits(a, alpha) if alpha else 0
        values.append((a << (rb + gb + bb)) | (r << (gb + bb)) | (g << bb) | b)
        ref.append((from_bits(r, rb), from_bits(g, gb), from_bits(b, bb), from_bits(a, alpha) if alpha else 255))
    masks = [((1 << rb) - 1) << (gb + bb), ((1 << gb) - 1) << bb, (1 << bb) - 1]
    if alpha:
        masks.append(((1 << alpha) - 1) << (rb + gb + bb))
    return bmp_file(W, H, bpp, bmp_rows(W, H, bpp, flip(values, W, H)), masks=masks, **kw), argb(ref)


def rle_encode(idx, w, h, bpp, holes=()):
    """Run length encode palette indexes (RLE8 or RLE4), the rows are bottom up. Holes are skipped by deltas."""
    out = bytearray()
    for y in reversed(range(h)):
        row = idx[y * w:(y + 1) * w]
        x = 0
        while x < w:
            if (x, y) in holes:
                n = 1
                while x + n < w and (x + n, y) in holes:
                    n += 1
                out += bytes((0, 2, n, 0))
                x += n
                continue
            n = 1
            while x + n < w and n < 255 and row[x + n] == row[x] and (x + n, y) not in holes:
                n += 1
            if n >= 2:
                out += bytes((n, row[x] * 17 if bpp == 4 else row[x]))
                x += n
                continue
            # literals up to the next run or hole
            n = 1
            while x + n < w and n < 255 and (x + n, y) not in holes and not (x + n + 1 < w and row[x + n] == row[x + n + 1]):
                n += 1
            lit = row[x:x + n]
            if n < 3:
                for v in lit:
                    out += bytes((1, v * 17 if bpp == 4 else v))
            else:
                if bpp == 4:
                    data = bytes((lit[i] << 4) | (lit[i + 1] if i + 1 < n else 0) for i in range(0, n, 2))
                else:
                    data = bytes(lit)
                out += bytes((0, n)) + data + bytes(len(data) & 1)
            x += n
        out += bytes((0, 0))
    out += bytes((0, 1))
    return bytes(out)


def bmp_rle(bpp, holes=False):
    n = 1 << bpp
    pal = palette(n)
    # an image with runs and with single pixels
    idx = [(x // 5 + y) % n if (y % 3) else (x * 7 + y) % n for y in range(H) for x in range(W)]
    hole = {(x, y) for y in range(4, 7) for x in range(6, 15)} if holes else set()
    ref = [0 if (i % W, i // W) in hole else argb([pal[v] + (255,)])[0] for i, v in enumerate(idx)]
    body = rle_encode(idx, W, H, bpp, hole)
    return bmp_file(W, H, bpp, body, pal, compression=1 if bpp == 8 else 2), ref


def bmp_alternate():
    """RLE4 run of two alternating colors, and a delta which moves over rows."""
    pal = palette(16)
    body = bytes((W, 0x1E, 0, 0)) * 2 + bytes((0, 2, 3, 2)) + bytes((5, 0x4A, 0, 0)) + bytes((0, 1))
    ref = [0] * (W * H)
    for y in (H - 1, H - 2):
        for x in range(W):
            ref[y * W + x] = argb([pal[14 if x & 1 else 1] + (255,)])[0]
    for i in range(5):
        ref[(H - 5) * W + 3 + i] = argb([pal[10 if i & 1 else 4] + (255,)])[0]
    return bmp_file(W, H, 4, body, pal, compression=2), ref


def bmp_images():
    images = [
        ('bmp_1', *bmp_indexed(1)),
        ('bmp_2', *bmp_indexed(2)),
        ('bmp_4', *bmp_indexed(4)),
        ('bmp_8', *bmp_indexed(8)),
        ('bmp_8_used', *bmp_indexed(8, used=20)),
        ('bmp_8_core', *bmp_indexed(8, core=True)),
        ('bmp_4_gap', *bmp_indexed(4, gap=7)),
        ('bmp_24', *bmp_true(24)),
        ('bmp_24_topdown', *bmp_true(24, topdown=True)),
        ('bmp_24_v5', *bmp_true(24, size=124)),
        ('bmp_32', *bmp_true(32)),
        ('bmp_16_565', *bmp_fields(16, (5, 6, 5), compression=3)),
        ('bmp_16_4444', *bmp_fields(16, (4, 4, 4), alpha=4, compression=6)),
        ('bmp_32_fields', *bmp_fields(32, (8, 8, 8), alpha=8, compression=3, size=108)),
        ('bmp_32_10bit', *bmp_fields(32, (10, 10, 10), compression=3)),
        ('bmp_rle8', *bmp_rle(8)),
        ('bmp_rle8_delta', *bmp_rle(8, holes=True)),
        ('bmp_rle4', *bmp_rle(4)),
        ('bmp_rle4_delta', *bmp_alternate()),
    ]

    # 16 bit without bit fields has 5 bits per color
    data, ref = bmp_fields(16, (5, 5, 5), compression=3)
    data = bytearray(data[:14 + 40] + data[14 + 52:])
    data[10:14] = struct.pack('<I', 14 + 40)
    data[30:34] = struct.pack('<I', 0)
    images.append(('bmp_16_555', bytes(data), ref))

    images = [(n, d, W, H, r, 0, COMPLETE) for (n, d, r) in images]
    good = bmp_true(24)[0]
    images += [
        ('bmp_bad_magic', b'BX' + good[2:], W, H, None, 0, CORRUPT),
        ('bmp_bad_size', good[:18] + struct.pack('<i', 0) + good[22:], W, H, None, 0, CORRUPT),
        ('bmp_bad_bpp', good[:28] + struct.pack('<H', 12) + good[30:], W, H, None, 0, UNSUPPORTED),
        ('bmp_jpeg', good[:30] + struct.pack('<I', 4) + good[34:], W, H, None, 0, UNSUPPORTED),
    ]
    return images


###############################################################################
# PNG

ADAM7 = [(0, 8, 0, 8), (4, 8, 0, 8), (0, 4, 4, 8), (2, 4, 0, 4), (0, 2, 2, 4), (1, 2, 0, 2), (0, 1, 1, 2)]
CHANNELS = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}


def png_chunk(name, data):
    return struct.pack('>I', len(data)) + name + data + struct.pack('>I', zlib.crc32(name + data))


def png_pack(samples, depth):
    if depth == 16:
        return b''.join(struct.pack('>H', s) for s in samples)
    if depth == 8:
        return bytes(samples)
    row = bytearray((len(samples) * depth + 7) // 8)
    for i, s in enumerate(samples):
        row[i * depth // 8] |= s << (8 - depth - i * depth % 8)
    return bytes(row)


def png_filter(kind, row, prev, bpp):
    out = bytearray(len(row))
    for i in range(len(row)):
        a = row[i - bpp] if i >= bpp else 0
        b = prev[i]
        c = prev[i - bpp] if i >= bpp else 0
        if kind == 4:
            pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
            p = a if pa <= pb and pa <= pc else (b if pb <= pc else c)
        else:
            p = (0, a, b, (a + b) // 2)[kind & 3]
        out[i] = (row[i] - p) & 255
    return bytes(out)


def png_raw(w, h, ctype, depth, px, interlace, filters):
    """Filtered rows of the image, px has the samples of every pixel."""
    bpp = max(1, CHANNELS[ctype] * depth // 8)
    raw = bytearray()
    n = 0
    for (x0, dx, y0, dy) in (ADAM7 if interlace else [(0, 1, 0, 1)]):
        if x0 >= w or y0 >= h:
            continue
        prev = None
        for y in range(y0, h, dy):
            row = png_pack([s for x in range(x0, w, dx) for s in px[y * w + x]], depth)
            kind = filters[n % len(filters)]
            n += 1
            raw += bytes((kind,)) + png_filter(kind & 7, row, prev or bytes(len(row)), bpp)
            prev = row
    return bytes(raw)


def png_file(w, h, ctype, depth, px, interlace=False, filters=(0, 1, 2, 3, 4), plte=None, trns=None, level=9, strategy=0,
             wbits=15, split=0, before=b'', after=b'', raw=None, damage=None):
    raw = png_raw(w, h, ctype, depth, px, interlace, filters) if raw is None else raw
    comp = zlib.compressobj(level, zlib.DEFLATED, wbits, 9, strategy)
    z = comp.compress(raw) + comp.flush()
    if damage:
        z = damage(z)
    out = b'\x89PNG\r\n\x1a\n' + png_chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, depth, ctype, 0, 0, 1 if interlace else 0)) + before
    if plte is not None:
        out += png_chunk(b'PLTE', b''.join(bytes(c) for c in plte))
    if trns is not None:
        out += png_chunk(b'tRNS', trns)
    for i in range(0, len(z), split or len(z)):
        out += png_chunk(b'IDAT', z[i:i + (split or len(z))])
    return out + after + png_chunk(b'IEND', b'')


def png_samples(px, ctype, depth):
    """Samples of 8 bit pixels for a color type and bit depth, and the expected pixels."""
    samples, ref = [], []
    for i, (r, g, b, a) in enumerate(px):
        v = (r, r, r, a) if ctype in (0, 4) else (r, g, b, a)
        if depth < 8:
            s = tuple(c >> (8 - depth) for c in v)
            e = tuple(c * (255 // ((1 << depth) - 1)) for c in s)
        elif depth == 8:
            s = e = v
        else:
            # the low byte is dropped by the decoder
            s = tuple((c << 8) | ((c * 37 + i) & 255) for c in v)
            e = v
        samples.append({0: s[:1], 2: s[:3], 4: (s[0], s[3]), 6: s}[ctype])
        ref.append(e if ctype in (4, 6) else e[:3] + (255,))
    return samples, ref


def png_plain(ctype, depth, w=W, h=H, key=None, **kw):
    px = (rgba_image if ctype in (4, 6) else (gray_image if ctype in (0, 4) else rgb_image))(w, h)
    if ctype == 4:
        px = [(r, r, r, a) for (r, g, b, a) in rgba_image(w, h)]
    samples, ref = png_samples(px, ctype, depth)
    trns = None
    if key is not None:
        # all pixels with the samples of the pixel 'key' are transparent
        trns = b''.join(struct.pack('>H', s) for s in samples[key])
        ref = [(0, 0, 0, 0) if s == samples[key] else e for s, e in zip(samples, ref)]
        if depth == 16:
            # a pixel which differs in the low byte only is not transparent
            other = (key + 3) % len(samples)
            samples[other] = tuple(s ^ 1 for s in samples[key])
            ref[other] = tuple(s >> 8 for s in samples[other])[:3] + (255,) if ctype == 2 else (samples[other][0] >> 8,) * 3 + (255,)
    return png_file(w, h, ctype, depth, samples, trns=trns, **kw), w, h, argb(ref)


def png_indexed(depth, alpha=None, colors=None, **kw):
    n = colors or (1 << depth)
    pal = palette(n)
    idx = index_image(n)
    alpha = alpha or []
    ref = argb([pal[i] + (alpha[i] if i < len(alpha) else 255,) for i in idx])
    return png_file(W, H, 3, depth, [(i,) for i in idx], plte=pal, trns=bytes(alpha) if alpha else None, **kw), W, H, ref


def lcg(seed):
    while True:
        seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF
        yield seed >> 16


def fnv(ref):
    h = 2166136261
    for v in ref:
        for s in (0, 8, 16, 24):
            h = ((h ^ ((v >> s) & 255)) * 16777619) & 0xFFFFFFFF
    return h


def png_big():
    """More than 32 KB of uncompressed data with matches of a long distance, the window wraps."""
    w, h = 120, 91
    rnd = lcg(7)
    tile = [[(next(rnd) & 255, next(rnd) & 255, next(rnd) & 255) for _ in range(w)] for _ in range(8)]
    px = []
    for y in range(h):
        for x in range(w):
            r, g, b = tile[y % 8][x] if (y // 8) % 3 != 1 else ((x * 2) & 255, (y * 2) & 255, (x + y) & 255)
            px.append((r, g, b, 255))
    return png_file(w, h, 2, 8, [p[:3] for p in px], filters=(0,)), w, h, argb(px)


def png_skew():
    """Literals with a skewed distribution: Huffman codes which are longer than the lookup table."""
    w, h = 64, 64
    rnd = lcg(99)
    px = []
    for _ in range(w * h):
        v, bits = 0, next(rnd)
        while bits & 1 and v < 255:
            v, bits = v + 1, bits >> 1
            if not bits:
                bits = next(rnd)
        v = (v * 37 + (next(rnd) & 1) * 128) & 255 if v > 9 else v
        px.append((v, v, v, 255))
    return png_file(w, h, 0, 8, [p[:1] for p in px], filters=(0,)), w, h, argb(px)


def png_far_match():
    """A zlib stream with a match which begins in front of the data: one literal, then length 3 at distance 5."""
    bits = []

    def code(value, n):
        # Huffman codes have the highest bit first, all other values the lowest
        bits.extend((value >> (n - 1 - i)) & 1 for i in range(n))

    def plain(value, n):
        bits.extend((value >> i) & 1 for i in range(n))

    plain(1, 1)                 # last block
    plain(1, 2)                 # fixed tables
    code(0x30 + 0x61, 8)        # literal
    code(1, 7)                  # length code 257: 3 bytes
    code(4, 5)                  # distance code 4: 5 or 6
    plain(0, 1)
    code(0, 7)                  # end of block
    bits += [0] * (-len(bits) % 8)
    return b'\x78\x9c' + bytes(sum(b << i for i, b in enumerate(bits[n:n + 8])) for n in range(0, len(bits), 8)) + bytes(4)


def png_images():
    text = png_chunk(b'tEXt', b'Comment\0vicpic test image') + png_chunk(b'gAMA', struct.pack('>I', 45455))
    images = []
    for depth in (1, 2, 4, 8, 16):
        images.append(('png_gray%d' % depth, *png_plain(0, depth)))
    for depth in (1, 2, 4, 8):
        images.append(('png_palette%d' % depth, *png_indexed(depth)))
    for ctype, name in ((2, 'rgb'), (4, 'graya'), (6, 'rgba')):
        for depth in (8, 16):
            images.append(('png_%s%d' % (name, depth), *png_plain(ctype, depth)))
    images += [
        ('png_gray2_key', *png_plain(0, 2, key=4)),
        ('png_gray8_key', *png_plain(0, 8, key=30)),
        ('png_gray16_key', *png_plain(0, 16, key=30)),
        ('png_rgb8_key', *png_plain(2, 8, key=100)),
        ('png_rgb16_key', *png_plain(2, 16, key=100)),
        ('png_palette8_alpha', *png_indexed(8, alpha=[0, 255, 128, 1, 254, 0, 77])),
        ('png_palette2_alpha', *png_indexed(2, alpha=[40, 0, 255, 200])),
        ('png_palette8_short', *png_indexed(8, colors=20)),
        ('png_rgba8_text', *png_plain(6, 8, before=text, after=text)),
    ]
    for kind in range(5):
        images.append(('png_filter%d' % kind, *png_plain(6, 8, filters=(kind,))))
        images.append(('png_filter%d_rgb16' % kind, *png_plain(2, 16, filters=(kind,))))
    images += [
        ('png_rgb8_interlace', *png_plain(2, 8, interlace=True)),
        ('png_gray1_interlace', *png_plain(0, 1, interlace=True)),
        ('png_gray2_interlace', *png_plain(0, 2, interlace=True)),
        ('png_palette4_interlace', *png_indexed(4, alpha=[0, 128], interlace=True)),
        ('png_rgba16_interlace', *png_plain(6, 16, interlace=True)),
        ('png_1x1', *png_plain(2, 8, 1, 1)),
        ('png_1x1_interlace', *png_plain(6, 8, 1, 1, interlace=True)),
        ('png_3x2_interlace', *png_plain(2, 8, 3, 2, interlace=True)),
        ('png_1x13_interlace', *png_plain(0, 4, 1, 13, interlace=True)),
        ('png_40x1_interlace', *png_plain(4, 8, 40, 1, interlace=True)),
        ('png_stored', *png_plain(2, 8, level=0)),
        ('png_fixed', *png_plain(2, 8, strategy=zlib.Z_FIXED)),
        ('png_split1', *png_plain(6, 8, split=1)),
        ('png_split5', *png_plain(2, 16, split=5, interlace=True)),
        ('png_window512', *png_plain(2, 8, 64, 48, wbits=9)),
        ('png_big', *png_big()),
        ('png_skew', *png_skew()),
    ]
    for (name, data, w, h, ref) in images:
        png_verify(name, data, w, h, ref)
    # big images are compared by a hash of their pixels
    images = [(n, d, w, h, ref if len(ref) < 4000 else fnv(ref), 0, COMPLETE) for (n, d, w, h, ref) in images]

    def bad(name, result, data):
        images.append((name, data, W, H, None, 0, result))

    good = png_plain(2, 8)[0]
    px = png_samples(rgb_image(), 2, 8)[0]
    bad('png_bad_signature', CORRUPT, b'\x89PNG\r\n\x1a\r' + good[8:])
    bad('png_bad_crc', CORRUPT, good[:29] + bytes((good[29] ^ 1,)) + good[30:])
    bad('png_bad_adler', CORRUPT, png_file(W, H, 2, 8, px, damage=lambda z: z[:-1] + bytes((z[-1] ^ 1,))))
    bad('png_bad_filter', CORRUPT, png_file(W, H, 2, 8, px, filters=(0, 5)))
    bad('png_bad_block', CORRUPT, png_file(W, H, 2, 8, px, level=0, damage=lambda z: z[:2] + bytes((z[2] | 6,)) + z[3:]))
    bad('png_bad_distance', CORRUPT, png_file(W, H, 2, 8, px, raw=b'', damage=lambda z: png_far_match()))
    bad('png_bad_depth', CORRUPT, png_file(W, H, 3, 16, [(0,)] * (W * H), plte=palette(4)))
    bad('png_bad_interlace', CORRUPT, good[:28] + b'\x02' + good[29:])
    bad('png_short', CORRUPT, png_file(W, H, 2, 8, px, raw=png_raw(W, H, 2, 8, px, False, (1,))[:300]))
    bad('png_no_header', CORRUPT, good[:8] + good[33:])
    bad('png_two_headers', CORRUPT, good[:33] + good[8:])
    bad('png_empty', CORRUPT, png_file(0, H, 2, 8, [], raw=b''))
    bad('png_huge', UNSUPPORTED, png_file(70000, 1, 0, 1, [], raw=b'\0' * 8752))
    return images


def png_verify(name, data, w, h, ref):
    """Compare the expected pixels with the decoding of Pillow, as far as it has the same result by design."""
    try:
        from PIL import Image
    except ImportError:
        return
    import io
    img = Image.open(io.BytesIO(data))
    if img.mode.startswith('I') or (img.mode == 'RGB' and 'transparency' in img.info and name.endswith('16_key')) or '16' in name:
        return
    got = img.convert('RGBA').tobytes()
    for i in range(w * h):
        r, g, b, a = got[4 * i:4 * i + 4]
        want = ref[i]
        if (want >> 24) != a or (a and (want & 0xFFFFFF) != ((r << 16) | (g << 8) | b)):
            raise SystemExit('%s: pixel %d is %s, expected %08X' % (name, i, (r, g, b, a), want))
    VERIFIED.append(name)


VERIFIED = []


###############################################################################
# ICO

def ico_file(images, kind=1):
    """Icon or cursor (kind 2) out of images (width, height, bpp, data)."""
    out = struct.pack('<HHH', 0, kind, len(images))
    offset = 6 + 16 * len(images)
    for (w, h, bpp, data) in images:
        out += struct.pack('<BBBBHHII', w & 255, h & 255, 0, 0, 1 if kind == 1 else 3, bpp if kind == 1 else 5, len(data), offset)
        offset += len(data)
    return out + b''.join(data for (_, _, _, data) in images)


def ico_mask(w, h):
    return [1 if (x + 2 * y) % 5 == 0 or (x < 3 and y > h - 4) else 0 for y in range(h) for x in range(w)]


def ico_dib(bpp, w=W, h=H, colors=0):
    """Bitmap of an icon: the header has the double height, the pixels are followed by the mask. Returns the expected pixels too."""
    info = struct.pack('<IiiHHIIiiII', 40, w, 2 * h, 1, bpp, 0, 0, 0, 0, colors, 0)
    mask = ico_mask(w, h)
    if bpp <= 8:
        n = colors or (1 << bpp)
        pal = palette(n)
        values = index_image(n, w, h)
        px = [pal[i] + (255,) for i in values]
        info += b''.join(bytes((b, g, r, 0)) for (r, g, b) in pal)
    elif bpp == 32:
        px = rgba_image(w, h)
        values = [(a << 24) | (r << 16) | (g << 8) | b for (r, g, b, a) in px]
    else:
        px = rgb_image(w, h)
        values = [(r << 16) | (g << 8) | b for (r, g, b, a) in px]
    ref = argb(px) if bpp == 32 else [0 if m else v for m, v in zip(mask, argb(px))]
    return info + bmp_rows(w, h, bpp, flip(values, w, h)) + bmp_rows(w, h, 1, flip(mask, w, h)), ref


def ico_images():
    images = []
    for bpp in (1, 4, 8, 24, 32):
        data, ref = ico_dib(bpp)
        images.append(('ico_%d' % bpp, ico_file([(W, H, bpp, data)]), W, H, ref, 0, COMPLETE))
    data, ref = ico_dib(8, colors=20)
    images.append(('ico_8_used', ico_file([(W, H, 8, data)]), W, H, ref, 0, COMPLETE))
    data, _, _, ref = png_plain(6, 8)
    images.append(('ico_png', ico_file([(W, H, 32, data)]), W, H, ref, 0, COMPLETE))
    data, ref = ico_dib(24)
    images.append(('ico_cur', ico_file([(W, H, 24, data)], kind=2), W, H, ref, 0, COMPLETE))

    # several sizes: 8 (4 bit), 16 (8 bit and 32 bit), 32 (PNG), 48 (24 bit) and 256 (a small PNG with a wrong entry)
    multi = [(8, 8, 4, ico_dib(4, 8, 8)[0]), (16, 16, 8, ico_dib(8, 16, 16)[0]), (16, 16, 32, ico_dib(32, 16, 16)[0]),
             (32, 32, 32, png_plain(6, 8, 32, 32)[0]), (48, 48, 24, ico_dib(24, 48, 48)[0]), (256, 256, 32, png_plain(2, 8, 5, 5)[0])]
    images.append(('ico_multi', ico_file(multi), 16, 16, ico_dib(32, 16, 16)[1], 0, COMPLETE))
    # the images are in the file in another order than in the directory
    swapped = bytearray(ico_file(multi[:2]))
    first, second = bytes(swapped[6:22]), bytes(swapped[22:38])
    swapped[6:22], swapped[22:38] = second, first
    images.append(('ico_order', bytes(swapped), 16, 16, ico_dib(8, 16, 16)[1], 0, COMPLETE))

    good = images[3][1]
    images += [
        ('ico_bad_type', good[:2] + b'\x03' + good[3:], W, H, None, 0, CORRUPT),
        ('ico_bad_reserved', b'\x01' + good[1:], W, H, None, 0, CORRUPT),
        ('ico_bad_offset', good[:18] + struct.pack('<I', 21) + good[22:], W, H, None, 0, CORRUPT),
        ('ico_empty', good[:4] + b'\0\0' + good[6:], W, H, None, 0, CORRUPT),
    ]
    return images


###############################################################################
# JPEG

ZIGZAG = [0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
          35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63]


def smooth_image(w, h):
    """Soft gradients: the decoders differ only a little in how they scale the colors of such an image."""
    return [(30 + 3 * x + y, 220 - 2 * x - 3 * y, 60 + 2 * y + x * x // 24, 255) for y in range(h) for x in range(w)]


def jpeg_pillow(px, w, h, gray=False, **kw):
    """File written by Pillow."""
    from PIL import Image
    import io
    img = Image.frombytes('RGB', (w, h), bytes(v for p in px for v in p[:3]))
    buf = io.BytesIO()
    (img.convert('L') if gray else img).save(buf, 'JPEG', **kw)
    return buf.getvalue()


def jpeg_ref(data, reduce=1):
    """Pixels like Pillow decodes them, also in a reduced size."""
    from PIL import Image
    import io
    img = Image.open(io.BytesIO(data))
    w, h = (img.width + reduce - 1) // reduce, (img.height + reduce - 1) // reduce
    if reduce > 1:
        img.draft(None, (max(img.width // reduce, 1), max(img.height // reduce, 1)))
    assert img.size == (w, h), (img.size, w, h)
    got = img.convert('RGB').tobytes()
    return w, h, [0xFF000000 | (got[3 * i] << 16) | (got[3 * i + 1] << 8) | got[3 * i + 2] for i in range(w * h)]


def jpeg_segments(data):
    """Segments (marker, content) of a file up to its scan."""
    pos, out = 2, []
    while True:
        n = struct.unpack('>H', data[pos + 2:pos + 4])[0]
        out.append((data[pos + 1], data[pos + 4:pos + 2 + n]))
        if data[pos + 1] == 0xDA:
            return out, data[pos + 2 + n:]
        pos += 2 + n


def jpeg_join(segments, scan):
    return b'\xFF\xD8' + b''.join(bytes((0xFF, m)) + struct.pack('>H', len(c) + 2) + c for (m, c) in segments) + scan


def jpeg_tables():
    """Quantization tables and Huffman tables (segment content and codes) which Pillow writes with a quality of 90."""
    quant, huff = {}, {}
    for marker, body in jpeg_segments(jpeg_pillow(rgb_image(8, 8), 8, 8, quality=90))[0]:
        while marker == 0xDB and body:
            quant[body[0]] = list(body[1:65])
            body = body[65:]
        while marker == 0xC4 and body:
            counts, codes, code, i = body[1:17], {}, 0, 0
            for length in range(1, 17):
                for _ in range(counts[length - 1]):
                    codes[body[17 + i]] = format(code, '0%db' % length)
                    code, i = code + 1, i + 1
                code <<= 1
            huff[body[0]] = (bytes(body[:17 + i]), codes)
            body = body[17 + i:]
    return quant, huff


def jpeg_encode(px, w, h, sampling, restart=0, sof=0xC0, wide=False, declared=None, extra=(), fill=b'', tables=True):
    """Own encoder for all what Pillow does not write: any sampling factors, restart intervals, tables of 16 bit,
    fill bytes in front of the markers. sampling has (horizontal, vertical) of every component."""
    import math
    quant, huff = jpeg_tables()
    ncomp = len(sampling)
    hmax, vmax = max(s[0] for s in sampling), max(s[1] for s in sampling)
    mw, mh = 8 * hmax, 8 * vmax
    cols, rows = -(-w // mw), -(-h // mh)
    fw, fh = cols * mw, rows * mh
    cosine = [[math.cos((2 * x + 1) * u * math.pi / 16) * (0.5 ** 0.5 if u == 0 else 1.0) / 2 for x in range(8)] for u in range(8)]

    def plane(i):
        """Component in the size of the MCUs, the border is repeated. Subsampled by the mean value."""
        full = []
        for y in range(fh):
            for x in range(fw):
                r, g, b = px[min(y, h - 1) * w + min(x, w - 1)][:3]
                full.append((0.299 * r + 0.587 * g + 0.114 * b,
                             -0.168736 * r - 0.331264 * g + 0.5 * b + 128,
                             0.5 * r - 0.418688 * g - 0.081312 * b + 128)[i])
        fx, fy = hmax // sampling[i][0], vmax // sampling[i][1]
        return fw // fx, [sum(full[(y * fy + j) * fw + x * fx + k] for j in range(fy) for k in range(fx)) / (fx * fy)
                          for y in range(fh // fy) for x in range(fw // fx)]

    def value(v):
        """Size and bits of a coefficient."""
        size = abs(v).bit_length()
        return size, format(v if v >= 0 else v + (1 << size) - 1, '0%db' % size) if size else ''

    def flush(bits):
        bits += '1' * (-len(bits) % 8)
        return bytes(int(bits[i:i + 8], 2) for i in range(0, len(bits), 8)).replace(b'\xFF', b'\xFF\x00')

    planes = [plane(i) for i in range(ncomp)]
    scan, bits, pred, count = b'', '', [0] * ncomp, 0
    for my in range(rows):
        for mx in range(cols):
            if restart and count and count % restart == 0:
                scan += flush(bits) + fill + bytes((0xFF, 0xD0 + (count // restart - 1) % 8))
                bits, pred = '', [0] * ncomp
            for i in range(ncomp):
                pw, data = planes[i]
                dc, ac, q = huff[min(i, 1)][1], huff[16 + min(i, 1)][1], quant[min(i, 1)]
                for by in range(sampling[i][1]):
                    for bx in range(sampling[i][0]):
                        x0, y0 = (mx * sampling[i][0] + bx) * 8, (my * sampling[i][1] + by) * 8
                        block = [data[(y0 + y) * pw + x0 + x] - 128 for y in range(8) for x in range(8)]
                        half = [sum(block[8 * y + x] * cosine[u][x] for x in range(8)) for y in range(8) for u in range(8)]
                        coef = [sum(half[8 * y + u] * cosine[v][y] for y in range(8)) for v in range(8) for u in range(8)]
                        zz = [int(round(coef[ZIGZAG[k]] / q[k])) for k in range(64)]
                        size, extra_bits = value(zz[0] - pred[i])
                        pred[i] = zz[0]
                        bits += dc[size] + extra_bits
                        run = 0
                        for k in range(1, 64):
                            if not zz[k]:
                                run += 1
                                continue
                            while run > 15:
                                bits += ac[0xF0]
                                run -= 16
                            size, extra_bits = value(zz[k])
                            bits += ac[(run << 4) | size] + extra_bits
                            run = 0
                        if run:
                            bits += ac[0]
            count += 1
    scan += flush(bits) + fill + b'\xFF\xD9'

    shown = declared or sampling
    segments = list(extra)
    for t in range(1 if ncomp == 1 else 2):
        segments.append((0xDB, bytes((0x10 | t,)) + b''.join(struct.pack('>H', v) for v in quant[t]) if wide else bytes((t,)) + bytes(quant[t])))
    segments.append((sof, struct.pack('>BHHB', 8, h, w, ncomp) + b''.join(bytes((i + 1, (shown[i][0] << 4) | shown[i][1], min(i, 1))) for i in range(ncomp))))
    if tables:
        segments += [(0xC4, huff[t][0]) for t in ((0, 16) if ncomp == 1 else (0, 16, 1, 17))]
    if restart:
        segments.append((0xDD, struct.pack('>H', restart)))
    segments.append((0xDA, bytes((ncomp,)) + b''.join(bytes((i + 1, min(i, 1) * 0x11)) for i in range(ncomp)) + b'\x00\x3F\x00'))
    out = jpeg_join(segments, scan)
    return out.replace(b'\xFF\xC4', fill + b'\xFF\xC4').replace(b'\xFF\xDA', fill + b'\xFF\xDA') if fill else out


def jpeg_images():
    """Returns the images and the images in reduced sizes."""
    images, reduced = [], []

    def add(name, data, tol, reduce_tol=None):
        w, h, ref = jpeg_ref(data)
        images.append((name, data, w, h, ref, tol, COMPLETE))
        for n in (2, 4, 8) if reduce_tol else ():
            rw, rh, ref = jpeg_ref(data, n)
            reduced.append(('%s_reduced%d' % (name, n), data, rw, rh, ref, reduce_tol, COMPLETE))

    def bad(name, result, data):
        images.append((name, data, W, H, None, 0, result))

    Y, C = (1, 1), (1, 1)
    BW, BH = 34, 21     # several MCUs of any subsampling, the last ones are not complete
    soft, big = smooth_image(W, H), smooth_image(BW, BH)
    # written by Pillow: gray, the usual subsamplings, own Huffman tables, restart markers, low and high quality
    add('jpeg_gray', jpeg_pillow(gray_image(), W, H, gray=True, quality=90), 2)
    add('jpeg_gray_soft', jpeg_pillow(big, BW, BH, gray=True, quality=90), 2, 4)
    add('jpeg_444', jpeg_pillow(rgb_image(), W, H, quality=90, subsampling=0), 3)
    add('jpeg_444_soft', jpeg_pillow(big, BW, BH, quality=90, subsampling=0), 3, 6)
    add('jpeg_422', jpeg_pillow(big, BW, BH, quality=90, subsampling=1), 8, 12)
    add('jpeg_420', jpeg_pillow(big, BW, BH, quality=90, subsampling=2), 8, 8)
    add('jpeg_420_small', jpeg_pillow(soft, W, H, quality=85, subsampling=2), 8)
    add('jpeg_420_optimize', jpeg_pillow(big, BW, BH, quality=95, subsampling=2, optimize=True), 8)
    add('jpeg_420_restart', jpeg_pillow(big, BW, BH, quality=90, subsampling=2, restart_marker_blocks=2), 8)
    add('jpeg_444_restart_rows', jpeg_pillow(rgb_image(), W, H, quality=90, subsampling=0, restart_marker_rows=1), 3)
    add('jpeg_444_low', jpeg_pillow(rgb_image(), W, H, quality=8, subsampling=0), 3)
    add('jpeg_444_best', jpeg_pillow(rgb_image(), W, H, quality=100, subsampling=0), 3)
    add('jpeg_gray_best', jpeg_pillow(gray_image(), W, H, gray=True, quality=100), 2)
    add('jpeg_one', jpeg_pillow([(200, 30, 90, 255)], 1, 1, quality=90), 3)
    add('jpeg_block', jpeg_pillow(smooth_image(8, 8), 8, 8, quality=90, subsampling=0), 3)

    # own encoder: other subsamplings, restart intervals, extended sequential with tables of 16 bit, fill bytes
    add('jpeg_411', jpeg_encode(big, BW, BH, ((4, 1), C, C)), 8, 10)
    add('jpeg_440', jpeg_encode(big, BW, BH, ((1, 2), C, C)), 8, 14)
    add('jpeg_410', jpeg_encode(big, BW, BH, ((4, 2), C, C)), 8, 12)
    add('jpeg_luma_half', jpeg_encode(big, BW, BH, (Y, (2, 1), (2, 1))), 8)
    add('jpeg_mixed', jpeg_encode(big, BW, BH, ((2, 2), (1, 2), (2, 1))), 8)
    add('jpeg_restart_1', jpeg_encode(rgb_image(BW, BH), BW, BH, (Y, C, C), restart=1), 3)
    add('jpeg_restart_3', jpeg_encode(big, BW, BH, ((2, 1), C, C), restart=3), 8)
    add('jpeg_restart_gray', jpeg_encode(gray_image(BW, BH), BW, BH, (Y,), restart=4), 2)
    add('jpeg_gray_declared', jpeg_encode(gray_image(), W, H, (Y,), declared=((2, 2),)), 2)
    add('jpeg_extended', jpeg_encode(big, BW, BH, ((2, 2), C, C), sof=0xC1, wide=True), 8)
    add('jpeg_fill', jpeg_encode(big, BW, BH, ((2, 2), C, C), restart=2, fill=b'\xFF\xFF\xFF',
                                 extra=[(0xE0, b'JFIF\0\1\1\0\0\1\0\1\0\0'), (0xFE, b'comment \xFF\xD8\xFF\xD9'), (0xE1, bytes(300))]), 8)

    # an image of the finest pattern is flat if it is reduced, the nearest pixels are not
    fine = [((x + y) % 2 * 255,) * 3 + (255,) for y in range(16) for x in range(32)]
    data = jpeg_encode(fine, 32, 16, (Y,))
    add('jpeg_fine', data, 12)
    reduced.append(('jpeg_fine_reduced2', data, 16, 8, [0xFF808080] * (16 * 8), 20, COMPLETE))

    good = jpeg_encode(soft, W, H, ((2, 2), C, C))
    segments, scan = jpeg_segments(good)
    sof = [m for (m, _) in segments].index(0xC0)

    def patch(index, content=None, marker=None):
        s = list(segments)
        s[index] = (marker or s[index][0], s[index][1] if content is None else content)
        return jpeg_join(s, scan)

    frame = segments[sof][1]
    bad('jpeg_progressive', UNSUPPORTED, jpeg_pillow(soft, W, H, quality=90, progressive=True))
    bad('jpeg_arithmetic', UNSUPPORTED, patch(sof, marker=0xC9))
    bad('jpeg_lossless', UNSUPPORTED, patch(sof, marker=0xC3))
    bad('jpeg_12bit', UNSUPPORTED, patch(sof, b'\x0C' + frame[1:]))
    bad('jpeg_no_height', UNSUPPORTED, patch(sof, frame[:1] + b'\0\0' + frame[3:]))
    bad('jpeg_sampling_3', UNSUPPORTED, patch(sof, frame[:7] + b'\x31' + frame[8:]))
    bad('jpeg_blocks_12', UNSUPPORTED, patch(sof, frame[:7] + b'\x42' + frame[8:10] + b'\x22' + frame[11:]))
    bad('jpeg_scan_single', UNSUPPORTED, jpeg_join(segments[:-1] + [(0xDA, b'\x01\x01\x00\x00\x3F\x00')], scan))
    from PIL import Image
    import io
    buf = io.BytesIO()
    Image.new('CMYK', (W, H), (10, 200, 90, 40)).save(buf, 'JPEG')
    bad('jpeg_cmyk', UNSUPPORTED, buf.getvalue())

    huff = [i for i, (m, _) in enumerate(segments) if m == 0xC4]
    bad('jpeg_no_soi', CORRUPT, b'\xFF\xD9' + good[2:])
    bad('jpeg_no_width', CORRUPT, patch(sof, frame[:3] + b'\0\0' + frame[5:]))
    bad('jpeg_no_frame', CORRUPT, jpeg_join(segments[:sof] + segments[sof + 1:], scan))
    bad('jpeg_two_frames', CORRUPT, jpeg_join(segments[:sof] + [segments[sof]] + segments[sof:], scan))
    bad('jpeg_no_huffman', CORRUPT, jpeg_join([s for i, s in enumerate(segments) if i != huff[1]], scan))
    bad('jpeg_no_quant', CORRUPT, jpeg_join(segments[1:], scan))
    bad('jpeg_bad_huffman', CORRUPT, patch(huff[0], segments[huff[0]][1][:1] + b'\x03' + segments[huff[0]][1][2:]))
    bad('jpeg_bad_length', CORRUPT, good[:4] + b'\0\1' + good[6:])
    bad('jpeg_bad_quant', CORRUPT, patch(0, b'\x25' + segments[0][1][1:]))
    bad('jpeg_end_early', CORRUPT, good[:len(good) - len(scan) + len(scan) // 2] + b'\xFF\xD9')
    bad('jpeg_end_only', CORRUPT, b'\xFF\xD8\xFF\xD9')
    data = jpeg_encode(soft, W, H, ((2, 2), C, C), restart=1)
    bad('jpeg_bad_restart', CORRUPT, data[:data.rindex(b'\xFF\xD0')] + b'\xFF\xD9')
    return images, reduced


###############################################################################
# XPM

# characters of the pixels like the XPM library takes them
XPM_CHARS = ' .XoO+@#$%&*=-;:>,<1234567890qwertyuipasdfghjklzxcvbnmMNBVCZASDFGHJKLPIUYTREWQ!~^/()_`\'][{}|'


def xpm_file(colors, rows, cpp=1, w=W, h=H, values=None, head='/* XPM */\nstatic char *image[] = {\n', sep=',\n', tail='\n};\n'):
    """XPM out of its colors (characters, text behind them) and its rows of pixels."""
    lines = [values or '%d %d %d %d' % (w, h, len(colors), cpp)] + [c + text for (c, text) in colors] + rows
    return (head + sep.join('"%s"' % line for line in lines) + tail).encode('latin-1')


def xpm_code(i, cpp):
    """Characters of the color i."""
    return ''.join(XPM_CHARS[(i // len(XPM_CHARS) ** k) % len(XPM_CHARS)] for k in range(cpp))


def xpm_rows(idx, cpp, w=W, h=H):
    return [''.join(xpm_code(idx[y * w + x], cpp) for x in range(w)) for y in range(h)]


def xpm_indexed(n, cpp, w=W, h=H, none=None, **kw):
    """Image of n colors, the color none is transparent."""
    pal, idx = palette(n), index_image(n, w, h)
    colors = [(xpm_code(i, cpp), ' c None' if i == none else ' c #%02X%02X%02X' % pal[i]) for i in range(n)]
    ref = [0 if i == none else 0xFF000000 | (pal[i][0] << 16) | (pal[i][1] << 8) | pal[i][2] for i in idx]
    return xpm_file(colors, xpm_rows(idx, cpp, w, h), cpp, w, h, **kw), w, h, ref


def xpm_images():
    images = []

    def add(name, image, result=COMPLETE):
        data, w, h, ref = image
        images.append((name, data, w, h, ref, 0, result))

    add('xpm_1', xpm_indexed(7, 1, none=2))
    add('xpm_2', xpm_indexed(40, 2, none=0))
    add('xpm_3', xpm_indexed(100, 3))
    add('xpm_4', xpm_indexed(23, 4, none=5))
    add('xpm_7', xpm_indexed(150, 7, none=9))               # more than 4 characters are compared by their hash value
    add('xpm_one_color', xpm_indexed(1, 1))
    add('xpm_256', xpm_indexed(256, 2, 32, 16))             # the color table is full
    add('xpm_300', xpm_indexed(300, 2, 30, 20, none=17))
    add('xpm_hotspot', xpm_indexed(7, 1, none=2, values='%d %d 7 1 3 4 XPMEXT' % (W, H)))
    add('xpm_source', xpm_indexed(7, 1, none=2, sep=',\n/* a "comment" with / and * and "quotes */\n\t',
                                  head='/* XPM */\n/* "1 1 1 1", */\nstatic const char* const image[] = {\n/* columns rows colors chars-per-pixel **/ ',
                                  tail=',\n"XPMENDEXT"\n};\n'))
    add('xpm_packed', xpm_indexed(7, 1, none=2, head='', sep='', tail=''))

    # all forms of a color, and the keys of a color: c is taken, else g, g4 or m. Unknown colors are not drawn
    forms = [(' \tc\t#F80', 0xFFFF8800), (' c #a1B2c3', 0xFFA1B2C3), (' c #123456789ABC', 0xFF1256 << 8 | 0x9A), (' c #FEDCBA987', 0xFFFECB98),
             (' c none', 0), (' c NONE', 0), (' c black', 0xFF000000), (' c White', 0xFFFFFFFF), (' c red', 0xFFFF0000),
             (' c green', 0xFF00FF00), (' c BLUE', 0xFF0000FF), (' c yellow', 0xFFFFFF00), (' c cyan', 0xFF00FFFF),
             (' c magenta', 0xFFFF00FF), (' c gray', 0xFFBEBEBE), (' c grey  ', 0xFFBEBEBE),
             (' m white g4 gray g #808080 c #123456', 0xFF123456), (' c #654321 m black g #111111', 0xFF654321),
             (' s border m white g #707070', 0xFF707070), (' m black g4 #333333', 0xFF333333), (' m white', 0xFFFFFFFF),
             (' s c c red', 0xFFFF0000), (' s name', 0), (' c light blue', 0), (' c #12345', 0), (' c #GG0000', 0), (' c', 0), ('', 0),
             (' c navajowhite4sixteen', 0), (' c #1234567890ABCDEF0', 0), (' g red c nothing', 0xFFFF0000), (' c blue violet c red', 0xFF0000FF)]
    idx = [(x + y * 5) % len(forms) for y in range(H) for x in range(W)]
    add('xpm_forms', (xpm_file([(xpm_code(i, 2), text) for i, (text, _) in enumerate(forms)], xpm_rows(idx, 2), 2), W, H, [forms[i][1] for i in idx]))

    # rows which are too short or too long, pixels without a color
    pal, idx = palette(4), index_image(5, W, H)
    rows = xpm_rows(idx, 1)
    rows[2], rows[5], rows[7] = rows[2][:9], rows[5] + 'XXXX', ''
    ref = [0 if i == 4 or (y == 2 and x >= 9) or y == 7 else 0xFF000000 | (pal[i][0] << 16) | (pal[i][1] << 8) | pal[i][2]
           for y in range(H) for x in range(W) for i in (idx[y * W + x],)]
    add('xpm_rows', (xpm_file([(xpm_code(i, 1), ' c #%02X%02X%02X' % pal[i]) for i in range(4)], rows), W, H, ref))

    good = xpm_indexed(7, 1, none=2)[0]
    for name, values, result in (('xpm_three_values', '21 13 7', CORRUPT), ('xpm_no_width', '0 13 7 1', CORRUPT), ('xpm_no_colors', '21 13 0 1', CORRUPT),
                                 ('xpm_no_chars', '21 13 7 0', CORRUPT), ('xpm_letters', '21 13 seven 1', CORRUPT), ('xpm_negative', '21 -13 7 1', CORRUPT),
                                 ('xpm_chars_256', '21 13 7 256', UNSUPPORTED), ('xpm_wide', '70000 13 7 1', UNSUPPORTED),
                                 ('xpm_high', '21 4294967297 7 1', UNSUPPORTED), ('xpm_colors', '21 13 999999 2', LIMIT_RAM)):
        images.append((name, good.replace(b'21 13 7 1', values.encode()), W, H, None, 0, result))
    images.append(('xpm_short_color', xpm_file([('a', ' c red'), ('b', '')], ['ab'], 2, 1, 1), 1, 1, None, 0, CORRUPT))
    return images


###############################################################################
# GIF

def gif_lzw(idx, bits, limit=4096, keep=False, end=True, first_clear=True):
    """Image data: the LZW codes of the pixels. The dictionary is cleared when it has limit codes, keep: a full one is kept."""
    clear, eoi = 1 << bits, (1 << bits) + 1
    out, state = bytearray(), [0, 0, bits + 1]      # bit buffer, its bits and the bits of a code

    def put(code):
        state[0] |= code << state[1]
        state[1] += state[2]
        while state[1] >= 8:
            out.append(state[0] & 255)
            state[0] >>= 8
            state[1] -= 8

    def grow(free):
        # the decoder has added the code free - 1
        if free - 1 == (1 << state[2]) and state[2] < 12:
            state[2] += 1

    table, free = {}, eoi + 1
    if first_clear:
        put(clear)
    cur = idx[0]
    for p in idx[1:]:
        if (cur, p) in table:
            cur = table[(cur, p)]
            continue
        put(cur)
        if free < 4096:
            table[(cur, p)] = free
            free += 1
            grow(free)
        cur = p
        if free >= limit and not (keep and limit == 4096):
            put(clear)
            table, free, state[2] = {}, eoi + 1, bits + 1
    put(cur)
    if free < 4096:
        grow(free + 1)
    if end:
        put(eoi)
    if state[1]:
        out.append(state[0] & 255)
    return bytes(out)


def gif_blocks(data, size=255):
    return b''.join(bytes((len(data[i:i + size]),)) + data[i:i + size] for i in range(0, len(data), size)) + b'\0'


def gif_interlace(idx, w, h):
    rows = [y for start, step in ((0, 8), (4, 8), (2, 4), (1, 2)) for y in range(start, h, step)]
    return [v for y in rows for v in idx[y * w:(y + 1) * w]]


def gif_table(pal):
    depth = max(1, (len(pal) - 1).bit_length())
    return depth - 1, b''.join(bytes(c) for c in pal) + b'\0\0\0' * ((1 << depth) - len(pal))


def gif_image(idx, w, h, left=0, top=0, local=None, interlace=False, bits=None, colors=256, block=255, data=None, **kw):
    """Image descriptor and image data."""
    flags, table = 0, b''
    if local:
        flags, table = gif_table(local)
        flags |= 0x80
    bits = bits or max(2, (colors - 1).bit_length())
    if data is None:
        data = gif_lzw(gif_interlace(idx, w, h) if interlace else idx, bits, **kw)
    return b',' + struct.pack('<HHHHB', left, top, w, h, flags | (0x40 if interlace else 0)) + table + bytes((bits,)) + gif_blocks(data, block)


def gif_control(transparent=None, delay=0, disposal=0):
    return b'!\xF9\x04' + struct.pack('<BHB', (disposal << 2) | (0 if transparent is None else 1), delay, transparent or 0) + b'\0'


def gif_file(body, w=W, h=H, pal=None, version=b'89a', trailer=b';'):
    flags, table = 0, b''
    if pal:
        flags, table = gif_table(pal)
        flags |= 0x80 | (flags << 4)
    return b'GIF' + version + struct.pack('<HHBBB', w, h, flags, 0, 0) + table + body + trailer


def gif_ref(idx, w, h, pal, transparent=None, left=0, top=0, sw=W, sh=H):
    ref = [0] * (sw * sh)
    for y in range(h):
        for x in range(w):
            v = idx[y * w + x]
            if left + x < sw and top + y < sh and v != transparent and v < len(pal):
                ref[(top + y) * sw + left + x] = 0xFF000000 | (pal[v][0] << 16) | (pal[v][1] << 8) | pal[v][2]
    return ref


def gif_indexed(n, w=W, h=H, transparent=None, **kw):
    pal, idx = palette(n), index_image(n, w, h)
    body = (gif_control(transparent) if transparent is not None else b'') + gif_image(idx, w, h, colors=n, **kw)
    return gif_file(body, w, h, pal), w, h, gif_ref(idx, w, h, pal, transparent, sw=w, sh=h)


def gif_noise(w, h, n=256):
    rnd = lcg(4711)
    return [next(rnd) % n if (x // 9 + y // 7) % 3 else (x + y) % n for y in range(h) for x in range(w)]


def gif_images():
    images = []

    def add(name, image, result=COMPLETE, verify=True):
        data, w, h, ref = image
        if verify and result == COMPLETE:
            png_verify(name, data, w, h, ref)
        images.append((name, data, w, h, ref if len(ref) < 4000 else fnv(ref), 0, result))

    # all sizes of the color table, the code size is 2 for less than 8 colors
    for n in (2, 4, 8, 16, 32, 64, 128, 256):
        add('gif_%d' % n, gif_indexed(n))
    add('gif_3', gif_indexed(3))                                    # the color table is filled up
    add('gif_transparent', gif_indexed(16, transparent=3))
    add('gif_interlace', gif_indexed(16, interlace=True, transparent=0))
    for h in (1, 2, 3, 5, 9):                                       # passes without a row
        add('gif_interlace_%d' % h, gif_indexed(8, 7, h, interlace=True))
    add('gif_blocks', gif_indexed(32, block=1))                     # sub blocks of one byte
    add('gif_no_clear', gif_indexed(16, first_clear=False))         # data without the clear code at its begin
    add('gif_code_size_8', gif_indexed(4, bits=8))                  # more bits than the color table has

    pal, idx = palette(16), index_image(16)
    add('gif_87a', (gif_file(gif_image(idx, W, H, colors=16), pal=pal, version=b'87a'), W, H, gif_ref(idx, W, H, pal)))
    # a file ends with its image: no end code, no trailer
    add('gif_no_end', (gif_file(gif_image(idx, W, H, colors=16, end=False), pal=pal, trailer=b''), W, H, gif_ref(idx, W, H, pal)), verify=False)
    # pixels behind the image are not used
    add('gif_surplus', (gif_file(gif_image(idx + idx[:50], W, H, colors=16), pal=pal), W, H, gif_ref(idx, W, H, pal)), verify=False)
    # a color outside of the color table is not drawn
    add('gif_outside', (gif_file(gif_image(idx, W, H, colors=16), pal=pal[:8]), W, H, gif_ref(idx, W, H, pal[:8])), verify=False)

    # one color: the strings get long, and a code is used before it is in the dictionary
    flat = [5] * (W * H)
    add('gif_flat', (gif_file(gif_image(flat, W, H, colors=16), pal=pal), W, H, gif_ref(flat, W, H, pal)))
    stripes = [(x // 7) for y in range(H) for x in range(W)]
    add('gif_stripes', (gif_file(gif_image(stripes, W, H, colors=4), pal=pal[:4]), W, H, gif_ref(stripes, W, H, pal)))

    # local color table: alone, and a bigger one than the global one
    local = palette(64)[::-1]
    idx64 = index_image(64)
    add('gif_local', (gif_file(gif_image(idx64, W, H, local=local, colors=64)), W, H, gif_ref(idx64, W, H, local)))
    add('gif_local_both', (gif_file(gif_image(idx64, W, H, local=local, colors=64), pal=pal[:4]), W, H, gif_ref(idx64, W, H, local)))
    add('gif_local_small', (gif_file(gif_control(1) + gif_image(index_image(4), W, H, local=local[:4], colors=4), pal=palette(256)), W, H,
                            gif_ref(index_image(4), W, H, local, 1)))

    # an image which is smaller than the logical screen, and one which is clipped by it
    part = index_image(16, 10, 6)
    add('gif_offset', (gif_file(gif_image(part, 10, 6, 5, 4, colors=16), pal=pal), W, H, gif_ref(part, 10, 6, pal, None, 5, 4)), verify=False)
    add('gif_offset_interlace', (gif_file(gif_image(part, 10, 6, 11, 7, interlace=True, colors=16), pal=pal), W, H,
                                 gif_ref(part, 10, 6, pal, None, 11, 7)), verify=False)
    add('gif_clip', (gif_file(gif_image(idx, W, H, 15, 9, colors=16), pal=pal), W, H, gif_ref(idx, W, H, pal, None, 15, 9)), verify=False)
    add('gif_clip_all', (gif_file(gif_image(part, 10, 6, 30, 2, colors=16), pal=pal), W, H, [0] * (W * H)), verify=False)

    # extensions: comment, application, plain text and several graphic controls, the last one is taken
    ext = (b'!\xFE' + gif_blocks(b'a comment with the bytes , and ! and ;' * 9) + b'!\xFF\x0BNETSCAPE2.0\x03\x01\x00\x00\x00' +
           gif_control(7) + gif_control(None, 50, 2) + b'!\x01\x0C' + bytes(12) + gif_blocks(b'text') + b'!\xF9\x00' + b'!\x77\x04,;!\xF9\x00')
    add('gif_extensions', (gif_file(ext + gif_image(idx, W, H, colors=16), pal=pal), W, H, gif_ref(idx, W, H, pal)), verify=False)
    add('gif_control_blocks', (gif_file(b'!\xF9\x04\x01\x00\x00\x02\x04\x01\x00\x00\x09\x00' + gif_image(idx, W, H, colors=16), pal=pal), W, H,
                               gif_ref(idx, W, H, pal, 9)), verify=False)

    # animation: the first image is drawn
    anim = (gif_control(2, 10, 1) + gif_image(idx, W, H, colors=16) + gif_control(None, 10, 1) + gif_image(flat, W, H, colors=16))
    add('gif_animation', (gif_file(anim, pal=pal), W, H, gif_ref(idx, W, H, pal, 2)))

    # dictionaries: cleared early, filled completely and cleared, filled and kept
    add('gif_limit', (gif_file(gif_image(idx64, W, H, colors=64, limit=80), pal=palette(64)), W, H, gif_ref(idx64, W, H, palette(64))))
    w, h = 120, 90
    big, pal256 = gif_noise(w, h), palette(256)
    ref = gif_ref(big, w, h, pal256, sw=w, sh=h)
    add('gif_big', (gif_file(gif_image(big, w, h), w, h, pal256), w, h, ref))
    add('gif_big_keep', (gif_file(gif_image(big, w, h, keep=True), w, h, pal256), w, h, ref))
    add('gif_big_limit', (gif_file(gif_image(big, w, h, limit=512), w, h, pal256), w, h, ref))
    add('gif_big_interlace', (gif_file(gif_image(big, w, h, interlace=True, block=100), w, h, pal256), w, h, ref))
    big16 = gif_noise(w, h, 16)
    add('gif_big_16', (gif_file(gif_image(big16, w, h, colors=16), w, h, pal), w, h, gif_ref(big16, w, h, pal, sw=w, sh=h)))

    good = gif_indexed(16)[0]
    data = gif_lzw(idx, 4)

    def bad(name, result, data):
        images.append((name, data, W, H, None, 0, result))

    bad('gif_bad_magic', CORRUPT, b'JIF' + good[3:])
    bad('gif_no_width', CORRUPT, good[:6] + b'\0\0' + good[8:])
    bad('gif_no_height', CORRUPT, good[:8] + b'\0\0' + good[10:])
    bad('gif_no_image', CORRUPT, gif_file(gif_control(1), pal=pal))
    bad('gif_no_table', CORRUPT, gif_file(gif_image(idx, W, H, colors=16)))
    bad('gif_bad_block', CORRUPT, gif_file(b'\x00' + gif_image(idx, W, H, colors=16), pal=pal))
    bad('gif_empty_image', CORRUPT, gif_file(gif_image(idx, 0, H, colors=16), pal=pal))
    bad('gif_code_size_0', CORRUPT, gif_file(gif_image(idx, W, H, colors=16, data=data).replace(b'\x04' + gif_blocks(data), b'\x00' + gif_blocks(data)), pal=pal))
    bad('gif_code_size_1', CORRUPT, gif_indexed(2, bits=1)[0])
    bad('gif_code_size_9', CORRUPT, gif_file(gif_image(idx, W, H, colors=16, bits=9, data=data), pal=pal))
    bad('gif_short', CORRUPT, gif_file(gif_image(idx[:100], W, H, colors=16, end=False), pal=pal))
    bad('gif_end', CORRUPT, gif_file(gif_image(idx[:100], W, H, colors=16), pal=pal))
    # codes of 5 bit: clear, the pixel 1 and a code which is not in the dictionary / clear and no pixel
    bad('gif_bad_code', CORRUPT, gif_file(gif_image(idx, W, H, colors=16, data=bytes((0x30, 0x64, 0x00))), pal=pal))
    bad('gif_bad_first', CORRUPT, gif_file(gif_image(idx, W, H, colors=16, data=bytes((0x50, 0x02))), pal=pal))
    return images


###############################################################################
# output

def c_array(values, fmt, per_line):
    lines = []
    for i in range(0, len(values), per_line):
        lines.append('  ' + ','.join(fmt % v for v in values[i:i + per_line]) + ',')
    return '\n'.join(lines)


def main():
    jpeg, jpeg_reduced = jpeg_images()
    groups = [('BMP', bmp_images()), ('PNG', png_images()), ('ICO', ico_images()), ('JPEG', jpeg), ('JPEG_REDUCED', jpeg_reduced),
              ('XPM', xpm_images()), ('GIF', gif_images())]

    out = ['// generated by tools/vicpicgen.py, do not edit',
           '// test images of the vicpic decoders with their expected pixels',
           '',
           '#ifndef _VICPIC_DATA_H_',
           '#define _VICPIC_DATA_H_',
           '',
           '#include <cstddef>',
           '#include <cstdint>',
           '',
           '#include "lib/vicpic.h"',
           '',
           '',
           'namespace vicpic_data {',
           '',
           '',
           'typedef struct tag_image_type {',
           '  const char*           name;       // name of the image',
           '  const std::uint8_t*   data;       // file',
           '  std::size_t           size;       // size of the file in bytes',
           '  std::uint16_t         width;      // width in pixel',
           '  std::uint16_t         height;     // height in pixel',
           '  const std::uint32_t*  ref;        // expected pixels in ARGB format, 0 for a pixel which is not drawn',
           '  std::uint32_t         hash;       // FNV-1a hash of the expected pixels of a big image, which has no ref',
           '  std::uint8_t          tolerance;  // accepted difference of a color channel',
           '  vicpic::result_type   result;     // expected result',
           '} image_type;',
           '',
           '']
    refs, files = {}, {}
    for group, images in groups:
        for (name, data, w, h, ref, tol, result) in images:
            if data not in files:
                files[data] = name
                out.append('static const std::uint8_t %s[] = {' % name)
                out.append(c_array(data, '%d', 40))
                out.append('};')
                out.append('')
            if isinstance(ref, list) and tuple(ref) not in refs:
                refs[tuple(ref)] = 'ref_' + name
                out.append('static const std::uint32_t ref_%s[] = {' % name)
                out.append(c_array(ref, '0x%08XU', 12))
                out.append('};')
                out.append('')
    for group, images in groups:
        out.append('')
        out.append('static const image_type %s[] = {' % group)
        for (name, data, w, h, ref, tol, result) in images:
            out.append('  { "%s", %s, sizeof(%s), %dU, %dU, %s, 0x%08XU, %dU, %s },'
                       % (name, files[data], files[data], w, h, refs[tuple(ref)] if isinstance(ref, list) else 'nullptr',
                          ref if isinstance(ref, int) else 0, tol, RESULT[result]))
        out.append('};')
        out.append('static const std::size_t %s_COUNT = sizeof(%s) / sizeof(%s[0]);' % (group, group, group))
        out.append('')
    out += ['', '} // namespace vicpic_data', '', '#endif  // _VICPIC_DATA_H_', '']
    OUT.write_text('\n'.join(out), encoding='utf-8', newline='\n')
    print('%s: %d images, %d bytes, %d verified by Pillow' % (OUT.name, sum(len(i) for _, i in groups), OUT.stat().st_size, len(VERIFIED)))


if __name__ == '__main__':
    main()
