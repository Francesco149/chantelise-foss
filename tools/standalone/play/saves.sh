#!/usr/bin/env bash
# saves.sh OUT [SAVE..]: each save both ways (default $CHF_EPHE/saves/*.dat). ours loads S, saves -> A; orig loads S, saves -> C; orig loads A, saves -> B;
# ours loads B. Prints savecmp.py for S:A, A:C (the same act by each), A:B. Screenshots per run in OUT/<save>/<step>/.
set -uo pipefail
[ $# -ge 1 ] || { sed -n '2,3p' "$0"; exit 2; }
here=$(dirname "$(realpath "$0")"); out=$1; shift
[ $# -ge 1 ] || set -- "${CHF_EPHE:-/mnt/ephemeral/chantelise-foss}"/saves/*.dat
run() { # step who save [save]
    PLAY_SAVE=$3 "$here/run.sh" "$2" 180 "$d/$1" "$here/resave.py" ${4:-} >/dev/null 2>&1
    rc=$?; echo "$n $1 $2: rc=$rc $(grep -E '^(resave|keys):' "$d/$1/play.txt" | tr '\n' ' ')"
}
for s in "$@"; do
    n=$(basename "$s" .dat); d=$out/$n; mkdir -p "$d"
    run 1-ours ours "$s" save;                cp "$d/1-ours/save.after.dat" "$d/A.dat"
    run 2-orig-from-S orig "$s" save;         cp "$d/2-orig-from-S/save.after.dat" "$d/C.dat"
    run 3-orig-from-A orig "$d/A.dat" save;   cp "$d/3-orig-from-A/save.after.dat" "$d/B.dat"
    run 4-ours-from-B ours "$d/B.dat"
    cmp -s "$d/B.dat" "$d/4-ours-from-B/save.after.dat" && echo "$n 4: loading wrote nothing" || echo "$n 4: the file changed without a save"
    for p in "S $s A" "A $d/A.dat C" "A $d/A.dat B"; do
        read -r x xf y <<<"$p"; echo "== $n $x vs $y"; python3 "$here/savecmp.py" "$xf" "$d/$y.dat"
    done
done
echo saves.sh: done
