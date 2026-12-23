#!/usr/bin/env bash
# run.sh ours|orig SECONDS OUT SCRIPT [ARG..]: the product or the original in a copy of the game folder, its own X server (with openbox) and wine
# prefix, no sound, under a 2000 MB cap; played by keys.py SCRIPT (its usage). Logs, screenshots and the program's exit code go to OUT.
# env: CHF_EPHE ($CHF_EPHE/product: game/ and prefix/), PLAY_SLOT (N: a game folder and prefix of its own, slots/N, made if missing: runs side by side
#      need one each), PLAY_GAME, PLAY_PREFIX, PLAY_SAVE (copied to game/save.dat first), PLAY_INI ("screen=3,winmode=0",
#      for this run), PLAY_XSCREEN (the X server's only mode, 1280x1024: full screen needs the game's own, 640x480 800x600 1024x768 1280x960),
#      PLAY_EXE (ours: the exe to copy in), PLAY_WM (openbox; "none": no window manager), PLAY_ARGS (more arguments for the program)
set -euo pipefail
[ $# -ge 4 ] || { sed -n '2,7p' "$0"; exit 2; }
here=$(dirname "$(realpath "$0")"); root=$(realpath "$here/../../..")
which=$1; secs=$2; out=$(realpath -m "$3"); shift 3
P=${CHF_EPHE:-/mnt/ephemeral/chantelise-foss}/product
game=${PLAY_GAME:-$P/game}
prefix=${PLAY_PREFIX:-$P/prefix}
if [ -n "${PLAY_SLOT:-}" ]; then
    game=$P/slots/$PLAY_SLOT/game prefix=$P/slots/$PLAY_SLOT/prefix
    if [ ! -d "$game" ]; then   # links to the big read-only files; what the game writes is its own
        mkdir -p "$game"
        for f in "$P"/game/*; do
            case ${f##*/} in save.dat | chantelise-foss | chantelise-standalone.exe) ;; chante.ini) cp "$f" "$game/" ;; *) ln -s "$(realpath "$f")" "$game/" ;; esac
        done
    fi
    [ -d "$prefix" ] || cp -a "$P/prefix" "$prefix"
fi
if [ -f "$1" ]; then set -- "$(realpath "$1")" "${@:2}"; elif [ -f "$here/$1" ]; then set -- "$here/$1" "${@:2}"; fi   # the script: we change directory below
mkdir -p "$out"
[ -f "$P/asound.conf" ] || printf 'pcm.!default { type null }\nctl.!default { type hw card 0 }\n' >"$P/asound.conf"
export ALSA_CONFIG_PATH=$P/asound.conf WINEPREFIX=$prefix WINEDEBUG=${WINEDEBUG:--all} DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent \
       PULSE_SERVER=unix:/nonexistent CAP_SLICE=chf.slice
wm=${PLAY_WM:-$(nix build --no-link --print-out-paths nixpkgs#openbox)/bin/openbox}
[ -z "${PLAY_SAVE:-}" ] || install -m 644 "$PLAY_SAVE" "$game/save.dat"
if [ -n "${PLAY_INI:-}" ]; then
    cp "$game/chante.ini" "$out/chante.ini.before"
    trap 'cp "$out/chante.ini.before" "$game/chante.ini"' EXIT
    IFS=, read -ra kv <<<"$PLAY_INI"
    for p in "${kv[@]}"; do
        if grep -q "^${p%%=*}=" "$game/chante.ini"; then sed -i "s/^${p%%=*}=.*/$p\r/" "$game/chante.ini"; else sed -i "s/^\[setup\].*/&\n$p\r/" "$game/chante.ini"; fi
    done
fi
case $which in
ours) install -m 755 "${PLAY_EXE:-$root/build/rhost/chantelise-standalone.exe}" "$game/chantelise-standalone.exe"
      # shellcheck disable=SC2086
      cmd=(wine chantelise-standalone.exe --run "Z:${out//\//\\}" --log-every 600 ${PLAY_ARGS:-}) ;;
orig) cmd=(wine chantelise.unpacked.exe) ;;
*) echo "run.sh: ours or orig, not $which" >&2; exit 2 ;;
esac
margs=(); [ "$wm" = none ] || margs=(--wm "$wm")
# runs side by side get a display number each: two `xvfb-run -a` started together can end up on one X server, one game typing into the other's window
display=(-a); [ -z "${PLAY_SLOT:-}" ] || display=(-n $((200 + PLAY_SLOT)))
cd "$game"
rc=0
nice /opt/src/nix-lab/utils/cap-run.sh -m 2000 timeout -k 10 "$secs" xvfb-run "${display[@]}" -s "-screen 0 ${PLAY_XSCREEN:-1280x1024}x24" \
    python3 "$here/keys.py" --out "$out" "${margs[@]}" "$@" -- "${cmd[@]}" >"$out/play.txt" 2>&1 || rc=$?
wineserver -w & w=$!; sleep 6; if kill -0 $w 2>/dev/null; then wineserver -k || true; fi; wait $w 2>/dev/null || true
cp "$game/save.dat" "$out/save.after.dat" 2>/dev/null || true
echo "run.sh: $which rc=$rc" >>"$out/play.txt"
exit $rc
