#!/usr/bin/env bash
# tools/port/gate.sh: static checks of every module, the pure run if this rhost core has none, the gate. Waits (up to 5 hours) for memory and an idle
# processor where `pb` starts nothing. Start it with `tools/job run -- tools/port/gate.sh`; tell the module agents first to start no runs.
cd "$(dirname "$0")/../.." || exit 1
mkdir -p build/port
if [ "$1" != "--checked" ]; then
  tools/port/pb check $(ls tests/probes) > build/port/chain-check.txt 2>&1 || { tail -12 build/port/chain-check.txt | cut -c1-240; echo "GATE: check FAILED"; exit 1; }
  echo "$(date +%T) check: clean"
fi
for s in pure gate; do
  for try in $(seq 150); do
    tools/port/pb $s --budget 600 > build/port/chain-$s.txt 2>&1; rc=$?
    while [ $rc = 75 ]; do tools/port/pb wait $s --budget 600 > build/port/chain-$s.txt 2>&1; rc=$?; done
    grep -q '^no room' build/port/chain-$s.txt || break
    [ $((try % 10)) = 1 ] && echo "$(date +%T) $s: $(grep '^no room' build/port/chain-$s.txt)"
    sleep 120
  done
  echo "$(date +%T) $s: rc $rc"; tail -3 build/port/chain-$s.txt | cut -c1-300
  [ $rc = 0 ] || { echo "GATE: $s FAILED"; exit 1; }
done
echo "GATE: PASSED"
