#!/bin/sh
# Host preview build of Cold Relay (gcc, gnu89). The frame buffer is
# the file fb.bin in the current directory; host/fb2png.py views it.
set -e
D=$(cd "$(dirname "$0")/.." && pwd)
gcc -std=gnu89 -DHOST -O2 -Wall -Wno-implicit-int -Wno-return-type \
    -Wno-implicit-function-declaration -Wno-char-subscripts \
    -I"$D" -o "${1:-crhost}" \
    "$D/crmain.c" "$D/crrend.c" "$D/crplat.c" "$D/crmap.c" "$D/crtab.c" "$D/crworld.c" "$D/crthing.c" "$D/crspr.c"
