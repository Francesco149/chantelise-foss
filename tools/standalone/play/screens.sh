#!/usr/bin/env bash
# screens.sh OUT ["ours orig"]: screen.py in every screen mode: window and full screen, the four `screen` sizes, each program, one at a time. Full screen
# gets an X server of the game's size (the original takes that mode), and one case more with a 1280x1024 server (a mode the screen lacks).
set -uo pipefail
[ $# -ge 1 ] || { sed -n '2,3p' "$0"; exit 2; }
here=$(dirname "$(realpath "$0")"); out=$(realpath -m "$1")
save=$(ls "${CHF_EPHE:-/mnt/ephemeral/chantelise-foss}"/saves/2fd5*.dat)
res=(640x480 800x600 1024x768 1280x960)
one() { # name who xscreen winmode screen
    PLAY_XSCREEN=$3 PLAY_INI="winmode=$4,screen=$5" PLAY_SAVE=$save "$here/run.sh" "$2" 170 "$out/$1" screen.py >/dev/null 2>&1
    echo "== $1 rc=$?"; grep -E '^(screen|keys)' "$out/$1/play.txt" | sed "s/.Position:., .*Geometry:., /geom /"
    grep -E 'RESULT|FATAL' "$out/$1/chantelise-standalone.log" 2>/dev/null
}
for who in ${2:-ours orig}; do
    for s in 0 1 2 3; do
        one "$who-win-$s" "$who" 1280x1024 1 "$s"
        one "$who-full-$s" "$who" "${res[$s]}" 0 "$s"
    done
    one "$who-full-nomode" "$who" 1280x1024 0 2
done
echo screens.sh: done
