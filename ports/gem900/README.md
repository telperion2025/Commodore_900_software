# gem900: GEM on Coherent 0.7.3 (Commodore 900 hi-res)

This is a port of Digital Research's GEM to the C900 hi-res workstation
under Coherent 0.7.3. The sources are the GPL release, through FreeGEM:
the GEM 3.0 AES and the FreeGEM Desktop 3.2.3. Everything is built
inside Coherent with its own K&R `cc`.

## Shape of the port

Coherent's `ld` gives a process 64 KB of code and 64 KB of data. GEM is
far bigger than that, so the AES, the VDI and the Desktop are compiled
with `cc -c` and loaded into heap segments by `segld`, the overlay-free
segment loader from `ports/moria900`. The result is one process that
holds the whole GEM:

- **VDI** (`aes/c900vdi.c`, with `coherent/vdisrv.c` and
  `coherent/vdi.c`) draws straight into the 1024x800 one-bit-per-pixel
  bitmap. The kernel maps that bitmap into user space as segments 0x3A
  (rows 0-511) and 0x3B (rows 512-799), at 128 bytes per row. The AES
  has VDI handle 1 and the Desktop has its own virtual workstation,
  handle 2, and each handle keeps its own drawing attributes.
- **AES** (`aes/`) is GEM 3.0's AES, made big-endian and given
  segmented 32-bit pointers.
- **Desktop** (`desktop/`) is FreeGEM Desktop 3.2.3. Its DOS calls go
  to `desktop/d9dos.c`, which maps drives to Coherent paths (C: is
  `/gem` and D: is `/`). It also searches directories, gives free space
  from the superblock, and makes directories with mknod and links,
  because Coherent 0.7.3 has no mkdir call.
  - Coherent's unlink would remove a full directory and lose what is
    in it, so `d9_rmdir` refuses one that isn't empty. A half-made new
    folder is taken away again.
  - A name longer than DOS's 12 characters is not listed. Cut short, it
    could name a different file.
- **Applications** are linked in. `c9_apps` in `aes/c900main.c` runs
  DESKTOP.APP and DEMO.APP, so the files in `/gem` only need to exist.

### Input: the serial mouse

The mouse is a late-1980s Genius-style 3-button mouse in Mouse Systems
mode: 5-byte packets at 1200 baud, 8N1, on `/dev/tty52` (aux SCC 0,
channel B), which `/etc/ttys` leaves free of logins. It is read the
old-fashioned way. A raw tty is polled without blocking (Coherent's
`TIOCQUERY` says how many bytes are waiting), and the packets are
decoded in user code. `coherent/gemmouse.c` is the standalone version
of the driver.

## Status

What works, as checked by the emulator run (`gemaes.yml` in
Commodore_900_V3, screenshots in its log):

| Feature | State |
|---|---|
| Desktop with menus, drive icons and the wastebasket | works |
| Windows: frames, title and info lines, close, full, arrows, sliders; inactive windows drawn inactive | works |
| Open drives and folders, go back up, scroll | works |
| Disk Information, Item Information | works, with real counts and free space |
| New Folder (type a name) | works |
| Copy by dragging icons into another window | works |
| Delete by dragging onto the wastebasket | works |
| Launch DEMO.APP and come back to the Desktop | works |
| Options menu | opens |
| File > Quit back to the Coherent shell, screen cleared | works |

Known faults:

- Only the linked-in programs can be launched. There is no loader yet
  for a GEM application on disk.

## What the port had to change

Most of the bugs came from the same few gaps between the 8086, where
GEM was written, and the Z8001 under Coherent `cc`:

- **Byte order.** The resource files, icon files, and every LONG read
  through a WORD pointer had to be swapped. One example is
  `te_thickness` in `ob_sst`, which read `te_txtlen` on big-endian.
  `tools/rsc2be.py` and `tools/icn2be.py` convert the resources at
  build time.
- **Segmented pointers.** A pointer is 32 bits, and its segment lives
  in the high word.
  - A cast through WORD, such as `(BYTE *)(WORD)win_iname(i)`, keeps
    the offset and loses the segment.
  - Casting a LONG to a pointer inside a bigger expression is unsafe
    in this `cc`, so the code uses `ltop()` and `ptol()`
    (`aes/gemglobe.c`).
- **Null and garbage pointers.** On the 8086, reading through NULL or
  a colour word reads harmless garbage. On the Z8001 it faults. Two
  cases had to be fixed:
  - `menu_keys` read every object's `ob_spec` as text.
  - A drag fell through to `i_find` on the desktop root.
- **A linked-in Desktop.** On a PC the Desktop is loaded afresh after
  every application. Here its globals outlive a run, so its caches of
  VDI settings have to be forgotten when it reopens its workstation.
  Before that fix, drag outlines were drawn in replace mode after
  DEMO.APP and left traces on the screen.
- **K&R `cc`.** The compiler has no prototypes, no `signed`, and no
  string-literal concatenation, and its `cpp` breaks on a `/* */`
  nested inside a commented-out block.
  - `tools/unproto.py` and `tools/coherentize.py` did the mechanical
    conversion.
  - `desktop/d9names.h` renames Desktop globals that would clash in
    `segld`, which silently lets a later module win.

When GEM faults (SIGSEGV, SIGBUS or SIGILL), the fault report in
`aes/c900main.c` writes one line to standard error, which
`build/run.sh` sends to `/aes/run.log`.
The line gives the last AES call, the Desktop's last DOS call or
breadcrumb, the last `objc_find` arguments, and the last eight VDI
calls.

## Build and gates

- **Host dialect gate:** `ports-build.yml` (gcc -std=gnu89, with
  `tools/host-include/sgtty.h` standing in for Coherent's header).
- **Real gate:** `gemaes.yml` in Commodore_900_V3. It:
  - packs these sources onto a floppy, builds them with Coherent `cc`
    inside the emulator (`build/gemaes.sh`), and runs GEM (`build/run.sh`);
  - drives the emulated serial mouse and keyboard through the session
    above (`tools/mkgemaes.pas` in V3);
  - prints each screen as a PNG in the job log.
- **Mouse gate:** `gemmouse.yml` in V3 covers the standalone mouse
  driver.

The boot EPROMs are fetched when the job runs and are never committed.

## Licence

GEM is Copyright (c) Digital Research, Inc. and Caldera Thin Clients,
Inc., with later work by John Elliott, Shane Coughlan and the FreeGEM
and OpenGEM contributors. Caldera released the GEM sources under the
GNU General Public License, version 2, in 1999 (`aes/license.txt`,
`desktop/copying.txt`).

The C900 port's changes to the GEM AES and Desktop, and the files in
`coherent/`, `build/` and `tools/` that are built or linked with them,
are Copyright (c) 2026 Andrew Christison and Copyright (c) 2026 Dead
Silicon. Because they modify or combine with GPL-licensed GEM code,
they are distributed under the same GNU GPL version 2, not under the
MIT licence that covers the rest of this repository. The Spleen font
in `third_party/spleen/` is BSD-2-Clause (Frederic Cambus).
