#!/usr/bin/env bash
# par.sh N OUT JOBS: many runs, N side by side (each lane a game folder and prefix of its own, PLAY_SLOT). JOBS: lines "NAME ours|orig SECONDS SAVE
# SCRIPT [ARG..]" (SAVE: a save.dat, or - to leave the lane's). Each run's files in OUT/NAME; a line per run as it ends.
set -euo pipefail
[ $# -eq 3 ] || { sed -n '2,3p' "$0"; exit 2; }
here=$(dirname "$(realpath "$0")"); export here out; out=$(realpath -m "$2")
mkdir -p "$out"
one() {
    read -r name who secs save script rest <<<"$1"
    [ "$save" = - ] && save=
    case $script in */*) ;; *) script=$here/$script ;; esac
    sleep "0.$((PLAY_SLOT * 7))"   # xvfb-run -a: two that start at once can pick one display
    rc=0
    # shellcheck disable=SC2086
    PLAY_SAVE=$save "$here/run.sh" "$who" "$secs" "$out/$name" "$script" $rest >/dev/null 2>&1 || rc=$?
    echo "== $name rc=$rc $(grep -E '^(HANG|keys: FAIL)' "$out/$name/play.txt" 2>/dev/null | head -2 | cut -c1-200 | tr '\n' ' ')"
}
export -f one
grep -v '^\s*\(#\|$\)' "$3" | xargs -d '\n' -P "$1" --process-slot-var=PLAY_SLOT -I{} bash -c 'one "$1"' _ {}
echo par.sh: done
