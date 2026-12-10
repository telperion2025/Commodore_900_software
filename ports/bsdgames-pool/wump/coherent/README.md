# wump — Coherent 0.7.3 port (C900 software campaign, PHASE 1 tier 1)

First port of the bsdgames canon to Coherent on the C900 emulator.

## What changed vs the BSD source (all mechanical, all documented in wump.c)

| BSD original | Coherent port | why |
|---|---|---|
| err.h, sys/types.h, sys/file.h, sys/wait.h, unistd.h | stdio.h only (Coherent 0.7.3 has no stdlib.h/string.h either; atoi/exit declared old-style) | those headers do not exist on Coherent |
| ANSI prototypes | old-style K&R declarations | Coherent cc is K&R (K&R 1978 + void/enum) |
| BSD option helper | hand parser | no such helper in Coherent libc |
| setgid(getgid()) | dropped | no setgid games on Coherent |
| BSD entropy seeding + random() | house LCG (wump_seed/wump_rand) | random not verified in Coherent libc |
| qsort() + comparison helper | inline exchange sort | qsort not verified; the BSD helper compared POINTERS (a real bug) |
| string splitter | house splitter tok() | equivalent libc call not verified in Coherent libc |
| instructions() via fork/dup2/execl pager | open/read/write dump | stock Coherent has no pager to exec |
| _PATH_WUMPINFO /usr/local/share/games | /usr/games | Coherent path convention |

## Build

- Coherent (in-emulator, the real goal): `make -f Makefile.coherent`
  (cc has no -o; the linker leaves l.out, renamed to wump).
- Host gate (CI): gcc -std=gnu89 compile check via
  .github/workflows/ports-build.yml — approximates K&R acceptance;
  it is a dialect gate, NOT a Coherent build.

## Run + conformance (pending)

Runtime target: the **Commodore_900_P** emulator (the no-compromises
model) via the serial-login gate; conformance assets to conformance/wump/.
In-emulator Coherent cc build (self-hosting) is the next milestone, after
which the host gate becomes a regression check.
