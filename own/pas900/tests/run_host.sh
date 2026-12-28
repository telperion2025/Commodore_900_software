#!/bin/sh
# run_host.sh - build pas900 for the host (gcc, sanitizers) and run the
# battery: every NAME.pas with NAME.exp (and NAME.in when present), and
# the error-message checks.  The same battery runs inside Coherent from
# coherent/check (Commodore_900_V3, pascal workflow).
set -eu
here=$(cd "$(dirname "$0")" && pwd)
src="$here/../src"
rt="$here/../rt"
work=${WORK:-/tmp/pas900-test}
rm -rf "$work"
mkdir -p "$work"
CC=${CC:-cc}
# The sanitizers find memory errors that a 16-bit machine would hide.
# SANITIZE=0 leaves them out.
FLAGS="-std=gnu89 -w -g"
[ "${SANITIZE:-1}" = 1 ] && FLAGS="$FLAGS -fsanitize=address,undefined -fno-sanitize-recover=all"
$CC $FLAGS -o "$work/pc" "$src"/pclex.c "$src"/pcexpr.c "$src"/pcstmt.c
fail=0
cd "$work"
# For each program: translate it, compile the C, run it and compare what it
# prints with the .exp file.
for t in $(cat "$here/tests.list"); do
	cp "$here/$t.pas" .
	if ! ./pc -c "$t.pas" 2>"$t.err"; then
		echo "FAIL $t (pc)"; cat "$t.err"; fail=1; continue
	fi
	if ! $CC $FLAGS -I"$rt" -o "$t" "$t.c" "$rt/pasrt.c" -lm 2>"$t.cerr"; then
		echo "FAIL $t (cc)"; head -20 "$t.cerr"; fail=1; continue
	fi
	if [ -f "$here/$t.in" ]; then ./"$t" <"$here/$t.in" >"$t.out" 2>&1 || true
	else ./"$t" </dev/null >"$t.out" 2>&1 || true
	fi
	if cmp -s "$t.out" "$here/$t.exp"; then echo "ok   $t"
	else echo "FAIL $t (output)"; diff "$t.out" "$here/$t.exp" | head -20; fail=1
	fi
done
sh "$here/errors.sh" "$work/pc" || fail=1
exit $fail
