#!/usr/bin/env bash
# stage.sh OUTDIR GAME... - lay out the BSD games source tree for Coherent.
#   OUTDIR/kit/       libc900 sources (lib/ of the kit)
#   OUTDIR/GAME/      GAME/coherent/* plus the files GAME/coherent/EXTRA
#                     names (paths relative to GAME/, e.g. data files)
#   OUTDIR/mkall      the in-Coherent build driver (kit/tools/mkall.sh)
#   OUTDIR/games      the list of games mkall builds, in order
# Every name must fit Coherent's 14-character directory entries.
set -euo pipefail
out="$1"; shift
kit="$(cd "$(dirname "$0")/.." && pwd)"
pool="$(dirname "$kit")"
rm -rf "$out"; mkdir -p "$out/kit"
cp "$kit"/lib/*.c "$kit"/lib/*.h "$kit"/lib/Makefile "$out/kit/"
cp "$kit/tools/mkall.sh" "$out/mkall"
: > "$out/games"
for g in "$@"; do
  src="$pool/$g/coherent"
  [ -d "$src" ] || { echo "stage: no $src" >&2; exit 1; }
  mkdir -p "$out/$g"
  cp -R "$src"/. "$out/$g/"
  rm -f "$out/$g/EXTRA" "$out/$g/KRCHECK" "$out/$g/README.md"
  if [ -f "$src/EXTRA" ]; then
    while read -r f; do
      [ -n "$f" ] || continue
      cp -R "$pool/$g/$f" "$out/$g/"
    done < "$src/EXTRA"
  fi
  echo "$g" >> "$out/games"
done
find "$out" -name '*.o' -delete
# Coherent sh parses the words of a ':' comment line: a quote or a
# parenthesis there is a syntax error
badc=$(grep -n "^:.*['\"\`()]" "$out/mkall" "$out"/*/smoke.sh 2>/dev/null || true)
[ -z "$badc" ] || { echo "stage: quote or parenthesis in a : comment line: $badc" >&2; exit 1; }
bad=$(find "$out" -exec basename {} \; | awk 'length > 14')
[ -z "$bad" ] || { echo "stage: names over 14 chars: $bad" >&2; exit 1; }
echo "staged $(cat "$out/games" | wc -l) game(s) in $out ($(du -sk "$out" | cut -f1) KB)"
