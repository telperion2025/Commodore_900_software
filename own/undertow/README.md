# Undertow

A first-person maze shooter for the Commodore 900 under Coherent 0.7.3,
in the grid-raycaster genre. Original setting, maps and art: the sea has
taken the abbey of Calderholm, and you climb six floors past its
clockwork keepers to ring the bell that calls the boats in.

## Build (inside Coherent)

    cc -O -i game.c render.c actor.c hud.c level.c data.c plat.c fill.s dda.s

or just `sh mk`.

`-i` (separate code and data) is required: the frame buffer alone is
30 KB, and the small model puts code, data and stack in one 64 KB
segment. Run as root (it writes the screen through `/dev/mem`).

## Play

    w s  walk         a d  turn          , .  sidestep
    space  shoot      e  open doors, use the stairs
    1  crossbow       2  lantern (uses oil)     q  quit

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
- The frame holds whole 128-byte screen rows, so `plat.c` sends it with
  one `lseek` and one `write` to `/dev/mem` (physical 0x3E0000).
- `art/gen.py` writes `data.c` (textures, sprites, weapon, texts);
  `art/levels.py` checks the six maps (exit reachable, keys before
  locks) and writes `levels.inc`.

## Cost per frame (emulated Z8000 instructions)

About 122K (render 106K, blit 16K), so roughly 13 frames per
second at the emulated clock (~1.6M instructions per second). Game
logic runs on a fixed 1/10 s clock (`ftime`), so speed doesn't change
with frame rate, measured with the local emulator
harness (`tools/mzrun.pas` in Commodore_900_V3).

Coherent cc conventions this code relies on: int is 16 bits, pointers
are 32-bit segmented, only `register` locals live in registers
(r8-r12), and r6-r13 are callee-saved.
