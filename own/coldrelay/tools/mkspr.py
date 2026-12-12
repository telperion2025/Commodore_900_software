#!/usr/bin/env python3
"""mkspr.py - generate crspr.c: Cold Relay's sprites and HUD font.

usage: mkspr.py OUT.c [PREVIEW.png]

Every picture is drawn here from shapes (no source images): the
maintenance machines that hunt the player, their wrecks, the pickups
and the two tools the player fights with. A texel holds a shade 0..16
(0 black, 16 white, lit for sector light 13) or is see-through; the C
tables keep shade + 1, 0 for see-through, column by column (the
renderer draws columns). The font is 5x7, drawn here too.
"""
import sys

T = None   # see-through


class Pic:
    def __init__(self, name, w, h):
        self.name, self.w, self.h = name, w, h
        self.p = [[T] * w for _ in range(h)]

    def put(self, x, y, v):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.p[y][x] = v

    def rect(self, x0, y0, x1, y1, v):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                self.put(x, y, v)

    def frame(self, x0, y0, x1, y1, v):
        for x in range(x0, x1 + 1):
            self.put(x, y0, v)
            self.put(x, y1, v)
        for y in range(y0, y1 + 1):
            self.put(x0, y, v)
            self.put(x1, y, v)

    def ellipse(self, cx, cy, rx, ry, v, shade=0):
        """filled; shade > 0 darkens toward the lower right"""
        for y in range(self.h):
            for x in range(self.w):
                dx, dy = (x + 0.5 - cx) / rx, (y + 0.5 - cy) / ry
                d = dx * dx + dy * dy
                if d <= 1.0:
                    s = v - int(shade * max(0.0, (dx + dy) / 2 + 0.2))
                    self.put(x, y, max(1, min(16, s)))

    def line(self, x0, y0, x1, y1, v):
        n = max(abs(x1 - x0), abs(y1 - y0), 1)
        for i in range(n + 1):
            self.put(round(x0 + (x1 - x0) * i / n), round(y0 + (y1 - y0) * i / n), v)

    def outline(self):
        """a black edge round every shape, so it reads against any wall"""
        q = [row[:] for row in self.p]
        for y in range(self.h):
            for x in range(self.w):
                if self.p[y][x] is T:
                    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                        xx, yy = x + dx, y + dy
                        if 0 <= xx < self.w and 0 <= yy < self.h and \
                                self.p[yy][xx] not in (T, 0):
                            q[y][x] = 0
                            break
        self.p = q


# ---- the ice-cutter crawler: a low tracked cutter, one sensor eye,
# a saw arm forward. World size 48 x 32.
def crawler(step, attack=False, pain=False):
    p = Pic('crawl', 24, 16)
    lit = 2 if pain else 0
    # tracks
    p.rect(1, 11, 22, 14, 3)
    for x in range(2 + step, 22, 3):
        p.rect(x, 12, x, 13, 6)
    p.rect(3, 10, 20, 10, 5)
    # hull
    p.ellipse(12, 8, 9.5, 4.5, 11 + lit, shade=4)
    p.rect(5, 4, 18, 5, 9 + lit)
    # sensor eye
    p.ellipse(12, 6.5, 2.6, 1.8, 2)
    p.put(12, 6, 16)
    p.put(11, 6, 15 if attack else 13)
    # saw arm
    if attack:
        p.line(4, 8, 0, 2, 12)
        p.ellipse(1.5, 2.5, 1.8, 1.8, 16)
    else:
        p.line(4, 9, 0, 7, 12)
        p.ellipse(1.5, 7.5, 1.8, 1.8, 13)
    p.outline()
    return p


def crawler_dead():
    p = Pic('crawlx', 24, 16)
    p.rect(1, 13, 22, 15, 3)
    p.ellipse(11, 12, 9, 2.6, 7, shade=3)
    p.line(14, 11, 21, 8, 9)
    p.put(9, 11, 1)
    p.put(10, 12, 1)
    p.outline()
    return p


# ---- the welding warden: a two-legged frame with a cab and a torch
# arm. World size 32 x 64.
def warden(step, fire=False, pain=False):
    p = Pic('ward', 16, 32)
    lit = 2 if pain else 0
    # legs
    l = 1 if step else -1
    p.line(5, 20, 4 - l, 30, 5)
    p.line(6, 20, 5 - l, 30, 6)
    p.line(10, 20, 11 + l, 30, 5)
    p.line(9, 20, 10 + l, 30, 6)
    p.rect(2 - l, 30, 6 - l, 31, 4)
    p.rect(9 + l, 30, 13 + l, 31, 4)
    # hips and torso
    p.rect(4, 17, 11, 20, 7)
    p.rect(3, 8, 12, 17, 10 + lit)
    p.rect(3, 8, 3, 17, 12 + lit)
    p.rect(5, 12, 10, 13, 6)
    # cab with a visor slit
    p.rect(5, 2, 10, 7, 12 + lit)
    p.rect(6, 4, 9, 4, 15 if fire else 2)
    # torch arm
    p.rect(12, 9, 14, 11, 8)
    p.line(14, 11, 15, 16, 9)
    if fire:
        p.ellipse(14.5, 18, 1.6, 2.2, 16)
    # the other arm, folded
    p.rect(1, 9, 2, 14, 7)
    p.outline()
    return p


