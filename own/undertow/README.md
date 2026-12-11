# Undertow

A first-person maze shooter for the Commodore 900 under Coherent 0.7.3,
in the grid-raycaster genre. Original setting, maps and art: the sea has
taken the abbey of Calderholm, and you climb six floors past its
clockwork keepers to ring the bell that calls the boats in.

## Build (inside Coherent)

    cc -O -i game.c render.c actor.c hud.c level.c data.c plat.c fill.s dda.s blit.s

or just `sh mk`.

`-i` (separate code and data) is required: the frame buffer alone is
30 KB, and the small model puts code, data and stack in one 64 KB
segment. Run as root (it writes the screen through `/dev/mem`).

## Play

    w s  walk         a d  turn          , .  sidestep
    space  shoot      e  open doors, use the stairs
    1  crossbow       2  lantern (uses oil)     q  quit
    z  low/full detail (low, a ray per 8 pixels, is the default)

## How it draws

- `render.c` casts one ray per 4-pixel nibble (96 rays, a 384x240
  view) and turns each ray into a list of vertical runs: ceiling bands,
  eight wall cells, floor bands, each one dithered shade (4x4 Bayer).
- `dda.s` (hand-written Z8000) does the ray march itself: the DDA
  through the 32x32 map, doors at the half-cell plane, wall height,
  light and the run list for each ray.
- `fill.s` (hand-written Z8000) merges the two run lists that share a
  byte column and writes one byte per row. `render.c` keeps the same
  routine in C under `-DNOASM` for host builds.
- `blit.s` copies the view to the mapped bitmap, one LDIR a row.
- `art/gen.py` writes `data.c` (textures, sprites, weapon, texts);
  `art/levels.py` checks the six maps (exit reachable, keys before
  locks) and writes `levels.inc`.

## Cost per frame

The view is 192x120 (`python3 art/setview.py 32 160` gives 256x160,
`48 240` the original 384x240; it rewrites `ray.h`, `dda.s`, `fill.s`
and `blit.s` together). The frame is drawn in memory and copied to the
screen with one LDIR a row: Coherent maps the hi-res bitmap into every
process as segments 0x3A/0x3B, so no `/dev/mem` write is needed.

Estimated real Z8001 cycles, from the cycle estimate in
`tools/mzrun.pas` (Commodore_900_V3, `cyc` command; manual timing
tables, no wait states). The game itself:

| view, detail      | cycles a frame |
|-------------------|---------------:|
| 192x120, low      | 180K           |
| 192x120, full     | 294K           |
| 256x160, low      | 274K           |

On top of that, Coherent's 100 Hz clock tick costs about 17-27K
cycles a tick in the emulator, so at 6 MHz low detail gives about
18 fps (about 33 fps without the kernel), and about 40 fps at 10 MHz.

Coherent cc conventions this code relies on: int is 16 bits, pointers
are 32-bit segmented, only `register` locals live in registers
(r8-r12), and r6-r13 are callee-saved.
