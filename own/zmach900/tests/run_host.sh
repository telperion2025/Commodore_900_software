#!/bin/sh
# run_host.sh - build zm900 for the host and run the test stories.
# Two builds: the normal one, and one with only 4 KB of the story
# resident so that nearly every read goes through the page cache.
# The same sources are built by Coherent's own cc in the emulator
# (Commodore_900_V3, zmach workflow); this is the fast gate.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
src="$here/../src"
work=${WORK:-/tmp/zm900-test}
mkdir -p "$work"
sh "$here/fetch_stories.sh" "$work/stories"
CC=${CC:-cc}
# The sanitizers find the memory errors that a 16-bit machine would hide.
# SANITIZE=0 leaves them out.
FLAGS="-std=gnu89 -DHOST -w -g"
[ "${SANITIZE:-1}" = 1 ] && FLAGS="$FLAGS -fsanitize=address,undefined -fno-sanitize-recover=all"
$CC $FLAGS -o "$work/zm" "$src"/*.c
$CC $FLAGS -DRESMAX=4096L -o "$work/zmp" "$src"/*.c
fail=0
check() {	# check NAME PATTERN FILE
	if grep -q "$2" "$3"; then echo "ok   $1"; else echo "FAIL $1"; fail=1; fi
}
s=$work/stories
for zm in zm zmp; do
	Z=$work/$zm
	echo x | $Z -d "$s/czech.z3" >"$work/$zm.czech3" 2>&1 || true
	check "$zm czech v3" 'Failed: 0,' "$work/$zm.czech3"
	echo x | $Z -d "$s/czech.z5" >"$work/$zm.czech5" 2>&1 || true
	check "$zm czech v5" 'Failed: 0,' "$work/$zm.czech5"
	printf 'all\nquit\n' | $Z -d -s 42 "$s/praxix.z5" >"$work/$zm.praxix" 2>&1 || true
	check "$zm praxix" 'All tests passed' "$work/$zm.praxix"
	yes '' | head -40 | $Z -d "$s/strictz.z3" >"$work/$zm.strictz" 2>&1 || true
	check "$zm strictz" 'Test completed' "$work/$zm.strictz"
	if grep -q -i incorrect "$work/$zm.strictz"; then echo "FAIL $zm strictz incorrect"; fail=1; fi
	# play, save, move, restore: the room must come back
	rm -f "$work/adventz.sav"
	(cd "$work" && printf 'n\nenter building\ntake lamp\nsave\n\nout\nrestore\n\nlook\ninventory\nquit\ny\n' | \
	    $Z -d -s 1 "$s/adventz.z3") >"$work/$zm.advent" 2>&1 || true
	check "$zm advent moved out" 'At End Of Road | Score: 36  Moves: 3' "$work/$zm.advent"
	grep -A1 'Restore from file' "$work/$zm.advent" | tail -1 >"$work/$zm.restored"
	check "$zm advent save/restore" 'Inside Building' "$work/$zm.restored"
	check "$zm advent inventory" 'brass lantern' "$work/$zm.advent"
	printf 'enter building\ntake all\nexit\ninventory\nquit\ny\n' | \
	    $Z -d -s 1 "$s/advent.z5" >"$work/$zm.advent5" 2>&1 || true
	check "$zm advent v5" 'small bottle (which is empty), a brass lantern' "$work/$zm.advent5"
done
[ $fail = 0 ] && echo "all host tests passed"
exit $fail
