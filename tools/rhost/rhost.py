#!/usr/bin/env python3
"""rhost.py — drive tools/rhost (retail Chantelise inside our process, deterministically).

Forked 2026-12-05 from openrecet's tools/rhost/rhost.py (lean: the port-comparison commands come back
with the port). README.md is the reference.

  python3 tools/rhost/rhost.py build                      # build/rhost/rhost.exe (nix devshell)
  python3 tools/rhost/rhost.py stage                      # Windows: C:\\chf-rhost\\{bin\\<sha12>,game,queue}
  python3 tools/rhost/rhost.py install-runner             # Windows: scheduled task chf-rhost-runner (once)
  python3 tools/rhost/rhost.py run SCEN|boot [--frames N] [--shot-at F,..] [--dump-at F,..|end] [--target win|wine]
  python3 tools/rhost/rhost.py det SCEN|boot [-n 3] [--frames N] [--calibrate] [--target win|wine]
  python3 tools/rhost/rhost.py headless-check SCEN|boot   # Windows: --headless state_sem == real devices
  python3 tools/rhost/rhost.py corpus --bless|--check [--only RE] [--target win|wine] [--headless]   # end state + sem series (+ fb chain on real devices) vs tests/scenarios/S/expected.TARGET[-headless].json
  python3 tools/rhost/rhost.py corpus --check --hybrid|--verify [...]   # the port gates: HYBRID_HOOKS replaced / VERIFY_HOOKS shadowed, vs the pure blessing
  python3 tools/rhost/rhost.py standalone-survey [SCEN..|--only RE] [--target wine --headless]   # the standalone's worklist → $CHF_EPHE/standalone/worklist.tsv
  python3 tools/rhost/rhost.py diff A.rhs B.rhs           # classify two state dumps (rhs.py)
  python3 tools/rhost/rhost.py prune [--hours 12]         # drop old Windows run dirs

`boot` = no trace (no input) from a fresh start; SCEN = tests/scenarios/<SCEN>/trace.jsonl (+ its savefile).
Targets: win (default; the queue runner in the desktop session: D3D needs it) or wine (local, Xvfb;
--headless = rh_dev.c's fake devices, no X). Results: $CHF_EPHE/rhost-runs/<batch>/<run>/ (wine: rhost-wine/runs/).
"""
import argparse
import glob
import datetime
import hashlib
import json
import os
import re
import shlex
import shutil
import signal
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import portreg  # noqa: E402
import rhs  # noqa: E402

EPHE = os.environ.get("CHF_EPHE", "/mnt/ephemeral/chantelise-foss")
GAME = os.environ.get("CHF_GAME", os.path.join(EPHE, "game"))
SCEN = os.path.join(ROOT, "tests", "scenarios")
BUILD = os.path.join(ROOT, "build", "rhost")
LOCAL_RUNS = os.environ.get("RHOST_RUNS", os.path.join(EPHE, "rhost-runs"))
WINE_ROOT = os.environ.get("RHOST_WINE_ROOT", os.path.join(EPHE, "rhost-wine"))
WINE_PREFIX = os.environ.get("RHOST_WINEPREFIX", os.path.join(EPHE, "wineprefix"))
WINE_PREFIX_HL = os.environ.get("RHOST_WINEPREFIX_HL", os.path.join(EPHE, "wineprefix-headless"))
WIN = os.environ.get("RHOST_WIN", "win")
WROOT = "C:\\chf-rhost"
STEAM_GAME = "C:\\Program Files (x86)\\Steam\\steamapps\\common\\Chantelise"
EXE = "chantelise.unpacked.exe"
EXE_SHA = "4f531e11c80efbe6bf6b65b74e9ba4e8149aad339350bdf8d23383c903437634"   # docs/reference/vendor-exe.md
VOLATILE = os.path.join(HERE, "volatile.txt")
INI = os.path.join(HERE, "chante.ini")
WIN_MIN_FREE_GB = float(os.environ.get("RHOST_WIN_MIN_FREE_GB", "30"))
SSH_NOISE = re.compile(r"post-quantum|pq\.html|may need to be upgraded|store now, decrypt later")
SSH_TRANSIENT = re.compile(r"(?i)connection (reset|closed|refused|timed out)|kex_exchange|banner exchange|broken pipe")
PORT_SRC = os.path.join(ROOT, "src")
SRCS = [os.path.join(HERE, f) for f in sorted(os.listdir(HERE)) if f.endswith((".c", ".h", ".sh"))] + \
       [os.path.join(PORT_SRC, f) for f in sorted(os.listdir(PORT_SRC)) if f.endswith((".c", ".h"))] + \
       [os.path.join(HERE, "portreg.py")] + sorted(glob.glob(os.path.join(HERE, "ports", "*.json")))


def sh(cmd, check=True):
    r = subprocess.run(cmd, text=True)
    if check and r.returncode:
        raise SystemExit(f"command failed ({r.returncode}): {cmd}")
    return r


# Never put a timeout on / kill ssh to the Windows box mid-command (orphans sshd): CLAUDE.md "Hosts".
def ssh_win(ps):
    for attempt in range(4):
        r = subprocess.run(["ssh", "-o", "BatchMode=yes", WIN, ps], text=True, capture_output=True)
        err = "\n".join(l for l in r.stderr.splitlines() if not SSH_NOISE.search(l))
        if r.returncode == 255 and SSH_TRANSIENT.search(err) and attempt < 3:
            time.sleep(2 + 3 * attempt)
            continue
        break
    if r.returncode:
        raise SystemExit(f"ssh {WIN} failed ({r.returncode}): {ps[:200]}\n{err}")
    return r.stdout


def scp(src, dst, recursive=False):
    cmd = ["scp", "-q"] + (["-r"] if recursive else []) + [src, dst]
    for attempt in range(4):
        r = subprocess.run(cmd, text=True, capture_output=True)
        if r.returncode and SSH_TRANSIENT.search(r.stderr) and attempt < 3:
            time.sleep(2 + 3 * attempt)
            continue
        break
    if r.returncode:
        raise SystemExit(f"scp failed: {' '.join(cmd)}\n{r.stderr}")


_disk_ok = 0.0


def win_disk_guard():
    """refuse Windows work below WIN_MIN_FREE_GB free on C: (a full C: wedges sshd: openrecet 2026-11-17)"""
    global _disk_ok
    if WIN_MIN_FREE_GB <= 0 or time.time() - _disk_ok < 600:
        return
    out = ssh_win("[math]::Floor((Get-PSDrive C).Free / 1MB)")
    m = re.search(r"^\s*(\d+)\s*$", out, re.M)
    if not m:
        raise SystemExit(f"windows disk guard: could not read C: free space: {out[:200]}")
    gb = int(m.group(1)) / 1024
    if gb < WIN_MIN_FREE_GB:
        raise SystemExit(f"WINDOWS DISK GUARD — refusing: C: has {gb:.1f} GB free, below {WIN_MIN_FREE_GB:g} GB. "
                         "STOP and report to the orchestrator (prune: `rhost.py prune`).")
    _disk_ok = time.time()


def sha12(*paths):
    h = hashlib.sha256()
    for p in paths:
        h.update(open(p, "rb").read())
    return h.hexdigest()[:12]


def bin_dir():
    return f"{WROOT}\\bin\\" + sha12(os.path.join(BUILD, "rhost.exe"))


# ---------------------------------------------------------------- build / stage
def stale():
    exe = os.path.join(BUILD, "rhost.exe")
    return not os.path.exists(exe) or max(os.path.getmtime(p) for p in SRCS) > os.path.getmtime(exe)


def cmd_build(a=None):
    sh(["bash", os.path.join(HERE, "build.sh")])          # it goes into the flake's shell itself
    os.utime(os.path.join(BUILD, "rhost.exe"), None)


def ensure_built():
    if stale():
        cmd_build()


def cmd_stage(a=None):
    ensure_built()
    win_disk_guard()
    bd = bin_dir()
    ssh_win(f"New-Item -ItemType Directory -Force {WROOT}\\runs,{WROOT}\\queue,{WROOT}\\bin | Out-Null; exit 0")
    if "present" not in ssh_win(f"if (Test-Path '{bd}\\rhost.exe') {{ 'present' }}; exit 0"):
        ssh_win(f"New-Item -ItemType Directory -Force '{bd}.up' | Out-Null; exit 0")
        scp(os.path.join(BUILD, "rhost.exe"), f"{WIN}:{bd.replace(chr(92), '/')}.up/rhost.exe")
        ssh_win(f"if (!(Test-Path '{bd}')) {{ Rename-Item '{bd}.up' (Split-Path '{bd}' -Leaf) }} "
                f"else {{ Remove-Item '{bd}.up' -Recurse -Force }}; exit 0")
    # the game: a pristine copy of the Steam install + the unpacked exe (tools/setup/unsteamstub21.py)
    g = f"{WROOT}\\game"
    if "present" not in ssh_win(f"if (Test-Path '{g}\\{EXE}') {{ 'present' }}; exit 0"):
        print(f"stage: copying the Steam install to {g} …")
        ssh_win(f"New-Item -ItemType Directory -Force '{g}' | Out-Null; "
                f"Copy-Item -Recurse -Force '{STEAM_GAME}\\*' '{g}'; exit 0")
        scp(os.path.join(GAME, EXE), f"{WIN}:{g.replace(chr(92), '/')}/{EXE}")
    got = ssh_win(f"(Get-FileHash '{g}\\{EXE}').Hash.ToLower()").strip()
    if got != EXE_SHA:
        raise SystemExit(f"stage: {g}\\{EXE} sha256 {got} != {EXE_SHA}")
    for f in ("runner.ps1", "install-runner.ps1"):
        scp(os.path.join(HERE, "win", f), f"{WIN}:C:/chf-rhost/{f}")
    print("staged", os.path.join(BUILD, "rhost.exe"), "->", bd)


def cmd_install_runner(a):
    cmd_stage()
    print(ssh_win(f"powershell -NoProfile -ExecutionPolicy Bypass -File {WROOT}\\install-runner.ps1"))


def win_job(job_id, ps_path_win):
    """run x.ps1 in the INTERACTIVE session through the queue runner (sshd is session 0: no D3D)"""
    q = WROOT + "\\queue"
    return ssh_win(f"if (!(Get-Content '{q}\\runner.pid' -ErrorAction SilentlyContinue)) {{ 'NO RUNNER: rhost.py install-runner'; exit 1 }}; "
                   f"Copy-Item '{ps_path_win}' '{q}\\{job_id}.tmp'; Move-Item '{q}\\{job_id}.tmp' '{q}\\{job_id}.job.ps1'; "
                   f"while (!(Test-Path '{q}\\{job_id}.done')) {{ Start-Sleep -Milliseconds 200 }}; "
                   f"Get-Content '{q}\\{job_id}.out'; Remove-Item '{q}\\{job_id}.*'")


# ---------------------------------------------------------------- runs
def scen_dir(name):
    return os.path.join(SCEN, name)


def scenario_inputs(name):
    """(trace path | None, save path | None) of a scenario; `boot` = none; {"savefile": "@fresh"} = no save (rd movies)"""
    if name == "boot":
        return None, None
    d = scen_dir(name)
    tr = os.path.join(d, "trace.jsonl")
    if not os.path.exists(tr):
        raise SystemExit(f"no scenario {name} ({tr})")
    save = None
    for line in open(tr):
        m = re.match(r'\s*\{\s*"savefile"\s*:\s*"([^"]+)"', line)
        if m:
            save = None if m.group(1) == "@fresh" else save_ref_path(m.group(1), d)
    return tr, save


SAVES = os.path.join(EPHE, "saves")      # in-game saves by digest (never committed: rd save R keeps one, traces name it save:DIGEST)


def save_ref_path(ref, base):
    """a trace's savefile ref → path: save:DIGEST = $CHF_EPHE/saves/DIGEST.dat (check cold storage if missing), else relative to base"""
    if ref.startswith("save:"):
        p = os.path.join(SAVES, ref[5:] + ".dat")
        if not os.path.exists(p):
            raise SystemExit(f"savefile {ref}: {p} missing (parked on cold? `offload` it back; the save is not in git)")
        return p
    return os.path.normpath(os.path.join(base, ref))


def trace_ini(tr):
    """a trace's {"ini": "section.key=value,..."} op (chante.ini overrides), or None"""
    if not tr or not os.path.exists(tr):
        return None
    for line in open(tr):
        line = line.strip()
        if line.startswith("{") and '"ini"' in line:
            d = json.loads(line)
            if "ini" in d:
                return d["ini"]
        if line.startswith('{"frame"'):
            break
    return None


