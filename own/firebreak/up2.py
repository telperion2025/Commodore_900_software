"""up2.py - 1-bit pixel art doubling that keeps it crisp.

up2(rows) takes a list of strings ('#' lit, anything else dark) and
returns rows twice the size: Scale2x (EPX) for edges and diagonals,
and, for a pixel whose four neighbours are all the other colour, a
2x2 diagonal: a fine checkerboard where both diagonals continue (a
coarse checkerboard stays dithered at the new size instead of turning
into 2x2 blocks), the one diagonal a 1-px line runs along, or a solid
dot when the pixel stands alone.
"""

def up2(rows, lit='#', dark='.'):
    h, w = len(rows), len(rows[0])
    g = [[c == lit for c in r] for r in rows]
    def at(x, y, d):
        if 0 <= x < w and 0 <= y < h:
            return g[y][x]
        return d
    out = [[False] * (2 * w) for _ in range(2 * h)]
    for y in range(h):
        for x in range(w):
            p = g[y][x]
            b, d, f, hh = at(x, y-1, p), at(x-1, y, p), at(x+1, y, p), at(x, y+1, p)
            if b != p and d != p and f != p and hh != p and \
               0 < x < w-1 and 0 < y < h-1:
                nw, ne = at(x-1, y-1, not p), at(x+1, y-1, not p)
                sw, se = at(x-1, y+1, not p), at(x+1, y+1, not p)
                back = nw == p or se == p      # a '\' line through here
                fwd = ne == p or sw == p       # a '/' line through here
                if back and fwd:
                    # part of a checkerboard: keep it fine
                    e = [p, not p, not p, p] if (x + y) % 2 == 0 else [not p, p, p, not p]
                elif back:
                    e = [p, not p, not p, p]
                elif fwd:
                    e = [not p, p, p, not p]
                else:
                    # alone on the other colour: a dot, not a diagonal
                    e = [p, p, p, p]
            else:
                e0 = d if (b == d and b != f and d != hh) else p
                e1 = f if (b == f and b != d and f != hh) else p
                e2 = d if (d == hh and d != b and hh != f) else p
                e3 = f if (hh == f and d != hh and b != f) else p
                e = [e0, e1, e2, e3]
            out[2*y][2*x], out[2*y][2*x+1] = e[0], e[1]
            out[2*y+1][2*x], out[2*y+1][2*x+1] = e[2], e[3]
    return [''.join(lit if v else dark for v in r) for r in out]
