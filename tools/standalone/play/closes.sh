#!/usr/bin/env bash
# closes.sh OUT ["ours orig"] [REPEAT] [N]: close.py at every moment (and No, and a late answer), then REPEAT (default 10) more at the program's start, in a
# saved game's load and in a stage's load; N side by side (default 1).
set -euo pipefail
[ $# -ge 1 ] || { sed -n '2,3p' "$0"; exit 2; }
here=$(dirname "$(realpath "$0")"); out=$(realpath -m "$1"); mkdir -p "$out"
save=$(ls "${CHF_EPHE:-/mnt/ephemeral/chantelise-foss}"/saves/2fd5*.dat)
job() { echo "$who-$1 $who $2 $save close.py ${3}"; }
for who in ${2:-ours orig}; do
    for m in boot escape slotfade load fadein field pauseblur pausepage pause worldload shopload totitle menuexit; do job "$m" 120 "$m 0.4"; done
    for m in load worldload pause; do job "$m-no" 150 "$m 0.4 no"; done
    for m in load worldload; do job "$m-late" 120 "$m 4"; done
    for ((k = 0; k < ${3:-10}; k++)); do for m in boot load worldload; do job "$m-r$k" 120 "$m 0"; done; done
done >"$out/jobs.txt"
"$here/par.sh" "${4:-1}" "$out" "$out/jobs.txt"
