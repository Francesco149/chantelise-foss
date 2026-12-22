#!/usr/bin/env python3
"""tools/job — run a long command detached and never block one shell call longer than a budget.

Why: a subagent's prompt cache lives ~5 minutes. A tool call that blocks longer (a search, a queue wait, a corpus batch)
makes the agent's next turn re-read its whole context uncached. So no call should block past ~4 minutes: the command
runs detached (its own session: a Bash tool timeout never kills it, nor an ssh client talking to the Windows box), the
call streams its output until it ends or the budget runs out, and `job wait ID` picks up where the last call stopped.

    tools/job run [--budget S] [--label TEXT] -- CMD ARG..   # exit = CMD's exit code, or 75 (PENDING: still running)
    tools/job wait ID [--budget S]                           # the next part of ID's output; same exit codes
    tools/job stop ID                                        # end ID (SIGTERM to its session; rhost.py takes its wine runs along)
    tools/job ls                                             # recent jobs: id, state, age, label
    tools/job tail ID [-n N]                                 # the last N lines (does not move the wait cursor)

Budget: --budget, else $JOB_BUDGET, else 110 s (under the Bash tool's 120 s default timeout: [RD leg06] 150 s calls got backgrounded). Jobs: $CHF_EPHE/jobs/<id>/ (cmd.json, log, rc, pos).
`rd` does not use it (its commands return within the budget); wrap a long `rd search` in it."""
import argparse
import json
import os
import shutil
import signal
import subprocess
import sys
import time

PENDING = 75
EPHE = os.environ.get("CHF_EPHE", "/mnt/ephemeral/chantelise-foss")
JOBS = os.path.join(EPHE, "jobs")
CAP = "/opt/src/nix-lab/utils/cap-run.sh"
SLICE, SLICE_MB = "chf.slice", int(os.environ.get("CHF_MEM_MB", "9000"))      # ALL runs of this project together, whatever their own caps (2026-12-22: the machine ran out)
SLICE_CG = f"/sys/fs/cgroup/user.slice/user-{os.getuid()}.slice/user@{os.getuid()}.service/{SLICE}"


def project_slice():
    """the project's one hard memory limit: set it, and send every cap-run.sh of this process and its children there"""
    if os.environ.get("CAP_SLICE") != SLICE:
        subprocess.run(["systemctl", "--user", "set-property", "--runtime", SLICE, f"MemoryMax={SLICE_MB}M", "MemorySwapMax=0"], check=True)
        os.environ["CAP_SLICE"] = SLICE


