#!/usr/bin/env python3
"""mkships.py OUT.s - Farhaul's ship models.

Every hull is the convex hull of the points given here (all designs
are Farhaul's own). Faces come out of the hull with outward normals,
edges are the polygon sides, and 'decals' are extra lines that lie on
a hull face (engine grilles, the station's docking slot): they are
drawn when that face is visible.

Model record (all in the program's one segment):
  .byte nverts, nedges, nfaces, flags
  .word radius             bounding radius, world units
  nverts x .word x4, y4, z4   vertex coordinates times 4
  nfaces x .byte nx, ny, nz, 0 ; .word d
                           outward normal (length ~64), d = n.p for a
                           point p on the face (world units)
  nedges x .byte v1, v2, f1, f2   vertex indexes, the two faces
The renderer draws an edge when f1 or f2 faces the camera.

models lists every model; modelsf lists the plainer ones that the small-
window build (views.s) draws beyond VLOD units: the hull without its
decals, or a hull of fewer points where one is given here.  The station
keeps its slot at every range.
"""
import sys, itertools, math

# Small vector helpers.
def sub(a, b): return (a[0]-b[0], a[1]-b[1], a[2]-b[2])
def cross(a, b): return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])
def dot(a, b): return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]

def hull(pts):
    """faces of the convex hull: list of (normal, d, [vertex indexes in order])"""
    n = len(pts)
    faces = []
    seen = set()
    # Try every plane through three points. It is a face if all other
    # points lie on one side of it. Slow, but the models have at most 12
    # points.
    for i, j, k in itertools.combinations(range(n), 3):
        nrm = cross(sub(pts[j], pts[i]), sub(pts[k], pts[i]))
        if nrm == (0, 0, 0):
            continue
        d = dot(nrm, pts[i])
        side = [dot(nrm, p) - d for p in pts]
        if all(s <= 0 for s in side):
            pass
        elif all(s >= 0 for s in side):
            nrm = (-nrm[0], -nrm[1], -nrm[2]); d = -d
            side = [-s for s in side]
        else:
            continue
        # A face with more than three corners turns up several times; keep
        # it once.
        on = tuple(sorted(m for m in range(n) if side[m] == 0))
        if on in seen:
            continue
        seen.add(on)
        # order the face's vertices around its centre
        c = [sum(pts[m][a] for m in on) / len(on) for a in range(3)]
        u = sub(pts[on[0]], c)
        w = cross(nrm, u)
        def ang(m):
            v = sub(pts[m], c)
            return math.atan2(dot(v, w), dot(v, u))
        ring = sorted(on, key=ang)
        faces.append((nrm, ring))
    return faces

# The text of one model. Edges are the sides shared by two faces.
def model(name, pts, decals=(), radius=None):
    faces = hull(pts)
    edges = {}
    for fi, (nrm, ring) in enumerate(faces):
        for a, b in zip(ring, ring[1:] + ring[:1]):
            key = (min(a, b), max(a, b))
            edges.setdefault(key, []).append(fi)
    # Leave out points that ended up inside the hull.
    used = sorted(set(v for e in edges for v in e))
    allpts = [pts[v] for v in used]
    remap = {v: i for i, v in enumerate(used)}
    elist = []
    for (a, b), fs in edges.items():
        assert len(fs) == 2, (name, a, b, fs)
        elist.append((remap[a], remap[b], fs[0], fs[1]))
    # decals: (p, q) pairs of points on one face
    for p, q in decals:
        fi = None
        for i, (nrm, ring) in enumerate(faces):
            d = dot(nrm, pts[ring[0]])
            if dot(nrm, p) == d and dot(nrm, q) == d:
                fi = i
        assert fi is not None, (name, p, q)
        for x in (p, q):
            if x not in allpts:
                allpts.append(x)
        elist.append((allpts.index(p), allpts.index(q), fi, fi))
    assert len(allpts) <= 32 and len(faces) <= 16 and len(elist) <= 48, (name, len(allpts), len(faces), len(elist))
    r = radius or int(math.ceil(max(math.sqrt(dot(p, p)) for p in allpts)))
    out = ['/ %s: %d vertices, %d faces, %d edges' % (name, len(allpts), len(faces), len(elist)),
           name + ':',
           '\t.byte\t%d, %d, %d, 0' % (len(allpts), len(elist), len(faces)),
           '\t.word\t%d' % r]
    for p in allpts:
        assert all(abs(c) * 4 < 32000 for c in p)
        out.append('\t.word\t%d, %d, %d' % (p[0] * 4, p[1] * 4, p[2] * 4))
    for nrm, ring in faces:
        L = math.sqrt(dot(nrm, nrm))
        nn = [int(round(c * 64 / L)) for c in nrm]
        d = dot(nn, pts[ring[0]])
        # d with the rounded normal: the max over the face's points keeps
        # the face's own vertices on or behind the plane
        d = max(dot(nn, pts[m]) for m in ring)
        out.append('\t.byte\t%d, %d, %d, 0' % tuple(c & 255 for c in nn))
        out.append('\t.word\t%d' % d)
    for e in elist:
        out.append('\t.byte\t%d, %d, %d, %d' % e)
    return '\n'.join(out) + '\n'

