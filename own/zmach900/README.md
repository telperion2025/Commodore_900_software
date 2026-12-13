# zm900 — a Z-machine interpreter for the Commodore 900

zm900 plays Z-machine story files (the format of Infocom's text
adventures and of the Inform and ZIL games written since) on the C900
under Coherent 0.7.3. It is written from the Z-Machine Standards
Document 1.1 in K&R C and compiled by Coherent's own `cc`.

House software, MIT licence (`LICENSE`). No story files are committed:
the tests fetch free ones at a pinned commit (`tests/stories.txt`).

## What it plays

- **Versions 1 to 5, 7 and 8.** Version 3 (the classic Infocom format)
  and version 5 (most Inform games) are both tested. Version 6 (graphical)
  is refused at start-up.
- Status line (v1–3), split windows and cursor addressing in the upper
  window (v4+), word-wrapped lower window with a `[MORE]` pause, `save`,
  `restore`, `restart`, output stream 3, `read_char`, `tokenise`,
  `encode_text`, `copy_table`, `scan_table`, `print_table`, `catch`/`throw`.
- Not available: undo (`save_undo` reports "not available", as the
  standard allows), timed input, sound (a bell for effects 1 and 2),
  colours and text styles (the C900 console has no attributes), Unicode
  beyond ASCII (accented ZSCII letters print as their plain letters).

## Memory

Coherent gives a program about 64 KB of data. zm900 keeps dynamic memory
and as much of the rest of the story as fits (up to 32 KB) resident, and
pages the remainder in from the story file through a 12 KB LRU cache of
512-byte blocks. Stories up to the v5 limit of 256 KB play; the binary is
about 32 KB.

## Usage on the C900

The playable hard disk built by the `zmach` workflow in
`Commodore_900_V3` has zm900 and the test stories in `/usr/games/zm`:

    zplay               list the stories
    zplay adventz.z3    Adventure (ZIL, v3)
    zplay advent.z5     Adventure (PunyInform, v5)
    zplay dejavu.z3     Deja Vu, Graham Nelson's 1993 demo

`zplay` runs `zm -r 32` (the hi-res console has 32 rows). Directly:

    zm [-d] [-r rows] [-c cols] [-s seed] story

- `-d` dumb terminal: plain lines in and out, the status line printed in
  brackets before each prompt. For pipes and tests.
- `-r`, `-c` screen size (default 25 × 80, or `$LINES` / `$COLUMNS`).
- `-s` a fixed random seed, for reproducible runs.

Save files are named after the story (`adventz.sav`), at most 14
characters as Coherent requires. The interrupt key restores the terminal
before zm900 exits.

## The C900 console

The console understands cursor addressing (`ESC [ r ; c H`) and delete
line (`ESC [ M`) but not clear screen, erase line or video attributes. zm900
never lets the terminal scroll by itself: it scrolls the lower window by
deleting that window's top line, so the status line and the upper window
stay put, and it never writes the last column. Input is read in cbreak
mode with zm900's own echo and line editing (Backspace/Delete, ^U).

## Coherent C notes (what bit us)

- `int` is 16 bits, `long` and pointers 32. Every Z word lives in an
  `unsigned short` or is masked to 16 bits before it is stored, so the
  same source behaves the same on a 32-bit-int host.
- `(long)(short)x` of an `unsigned short` does **not** sign-extend in
  Coherent cc. `SX()` is a function (`zsx`) that masks and subtracts.
- No `string.h`/`stdlib.h`; zm900 needs only `stdio.h`, `sgtty.h` and
  `signal.h`, and declares the few libc routines it uses old-style.
  The BSD-games `libc900` kit is not needed.
- The constant `65535` is a `long` to cc ("Strict: constant is long").
- External names are kept unique in their first seven characters.

## Files

    src/        zm.h zmain.c zmem.c (memory, paging) zops.c (decoder)
                zobj.c (objects) ztext.c (strings, dictionary) zio.c
                (screen, input, save files), Makefile (Coherent make)
    coherent/   check (in-Coherent test run), zplay (launcher)
    tests/      run_host.sh (host gate), fetch_stories.sh, stories.txt

## Tests

`sh tests/run_host.sh` builds two host binaries (gcc, address and
undefined-behaviour sanitizers; one with only 4 KB resident so nearly every
read is paged) and runs: Czech v3 and v5 (0 failures), Praxix "all" (all
passed), strictz, and Adventure v3 (play, save, move, restore) and v5.
CI runs it as the `zm900-host` workflow.

In the emulator, `Commodore_900_V3`'s `zmach` workflow builds zm900 with
Coherent's own `cc`, runs `coherent/check` inside Coherent (the same
Czech and Praxix results), plays scripted turns of both Adventures and
uploads the finished hard disk.
