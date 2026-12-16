"""art16.py - Firebreak's terrain tiles at the screen's own resolution.

The playfield is 512x384 logical pixels shown doubled, but the terrain
is drawn from 16x16 tiles, one screen pixel each (mkart.py). Each tile
here is 16 strings of 16 characters, '#' lit. Tiles not listed are
doubled from their 8x8 art by up2.py. mkart.py makes each tile's 8x8
version by OR-ing every 2x2 block, so a native lit pixel always lies in
a lit logical one (see blitpf in firebreak.c).
"""
import math, random

def grid(n=16):
    return [[0] * n for _ in range(n)]

def rows(g):
    return [''.join('#' if v else '.' for v in r) for r in g]

def put(g, x, y, v=1):
    if 0 <= y < len(g) and 0 <= x < len(g[0]):
        g[y][x] = v

def speck(seed, n, shapes):
    g = grid()
    r = random.Random(seed)
    for _ in range(n):
        x, y = r.randrange(1, 14), r.randrange(1, 14)
        for dx, dy in r.choice(shapes):
            put(g, x + dx, y + dy)
    return rows(g)

DOT = [(0, 0)]
TUFT = [(0, 0), (-1, 1), (1, 1)]               # a blade pair: ^
TUFT2 = [(0, 0), (-1, 1), (1, 1), (2, 0), (3, 1)]
SPRIG = [(0, 0), (0, 1), (-1, 2), (1, 2)]

def tree():
    """a 32x32 broadleaf crown seen from above, lit from the upper left:
    overlapping leaf clumps, each with a bright rim on its lit side and
    a 25% fill, the crown's shadow side darker; split into four tiles"""
    g = grid(32)
    clumps = [(16, 16, 9.5), (10, 10, 6), (21, 9, 6), (9, 21, 6), (22, 22, 6),
              (16, 6, 5), (6, 15, 5), (26, 15, 5), (15, 26, 5), (15, 15, 5)]
    cover = [[None] * 32 for _ in range(32)]
    for i, (cx, cy, r) in enumerate(clumps):
        for y in range(32):
            for x in range(32):
                if math.hypot(x - cx + .5, y - cy + .5) <= r:
                    cover[y][x] = i
    for y in range(32):
        for x in range(32):
            i = cover[y][x]
            if i is None:
                continue
            cx, cy, r = clumps[i]
            dx, dy = x - cx + .5, y - cy + .5
            d = math.hypot(dx, dy)
            outer = any(not (0 <= x + ex < 32 and 0 <= y + ey < 32)
                        or cover[y + ey][x + ex] is None
                        for ex, ey in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            lit = (-dx - dy) / (1.414 * max(d, .1))      # 1 facing the light
            shade = (x + y) / 62                          # crown's own shadow
            if outer:
                g[y][x] = 1
            elif d > r - 1.6 and lit > 0.3:
                g[y][x] = 1                               # clump's lit rim
            elif d > r - 1.6 and lit < -0.5:
                g[y][x] = 0                               # clump's dark edge
            elif shade < 0.45:
                g[y][x] = 1 if (x + y) % 2 == 0 else 0
            elif shade < 0.7:
                g[y][x] = 1 if x % 2 == 0 and y % 2 == 0 else 0
            else:
                g[y][x] = 1 if (x + 2 * y) % 6 == 0 else 0
    out = {}
    for name, (ox, oy) in (('treeTL', (0, 0)), ('treeTR', (16, 0)),
                           ('treeBL', (0, 16)), ('treeBR', (16, 16))):
        out[name] = rows([row[ox:ox + 16] for row in g[oy:oy + 16]])
    return out

def rock():
    """a boulder: outline, a solid lit cap, a checker flank, a hatched
    shadow, two cracks"""
    g = grid()
    for y in range(16):
        for x in range(16):
            d = ((x - 7.5) / 7.3) ** 2 + ((y - 8.5) / 6.6) ** 2
            if d > 1:
                continue
            u = (x - 7.5) + (y - 8.5)
            if d > 0.75:
                g[y][x] = 1
            elif u < -6:
                g[y][x] = 1
            elif u < 1:
                g[y][x] = 1 if (x + y) % 2 == 0 else 0
            else:
                g[y][x] = 1 if (x - y) % 3 == 0 else 0
    for x, y in ((4, 5), (5, 6), (6, 6), (7, 7), (10, 11), (11, 11)):
        put(g, x, y, 0)
    return rows(g)

def water(phase):
    g = grid()
    for k in range(3):
        y0 = 2 + k * 5
        for x in range(16):
            y = y0 + round(1.2 * math.sin((x + phase * 4 + k * 5) * math.pi / 4))
            if (x + k) % 8 < 6:
                put(g, x, y)
    for x, y in ((3 + phase * 6, 13), (11 - phase * 5, 8)):
        put(g, x % 16, y)
    return rows(g)

def fire(phase):
    """two tongues of flame over glowing embers"""
    g = grid()
    r = random.Random(5 + phase)
    for i, (bx, h) in enumerate(((4, 12 - phase * 3), (11, 9 + phase * 3))):
        for y in range(16 - h, 15):
            t = (y - (16 - h)) / h
            w = 0.5 + 3.2 * t * (1.1 - t) * 2
            sway = math.sin(y * 0.9 + phase * 2 + i) * (1 - t)
            for x in range(16):
                d = abs(x - bx - sway)
                if d < w - 0.8 and t > 0.25:
                    g[y][x] = 1 if (x + y) % 2 else 0   # glowing core
                elif d < w:
                    g[y][x] = 1                          # bright rim
    for x in range(1, 15):
        put(g, x, 15)
        if r.random() < .5:
            put(g, x, 14)
    return rows(g)

def ash():
    return speck(21, 6, [DOT, [(0, 0), (1, 0)], [(0, 0), (1, 1)]])

TILES16 = {
    'ground': speck(1, 3, [DOT]),
    'grass': speck(2, 4, [TUFT, TUFT2]),
    'brush': speck(3, 9, [TUFT, TUFT2, SPRIG]),
    'rock': rock(),
    'water1': water(0),
    'water2': water(1),
    'fire1': fire(0),
    'fire2': fire(1),
    'ash': ash(),
}
TILES16.update(tree())
