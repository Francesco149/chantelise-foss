#!/usr/bin/env python3
"""The drawing, retail against port: the running hash of every device call (the hash line's `stream=`), at every sample of two corpus runs.

usage: streams.py PURE_RUN_DIR PORT_RUN_DIR     (runs of one build: `corpus --check` and `corpus --check --hybrid`, wine --headless)

State hashes do not see drawing: this is the only check of a function that only draws. Exit 0 = every sample of the pure run is in the
port's and equal; 1 = a difference, a missing sample or an unfinished run."""
import glob, os, re, sys

HASH = re.compile(r"^hash f(\d+) .*stream=(\w+)", re.M)


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    pure, port = sys.argv[1:]
    logs = sorted(glob.glob(os.path.join(pure, "*", "rhost.log")))
    total = bad = 0
    for f in logs:
        name = os.path.basename(os.path.dirname(f))
        g = os.path.join(port, name, "rhost.log")
        a = open(f, errors="replace").read()
        b = open(g, errors="replace").read() if os.path.exists(g) else ""
        x, y = dict(HASH.findall(a)), dict(HASH.findall(b))
        diff = [k for k in sorted(x, key=int) if k in y and x[k] != y[k]]
        missing = sum(k not in y for k in x)
        done = all("RESULT status=ok" in t for t in (a, b))
        total += len(x)
        bad += len(diff) + missing + (not done) + (not x)
        print(f"{name:22s} {len(x):4d} samples  {'equal' if not diff else 'DIFFER from f' + diff[0]}"
              f"{f', {missing} missing' if missing else ''}{'' if done else ' (not finished)'}")
    print(f"total {total} samples / {len(logs)} scenarios: {'all equal' if logs and not bad else f'{bad} problems'}")
    return 0 if logs and not bad else 1


if __name__ == "__main__":
    sys.exit(main())
