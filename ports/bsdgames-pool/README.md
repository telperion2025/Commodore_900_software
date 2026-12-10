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

## Status — macOS builds (vendored here, plain `make`, clang + curses)

| Game | Tier | macOS | Coherent C900 |
|------|------|-------|---------------|
| hangman | 1 | `make && ./hangman` (needs /usr/share/dict/words) | pending |
| fish | 1 | `make` + `sudo make install` | pending |
| wump | 1 | `make` + `sudo make install` | **K&R port in coherent/ — host CI gate (gnu89); in-emulator cc build pending** |
| gomoku | 1 | `make && ./gomoku` | pending |
| quiz | 1 | `make` + `sudo make install` (34 category DBs) | pending |
| robots | 2 | `make && ./robots` | pending |
| snake (+snscore) | 2 | `make` + `sudo make install` (score file) | pending |
| worm | 2 | `make && ./worm` | pending |
| atc | 2 | `make` + `sudo make install` (needs yacc + lex) | pending |
| trek | 2 | `make && ./trek` | pending — TREK900 rung |
| mille | 3 | `make && ./mille` | pending |
| cribbage | 3 | `make` + `sudo make install` | pending |
| backgammon (+teachgammon) | 3 | `make` (builds both) | pending |
| canfield (+cfscores) | 3 | `make` + `sudo make install` | pending |
| monop | 3 | `make && ./monop` (from NetBSD src) | pending |
| adventure | 4 | `make && ./adventure` (two-stage build) | pending |
| sail | 4 | `make` + `sudo make install` | pending |
| battlestar | 4 | `make && ./battlestar` | pending |
| phantasia | 4 | `make` + `sudo make install` (two-stage build) | pending |

Full canon vendored: tiers 1-4 complete (19 games).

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
