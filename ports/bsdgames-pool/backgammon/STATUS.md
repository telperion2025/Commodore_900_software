# backgammon — status

Tier 3 board-game port: two binaries (backgammon + teachgammon tutorial) sharing common_source/ — 23 C files total. The fancy terminal board renderer (fancy.c, termcap-driven) is the porting challenge here.

- macOS: `make` builds both; `./backgammon` (or `./teachgammon` for the tutorial)
- Coherent C900: pending — fancy.c's termcap usage is the C900 question this port answers

NOTE: upstream builds teachgammon with -DTEACH_MODE; if the tutorial build fails, compare upstream's teachgammon/Makefile.
