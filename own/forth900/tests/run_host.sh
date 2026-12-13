#!/bin/sh
# run_host.sh - build forth900 for the host (gcc, sanitizers) and run the
# same batteries coherent/check runs inside Coherent.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
work=${WORK:-/tmp/forth900-test}
rm -rf "$work"; mkdir -p "$work"
CC=${CC:-cc}
FLAGS="-std=gnu89 -w -g"
[ "${SANITIZE:-1}" = 1 ] && FLAGS="$FLAGS -fsanitize=address,undefined -fno-sanitize-recover=all"
$CC $FLAGS -o "$work/forth" "$here/../src/forth.c"
cp "$here"/*.fs "$here"/io.exp "$here"/../examples/*.fs "$here/../coherent/check" "$work"
cd "$work"
sh check
cat fcheck.log
! grep -q FAIL fcheck.log