def ini_text(overrides):
    """rhost's canonical chante.ini with OVERRIDES ("section.key=value,...") applied (a missing key is added)"""
    lines = open(INI).read().splitlines()
    for o in filter(None, (x.strip() for x in (overrides or "").split(","))):
        m = re.fullmatch(r"(\w+)\.(\w+)=(-?\w+)", o)
        if not m:
            raise SystemExit(f"ini override {o!r}: want section.key=value")
        sec, key, val = m.groups()
        cur, at, end = None, None, None
        for i, l in enumerate(lines):
            h = re.fullmatch(r"\[(\w+)\]", l.strip())
            if h:
                if cur == sec and end is None:
                    end = i
                cur = h.group(1)
            elif cur == sec and l.split("=", 1)[0].strip().lower() == key.lower():
                at = i
        if at is not None:
            lines[at] = f"{key}={val}"
        elif cur == sec or end is not None:
            lines.insert(end if end is not None else len(lines), f"{key}={val}")
        else:
            lines += [f"[{sec}]", f"{key}={val}"]
    return "\r\n".join(lines) + "\r\n"


def put_ini(dst_dir, overrides):
    """chante.ini into DST_DIR: the canonical one, or with a trace's overrides"""
    if overrides:
        open(os.path.join(dst_dir, "chante.ini"), "w", newline="").write(ini_text(overrides))
    else:
        shutil.copy(INI, os.path.join(dst_dir, "chante.ini"))


def save_bytes(path):
    if path.endswith(".gz"):
        import gzip
        return gzip.open(path, "rb").read()
    return open(path, "rb").read()


def rhost_args(a, exe_dir, game, run, inputs):
    args = ["--exe", f"{game}\\{EXE}", "--game", game, "--run", run] + inputs
    for opt, val in (("--frames", a.frames), ("--dump-at", a.dump_at), ("--hash-every", a.hash_every),
                     ("--shot-at", a.shot_at), ("--hook", a.hook), ("--seed", a.seed)):
        if val not in (None, "", 0):
            args += [opt, str(val)]
    if not a.show:
        args.append("--quiet")
    if a.headless:
        args.append("--headless")
    if a.extra:
        args += shlex.split(a.extra)
    return args


def new_batch(base, tag):
    stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
    for n in range(1000):
        batch = f"{stamp}-{tag}" if n == 0 else f"{stamp}-{n + 1}-{tag}"
        try:
            os.makedirs(os.path.join(base, batch))
            return batch, os.path.join(base, batch)
        except FileExistsError:
            continue


def volatile_list(trace):
    """the volatile addresses a run masks: the global list (host / system slots) + the scenario's own
    tests/scenarios/<s>/volatile.txt (slots only its play reaches: a calibration never re-blesses the rest)"""
    vs = set()
    paths = [VOLATILE] + ([os.path.join(os.path.dirname(trace), "volatile.txt")] if trace else [])
    for p in paths:
        if os.path.exists(p):
            vs |= {int(l.split()[0], 16) for l in open(p) if l.strip() and not l.startswith("#")}
    return sorted(vs)


def volatile_digest(trace):
    return hashlib.sha256("".join(f"{v:08x}\n" for v in volatile_list(trace)).encode()).hexdigest()[:12]


def prep_run(rdir, trace, save):
    os.makedirs(rdir)
    put_ini(rdir, trace_ini(trace))
    vs = volatile_list(trace)
    if vs:
        with open(os.path.join(rdir, "volatile.txt"), "w") as f:
            f.writelines(f"{v:08x}\n" for v in vs)
    inputs = []
    if save:
        open(os.path.join(rdir, "save.dat"), "wb").write(save_bytes(save))
    if trace:
        shutil.copy(trace, os.path.join(rdir, "trace.jsonl"))
        inputs = ["--trace", "trace.jsonl"]
    if FUNCS_FOR_RUNS[0]:   # the standalone survey: IDA's entries, read from the run dir (--funcs funcs.txt)
        shutil.copy(FUNCS_FOR_RUNS[0], os.path.join(rdir, "funcs.txt"))
    return inputs


def parse_results(lines):
    res, cur = {}, None
    for line in lines:
        if line.startswith("=== "):
            cur = line[4:].strip()
        elif cur and line.startswith("RESULT"):
            res[cur] = dict(kv.split("=", 1) for kv in line.split()[1:] if "=" in kv)
        elif cur and line.strip():
            res.setdefault(cur + "#notes", []).append(line.strip())
    return res


def run_batch_win(a, runs, tag, fetch):
    win_disk_guard()
    cmd_stage()
    batch, bdir = new_batch(LOCAL_RUNS, tag)
    exe = f"{bin_dir()}\\rhost.exe"
    lines = ["$ErrorActionPreference = 'Continue'", f"$J = {max(1, a.jobs)}", "$procs = @()"]
    names = []
    for name, trace, save in runs:
        run_win = f"{WROOT}\\runs\\{batch}\\{name}"
        inputs = prep_run(os.path.join(bdir, name), trace, save)
        inputs = [x if x != "trace.jsonl" else f"{run_win}\\trace.jsonl" for x in inputs]
        args = rhost_args(a, None, f"{WROOT}\\game", run_win, inputs)
        ps_args = ",".join("'" + (f'"{x}"' if " " in x else x).replace("'", "''") + "'" for x in args)
        lines.append("while (@($procs | Where-Object { !$_.HasExited }).Count -ge $J) { Start-Sleep -Milliseconds 100 }")
        lines.append(f"$p = Start-Process -FilePath '{exe}' -ArgumentList @({ps_args}) -NoNewWindow -PassThru "
                     f"-RedirectStandardOutput '{run_win}\\stdout.txt' -RedirectStandardError '{run_win}\\stderr.txt'; "
                     f"$null = $p.Handle; $procs += ,$p")
        names.append((name, run_win))
    lines.append("$procs | ForEach-Object { $_.WaitForExit() }")
    for name, run_win in names:
        lines.append(f"Write-Output '=== {name}'")
        lines.append(f"if (Test-Path '{run_win}\\stdout.txt') {{ Select-String -Path '{run_win}\\stdout.txt' "
                     f"-Pattern 'RESULT|FATAL|DIVERGE|hook-result' | ForEach-Object {{ $_.Line }} }}")
        lines.append(f"if (Test-Path '{run_win}\\stderr.txt') {{ Get-Content '{run_win}\\stderr.txt' -TotalCount 5 }}")
    open(os.path.join(bdir, "go.ps1"), "w").write("\r\n".join(lines) + "\r\n")
    scp(bdir, f"{WIN}:C:/chf-rhost/runs/", recursive=True)
    t0 = time.time()
    out = win_job(batch, f"{WROOT}\\runs\\{batch}\\go.ps1")
    for name, _ in names:
        for f in fetch:
            dst = os.path.join(bdir, name) if "*" in f else os.path.join(bdir, name, f)
            subprocess.run(["scp", "-q", f"{WIN}:C:/chf-rhost/runs/{batch}/{name}/{f}", dst], capture_output=True)
    print(f"[win batch {batch}: {len(runs)} run(s) in {time.time() - t0:.1f}s → {bdir}]")
    return bdir, parse_results(out.splitlines())


def xvfb_cmd():
    """xvfb-run on a display number of our own (flock'd: parallel launches raced onto one display in openrecet)"""
    import fcntl
    os.makedirs("/tmp/chf-xvfb", exist_ok=True)
    for n in range(300, 1000):
        if os.path.exists(f"/tmp/.X{n}-lock"):
            continue
        fd = os.open(f"/tmp/chf-xvfb/{n}", os.O_CREAT | os.O_RDWR, 0o644)
        try:
            fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError:
            os.close(fd)
            continue
        return ["xvfb-run", "-n", str(n), "-s", "-screen 0 1280x1024x24"], fd
    raise RuntimeError("no free X display number in 300..999")


NO_DISK_EVENTS = {"DBUS_SYSTEM_BUS_ADDRESS": "unix:path=/nonexistent"}   # read when the prefix's wineserver starts


def wine_link(prefix):
    """drive_c/chf-rhost -> WINE_ROOT and WINE_ROOT/game -> GAME (the Windows layout, for identical paths)"""
    # 2026-12-19: a USB disk came or went, wine's mount manager took the letter and the link c: was gone: no run started, running ones
    # could not open a file any more. Put back before every run; NO_DISK_EVENTS keeps the mount manager from hearing of disks at all.
    c = os.path.join(prefix, "dosdevices", "c:")
    if os.path.isdir(os.path.dirname(c)) and not (os.path.islink(c) and os.path.realpath(c) == os.path.realpath(os.path.join(prefix, "drive_c"))):
        # missing, or the disk's (2026-12-22: c: led to a USB stick since 12-19: wine's services never came up, every run hung before its first line)
        was = os.readlink(c) if os.path.islink(c) else "missing"
        if os.path.lexists(c): os.remove(c)
        print(f"[{c} was {was}: restored. Runs that were active when it went are void]")
        os.symlink("../drive_c", c)
    for link, target in ((os.path.join(prefix, "drive_c", "chf-rhost"), WINE_ROOT), (os.path.join(WINE_ROOT, "game"), GAME)):
        if os.path.islink(link) and os.readlink(link) == target:
            continue
        if os.path.lexists(link):
            raise SystemExit(f"wine layout: {link} exists and is not a link to {target}")
        os.makedirs(os.path.dirname(link), exist_ok=True)
        os.symlink(target, link)


def wine_stage():
    """build if stale; the build content-addressed in WINE_ROOT/bin/<sha12> (wine sees it as bin_dir()) → local path"""
    ensure_built()
    bdir_bin = os.path.join(WINE_ROOT, "bin", sha12(os.path.join(BUILD, "rhost.exe")))
    os.makedirs(bdir_bin, exist_ok=True)
    exe_l = os.path.join(bdir_bin, "rhost.exe")
    if not os.path.exists(exe_l):
        new = f"{exe_l}.{os.getpid()}.new"   # per process: two corpus runs staging one new binary raced on a shared name (2026-12-19)
        shutil.copy2(os.path.join(BUILD, "rhost.exe"), new)
        os.replace(new, exe_l)
    return exe_l


LIVE = set()   # wine runs in flight: each is its own session, so a signal to rhost.py's group never reaches them


def stop_live(sig, _frame):
    """stopped (tools/job stop, ^C): take the runs down too (2026-12-19: a stopped corpus left 12 wine processes running)"""
    for pid in list(LIVE):
        try:
            os.killpg(pid, 9)
        except OSError:
            pass
    os._exit(128 + sig)


def run_batch_wine(a, runs, tag, fetch):
    import concurrent.futures
    exe_l = wine_stage()
    batch, bdir = new_batch(os.path.join(WINE_ROOT, "runs"), tag)
    print(f"[wine batch {batch}: started → {bdir}]", flush=True)   # tools/port: which directory is this job's
    prefix = WINE_PREFIX_HL if a.headless else WINE_PREFIX
    env = dict(os.environ, WINEPREFIX=prefix, WINEDEBUG="-all", **NO_DISK_EVENTS)
    # retail keeps absolute paths (the ini path, the CRT's _pgmptr): the same C:\chf-rhost\... on every host
    # (Windows: the real dir; wine: drive_c/chf-rhost -> WINE_ROOT, WINE_ROOT/game -> GAME), so they hash equal
    wine_link(prefix)
    z = lambda p: WROOT + p[len(WINE_ROOT):].replace("/", "\\") if p.startswith(WINE_ROOT + "/") else "Z:" + p.replace("/", "\\")

    for sig in (signal.SIGTERM, signal.SIGINT):
        signal.signal(sig, stop_live)

    def one(run):
        name, trace, save = run
        rdir = os.path.join(bdir, name)
        inputs = prep_run(rdir, trace, save)
        inputs = [x if x != "trace.jsonl" else z(os.path.join(rdir, "trace.jsonl")) for x in inputs]
        args = rhost_args(a, None, f"{WROOT}\\game", z(rdir), inputs)
        log = os.path.join(rdir, "rhost.log")
        so = open(os.path.join(rdir, "stdout.txt"), "w")
        xfd = None
        if a.headless:
            henv = {k: v for k, v in env.items() if k not in ("DISPLAY", "WAYLAND_DISPLAY")}
            p = subprocess.Popen(["wine", z(exe_l)] + args, stdout=so, stderr=subprocess.DEVNULL, env=henv,
                                 cwd=rdir, start_new_session=True)
        else:
            xv, xfd = xvfb_cmd()
            p = subprocess.Popen(xv + ["wine", z(exe_l)] + args, stdout=so, stderr=subprocess.DEVNULL, env=env,
                                 cwd=rdir, start_new_session=True)
        LIVE.add(p.pid)
        # a finished run can hang in wine's teardown: the RESULT line is the end (20 s grace, then kill)
        t0, done_at = time.time(), None
        while p.poll() is None:
            time.sleep(1)
            if done_at is None and os.path.exists(log) and "\nRESULT " in open(log, errors="replace").read()[-4096:]:
                done_at = time.time()
            if (done_at and time.time() - done_at > 20) or time.time() - t0 > a.wine_timeout:
                os.killpg(p.pid, 9)
                break
        LIVE.discard(p.pid)
        so.close()
        if xfd is not None:
            os.close(xfd)
        txt = open(log, errors="replace").read() if os.path.exists(log) else ""
        keep = [l for l in txt.splitlines() if re.search(r"^RESULT|FATAL|DIVERGE|hook-result", l)]
        return [f"=== {name}"] + (keep or ["(no RESULT: see rhost.log / stdout.txt)"])

    prune_local()
    t0 = time.time()
    out = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=max(1, a.jobs)) as ex:
        for lines in ex.map(one, runs):
            out += lines
    print(f"[wine batch {batch}: {len(runs)} run(s) in {time.time() - t0:.1f}s → {bdir}]")
    return bdir, parse_results(out)


