#!/usr/bin/env python3
"""cychot.py LOUT LOG [A B]: per-function estimated Z8001 cycles from
mkgamekit's CYCPC lines, mapped through the Coherent l.out symbol table.
With two cyc runs in LOG (e.g. lantern -b 10 and -b 110) it prints the
difference divided by FRAMES (default 100): the cost of one frame."""
import sys, re
b = open(sys.argv[1], 'rb').read()
c32 = lambda o: ((b[o] | b[o+1] << 8) << 16) | b[o+2] | b[o+3] << 8
u16 = lambda o: b[o] | b[o+1] << 8
hl = u16(6)
sz = [c32(8 + 4*k) for k in range(9)]
o = hl + sum(sz[:5])
syms = [(u16(o+22*k+16), c32(o+22*k+18), b[o+22*k:o+22*k+16].split(b'\0')[0].decode())
        for k in range(sz[7] // 22)]
cseg = [a >> 24 for t, a, n in syms if n == 'start'][0]
funcs = sorted((a & 0xFFFF, n) for t, a, n in syms if (a >> 24) == cseg)
def fn(x):
    r = '?'
    for a, n in funcs:
        if a <= x: r = n
        else: break
    return r
frames = int(sys.argv[3]) if len(sys.argv) > 3 else 100
log = open(sys.argv[2], errors='replace').read()
parts = log.split('CYCTOTAL')[1:]
runs = []
for p in parts:
    tot = {'(kernel)': 0}
    head = p.splitlines()[0]
    m = re.search(r'sys steps \d+ cycles (\d+)', head)
    tot['(kernel)'] = int(m.group(1))
    for m in re.finditer(r'CYCPC (\w+) (\d+) (\w+) (\w+) (\d+)', p):
        f = fn(int(m.group(1), 16))
        tot[f] = tot.get(f, 0) + int(m.group(2)) * int(m.group(5))
    runs.append((head, tot))
if len(runs) >= 2:
    a, b2 = runs[-2][1], runs[-1][1]
    d = {f: (b2.get(f, 0) - a.get(f, 0)) / frames for f in set(a) | set(b2)}
    T = sum(d.values())
    print('per frame: %.0f cycles -> %.1f fps at 6 MHz' % (T, 6e6 / T))
    for f, c in sorted(d.items(), key=lambda x: -x[1])[:25]:
        print('  %-16s %9.0f %5.1f%%' % (f, c, 100 * c / T))
