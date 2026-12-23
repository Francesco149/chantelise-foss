#!/usr/bin/env bash
# folders.sh OUT [EXE]: the product started from folders with names the system's code page cannot hold (wine's here is 1252), by every way it can be told
# where the game is; and where no game is. Each case runs some seconds under its own X server, without sound. Good: "ok" on every line, exit 0.
# A folder like that is what the ANSI calls lose: the first releases of a program that uses them do not start there.
set -euo pipefail
[ $# -ge 1 ] || { sed -n '2,4p' "$0"; exit 2; }
root=$(realpath "$(dirname "$(realpath "$0")")/../../.."); out=$(realpath -m "$1"); exe=$(realpath "${2:-$root/build/rhost/chantelise-standalone.exe}")
P=${CHF_EPHE:-/mnt/ephemeral/chantelise-foss}/product; T=$P/slots/folders
export ALSA_CONFIG_PATH=$P/asound.conf WINEPREFIX=$T/prefix WINEDEBUG=-all DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent PULSE_SERVER=unix:/nonexistent CAP_SLICE=chf.slice
mkdir -p "$out" "$T"; [ -d "$WINEPREFIX" ] || cp -a "$P/prefix" "$WINEPREFIX"
folder() {   # the game's files as links, what it writes its own, no save
    rm -rf "${T:?}/$1"; mkdir -p "$T/$1"
    for f in "$P"/game/*; do case ${f##*/} in save.dat | chantelise-foss | chantelise-standalone.exe) ;; chante.ini) cp "$f" "$T/$1/" ;; *) ln -s "$(realpath "$f")" "$T/$1/" ;; esac; done
}
bad=0
# case NAME DIR EXE WANT LOG [ARG..]: WANT = the end of the log's last line; LOG = where the log must be (a glob under T)
run() {
    local name=$1 dir=$2 prog=$3 want=$4 log=$5 rc=0 last; shift 5
    find "$T" -name chantelise-standalone.log -not -path "*/dosdevices/*" -delete
    (cd "$dir" && nice /opt/src/nix-lab/utils/cap-run.sh -m 2000 timeout -k 5 40 xvfb-run -a -s "-screen 0 1280x1024x24" bash -c '
        out=$1; shift; "$@" & p=$!; for ((i = 0; i < 40; i++)); do sleep 0.5; kill -0 $p 2>/dev/null || break; done
        if kill -0 $p 2>/dev/null; then import -window root "$out" 2>/dev/null || true; wineserver -k; fi; wait $p' _ "$out/$name.png" wine "$prog" "$@") >"$out/$name.txt" 2>&1 || rc=$?
    wineserver -k 2>/dev/null || true
    mapfile -t logs < <(find "$T" -name chantelise-standalone.log -not -path "*/dosdevices/*")
    last=; [ ${#logs[@]} = 0 ] || { cp "${logs[0]}" "$out/$name.log"; last=$(tr -d '\r' <"${logs[0]}" | grep '^RESULT' | tail -n 1); }
    # shellcheck disable=SC2053
    if [ ${#logs[@]} = 1 ] && [[ ${logs[0]#"$T/"} == $log ]] && [[ $last == *"$want"* ]]; then echo "ok   $name (exit $rc) $last"
    else echo "BAD  $name (exit $rc): ${logs[*]:-no log}: ${last:-no result} (wanted: $want in $log)"; bad=1; fi
}
JP='ゲーム ソ表'; FR='Jeux à part'; END='status=ok'; NO='status=refused'
for d in "$JP" "$FR" plain; do folder "$d"; done
rm -rf "$T/away" "$T/遊び" "$T/chantelise-foss"; mkdir -p "$T/away" "$T/遊び"
for d in "$JP" "$FR" plain away 遊び; do cp "$exe" "$T/$d/chantelise-standalone.exe"; done
w() { printf 'Z:%s' "$T/$1" | tr / '\\'; }
run beside-plain "$T/plain" chantelise-standalone.exe "$END" 'plain/chantelise-foss/*' --frames 240
run beside-accent "$T/$FR" chantelise-standalone.exe "$END" "$FR/chantelise-foss/*" --frames 240
run beside-kana "$T/$JP" chantelise-standalone.exe "$END" "$JP/chantelise-foss/*" --frames 240
run argument "$T/away" chantelise-standalone.exe "$END" "$JP/chantelise-foss/*" "$(w "$JP")" --frames 240
run argument-relative "$T/away" chantelise-standalone.exe "$END" "$JP/chantelise-foss/*" "..\\$JP\\chantelise.exe" --frames 240
printf 'exe=%s\\chantelise.exe\r\n' "$(w "$JP")" >"$T/遊び/chantelise-standalone.ini"
run ini-utf8 "$T/遊び" chantelise-standalone.exe "$END" "$JP/chantelise-foss/*" --frames 240
printf '\xef\xbb\xbfexe=..\\%s\r\n' "$JP" >"$T/遊び/chantelise-standalone.ini"
run ini-bom-relative "$T/遊び" chantelise-standalone.exe "$END" "$JP/chantelise-foss/*" --frames 240
printf 'exe=%s\r\n' "$(w "$FR")" | iconv -f utf-8 -t cp1252 >"$T/遊び/chantelise-standalone.ini"
run ini-codepage "$T/遊び" chantelise-standalone.exe "$END" "$FR/chantelise-foss/*" --frames 240
rm "$T/遊び/chantelise-standalone.ini"
run no-game "$T/遊び" chantelise-standalone.exe "$NO" 'prefix/*/AppData/Local/chantelise-foss/*' --frames 240
run wrong-path "$T/away" chantelise-standalone.exe "$NO" 'prefix/*/AppData/Local/chantelise-foss/*' "$(w ない)" --frames 240
left=$(find "$T" -maxdepth 2 -name chantelise-foss -printf '%P\n' | grep -vxF -e "$JP/chantelise-foss" -e "$FR/chantelise-foss" -e plain/chantelise-foss || true)
[ -z "$left" ] || { echo "BAD  folders left where no game is: $left"; bad=1; }
exit $bad
