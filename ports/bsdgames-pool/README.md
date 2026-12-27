# bsdgames-pool — PHASE 1: the core BSD canon

The classic /usr/games catalogue, ported to Coherent on the C900. This is
Phase 1 of the software campaign: many small, varied programs, each a bite,
proving the porting loop repeatedly and filling the machine's games
directory the way a real 1985 Unix filled its own.

## Sources

Vendored from **ctdk/bsdgames-osx** (https://github.com/ctdk/bsdgames-osx),
the classic bsdgames adapted for macOS, imported from DragonFly BSD with
FreeBSD/NetBSD patches. BSD-licensed (University of California Regents);
license headers retained in every file.

## Status — macOS builds and the Coherent C900 ports

| Game | Tier | macOS | Coherent C900 |
|------|------|-------|---------------|
| hangman | 1 | `make && ./hangman` (needs /usr/share/dict/words) | builds, installs and passes its play test in Coherent (CI) |
| fish | 1 | `make` + `sudo make install` | builds, installs and passes its play test in Coherent (CI) |
| wump | 1 | `make` + `sudo make install` | left out of the Coherent set on purpose (its K&R port has its own host gate) |
| gomoku | 1 | `make && ./gomoku` | builds, installs and passes its play test in Coherent (CI); board and frames on the heap |
| quiz | 1 | `make` + `sudo make install` (34 category DBs) | builds, installs and passes its play test in Coherent (CI) |
| robots | 2 | `make && ./robots` | builds, installs and passes its play test in Coherent (CI) |
| snake (+snscore) | 2 | `make` + `sudo make install` (score file) | builds, installs and passes its play test in Coherent (CI) |
| worm | 2 | `make && ./worm` | builds, installs and passes its play test in Coherent (CI) |
| atc | 2 | `make` + `sudo make install` (needs yacc + lex) | builds, installs and passes its play test in Coherent (CI); grammar through Coherent yacc |
| trek | 2 | `make && ./trek` | builds, installs and passes its play test in Coherent (CI) |
| mille | 3 | `make && ./mille` | builds, installs and passes its play test in Coherent (CI) |
| cribbage | 3 | `make` + `sudo make install` | builds, installs and passes its play test in Coherent (CI) |
| backgammon (+teachgammon) | 3 | `make` (builds both) | builds, installs and passes its play test in Coherent (CI) |
| canfield (+cfscores) | 3 | `make` + `sudo make install` | builds, installs and passes its play test in Coherent (CI) |
| monop | 3 | `make && ./monop` (from NetBSD src) | builds, installs and passes its play test in Coherent (CI) |
| adventure | 4 | `make && ./adventure` (two-stage build) | builds, installs and passes its play test in Coherent (CI); database in advent.dat, loaded to the heap |
| sail | 4 | `make` + `sudo make install` | builds, installs and passes its play test in Coherent (CI); two programs, sail and saildriver |
| battlestar | 4 | `make && ./battlestar` | builds, installs and passes its play test in Coherent (CI); room text and tables in data files |
| phantasia | 4 | `make` + `sudo make install` (two-stage build) | builds in Coherent, but its 98K of code is over the 64K a program may have: waits for a multi-segment loader |

Full canon vendored: tiers 1-4 complete (19 games).

## Building on the C900 under Coherent 0.7.3

Every game has a `coherent/` directory with K&R sources for Coherent's
`cc`, a Makefile for Coherent's `make`, and a `smoke.sh` play test. The
shared support library, libc900 (BSD string and stdio helpers, random,
getopt, a VT100 curses), lives in `coherent-kit/lib/`.

1. Lay the tree out on the host:
   `coherent-kit/tools/stage.sh OUT fish quiz ...` copies `kit/`, one
   directory per game and the `mkall` driver into `OUT`. Every name fits
   Coherent's 14-character limit.
2. Get it onto the C900, for example on Coherent floppies
   (`tools/cofs_pack.py` in the Commodore_900_V3 repo packs a directory
   into a floppy image; the bsdgames CI keeps its source floppies as job
   outputs), then `cpdir` each directory into `/usr/src/bsdgames`.
3. Build libc900 once, as root:
   `cd /usr/src/bsdgames/kit; make install` (installs `/usr/lib/libc900.a`,
   `c900.h` and `curses.h` in `/usr/include`, and `/bin/tmo`).
4. Build and install a game: `cd ../GAME; make; make install`. Games go
   in `/usr/games`, their data and score files in `/usr/games/lib`.
   Or run `sh mkall GAME...` from `/usr/src/bsdgames` to build several and
   play-test each one, with a line per game in `results.log`.

Disk space: the root filesystem the Coherent install makes is 10149
blocks (about 5 MB) and has about 3 MB free, while all 18 source trees
take 2.7 MB. Build a few games at a time and delete each tree once it is
installed (`sh mkall -c GAME...` does that, keeping only the logs).

Memory: a Coherent program on the Z8001 gets one 64K segment for its
code. Without a flag its initialised data shares that segment too, and a
program whose code plus data passes 64K exits at once (status 211) or
starts and prints nothing. Every game links with `cc -i`, which gives
the data a 64K segment of its own (`-n` does the same). Code over 64K
still does not run (CI probe rounds 7 to 9). Single arrays over 32K do not
link, so big tables come from `malloc`, which hands out blocks in other
segments. libc900's compat routines are one small object per group of
functions, so a game links only what it calls.

Notes:
- `cc` has no `-o`: the Makefiles do `mv l.out GAME`.
- sail is two programs: `sail` (the player, and `sail -s` for the log)
  starts `/usr/games/saildriver` for each game.
- Games that compute in floating point (trek, snake, battlestar, sail,
  phantasia) link with `cc -f ... -lm`.
- adventure and phantasia build their data files inside Coherent in a
  first stage (`setup`), so the binary records match the C900's layout.
- atc's grammar goes through Coherent's `yacc`; its scanner is hand
  written (there is no usable lex library).
- wump is left out on purpose.

## macOS quick start

```sh
cd ports/bsdgames-pool/<game> && make && sudo make install   # if the game has data/score files
```

Notes:
- All games with a curses UI link with `-lcurses` (stock macOS ncurses).
- fish/wump install data to /usr/local/share/games/; quiz to
  /usr/local/share/games/quiz.db/; atc to /usr/local/share/games/atc/;
  snake score file to /usr/local/var/games/ (world-writable, 1970s style).
- atc needs `yacc` and `lex` (both ship with the macOS developer tools).

## Campaign doctrine for each port

Each Coherent port: source here under its own directory, STATUS.md with
trace and gates, conformance assets to `conformance/`. Build ritual:
Coherent cc -> l.out -> serial-login gate -> byte-exact frame conformance.
The curses question (does Coherent ship curses/termlib?) is answered by the
first Coherent port; if absent, the tcurses shim (raw mode + full redraw)
becomes pool infrastructure.

## Licence

The games are from the BSD /usr/games collection and keep their original
BSD licence headers, mostly Copyright (c) The Regents of the University
of California, with others credited in each file. Those headers must stay
in place. Phantasia carries no licence header; it is the work of Edward
A. Estes and Chris Robertson and is distributed with the BSD games as
freely redistributable.

The Coherent changes to them, and the `coherent-kit/` libraries and tools,
are Copyright (c) 2026 Andrew Christison and Copyright (c) 2026 Dead
Silicon, under the MIT licence in the repository's `LICENSE`. The headers
in `coherent-kit/sysroot/include/` are Coherent 0.7.3's own system
headers, Copyright (c) Mark Williams Company, which released Coherent as
open source under the BSD-3-Clause licence in 2015. Whether that
release covers the Commodore 900 port of 0.7.3 is not yet confirmed, but
this is presumed to be the case.
