#!/usr/bin/env bash
# windows-fs16.sh [N=20] [screen=0] [exe]: N starts of ours (exe: chantelise.unpacked.exe for the original) in full screen under Windows' "reduced colour mode" (the game asks for 16 bits; docs/findings/product-windows.md),
# to the title and out. Direct3D 8 faults inside CreateDevice in some starts and catches that itself (a log line "exception c0000005 at eip=00000000"); the exe of
# 2026-12-23 (sha256 8a7f692c..) then stopped with "gates: .. outside its function" (5 of 12 starts at 640x480). Another build: CHF_PRODUCT_EXE=path.
# Exit 0: no FATAL in any start. Exit 3: refused (somebody at the machine).
set -uo pipefail
N=${1:-20}; screen=${2:-0}; exe=${3:-chantelise-standalone.exe}
here=$(dirname "$(realpath "$0")"); R=${CHF_EPHE:-/mnt/ephemeral/chantelise-foss}/product/win
sha256sum "${CHF_PRODUCT_EXE:-$here/../../../build/rhost/chantelise-standalone.exe}"
fatal=0; faulted=0
for i in $(seq 1 "$N"); do
    python3 "$here/windows.py" run fs16 --exe "$exe" --seconds 40 --compat 16BITCOLOR --ini winmode=0 "screen=$screen" --steps 'title; mode title; quit' >/dev/null 2>&1; rc=$?
    [ $rc -ne 3 ] || { echo "start $i: refused"; cat "$R/fs16/watch.txt"; exit 3; }
    log=$R/fs16/chantelise-standalone.log
    n=$(grep -c '^exception' "$log" 2>/dev/null); f=$(grep -m1 '^FATAL' "$log" 2>/dev/null)
    [ "${n:-0}" -eq 0 ] || faulted=$((faulted + 1)); [ -z "$f" ] && [ $rc -eq 0 ] || fatal=$((fatal + 1))
    if [ $rc -ne 0 ] || [ -n "$f" ]; then rm -rf "$R/fs16-fail$i"; cp -r "$R/fs16" "$R/fs16-fail$i"; fi     # a failed start is kept
    code=$(grep -o 'exit code.*' "$R/fs16/watch.txt" | head -1)
    echo "start $i: $code rc=$rc exceptions=${n:-0} $(grep -o 'display title: [0-9x@]*' "$R/fs16/watch.txt") $f"
done
echo "fs16: $N starts, $faulted with an exception, $fatal failed"
[ $fatal -eq 0 ]
