#!/usr/bin/env python3
"""fb2png.py FB OUT.png [Y0 Y1] - 1024-wide 1bpp frame buffer to PNG."""
import struct
import sys
import zlib

data = open(sys.argv[1], 'rb').read()
y0 = int(sys.argv[3]) if len(sys.argv) > 3 else 0
y1 = int(sys.argv[4]) if len(sys.argv) > 4 else 800
data = data.ljust(800 * 128, b'\0')
raw = b''.join(b'\0' + data[y * 128:(y + 1) * 128] for y in range(y0, y1))


def chunk(t, d):
    c = struct.pack('>I', len(d)) + t + d
    return c + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)


png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', 1024, y1 - y0, 1, 0, 0, 0, 0))
png += chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b'')
open(sys.argv[2], 'wb').write(png)