def warden_dead():
    p = Pic('wardx', 16, 32)
    p.rect(0, 28, 15, 31, 4)
    p.rect(2, 24, 13, 28, 8)
    p.rect(4, 21, 9, 24, 10)
    p.rect(5, 22, 8, 22, 1)
    p.line(11, 24, 15, 20, 7)
    p.outline()
    return p


# ---- pickups. World size 24 x 16.
def rivets():
    p = Pic('rivets', 12, 8)
    p.rect(0, 2, 11, 7, 9)
    p.rect(0, 2, 11, 2, 13)
    for x in (2, 5, 8):
        p.rect(x, 4, x + 1, 5, 15)
    p.outline()
    return p


def cells():
    p = Pic('cells', 12, 8)
    p.rect(1, 1, 10, 7, 6)
    p.rect(3, 0, 8, 1, 10)
    p.line(4, 2, 7, 4, 16)
    p.line(7, 4, 4, 6, 16)
    p.outline()
    return p


def patch():
    p = Pic('patch', 12, 8)
    p.rect(0, 1, 11, 7, 14)
    p.rect(5, 2, 6, 6, 2)
    p.rect(3, 4, 8, 4, 2)
    p.outline()
    return p


# ---- the player's tools, seen from behind, in view pixels of the
# largest view (scaled down with it)
def driver(fire):
    p = Pic('drv', 20, 16)
    p.rect(7, 4, 12, 15, 7)        # body
    p.rect(8, 0, 11, 4, 9)         # barrel
    p.rect(8, 0, 11, 0, 3)
    p.rect(6, 10, 13, 15, 5)       # grip and hand
    p.rect(12, 6, 13, 9, 11)
    if fire:
        p.ellipse(9.5, 0.5, 3.5, 2.5, 16)
    p.outline()
    return p


def caster(fire):
    p = Pic('arc', 28, 18)
    p.rect(9, 6, 18, 17, 6)
    p.rect(11, 1, 16, 6, 8)
    p.rect(10, 0, 11, 3, 12)       # the two prongs
    p.rect(16, 0, 17, 3, 12)
    p.rect(12, 8, 15, 11, 13)      # cell window
    p.rect(7, 12, 20, 17, 4)
    if fire:
        for x in range(10, 18):
            p.put(x, (x * 7) % 3, 16)
        p.ellipse(14, 1, 6, 2.2, 16)
    p.outline()
    return p


PICS = [
    ('SP_CRW0', crawler(0)), ('SP_CRW1', crawler(1)),
    ('SP_CRWA', crawler(0, attack=True)), ('SP_CRWP', crawler(1, pain=True)),
    ('SP_CRWX', crawler_dead()),
    ('SP_WRD0', warden(0)), ('SP_WRD1', warden(1)),
    ('SP_WRDA', warden(0, fire=True)), ('SP_WRDP', warden(1, pain=True)),
    ('SP_WRDX', warden_dead()),
    ('SP_RIV', rivets()), ('SP_CEL', cells()), ('SP_PAT', patch()),
    ('SP_DRV0', driver(False)), ('SP_DRV1', driver(True)),
    ('SP_ARC0', caster(False)), ('SP_ARC1', caster(True)),
]

