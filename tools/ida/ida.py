#!/usr/bin/env python3
"""ida.py — drive headless IDA 9.x on the Windows box (`ssh win`) for Chantelise (+ the Recettear reference).

  python3 tools/ida/ida.py export [EDITION ...] [--kb] [--noasm] [--fresh]   # analyse/re-export, fetch
  python3 tools/ida/ida.py fetch  [EDITION ...]                              # re-fetch outputs only
  python3 tools/ida/ida.py status

EDITIONs (default: steam): steam = chantelise.unpacked.exe (the port target; tools/setup/unsteamstub21.py
output), recet = recettear.unpacked.exe (REFERENCE only: the sibling EGS engine, exported with the same
exporter so tools/xgame/crosswalk.py can match functions by fingerprint).
The exes are staged from maximus ($CHF_GAME, openrecet's staged_retail), checked by sha256.
Windows layout: C:\\chf-ida\\<ed>\\<exe> (+ the cached .i64 next to it), outputs
C:\\chf-ida\\out\\<ed>\\ → fetched to $CHF_EPHE/decompiled-ida/<ed>/ (derived from the
user's binary: never commit). Separate from openrecet's C:\\orc-ida, OpenSummoners' C:\\oss-ida and
DioramaEngine's C:\\de-ida (own dirs, own DBs), so all can run at once.
--kb builds tools/ida/gen_knowledge.py's pack and applies it (names/comments) before export.
"""
import argparse, os, subprocess, sys, concurrent.futures as cf

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
EPHE = os.environ.get("CHF_EPHE", "/mnt/ephemeral/chantelise-foss")
GAME = os.environ.get("CHF_GAME", os.path.join(EPHE, "game"))
LOCAL = os.environ.get("CHF_IDA_LOCAL", os.path.join(EPHE, "decompiled-ida"))
WIN = r"C:\chf-ida"
EDITIONS = {
    # tag: (exe file name, local source, expected sha256 — docs/reference/vendor-exe.md)
    "steam": ("chantelise.unpacked.exe", os.path.join(GAME, "chantelise.unpacked.exe"),
              "4f531e11c80efbe6bf6b65b74e9ba4e8149aad339350bdf8d23383c903437634"),
    "recet": ("recettear.unpacked.exe", "/mnt/ephemeral/openrecet/staged_retail/recettear.unpacked.exe",
              "ab7d1d952150f3a5a5f1acf0c230d438a6882e5f5be88bb79972d4100ca7c27d"),
}
FILES = ["all_ida.c", "all_ida.asm", "functions_ida.tsv", "data_xrefs.tsv", "strings_ida.tsv",
         "vtables_ida.tsv", "rtti_ida.tsv", "imports_ida.tsv", "fingerprints.jsonl",
         "export_summary.txt", "export_log.txt", "ida.log"]


def ssh(cmd, check=True):
    r = subprocess.run(["ssh", "-o", "BatchMode=yes", "-o", "LogLevel=ERROR", "win", cmd],
                       capture_output=True, text=True)
    if check and r.returncode:
        sys.exit("ssh failed (%d): %s\n%s" % (r.returncode, cmd[:200], (r.stderr or "")[-2000:]))
    return r.stdout


def scp_to(local, remote):
    subprocess.run(["scp", "-q", "-o", "BatchMode=yes", "-o", "LogLevel=ERROR", local,
                    "win:" + remote.replace("\\", "/")], check=True)


def stage(eds):
    ssh(r"New-Item -ItemType Directory -Force C:\chf-ida\out | Out-Null")
    for f in ("chf_ida_export.py", "run_ida.ps1"):
        scp_to(os.path.join(ROOT, "tools/ida", f), WIN + "\\" + f)
    for ed in eds:
        exe, src, sha = EDITIONS[ed]
        dst = "%s\\%s\\%s" % (WIN, ed, exe)
        ssh("New-Item -ItemType Directory -Force '%s\\%s' | Out-Null" % (WIN, ed))
        if "True" not in ssh("Test-Path '%s'" % dst):
            if not os.path.exists(src):
                sys.exit("[%s] %s missing (tools/setup/unsteamstub21.py)" % (ed, src))
            scp_to(src, dst)
        got = ssh("(Get-FileHash '%s').Hash.ToLower()" % dst).strip()
        if got != sha:
            sys.exit("[%s] %s sha256 %s != expected %s (docs/reference/vendor-exe.md)" % (ed, dst, got, sha))


def export_one(ed, kb_win, noasm):
    exe = "%s\\%s\\%s" % (WIN, ed, EDITIONS[ed][0])
    i64 = exe + ".i64"
    inp = i64 if "True" in ssh("Test-Path '%s'" % i64) else exe
    opts = []
    if kb_win:
        opts.append("kb=" + kb_win)
    if noasm:
        opts.append("noasm")
    cmd = "powershell -NoProfile -ExecutionPolicy Bypass -File %s\\run_ida.ps1 -Exe '%s' -Out '%s\\out\\%s'" % (WIN, inp, WIN, ed)
    if opts:
        cmd += " -Opts '%s'" % ";".join(opts)
    return ed, ssh(cmd).strip()


def fetch(ed):
    dst = os.path.join(LOCAL, ed)
    os.makedirs(dst, exist_ok=True)
    src = "win:C:/chf-ida/out/%s/" % ed
    for f in FILES:
        subprocess.run(["scp", "-q", "-o", "BatchMode=yes", "-o", "LogLevel=ERROR", src + f, dst + "/"], check=False)
    s = os.path.join(dst, "export_summary.txt")
    return open(s).read().strip() if os.path.exists(s) else "(no summary)"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("cmd", choices=["export", "fetch", "status"])
    ap.add_argument("editions", nargs="*")
    ap.add_argument("--kb", action="store_true", help="apply tools/ida/gen_knowledge.py's pack first")
    ap.add_argument("--noasm", action="store_true")
    ap.add_argument("--fresh", action="store_true", help="re-analyse from the exe (drop the cached .i64)")
    a = ap.parse_args()
    eds = a.editions or ["steam"]
    for e in eds:
        if e not in EDITIONS:
            sys.exit("unknown edition %s (have: %s)" % (e, ", ".join(EDITIONS)))
    if a.cmd == "status":
        print(ssh(r"Get-ChildItem C:\chf-ida -Recurse -Include *.i64,export_summary.txt | "
                  r"Select FullName,Length,LastWriteTime | ft -AutoSize | Out-String -Width 200"))
        return
    if a.cmd == "export":
        stage(eds)
        kb_win = {}
        if a.kb:
            os.makedirs(LOCAL, exist_ok=True)
            for e in eds:
                kbl = os.path.join(LOCAL, "knowledge.%s.json" % e)
                subprocess.run([sys.executable, os.path.join(ROOT, "tools/ida/gen_knowledge.py"),
                                "-o", kbl, "--edition", e], check=True)  # TODO(phase0): gen_knowledge.py (Recettear crosswalk names as leads)
                kb_win[e] = WIN + "\\knowledge.%s.json" % e
                scp_to(kbl, kb_win[e])
        if a.fresh:
            for e in eds:
                ssh("Remove-Item -ErrorAction SilentlyContinue '%s\\%s\\%s.i64'; exit 0" % (WIN, e, EDITIONS[e][0]))
        with cf.ThreadPoolExecutor(len(eds)) as ex:
            for ed, out in ex.map(lambda e: export_one(e, kb_win.get(e), a.noasm), eds):
                print("[%s] %s" % (ed, out))
    for ed in eds:
        print("[%s] %s" % (ed, fetch(ed)))


if __name__ == "__main__":
    main()
