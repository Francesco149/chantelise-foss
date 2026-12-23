#!/usr/bin/env bash
# screens.sh OUT ["ours orig"]: screen.py in every screen mode, one run at a time: window and full screen, the four `screen` sizes. The product's full
# screen is a window over the monitor, so it gets X servers of other sizes than the game's (1920x1080, and 800x600 under a 1024x768 game); the original
# takes a display mode, so its full screen gets a server of the game's size.
set -uo pipefail
[ $# -ge 1 ] || { sed -n '2,4p' "$0"; exit 2; }
here=$(dirname "$(realpath "$0")"); out=$(realpath -m "$1")
save=$(ls "${CHF_EPHE:-/mnt/ephemeral/chantelise-foss}"/saves/2fd5*.dat)
res=(640x480 800x600 1024x768 1280x960)
one() { # name who xscreen winmode screen
    PLAY_XSCREEN=$3 PLAY_INI="winmode=$4,screen=$5" PLAY_SAVE=$save "$here/run.sh" "$2" 170 "$out/$1" screen.py >/dev/null 2>&1
    local rc=$?; echo "== $1 (X server $3) rc=$rc"; grep -E '^(screen|keys)' "$out/$1/play.txt" | sed "s/.Position:., .*Geometry:., /geom /"
    grep -E 'RESULT|FATAL' "$out/$1/chantelise-standalone.log" 2>/dev/null
}
for who in ${2:-ours}; do
    for s in 0 1 2 3; do
        one "$who-win-$s" "$who" 1280x1024 1 "$s"
        if [ "$who" = ours ]; then one "$who-full-$s" "$who" 1920x1080 0 "$s"; else one "$who-full-$s" "$who" "${res[$s]}" 0 "$s"; fi
    done
    [ "$who" != ours ] || one ours-full-2-small "$who" 800x600 0 2
done
echo screens.sh: done
