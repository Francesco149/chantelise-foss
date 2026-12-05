#!/usr/bin/env bash
# Build rhost.exe into build/rhost/ (forked from openrecet's; no port objects linked yet).
# Host links at 0x200000 without ASLR so retail's 0x400000.. range stays ours.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd); H=$ROOT/tools/rhost; B=$ROOT/build/rhost
CC=${RHOST_CC:-i686-w64-mingw32-gcc}
# --no-insert-timestamp: the same sources give the same bytes, so a rebuild keeps the content-addressed bin\<sha>
LDF=(-Wl,--image-base,0x200000 -Wl,--large-address-aware -Wl,--disable-dynamicbase -Wl,--no-insert-timestamp -static-libgcc)
mkdir -p "$B"
# one build at a time, nothing half-written ever visible (several agents call rhost.py at once)
exec 9>"$B/.build.lock"; flock 9
python3 "$H/gen_dev.py" "$H/rh_dev.c" > "$B/rh_dev_gen.h.tmp" && mv "$B/rh_dev_gen.h.tmp" "$B/rh_dev_gen.h"
$CC -std=gnu11 -O2 -Wall -Wno-unused-function -Wno-format-truncation -I"$H" -I"$B" "${LDF[@]}" -o "$B/rhost.exe.tmp" \
    "$H"/rhost.c "$H"/rh_heap.c "$H"/rh_files.c "$H"/rh_state.c "$H"/rh_trace.c "$H"/rh_hooks.c "$H"/rh_handles.c "$H"/rh_shot.c \
    "$H"/rh_dinput.c "$H"/rh_play.c "$H"/rh_d3dprobe.c "$H"/rh_dev.c "$H"/rh_snap.c "$H"/rh_live.c "$H"/rh_pin.c \
    "$H"/input_segtrace.c -luser32 -lgdi32 -lole32 -lws2_32 -lwinmm
mv "$B/rhost.exe.tmp" "$B/rhost.exe"
echo "built $B/rhost.exe"
