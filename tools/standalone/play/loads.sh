#!/usr/bin/env bash
# loads.sh OUT "ours orig" SESSIONS CYCLES [N]: many loads through real play: SESSIONS starts of each program, CYCLES rounds each of loads.py over every
# save in $CHF_EPHE/saves, N programs side by side (default 1). Then: summary.py OUT/*
set -euo pipefail
[ $# -ge 4 ] || { sed -n '2,3p' "$0"; exit 2; }
here=$(dirname "$(realpath "$0")"); out=$(realpath -m "$1"); mkdir -p "$out"
saves=("${CHF_EPHE:-/mnt/ephemeral/chantelise-foss}"/saves/*.dat)
for ((k = 0; k < $3; k++)); do
    for who in $2; do
        printf '%s-s%02d %s %d %s loads.py %d %d %s\n' "$who" "$k" "$who" $((60 + $4 * 120)) "${saves[0]}" $((k * $4)) "$4" "${saves[*]}"
    done
done >"$out/jobs.txt"
"$here/par.sh" "${5:-1}" "$out" "$out/jobs.txt"
