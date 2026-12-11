#!/usr/bin/env bash
# gate.sh [GAME...] - run krcheck over the Coherent ports (all with a
# coherent/ directory when none are named). A game's coherent/KRCHECK,
# when present, gives one krcheck argument list per line (relative to
# coherent/), for games that are two programs or have generated parts;
# otherwise krcheck gets every *.c. Exit 1 if any check fails.
set -uo pipefail
pool="$(cd "$(dirname "$0")/../.." && pwd)"
kr="$pool/coherent-kit/tools/krcheck.py"
games=("$@")
if [ ${#games[@]} -eq 0 ]; then
  for d in "$pool"/*/coherent; do
    g=$(basename "$(dirname "$d")")
    [ "$g" = wump ] && continue    # wump keeps its own gnu89 gate
    games+=("$g")
  done
fi
fail=0
echo "== kit"
(cd "$pool/coherent-kit/lib" && python3 "$kr" --lib compat.c curses.c && python3 "$kr" tmo.c) || fail=1
for g in "${games[@]}"; do
  dir="$pool/$g/coherent"
  echo "== $g"
  if [ -f "$dir/KRCHECK" ]; then
    while read -r line; do
      case "$line" in ''|'#'*) continue;; esac
      (cd "$dir" && eval python3 "$kr" $line) || fail=1
    done < "$dir/KRCHECK"
  else
    (cd "$dir" && python3 "$kr" *.c) || fail=1
  fi
done
echo "gate result: $fail"
exit $fail
