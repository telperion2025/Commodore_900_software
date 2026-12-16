# Commodore 900 Software

The software catalogue of the Commodore 900 — the machine that starved for
software, being fed forty years late.

This repository is the home of the C900's alternative 1986: every program
the expensive German workstation should have shipped with, either ported
from period free software or built clean-room as house software. It pairs
with the emulator project (telperion2025/Commodore_900, Python reference;
telperion2025/Commodore_900_P, the Free Pascal emulator — the real one).

## Doctrine

- **Ported** entries are licensing-clean period software (BSD lineage,
  historical Umoria C sources, bsdgames family), built with Coherent `cc`
  into `l.out` binaries, injected through the serial-login gate, and gated
  by frame-conformance oracles.
- **Own** entries are clean-room house designs (Stella, Descartes,
  Reynard, Lifts and Robots): mechanics and feel inherited; every line of
  code and every pixel new. Where an upstream Andrew implementation exists
  (Python Stella, C17 Reynard), it serves as reference/oracle under the
  same differential discipline as the emulator pair.
- The Python emulator is the oracle. The FPC port is the real emulator.
- Python golden vectors, keystroke scripts, and byte-exact screen frames
  live under `conformance/` and gate every port.

## Phasing

**PHASE 1 — the core BSD canon.** Populate `ports/bsdgames-pool/` first:
the classic /usr/games catalogue, ports/bsdgames-pool/README.md has the
ordered target list. This phase proves the porting loop across many small,
varied programs (vocabulary ports, small simulations, card/board games)
and fills the machine's games directory the way a real 1985 Unix filled
its own.

Later phases: the games ladder proper (moria900), the business suite
(own/), pet900, tools.

## Layout

```
ports/        historical software, Coherent-ported
  bsdgames-pool/  PHASE 1: the core BSD canon (see its README)
  soko900/      Sokoban — games ladder rung 1 (porting loop proved)
  trek900/      BSD trek — the turn-based-simulation rung
  tet900/       BSD Tetris sibling
  moria900/    Umoria, from the historical/ original-C sources (K&R era,
                suitable for Coherent cc)
own/          house software, clean-room
  stella900/      WordStar-class editor/wordprocessor (WSX spec; Python
                  Stella is the reference oracle)
  reynard900/     FoxPro/xBase-class database (upstream C17)
  descartes900/   Lotus 1-2-3-class spreadsheet (full reimplementation)
  lifts_and_robots/  Lifts and Robots: hi-res platform puzzler (lifts, robots,
                  circuit-tile boards); built in-emulator by the V3 lifts workflow
  zmach900/       zm900: Z-machine interpreter (v1-5, 7, 8) for Inform/ZIL
                  and Infocom-format text adventures, paged from disk
  brick900/       Brick Hammerstrom and the Velvet Nebula: comic sci-fi
                  graphic adventure (hi-res, type-in parser)
  firebreak/      original top-down run-and-gun (hi-res, Z8000 asm hot loops)
  chess900/       C900 Chess: hi-res chess game with its own engine; built and
                  play-tested in-emulator by the V3 chess workflow
  farhaul900/     open-world space trading and combat, 3D wireframe
                  (Z8000 assembly)
pet900/       the PET emulator: whole-program Z8000 asm (~3k lines), PET 64K
              in one Z8001 segment; escalation path is a lazy 6502->Z8000
              recompiler (banana-lisa method on the friendliest CPU)
tools/        Sfmt formatter, PETSCII font table, GSX sketch tool
conformance/  golden vectors, keystroke scripts, screen-frame oracles
```


## Reference repos

This software campaign is built and verified against:

- **telperion2025/Commodore_900_P** — the native (Free Pascal) emulator,
  the real one. Every port here is compiled with Coherent cc inside this
  emulator and gated through its serial-login session.
- **telperion2025/Commodore_900_V3** — reference emulator (V3 line).
- **telperion2025/Commodore_900** — the Python reference/oracle emulator:
  golden vectors and differential traces come from here; slow is expected
  there, identical is the requirement.

Conformance assets land in `conformance/` and run against the reference
repos above.

## The catalogue in one breath

Stella for your letters, Descartes for your books, Reynard for your
records, Umoria at lunch, PET for your old files, and an odd little game
on disk two called Lifts and Robots — the 1986 the C900 never had.

## Licence

Copyright (c) 2026 Andrew Christison. Copyright (c) 2026 Dead Silicon.

The house software, tools and everything else written for this project
are released under the MIT licence (`LICENSE`). Ported programs keep
their original licences: for them, the copyright above covers only the
C900 changes, and Umoria (GPL-3.0-or-later) and GEM (GPL-2.0) changes
stay under the GPL. See `THIRD_PARTY_NOTICES.md` for each component and
its credits.
