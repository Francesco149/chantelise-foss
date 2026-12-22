#!/usr/bin/env bash
# tools/port/sweep.sh [M..]: the probes of every module (or these) once more, without planted changes, one after the other: after a change of how
# rhost probes. Start it with `tools/job run -- tools/port/sweep.sh`. Exit 0 = every module clean; a module that found no memory is tried again.
cd "$(dirname "$0")/../.." || exit 1
mkdir -p build/port; bad=0
[ $# -gt 0 ] || set -- $(ls tests/probes)
for m in "$@"; do
  out=build/port/sweep-$m.txt
  for try in 1 2 3 4 5 6 7 8 9 10; do
    tools/port/pb probe "$m" --bugs none --budget 200 > "$out" 2>&1; rc=$?
    while [ $rc = 75 ]; do tools/port/pb wait "$m" --budget 200 > "$out" 2>&1; rc=$?; done
    grep -q '^no room' "$out" || break
    sleep 60
  done
  n=$(grep -c '0 divergences, end state = pure' "$out")
  if [ "$n" -ge 1 ] && ! grep '^BAD' "$out" | grep -qv 'no planted bugs tried'; then echo "$m: clean, $(sed -n 's/^probes: //p' "$out") probes"
  else bad=1; echo "$m: NOT CLEAN"; grep '^BAD\|^no room' "$out" | grep -v 'no planted bugs' | head -4 | cut -c1-240; fi
done
echo "sweep: done, $([ $bad = 0 ] && echo all clean || echo NOT CLEAN)"; exit $bad
