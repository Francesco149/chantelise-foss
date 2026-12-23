#!/usr/bin/env python3
"""daily_build.py: keeps the rolling `nightly` pre-release on GitHub at most a day behind master. It PUSHES master and PUBLISHES a build, so
it does nothing until the owner has said so once: `git config chantelise.dailybuild on` in the clone that may do it (not a file: a commit cannot
switch it on). Model: ../DioramaEngine/tools/ci/daily_build.py.

In this order, each a quiet end with one log line:
  1. the owner's switch   2. tools/ci/standalone_ready (committed gate record, PASS + PROVEN, of this source)   3. on master
  4. due: master is not what the newest nightly was built from, and that one is older than DAILY_BUILD_MAX_AGE_H (24) hours
  5. origin/master is an ancestor of master   6. tools/ci/build_all.sh green
then: push master (fast-forward only), `gh workflow run nightly.yml` (it checks 2. again, builds, publishes).

  python3 tools/ci/daily_build.py [--dry-run] [--force] [--rebuild]
--dry-run says what it would do, switch or not. --force ignores the age, --rebuild the sha; neither the switch nor the gate."""
import argparse
import datetime as dt
import json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
WORKFLOW = "nightly.yml"


def sh(*args, check=True):
    r = subprocess.run(args, cwd=ROOT, capture_output=True, text=True)
    if check and r.returncode:
        raise SystemExit(f"daily-build: {' '.join(args)}: {(r.stderr or r.stdout).strip()[-2000:]}")
    return r


def log(text):
    print(f"[{dt.datetime.now().astimezone():%Y-%m-%d %H:%M:%S %z}] daily-build: {text}", flush=True)


def why_not_due(a, head):
    runs = json.loads(sh("gh", "run", "list", "--workflow", WORKFLOW, "-L", "1", "--json", "createdAt,headSha,status,conclusion,databaseId", check=False).stdout or "[]")
    if not runs:
        return None
    r = runs[0]
    age = (dt.datetime.now(dt.timezone.utc) - dt.datetime.fromisoformat(r["createdAt"].replace("Z", "+00:00"))).total_seconds() / 3600
    name = f"build {r['databaseId']} of {r['headSha'][:8]}"
    if r["status"] != "completed":
        return f"{name} is {r['status']}"
    if r["headSha"] == head and not a.rebuild:
        return f"{name} ended with {r['conclusion']}: this sha is not built again (gh run view {r['databaseId']} --log-failed)"
    if r["conclusion"] == "success" and age < float(os.environ.get("DAILY_BUILD_MAX_AGE_H", "24")) and not a.force:
        return f"{name} is {age:.1f} h old"
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--force", action="store_true")
    ap.add_argument("--rebuild", action="store_true")
    a = ap.parse_args()
    on = sh("git", "config", "--get", "chantelise.dailybuild", check=False).stdout.strip() == "on"
    if not on and not a.dry_run:
        log("off: the owner has not switched it on (git config chantelise.dailybuild on)")
        return 0
    ready = sh(sys.executable, "tools/ci/standalone_ready", check=False)
    if ready.returncode:
        log((ready.stdout or ready.stderr).strip())
        return 0
    if sh("git", "rev-parse", "--abbrev-ref", "HEAD").stdout.strip() != "master":
        log("not on master")
        return 0
    head = sh("git", "rev-parse", "master").stdout.strip()
    why = why_not_due(a, head)
    if why:
        log(f"not due: {why}")
        return 0
    sh("git", "fetch", "-q", "origin", "master")
    if sh("git", "merge-base", "--is-ancestor", "origin/master", "master", check=False).returncode:
        log("origin/master has commits master lacks: someone must look")
        return 1
    ahead = sh("git", "rev-list", "--count", "origin/master..master").stdout.strip()
    if a.dry_run:
        log(f"would run build_all, push master ({ahead} commits, {head[:8]}) and start {WORKFLOW}" + ("" if on else "; the owner's switch is off"))
        return 0
    b = sh("bash", "tools/ci/build_all.sh", check=False)
    if b.returncode:
        log(f"build_all failed ({b.returncode}), nothing pushed:\n{(b.stdout + b.stderr)[-3000:]}")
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
