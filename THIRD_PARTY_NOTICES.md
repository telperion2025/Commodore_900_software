# Licensing and third-party notices

## This repository's own work

Unless a file or directory says otherwise, everything in this repository
is Copyright (c) 2026 Andrew Christison and Copyright (c) 2026 Dead
Silicon, and is released under the MIT licence in `LICENSE`. That covers
the house software under `own/` (each program also carries its own copy
of the licence), `pet900/`, `tools/` and `conformance/`.

Ported software is different. For ports, the copyright of Andrew
Christison and Dead Silicon covers only the changes made for the C900 and
the new files written for each port. The original programs stay under
their own licences, which are listed below, and where an original licence
requires it (the GPL), the changes are released under that licence too.

| Directory | Original work | Licence of the original | Licence of the C900 changes |
|---|---|---|---|
| `ports/bsdgames-pool/` | BSD /usr/games (University of California and others) | BSD (headers in each file) | MIT |
| `ports/trek900/`, `ports/tet900/`, `ports/soko900/` | Plans for BSD trek, a Tetris sibling and Sokoban | (no code yet) | MIT |
| `ports/moria900/` | Umoria 5.6 | GPL-3.0-or-later | GPL-3.0-or-later |
| `ports/gem900/` | GEM AES 3.0 and FreeGEM Desktop 3.2.3 | GPL-2.0 | GPL-2.0 |

## Third-party components

### BSD games

Copyright (c) The Regents of the University of California and the other
authors named in each file's header. Redistributed under the BSD licence
reproduced in each file. Vendored from ctdk/bsdgames-osx, which takes them
from DragonFly, FreeBSD and NetBSD. Phantasia, by Edward A. Estes and
Chris Robertson, carries no licence header and is distributed with the
BSD games as freely redistributable.

### Umoria

Copyright (c) Robert Alan Koeneke, James E. Wilson, David J. Grabiner
and the Umoria contributors. GPL-3.0-or-later; the licence text is in
`ports/moria900/COPYING`.
The Umoria sources are not copied into this repository: `ports/moria900/
mkport.py` reads a checkout of dungeons-of-moria/umoria at tag v5.6.0.

### GNU Unifont

Used for text in `ports/moria900/`. Copyright (c) Roman Czyborra, Paul
Hardy and the Unifont contributors. GPL-2.0-or-later with the GNU font
embedding exception.

### GEM

Copyright (c) Digital Research, Inc. and Caldera Thin Clients, Inc., with
later work by John Elliott, Shane Coughlan and the FreeGEM and OpenGEM
contributors. Released by Caldera under the GNU GPL version 2 in 1999.
The licence text is in `ports/gem900/aes/license.txt` and
`ports/gem900/desktop/copying.txt`. The full source of the C900 build,
which the GPL requires to be available to anyone given the binaries, is
in `ports/gem900/`.

### Coherent

The headers in `ports/bsdgames-pool/coherent-kit/sysroot/include/` and the
Coherent 0.7.3 system that every program here is built with are
Copyright (c) Mark Williams Company. Mark Williams Company released
Coherent as open source under the BSD-3-Clause licence in 2015. Whether that
release covers the Commodore 900 port of 0.7.3 is not yet confirmed, but
this is presumed to be the case.

### Spleen font

Copyright (c) 2018-2026 Frederic Cambus. BSD-2-Clause. Used by
`own/farhaul900/`, `own/tidewatch/` and `ports/gem900/`; the licence is
next to each copy (`own/farhaul900/third_party/SPLEEN-LICENSE`,
`own/tidewatch/FONT-LICENSE`, `ports/gem900/third_party/spleen/LICENSE`).

### Z-machine story files

`own/zmach900/` is an interpreter only. No story files are committed to
this repository. Story files used for testing or put on disk images
remain the work of their authors and are distributed under their own
terms.

## Not covered by any licence here

The Commodore 900 boot EPROM images are Commodore/MOS copyright. They are
fetched at build time, never committed and never distributed with this
software.
