# Farhaul

An open-world space trading and combat game for the Commodore 900:
Z8001 at 6 MHz, Coherent 0.7.3, the 1024x800 mono screen. You fly
wireframe ships with hidden lines removed, trade between 64 systems on
each of four charts, fight pirates, and spend your profits on equipment.

It belongs to the genre of the open-world space games of the 1980s and
their modern descendants, but everything in it is new: the code, the
ship designs, the galaxy, the names and the rules. Nothing is taken from
Elite or Oolite.

About 6,500 lines of Z8000 assembly. The C layer (`fh.c`) only reads the
keyboard, the clock and the save file.

## Building

On the Commodore 900, in a directory holding `src/`:

    cd src
    sh mk

`mk` assembles each `.s` file with `defs.s` in front of it and links the
result with `fh.c`. It writes `farhaul` and the assembler messages to
`mk.log`.

To build `farhauls`, the small-window version, use `sh mks` instead.

## The small-window version

`farhauls` is the same game with a 640x256 space view in a fixed frame:
a dithered bezel, cockpit struts, a scale above the view and horizon
marks at its sides. Everything in space is drawn at half the scale of
the full-size game. The vertical field of view is the same and the
horizontal one is a little wider. To keep normal flight at 30 fps:

- ships beyond 600 units are redrawn every other frame (2,500 in the
  full game)
- beyond 800 units the Kestrel, Mule, Corsair and Shard use plainer
  models (`modelsf` in `ships.s`); the station keeps its slot
- there are 8 dust specks instead of 14, and the scanner is redrawn
  every other frame
- a ship that is firing is redrawn every frame, so its beam always shows

The docked pages, chart and dashboard are as in the full game, and both
versions use the same `farhaul.sav`.

The only difference between the two builds is `view.s` against
`views.s`, which set these values and the view's box, centre and scale.

| Benchmark scene | `farhaul` | `farhauls` |
|---|---|---|
| 0: station, five ships and a planet, all close | 460,000 cycles, 13.0 fps | 271,000 cycles, 22.2 fps |
| 1: a typical arrival | 286,000 cycles, 21.0 fps | 188,000 cycles, 30 fps (31.8 uncapped) |
| 2: close to the station | 292,000 cycles, 20.6 fps | 213,000 cycles, 28.1 fps |

Cycles are per frame, averaged over frames 3 to 62 of each benchmark
(the cycle counter after `-b 62` less the counter after `-b 2`, user and
kernel time together), and fps is at 6 MHz. The game is capped at 30 fps. The benchmarks roll and pitch all
the time, so every ship moves on screen every frame.

## Playing

    farhaul

or `farhauls` for the small-window version. The game starts at a title screen, then docked at a station. If
`farhaul.sav` exists in the current directory, it loads that commander.

### Docked

| Key | |
|---|---|
| 1 | Status: the system, credits, fuel, cargo, rank and equipment |
| 2 | Market: S and X choose a good, B buys, N sells |
| 3 | Chart: `,` `.` S X select a system; H jumps there once in flight |
| 4 | Equipment: S and X choose, B buys |
| F | Refuel (status page) |
| S | Save the commander to `farhaul.sav` (status page) |
| L | Launch |
| Q | Quit |

### In flight

| Key | |
|---|---|
| `<` `>` | Roll |
| S X | Pitch |
| Space, `/` | Faster, slower |
| A | Fire the laser |
| M | Fire a missile at the ship nearest the crosshair |
| E | ECM: destroys missiles aimed at you (needs an ECM system) |
| H | Jump to the system chosen on the chart |
| G | Galactic jump to the next chart (needs a galactic drive, used up) |
| Q | Quit |

To dock, fly into the station's slot nose first while it is lined up.

### Equipment

| Item | Price | Tech | Effect |
|---|---|---|---|
| Missile | 30 | 1 | Up to 4 in the rack |
| Large cargo bay | 400 | 2 | Hold goes from 20 t to 35 t |
| ECM system | 600 | 4 | The E key |
| Beam laser | 1000 | 5 | 100 damage a shot instead of 60 |
| Energy unit | 1500 | 6 | Energy and shields recharge twice as fast |
| Galactic drive | 5000 | 7 | One jump to the next chart |

## Test options

| Option | |
|---|---|
| `-b N [scene]` | Benchmark: run N frames of scene 0, 1 or 2 with fixed controls |
| `-d` | Start in flight lined up with a station (docking) |
| `-c` | Start in flight with a pirate ahead (combat) |
| `-t` | Start in flight with a still trader ahead (target practice) |
| `-r` | Start docked with 50,000 credits and everything fitted |

## Speed

The game is paced to 30 frames a second. Measured with the emulator's
cycle counter at 6 MHz, a light scene runs at the full 30. The heaviest
benchmark scene (a station, five ships and a planet, all close) takes
about 459,000 cycles a frame, about 13 frames a second. A typical
arrival or a scene close to the station takes about 285,000 cycles, about
21 frames a second.

## Source

| File | |
|---|---|
| `src/defs.s` | Shared constants and the object record layout |
| `src/view.s`, `src/views.s` | The space view's box, centre and scale: full-size and small |
| `src/gfx.s` | Lines, text and fills, straight to video memory |
| `src/eng.s` | The 3D engine: objects, rotation, projection, hidden lines, drawing and erasing |
| `src/ships.s` | Ship models (made by `tools/mkships.py`) |
| `src/font.s` | The 8x16 font (made by `tools/mkfont.py`) |
| `src/main.s` | Game loop, controls, dashboard, title screen |
| `src/trade.s` | Galaxy, market, equipment, docked pages, save file |
| `src/ai.s` | Combat, ship behaviour, missiles, scanner |
| `src/fh.c` | Keyboard, clock and save file |

## Licence

The font is Spleen by Frederic Cambus, under the BSD 2-clause licence
(`third_party/SPLEEN-LICENSE`). Everything else is house software,
Copyright (c) 2026 Andrew Christison and Dead Silicon, under the MIT
licence (`LICENSE`).