# 5x7 font for the status strip: '#' lit
FONT = {
    '0': ['.###.', '#...#', '#..##', '#.#.#', '##..#', '#...#', '.###.'],
    '1': ['..#..', '.##..', '..#..', '..#..', '..#..', '..#..', '.###.'],
    '2': ['.###.', '#...#', '....#', '..##.', '.#...', '#....', '#####'],
    '3': ['####.', '....#', '....#', '.###.', '....#', '....#', '####.'],
    '4': ['...#.', '..##.', '.#.#.', '#..#.', '#####', '...#.', '...#.'],
    '5': ['#####', '#....', '####.', '....#', '....#', '#...#', '.###.'],
    '6': ['..##.', '.#...', '#....', '####.', '#...#', '#...#', '.###.'],
    '7': ['#####', '....#', '...#.', '..#..', '.#...', '.#...', '.#...'],
    '8': ['.###.', '#...#', '#...#', '.###.', '#...#', '#...#', '.###.'],
    '9': ['.###.', '#...#', '#...#', '.####', '....#', '...#.', '.##..'],
    'A': ['.###.', '#...#', '#...#', '#####', '#...#', '#...#', '#...#'],
    'B': ['####.', '#...#', '#...#', '####.', '#...#', '#...#', '####.'],
    'C': ['.###.', '#...#', '#....', '#....', '#....', '#...#', '.###.'],
    'D': ['###..', '#..#.', '#...#', '#...#', '#...#', '#..#.', '###..'],
    'E': ['#####', '#....', '#....', '####.', '#....', '#....', '#####'],
    'F': ['#####', '#....', '#....', '####.', '#....', '#....', '#....'],
    'G': ['.###.', '#...#', '#....', '#.###', '#...#', '#...#', '.####'],
    'H': ['#...#', '#...#', '#...#', '#####', '#...#', '#...#', '#...#'],
    'I': ['.###.', '..#..', '..#..', '..#..', '..#..', '..#..', '.###.'],
    'J': ['..###', '...#.', '...#.', '...#.', '...#.', '#..#.', '.##..'],
    'K': ['#...#', '#..#.', '#.#..', '##...', '#.#..', '#..#.', '#...#'],
    'L': ['#....', '#....', '#....', '#....', '#....', '#....', '#####'],
    'M': ['#...#', '##.##', '#.#.#', '#.#.#', '#...#', '#...#', '#...#'],
    'N': ['#...#', '#...#', '##..#', '#.#.#', '#..##', '#...#', '#...#'],
    'O': ['.###.', '#...#', '#...#', '#...#', '#...#', '#...#', '.###.'],
    'P': ['####.', '#...#', '#...#', '####.', '#....', '#....', '#....'],
    'Q': ['.###.', '#...#', '#...#', '#...#', '#.#.#', '#..#.', '.##.#'],
    'R': ['####.', '#...#', '#...#', '####.', '#.#..', '#..#.', '#...#'],
    'S': ['.####', '#....', '#....', '.###.', '....#', '....#', '####.'],
    'T': ['#####', '..#..', '..#..', '..#..', '..#..', '..#..', '..#..'],
    'U': ['#...#', '#...#', '#...#', '#...#', '#...#', '#...#', '.###.'],
    'V': ['#...#', '#...#', '#...#', '#...#', '#...#', '.#.#.', '..#..'],
    'W': ['#...#', '#...#', '#...#', '#.#.#', '#.#.#', '#.#.#', '.#.#.'],
    'X': ['#...#', '#...#', '.#.#.', '..#..', '.#.#.', '#...#', '#...#'],
    'Y': ['#...#', '#...#', '.#.#.', '..#..', '..#..', '..#..', '..#..'],
    'Z': ['#####', '....#', '...#.', '..#..', '.#...', '#....', '#####'],
    ':': ['.....', '..#..', '..#..', '.....', '..#..', '..#..', '.....'],
    '-': ['.....', '.....', '.....', '.###.', '.....', '.....', '.....'],
    '/': ['....#', '....#', '...#.', '..#..', '.#...', '#....', '#....'],
    '.': ['.....', '.....', '.....', '.....', '.....', '.##..', '.##..'],
    ' ': ['.....'] * 7,
}


def main():
    out = sys.argv[1]
    data, offs, ws, hs = [], [], [], []
    for name, p in PICS:
        offs.append(len(data))
        ws.append(p.w)
        hs.append(p.h)
        for x in range(p.w):
            for y in range(p.h):
                v = p.p[y][x]
                data.append(0 if v is T else v + 1)
    chars = ''.join(sorted(FONT))
    glyph = []
    for c in chars:
        rows = FONT[c]
        assert len(rows) == 7 and all(len(r) == 5 for r in rows), c
        for r in rows:
            glyph.append(int(r.replace('#', '1').replace('.', '0'), 2) << 3)

    def arr(kind, name, vals):
        body = ''
        for k in range(0, len(vals), 16):
            body += '\t' + ', '.join(str(v) for v in vals[k:k + 16]) + ',\n'
        return f'{kind} {name}[] = {{\n{body.rstrip(",\n")}\n}};\n'

    with open(out, 'w') as o:
        o.write('/* crspr.c - generated by tools/mkspr.py; do not edit */\n')
        for i, (name, p) in enumerate(PICS):
            o.write(f'/* {i} {name} {p.w}x{p.h} */\n')
        o.write(arr('int', 'sprw', ws))
        o.write(arr('int', 'sprh', hs))
        o.write(arr('int', 'sproff', offs))
        o.write(arr('char', 'sprdat', data))
        o.write(f'char fontch[] = "{chars}";\n')
        o.write(arr('char', 'fontgl', glyph))
    with open(out.replace('.c', '.h'), 'w') as o:
        o.write('/* crspr.h - generated by tools/mkspr.py; do not edit */\n')
        for i, (name, p) in enumerate(PICS):
            o.write(f'#define {name} {i}\n')
        o.write('extern int sprw[], sprh[], sproff[];\nextern char sprdat[];\n')
        o.write('extern char fontch[], fontgl[];\n')
    if len(sys.argv) > 2:
        from PIL import Image
        sc = 6
        W = sum(p.w + 2 for _, p in PICS) * sc
        H = max(p.h for _, p in PICS) * sc
        im = Image.new('RGB', (W, H), (60, 20, 60))
        x0 = 0
        for _, p in PICS:
            for y in range(p.h):
                for x in range(p.w):
                    v = p.p[y][x]
                    if v is not T:
                        g = v * 255 // 16
                        for a in range(sc):
                            for b in range(sc):
                                im.putpixel((x0 + x * sc + a, y * sc + b), (g, g, g))
            x0 += (p.w + 2) * sc
        im.save(sys.argv[2])
    print(f'{out}: {len(PICS)} pictures, {len(data)} texels, {len(chars)} glyphs')


if __name__ == '__main__':
    main()
