#!/usr/bin/env python3
"""Generate art.c for Lifts and Robots: every bitmap in the game.

All art is original and drawn here with simple primitives (PIL, 1-bit):
tiles and furniture for Meridian Deep, Juno the engineer, the four
maintenance robot types and an 8x8 font. Output is K&R C: arrays of
16-bit `unsigned` words, MSB = leftmost pixel, 1 = lit pixel.

usage: gen_art.py OUT.c [PREVIEW.png]
"""
import sys
from PIL import Image, ImageDraw

W = 1  # lit


def canvas(w, h):
    im = Image.new('1', (w, h), 0)
    return im, ImageDraw.Draw(im)


def words(im):
    """Pack a 1-bit image into 16-bit words, row-major."""
    w, h = im.size
    assert w % 16 == 0
    px = im.load()
    out = []
    for y in range(h):
        for x0 in range(0, w, 16):
            v = 0
            for b in range(16):
                if px[x0 + b, y]:
                    v |= 0x8000 >> b
            out.append(v)
    return out


# ------------------------------------------------------------ shading
BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]


def shade(im, mask, level, ox=0, oy=0):
    """light the pixels of mask (a '1' image the size of im) at an
    ordered-dither level 0..16"""
    px, mp = im.load(), mask.load()
    w, h = im.size
    for y in range(h):
        for x in range(w):
            if mp[x, y] and BAYER[(y + oy) & 3][(x + ox) & 3] < level:
                px[x, y] = W


def region(size, fn):
    """a mask drawn by fn(ImageDraw)"""
    m = Image.new('1', size, 0)
    fn(ImageDraw.Draw(m))
    return m


def fillshape(im, level, fn):
    shade(im, region(im.size, fn), level)


def hatch(im, mask, step=3, ox=0):
    """diagonal shadow lines (down to the right) inside mask"""
    px, mp = im.load(), mask.load()
    w, h = im.size
    for y in range(h):
        for x in range(w):
            if mp[x, y] and (x + y + ox) % step == 0:
                px[x, y] = W


def backwall(x, y):
    """the station's back wall behind everything: dotted panel seams
    every 32 pixels and a rivet at each panel corner"""
    if x % 32 == 31 and y % 8 == 3:
        return True
    if y % 32 == 31 and x % 8 == 3:
        return True
    return (x % 32, y % 32) in ((29, 29), (29, 2), (2, 29), (2, 2))


def outside(im):
    """the pixels reachable from the image's border through dark ones:
    everything not covered or enclosed by the drawing"""
    w, h = im.size
    px = im.load()
    seen = [[False] * w for _ in range(h)]
    stack = [(x, y) for x in range(w) for y in (0, h - 1)] + \
            [(x, y) for y in range(h) for x in (0, w - 1)]
    while stack:
        x, y = stack.pop()
        if 0 <= x < w and 0 <= y < h and not seen[y][x] and not px[x, y]:
            seen[y][x] = True
            stack += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return seen


def onwall(im, ox=0, oy=0):
    """the back wall shows through around a drawing, not inside it"""
    out = outside(im)
    px = im.load()
    w, h = im.size
    for y in range(h):
        for x in range(w):
            if out[y][x] and backwall(x + ox, y + oy):
                px[x, y] = W
    return im


# ------------------------------------------------------------- tiles
TILES = {}
BARE = set()     # tiles drawn without the back wall


def tile(idx, wall=True):
    def deco(fn):
        im, d = canvas(32, 32)
        fn(d, im)
        TILES[idx] = onwall(im) if wall else im
        return fn
    return deco


@tile(0)
def t_empty(d, im):
    pass


@tile(1, wall=False)
def t_floor(d, im):
    # steel deck plate: lit top edge, tread plate, a truss underneath
    d.rectangle([0, 0, 31, 4], fill=W)
    for x in range(1, 32, 4):
        im.putpixel((x, 2), 0)
        im.putpixel((x + 2, 3), 0)
    d.line([0, 6, 31, 6], fill=W)
    d.line([0, 14, 31, 14], fill=W)
    for x in range(0, 32, 16):
        d.line([x, 6, x + 8, 14], fill=W)
        d.line([x + 8, 14, x + 16, 6], fill=W)
    # a 25% shadow under the plate, inside the truss's triangles
    fillshape(im, 4, lambda e: e.rectangle([0, 7, 31, 9], fill=1))
    for x in range(0, 32, 8):
        im.putpixel((x, 15), W)


