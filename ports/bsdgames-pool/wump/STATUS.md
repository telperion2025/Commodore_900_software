# wump — status

Tier 1 vocabulary port. Vendored from ctdk/bsdgames-osx (BSD license).

- macOS: `make`; `sudo make install` copies wump.info to /usr/local/share/games/
- Coherent C900: **coherent/ port DONE (source level)**
  - K&R conversion for Coherent cc (old-style defs, no prototypes), house
    LCG + token splitter, hand option parser, exchange sort,
    open/read/write instructions dump - see coherent/README.md
  - Host gate: .github/workflows/ports-build.yml compiles every
    ports/*/coherent/*.c with gcc -std=gnu89 (K&R dialect gate)
  - Next: in-emulator cc build on the Commodore_900_P reference emulator
    via the serial-login gate, then frame-conformance oracles