def createdevice_crash(rdir):
    """host failure, not retail behaviour: the real IDirect3D8::CreateDevice faulted (eip 0) before tick 1.
    Seen on Windows in r0 of the first batch after staging a new binary (rh_pin.c my_CreateDevice)."""
    log = os.path.join(rdir, "rhost.log")
    if not os.path.exists(log):
        return False
    txt = open(log, errors="replace").read()
    m = list(re.finditer(r"pin: CreateDevice\(flags \w+\) (attempt \d+|= \w+)", txt))
    return bool(m) and m[-1].group(1).startswith("attempt") and re.search(r"^exception .*\(f0\)", txt, re.M) is not None


def run_batch(a, runs, tag, fetch=("rhost.log",)):
    fn = run_batch_wine if a.target == "wine" else run_batch_win
    fetch = tuple(fetch) + (() if "rhost.log" in fetch else ("rhost.log",))
    bdir, res = fn(a, runs, tag, fetch)
    for attempt in range(2):
        bad = [r for r in runs if createdevice_crash(os.path.join(bdir, r[0]))]
        if not bad:
            break
        print(f"[infra: CreateDevice crashed at f0 in {', '.join(r[0] for r in bad)}: rerunning them (retry {attempt + 1})]")
        rbdir, rres = fn(a, bad, tag + "-retry", fetch)
        for name, _, _ in bad:
            shutil.rmtree(os.path.join(bdir, name), ignore_errors=True)
            shutil.copytree(os.path.join(rbdir, name), os.path.join(bdir, name))
            for k in (name, name + "#notes"):
                res.pop(k, None)
                if k in rres:
                    res[k] = rres[k]
    return bdir, res


# ---------------------------------------------------------------- helpers for tools/drive (`rd`)
def file_sha12(*paths):
    """sha256[:12] over the files that exist (the live-session binary identity)"""
    return sha12(*[p for p in paths if os.path.exists(p)])


def rhost_stale():
    return stale()


def wine_prefix(headless):
    """the prefix for this kind of run (headless: no X display; a display-less first process decides the desktop
    driver for the whole prefix, so it is separate), made on first use, with the C:\\chf-rhost layout linked"""
    if not headless:
        wine_link(WINE_PREFIX)
        return WINE_PREFIX
    if not os.path.exists(os.path.join(WINE_PREFIX_HL, "system.reg")):
        print(f"[creating the headless wine prefix {WINE_PREFIX_HL} (once)]")
        env = {k: v for k, v in dict(os.environ, WINEPREFIX=WINE_PREFIX_HL, WINEDEBUG="-all", WINEDLLOVERRIDES="mscoree,mshtml=").items()
               if k not in ("DISPLAY", "WAYLAND_DISPLAY")}
        subprocess.run(["wineboot", "-i"], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=600)
        subprocess.run(["wineserver", "-w"], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=600)
    wine_link(WINE_PREFIX_HL)
    return WINE_PREFIX_HL


def ensure_staged():
    """Windows: build if stale, stage the build once per binary (stamp build/rhost/.staged)"""
    ensure_built()
    stamp = os.path.join(BUILD, ".staged")
    bd = bin_dir()
    if not os.path.exists(stamp) or open(stamp).read().strip() != bd:
        cmd_stage()
        open(stamp, "w").write(bd)


def replay_args(**over):
    """options for a plain retail replay through run_batch: no hooks / dumps / shots, off-screen"""
    a = argparse.Namespace(frames=None, dump_at=None, hash_every=None, shot_at=None, hook=None, seed=None, show=False,
                           headless=False, extra=None, jobs=1, wine_timeout=1800,
                           target=os.environ.get("RHOST_TARGET", "win"))
    vars(a).update(over)
    return a


# machine-wide admission for local rhost processes (rd sessions + batches): a process is ~0.5 GB
LOCAL_MAX_PROCS = int(os.environ.get("RHOST_MAX_PROCS", "10"))
LOCAL_MEM_FLOOR_GB = float(os.environ.get("RHOST_MEM_FLOOR_GB", "8"))


def local_rhost_procs():
    n = 0
    for d in os.listdir("/proc"):
        if d.isdigit():
            try:
                c = open(f"/proc/{d}/comm").read().strip()
                n += c == "rhost.exe" or (c.startswith("wine") and c != "wineserver" and
                                          any(x.endswith(b"rhost.exe") for x in open(f"/proc/{d}/cmdline", "rb").read().split(b"\0")))
            except OSError:
                continue
    return n


def mem_avail_gb():
    for l in open("/proc/meminfo"):
        if l.startswith("MemAvailable:"):
            return int(l.split()[1]) / 1048576
    return 0.0


def reap_wine_orphans(min_age=60, verbose=False):
    """SIGKILL wine processes of OUR prefixes whose wineserver is gone (a killpg of a session takes the wineserver, not
    the system processes wineboot started in their own groups: they never exit). A prefix's server is the wineserver whose
    cwd is /tmp/.wine-UID/server-<dev>-<ino> of the prefix dir; MIN_AGE s spares a loader still starting. → pids killed"""
    prefixes = {}
    for pf in (WINE_PREFIX, WINE_PREFIX_HL):
        try:
            st = os.stat(pf)
        except OSError:
            continue
        prefixes[os.path.realpath(pf)] = f"/tmp/.wine-{os.getuid()}/server-{st.st_dev:x}-{st.st_ino:x}"
    if not prefixes:
        return []
    live_servers, cands = set(), []
    hz, uptime = os.sysconf("SC_CLK_TCK"), float(open("/proc/uptime").read().split()[0])
    for d in os.listdir("/proc"):
        if not d.isdigit():
            continue
        try:
            if os.stat(f"/proc/{d}").st_uid != os.getuid():
                continue
            comm = open(f"/proc/{d}/comm").read().strip()
            if comm.endswith("wineserver"):
                live_servers.add(os.readlink(f"/proc/{d}/cwd"))
                continue
            env = open(f"/proc/{d}/environ", "rb").read().split(b"\0")
            wp = next((e[11:].decode(errors="replace") for e in env if e.startswith(b"WINEPREFIX=")), None)
            if not wp or os.path.realpath(wp) not in prefixes:
                continue
            start = int(open(f"/proc/{d}/stat").read().rsplit(")", 1)[1].split()[19]) / hz
            if uptime - start >= min_age:
                cands.append((int(d), os.path.realpath(wp), comm))
        except (OSError, ValueError, IndexError):
            continue
    killed = []
    for pid, wp, comm in cands:
        if prefixes[wp] in live_servers:
            continue
        try:
            os.kill(pid, 9)
            killed.append(pid)
            if verbose:
                print(f"[reap] {pid} {comm} (prefix {wp}: no wineserver)")
        except OSError:
            pass
    return killed


class admit_local:
    """`with admit_local(wait): Popen(..)` — a machine-wide lock while the caller starts ONE rhost process, after waiting
    (up to WAIT s) for a free slot and MemAvailable above the floor; SystemExit when neither comes"""
    def __init__(self, wait=600, what="rhost"):
        self.wait, self.what = wait, what

    def __enter__(self):
        import fcntl
        try:
            reap_wine_orphans()
        except Exception:
            pass
        os.makedirs(WINE_ROOT, exist_ok=True)
        self.f = open(os.path.join(WINE_ROOT, "admit.lock"), "w")
        t0, said = time.time(), False
        while True:
            fcntl.flock(self.f, fcntl.LOCK_EX)
            n, gb = local_rhost_procs(), mem_avail_gb()
            if n < LOCAL_MAX_PROCS and gb >= LOCAL_MEM_FLOOR_GB:
                return self
            fcntl.flock(self.f, fcntl.LOCK_UN)
            if not said:                     # 2026-12-19: a silent wait behind two corpus runs looked like a hang
                said = True
                print(f"[{self.what}: waiting for a slot, up to {self.wait:.0f} s — {n} rhost processes (cap {LOCAL_MAX_PROCS}), {gb:.1f} GB available "
                      f"(floor {LOCAL_MEM_FLOOR_GB:g})]", file=sys.stderr, flush=True)
            if time.time() - t0 >= self.wait:
                self.f.close()
                raise SystemExit(f"{self.what}: not admitted — {n} rhost processes on this box (cap {LOCAL_MAX_PROCS}), {gb:.1f} GB "
                                 f"available (floor {LOCAL_MEM_FLOOR_GB:g}). Stop idle sessions (`./rd ls`, `./rd stop R`) or wait.")
            time.sleep(2)

    def __exit__(self, *exc):
        time.sleep(0.3)             # the new process is in /proc before the next admission counts
        self.f.close()
        return False


KEYS = ("status", "reason", "frame", "rng", "scene", "state_sem", "state_full", "masked", "wall_ms")


def print_results(res, names):
    for n in names:
        r = res.get(n)
        print(f"{n}: " + (" ".join(f"{k}={r[k]}" for k in KEYS if k in r) if r else "NO RESULT"))
        for note in res.get(n + "#notes", [])[:8]:
            print("   ", note)


def cmd_run(a):
    tr, save = scenario_inputs(a.scenario)
    fetch = ("rhost.log", "shot_*.png", "save.dat") + (("state_*.rhs",) if a.dump_at else ())
    bdir, res = run_batch(a, [(a.scenario, tr, save)], "run-" + a.scenario, fetch)
    print_results(res, [a.scenario])
    return 0 if res.get(a.scenario, {}).get("status") == "ok" else 1


def cmd_det(a):
    """N identical runs; their end dumps may differ only in system-pointer / volatile slots"""
    tr, save = scenario_inputs(a.scenario)
    a.dump_at = (a.dump_at + ",end") if a.dump_at else "end"
    if a.scenario == "boot" and not a.frames:
        a.frames = 600
    a.jobs = max(a.jobs, a.n)
    runs = [(f"r{i}", tr, save) for i in range(a.n)]
    bdir, res = run_batch(a, runs, f"det-{a.scenario}", ("rhost.log", "state_end.rhs"))
    print_results(res, [r[0] for r in runs])
    base = os.path.join(bdir, "r0", "state_end.rhs")
    bad, learned = 0, set()
    for i in range(1, a.n):
        other = os.path.join(bdir, f"r{i}", "state_end.rhs")
        if not (os.path.exists(base) and os.path.exists(other)):
            print(f"--- r0 vs r{i}: dump missing"); bad += 1; continue
        print(f"--- r0 vs r{i}")
        rows = rhs.diff(base, other, show=20)
        bad += sum(1 for r in rows if r[3] not in ("ext-ptr(both)", "ext-ptr(stale)", "volatile-addr", "freed"))
        learned |= {r[0] for r in rows if r[3] in ("ext-ptr(both)", "ext-ptr(stale)")}
    sems = {res.get(r[0], {}).get("state_sem") for r in runs}
    ok = not bad and len(sems) == 1 and None not in sems
    print(f"DETERMINISM {'PASS' if ok else 'FAIL'}: {bad} non-pointer differing dwords; "
          f"semantic hashes: {len(sems)} distinct{' ' + next(iter(sems)) if len(sems) == 1 else ''}; "
          f"external-pointer slots seen: {len(learned)}" + ("" if ok or bad else " (unmasked pointer slots: --calibrate)"))
    if a.calibrate and learned:
        # per-scenario list by default (a global list forces whole-corpus re-blesses: OSS); --global for host slots
        dst = VOLATILE if (a.scenario == "boot" or a.global_list) else os.path.join(scen_dir(a.scenario), "volatile.txt")
        old = set()
        if os.path.exists(dst):
            old = {int(l.split()[0], 16) for l in open(dst) if l.strip() and not l.startswith("#")}
        known = set(volatile_list(tr)) - old          # already masked by the other list
        new = sorted(old | (learned - known))
        notes = [l for l in open(dst) if l.startswith("#")] if os.path.exists(dst) else []
        with open(dst, "w") as f:
            if notes:                                    # keep the file's own header (provenance notes)
                f.writelines(notes)
                f.write(f"# + det --calibrate {datetime.date.today()} ({a.target}{' headless' if a.headless else ''}): "
                        f"{', '.join(f'{v:08x}' for v in sorted(learned - known - old)) or 'nothing new'}\n")
            else:
                f.write("# rhost volatile addresses: slots that hold system-DLL/COM pointers (masked in state_sem).\n"
                        "# Learned by `rhost.py det SCEN --calibrate` (only diffs that are external pointers in BOTH runs),\n"
                        f"# on every target (win + wine): the union. {'Global (host slots).' if dst == VOLATILE else 'This scenario only (added to the global list).'}\n")
            for v in new:
                f.write(f"{v:08x}\n")
        print(f"calibrated {os.path.relpath(dst, ROOT)}: {len(old)} → {len(new)} addresses (re-run det without --calibrate to check; "
              f"then corpus --bless the scenarios it touches)")
    if not a.keep_dumps:
        for i in range(a.n):
            p = os.path.join(bdir, f"r{i}", "state_end.rhs")
            if os.path.exists(p):
                os.remove(p)
    return 0 if ok else 1


