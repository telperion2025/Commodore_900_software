# forth900 — a Forth for the Commodore 900

FORTH 900 is a Forth-83 flavoured, indirect-threaded Forth for the C900
under Coherent 0.7.3, written in K&R C and compiled by Coherent's own
`cc`. It grew out of SYNTON 80, the CP/M Forth in
telperion2025/cpm_workstation (`forth/synton80.asm`): every SYNTON word
is here, plus the parts of the core that SYNTON left for later.

House software, MIT licence (`LICENSE`).

## Usage on the C900

    forth                 interactive: type words, BYE to leave
    forth -q              no banner
    forth file.fs         load file.fs, then read the keyboard
    forth -q prog.fs </dev/null    run a program and exit

Inside Forth, `INCLUDE name` loads a source file and `S" ls" SYSTEM`
runs a shell command.

## The model

- 16-bit cells, two's complement; true is -1.
- One 30,000-byte memory array holds the dictionary, the input buffer,
  PAD and the user variables. Addresses are offsets into it, so `@` and
  `!` are checked and can never corrupt the interpreter.
- Separate data and return stacks (128 cells each), checked for
  underflow and overflow.
- Names are matched without regard to case, because capitals are awkward
  to type on the C900 console.
- Division is symmetric (truncates toward zero), like C and most 1980s
  Forths.
- An error prints the word and the reason (`FOO ? undefined word`),
  clears both stacks, drops a half-made definition and returns to the
  keyboard.

## Words

Stack: `DUP DROP SWAP OVER ROT -ROT NIP TUCK ?DUP PICK ROLL DEPTH 2DUP
2DROP 2SWAP 2OVER >R R> R@`

Arithmetic: `+ - * / MOD /MOD */ */MOD NEGATE ABS MIN MAX SGN 1+ 1- 2+ 2-
2* 2/ UM* UM/MOD LSHIFT RSHIFT`

Logic: `= <> < > U< U> 0= NOT 0< 0> 0<> AND OR XOR INVERT WITHIN TRUE
FALSE`

Memory: `@ ! C@ C! +! 2@ 2! HERE , C, ALLOT ALIGN ALIGNED CELL CELLS
CELL+ CHARS CHAR+ FILL ERASE CMOVE CMOVE> MOVE COUNT DUMP`

Output: `EMIT CR SPACE SPACES . U. .R U.R ? .S TYPE ." .( PAGE
<# # #S #> HOLD SIGN`

Input: `KEY ACCEPT WORD CHAR [CHAR] >NUMBER EVALUATE` and the variables
`TIB #TIB >IN SPAN BASE STATE PAD`, with `DECIMAL` and `HEX`. Number
input honours `BASE`, and also takes `$FF`, `#10`, `%101` and `'x'`.

Compiler: `: ; IF ELSE THEN BEGIN UNTIL AGAIN WHILE REPEAT DO ?DO LOOP
+LOOP LEAVE UNLOOP I J EXIT RECURSE ( \ VARIABLE CONSTANT 2CONSTANT
2VARIABLE CREATE DOES> >BODY IMMEDIATE [ ] LITERAL ' ['] EXECUTE FIND
POSTPONE [COMPILE] S" ABORT ABORT" QUIT`

System: `WORDS FORGET .NAME INCLUDE SYSTEM RANDOM BYE`

## Differences from SYNTON 80

- `VARIABLE` takes no initial value (`VARIABLE X`), as in Forth-83;
  SYNTON popped one.
- Flags are -1 for true (SYNTON used 1), and `.` prints in the current
  `BASE`.
- `0 0 DO ... LOOP` runs 65,536 times, as the standard says; use `?DO`
  to skip an empty range.

## Tests

- `tests/core.fs`: 89 self-checking cases (`T{ ... -> ... }T`, from
  `tests/tester.fs`). Run `forth -q core.fs`; it ends with
  `89 tests, 0 failures`.
- `tests/io.fs` and `tests/io.exp`: number formatting, strings and error
  messages, compared byte for byte.
- `examples/sieve.fs` (168 primes below 1000) and `examples/hanoi.fs`.
- `coherent/check` runs all of these inside Coherent and writes
  `fcheck.log`. The `pascal` workflow in Commodore_900_V3 builds forth900
  with Coherent's cc and gates on that log.

Build on the host: `cc -std=gnu89 -w -o forth src/forth.c`.
