#!/usr/bin/env python3
"""mkboot.py BOOT_OUT BLANK_FD OUT_IMG - make the Undertow boot floppy.

BOOT_OUT is the l.out that `sh mkb` links (boot.s first, no Coherent
calls). The C900 boot ROM reads the boot floppy's root directory at
block 25, finds "coherent" and loads it as the kernel: the 0x30-byte
l.out header is dropped, text goes to physical 0x80000 and the data to
0x8E000, and it jumps to the first text byte (Commodore_900_synthrom,
docs/03). So the floppy is a Coherent filesystem (from Coherent's own
mkfs image, BLANK_FD) whose inode table is cut to blocks 2-24 so that
the root directory, written first, lands on block 25, and whose
/coherent is this game: header, text, data (the bss is cleared by
boot.s, which gets the data size patched over its 0x5A5A marker).
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__))))
from cofs_pack import Fs, build_freelist, finish_super, u16, p16, B

HDR = 0x30

TEXT0 = 0x600       # the ROM zeroes 0x80006-0x805FF after the load

def kernel_image(lout):
    """The load image: a 6-byte jp 0x30:0600 (the only bytes the ROM
    keeps below 0x80600), the text at 0x600, the data at the next
    256-byte boundary. All of it goes below B so the ROM puts it at
    0x80000 + offset; the 2 bytes past B (hdr@0x16) are padding."""
    hdr = bytearray(lout[:HDR])
    sz = [int.from_bytes(lout[10 + 4*k:12 + 4*k], 'little') for k in range(6)]
    text, data = sz[0], sz[4]
    assert sz[1] == sz[2] == sz[3] == 0, 'expected only text and private data'
    t = bytearray(lout[HDR:HDR + text])
    d = lout[HDR + text:HDR + text + data]
    dbase = (TEXT0 + text + 0xFF) & ~0xFF
    for mark, val in ((b'\x5a\x5a', (data + 1) & ~1),
                      (b'\x5b\x5b', (0x80000 + dbase) >> 8)):
        i = t.find(mark)
        assert 0 <= i < 0x80, 'marker %r not found in boot.s' % mark
        t[i:i+2] = val.to_bytes(2, 'big')
    load = bytearray(dbase + data + 2)
    load[0:6] = bytes([0x5E, 0x08, 0xB0, 0x00, TEXT0 >> 8, TEXT0 & 0xFF])
    load[TEXT0:TEXT0 + text] = t
    load[dbase:dbase + data] = d
    assert 0x80000 + len(load) < 0x8E000, 'image overlaps the B split'
    p16(hdr, 0x0A, len(load) - 2)
    p16(hdr, 0x16, 2)
    p16(hdr, 0x1A, 0)
    hdr[0x1E:0x22] = bytes(4)   # bss: boot.s clears it; the ROM must not
    return bytes(hdr + load), text, data

def main():
    lout = open(sys.argv[1], 'rb').read()
    img, text, data = kernel_image(lout)
    raw = bytearray(open(sys.argv[2], 'rb').read())
    p16(raw, B, 25)                     # s_isize: inodes in blocks 2..24
    fs = Fs(bytes(raw))
    assert fs.isize == 25
    for i in range(3, fs.ninodes + 1):
        assert fs.mode(i) == 0 or i < 8, 'blank image has inodes in use'
    fs.setup_alloc()
    ino = fs.ialloc()
    fs.append_root_entry('coherent', ino)     # root dir -> lowest block
    assert fs.addrs(2)[0] == 25, fs.addrs(2)
    fs.write_inode(ino, 0x81A4, 1, img)
    build_freelist(fs)
    finish_super(fs)
    open(sys.argv[3], 'wb').write(bytes(fs.d))
    print('%s: /coherent inode %d, %d bytes (text %d, data %d), root dir at block %d'
          % (sys.argv[3], ino, len(img), text, data, fs.addrs(2)[0]))

if __name__ == '__main__':
    main()
