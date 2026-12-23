#!/usr/bin/env bash
# windows-saves.sh NAME SAVE ACT: one save both ways on the Windows box (windows.py). ACT: the steps between loading slot 1 and the save ("world 0; shop").
# ours loads SAVE, acts, saves -> A; the original loads SAVE, acts, saves -> C; the original loads A, saves -> B; ours loads B and saves nothing.
# Then savecmp.py (the wine soak's) for SAVE:A, A:C (the same act by each), A:B. Exit 3: refused (somebody at the machine): nothing more is run.
set -uo pipefail
[ $# -eq 3 ] || { sed -n '2,4p' "$0"; exit 2; }
here=$(dirname "$(realpath "$0")"); R=${CHF_EPHE:-/mnt/ephemeral/chantelise-foss}/product/win; n=$1; S=$2; act=$3
cmp_py=$here/savecmp.py; [ -f "$cmp_py" ] || cmp_py=$here/../../../../soak/tools/standalone/play/savecmp.py
run() { # step exe save steps
    python3 "$here/windows.py" run "$n-$1" --exe "$2" --seconds 150 --save "$3" --steps "$4" >"$R/$n-$1.out" 2>&1
    rc=$?; echo "== $n-$1: rc=$rc"; grep -E 'loaded:|saved|through|out by|STEP|REFUSED|ABORT|box says|closed|memory|from the world|no frame' "$R/$n-$1/watch.txt" 2>/dev/null || tail -5 "$R/$n-$1.out"
    [ $rc -ne 3 ] || exit 3
}
[ -f "$S" ] || S=${CHF_EPHE:-/mnt/ephemeral/chantelise-foss}/saves/$S.dat
mkdir -p "$R"
O=chantelise-standalone.exe; G=chantelise.unpacked.exe
run 1-ours $O "$S" "title; load 0; events; ticks 30; shot loaded; $act; pause save; quit";  cp "$R/$n-1-ours/save.after.dat" "$R/$n-A.dat"
run 2-orig $G "$S" "title; load 0; events; ticks 30; shot loaded; $act; pause save; quit";  cp "$R/$n-2-orig/save.after.dat" "$R/$n-C.dat"
run 3-orig-from-ours $G "$R/$n-A.dat" "title; load 0; events; ticks 60; info; shot loaded; pause save; quit"; cp "$R/$n-3-orig-from-ours/save.after.dat" "$R/$n-B.dat"
run 4-ours-from-orig $O "$R/$n-B.dat" "title; load 0; events; ticks 60; info; shot loaded; quit"
for p in "SAVE $S A" "A $R/$n-A.dat C" "A $R/$n-A.dat B"; do
    read -r x xf y <<<"$p"; echo "== $n $x vs $y"; python3 "$cmp_py" "$xf" "$R/$n-$y.dat"
done
# the settings' volumes were set to 0 before SAVE went over: the file that ran is SAVE with 12 bytes cleared