def cmd_headless_check(a):
    """--headless (rh_dev.c's reference adapter) must give retail the same state as the real devices of the
    reference box (Windows): equal state_sem at the end of SCEN, else the dwords that differ"""
    import copy
    tr, save = scenario_inputs(a.scenario)
    a.dump_at = "end"
    if a.scenario == "boot" and not a.frames:
        a.frames = 600
    a.target, a.jobs = "win", 2
    res, dumps = {}, {}
    for tag, hl in (("real", False), ("headless", True)):
        b = copy.copy(a); b.headless = hl
        bdir, r = run_batch(b, [(tag, tr, save)], f"hlc-{a.scenario}", ("rhost.log", "state_end.rhs"))
        res[tag] = r.get(tag, {}); dumps[tag] = os.path.join(bdir, tag, "state_end.rhs")
    for tag in ("real", "headless"):
        r = res[tag]
        print(f"{tag}: " + (" ".join(f"{k}={r[k]}" for k in KEYS if k in r) if r else "NO RESULT"))
    sa, sb = res["real"].get("state_sem"), res["headless"].get("state_sem")
    if sa and sa == sb:
        print(f"HEADLESS-CHECK PASS: state_sem {sa} (real Windows devices = rh_dev.c reference adapter)")
        return 0
    if os.path.exists(dumps["real"]) and os.path.exists(dumps["headless"]):
        rhs.diff(dumps["real"], dumps["headless"], show=40)
    print("HEADLESS-CHECK FAIL")
    return 1


# ---------------------------------------------------------------- corpus: bless / check the end state + series
SERIES_EVERY = 600


def corpus_scenarios(only=None):
    base = os.path.join(ROOT, "tests", "scenarios")
    names = sorted(n for n in os.listdir(base) if os.path.exists(os.path.join(base, n, "trace.jsonl")))
    return [n for n in names if not only or re.search(only, n)]


def trace_events(name):
    return [json.loads(l) for l in open(os.path.join(scen_dir(name), "trace.jsonl")) if l.lstrip().startswith("{")]


def contained(names):
    """{scenario: (the longest one of `names` that plays it whole, the frame up to which their input is the same)}: same save, settings and buttons from
    boot; only the release of the buttons at the scenario's end may be missing (`rd file` ends every movie so: 300 idle frames that only it has)"""
    ev, out = {n: trace_events(n) for n in names}, {}
    for a in names:
        A = ev[a]
        for b in sorted(names, key=lambda n: -len(ev[n])):
            B = ev[b]
            if len(B) <= len(A):
                break
            k = next((i for i, (x, y) in enumerate(zip(A, B)) if x != y), len(A))
            if k and len(A) - k <= 2 and all(set(x) == {"frame", "buttons"} and int(x["buttons"], 0) == 0 for x in A[k:]):
                out[a] = (b, min(x["frame"] for x in (A[k:] + B[k:k + 1]) if "frame" in x))
                break
    return out


def expected_path(name, target, headless):
    return os.path.join(scen_dir(name), f"expected.{target}{'-headless' if headless else ''}.json")


def corpus_record(name, res, log, trace):
    """what a run proves: the end state, the sem series (+ fb chain series on real devices) every SERIES_EVERY frames"""
    r = res.get(name) or {}
    rec = {k: r[k] for k in ("status", "reason", "frame", "rng", "scene", "state_sem", "fb", "fb_frames") if k in r}
    sem, fb = {}, {}
    if os.path.exists(log):
        for line in open(log, errors="replace"):
            m = re.match(r"hash f(\d+) .*?sem=([0-9a-f]{16})(?:.* fb=([0-9a-f]{16}))?", line)
            if m:
                sem[m.group(1)] = m.group(2)
                if m.group(3):
                    fb[m.group(1)] = m.group(3)
    rec["sem_series"] = sem
    if fb:
        rec["fb_series"] = fb
    rec["vol"] = volatile_digest(trace)
    return rec


def corpus_compare(exp, got):
    """[] = equal; else the first differences (end keys, then the first series frame that splits)"""
    out = []
    for k in ("status", "frame", "rng", "scene", "state_sem", "fb", "fb_frames"):
        if k in exp and exp.get(k) != got.get(k):
            out.append(f"{k} {exp.get(k)} → {got.get(k)}")
    for ser in ("sem_series", "fb_series"):
        e, g = exp.get(ser, {}), got.get(ser, {})
        for f in sorted(e, key=int):
            if e[f] != g.get(f):
                out.append(f"{ser} first split f{f}: {e[f]} → {g.get(f)}")
                break
    return out


FUNCS_FOR_RUNS = [None]   # set by the survey and by --standalone-lib: prep_run copies it into each run dir


def ida_funcs():
    """IDA's functions and those it missed (tools/ida/funcs.py) → {va: columns}"""
    sys.path.insert(0, os.path.join(ROOT, "tools", "ida"))
    import funcs
    return funcs.rows()


STILL_RETAIL = os.path.join(HERE, "still_retail.tsv")


def still_retail():
    """the library functions a --standalone-lib run may still execute → {va: (size, name, who takes it)}: the list without what a module has ported since"""
    done = {f.va for f in portreg.functions()}                # one without room for a jump too: rh_sa.c SMALL
    rows = [l.rstrip("\n").split("\t") for l in open(STILL_RETAIL, encoding="utf-8") if l.strip() and not l.startswith("#")]
    return {int(r[0], 16): (int(r[1]), r[2], r[3]) for r in rows if int(r[0], 16) not in done}


def write_funcs_txt(kept=()):
    """the function entries as rhost's --funcs file ("va size", " k" behind those kept: still retail's)"""
    out = os.path.join(EPHE, "standalone", "funcs.txt") if not kept else os.path.join(ROOT, "build", "rhost", "funcs-kept.txt")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out + ".tmp", "w") as f:
        for va, c in ida_funcs().items():
            f.write(f"{c[0]} {c[1]}{' k' if va in kept else ''}\n")
    os.replace(out + ".tmp", out)
    return out


def load_ida_names():
    return {va: (c[2], int(c[1] or 0), c[3] == "1") for va, c in ida_funcs().items()}


def port_cited():
    """retail VAs the port cites as FUN_00xxxxxx (ported) in src/"""
    cited = set()
    for fn in os.listdir(PORT_SRC):
        if fn.endswith((".c", ".h")):
            cited |= {int(m, 16) for m in re.findall(r"FUN_([0-9a-fA-F]{8})", open(os.path.join(PORT_SRC, fn), errors="replace").read())}
    return cited


