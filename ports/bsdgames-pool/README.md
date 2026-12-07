# bsdgames-pool — PHASE 1: the core BSD canon

The classic /usr/games catalogue, ported to Coherent on the C900. This is
Phase 1 of the software campaign: many small, varied programs, each a bite,
proving the porting loop repeatedly and filling the machine's games
directory the way a real 1985 Unix filled its own.

## Ordered target list

Tier 1 — vocabulary ports (SOKO-scale, ~a week each):
1. hangman
2. fish
3. wump
4. gomoku
5. quiz (bonus: trivia corpus is a test asset)

Tier 2 — small simulations (TREK-scale):
6. robots
7. snake
8. worm
9. atc (air traffic control)
10. trek900 (tracked here, promoted to ports/trek900/ when it lands)

Tier 3 — card/board games (real deck/hand-logic ports):
11. mille (Mille Bornes)
12. cribbage
13. backgammon
14. monop
15. canfield / solitaire

Tier 4 — the big canon:
16. adventure (Crowther & Woods)
17. sail (naval wargame)
18. battlestar
19. phantasia

Each port: source here under its own subdirectory, STATUS.md with trace
and gates, conformance assets to `conformance/`. Build ritual: Coherent
cc -> l.out -> serial-login gate -> byte-exact frame conformance.
