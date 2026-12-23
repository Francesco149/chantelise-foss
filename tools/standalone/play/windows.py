#!/usr/bin/env python3
"""windows.py: the product on the Windows box's desktop (the owner's: ask before), through rhost's queue runner. windows.ps1 does the watching.

  windows.py setup                         C:\\chf-product: a copy of the Steam folder without its save.dat and chante.ini, the unpacked exe (the Steam one wants Steam), ours, our chante.ini, a silent save
  windows.py run NAME [--seconds N] [--keys 'SEC KEY HOLD;..'] [--args '..'] [--exe chantelise.unpacked.exe] [--ini k=v ..] [--save DIGEST]
KEYS: return esc arrows letters lshift; shot:NAME, min, back, close. Results: $CHF_EPHE/product/win/NAME"""
import argparse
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
            f.write(text_or_path if isinstance(text_or_path, bytes) else text_or_path.replace("\n", "\r\n").encode())
        rhost.scp(f.name, f"{rhost.WIN}:{dst}")
        os.unlink(f.name)
    else:
        rhost.scp(text_or_path, f"{rhost.WIN}:{dst}")


def ps(script):
    """a script file, never code through a pipe"""
    name = f"{int(time.time() * 1000)}.ps1"
    rhost.ssh_win(f"New-Item -ItemType Directory -Force {W}\\run | Out-Null; exit 0")
    put(script, f"C:/chf-product/run/{name}", text=True)
    out = rhost.ssh_win(f"powershell -NoProfile -ExecutionPolicy Bypass -File {W}\\run\\{name}; $c = $LASTEXITCODE; Remove-Item {W}\\run\\{name}; exit $c")
    return out


def silent_save(digest):
    if digest:
        b = bytearray(open(os.path.join(EPHE, "saves", digest + ".dat"), "rb").read())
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


def exe():
    p = os.path.join(ROOT, "build", "rhost", "chantelise-standalone.exe")
    rhost.scp(p, f"{rhost.WIN}:C:/chf-product/game/chantelise-standalone.exe")
    rhost.scp(os.path.join(HERE, "windows.ps1"), f"{rhost.WIN}:C:/chf-product/windows.ps1")


def run(a):
    exe()
    put(ini(a.ini), "C:/chf-product/game/chante.ini", text=True)
    put(silent_save(a.save), "C:/chf-product/game/save.dat", text=True)
    q = lambda s: "'" + s.replace("'", "''") + "'"
    job = f"chf-{time.strftime('%m%d-%H%M%S')}-{a.name}"
    put(f"& {W}\\windows.ps1 -Exe {q(a.exe)} -ExeArgs {q(a.args)} -Keys {q(a.keys)} -Seconds {a.seconds} -Out {q(W + chr(92) + 'run' + chr(92) + a.name)}{' -Focus' if a.keys else ''}\n",
        f"C:/chf-product/run/{job}.ps1", text=True)
    print(rhost.win_job(job, f"{W}\\run\\{job}.ps1"))
    d = os.path.join(DEST, a.name)
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(DEST, exist_ok=True)
    rhost.scp(f"{rhost.WIN}:C:/chf-product/run/{a.name}", DEST, recursive=True)
    rhost.scp(f"{rhost.WIN}:C:/chf-product/game/save.dat", os.path.join(d, "save.after.dat"))
    print(d + ": " + " ".join(sorted(os.listdir(d))))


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
if __name__ == "__main__":
    a = ap.parse_args()
    setup() if a.cmd == "setup" else run(a)