def slice_free_mb():
    """what the project may still take: of its slice, and of the machine (4 GB stay free for everybody else)"""
    avail = next(int(l.split()[1]) // 1024 for l in open("/proc/meminfo") if l.startswith("MemAvailable:"))
    used = 0
    if os.path.exists(SLICE_CG + "/memory.current"):
        stat = dict(l.split() for l in open(SLICE_CG + "/memory.stat"))
        used = (int(open(SLICE_CG + "/memory.current").read()) - int(stat["inactive_file"]) - int(stat["active_file"])) >> 20
    return min(avail - 4000, SLICE_MB - used)


def budget(b=None):
    if b is not None:
        return float(b)
    return float(os.environ.get("JOB_BUDGET", "110"))


def _dir(jid):
    d = os.path.join(JOBS, jid)
    if not os.path.isdir(d):
        raise SystemExit(f"no job {jid!r} (tools/job ls)")
    return d


def start(argv, label=None, env=None, cwd=None, meta=None):
    """CMD detached → job id; output (stdout + stderr) in the job's log, exit code in rc once it ends"""
    project_slice()
    os.makedirs(JOBS, exist_ok=True)
    for j in os.listdir(JOBS):                                    # finished jobs older than 3 days go
        jd = os.path.join(JOBS, j)
        if os.path.exists(os.path.join(jd, "rc")) and time.time() - os.path.getmtime(os.path.join(jd, "rc")) > 3 * 86400:
            shutil.rmtree(jd, ignore_errors=True)
    if os.path.exists(CAP) and not any(os.path.basename(x) == "cap-run.sh" for x in argv):       # never without a hard memory cap; more: CMD's own cap-run.sh, or JOB_MEM
        label = label or " ".join(argv)[:120]
        argv = [CAP, "-m", os.environ.get("JOB_MEM", "8000"), "--"] + list(argv)
    jid = time.strftime("%m%d-%H%M%S") + f"-{os.getpid() % 100000:05d}"
    d = os.path.join(JOBS, jid)
    os.makedirs(d)
    info = {"argv": argv, "label": label or " ".join(argv)[:120], "cwd": cwd or os.getcwd(), "t0": time.time()}
    info.update(meta or {})
    json.dump(info, open(os.path.join(d, "cmd.json"), "w"))
    log, rc = os.path.join(d, "log"), os.path.join(d, "rc")
    sh = '"$@" >"$JOB_LOG" 2>&1 </dev/null; echo $? >"$JOB_RC.tmp"; mv "$JOB_RC.tmp" "$JOB_RC"'
    e = dict(env if env is not None else os.environ, CAP_SLICE=SLICE, JOB_LOG=log, JOB_RC=rc, JOB_ID=jid, PYTHONUNBUFFERED="1")
    p = subprocess.Popen(["sh", "-c", sh, "sh"] + list(argv), env=e, cwd=cwd, start_new_session=True,
                         stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    open(os.path.join(d, "pid"), "w").write(str(p.pid))
    return jid


def state(jid):
    """'done' (rc) | 'running' | 'lost' (no rc and the process is gone)"""
    d = _dir(jid)
    if os.path.exists(os.path.join(d, "rc")):
        return "done"
    try:
        os.kill(int(open(os.path.join(d, "pid")).read()), 0)
        return "running"
    except (OSError, ValueError):
        return "done" if os.path.exists(os.path.join(d, "rc")) else "lost"


def wait(jid, b=None, out=None, hint=None):
    """stream ID's output from the saved cursor until it ends (→ its exit code) or the budget runs out (→ PENDING)"""
    out = out or sys.stdout
    d = _dir(jid)
    log, posf, rcf = (os.path.join(d, f) for f in ("log", "pos", "rc"))
    pos = int(open(posf).read()) if os.path.exists(posf) else 0
    t_end, nap = time.time() + budget(b), 0.02

    def drain():
        nonlocal pos
        if not os.path.exists(log):
            return False
        with open(log, "rb") as f:
            f.seek(pos)
            chunk = f.read()
        if chunk:
            pos += len(chunk)
            out.write(chunk.decode("utf-8", "replace"))
            out.flush()
            open(posf, "w").write(str(pos))
        return bool(chunk)

    while True:
        done = os.path.exists(rcf)
        got = drain()
        if done:
            drain()
            try:
                return int(open(rcf).read().strip() or 1)
            except ValueError:
                return 1
        if state(jid) == "lost":
            print(f"\n[job {jid}: the process is gone without an exit code (killed? reboot?)]", file=sys.stderr)
            return 1
        if time.time() >= t_end:
            age = time.time() - json.load(open(os.path.join(d, "cmd.json")))["t0"]
            print(f"\n⏳ PENDING: job {jid} still running ({age:.0f} s so far); it keeps going detached. "
                  f"Continue with: {hint or 'tools/job wait ' + jid}  (do not sleep, do not re-run the command)",
                  file=sys.stderr)
            return PENDING
        nap = 0.02 if got else min(nap * 1.5, 0.5)
        time.sleep(min(nap, max(0.0, t_end - time.time())))


def stop(jid, grace=20):
    """SIGTERM to the job's process group, SIGKILL after `grace` s; records rc 143 → True if it was running"""
    if state(jid) != "running":
        return False
    pid = int(open(os.path.join(_dir(jid), "pid")).read())
    for sig in (signal.SIGTERM, signal.SIGKILL):
        try:
            os.killpg(pid, sig)
        except ProcessLookupError:
            break
        t = time.time() + grace
        while time.time() < t:
            try:
                os.killpg(pid, 0)
            except ProcessLookupError:
                break
            try:
                os.waitpid(pid, os.WNOHANG)
            except ChildProcessError:
                pass
            time.sleep(0.05)
        else:
            continue
        break
    rc = os.path.join(_dir(jid), "rc")
    if not os.path.exists(rc):
        open(rc, "w").write("143\n")
    return True


def run(argv, b=None, label=None, env=None, cwd=None, meta=None, hint=None):
    jid = start(argv, label=label, env=env, cwd=cwd, meta=meta)
    return wait(jid, b, hint=hint.replace("{id}", jid) if hint else None)


def jobs(newest=50):
    if not os.path.isdir(JOBS):
        return []
    return sorted(os.listdir(JOBS))[-newest:]


def running_for(key, value):
    """ids of running jobs whose cmd.json has KEY == VALUE (rd: the run a job holds)"""
    r = []
    for j in jobs(200):
        try:
            m = json.load(open(os.path.join(JOBS, j, "cmd.json")))
        except (OSError, ValueError):
            continue
        if m.get(key) == value and state(j) == "running":
            r.append(j)
    return r


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest="op", required=True)
    p = sp.add_parser("run"); p.add_argument("--budget", type=float); p.add_argument("--label"); p.add_argument("cmd", nargs=argparse.REMAINDER)
    p = sp.add_parser("wait"); p.add_argument("id"); p.add_argument("--budget", type=float)
    sp.add_parser("ls")
    p = sp.add_parser("stop"); p.add_argument("id")
    p = sp.add_parser("tail"); p.add_argument("id"); p.add_argument("-n", type=int, default=30)
    a = ap.parse_args()
    if a.op == "run":
        cmd = a.cmd[1:] if a.cmd[:1] == ["--"] else a.cmd
        if not cmd:
            raise SystemExit("job run -- CMD ARG..")
        jid = start(cmd, label=a.label)
        print(f"[job {jid}]", file=sys.stderr)
        sys.exit(wait(jid, a.budget))
    if a.op == "wait":
        sys.exit(wait(a.id, a.budget))
    if a.op == "stop":
        print(f"[job {a.id}: {'stopped' if stop(a.id) else state(a.id) + ' already'}]")
        return
    if a.op == "tail":
        lp = os.path.join(_dir(a.id), "log")
        lines = open(lp, errors="replace").read().splitlines() if os.path.exists(lp) else []
        print("\n".join(lines[-a.n:]))
        return
    for j in jobs():
        d = os.path.join(JOBS, j)
        try:
            m = json.load(open(os.path.join(d, "cmd.json")))
        except (OSError, ValueError):
            continue
        st = state(j)
        rc = open(os.path.join(d, "rc")).read().strip() if st == "done" else ""
        print(f"{j}  {st:7s} {rc:>3s}  {time.time() - m['t0']:7.0f}s  {m['label']}")


if __name__ == "__main__":
    main()