# Port hooks (rh_hooks.c; a module of tools/rhost/ports/ brings its own: portreg). VERIFY: shadowed (name → every Nth call compared; full-state shadows are sampled). HYBRID: replaced.
VERIFY_HOOKS = {"rand": 1, "rand01": 1, "step": 600, "pace_acc": 1, "pace_mark": 1, "load_meter": 1, "dbg_text_put": 1, "scene": 600, "audio": 600,
                "fade_tick": 600, "fade_done": 20, "fade_close": 1, "fade_open": 1, "scene_busy": 1, "scene_timers": 600,
                "field_tick": 60, "bubble_tick": 600, "evt_447490": 1, "font_stats": 600, "title_bgm": 20,
                "timer_57ce0c": 600, "evt_start": 1, "staff_start": 1, "staff_done": 20, "field_kind": 600,
                "slot_reset": 1, "player_set": 1, "bgm_volume": 20,
                "menu_hand_set": 1, "evt_reset": 1, "save_validate": 1, "save_slot_fresh": 1, "equip_update": 1, "item_bonus": 1,
                "tex_link": 100, "movie_poll": 600, "pause_begin": 1, "pause_release": 1,
                "boss_end_8": 50, "boss_end_47": 50, "boss_end_15": 50, "boss_end_38": 50, "boss_end_23": 50, "boss_end_31": 50, "cam_shake": 50, "flash": 1, "bubble_set_750": 600, "bubble_set_730": 1, "map_by_kind": 1, "se_request": 10, "se_request2": 10, "map_warp": 1, "bubble_close": 1, "stones_back": 1,
                "actors_tick": 600, "player_tail": 600, "anim_set": 20, "anim_step": 100, "bubble_open": 1, "map_tables_reset": 1, "map_tables_reset2": 1, "shop_list_refresh": 1, "pause_menu_init": 1, "staff_roll_tick": 20,
                "worldmap_init": 1, "worldmap_tick": 60, "pause_menu_tick": 60, "prologue_tick": 20, "font_debug_menu": 600,
                "ask_reset": 1, "ask_open": 1, "ask_tick": 20, "menu_hand_move": 1, "menu_hand_tick": 60, "pause_hand_move": 1, "evt_flags_reset": 1, "dev_objects_reset": 1, "map_state_reset": 1, "lzw_decode": 1, "lzw_bits": 5000, "lzw_expand": 5000, "lz_decode": 50, "item_stacks": 1, "worldmap_door_input": 10, "worldmap_place_input": 60, "worldmap_is_open": 10, "player_map_effects": 600, "pause_rows_tick": 60, "equip_page_tick": 60, "shop_stock": 1, "evt_tick": 60, "actor_move": 3000, "actor_think": 3000, "actors_clips": 600, "actor_die": 10,
                "evt_cmds": 1, "str_prefix": 5000, "killed_add": 1, "stone_colour": 3, "bits_spawn": 10, "kill_401540": 1, "kill_4011a0": 1, "after_image": 1, "ground_at": 20,  # mesh_select: hot (36M calls in 3 scenarios), its one output is compared by ground_at
                "model_clip": 60, "turn_to_player": 60, "ai_hopper": 120, "ai_41c5f0": 120, "ai_426f60": 120, "ai_427130": 120, "ai_427190": 120,
                "wall_ray": 100, "wall_ray_tiled": 20, "ai_41c470": 120, "ai_41cc80": 120, "ai_41e840": 120, "ai_41ec20": 120, "ai_41f650": 120, "ai_425da0": 120, "ai_425fb0": 120, "ai_426450": 120, "ai_426a50": 120, "ai_427600": 120,
                **portreg.verify_hooks(), "crt_fopen": 1, "crt_fsopen": 1, "crt_openfile": 1, "crt_getstream": 1, "crt_fclose": 1, "crt_fread": 1, "crt_fwrite": 1, "crt_ftell": 1, "crt_fseek": 1, "crt_fgets": 1, "crt_freebuf": 1, "crt_flush": 1, "crt_filbuf": 1, "crt_flsbuf": 1, "crt_getbuf": 1, "crt_sopen": 1, "crt_close": 1, "crt_read": 1, "crt_write": 1, "crt_lseek": 1, "crt_isatty": 1, "crt_alloc_osfhnd": 1, "crt_set_osfhnd": 1, "crt_free_osfhnd": 1, "crt_get_osfhandle": 1, "crt_dosmaperr": 1, "crt_time": 1, "crt_output": 1, "crt_write_char": 1, "crt_write_multi_char": 1, "crt_write_string": 1, "crt_int_arg": 1, "crt_short_arg": 1, "crt_int64_arg": 1, "crt_aulldiv": 1, "crt_aullrem": 1, "crt_sprintf": 1, "crt_sscanf": 1, "crt_input": 1, "crt_hextodec": 1, "crt_fgetc": 1, "crt_un_inc": 1, "crt_whiteout": 1, "crt_ungetc": 1, "crt_atof": 1, "crt_abstract_cw": 1, "crt_hw_cw": 1, "crt_control87": 1, "crt_controlfp": 1, "crt_ceil": 1, "crt_floor": 1, "crt_frnd": 1, "crt_setdefaultprecision": 1, "crt_ctrlfp": 1, "crt_cftoe": 1, "crt_cftof": 1, "crt_cftog": 1, "crt_cftoe_g": 1, "crt_cftof_g": 1, "crt_shift": 1, "crt_cfltcvt_init": 1, "crt_fltin": 1, "crt_zero_tail": 1, "crt_inc_man": 1, "crt_round_man": 1, "crt_copy_man": 1, "crt_fill_zero_man": 1, "crt_is_zero_man": 1, "crt_shr_man": 1, "crt_ld12cvt": 1, "crt_ld12tod": 1, "crt_fptostr": 1, "crt_fltout": 1, "crt_dtold": 1, "crt_strgtold12": 1, "crt_addl": 1, "crt_add12": 1, "crt_shl12": 1, "crt_shr12": 1, "crt_mtold12": 1, "crt_i10_output": 1, "crt_ld12mul": 1, "crt_multtenpow12": 1, "crt_atol": 1, "crt_atoi": 1, "crt_srand": 1, "crt_qsort": 1, "crt_shortsort": 1, "crt_swap": 1, "crt_strdup": 1, "crt_splitpath": 1, "crt_mbsnbcpy": 1, "crt_isalpha": 1, "crt_isdigit": 1, "crt_isspace": 1, "crt_isalnum": 1, "crt_finite": 1, "crt_loctotime": 1, "crt_ismbblead": 1, "crt_ismbbtype": 1, "crt_strncnt": 1, "crt_initterm": 1, "crt_strlen": 1, "crt_strcpy": 1, "crt_strncpy": 1, "crt_memset": 1, "crt_memcpy": 1, "crt_memmove": 1, "crt_malloc": 1, "crt_free": 1, "crt_calloc": 1, "crt_realloc": 1, "crt_msize": 1, "crt_new": 1, "crt_delete": 1, "crt_nh_malloc": 1, "crt_heap_alloc": 1, "crt_heap_init": 1, "crt_sbh_heap_init": 1, "crt_sbh_find_block": 1, "crt_sbh_free_block": 1, "crt_sbh_alloc_block": 1, "crt_sbh_alloc_new_region": 1, "crt_sbh_alloc_new_group": 1, "crt_sbh_resize_block": 1, "text_drawn": 1, "movie_begin": 1, "wma_begin": 1, "glyph_files": 1, "skin_blended": 1, "skin_shader": 1, "skin_indexed": 1, "skin_software": 1, "draw_indexed": 1, "draw_software": 1, "reset_457c20": 1, "game_window": 1, "movie_free": 1, "font_free": 1, "input_poll": 1, "key_file": 1, "font_name": 1, "font_gone": 1, "exe_folder": 1, "loader_start_shop": 1, "loader_start_exchange": 1, "loader_start_dungeon": 1, "line_thrown": 1, "exchange_tick": 1, "dungeon_tick": 1, "leave_menu_start": 1, "leave_menu_tick": 1, "scene_left": 1, "scene_5_tick": 1, "priest_assets": 1, "result_assets": 1, "scene_7_assets": 1, "tex_free4": 1, "title_assets_free": 1, "priest_scene_tick": 1, "dungeon_drawn": 1, "never": 1, "ai_41faa0": 1, "drisby_struck": 1, "stone_taken": 1, "found_note": 1, "found_is": 1, "kind_38_float_hit": 1, "map_tick_9": 1, "foes_kept": 1, "map_tick_32": 1, "map_tick_42": 1, "map_tick_43": 1, "keeper_tick": 1, "lord_gone": 1, "map_tick_47": 1, "wraiths_kept": 1, "dungeon_choice": 1, "dungeon_menu_reset": 1, "list_menu_reset": 1, "keeper_stock": 1, "helper_3": 1, "helper_1": 1, "helper_0": 1, "helper_2": 1, "charge_voice": 1, "fish_put": 1, "ai_41c900": 1, "ai_41ef40": 1, "ai_425920": 1, "ai_426150": 1, "ai_4273a0": 1, "mat_mul": 1, "mat_mul_transpose": 1, "mat_transpose": 1, "mat_inverse": 1, "mat_scaling": 1, "mat_translation": 1, "mat_rotation_x": 1, "mat_rotation_y": 1, "mat_rotation_z": 1, "mat_rotation_axis": 1, "mat_rotation_quat": 1, "mat_shadow": 1, "mat_look_at": 1, "mat_perspective": 1, "quat_slerp": 1, "plane_normalize": 1, "plane_from_point": 1, "vec_normalize": 1, "vec_transform": 1, "vec_transform_coord": 1, "camera_reset": 1, "fish_line": 1, "item_line": 1, "rng_seed": 1, "dbg_text_clear": 1, "title_bits_reset": 1, "quads_reset": 1, "world_reset": 1, "settings_load": 1, "glyphs_reset": 1, "storage_size": 1, "effects_draw": 40, "her_tick": 40, "hud_draw": 40, "shots_tick": 40, "effects_tick": 40, "effect_quads_fill": 1, "shot_hits": 40, "town_tick": 4, "lesson_next": 1, "lesson_talked": 1, "lesson_cleared": 1, "lesson_0": 40, "lesson_1": 40, "lesson_2": 1, "lesson_3": 40, "lesson_4": 40, "lesson_5": 1, "lesson_6": 1, "lying_taken": 1, "pair_clip": 1, "light_hit": 1, "thrown_tick": 1, "marks_stood": 1, "name_show": 1, "bubble_at": 40, "bubble_read": 1, "field_9dbe614": 40, "summon_count": 1, "clear_9e6f6e8": 1, "hidden_4": 1, "hidden_23": 1, "hidden_14_15": 1, "hidden_12": 1, "hidden_44": 1, "clip_to": 1, "jelly_arm": 1, "jelly_struck": 1, "wyvern_struck": 1, "crab_struck": 1, "held_by": 1, "still_struck": 1, "barrel_holds": 1, "lying_put": 1, "found_before": 1, "built_chest_opened": 1, "warp_arm": 1, "shade_fell": 1, "shop_open": 1, "chest_opened": 1, "last_battle_tick": 4, "palace_gate_tick": 4, "shades_tick": 4, "showdown_tick": 4, "crab_tick": 4, "storm_brood": 4, "wyvern_tick": 4, "red_moon_tick": 4, "golem_tick": 4, "drisby_brood": 4, "hidden_appears": 4, "boss_down": 4, "ledge_path_tick": 4, "jelly_tick": 4, "spirit_room_tick": 4, "terraces_tick": 4, "ascent_tick": 4, "red_slime_hall_tick": 4, "ambush_tick": 4, "cloister_tick": 4, "far_shore_tick": 4, "garden_tick": 4, "crates_tick": 4, "nest_hall_tick": 4, "nine_marks_tick": 4, "nest_bridge_tick": 4, "ruin_hall_tick": 4, "ruin_gate_tick": 4, "plains_tick": 4, "meadow_tick": 4, "meadow_stock": 4, "shot_spawn": 1, "lasting_start": 1, "spell_cast": 1, "her_walk": 10, "footing": 40, "kept_outside": 40, "aimed_at": 4, "both_sides": 10, "side_of": 20, "shot_thrown": 1, "mesh_shaded": 100, "map_talk_tick": 40, "gauge_frame_draw": 40, "actor_sighted": 40, "spell_line": 20, "segments_cross": 20, "event_draw": 10, "quad_add_whole": 40, "pause_blur": 10, "view_made": 40, "camera_tick": 10, "part_pose": 400, "mesh_show": 200, "mesh_plain": 200, "mesh_skinned": 200, "model_pose": 100, "model_place": 100, "model_show": 100, "parts_show": 200, "frame_matrices": 400, "frame_cleared": 400, "pose_actor": 100, "drops_draw": 20, "bound_reset": 40, "bound_texture": 200, "actors_draw": 20, "shadows_draw": 20, "quad_shade": 200, "water_draw": 20, "sun_draw": 20, "flare_draw": 20, "view_kept": 20, "view_set": 20, "on_screen": 40, "projected": 40, "view_scale": 40, "actor_model_draw": 60, "in_sight": 100, "sheet_draw": 60, "fairy_shine_draw": 20, "objects_draw": 20, "field_draw": 20, "objects_draw_0": 20, "objects_draw_1": 20, "light_set": 20, "light_again": 20, "map_draw": 20, "map_draw_clear": 20, "map_blend": 200, "map_states": 60, "map_material": 200, "mesh_draw": 20, "sort_pairs": 20, "flat_actors_draw": 20, "map_parts": 20, "shop_tick": 8, "shop_restock": 1, "shop_say": 1, "item_room": 1, "shop_draw": 20, "prologue_draw": 60, "title_screen_draw": 60, "map_list_draw": 20, "equip_box_draw": 60, "priest_tick": 5, "item_page_draw": 20, "equip_page_draw": 20, "magic_page_draw": 20, "options_page_draw": 20, "fish_page_draw": 20, "pause_menu_draw": 20, "glyph_get": 60, "dbg_draw": 60, "item_page_tick": 5,
                "window_frame": 60, "exchange_draw": 60, "priest_draw": 60,
                "fade_over_draw": 60, "counter_draw": 600, "worldmap_draw": 60, "magic_page_tick": 20, "options_page_tick": 20,
                "text_draw": 60, "text_shown": 20,
                "quad_add": 600, "quad_add_mirrored": 60, "quad_add_pixels": 1, "quad_turned": 60, "text_centred": 60, "text_revealed": 20,
                "quad_flush": 600, "text_at": 60, "pair_listed": 5, "arrow_draw": 60, "priest_setup": 1, "coins_drop": 5, "popup_add": 1, "partner_hit": 1, "drops_allowed": 20, "table_9e0cf38_clear": 1, "worldmap_shuffle": 1, "floor_next_map": 1, "slot_336c_clear": 1, "ask_draw": 60, "value_5319d4": 1, "draw_states": 600, "leave_menu_draw": 60,
                "hidden_place": 1, "map_kind_1_reset": 1, "map_kind_9": 1, "map_kind_16": 1, "map_kind_24": 1, "map_kind_32": 1, "map_kind_41": 1, "map_kind_42": 1, "map_kind_43": 1, "map_kind_44": 1, "map_kind_45": 1, "map_kind_46": 1, "map_kind_47": 1,
                "map_kind_26": 1, "map_kind_27": 1, "map_kind_28": 1, "map_kind_29": 1, "map_kind_30": 1, "map_kind_31": 1, "map_kind_34": 1, "map_kind_35": 1, "map_kind_36": 1, "map_kind_37": 1, "map_kind_38": 1, "map_kind_40": 1,
                "map_kind_0": 1, "map_kind_1": 1, "map_kind_2": 1, "map_kind_3": 1, "map_kind_4": 1, "map_kind_6": 1, "map_kind_7": 1, "map_kind_8": 1, "map_kind_10": 1, "map_kind_11": 1, "map_kind_12": 1, "map_kind_13": 1, "map_kind_14": 1, "map_kind_15": 1, "map_kind_18": 1, "map_kind_19": 1, "map_kind_20": 1, "map_kind_21": 1, "map_kind_22": 1, "map_kind_23": 1, "map_kind_33": 1, "map_kind_39": 1,
                "loading_draw": 600, "magic_circle_draw": 600, "item_box_draw": 600, "speech_draw": 600, "staff_draw": 60,
                "actor_hurt": 5, "player_hurt": 1, "player_heal": 1, "player_grow": 1, "number_show": 5, "item_add": 1, "map_actors": 600, "paths_tick": 60, "path_start": 1, "event_pictures": 600, "tex_free2": 1, "tex_free7": 1, "event_scene_draw": 60, "pair_9e88928_reset": 1, "player_overlay": 1, "item_notice": 1, "value_57cde8": 20, "scene_8_draw": 60, "camera_set": 600, "down_notice": 1,
                "title_menu_tick": 60,
                "ai_423ff0": 60, "ai_423800": 60, "ai_4217e0": 60,
                "ai_421040": 60, "ai_4278c0": 60, "ai_422db0": 60,
                "ai_424c00": 60, "ai_41d2e0": 60,
                "actors_run": 600, "clips_fade": 1, "ai_422b00": 20, "notice": 1,
                "scene_lift": 20, "scene_arrival": 20, "scene_map": 60, "actors_animate": 100, "map_tick": 600, "fall_check": 600, "hidden_taken": 1, "pickup_take": 1,
                "field_step": 600,
                "tri_set": 500, "tris_build": 2,
                "meshes_reset": 1, "object_place": 10,
                "objects_tick": 60, "map_markers": 2, "fish_reset": 1, "timer_57ce0c_reset": 1,
                "map_start": 3, "boss_end_reset": 1, "kills_reset": 1, "records_reset": 1, "bubble_reset": 1, "actors_reset": 1,
                "mesh_init": 20, "frame_add_mesh": 20, "tree_add_anim": 50, "frame_find": 5000,
                "frame_add_child": 50, "tree_find": 100, "frame_sum": 20, "frame_farthest": 20,
                "tree_init": 1, "frame_init": 50, "frame_bind_bones": 50, "tree_bounds": 2,
                "turn_towards": 50, "golem_brood": 20, "ai_428d60": 60, "ai_429410": 60, "ai_4290d0": 60, "ai_4295a0": 60,
                "effect_spawn": 20, "shots_spawn": 10, "shot_serial": 100, "actor_slot": 5, "actor_spawn": 2, "actor_hp_scale": 1, "ai_41bce0": 60, "ai_41bec0": 60, "ai_428680": 60, "ai_428970": 60, "ai_41f380": 60, "ai_41c0c0": 60, "ai_426800": 60, "ai_426c70": 60, "ai_426ef0": 60, "ai_41e610": 60, "ai_41df10": 60}
