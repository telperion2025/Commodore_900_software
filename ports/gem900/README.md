# gem900: GEM on Coherent 0.7.3 (Commodore 900 hi-res)

A port of Digital Research's GEM (GPL source release, via FreeGEM) to
the C900 hi-res workstation under Coherent 0.7.3, built with Coherent's
own K&R `cc`.

## Shape of the port

Coherent's `ld` gives a process 64 KB code + 64 KB data (small model,
optional separate I/D), so GEM is split the way X would be:

- **VDI server**: one process owning the screen and the mouse. Draws
  straight into the 1024x800 bitmap, which the kernel maps into every
  process as segments 0x3A (rows 0-511) and 0x3B (rows 512-799), 128
  bytes per row.
- **AES + Desktop**: separate processes talking to the VDI server over a
  pipe.

## Input: the serial mouse

A late-1980s Genius-style 3-button mouse in Mouse Systems mode (5-byte
packets, 1200 baud 8N1) on one of the C900's existing serial ports,
read the old-fashioned way: a user process opens the tty raw and decodes
the packets. On the hi-res machine the mouse port is `/dev/tty52` (aux
SCC 0, channel B), which `/etc/ttys` leaves free of logins.

## Status

| Step | Where | State |
|---|---|---|
| Frame buffer reachable from user code | `/dev/mem` probe, then segments 0x3A/0x3B | done |
| `coherent/gemmouse.c`: raw tty, packet decode, XOR arrow | gated in-emulator | done |
| VDI server: lines, fills, blits, text | | next |
| AES + Desktop | | later |

## Build and gates

- Host dialect gate: `ports-build.yml` (gcc -std=gnu89, with
  `tools/host-include/sgtty.h` standing in for Coherent's header).
- Real gate: `Commodore_900_V3`'s `gemmouse.yml` runs the Coherent
  `build` of a hi-res dev system, compiles `gemmouse.c` with Coherent
  `cc` inside the emulator, drives the emulated serial mouse
  (`src/C900P.Mouse.pas` in V3) and checks the program's own report.
