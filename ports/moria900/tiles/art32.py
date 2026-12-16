"""art32.py - the 32x32 terrain and hand-drawn tiles for the Umoria C900
tile set (mktiles.py). Everything else is doubled from the 16x16 art in
art/*.txt by up2.py. Original artwork for this port.

Each function returns 32 strings of 32 characters, '#' lit, '.' dark.
"""
import random

N = 32

def blank():
    return [[0] * N for _ in range(N)]

def rows(g):
    return [''.join('#' if v else '.' for v in r) for r in g]

def bricks(face, seed):
    """running-bond blocks 16x8 with dark mortar: each face lit, a
    checkered shadow along its bottom and right, and face(g, x0, y0, rnd)
    cutting its texture into it (x0, y0 the face's top left, 15x7)"""
    g = blank()
    rnd = random.Random(seed)
    for by in range(4):
        y0 = by * 8
        off = 0 if by % 2 == 0 else 8
        for bx in range(-1, 2):
            x0 = bx * 16 + off + 1
            for y in range(y0 + 1, y0 + 8):
                for x in range(x0, x0 + 15):
                    shade = y == y0 + 7 or x == x0 + 14
                    put(g, x, y, 0 if shade and (x + y) % 2 else 1)
            face(g, x0, y0 + 1, rnd)
    return g

def put(g, x, y, v=1):
    if 0 <= x < N and 0 <= y < N:
        g[y][x] = v

def face_grit(n):
    def f(g, x0, y0, rnd):
        for _ in range(n):
            put(g, x0 + rnd.randrange(1, 13), y0 + rnd.randrange(1, 5), 0)
    return f

def face_hatch(g, x0, y0, rnd):
    """magma: darker stone, a coarse diagonal weave"""
    for y in range(y0, y0 + 6):
        for x in range(x0, x0 + 14):
            if (x + y) % 3 == 0 or ((x - y) % 6 == 0 and rnd.random() < .5):
                put(g, x, y, 0)

def face_crystal(g, x0, y0, rnd):
    """quartz: a crystal outlined in most faces"""
    if rnd.random() < .75:
        cx, cy = x0 + rnd.randrange(3, 11), y0 + 3
        for dx, dy in ((0, -3), (-1, -2), (1, -2), (-2, -1), (2, -1), (-2, 0),
                       (2, 0), (-2, 1), (2, 1), (-1, 2), (1, 2), (0, 3)):
            put(g, cx + dx, cy + dy, 0)
        put(g, cx, cy - 1, 0)
    face_grit(1)(g, x0, y0, rnd)

def face_gold(g, x0, y0, rnd):
    """a treasure vein: nuggets ringed in dark, a glint in each"""
    if rnd.random() < .85:
        cx, cy = x0 + rnd.randrange(3, 11), y0 + 3
        for dy in range(-3, 4):
            for dx in range(-3, 4):
                d = abs(dx) + abs(dy)
                if d == 3 or (d < 3 and (dx + dy) % 2 == 0 and d > 0):
                    put(g, cx + dx, cy + dy, 0)

def granite():
    return rows(bricks(face_grit(3), 1))

def magma():
    return rows(bricks(face_hatch, 2))

def quartz():
    return rows(bricks(face_crystal, 3))

def vein_treasure():
    return rows(bricks(face_gold, 4))

def face_dressed(g, x0, y0, rnd):
    """permanent rock: big dressed blocks, a 50% face with a lit rim"""
    for y in range(y0 + 1, y0 + 6):
        for x in range(x0 + 1, x0 + 13):
            if (x + y) % 2:
                put(g, x, y, 0)

def permanent():
    """the dungeon's edge and the town's buildings: dressed stone in a
    running bond, darker than granite, seamless from tile to tile"""
    return rows(bricks(face_dressed, 5))

def floor():
    """a lit room: flagstones 16 px across, dotted joints, a few chips"""
    g = blank()
    rnd = random.Random(7)
    for i in range(0, N, 4):
        put(g, i, 0)
        put(g, i + 2, 16)
        put(g, 0, i + 2)
        put(g, 16 if i < 16 else 8, i)
    for _ in range(6):
        put(g, rnd.randrange(2, 31), rnd.randrange(2, 31))
    return rows(g)

def floor_dark():
    """remembered but unlit floor: two specks"""
    g = blank()
    put(g, 0, 0)
    put(g, 16, 16)
    return rows(g)

# hand-drawn: '#' lit, '.' dark
PLAYER = """
................................
..............####..............
............########............
...........##########...........
...........##.####.##...........
...........##########...........
............#.####.#............
.............######.............
..............####..............
..........############..........
........################.....#..
.......##################...###.
......####.##########.###..#.#..
......###..##########..###.#....
.....###...####..####...######..
.....###...##########....##.#...
....####...##########.....#.....
....###....##########...........
.....#.....##########...........
....###....#.######.#...........
....#.#....##########...........
....###....####..####...........
...........####..####...........
...........####..####...........
...........###....###...........
...........###....###...........
...........###....###...........
..........####....####..........
.........#####....#####.........
.........#####....#####.........
................................
................................
"""

def hand(s):
    r = [ln for ln in s.strip('\n').split('\n')]
    assert len(r) == N and all(len(x) == N for x in r), [len(x) for x in r]
    return r

TILES = {
    'granite': granite, 'magma': magma, 'quartz': quartz,
    'vein_treasure': vein_treasure, 'permanent': permanent,
    'floor': floor, 'floor_dark': floor_dark,
    'player': lambda: hand(PLAYER),
}
