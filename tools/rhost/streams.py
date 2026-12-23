#!/usr/bin/env python3
"""The drawing, retail against port: the running hash of every device call (the hash line's `stream=`), at every sample of two corpus runs.

usage: streams.py [--state] PURE_RUN_DIR PORT_RUN_DIR     (runs of one build: `corpus --check` and `corpus --check --hybrid`, wine --headless)

`--state`: the game state's hash (`sem=`) too, for runs no blessing holds (`--extra="--pin-cpu sse2"`).

State hashes do not see drawing: this is the only check of a function that only draws. Exit 0 = every sample of the pure run is in the
port's and equal; 1 = a difference, a missing sample or an unfinished run. A scenario the port run played inside a longer one (`corpus --heads`)
is compared there, up to the frame where their inputs part."""
import glob, os, re, sys

import rhost

HASH = re.compile(r"^hash f(\d+) .*stream=(\w+)", re.M)
BOTH = re.compile(r"^hash f(\d+) .*?sem=(\w+ .*stream=\w+)", re.M)


def both(text):
    """sample → (state, drawing)"""
    return {f: (rest.split()[0], rest.rsplit("stream=", 1)[1]) for f, rest in BOTH.findall(text)}


def main():
    args = sys.argv[1:]
    state = args[:1] == ["--state"]
    args = args[state:]
    if len(args) != 2:
        sys.exit(__doc__)
    pure, port = args
    logs = sorted(glob.glob(os.path.join(pure, "*", "rhost.log")))
    inside = rhost.contained(rhost.corpus_scenarios())
    total = bad = 0
    for f in logs:
        name = os.path.basename(os.path.dirname(f))
        g, head, upto = os.path.join(port, name, "rhost.log"), None, 0
        if not os.path.exists(g) and name in inside:
            head, upto = inside[name]
            g = os.path.join(port, head, "rhost.log")
        a = open(f, errors="replace").read()
        b = open(g, errors="replace").read() if os.path.exists(g) else ""
        x, y = (both(a), both(b)) if state else (dict(HASH.findall(a)), dict(HASH.findall(b)))
        if head:
            x = {k: v for k, v in x.items() if int(k) < upto}
        diff = [k for k in sorted(x, key=int) if k in y and x[k] != y[k]]
        missing = sum(k not in y for k in x)
        done = all("RESULT status=ok" in t for t in (a, b))
        total += len(x)
        bad += len(diff) + missing + (not done) + (not x)
        print(f"{name:22s} {len(x):4d} samples  {'equal' if not diff else 'DIFFER from f' + diff[0]}"
              f"{f', {missing} missing' if missing else ''}{f' (inside {head})' if head else ''}{'' if done else ' (not finished)'}")
    print(f"total {total} samples / {len(logs)} scenarios: {'all equal' if logs and not bad else f'{bad} problems'}")
    return 0 if logs and not bad else 1


if __name__ == "__main__":
    sys.exit(main())
