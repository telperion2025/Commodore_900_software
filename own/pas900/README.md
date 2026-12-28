# pas900 — a Pascal compiler for the Commodore 900

pas900 compiles Pascal programs on the C900 under Coherent 0.7.3. The
compiler, `pc`, translates a program into C in one pass and hands it to
Coherent's own `cc`, which makes the executable; a small runtime library
(`libpas.a`) does the text I/O, strings and sets. Everything is K&R C,
built by Coherent's `cc` on the machine itself.

It grew out of PAS80, the CP/M Pascal in telperion2025/cpm_workstation
(`tools/pascalcpm.asm`): every PAS80 program compiles unchanged (they are
in the test battery), and the language is widened to most of ISO Pascal
plus the common Turbo/Free Pascal extensions.

House software, MIT licence (`LICENSE`).

## Usage on the C900

    pc hello.pas          writes hello.c, runs cc, leaves ./hello
    pc -o greet hello.pas name the program
    pc -c hello.pas       stop after hello.c
    pc -v hello.pas       show the cc command

Errors stop at the first one with `file:line: message`, and no C file is
left behind.

## The language

- **Types:** `integer` (16-bit), `longint` (32-bit), `byte`, `word`,
  `char`, `boolean`, `real` (= `double`), `string` and `string[n]`
  (Turbo-style, up to 255 characters, `s[0]` is the length),
  enumerations, subranges, arrays (any ordinal index, several
  dimensions), records (variant parts are laid out flat), pointers
  (`^T`, forward references, `new`, `dispose`, `nil`), `set of` an
  ordinal in 0..255, and `text` files.
- **Declarations:** `label`, `const` (also typed constants such as
  `Limit: integer = 3`), `type`, `var`, in any order; procedures and
  functions nested to any depth, with value, `var` and `const`
  parameters, recursion and `forward`.
- **Statements:** `:=`, `begin ... end`, `if`, `case` (with ranges,
  `else` and `otherwise`), `while`, `repeat`, `for ... to/downto`,
  `with`, `goto` within a routine.
- **Functions** return through the name (`Fact := ...`) or `Result`,
  and `exit` / `exit(value)` leave early. Functions may return records
  and strings.
- **Operators:** `+ - * / div mod and or xor not shl shr in`, string
  `+` and comparisons, set `+ - * = <> <= >=`.
- **Builtins:** `write writeln read readln` (field widths and `:w:d`),
  `abs sqr sqrt sin cos arctan exp ln trunc round frac int pi odd ord
  chr succ pred inc dec length copy pos concat delete insert str val
  upcase random randomize halt exit sizeof paramcount paramstr eof eoln
  assign reset rewrite append close page`.
- Comments: `{ }`, `(* *)` and `//`. Identifiers and keywords ignore
  case. `uses` lines are accepted and ignored.

## Not supported

`file of T` (only `text`), `goto` out of a routine, procedure and
function parameters, conformant arrays, `packed` (accepted, no effect)
and range checking. A routine's variables must be declared before the
routines nested in it. Integer arithmetic wraps at 16 bits, as Turbo Pascal
does with range checks off. String expressions use a pool of 24
temporaries, so a single expression that holds a string while calling a
deeply recursive string function can run out of them.

## Translation

Each routine becomes a C function whose locals and parameters live in a
frame struct; nested routines get a pointer to their parent's frame,
which is how they reach outer variables. Names in the C are numbered
(`G12`, `P40`, `F40`, `T7`), because old C has one name space for struct
members and short external names. Strings are arrays with the length in
byte 0; sets are 32-byte structs.

Three things about Coherent's `cc` shaped this: programs need `cc -i`
(separate code and data) once they pass 64 KB together; real arithmetic
needs `cc -f` for `printf`; and with no prototypes an `int` passed where
a `long` is expected is garbage, so every such call casts.

## Building and installing on the C900

The sources of `src/` and `rt/` go into one directory, then:

    make
    make install    pc -> /usr/bin, libpas.a -> /usr/lib, pas.h -> /usr/include

## Tests

`tests/` has 29 programs with their expected output (`NAME.pas`,
`NAME.exp`, and `NAME.in` for input): the 22 PAS80 programs and seven
larger ones (strings, records and pointers, control flow and sets,
reals, text files, and an algorithms program with eight queens,
quicksort, a binary tree and recursion). `errors.sh` checks that bad
programs are rejected with a line number.

- `tests/run_host.sh` builds `pc` with gcc and sanitizers and runs the
  battery on the host.
- `coherent/check` runs the same battery inside Coherent and writes
  `pcheck.log`; the `pascal` workflow in Commodore_900_V3 gates on it.
