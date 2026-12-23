#!/usr/bin/env python3
"""windows.py: the product on the Windows box's desktop (the owner's: ask before), through rhost's queue runner. windows.ps1 does the watching.

  windows.py setup                         C:\\chf-product: a copy of the Steam folder without its save.dat and chante.ini, the unpacked exe (the Steam one wants Steam), ours, our chante.ini, a silent save
  windows.py run NAME [--seconds N] [--keys 'SEC KEY HOLD;..' | --steps 'STEP;..'] [--args '..'] [--exe chantelise.unpacked.exe] [--ini k=v ..] [--save DIGEST|FILE]
                      [--game 'C:\\chf-product\\run\\copy'] [--keep-save] [--keep-ini] [--compat 16BITCOLOR] [--norun]
  windows.py ps FILE.ps1 | clean
KEYS: return esc arrows letters lshift; shot:NAME, min, back, close. Results: $CHF_EPHE/product/win/NAME
STEPS (windows.ps1 Step; they wait for what the game's memory says): title, load SLOT, choose SLOT (no wait), events, walk X Z [TOL] [leave], shop, south, pause save|title|world|resume, pause-open, resume,
  world PLACE [ROW], tour MINUTES, wait scene=1&settled=1 [S], tap KEY [HOLD], hold KEY S, sleep S, ticks N, frames S, shot NAME, info, stat TAG, mixer, mode, min, back, cover, uncover,
  menu, command ID, rect, move X Y, size W H, maximize, restore, twin, twin-quit, close, answer, quit
A run is REFUSED (exit 3) while somebody is at the machine (input not ours in the last 120 s) or a recorder runs: wait ten minutes, try again."""
import argparse
import hashlib
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(ROOT, "tools", "rhost"))
import rhost   # noqa: E402

W, EPHE = "C:\\chf-product", os.environ.get("CHF_EPHE", "/mnt/ephemeral/chantelise-foss")
STEAM = "C:\\Program Files (x86)\\Steam\\steamapps\\common\\Chantelise"
DEST = os.path.join(EPHE, "product", "win")


def put(text_or_path, dst, text=False):
    if text:
        with tempfile.NamedTemporaryFile("wb", suffix=".tmp", delete=False) as f:
            f.write(text_or_path if isinstance(text_or_path, bytes) else text_or_path.replace("\n", "\r\n").encode("utf-8-sig" if dst.endswith(".ps1") else "utf-8"))
        rhost.scp(f.name, f"{rhost.WIN}:{dst}")
        os.unlink(f.name)
    else:
        rhost.scp(text_or_path, f"{rhost.WIN}:{dst}")


def ps(script):
    """a script file, never code through a pipe"""
    name = f"{int(time.time() * 1000)}.ps1"
    rhost.ssh_win(f"New-Item -ItemType Directory -Force {W}\\run | Out-Null; exit 0")
    put("[Console]::OutputEncoding = New-Object Text.UTF8Encoding $false\n" + script, f"C:/chf-product/run/{name}", text=True)     # a path with é comes back over ssh
    out = rhost.ssh_win(f"powershell -NoProfile -ExecutionPolicy Bypass -File {W}\\run\\{name}; $c = $LASTEXITCODE; Remove-Item {W}\\run\\{name}; exit $c")
    return out


def silent_save(digest):
    if digest:
        b = bytearray(open(digest if os.path.exists(digest) else os.path.join(EPHE, "saves", digest + ".dat"), "rb").read())
    else:
        b = bytearray(0xc820)
        struct.pack_into("<6I", b, 0xc804, 0x341843a9, 9, 9, 9, 0, 1)
    assert len(b) == 0xc820 and struct.unpack_from("<I", b, 0xc804)[0] == 0x341843a9
    struct.pack_into("<3I", b, 0xc804 + 4, 0, 0, 0)                      # docs/formats/save-dat.md "Settings": effects, music, voices
    return bytes(b)


def ini(changes):
    t = open(os.path.join(ROOT, "tools", "rhost", "chante.ini"), encoding="latin-1").read().replace("\r\n", "\n")
    for c in changes:
        k, v = c.split("=")
        t, n = re.subn(rf"(?m)^{re.escape(k)}=.*$", f"{k}={v}", t)
        if n == 0:                                                       # winx, winy: the game writes them itself
            t, n = re.subn(r"(?m)^\[setup\]\n", f"[setup]\n{k}={v}\n", t)
        if n != 1:
            raise SystemExit(f"chante.ini: {n} lines {k}=")
    return t


def setup():
    rhost.win_disk_guard()
    print(ps(f"""$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force {W}\\game, {W}\\run | Out-Null
robocopy '{STEAM}' {W}\\game /E /XF save.dat chante.ini *.log /XD chantelise-foss /NFL /NDL /NJH /NP | Select-Object -Last 8
(Get-FileHash {W}\\game\\chantelise.exe).Hash
exit 0
"""))
    rhost.scp(os.path.join(EPHE, "game", "chantelise.unpacked.exe"), f"{rhost.WIN}:C:/chf-product/game/chantelise.unpacked.exe")
    exe()


