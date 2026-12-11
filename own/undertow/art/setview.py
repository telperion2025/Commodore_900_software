#!/usr/bin/env python3
"""setview.py VWB VH - set the view size (bytes across, rows) in ray.h,
dda.s and fill.s together. Run from the source directory.
Example: python3 art/setview.py 48 240   (384x240, the default)"""
import re, sys
vwb, vh = int(sys.argv[1]), int(sys.argv[2])
assert vwb % 2 == 0 and vwb <= 64 and vh % 4 == 0 and vh <= 240
nray = vwb * 2
assert nray * 20 < 32768
vals = {'NRAY': nray, 'VH': vh, 'VMID': vh // 2, 'HMAX': 4 * vh,
        'HSCALE': 74240 * vwb // 48, 'VWB': vwb, 'SCR_X': (128 - vwb) // 2,
        'FBBACK': vh * 128 - 1, 'VWBW': vwb // 2, 'FBW': max(vh, 200) * 64,
        'CARDOFF': (128 - vwb) // 2 + (max(vh, 200) - vh) // 2 * 128}
for f in ('dda.s', 'fill.s', 'blit.s'):
    s = open(f).read()
    for k, v in vals.items():
        s = re.sub(r'(?m)^%s\t= \d+$' % k, '%s\t= %d' % (k, v), s)
    open(f, 'w').write(s)
s = open('ray.h').read()
s = re.sub(r'(?m)^#define VWB\t\d+', '#define VWB\t%d' % vwb, s)
s = re.sub(r'(?m)^#define VH\t\d+', '#define VH\t%d' % vh, s)
s = re.sub(r'(?m)^#define CARDH\t\d+', '#define CARDH\t%d' % max(vh, 200), s)
open('ray.h', 'w').write(s)
print('view %dx%d, %d rays' % (vwb * 8, vh, nray))
