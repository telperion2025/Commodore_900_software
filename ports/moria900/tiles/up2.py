"""up2.py - 1-bit pixel art doubling that keeps it crisp.

up2(rows) takes a list of strings ('#' lit, anything else dark) and
returns rows twice the size: Scale2x (EPX) for edges and diagonals,
and a fine checkerboard for pixels that are part of a coarse one
(all four neighbours the other colour), so dithered areas stay
dithered at the new size instead of turning into 2x2 blocks.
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
                # part of a checkerboard: keep it fine
                e = [p, not p, not p, p] if (x + y) % 2 == 0 else [not p, p, p, not p]
                # single lit pixel on dark ground stays a dot, not a diagonal
                if p and at(x-1, y-1, False) is False and at(x+1, y+1, False) is False \
                   and at(x+1, y-1, False) is False and at(x-1, y+1, False) is False:
                    e = [True, True, True, True]
            else:
                e0 = d if (b == d and b != f and d != hh) else p
                e1 = f if (b == f and b != d and f != hh) else p
                e2 = d if (d == hh and d != b and hh != f) else p
                e3 = f if (hh == f and d != hh and b != f) else p
                e = [e0, e1, e2, e3]
            out[2*y][2*x], out[2*y][2*x+1] = e[0], e[1]
            out[2*y+1][2*x], out[2*y+1][2*x+1] = e[2], e[3]
    return [''.join(lit if v else dark for v in r) for r in out]