@tile(2, wall=False)
def t_wall(d, im):
    # riveted hull plate: bevelled frame, a shaded field, a stiffener
    d.rectangle([0, 0, 31, 31], outline=W)
    d.line([1, 1, 30, 1], fill=W)
    d.line([1, 1, 1, 30], fill=W)
    fillshape(im, 4, lambda e: e.rectangle([3, 3, 28, 28], fill=1))
    fillshape(im, 8, lambda e: e.rectangle([3, 26, 28, 28], fill=1))
    fillshape(im, 8, lambda e: e.rectangle([26, 3, 28, 28], fill=1))
    for (x, y) in [(5, 5), (24, 5), (5, 24), (24, 24)]:
        d.rectangle([x, y, x + 2, y + 2], fill=W)
        im.putpixel((x + 2, y + 2), 0)
    d.rectangle([8, 14, 23, 17], fill=W)
    d.line([8, 17, 23, 17], fill=0)


@tile(3, wall=False)
def t_rail_l(d, im):
    # lift column background, left half: guide rail and cross ties
    d.rectangle([1, 0, 4, 31], fill=W)
    d.line([3, 0, 3, 31], fill=0)
    for y in (7, 23):
        d.line([5, y, 8, y + 2], fill=W)
    fillshape(im, 2, lambda e: e.rectangle([6, 0, 31, 31], fill=1))


@tile(13, wall=False)
def t_rail_r(d, im):
    d.rectangle([27, 0, 30, 31], fill=W)
    d.line([28, 0, 28, 31], fill=0)
    for y in (7, 23):
        d.line([26, y, 23, y + 2], fill=W)
    fillshape(im, 2, lambda e: e.rectangle([0, 0, 25, 31], fill=1))


@tile(4)
def t_pipe_h(d, im):
    # a lagged pipe: lit top, hatched underside, a flange
    d.rectangle([0, 9, 31, 17], outline=W)
    d.line([0, 11, 31, 11], fill=W)
    hatch(im, region((32, 32), lambda e: e.rectangle([0, 14, 31, 16], fill=1)), 2)
    d.rectangle([12, 7, 16, 19], fill=W)
    d.line([16, 8, 16, 18], fill=0)


@tile(5)
def t_pipe_v(d, im):
    d.rectangle([11, 0, 19, 31], outline=W)
    d.line([13, 0, 13, 31], fill=W)
    hatch(im, region((32, 32), lambda e: e.rectangle([16, 0, 18, 31], fill=1)), 2)
    d.rectangle([9, 19, 21, 23], fill=W)
    d.line([10, 23, 21, 23], fill=0)


@tile(6)
def t_port(d, im):
    # porthole on the sea bed: thick rim with bolts, deep water, a fish
    d.ellipse([2, 2, 29, 29], fill=W)
    d.ellipse([6, 6, 25, 25], fill=0)
    for (x, y) in ((15, 3), (15, 27), (3, 15), (27, 15), (6, 6), (24, 6),
                   (6, 24), (24, 24)):
        im.putpixel((x, y), 0)
    fillshape(im, 3, lambda e: e.ellipse([7, 15, 24, 24], fill=1))
    d.polygon([(11, 12), (16, 10), (19, 12), (16, 14)], fill=W)
    d.polygon([(19, 12), (22, 10), (22, 14)], fill=W)
    im.putpixel((13, 11), 0)
    d.arc([7, 7, 24, 24], 200, 250, fill=W)


@tile(7)
def t_vent(d, im):
    d.rectangle([3, 7, 28, 24], outline=W)
    d.rectangle([5, 9, 26, 22], outline=W)
    for y in range(11, 21, 3):
        d.line([7, y, 24, y], fill=W)
        d.line([8, y + 1, 24, y + 1], fill=0)
    for (x, y) in ((3, 7), (28, 7), (3, 24), (28, 24)):
        im.putpixel((x, y), 0)


