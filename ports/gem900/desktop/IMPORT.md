# FreeGEM Desktop 3.2.3: upstream import

Source: OpenGEM 7 RC3 SDK (https://github.com/shanecoughlan/OpenGEM),
`GEM DESKTOP AND SOURCE CODE/FreeGEM Desktop 3.2.3.zip`, the Pacific C
release 3.2.3-pacc10 by John Elliott. Licence: GNU GPL v2 (`copying.txt`);
Caldera Thin Clients released the GEM sources under the GPL in 1999.

`ppdinc/` holds the headers of the GEM Developers Kit for Pacific C from the
same SDK (`PROGRAMMING BINDINGS AND COMPILERS/GEM Developers Kit for Pacific C
(Pacific C bindings)/INCLUDE`), which the Desktop includes through
`ppdgem.h`. The binding library itself is not imported: the C900 build gives
the Desktop bindings of its own that call the in-process AES and VDI.

The first commit of this directory is the upstream tree unchanged except
for mechanical normalisation, so later commits show the C900 port as diffs:

- file names lower-cased (Coherent is case-sensitive),
- CR/LF line endings and DOS end-of-file (Ctrl-Z) bytes removed from text
  files; `desktop.rsc`, `deskhi.icn` and `desklo.icn` are binary and as
  shipped,
- the build helpers (`MAKEFILE`, `*.PRJ`, `MAKEZIP.BAT`, `LARGE/`, `SMALL/`)
  and the prebuilt `DESKTOP.APP` and `DESKTOPL.APP` left out.
