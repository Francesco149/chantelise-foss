#!/usr/bin/env python3
"""daily_build.py: when the `nightly` pre-release is over a day old and the program has changed since, a new one goes out (owner, 2026-12-23: as openrecet).
It PUSHES master and PUBLISHES a build. Run at every session start (CLAUDE.md) and by tools/git-hooks/post-commit and post-merge (in the background, log
.git/daily-build.log). Siblings: ../openrecet, ../DioramaEngine, the same file.

  python3 tools/ci/daily_build.py [--dry-run] [--force] [--rebuild]
exit 0  nothing to do, or done: one line says which
exit 3  DUE, but the gate has not passed on this source: the line says what to run. That is work for whoever reads it, not a notice
exit 1  something is wrong and someone must look

In this order: 1. the switch `git config chantelise.dailybuild on` (a clone without it never publishes)  2. on master  3. the last good build: older than
DAILY_BUILD_MAX_AGE_H (24) hours, none under way  4. the program changed since: what it is built from (standalone_ready INPUTS, texts aside) or the players' text
5. tools/ci/standalone_ready: the committed gate record is of this source  6. the proven exe is another one than the published  7. origin/master is an ancestor
8. tools/ci/build_all.sh green. Then: push master (fast-forward only), `gh workflow run nightly.yml` (checks 5. again, builds, publishes the proven file only).
--dry-run stops before 8. --force ignores the age, --rebuild also 4. and 6.; neither the switch nor the gate."""
import argparse
import datetime as dt
import importlib.machinery
import importlib.util
import json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
WORKFLOW = "nightly.yml"
PLAYERS_TEXT = "tools/standalone/RELEASE-README.txt"
CAP = "/opt/src/nix-lab/utils/cap-run.sh"


def sh(*args, check=True):
    r = subprocess.run(args, cwd=ROOT, capture_output=True, text=True)
    if check and r.returncode:
        raise SystemExit(f"daily-build: {' '.join(args)}: {(r.stderr or r.stdout).strip()[-2000:]}")
    return r


def log(text):
    print(f"[{dt.datetime.now().astimezone():%Y-%m-%d %H:%M:%S %z}] daily-build: {text}", flush=True)


def the_gate():
    """tools/ci/standalone_ready as a module: what the program is built from is said there, once"""
    loader = importlib.machinery.SourceFileLoader("standalone_ready", os.path.join(ROOT, "tools", "ci", "standalone_ready"))
    m = importlib.util.module_from_spec(importlib.util.spec_from_loader("standalone_ready", loader))
    sys.dont_write_bytecode = True
    loader.exec_module(m)
    return m


def changed(gate, since):
    """the files of the program that differ between a commit and HEAD"""
    names = sh("git", "diff", "--name-only", since, "HEAD", "--", *gate.INPUTS).stdout.split("\n")
    return [n for n in names if n and (n == PLAYERS_TEXT or not gate.document(n))]


def proven(gate, rev):
    r = sh("git", "show", f"{rev}:{gate.RECORD}", check=False)
    return json.loads(r.stdout).get("product") if r.returncode == 0 else None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--force", action="store_true")
    ap.add_argument("--rebuild", action="store_true")
    a = ap.parse_args()
    if sh("git", "config", "--get", "chantelise.dailybuild", check=False).stdout.strip() != "on":
        log("off in this clone (git config chantelise.dailybuild on)")
        return 0
    if sh("git", "rev-parse", "--abbrev-ref", "HEAD").stdout.strip() != "master":
        log("not on master")
        return 0
    head = sh("git", "rev-parse", "master").stdout.strip()
    r = sh("gh", "run", "list", "--workflow", WORKFLOW, "-L", "30", "--json", "createdAt,headSha,status,conclusion,databaseId", check=False)
    if r.returncode:                                         # no answer is no reason to publish
        log(f"GitHub does not answer: {r.stderr.strip()[-200:]}")
        return 0
    runs = json.loads(r.stdout or "[]")
    if runs and runs[0]["status"] != "completed":
        log(f"build {runs[0]['databaseId']} of {runs[0]['headSha'][:8]} is {runs[0]['status']}")
        return 0
    good, gate, what = next((x for x in runs if x["conclusion"] == "success"), None), the_gate(), "no build yet"
    if good:
        age = (dt.datetime.now(dt.timezone.utc) - dt.datetime.fromisoformat(good["createdAt"].replace("Z", "+00:00"))).total_seconds() / 3600
        name = f"the release (of {good['headSha'][:8]}, {age:.0f} h old)"
        if age < float(os.environ.get("DAILY_BUILD_MAX_AGE_H", "24")) and not (a.force or a.rebuild):
            log(f"not due: {name} is younger than a day")
            return 0
        files = changed(gate, good["headSha"])
        if not files and not a.rebuild:
            log(f"not due: the program has not changed since {name}")
            return 0
        what = f"{len(files)} files of the program changed since {name}"
    if runs and runs[0]["conclusion"] != "success" and runs[0]["headSha"] == head and not a.rebuild:
        log(f"build {runs[0]['databaseId']} of this very commit ended with {runs[0]['conclusion']}: gh run view {runs[0]['databaseId']} --log-failed; then a fix, or --rebuild")
        return 1
    dirty = [l for l in sh("git", "status", "--porcelain", "--", *gate.INPUTS).stdout.splitlines() if not gate.document(l[3:])]
    if dirty:
        log(f"DUE ({what}), but {len(dirty)} files of the program are not committed: commit them, then the gate")
        return 3
    why = gate.why_not(False)
    if why:
        log(f"DUE: {what}, and no gate has passed on this source ({why}).\n  Do it now: tools/job run -- tools/port/gate.sh (in the gate's worktree, ~20 min, alone), tools/ci/standalone_ready --record, "
            "commit the record,\n  bring it to master; then this script again (a commit or merge on master runs it too).")
        return 3
    if good and not a.rebuild and proven(gate, good["headSha"]) == proven(gate, "HEAD") and PLAYERS_TEXT not in files:
        log(f"not due: {what}, but the proven exe is the published one")
        return 0
    sh("git", "fetch", "-q", "origin", "master")
    if sh("git", "merge-base", "--is-ancestor", "origin/master", "master", check=False).returncode:
        log("origin/master has commits master lacks: someone must look")
        return 1
    ahead = sh("git", "rev-list", "--count", "origin/master..master").stdout.strip()
    if a.dry_run:
        log(f"DUE: {what}: would run build_all, push master ({ahead} commits, {head[:8]}) and start {WORKFLOW}")
        return 0
    log(f"DUE: {what}: build_all, push, {WORKFLOW} (some minutes)")
    b = sh(*((CAP, "-m", "4000") if os.path.exists(CAP) else ()), "bash", "tools/ci/build_all.sh", check=False)
    if b.returncode:
        log(f"build_all failed ({b.returncode}), nothing pushed:\n{(b.stdout + b.stderr)[-3000:]}")
        return 1
    built = sh(sys.executable, "tools/ci/standalone_ready", "--built", check=False)
    if built.returncode:
        log(f"nothing pushed: {built.stdout.strip()}")
        return 1
    if sh("git", "rev-parse", "master").stdout.strip() != head:
        log("master moved meanwhile: the next call takes it")
        return 0
    if ahead != "0":
        sh("git", "push", "origin", f"{head}:refs/heads/master")
        log(f"pushed master ({ahead} commits, {head[:8]})")
    sh("gh", "workflow", "run", WORKFLOW, "--ref", "master")
    log(f"started {WORKFLOW} for {head[:8]}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