HYBRID_HOOKS = ["rand", "rand01", "step", "pacer", "pace_acc", "pace_mark", "load_meter", "dbg_text_put", "scene", "audio", "loader_scene", "loader_event", "loader_map",
                "fade_tick", "fade_done", "fade_close", "fade_open", "scene_busy", "scene_timers", "load_start", "field_tick", "bubble_tick",
                "evt_447490", "tex_free8", "font_stats", "title_bgm",
                "timer_57ce0c", "evt_start", "evt_45ab70", "staff_start", "staff_done", "field_kind", "slot_reset", "player_set", "title_menu",
                "bgm_volume", "tex_free_group", "load_title", "load_op", "load_worldmap", "load_shop", "load_status", "load_event",
                "tex_release_all", "load_ending", "chr_swap",
                "model_free", "model_release_meshes", "model_free_tree", "frame_release_meshes", "menu_hand_set", "menu_reset", "tex_free_one", "evt_open", "evt_reset", "model_rec_free", "save_load", "save_validate", "save_slot_fresh", "file_size", "font_make", "font_menu", "font_message", "equip_update", "item_bonus", "read_asset", "tex_link", "tex_free12", "bgm_play", "movie_poll", "pause_request", "pause_begin", "pause_release",
                "boss_end_8", "boss_end_47", "boss_end_15", "boss_end_38", "boss_end_23", "boss_end_31", "cam_shake", "flash", "bubble_set_750", "bubble_set_730", "map_by_kind", "se_request", "se_request2", "se_play", "map_warp", "bubble_close", "stones_back", "field_unload",
                "actors_tick", "player_tail", "anim_set", "anim_step", "bubble_open", "font_create", "tree_free", "map_tables_reset", "map_tables_reset2", "shop_list_refresh", "pause_menu_init", "field_load", "staff_roll_tick", "data_stream_read",
                "worldmap_init", "worldmap_tick", "pause_menu_tick", "prologue_tick", "font_debug_menu",
                "tex_free_worldmap", "tex_free_prologue", "tex_free_ending", "ask_reset", "ask_open", "ask_tick", "menu_hand_move", "menu_hand_tick", "pause_hand_move", "evt_flags_reset", "dev_objects_reset", "map_state_reset", "save_commit", "model_load", "frame_free", "mesh_free", "lzw_decode", "lzw_bits", "lzw_expand", "lz_decode", "item_stacks", "worldmap_door_input", "worldmap_place_input", "worldmap_is_open", "player_map_effects", "pause_rows_tick", "equip_page_tick", "shuffle", "shop_stock", "evt_tick", "actor_move", "actor_think", "actors_clips", "actor_die",
                "evt_cmds", "evt_parse", "str_prefix", "killed_add", "stone_colour", "bits_spawn", "kill_401540", "kill_4011a0", "after_image", "model_render_state", "model_projection", "ground_at", "mesh_select",
                "model_clip", "turn_to_player", "ai_hopper", "ai_41c5f0", "ai_426f60", "ai_427130", "ai_427190",
                "wall_ray", "wall_ray_tiled", "ai_41c470", "ai_41cc80", "ai_41e840", "ai_41ec20", "ai_41f650", "ai_425da0", "ai_425fb0", "ai_426450", "ai_426a50", "ai_427600",
                *portreg.hybrid_hooks(), "crt_fopen", "crt_fsopen", "crt_openfile", "crt_getstream", "crt_fclose", "crt_fread", "crt_fwrite", "crt_ftell", "crt_fseek", "crt_fgets", "crt_freebuf", "crt_flush", "crt_filbuf", "crt_flsbuf", "crt_getbuf", "crt_sopen", "crt_close", "crt_read", "crt_write", "crt_lseek", "crt_isatty", "crt_alloc_osfhnd", "crt_set_osfhnd", "crt_free_osfhnd", "crt_get_osfhandle", "crt_dosmaperr", "crt_time", "crt_output", "crt_write_char", "crt_write_multi_char", "crt_write_string", "crt_int_arg", "crt_short_arg", "crt_int64_arg", "crt_aulldiv", "crt_aullrem", "crt_sprintf", "crt_sscanf", "crt_input", "crt_hextodec", "crt_fgetc", "crt_un_inc", "crt_whiteout", "crt_ungetc", "crt_atof", "crt_abstract_cw", "crt_hw_cw", "crt_control87", "crt_controlfp", "crt_ceil", "crt_floor", "crt_frnd", "crt_setdefaultprecision", "crt_ctrlfp", "crt_forcdecpt", "crt_cropzeros", "crt_positive", "crt_cftoe", "crt_cftof", "crt_cftog", "crt_cftoe_g", "crt_cftof_g", "crt_cfltcvt", "crt_shift", "crt_cfltcvt_init", "crt_fltin", "crt_zero_tail", "crt_inc_man", "crt_round_man", "crt_copy_man", "crt_fill_zero_man", "crt_is_zero_man", "crt_shr_man", "crt_ld12cvt", "crt_ld12tod", "crt_fptostr", "crt_fltout", "crt_dtold", "crt_strgtold12", "crt_addl", "crt_add12", "crt_shl12", "crt_shr12", "crt_mtold12", "crt_i10_output", "crt_ld12mul", "crt_multtenpow12", "crt_atol", "crt_atoi", "crt_srand", "crt_qsort", "crt_shortsort", "crt_swap", "crt_strdup", "crt_splitpath", "crt_mbsnbcpy", "crt_isalpha", "crt_isdigit", "crt_isspace", "crt_isalnum", "crt_finite", "crt_loctotime", "crt_ismbblead", "crt_ismbbtype", "crt_strncnt", "crt_initterm", "crt_strlen", "crt_strcpy", "crt_strncpy", "crt_memset", "crt_memcpy", "crt_memmove", "crt_malloc", "crt_free", "crt_calloc", "crt_realloc", "crt_msize", "crt_new", "crt_delete", "crt_nh_malloc", "crt_heap_alloc", "crt_heap_init", "crt_sbh_heap_init", "crt_sbh_find_block", "crt_sbh_free_block", "crt_sbh_alloc_block", "crt_sbh_alloc_new_region", "crt_sbh_alloc_new_group", "crt_sbh_resize_block", "text_drawn", "movie_begin", "wma_begin", "about_box", "glyph_files", "skin_blended", "skin_shader", "skin_indexed", "skin_software", "draw_indexed", "draw_software", "reset_457c20", "game_window", "movie_free", "font_free", "input_poll", "key_file", "font_name", "font_gone", "exe_folder", "loader_shop", "loader_exchange", "loader_dungeon", "loader_start_shop", "loader_start_exchange", "loader_start_dungeon", "line_thrown", "exchange_tick", "dungeon_tick", "leave_menu_start", "leave_menu_tick", "scene_left", "scene_5_tick", "priest_assets", "result_assets", "scene_7_assets", "tex_free4", "title_assets_free", "priest_scene_tick", "dungeon_drawn", "never", "ai_41faa0", "drisby_struck", "stone_taken", "found_note", "found_is", "kind_38_float_hit", "map_tick_9", "foes_kept", "map_tick_32", "map_tick_42", "map_tick_43", "keeper_tick", "lord_gone", "map_tick_47", "wraiths_kept", "dungeon_choice", "dungeon_menu_reset", "list_menu_reset", "keeper_stock", "helper_3", "helper_1", "helper_0", "helper_2", "charge_voice", "fish_put", "ai_41c900", "ai_41ef40", "ai_425920", "ai_426150", "ai_4273a0", "mat_mul", "mat_mul_transpose", "mat_transpose", "mat_inverse", "mat_scaling", "mat_translation", "mat_rotation_x", "mat_rotation_y", "mat_rotation_z", "mat_rotation_axis", "mat_rotation_quat", "mat_shadow", "mat_look_at", "mat_perspective", "quat_slerp", "plane_normalize", "plane_from_point", "vec_normalize", "vec_transform", "vec_transform_coord", "win_main", "window_make", "window_proc", "windows_note", "windows_back", "window_noted", "window_put_back", "device_make", "camera_reset", "model_slot_init", "model_slots_init", "input_make", "pad_found", "pad_axis_found", "input_drop", "all_drop", "setting_save", "settings_save", "restart", "sound_make", "sound_unload", "sound_drop", "statics_init", "fish_line", "item_line", "clips_load", "tables_load", "rng_seed", "dbg_text_clear", "title_bits_reset", "quads_reset", "world_reset", "settings_load", "glyphs_reset", "storage_size", "storage_open", "font_files_load", "effects_draw", "her_tick", "hud_draw", "shots_tick", "effects_tick", "effect_quads_fill", "shot_hits", "town_tick", "lesson_next", "lesson_talked", "lesson_cleared", "lesson_0", "lesson_1", "lesson_2", "lesson_3", "lesson_4", "lesson_5", "lesson_6", "lying_taken", "pair_clip", "light_hit", "thrown_tick", "marks_stood", "name_show", "bubble_at", "bubble_read", "field_9dbe614", "summon_count", "clear_9e6f6e8", "hidden_4", "hidden_23", "hidden_14_15", "hidden_12", "hidden_44", "clip_to", "jelly_arm", "jelly_struck", "wyvern_struck", "crab_struck", "held_by", "still_struck", "barrel_holds", "lying_put", "found_before", "built_chest_opened", "warp_arm", "shade_fell", "shop_open", "chest_opened", "last_battle_tick", "palace_gate_tick", "shades_tick", "showdown_tick", "crab_tick", "storm_brood", "wyvern_tick", "red_moon_tick", "golem_tick", "drisby_brood", "hidden_appears", "boss_down", "ledge_path_tick", "jelly_tick", "spirit_room_tick", "terraces_tick", "ascent_tick", "red_slime_hall_tick", "ambush_tick", "cloister_tick", "far_shore_tick", "garden_tick", "crates_tick", "nest_hall_tick", "nine_marks_tick", "nest_bridge_tick", "ruin_hall_tick", "ruin_gate_tick", "plains_tick", "meadow_tick", "meadow_stock", "shot_spawn", "lasting_start", "spell_cast", "her_walk", "footing", "kept_outside", "aimed_at", "both_sides", "side_of", "shot_thrown", "mesh_shaded", "map_talk_tick", "gauge_frame_draw", "actor_sighted", "spell_line", "segments_cross", "event_draw", "quad_add_whole", "pause_blur", "view_made", "camera_tick", "part_pose", "mesh_show", "mesh_plain", "mesh_skinned", "model_pose", "model_place", "model_show", "parts_show", "frame_matrices", "frame_cleared", "pose_actor", "drops_draw", "bound_reset", "bound_texture", "actors_draw", "shadows_draw", "quad_shade", "water_draw", "sun_draw", "flare_draw", "view_kept", "view_set", "on_screen", "projected", "view_scale", "actor_model_draw", "in_sight", "sheet_draw", "fairy_shine_draw", "objects_draw", "field_draw", "objects_draw_0", "objects_draw_1", "light_set", "light_again", "map_draw", "map_draw_clear", "map_blend", "map_states", "map_material", "mesh_draw", "sort_pairs", "flat_actors_draw", "map_parts", "shop_tick", "shop_restock", "shop_say", "item_room", "shop_draw", "prologue_draw", "title_screen_draw", "map_list_draw", "equip_box_draw", "priest_tick", "item_page_draw", "equip_page_draw", "magic_page_draw", "options_page_draw", "fish_page_draw", "pause_menu_draw", "glyph_get", "glyph_tga", "dbg_draw", "item_page_tick",
                "window_frame", "exchange_draw", "priest_draw",
                "fade_over_draw", "counter_draw", "worldmap_draw", "magic_page_tick", "options_page_tick", "screen_release",
                "text_draw", "text_shown",
                "quad_add", "quad_add_mirrored", "quad_add_pixels", "quad_turned", "text_centred", "text_revealed", "wide_texture", "magic_circle_texture",
                "quad_flush", "text_at", "font_size", "target_back", "target_take", "pair_listed", "arrow_draw", "priest_setup", "coins_drop", "popup_add", "partner_hit", "drops_allowed", "table_9e0cf38_clear", "pause_wash", "screen_textures", "worldmap_shuffle", "floor_next_map", "slot_336c_clear", "ask_draw", "value_5319d4", "draw_states", "leave_menu_draw",
                "hidden_place", "map_kind_1_reset", "map_kind_9", "map_kind_16", "map_kind_24", "map_kind_32", "map_kind_41", "map_kind_42", "map_kind_43", "map_kind_44", "map_kind_45", "map_kind_46", "map_kind_47",
                "map_kind_26", "map_kind_27", "map_kind_28", "map_kind_29", "map_kind_30", "map_kind_31", "map_kind_34", "map_kind_35", "map_kind_36", "map_kind_37", "map_kind_38", "map_kind_40",
                "map_kind_0", "map_kind_1", "map_kind_2", "map_kind_3", "map_kind_4", "map_kind_6", "map_kind_7", "map_kind_8", "map_kind_10", "map_kind_11", "map_kind_12", "map_kind_13", "map_kind_14", "map_kind_15", "map_kind_18", "map_kind_19", "map_kind_20", "map_kind_21", "map_kind_22", "map_kind_23", "map_kind_33", "map_kind_39",
                "loading_draw", "magic_circle_draw", "item_box_draw", "speech_draw", "staff_draw", "shared_textures_load",
                "actor_hurt", "player_hurt", "player_heal", "player_grow", "number_show", "item_add", "map_actors", "paths_tick", "path_start", "event_pictures", "tex_free2", "tex_free7", "event_scene_draw", "pair_9e88928_reset", "player_overlay", "item_notice", "value_57cde8", "scene_8_draw", "camera_set", "down_notice",
                "title_menu_tick", "frame_draw",
                "ai_423ff0", "ai_423800", "ai_4217e0",
                "ai_421040", "ai_4278c0", "ai_422db0",
                "ai_424c00", "ai_41d2e0",
                "actors_run", "clips_fade", "ai_422b00", "notice",
                "scene_lift", "scene_arrival", "scene_map", "actors_animate", "map_tick", "fall_check", "hidden_taken", "pickup_take",
                "field_step",
                "tri_set", "tris_build", "collision_load",
                "map_load", "meshes_reset", "chars_used", "floor_mask", "object_place",
                "objects_tick", "map_markers", "fish_reset", "timer_57ce0c_reset",
                "map_start", "boss_end_reset", "kills_reset", "records_reset", "bubble_reset", "actors_reset", "map_mesh_load",
                "mesh_init", "frame_add_mesh", "tree_add_anim", "frame_find", "mesh_skin", "mesh_load", "texture_load",
                "frame_add_child", "tree_find", "xobj_parse", "xobj_animset", "xobj_anim", "frame_sum", "frame_farthest",
                "model_shaders", "model_open", "tree_init", "frame_init", "frame_bind_bones", "model_drop_tree", "tree_bounds",
                "turn_towards", "golem_brood", "ai_428d60", "ai_429410", "ai_4290d0", "ai_4295a0",
                "effect_spawn", "shots_spawn", "shot_serial", "actor_slot", "actor_spawn", "actor_hp_scale", "ai_41bce0", "ai_41bec0", "ai_428680", "ai_428970", "ai_41f380", "ai_41c0c0", "ai_426800", "ai_426c70", "ai_426ef0", "ai_41e610", "ai_41df10"]