# The ships: name, points of the hull, decal lines, and for some a shorter
# list of points for the plain version. Units are the game's, z ahead.
M = []
# 0 Kestrel - the player's own hull type, also flown by traders
M.append(('kestrel', [
    (0, 0, 40), (0, 9, -8),
    (-26, 0, -24), (26, 0, -24), (-12, 7, -24), (12, 7, -24),
    (-12, -6, -24), (12, -6, -24), (-32, -2, -14), (32, -2, -14)],
    [((-8, 2, -24), (-4, 2, -24)), ((4, 2, -24), (8, 2, -24)),
     ((-8, -2, -24), (-4, -2, -24)), ((4, -2, -24), (8, -2, -24))],
    [(0, 0, 40), (0, 9, -8), (-12, 7, -24), (12, 7, -24),
     (-12, -6, -24), (12, -6, -24), (-32, -2, -14), (32, -2, -14)]))
# 1 Mule - slow bulk hauler
M.append(('mule', [
    (-10, -8, 44), (10, -8, 44), (-10, 8, 44), (10, 8, 44),
    (-16, -12, -40), (16, -12, -40), (-16, 12, -40), (16, 12, -40),
    (0, 16, 10)],
    [((-8, -6, -40), (8, -6, -40)), ((-8, 6, -40), (8, 6, -40))]))
# 2 Wasp - small pirate fighter
M.append(('wasp', [
    (0, 0, 24), (-20, 0, -12), (20, 0, -12), (0, 7, -12), (0, -6, -12),
    (-9, 9, -14), (9, 9, -14)], []))
# 3 Lancer - police interceptor
M.append(('lancer', [
    (0, 0, 38), (-22, -4, -20), (22, -4, -20), (0, 11, -20),
    (0, -9, -20), (-8, 0, -24), (8, 0, -24)], []))
# 4 Corsair - heavy pirate
M.append(('corsair', [
    (-38, 0, 0), (38, 0, 0), (0, 0, 34), (-16, 8, -26), (16, 8, -26),
    (-16, -8, -26), (16, -8, -26), (0, 13, -8)],
    [((-6, 0, -26), (6, 0, -26))]))
# 5 Drifter - small shuttle
M.append(('drifter', [
    (-8, -8, 16), (8, -8, 16), (-8, 8, 16), (8, 8, 16),
    (-12, -10, -14), (12, -10, -14), (-12, 10, -14), (12, 10, -14),
    (0, 0, 22)], []))
# 6 Shard - an asteroid
M.append(('shard', [
    (0, 30, 4), (22, 12, 18), (-20, 14, 16), (26, -6, -10), (-24, -4, -14),
    (4, -28, 8), (-6, 6, -30), (10, 2, 32), (-14, -20, 6), (16, -14, -22)], [],
    [(0, 30, 4), (26, -6, -10), (-24, -4, -14), (4, -28, 8), (-6, 6, -30),
     (10, 2, 32)]))
# 7 Canister - cargo pod
M.append(('canister', [
    (-5, -5, 7), (5, -5, 7), (-5, 5, 7), (5, 5, 7),
    (-5, -5, -7), (5, -5, -7), (-5, 5, -7), (5, 5, -7)], []))
# 8 Dart - missile
M.append(('dart', [
    (0, 0, 14), (-2, -2, -10), (2, -2, -10), (-2, 2, -10), (2, 2, -10),
    (-6, 0, -12), (6, 0, -12)], []))
# 9 Hub - the hexagonal drum station; the slot is on the front (+z) face
hexf = [(int(round(240 * math.cos(a * math.pi / 3))), int(round(240 * math.sin(a * math.pi / 3))), 80) for a in range(6)]
hexb = [(x, y, -80) for x, y, z in hexf]
M.append(('hub', hexf + hexb + [(0, 0, 120)] if False else hexf + hexb,
    [((-44, -16, 80), (44, -16, 80)), ((44, -16, 80), (44, 16, 80)),
     ((44, 16, 80), (-44, 16, 80)), ((-44, 16, 80), (-44, -16, 80))]))
# 10 Pod - escape capsule
M.append(('pod', [(0, 0, 6), (-4, -3, -4), (4, -3, -4), (0, 5, -4)], []))
# 11 Viper-sized bounty hunter "Kite"
M.append(('kite', [
    (0, 0, 30), (-26, -2, -6), (26, -2, -6), (0, 8, -18), (0, -6, -18),
    (-12, 0, -22), (12, 0, -22)], []))

# The two tables of addresses come first, in the order of the T_ numbers in
# defs.s, then the models.
src = ['/ ships.s - Farhaul ship models. Generated by tools/mkships.py;',
       '/ do not edit.', '\t.shri', '\t.globl\tmodels, modelsf', 'models:']
for m in M:
    src.append('\t.long\t' + m[0])
src.append('modelsf:')
far = []
for m in M:
    name, pts, dec = m[:3]
    if name == 'hub' or (not dec and len(m) < 4):
        src.append('\t.long\t' + name)
    else:
        src.append('\t.long\t' + name + '_f')
        far.append(model(name + '_f', m[3] if len(m) > 3 else pts, ()))
for m in M:
    src.append(model(*m[:3]))
src += far
open(sys.argv[1], 'w').write('\n'.join(src) + '\n')