def exe(force=True):
    """ours and the watcher, when they changed since the last time"""
    ours = os.environ.get("CHF_PRODUCT_EXE") or os.path.join(ROOT, "build", "rhost", "chantelise-standalone.exe")     # another build: its path here
    for p, dst in ((ours, "C:/chf-product/game/chantelise-standalone.exe"),
                   (os.path.join(HERE, "windows.ps1"), "C:/chf-product/windows.ps1")):
        h, mark = hashlib.sha256(open(p, "rb").read()).hexdigest(), os.path.join(DEST, ".sent-" + os.path.basename(p))
        if force or not os.path.exists(mark) or open(mark).read() != h:
            rhost.scp(p, f"{rhost.WIN}:{dst}")
            os.makedirs(DEST, exist_ok=True)
            open(mark, "w").write(h)


def run(a):
    exe(force=False)
    game = a.game or f"{W}\\game"
    fwd = game.replace("\\", "/")
    if not a.keep_ini:
        put(ini(a.ini), f"{fwd}/chante.ini", text=True)
    if not a.keep_save:
        put(silent_save(a.save), f"{fwd}/save.dat", text=True)
    q = lambda s: "'" + s.replace("'", "''") + "'"
    job = f"chf-{time.strftime('%m%d-%H%M%S')}-{a.name}"
    extra = " -Focus" if a.keys else ""
    if a.steps:
        put("\n".join(x.strip() for x in a.steps.split(";") if x.strip()) + "\n", f"C:/chf-product/run/{job}.steps", text=True)
        extra = f" -Steps {q(W + chr(92) + 'run' + chr(92) + job + '.steps')} -Sample {a.sample}"
    put(f"& {W}\\windows.ps1 -Exe {q(a.exe)} -ExeArgs {q(a.args)} -Keys {q(a.keys)} -Seconds {a.seconds} -Compat {q(a.compat)}{' -NoRun' if a.norun else ''} -GameDir {q(game)} -Out {q(W + chr(92) + 'run' + chr(92) + a.name)}{extra} | Out-Null\n",      # what it says is in watch.txt, and the queue's channel is not UTF-8
        f"C:/chf-product/run/{job}.ps1", text=True)
    out = rhost.win_job(job, f"{W}\\run\\{job}.ps1").strip()
    if out:
        print(out)
    d = os.path.join(DEST, a.name)
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(DEST, exist_ok=True)
    rhost.scp(f"{rhost.WIN}:C:/chf-product/run/{a.name}", DEST, recursive=True)
    ps(f"Remove-Item {W}\\run\\{job}.* -ErrorAction SilentlyContinue; Remove-Item -Recurse -Force {W}\\run\\{a.name}; exit 0\n")
    print(d + ": " + " ".join(sorted(os.listdir(d))))
    watch = os.path.join(d, "watch.txt")
    text = open(watch, encoding="utf-8", errors="replace").read() if os.path.exists(watch) else ""
    print(text.rstrip())
    if "REFUSED" in text or "ABORT" in text:
        sys.exit(3)
    if "STEP FAILED" in text:
        sys.exit(1)


ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
sp = ap.add_subparsers(dest="cmd", required=True)
sp.add_parser("setup")
p = sp.add_parser("run")
p.add_argument("name")
p.add_argument("--seconds", type=int, default=60)
p.add_argument("--keys", default="")
p.add_argument("--args", default="")
p.add_argument("--exe", default="chantelise-standalone.exe")
p.add_argument("--ini", nargs="*", default=[])
p.add_argument("--save")
p.add_argument("--steps", default="")
p.add_argument("--game", default="")
p.add_argument("--sample", type=int, default=5)
p.add_argument("--compat", default="")                 # e.g. 16BITCOLOR, "reduced colour mode": the game's full screen is 16 bits
p.add_argument("--norun", action="store_true")         # no --run: the program chooses where its log goes
p.add_argument("--keep-save", action="store_true")
p.add_argument("--keep-ini", action="store_true")
p = sp.add_parser("ps")
p.add_argument("file")
sp.add_parser("clean")
if __name__ == "__main__":
    a = ap.parse_args()
    if a.cmd == "setup":
        setup()
    elif a.cmd == "ps":
        print(ps(open(a.file, encoding="utf-8").read()))
    elif a.cmd == "clean":
        print(ps(f"Get-ChildItem {W}\\run -Force | Where-Object {{ $_.Extension -ne '.ps1' -or $_.Name -notmatch '^\\d+\\.ps1$' }} | Remove-Item -Recurse -Force; exit 0\n"))
    else:
        run(a)
