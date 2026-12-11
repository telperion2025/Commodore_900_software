#!/bin/sh
# host.sh OUT: gcc build of Lantern Line for testing the game logic
cd "$(dirname "$0")"
python3 mkgfx.py . >/dev/null && python3 levels.py . --check >/dev/null || exit 1
gcc -w -O1 -DGKHOST -I. -o "${1:-/tmp/lantern}" \
    lantern.c levels.c gfx.c gk.c gkhost.c hostbot.c
