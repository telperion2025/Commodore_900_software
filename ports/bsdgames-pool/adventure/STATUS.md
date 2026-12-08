# adventure — status

Tier 4 apex port: the original Crowther & Woods Colossal Cave (1983-93 BSD lineage, 13 files + the 56KB glorkz database). The build has a two-stage trick: a native `setup` tool compiles glorkz into data.c, which is compiled into the game.

- macOS: `make && ./adventure` (run twice if the first run fails: data.c must exist before adventure links)
- Coherent C900: pending — the original parser-driven adventure; its dictionary/vocab idioms are the deep ancestor of everything on the ladder
