# Undertow

A first-person maze shooter for the Commodore 900, in the
grid-raycaster genre. It runs under Coherent 0.7.3, or from its own
boot floppy with nothing underneath (30 fps at 6 MHz). Original setting, maps and art: the sea has
taken the abbey of Calderholm, and you climb six floors past its
clockwork keepers to ring the bell that calls the boats in.

## Build (inside Coherent)

    cc -O -i game.c render.c actor.c hud.c level.c data.c plat.c fill.s dda.s blit.s

or just `sh mk`.

`sh mkhd` builds the same game with the 384x240 view in /tmp/uhd/l.out
(`hdray.h`, `hddda.s`, `hdfill.s` and `hdblit.s` are `art/setview.py 48
240` output). Install it as `undertowhd` in /bin, /usr/bin or /usr/games (or next
to `undertow` when that is started by a path). Started with no arguments,
`undertow` times a fixed loop against the clock and, on a turbo machine
(`c900p --turbo 4` or more), hands over to `undertowhd`; `undertow h`
asks for it outright.

`-i` (separate code and data) is required: the frame buffer alone is
30 KB, and the small model puts code, data and stack in one 64 KB
segment. It draws straight into the hi-res bitmap that Coherent maps
into every process (segments 0x3A/0x3B), so it needs no `/dev/mem`.

## Boot floppy (no Coherent)

The same game, built to own the machine: the C900 boot ROM loads it
from a floppy as if it were the Coherent kernel.

    sh mkb                       # inside Coherent: links boot.out
    python3 art/mkboot.py boot.out BLANK_FD undertow-boot.img

`BLANK_FD` is an empty Coherent floppy filesystem (Coherent's own
mkfs, e.g. Commodore_900_V3 `tools/mkcoherent.pas`). `mkboot.py` puts
the game in it as `/coherent`, with the root directory on block 25
where the ROM looks. Boot it with no hard disk needed:

    c900p --interactive --config hires --fd undertow-boot.img

What the ROM does, and what the boot build does about it:

- it reads `/coherent` by inode (blocks, indirect block) and copies
  it to physical 0x80000, dropping the 0x30-byte l.out header; bytes
  past the header's B (u16 at 0x0A) go to 0x8E000 instead. `mkboot.py`
  sets B to the whole image less two bytes, so everything lands
  contiguously.
- after the copy it zeroes 0x80006-0x805FF, and it clears a region
  sized by the header's bss field (which wraps into the load), so the
  image starts with a 6-byte `jp 0x30:0600`, the text sits at 0x80600,
  and the bss field is zeroed.
- it jumps to 0x30:0000 in system mode, interrupts off. `boot.s`
  points segment 3 (code) at the text, 4 (data) at the data, 0 (the
  stack: cc addresses locals as segment-0 short addresses) at
  0xA0000, 0x3A/0x3B at the bitmap, clears the bss and calls main.
- `plat.c` under `-DBOOT` reads the keyboard from CIO1 port A and
  counts CIO1 counter 3 (20 ms) by polling, so there are no
  interrupts at all.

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
`tools/mzrun.pas` (Commodore_900_V3, `cyc` and `cycb` commands; manual
timing tables, no wait states). The rendering bench, under Coherent:

| view, detail      | cycles a frame |
|-------------------|---------------:|
| 192x120, low      | 169K           |
| 192x120, full     | 282K           |

In play (boot floppy, low detail, turning on floor 1; weapon, sprites
and game logic included) a frame costs about 200K: fill 78K, ray
march and run lists 76K, copy to screen 16K, sprites 10K, weapon 9K.
That is 30 fps at 6 MHz and 50 at 10 MHz. Under Coherent the 100 Hz
clock tick adds about 17-27K cycles a tick, which brings 6 MHz down to
about 19 fps.

The speedups that got there: run lists with adjacent same-shade runs
merged and empty clamped cells dropped (`dda.s`); the weapon as a list
of the bytes it touches (`wpnops`, `wpnset` in `blit.s`); sprite
projection with 16-bit `mult`/`div` instead of cc's `multl`/`divl`,
and row ends and shades worked out once per visible sprite; zbuf
written twice by `dda.s` in low detail instead of spread in C.

Coherent cc conventions this code relies on: int is 16 bits, pointers
are 32-bit segmented, only `register` locals live in registers
(r8-r12), and r6-r13 are callee-saved.
