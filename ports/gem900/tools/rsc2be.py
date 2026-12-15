#!/usr/bin/env python3
"""Convert a PC (little-endian) GEM resource file to big-endian, field by
field, for the AES on the Commodore 900 (Z8001, HILO).

usage: rsc2be.py IN.RSC OUT.RSC

Words become big-endian words and longs big-endian longs, using the
section offsets and counts in the RSC header. Strings are bytes and stay
as they are. Image data is a run of 16-bit words (MSB leftmost), so each
word's two bytes swap; checked by eye against the alert icons in GEM.RSC.
"""
import struct, sys

HDR = ('vrsn object tedinfo iconblk bitblk frstr string imdata frimg '
       'trindex nobs ntree nted nib nbb nstring nimages rssize').split()


def main():
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    d = open(sys.argv[1], 'rb').read()
    h = dict(zip(HDR, struct.unpack('<18H', d[:36])))
    if h['rssize'] != len(d):
        raise SystemExit('rsc2be: header size %d, file %d' % (h['rssize'], len(d)))
    out = bytearray(d)
    done = bytearray(len(d))		# bytes converted, to catch overlaps

    def conv(off, fmt):
        n = struct.calcsize('<' + fmt)
        if any(done[off:off + n]):
            raise SystemExit('rsc2be: overlap at %d' % off)
        out[off:off + n] = struct.pack('>' + fmt, *struct.unpack('<' + fmt, d[off:off + n]))
        done[off:off + n] = b'\1' * n

    conv(0, '18H')
    for i in range(h['nobs']):		# next head tail type flags state spec x y w h
        conv(h['object'] + 24 * i, '6HI4H')
    for i in range(h['nted']):		# ptext ptmplt pvalid, then 8 words
        conv(h['tedinfo'] + 28 * i, '3I8H')
    for i in range(h['nib']):		# pmask pdata ptext, then 11 words
        conv(h['iconblk'] + 34 * i, '3I11H')
    for i in range(h['nbb']):		# pdata, then 5 words
        conv(h['bitblk'] + 14 * i, 'I5H')
    if h['nstring']:
        conv(h['frstr'], '%dI' % h['nstring'])
    if h['nimages']:
        conv(h['frimg'], '%dI' % h['nimages'])
    if h['ntree']:
        conv(h['trindex'], '%dI' % h['ntree'])
    # image data: from rsh_imdata up to the next section that follows it
    starts = sorted(set(h[k] for k in ('object', 'tedinfo', 'iconblk', 'bitblk',
                                        'frstr', 'string', 'frimg', 'trindex'))
                    | {len(d)})
    end = min(s for s in starts if s > h['imdata'])
    if (end - h['imdata']) % 2:
        raise SystemExit('rsc2be: odd image data length')
    conv(h['imdata'], '%dH' % ((end - h['imdata']) // 2))
    open(sys.argv[2], 'wb').write(out)
    print('rsc2be: %d objects, %d trees, %d tedinfos, %d iconblks, %d bitblks, '
          '%d bytes of images' % (h['nobs'], h['ntree'], h['nted'], h['nib'],
                                  h['nbb'], end - h['imdata']))


main()
