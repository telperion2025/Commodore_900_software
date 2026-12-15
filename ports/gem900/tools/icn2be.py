#!/usr/bin/env python3
"""Convert a GEM Desktop icon file (DESKHI.ICN / DESKLO.ICN) from the PC's
little-endian layout to the C900's big-endian one (gem900 Desktop port).

usage: icn2be.py IN.ICN OUT.ICN

Layout (FreeGEM Desktop app_rdicon): two words (names-table address,
file base address), NUM_IBLKS ICONBLKs (3 longs then 11 words each), the
icon bitmaps (words), then NUM_NAMICS word offsets to the icon names
and the name strings themselves. Every word and long is swapped; the
names are bytes and stay as they are.
"""
import struct
import sys

NUM_IBLKS = 72
NUM_NAMICS = (NUM_IBLKS - 8) // 2
IBLK = 3 * 4 + 11 * 2


def main():
    src = open(sys.argv[1], 'rb').read()
    out = bytearray(src)
    names, base = struct.unpack_from('<HH', src, 0)
    struct.pack_into('>HH', out, 0, names, base)
    off = 4
    for i in range(NUM_IBLKS):
        v = struct.unpack_from('<3l11H', src, off)
        struct.pack_into('>3l11H', out, off, *v)
        off += IBLK
    ntab = names - base           # file offset of the names table
    if ntab < off or ntab + 2 * NUM_NAMICS > len(src):
        sys.exit('icn2be: unexpected layout (names at %d)' % ntab)
    ptrs = struct.unpack_from('<%dH' % NUM_NAMICS, src, ntab)
    struct.pack_into('>%dH' % NUM_NAMICS, out, ntab, *ptrs)
    strs = min(ptrs) - base       # the name strings follow the bitmaps
    if strs < off or (strs - off) % 2:
        sys.exit('icn2be: unexpected layout (strings at %d)' % strs)
    for p in range(off, strs, 2):
        w, = struct.unpack_from('<H', src, p)
        struct.pack_into('>H', out, p, w)
    open(sys.argv[2], 'wb').write(out)
    print('icn2be: %d icon blocks, %d bytes of bitmaps, %d names'
          % (NUM_IBLKS, strs - off, NUM_NAMICS))


if __name__ == '__main__':
    main()
