#!/usr/bin/env python3
"""summary.py RUNDIR..: the loads of loads.py / tour.py runs (RUNDIR/loads.tsv, play.txt, the product's log). One row per kind of load, ours and the original
apart by the directory's name (ours*, orig*): count, time, longest time without a new frame; then the runs that did not end well."""
import collections, glob, os, re, sys


def pct(v, p):
    return sorted(v)[min(len(v) - 1, int(p * len(v)))]


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    loads, bad, runs, logged, stalls = collections.defaultdict(list), [], collections.Counter(), [], collections.Counter()
    names = {0: "title", 1: "field", 6: "shop", 8: "world map", 9: "pause menu"}
    for d in sys.argv[1:]:
        who = "orig" if os.path.basename(d.rstrip("/")).startswith("orig") else "ours"
        runs[who] += 1
        play = open(os.path.join(d, "play.txt"), errors="replace").read()
        m = re.search(r"run\.sh: \w+ rc=(\d+)", play)
        if not m or m.group(1) != "0" or re.search(r"FAIL|HANG|had to kill", play):
            bad.append((d, (re.findall(r"(?:FAIL|HANG|Error).*", play) or [play[-200:]])[0][:200]))
        stalls[who] += len(re.findall(r"^stall:", play, re.M))
        if who == "ours":
            try:
                log = open(os.path.join(d, "chantelise-standalone.log"), errors="replace").read()
            except OSError:
                log = ""
            if "RESULT status=ok" not in log:
                bad.append((d, "no RESULT status=ok in the log"))
            logged += [(int(a), float(b)) for a, b in re.findall(r"^loader \w+: (\d+) ms .*?, ([\d.]+) at most", log, re.M)]
        try:
            rows = open(os.path.join(d, "loads.tsv")).read().splitlines()[1:]
        except OSError:
            rows = []
        for r in rows:
            n, at, ms, gap, fs, fm, s, mp = r.split("\t")
            fs, s = int(fs), int(s)
            kind = f"to {names.get(s, s)}" + (" (start of the program)" if int(n) == 1 and float(at) < 5 and s == 0 else "")
            loads[who, kind].append((int(ms), int(gap)))
            loads[who, "all"].append((int(ms), int(gap)))
    print("| program | load | n | time ms: median / 95% / most | longest frame ms: median / 95% / most |\n|---|---|---|---|---|")
    for (who, kind), v in sorted(loads.items()):
        t, g = [a for a, _ in v], [b for _, b in v]
        print(f"| {who} | {kind} | {len(v)} | {pct(t, .5)} / {pct(t, .95)} / {max(t)} | {pct(g, .5)} / {pct(g, .95)} / {max(g)} |")
    for who in runs:
        print(f"{who}: {runs[who]} runs (starts of the program), {stalls[who]} stalls over 250 ms outside a load")
    if logged:
        t, g = [a for a, _ in logged], [b for _, b in logged]
        print(f"the product's own log: {len(logged)} loader lines, time median {pct(t, .5)} most {max(t)}; waited at most: median {pct(g, .5):.0f} "
              f"95% {pct(g, .95):.0f} most {max(g):.0f} ms")
    for d, why in bad:
        print(f"NOT WELL: {d}: {why}")
    print(f"{len(bad)} not well")


main()