@tile(8, wall=False)
def t_water(d, im):
    # flooded channel: lit crests, the water a deepening dither
    for x in range(0, 32, 8):
        d.arc([x, 1, x + 8, 7], 180, 360, fill=W)
    fillshape(im, 6, lambda e: e.rectangle([0, 8, 31, 15], fill=1))
    fillshape(im, 4, lambda e: e.rectangle([0, 16, 31, 23], fill=1))
    fillshape(im, 2, lambda e: e.rectangle([0, 24, 31, 31], fill=1))
    for y in range(12, 32, 6):
        for x in range((y // 6) % 2 * 4, 32, 8):
            d.line([x, y, x + 3, y], fill=W)


@tile(9, wall=False)
def t_bulk(d, im):
    # sealed bulkhead slab (number drawn on top at run time)
    d.rectangle([0, 0, 31, 31], fill=W)
    d.rectangle([3, 3, 28, 28], fill=0)
    for i in range(0, 26, 6):
        d.line([4 + i, 4, 4, 4 + i], fill=W)
    fillshape(im, 4, lambda e: e.polygon([(10, 28), (28, 10), (28, 28)], fill=1))


@tile(10)
def t_cable(d, im):
    # sagging cable run between hooks
    d.arc([-4, -10, 36, 18], 20, 160, fill=W)
    d.arc([-4, -9, 36, 19], 20, 160, fill=W)
    d.rectangle([0, 0, 3, 4], fill=W)
    d.rectangle([28, 0, 31, 4], fill=W)


@tile(11)
def t_lamp(d, im):
    # a caged lamp throwing a cone of light
    d.line([16, 0, 16, 5], fill=W)
    d.polygon([(9, 6), (23, 6), (20, 12), (12, 12)], fill=W)
    d.line([11, 12, 21, 12], fill=0)
    fillshape(im, 2, lambda e: e.polygon([(12, 13), (20, 13), (29, 31), (3, 31)], fill=1))
    fillshape(im, 4, lambda e: e.polygon([(13, 13), (19, 13), (22, 22), (10, 22)], fill=1))


@tile(12)
def t_gauge(d, im):
    d.ellipse([5, 5, 26, 26], fill=W)
    d.ellipse([7, 7, 24, 24], fill=0)
    fillshape(im, 2, lambda e: e.ellipse([8, 8, 23, 23], fill=1))
    d.line([16, 16, 22, 10], fill=W)
    d.line([16, 17, 21, 12], fill=W)
    d.rectangle([15, 26, 17, 31], fill=W)
    for (a, b) in ((10, 11), (16, 9), (22, 11), (9, 17), (23, 17)):
        im.putpixel((a, b), W)


# furniture: drawn whole, then sliced into tiles from index 16
FURN = []   # (letter, wtiles, htiles, first tile index, name)
next_tile = [16]


def furniture(letter, wt, ht, name):
    def deco(fn):
        im, d = canvas(32 * wt, 32 * ht)
        fn(d, im, 32 * wt, 32 * ht)
        onwall(im)
        first = next_tile[0]
        for ty in range(ht):
            for tx in range(wt):
                TILES[next_tile[0]] = im.crop((tx * 32, ty * 32, tx * 32 + 32, ty * 32 + 32))
                next_tile[0] += 1
        FURN.append((letter, wt, ht, first, name))
        return fn
    return deco


def body(im, d, box, level=4, edge=True):
    """a solid object: outline, dithered face, a darker band down the
    right and along the bottom, a lit top-left edge"""
    x0, y0, x1, y1 = box
    d.rectangle(box, outline=W)
    fillshape(im, level, lambda e: e.rectangle([x0 + 2, y0 + 2, x1 - 2, y1 - 2], fill=1))
    if edge:
        d.line([x0 + 1, y0 + 1, x1 - 1, y0 + 1], fill=W)
        d.line([x0 + 1, y0 + 1, x0 + 1, y1 - 1], fill=W)
        for x in range(x1 - 3, x1):
            for y in range(y0 + 2, y1):
                im.putpixel((x, y), 0)
        hatch(im, region(im.size, lambda e: e.rectangle([x1 - 3, y0 + 2, x1 - 1, y1 - 1], fill=1)), 2)


@furniture('a', 1, 2, 'LOCKER')
def f_locker(d, im, w, h):
    body(im, d, [3, 2, 28, 63], 2)
    d.line([15, 2, 15, 63], fill=W)
    for x in (6, 18):
        for y in range(6, 18, 3):
            d.line([x, y, x + 6, y], fill=W)
            d.line([x, y + 1, x + 6, y + 1], fill=0)
    d.rectangle([11, 30, 13, 37], fill=W)
    d.rectangle([18, 30, 20, 37], fill=W)
    d.rectangle([4, 60, 27, 63], fill=W)


@furniture('b', 2, 1, 'CABLE DRUM')
def f_drum(d, im, w, h):
    d.ellipse([7, 1, 38, 31], fill=W)
    d.ellipse([9, 3, 36, 29], fill=0)
    fillshape(im, 6, lambda e: e.ellipse([10, 4, 35, 28], fill=1))
    for r in (11, 8):
        d.ellipse([22 - r, 16 - r, 22 + r, 16 + r], outline=W)
    d.ellipse([19, 13, 25, 19], fill=W)
    im.putpixel((21, 15), 0)
    for k in range(3):
        d.line([34, 10 + k * 2, 62, 27 + k * 2], fill=W)
    d.rectangle([3, 30, 42, 31], fill=W)


@furniture('c', 2, 2, 'CONSOLE')
def f_console(d, im, w, h):
    body(im, d, [2, 4, 61, 63], 4)
    d.rectangle([7, 8, 56, 31], fill=W)
    d.rectangle([9, 10, 54, 29], fill=0)
    fillshape(im, 2, lambda e: e.rectangle([10, 11, 53, 28], fill=1))
    for i, y in enumerate(range(13, 28, 4)):
        d.line([12, y, 12 + 10 + (i * 9) % 30, y], fill=W)
    for x in range(8, 56, 8):
        d.rectangle([x, 37, x + 4, 41], fill=W)
        d.line([x + 1, 41, x + 4, 41], fill=0)
    d.rectangle([8, 47, 24, 58], fill=0)
    d.rectangle([8, 47, 24, 58], outline=W)
    fillshape(im, 8, lambda e: e.rectangle([10, 49, 22, 56], fill=1))
    d.ellipse([39, 46, 52, 59], fill=0)
    d.ellipse([39, 46, 52, 59], outline=W)
    d.line([45, 52, 49, 49], fill=W)


@furniture('d', 1, 1, 'CRATE')
def f_crate(d, im, w, h):
    body(im, d, [2, 6, 29, 31], 4)
    d.rectangle([4, 8, 27, 29], outline=W)
    d.line([4, 8, 27, 29], fill=W)
    d.line([5, 8, 27, 28], fill=W)
    d.line([27, 8, 4, 29], fill=W)


@furniture('e', 2, 1, 'BUNK')
def f_bunk(d, im, w, h):
    d.rectangle([1, 4, 4, 31], fill=W)
    d.rectangle([59, 10, 62, 31], fill=W)
    d.rectangle([5, 16, 58, 22], outline=W)
    fillshape(im, 8, lambda e: e.rectangle([6, 17, 57, 21], fill=1))
    d.ellipse([7, 9, 20, 17], fill=W)
    d.ellipse([9, 11, 18, 15], fill=0)
    d.line([21, 14, 58, 14], fill=W)
    fillshape(im, 4, lambda e: e.rectangle([21, 15, 57, 15], fill=1))
    d.line([5, 26, 58, 26], fill=W)


@furniture('f', 2, 2, 'PUMP')
def f_pump(d, im, w, h):
    import math
    d.ellipse([5, 17, 46, 58], fill=W)
    d.ellipse([7, 19, 44, 56], fill=0)
    fillshape(im, 4, lambda e: e.ellipse([8, 20, 43, 55], fill=1))
    d.ellipse([15, 27, 36, 48], fill=0)
    d.ellipse([15, 27, 36, 48], outline=W)
    body(im, d, [44, 29, 61, 41], 6)
    body(im, d, [19, 1, 31, 18], 6)
    d.rectangle([2, 58, 61, 63], fill=W)
    for a in range(0, 360, 60):
        x = 26 + 8 * math.cos(math.radians(a))
        y = 38 + 8 * math.sin(math.radians(a))
        d.line([26, 38, x, y], fill=W)


@furniture('g', 1, 2, 'FILE CABINET')
def f_cab(d, im, w, h):
    body(im, d, [3, 6, 28, 63], 2)
    for y in (6, 25, 44):
        d.rectangle([5, y + 2, 25, y + 17], outline=W)
        d.rectangle([12, y + 8, 19, y + 10], fill=W)
        d.line([13, y + 10, 19, y + 10], fill=0)


@furniture('h', 2, 2, 'TOOL RACK')
def f_rack(d, im, w, h):
    d.rectangle([2, 2, 61, 45], outline=W)
    for x in range(6, 60, 6):
        for y in range(6, 44, 6):
            im.putpixel((x, y), W)
    d.rectangle([9, 10, 11, 34], fill=W)       # screwdriver
    d.rectangle([7, 34, 13, 42], fill=W)
    d.line([8, 36, 12, 36], fill=0)
    d.line([22, 10, 30, 30], fill=W)           # wrench
    d.line([23, 10, 31, 30], fill=W)
    d.ellipse([17, 5, 27, 15], fill=W)
    d.ellipse([20, 7, 24, 11], fill=0)
    d.rectangle([37, 9, 55, 17], fill=W)       # hammer
    d.line([38, 16, 55, 16], fill=0)
    d.rectangle([45, 17, 47, 40], fill=W)
    body(im, d, [4, 49, 59, 63], 4)            # bench
    d.line([4, 53, 59, 53], fill=W)


@furniture('i', 2, 1, 'CHART TABLE')
def f_chart(d, im, w, h):
    d.polygon([(4, 6), (60, 6), (56, 14), (8, 14)], fill=W)
    fillshape(im, 0, lambda e: None)
    d.polygon([(7, 8), (57, 8), (54, 12), (10, 12)], fill=0)
    fillshape(im, 4, lambda e: e.polygon([(8, 9), (56, 9), (54, 11), (10, 11)], fill=1))
    d.line([14, 9, 30, 9], fill=W)
    d.line([34, 11, 50, 8], fill=W)
    d.rectangle([9, 14, 11, 31], fill=W)
    d.rectangle([53, 14, 55, 31], fill=W)
    d.line([10, 24, 54, 24], fill=W)


@furniture('j', 1, 2, 'DIVE SUIT')
def f_suit(d, im, w, h):
    # brass helmet with a faceplate, a canvas suit hung on a rail
    d.ellipse([6, 2, 25, 21], fill=W)
    d.ellipse([10, 7, 21, 17], fill=0)
    fillshape(im, 2, lambda e: e.ellipse([11, 8, 20, 16], fill=1))
    d.line([12, 9, 14, 8], fill=W)
    for (x, y) in ((8, 11), (23, 11), (15, 3)):
        im.putpixel((x, y), 0)
    d.polygon([(7, 22), (24, 22), (29, 44), (24, 44), (24, 50), (7, 50), (7, 44), (2, 44)], fill=W)
    shade_out = region(im.size, lambda e: e.polygon([(9, 24), (22, 24), (22, 48), (9, 48)], fill=1))
    for y in range(24, 49):
        for x in range(9, 23):
            if BAYER[y & 3][x & 3] >= 10:
                im.putpixel((x, y), 0)
    d.line([7, 36, 24, 36], fill=0)
    d.rectangle([10, 50, 13, 62], fill=W)
    d.rectangle([18, 50, 21, 62], fill=W)
    d.line([0, 63, 31, 63], fill=W)


# ------------------------------------------------------------ player
def juno(frame):
    """Juno Vasquez, station engineer: helmet with lamp, overalls,
    tool belt. Right-facing, 32x48 canvas, feet on row 47. Drawn solid:
    lit helmet and boots, dithered overalls, dark belt and seams."""
    im, d = canvas(32, 48)
    poses = {
        0: dict(lf=-3, rf=3, arm=0, crouch=0),
        1: dict(lf=-6, rf=5, arm=4, crouch=0),
        2: dict(lf=-2, rf=1, arm=1, crouch=0),
        3: dict(lf=5, rf=-6, arm=-4, crouch=0),
        4: dict(lf=1, rf=-2, arm=-1, crouch=0),
        5: dict(lf=-7, rf=7, arm=8, crouch=4),
        6: dict(lf=-5, rf=6, arm=10, crouch=10),
        7: dict(lf=-8, rf=8, arm=12, crouch=0),
    }
    p = poses[frame]
    c = p['crouch']
    hx = 16
    top = 2 + c
    ty = top + 13
    hip = ty + 16
    foot = 47
    knee = hip + (foot - hip) // 2
    # legs behind the body: solid, the far one hatched darker
    for i, fx in enumerate((p['lf'], p['rf'])):
        kx = hx + fx // 2
        sx = hx + (1 if fx > 0 else -1) * 2
        d.line([sx, hip, kx, knee], fill=W, width=4)
        d.line([kx, knee, hx + fx, foot - 2], fill=W, width=4)
        if i == 0:
            m = Image.new('1', im.size, 0)
            ImageDraw.Draw(m).line([sx, hip, kx, knee], fill=1, width=4)
            ImageDraw.Draw(m).line([kx, knee, hx + fx, foot - 2], fill=1, width=4)
            for y in range(48):
                for x in range(32):
                    if m.getpixel((x, y)) and (x + y) % 2:
                        im.putpixel((x, y), 0)
        d.rectangle([hx + fx - 2, foot - 2, hx + fx + 4, foot], fill=W)
    # torso: overalls in a 50% weave, a lit bib with a pocket
    d.rectangle([hx - 6, ty, hx + 6, ty + 16], fill=W)
    for yy in range(ty + 1, ty + 16):
        for xx in range(hx - 5, hx + 6):
            if (xx + yy) % 2:
                im.putpixel((xx, yy), 0)
    d.rectangle([hx - 3, ty + 2, hx + 3, ty + 7], fill=W)
    d.rectangle([hx - 1, ty + 4, hx + 1, ty + 5], fill=0)
    d.line([hx - 6, ty + 11, hx + 6, ty + 11], fill=0)          # belt
    d.line([hx - 6, ty + 12, hx + 6, ty + 12], fill=W)
    d.rectangle([hx + 3, ty + 12, hx + 6, ty + 15], fill=W)     # tool pouch
    d.line([hx + 4, ty + 13, hx + 5, ty + 13], fill=0)
    # arms: solid sleeves with a lit glove
    def arm(a, b):
        d.line([a, b], fill=W, width=3)
        d.rectangle([b[0] - 1, b[1] - 1, b[0] + 1, b[1] + 1], fill=W)
    if frame == 7:
        arm((hx - 5, ty + 2), (hx - 13, ty - 6))
        arm((hx + 5, ty + 2), (hx + 13, ty - 6))
    elif frame == 6:
        arm((hx + 5, ty + 3), (hx + 14, ty + 8))
        arm((hx - 5, ty + 3), (hx + 2, ty + 9))
    else:
        a = p['arm']
        arm((hx + 5, ty + 2), (hx + 5 + a // 2, ty + 12))
        arm((hx - 5, ty + 2), (hx - 5 - a // 2, ty + 12))
    # helmet: solid dome, dark visor band, lamp with a beam
    d.ellipse([hx - 6, top, hx + 6, top + 12], fill=W)
    d.rectangle([hx - 1, top + 6, hx + 6, top + 9], fill=0)
    im.putpixel((hx + 3, top + 7), W)                           # eye
    d.line([hx - 6, top + 5, hx + 6, top + 5], fill=0)
    d.rectangle([hx + 5, top + 2, hx + 8, top + 5], fill=W)
    d.line([hx + 9, top + 3, hx + 14, top + 1], fill=W)
    d.line([hx + 9, top + 4, hx + 14, top + 6], fill=W)
    return im


# ------------------------------------------------------------ robots
def robot(kind, frame):
    im, d = canvas(32, 32)
    if kind == 0:   # sweeper: low plough-fronted crawler
        d.rectangle([4, 13, 26, 25], fill=W)
        fillshape(im, 0, lambda e: None)
        for y in range(15, 24):
            for x in range(6, 25):
                if (x + y) % 2 and y > 18:
                    im.putpixel((x, y), 0)
        d.line([4, 18, 26, 18], fill=0)
        d.rectangle([7, 7, 18, 13], fill=W)
        d.rectangle([9, 9, 16, 11], fill=0)
        im.putpixel((14 + frame, 10), W)
        d.polygon([(26, 11), (31, 26), (26, 26)], fill=W)
        for k in range(14, 26, 3):
            im.putpixel((28, k), 0)
        for i, x in enumerate((9, 21)):
            d.ellipse([x - 5, 23, x + 5, 31], fill=W)
            d.ellipse([x - 3, 25, x + 3, 29], fill=0)
            a = (frame * 3 + i) % 4
            dx, dy = [(2, 0), (1, 1), (0, 2), (-1, 1)][a]
            d.line([x - dx, 27 - dy, x + dx, 27 + dy], fill=W)
    elif kind == 1:  # sentry: periscope turret on a tripod
        for x1 in (5, 27):
            d.line([16, 14, x1, 31], fill=W, width=2)
        d.line([16, 14, 16, 31], fill=W)
        d.rectangle([8, 1, 24, 14], fill=W)
        for y in range(3, 13):
            for x in range(18, 23):
                if (x + y) % 2:
                    im.putpixel((x, y), 0)
        d.rectangle([24, 4, 31, 9], fill=W)
        d.line([25, 9, 31, 9], fill=0)
        d.ellipse([11, 4, 19, 11], fill=0)
        if frame:
            d.ellipse([13, 6, 17, 9], fill=W)
        else:
            d.ellipse([11, 4, 19, 11], outline=W)
            im.putpixel((15, 7), W)
    elif kind == 2:  # hopper: dome on a coil spring
        top = 2 if frame else 9
        d.chord([5, top, 26, top + 20], 180, 360, fill=W)
        for y in range(top + 2, top + 10):
            for x in range(17, 25):
                if (x + y) % 2:
                    im.putpixel((x, y), 0)
        d.line([5, top + 10, 26, top + 10], fill=W)
        d.rectangle([10, top + 4, 13, top + 6], fill=0)
        d.rectangle([17, top + 4, 20, top + 6], fill=0)
        y = top + 11
        while y < 28:
            d.line([9, y, 22, y + 2], fill=W, width=2)
            y += 4 if frame else 3
        d.rectangle([7, 28, 24, 31], fill=W)
        d.line([8, 31, 24, 31], fill=0)
    else:            # drone: saucer with a rotor and a sensor tail
        if frame:
            d.line([3, 3, 28, 3], fill=W, width=2)
        else:
            d.line([9, 1, 22, 5], fill=W)
            d.line([9, 5, 22, 1], fill=W)
        d.line([16, 3, 16, 9], fill=W)
        d.ellipse([2, 9, 29, 22], fill=W)
        for y in range(16, 22):
            for x in range(3, 29):
                if (x + y) % 2:
                    im.putpixel((x, y), 0)
        d.line([2, 15, 29, 15], fill=0)
        d.arc([8, 10, 23, 18], 180, 360, fill=0)
        for x in range(7, 26, 5):
            d.rectangle([x, 17, x + 1, 18], fill=W)
        d.line([16, 22, 16, 26], fill=W)
        d.ellipse([12, 25, 20, 31], fill=W)
        im.putpixel((15 + frame, 28), 0)
    return im


# ------------------------------------------------------------ font
# 5x7 glyphs on an 8x8 cell, original design. Rows are strings, '#'=on.
FONT = {
 ' ': [],
 'A': [" ### ", "#   #", "#   #", "#####", "#   #", "#   #", "#   #"],
 'B': ["#### ", "#   #", "#### ", "#   #", "#   #", "#   #", "#### "],
 'C': [" ####", "#    ", "#    ", "#    ", "#    ", "#    ", " ####"],
 'D': ["#### ", "#   #", "#   #", "#   #", "#   #", "#   #", "#### "],
 'E': ["#####", "#    ", "#    ", "#### ", "#    ", "#    ", "#####"],
 'F': ["#####", "#    ", "#    ", "#### ", "#    ", "#    ", "#    "],
 'G': [" ####", "#    ", "#    ", "#  ##", "#   #", "#   #", " ### "],
 'H': ["#   #", "#   #", "#   #", "#####", "#   #", "#   #", "#   #"],
 'I': ["#####", "  #  ", "  #  ", "  #  ", "  #  ", "  #  ", "#####"],
 'J': ["  ###", "    #", "    #", "    #", "    #", "#   #", " ### "],
 'K': ["#   #", "#  # ", "# #  ", "##   ", "# #  ", "#  # ", "#   #"],
 'L': ["#    ", "#    ", "#    ", "#    ", "#    ", "#    ", "#####"],
 'M': ["#   #", "## ##", "# # #", "#   #", "#   #", "#   #", "#   #"],
 'N': ["#   #", "##  #", "# # #", "#  ##", "#   #", "#   #", "#   #"],
 'O': [" ### ", "#   #", "#   #", "#   #", "#   #", "#   #", " ### "],
 'P': ["#### ", "#   #", "#   #", "#### ", "#    ", "#    ", "#    "],
 'Q': [" ### ", "#   #", "#   #", "#   #", "# # #", "#  # ", " ## #"],
 'R': ["#### ", "#   #", "#   #", "#### ", "# #  ", "#  # ", "#   #"],
 'S': [" ####", "#    ", "#    ", " ### ", "    #", "    #", "#### "],
 'T': ["#####", "  #  ", "  #  ", "  #  ", "  #  ", "  #  ", "  #  "],
 'U': ["#   #", "#   #", "#   #", "#   #", "#   #", "#   #", " ### "],
 'V': ["#   #", "#   #", "#   #", "#   #", " # # ", " # # ", "  #  "],
 'W': ["#   #", "#   #", "#   #", "# # #", "# # #", "## ##", "#   #"],
 'X': ["#   #", " # # ", "  #  ", "  #  ", "  #  ", " # # ", "#   #"],
 'Y': ["#   #", " # # ", "  #  ", "  #  ", "  #  ", "  #  ", "  #  "],
 'Z': ["#####", "    #", "   # ", "  #  ", " #   ", "#    ", "#####"],
 '0': [" ### ", "#  ##", "# # #", "# # #", "# # #", "##  #", " ### "],
 '1': ["  #  ", " ##  ", "  #  ", "  #  ", "  #  ", "  #  ", " ### "],
 '2': [" ### ", "#   #", "    #", "   # ", "  #  ", " #   ", "#####"],
 '3': ["#### ", "    #", "    #", " ### ", "    #", "    #", "#### "],
 '4': ["   # ", "  ## ", " # # ", "#  # ", "#####", "   # ", "   # "],
 '5': ["#####", "#    ", "#### ", "    #", "    #", "#   #", " ### "],
 '6': [" ### ", "#    ", "#    ", "#### ", "#   #", "#   #", " ### "],
 '7': ["#####", "    #", "   # ", "  #  ", "  #  ", "  #  ", "  #  "],
 '8': [" ### ", "#   #", "#   #", " ### ", "#   #", "#   #", " ### "],
 '9': [" ### ", "#   #", "#   #", " ####", "    #", "    #", " ### "],
 '.': ["     ", "     ", "     ", "     ", "     ", " ##  ", " ##  "],
 ',': ["     ", "     ", "     ", "     ", " ##  ", "  #  ", " #   "],
 ':': ["     ", " ##  ", " ##  ", "     ", " ##  ", " ##  ", "     "],
 '-': ["     ", "     ", "     ", "#####", "     ", "     ", "     "],
 '!': ["  #  ", "  #  ", "  #  ", "  #  ", "  #  ", "     ", "  #  "],
 '?': [" ### ", "#   #", "    #", "  ## ", "  #  ", "     ", "  #  "],
 '/': ["    #", "    #", "   # ", "  #  ", " #   ", "#    ", "#    "],
 "'": ["  #  ", "  #  ", " #   ", "     ", "     ", "     ", "     "],
 '(': ["   # ", "  #  ", " #   ", " #   ", " #   ", "  #  ", "   # "],
 ')': [" #   ", "  #  ", "   # ", "   # ", "   # ", "  #  ", " #   "],
 '+': ["     ", "  #  ", "  #  ", "#####", "  #  ", "  #  ", "     "],
 '=': ["     ", "     ", "#####", "     ", "#####", "     ", "     "],
 '>': [" #   ", "  #  ", "   # ", "    #", "   # ", "  #  ", " #   "],
 '<': ["   # ", "  #  ", " #   ", "#    ", " #   ", "  #  ", "   # "],
 '#': [" # # ", "#####", " # # ", " # # ", "#####", " # # ", "     "],
 '*': ["     ", "# # #", " ### ", "#####", " ### ", "# # #", "     "],
 '[': [" ### ", " #   ", " #   ", " #   ", " #   ", " #   ", " ### "],
 ']': [" ### ", "   # ", "   # ", "   # ", "   # ", "   # ", " ### "],
 '%': ["##  #", "## # ", "   # ", "  #  ", " #   ", " # ##", "#  ##"],
 '^': ["  #  ", " ### ", "# # #", "  #  ", "  #  ", "  #  ", "  #  "],  # up arrow
 '_': ["  #  ", "  #  ", "  #  ", "  #  ", "# # #", " ### ", "  #  "],  # down arrow
}


def font_words():
    out = []
    for code in range(32, 96):
        g = FONT.get(chr(code), FONT['?'] if chr(code) not in FONT else [])
        rows = [0] * 8
        for y, r in enumerate(g):
            v = 0
            for x, ch in enumerate(r):
                if ch == '#':
                    v |= 0x40 >> x   # one blank column on the left
            rows[y] = v
        for i in range(0, 8, 2):
            out.append((rows[i] << 8) | rows[i + 1])
    return out


def emit(f, name, ws, per_line=8):
    f.write('unsigned %s[%d] = {\n' % (name, len(ws)))
    for i in range(0, len(ws), per_line):
        f.write('\t' + ', '.join('0x%04X' % w for w in ws[i:i + per_line]) + ',\n')
    f.write('};\n\n')


def main():
    out = sys.argv[1]
    nt = max(TILES) + 1
    tw = []
    for i in range(nt):
        tw += words(TILES.get(i, Image.new('1', (32, 32), 0)))
    pw = []
    for fr in range(8):
        pw += words(juno(fr))
    rw = []
    for k in range(4):
        for fr in range(2):
            rw += words(robot(k, fr))
    with open(out, 'w') as f:
        f.write('/* art.c - generated by gen_art.py; do not edit.\n'
                ' * Original art for Lifts and Robots: tiles, furniture,\n'
                ' * Juno, the maintenance robots and an 8x8 font. */\n')
        f.write('#include "lr.h"\n\n')
        f.write('int ntiles = %d;\n\n' % nt)
        emit(f, 'tiles', tw)
        emit(f, 'plspr', pw)
        emit(f, 'rbspr', rw)
        emit(f, 'font', font_words())
        # furniture table: letter, width, height, first tile
        f.write('char furnch[] = "%s";\n' % ''.join(x[0] for x in FURN))
        f.write('int furnw[] = {%s};\n' % ', '.join(str(x[1]) for x in FURN))
        f.write('int furnh[] = {%s};\n' % ', '.join(str(x[2]) for x in FURN))
        f.write('int furnt[] = {%s};\n' % ', '.join(str(x[3]) for x in FURN))
        f.write('char *furnname[] = {%s};\n' % ', '.join('"%s"' % x[4] for x in FURN))
    if len(sys.argv) > 2:
        sheet = Image.new('1', (32 * 16 + 40, 32 * 4 + 48 + 40 + 40), 0)
        for i in range(nt):
            if i in TILES:
                sheet.paste(TILES[i], ((i % 16) * 32, (i // 16) * 32))
        for fr in range(8):
            sheet.paste(juno(fr), (fr * 36, 32 * 4))
        for k in range(4):
            for fr in range(2):
                sheet.paste(robot(k, fr), (300 + (k * 2 + fr) * 34, 32 * 4))
        sheet.convert('L').resize((sheet.size[0] * 2, sheet.size[1] * 2)).save(sys.argv[2])
    print('tiles', nt, 'furniture', len(FURN), 'words', len(tw) + len(pw) + len(rw))


main()