def hook_results(logs):
    """sum the hook-result lines of several rhost.logs: {(mode, name): {calls, diverge, skipped, compared, first}}"""
    tot = {}
    for log in logs:
        if not os.path.exists(log):
            continue
        for line in open(log, errors="replace"):
            m = re.match(r"hook-result (shadow|replace) (\S+) (.*)", line)
            if not m:
                continue
            kv = dict(re.findall(r"(\w+)=(\d+)", m.group(3).split(" first: ")[0]))
            t = tot.setdefault((m.group(1), m.group(2)), {"calls": 0, "diverge": 0, "skipped": 0, "compared": 0, "first": ""})
            for k in ("calls", "diverge", "skipped", "compared"):
                t[k] += int(kv.get(k, 0))
            if " first: " in line and not t["first"]:
                t["first"] = f"{os.path.basename(os.path.dirname(log))} " + line.split(" first: ", 1)[1].strip()
    return tot


def cmd_corpus(a):
    names = corpus_scenarios(a.only)
    if not names:
        print("corpus: no scenarios"); return 1
    if (a.hybrid or a.verify) and a.bless:
        print("corpus: --hybrid / --verify check against the pure blessing (no --bless)"); return 2
    specs = []
    if a.hybrid:
        specs += [f"replace:{n}" for n in HYBRID_HOOKS]
    if a.verify:
        specs += [f"shadow:{n}" + (f"@{e}" if e > 1 else "") for n, e in VERIFY_HOOKS.items() if not (a.hybrid and n in HYBRID_HOOKS)]
    if specs:
        a.hook = ",".join(([a.hook] if a.hook else []) + specs)
    a.hash_every = SERIES_EVERY
    if not a.headless:
        a.extra = ((a.extra or "") + " --fb-hash").strip()
    inside = contained(names) if a.heads and not a.bless else {}
    runs = [(n,) + tuple(scenario_inputs(n)) for n in names if n not in inside]
    a.jobs = a.jobs or min(len(runs), 6)     # -j N is honoured (it used to be raised to 6: too much next to other work)
    kind = f"{a.target}{'-headless' if a.headless else ''}"
    # corpus floor 5400 s (owner 2026-12-09): --verify shadows cut the long legs (04b..08b, up to 331k f) at the old 1800 s
    a.wine_timeout = max(a.wine_timeout, 5400)
    if a.target == "wine" and not a.headless:
        # wine real --fb-hash runs ~40 fps (a 1024x768 readback per Present): leg-03b-terran (75k f) passed 1800 s.
        # The batch waits for its longest scenario (jobs run in parallel): allow it at 30 fps + 10 min.
        longest = 0
        for n, tr, _ in runs:
            if tr:
                for m in re.finditer(r'"frame":\s*(\d+)', open(tr).read()[-4000:]):
                    longest = max(longest, int(m.group(1)))
        a.wine_timeout = max(a.wine_timeout, longest // 30 + 600)
    bdir, res = run_batch(a, runs, f"corpus-{kind}", ("rhost.log",))
    bad = 0
    for name, tr, _ in runs:
        got = corpus_record(name, res, os.path.join(bdir, name, "rhost.log"), tr)
        ep = expected_path(name, a.target, a.headless)
        head = f"{name} [{kind}] f{got.get('frame')} sem {got.get('state_sem')}" + (f" fb {got['fb']}" if "fb" in got else "")
        if got.get("status") != "ok":
            print(f"FAIL  {head}: run status {got.get('status')} ({got.get('reason')})"); bad += 1; continue
        if a.bless:
            with open(ep, "w") as f:
                json.dump(got, f, indent=1, sort_keys=True); f.write("\n")
            print(f"BLESS {head}: {len(got['sem_series'])} sem + {len(got.get('fb_series', {}))} fb samples → {os.path.relpath(ep, ROOT)}")
            continue
        if not os.path.exists(ep):
            print(f"NEW   {head}: no {os.path.basename(ep)} (corpus --bless)"); bad += 1; continue
        exp = json.load(open(ep))
        if exp.get("vol") != got["vol"]:
            print(f"STALE {head}: blessed under volatile list {exp.get('vol')}, now {got['vol']} (corpus --bless)"); bad += 1; continue
        diffs = corpus_compare(exp, got)
        if diffs:
            bad += 1
            print(f"FAIL  {head}: " + "; ".join(diffs))
        else:
            print(f"PASS  {head}: end + {len(exp.get('sem_series', {}))} sem + {len(exp.get('fb_series', {}))} fb samples")
    for name, (head, upto) in sorted(inside.items()):
        tr, _ = scenario_inputs(head)
        got = corpus_record(head, res, os.path.join(bdir, head, "rhost.log"), tr)
        ep = expected_path(name, a.target, a.headless)
        exp = json.load(open(ep)) if os.path.exists(ep) else {}
        cut = {k: {f: v for f, v in exp.get(k, {}).items() if int(f) < upto} for k in ("sem_series", "fb_series")}
        why = [f"no {os.path.basename(ep)} (corpus --bless)"] if not exp else [f"{head} runs under another volatile list"] if exp.get("vol") != got["vol"] else corpus_compare(cut, got)
        if not why and int(got.get("frame") or 0) < upto:
            why = [f"{head} ended at f{got.get('frame')}, before it"]
        if not why and not cut["sem_series"]:
            why = ["nothing to compare"]
        bad += bool(why)
        print(f"{'FAIL ' if why else 'PASS '} {name} [{kind}] inside {head} to f{upto}: " + ("; ".join(why) or f"{len(cut['sem_series'])} sem + {len(cut['fb_series'])} fb samples"))
    hr = hook_results([os.path.join(bdir, n, "rhost.log") for n, _, _ in runs])
    for (mode, name), t in sorted(hr.items()):
        if mode == "shadow":
            if t["diverge"]:
                bad += 1
            print(f"HOOK  shadow {name}: {t['calls']} calls, {t['compared']} compared, {t['diverge']} diverge, {t['skipped']} skipped"
                  + (f"; first: {t['first']}" if t["first"] else "")
                  + (" [NOT VERIFIED: called, never compared]" if t["calls"] and not t["compared"] else ""))
        else:
            print(f"HOOK  replace {name}: {t['calls']} calls")
    verb = "BLESS" if a.bless else "CHECK" + (" --hybrid" if a.hybrid else "") + (" --verify" if a.verify else "")
    n = len(runs) + len(inside)
    print(f"CORPUS {verb} {kind}: {n - bad}/{n} {'ok' if a.bless else 'PASS'}" + (f" ({len(runs)} runs, {len(inside)} inside a longer one)" if inside else "") if not hr or not any(
        m == "shadow" and t["diverge"] for (m, _), t in hr.items()) else f"CORPUS {verb} {kind}: shadow divergences")
    return 0 if not bad else 1


def gate_callees():
    """VAs the port calls through a gate and has not ported (static: src/*.c call forms minus rh_hooks.c rows)"""
    src = "".join(open(f).read() for f in sorted(glob.glob(os.path.join(ROOT, "src", "*.c"))))
    defs = {k: int(v, 16) for k, v in re.findall(r"#define (\w+) (0x4[0-9a-f]{5})u", src)}
    out = set()
    for m in re.finditer(r"(?:gct?\d|rc\d?|g_\w+\.call)\(\s*(?:0x[0-9a-f]+u?|\w+(?:\[\w+\])?),\s*(0x4[0-9a-f]{5}|[A-Z_]+)", src):
        out.add(int(m[1], 16) if m[1].startswith("0x") else defs.get(m[1], 0))
    rows = re.findall(r'\] *= \{ "\w+", (0x[0-9a-f]+)u', open(os.path.join(HERE, "rh_hooks.c")).read())
    return out - {int(x, 16) for x in rows} - {f.va for f in portreg.functions()} - {0}


def standalone_spec():
    """the product's built-in hook set: the gate's, and the clock (in rhost a virtual one stands there)"""
    return ",".join(f"replace:{n}" for n in HYBRID_HOOKS + ["clock"])


def cmd_standalone_spec(a):
    print(standalone_spec())


def cmd_survey(a):
    """the standalone's worklist: every scenario runs hybrid (HYBRID_HOOKS replaced) under --standalone-survey; each unhooked
    retail entry reached is counted with its callers' kinds; aggregated over the kept runs → $CHF_EPHE/standalone/worklist.tsv"""
    keep = os.path.join(EPHE, "standalone", "runs")
    os.makedirs(keep, exist_ok=True)
    if not a.aggregate_only:
        names = a.scenarios or corpus_scenarios(a.only)
        FUNCS_FOR_RUNS[0] = write_funcs_txt()
        a.hook = ",".join(f"replace:{n}" for n in HYBRID_HOOKS)
        a.extra = ((a.extra or "") + f" --standalone-survey --funcs funcs.txt --survey-cap {a.survey_cap}").strip()
        a.jobs = max(a.jobs, min(len(names), 6))
        runs = [(n,) + tuple(scenario_inputs(n)) for n in names]
        bdir, res = run_batch(a, runs, f"survey-{a.target}{'-headless' if a.headless else ''}", ("rhost.log", "survey.txt"))
        bad = []
        for n in names:
            src = os.path.join(bdir, n, "survey.txt")
            if not os.path.exists(src) or (res.get(n) or {}).get("status") != "ok":
                bad.append(n)
            st = (res.get(n) or {}).get("status")
            print(f"{n}: {st} " + (f"survey {sum(1 for l in open(src) if not l.startswith('#'))} entries" if os.path.exists(src) else "no survey.txt"))
            if os.path.exists(src):
                os.makedirs(os.path.join(keep, n), exist_ok=True)
                shutil.copy(src, os.path.join(keep, n, "survey.txt"))
        if bad:   # never rank kept data of an older build as if it were this one's (2026-12-10: all runs FATAL, old worklist, exit 0)
            print(f"SURVEY FAILED: {len(bad)}/{len(names)} run(s) without a clean result ({', '.join(bad[:5])}…): worklist.tsv not updated")
            return 1
    names_ida, cited = load_ida_names(), port_cited()
    agg = {}
    for n in sorted(os.listdir(keep)):
        p = os.path.join(keep, n, "survey.txt")
        if not os.path.exists(p):
            continue
        for line in open(p):
            if line.startswith("#"):
                continue
            va, cnt, first, kinds, ret, ret_r, ret_p = line.split()
            va = int(va, 16)
            g = agg.setdefault(va, {"n": 0, "scen": set(), "kinds": set(), "first": None, "ret_r": 0, "ret_p": 0})
            g["n"] += int(cnt); g["scen"].add(n); g["kinds"] |= set(kinds.split(","))
            if g["first"] is None:
                g["first"] = f"{n}@f{first}"
            g["ret_r"] = g["ret_r"] or int(ret_r, 16); g["ret_p"] = g["ret_p"] or int(ret_p, 16)
    # a trap stops recording callers at --survey-cap: a hot callee can miss its gate caller, so add the static ones ("src")
    static = gate_callees()
    for va in static & set(agg):
        agg[va]["kinds"].add("src")
    print("gate callees no scenario reached: " + " ".join(f"{v:08x}" for v in sorted(static - set(agg))))
    front = {"port", "gate", "src"}

    def rank(item):
        va, g = item
        frontier = bool(g["kinds"] & front)
        return (not frontier, -len(g["scen"]), -names_ida.get(va, ("", 0, False))[1])
    out = os.path.join(EPHE, "standalone", "worklist.tsv")
    rows = sorted(agg.items(), key=rank)
    with open(out, "w") as f:
        f.write("va\tname\tsize\tflirt_lib\tcited\tkinds\tentries\tscenarios\tfirst\tret_retail\tret_port\n")
        for va, g in rows:
            nm, sz, lib = names_ida.get(va, ("?", 0, False))
            f.write(f"{va:08x}\t{nm}\t{sz}\t{int(lib)}\t{int(va in cited)}\t{','.join(sorted(g['kinds']))}\t{g['n']}\t{len(g['scen'])}\t"
                    f"{g['first']}\t{g['ret_r']:08x}\t{g['ret_p']:08x}\n")
    tot = sum(names_ida.get(va, ("", 0, False))[1] for va in agg)
    game = [va for va in agg if va < 0x47f000]
    print(f"worklist: {len(agg)} retail functions reached ({tot} bytes; game code < 0x47f000: {len(game)}), "
          f"{sum(1 for _, g in rows if g['kinds'] & front)} on the frontier → {out}")
    for va, g in rows[:a.top]:
        nm, sz, lib = names_ida.get(va, ("?", 0, False))
        print(f"  {va:08x} {nm:32s} {sz:6d}B {','.join(sorted(g['kinds'])):18s} scen {len(g['scen']):2d} entries {g['n']}")
    return 0


def cmd_diff(a):
    rhs.diff(a.a, a.b, a.show)


PRUNE_DUMPS_H = 48


def prune_local(hours=PRUNE_DUMPS_H):
    """the wine runs' state dumps, copied inputs and saves older than `hours` (a replay makes them again; 14 GB in 17 days). Logs, hashes, audits, coverage and
    pictures stay: they are what the commits cite. rd's live sessions (runs/drive) are not touched, nor is a run with a live process. + builds nobody ran for a week"""
    root, cut, freed = os.path.join(WINE_ROOT, "runs"), time.time() - 3600 * hours, 0
    busy = " ".join(open(f"/proc/{p}/cmdline", "rb").read().decode(errors="replace") for p in os.listdir("/proc") if p.isdigit() and _is_rhost(p))
    for d in sorted(os.listdir(root)) if os.path.isdir(root) else []:
        top = os.path.join(root, d)
        if d == "drive" or d in busy or not os.path.isdir(top) or os.path.getmtime(top) > cut:
            continue
        for at, _, files in os.walk(top):
            for f in files:
                q = os.path.join(at, f)
                try:
                    if (f.endswith((".rhs", ".bin")) or f in ("trace.jsonl", "save.dat")) and not os.path.islink(q) and os.path.getmtime(q) < cut:
                        n = os.path.getsize(q); os.remove(q); freed += n
                except FileNotFoundError:                     # another run prunes at the same time
                    pass
    bins, week = os.path.join(WINE_ROOT, "bin"), time.time() - 7 * 86400
    for d in os.listdir(bins) if os.path.isdir(bins) else []:
        q = os.path.join(bins, d)
        try:
            if re.fullmatch(r"[0-9a-f]{12}", d) and d not in busy and max(os.path.getmtime(q), *(os.path.getatime(os.path.join(q, f)) for f in os.listdir(q)), 0) < week:
                n = sum(os.path.getsize(os.path.join(q, f)) for f in os.listdir(q)); shutil.rmtree(q); freed += n
        except FileNotFoundError:                             # the same
            pass
    return freed


def _is_rhost(pid):
    try:
        return b"rhost.exe" in open(f"/proc/{pid}/cmdline", "rb").read()
    except OSError:
        return False


def cmd_prune(a):
    if a.target == "wine":
        print(f"pruned {prune_local(a.hours) / 1e9:.1f} GB of dumps, inputs and old builds (logs kept)"); return
    win_disk_guard()
    # runs\\drive = rd's sessions: each removes its own; a dead one's goes when no rhost.exe names it (openrecet's rule)
    print(ssh_win(f"$cut = (Get-Date).AddHours(-{a.hours}); $n = 0; "
                  f"$busy = @(Get-CimInstance Win32_Process -Filter \"Name='rhost.exe' OR Name='chf-rhost.exe'\" | ForEach-Object {{ $_.CommandLine }}) -join '|'; "
                  f"Get-ChildItem {WROOT}\\runs, {WROOT}\\runs\\drive -Directory -ErrorAction SilentlyContinue | "
                  f"Where-Object {{ $_.Name -ne 'drive' -and $_.LastWriteTime -lt $cut -and -not $busy.Contains($_.Name) }} | "
                  f"ForEach-Object {{ Remove-Item $_.FullName -Recurse -Force -ErrorAction SilentlyContinue; $n++ }}; "
                  f"\"pruned $n run dir(s)\"").strip())


def own_memory():
    """a run on this machine never outside the project's memory limit (tools/job.py), however it was called"""
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    import job
    if job.SLICE not in open("/proc/self/cgroup").read() and os.path.exists(job.CAP):
        job.project_slice()
        os.execv(job.CAP, [job.CAP, "-m", str(job.SLICE_MB), "--", sys.executable, *sys.argv])


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest="cmd", required=True)
    sp.add_parser("build").set_defaults(fn=cmd_build)
    sp.add_parser("stage").set_defaults(fn=cmd_stage)
    sp.add_parser("install-runner").set_defaults(fn=cmd_install_runner)
    for name, fn in (("run", cmd_run), ("det", cmd_det), ("headless-check", cmd_headless_check), ("corpus", cmd_corpus)):
        p = sp.add_parser(name)
        if name == "corpus":
            p.add_argument("--only", help="regex over scenario names")
            g = p.add_mutually_exclusive_group(required=True)
            g.add_argument("--bless", action="store_true", help="write tests/scenarios/S/expected.TARGET[-headless].json")
            g.add_argument("--check", action="store_true", help="compare with the blessed file")
            p.add_argument("--hybrid", action="store_true", help="with HYBRID_HOOKS replaced (port instead of retail): must equal pure")
            p.add_argument("--verify", action="store_true", help="with VERIFY_HOOKS shadowed: 0 divergences + end state = pure")
        else:
            p.add_argument("scenario")
        p.add_argument("--target", choices=["win", "wine"], default=os.environ.get("RHOST_TARGET", "win"))
        p.add_argument("--frames", type=int)
        p.add_argument("--dump-at")
        p.add_argument("--hash-every", type=int)
        p.add_argument("--shot-at")
        p.add_argument("--hook")
        p.add_argument("--seed", type=int)
        p.add_argument("--show", action="store_true", help="visible window (default off-screen --quiet)")
        p.add_argument("--headless", action="store_true", help="fake devices (rh_dev.c)")
        p.add_argument("--extra", help="raw rhost.exe args")
        p.add_argument("-j", "--jobs", type=int, default=1)
        if name == "corpus":
            p.set_defaults(jobs=0)           # 0: up to 6
            p.add_argument("--heads", action="store_true", help="a scenario whose whole input begins a longer one is checked inside that one's run: a quarter of the frames")
        p.add_argument("--wine-timeout", type=int, default=1800)
        if name == "det":
            p.add_argument("-n", type=int, default=3)
            p.add_argument("--calibrate", action="store_true")
            p.add_argument("--keep-dumps", action="store_true")
            p.add_argument("--global", dest="global_list", action="store_true", help="--calibrate into the global volatile.txt")
        p.set_defaults(fn=fn)
    sp.add_parser("standalone-spec", help="the hook set build.sh builds into chantelise-standalone.exe").set_defaults(fn=cmd_standalone_spec)
    p = sp.add_parser("standalone-survey", help="the standalone's worklist (hybrid runs, every unhooked retail entry counted)")
    p.add_argument("scenarios", nargs="*")
    p.add_argument("--only", help="regex over scenario names")
    p.add_argument("--target", choices=["win", "wine"], default=os.environ.get("RHOST_TARGET", "win"))
    p.add_argument("--headless", action="store_true")
    p.add_argument("--survey-cap", type=int, default=1000)
    p.add_argument("--aggregate-only", action="store_true", help="re-rank the kept runs, run nothing")
    p.add_argument("--top", type=int, default=25)
    for k, v in (("frames", None), ("dump_at", None), ("hash_every", None), ("shot_at", None), ("hook", None), ("seed", None),
                 ("show", False), ("extra", None)):
        p.set_defaults(**{k: v})
    p.add_argument("-j", "--jobs", type=int, default=1)
    p.add_argument("--wine-timeout", type=int, default=3600)
    p.set_defaults(fn=cmd_survey)
    p = sp.add_parser("diff"); p.add_argument("a"); p.add_argument("b"); p.add_argument("--show", type=int, default=40)
    p.set_defaults(fn=cmd_diff)
    p = sp.add_parser("prune", help="old run dirs on Windows; --target wine: the local runs' dumps, logs kept"); p.add_argument("--hours", type=float, default=48)
    p.add_argument("--target", choices=["win", "wine"], default="win"); p.set_defaults(fn=cmd_prune)
    a = ap.parse_args()
    if getattr(a, "target", None) == "wine":
        own_memory()
    if "--standalone-lib" in (getattr(a, "extra", None) or "") and "--funcs" not in a.extra:     # which library functions stay: read from the run dir
        a.extra += " --funcs funcs.txt"
        FUNCS_FOR_RUNS[0] = write_funcs_txt(still_retail())
    sys.exit(a.fn(a) or 0)


if __name__ == "__main__":
    main()
