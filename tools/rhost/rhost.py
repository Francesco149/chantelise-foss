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
  python3 tools/rhost/rhost.py diff A.rhs B.rhs           # classify two state dumps (rhs.py)
  python3 tools/rhost/rhost.py prune [--hours 12]         # drop old Windows run dirs

`boot` = no trace (no input) from a fresh start; SCEN = tests/scenarios/<SCEN>/trace.jsonl (+ its savefile).
Targets: win (default; the queue runner in the desktop session: D3D needs it) or wine (local, Xvfb;
--headless = rh_dev.c's fake devices, no X). Results: $CHF_EPHE/rhost-runs/<batch>/<run>/ (wine: rhost-wine/runs/).
"""
import argparse
import datetime
import hashlib
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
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
SRCS = [os.path.join(HERE, f) for f in sorted(os.listdir(HERE)) if f.endswith((".c", ".h", ".sh"))]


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
    sh(["nix", "develop", ROOT, "--command", "bash", os.path.join(HERE, "build.sh")])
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
def scenario_inputs(name):
    """(trace path | None, save path | None) of a scenario; `boot` = none"""
    if name == "boot":
        return None, None
    d = os.path.join(SCEN, name)
    tr = os.path.join(d, "trace.jsonl")
    if not os.path.exists(tr):
        raise SystemExit(f"no scenario {name} ({tr})")
    save = None
    for line in open(tr):
        m = re.match(r'\s*\{\s*"savefile"\s*:\s*"([^"]+)"', line)
        if m:
            save = os.path.join(d, m.group(1))
    return tr, save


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


def prep_run(rdir, trace, save):
    os.makedirs(rdir)
    shutil.copy(INI, os.path.join(rdir, "chante.ini"))
    if os.path.exists(VOLATILE):
        shutil.copy(VOLATILE, rdir)
    inputs = []
    if save:
        shutil.copy(save, os.path.join(rdir, "save.dat"))
    if trace:
        shutil.copy(trace, os.path.join(rdir, "trace.jsonl"))
        inputs = ["--trace", "trace.jsonl"]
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


def wine_link(prefix):
    """drive_c/chf-rhost -> WINE_ROOT and WINE_ROOT/game -> GAME (the Windows layout, for identical paths)"""
    for link, target in ((os.path.join(prefix, "drive_c", "chf-rhost"), WINE_ROOT), (os.path.join(WINE_ROOT, "game"), GAME)):
        if os.path.islink(link) and os.readlink(link) == target:
            continue
        if os.path.lexists(link):
            raise SystemExit(f"wine layout: {link} exists and is not a link to {target}")
        os.makedirs(os.path.dirname(link), exist_ok=True)
        os.symlink(target, link)


def run_batch_wine(a, runs, tag, fetch):
    import concurrent.futures
    ensure_built()
    bdir_bin = os.path.join(WINE_ROOT, "bin", sha12(os.path.join(BUILD, "rhost.exe")))
    os.makedirs(bdir_bin, exist_ok=True)
    exe_l = os.path.join(bdir_bin, "rhost.exe")
    if not os.path.exists(exe_l):
        shutil.copy2(os.path.join(BUILD, "rhost.exe"), exe_l + ".new")
        os.replace(exe_l + ".new", exe_l)
    batch, bdir = new_batch(os.path.join(WINE_ROOT, "runs"), tag)
    prefix = WINE_PREFIX_HL if a.headless else WINE_PREFIX
    env = dict(os.environ, WINEPREFIX=prefix, WINEDEBUG="-all")
    # retail keeps absolute paths (the ini path, the CRT's _pgmptr): the same C:\chf-rhost\... on every host
    # (Windows: the real dir; wine: drive_c/chf-rhost -> WINE_ROOT, WINE_ROOT/game -> GAME), so they hash equal
    wine_link(prefix)
    z = lambda p: WROOT + p[len(WINE_ROOT):].replace("/", "\\") if p.startswith(WINE_ROOT + "/") else "Z:" + p.replace("/", "\\")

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
        # a finished run can hang in wine's teardown: the RESULT line is the end (20 s grace, then kill)
        t0, done_at = time.time(), None
        while p.poll() is None:
            time.sleep(1)
            if done_at is None and os.path.exists(log) and "\nRESULT " in open(log, errors="replace").read()[-4096:]:
                done_at = time.time()
            if (done_at and time.time() - done_at > 20) or time.time() - t0 > a.wine_timeout:
                os.killpg(p.pid, 9)
                break
        so.close()
        if xfd is not None:
            os.close(xfd)
        txt = open(log, errors="replace").read() if os.path.exists(log) else ""
        keep = [l for l in txt.splitlines() if re.search(r"^RESULT|FATAL|DIVERGE|hook-result", l)]
        return [f"=== {name}"] + (keep or ["(no RESULT: see rhost.log / stdout.txt)"])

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
        bad += sum(1 for r in rows if r[3] not in ("ext-ptr(both)", "ext-ptr(stale)", "volatile-addr"))
        learned |= {r[0] for r in rows if r[3] in ("ext-ptr(both)", "ext-ptr(stale)")}
    sems = {res.get(r[0], {}).get("state_sem") for r in runs}
    ok = not bad and len(sems) == 1 and None not in sems
    print(f"DETERMINISM {'PASS' if not bad else 'FAIL'}: {bad} non-pointer differing dwords; "
          f"semantic hashes: {len(sems)} distinct{' ' + next(iter(sems)) if len(sems) == 1 else ''}; "
          f"external-pointer slots seen: {len(learned)}")
    if a.calibrate and learned:
        old = set()
        if os.path.exists(VOLATILE):
            old = {int(l.split()[0], 16) for l in open(VOLATILE) if l.strip() and not l.startswith("#")}
        new = sorted(old | learned)
        with open(VOLATILE, "w") as f:
            f.write("# rhost volatile addresses: slots that hold system-DLL/COM pointers (masked in state_sem).\n"
                    "# Learned by `rhost.py det SCEN --calibrate` (only diffs that are external pointers in BOTH runs),\n"
                    "# on every target (win + wine): the union.\n")
            for v in new:
                f.write(f"{v:08x}\n")
        print(f"calibrated {VOLATILE}: {len(old)} → {len(new)} addresses (re-run det without --calibrate to check)")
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


def cmd_diff(a):
    rhs.diff(a.a, a.b, a.show)


def cmd_prune(a):
    win_disk_guard()
    print(ssh_win(f"$cut = (Get-Date).AddHours(-{a.hours}); $n = 0; Get-ChildItem {WROOT}\\runs -Directory | "
                  f"Where-Object {{ $_.LastWriteTime -lt $cut }} | ForEach-Object {{ Remove-Item $_.FullName -Recurse -Force; $n++ }}; "
                  f"\"pruned $n run dir(s)\"").strip())


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest="cmd", required=True)
    sp.add_parser("build").set_defaults(fn=cmd_build)
    sp.add_parser("stage").set_defaults(fn=cmd_stage)
    sp.add_parser("install-runner").set_defaults(fn=cmd_install_runner)
    for name, fn in (("run", cmd_run), ("det", cmd_det), ("headless-check", cmd_headless_check)):
        p = sp.add_parser(name)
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
        p.add_argument("--wine-timeout", type=int, default=1800)
        if name == "det":
            p.add_argument("-n", type=int, default=3)
            p.add_argument("--calibrate", action="store_true")
            p.add_argument("--keep-dumps", action="store_true")
        p.set_defaults(fn=fn)
    p = sp.add_parser("diff"); p.add_argument("a"); p.add_argument("b"); p.add_argument("--show", type=int, default=40)
    p.set_defaults(fn=cmd_diff)
    p = sp.add_parser("prune"); p.add_argument("--hours", type=float, default=12); p.set_defaults(fn=cmd_prune)
    a = ap.parse_args()
    sys.exit(a.fn(a) or 0)


if __name__ == "__main__":
    main()
