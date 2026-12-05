#!/usr/bin/env python3
"""crosswalk.py — match Chantelise functions to Recettear's (the sibling EGS engine) by fingerprint.

Inputs: the two IDA exports made by the SAME exporter (tools/ida/ida.py export steam recet):
  $CHF_EPHE/decompiled-ida/{steam,recet}/fingerprints.jsonl (+ functions_ida.tsv for callees order)
  ../openrecet/docs/port-ledger.json (Recettear VA -> port status / src modules), optional.

Match tiers (a function is matched at most once, best tier first):
  B  identical masked bytes (address operands zeroed), unique on both sides
  M  identical mnemonic sequence + CFG shape (blocks/edges), unique on both sides
  S  same unique string-literal set (>= 1 string, unique on both sides) and size within 25 %
  P  propagated: a matched pair's callees, paired by call position when both lists have the same
     length and the pair's shapes agree (blocks equal, size within 25 %); iterated to a fixpoint
Everything is a LEAD for porting, not evidence: the port still verifies against Chantelise's own
retail code under rhost. Output (derived from the user's binaries: never commit the TSV):
  $CHF_EPHE/xgame/crosswalk.tsv   chan_va recet_va tier chan_size recet_size recet_status recet_src
  stdout                          the summary docs/findings/engine-overlap.md quotes
Usage: crosswalk.py [--min-size 8] [--ledger PATH] [--out PATH]
"""
import argparse
import collections
import json
import os
import sys

EPHE = os.environ.get("CHF_EPHE", "/mnt/ephemeral/chantelise-foss")
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def load(ed):
    p = os.path.join(EPHE, "decompiled-ida", ed, "fingerprints.jsonl")
    fs = {}
    for line in open(p, encoding="utf-8"):
        r = json.loads(line)
        fs[r["va"]] = r
    return fs


def uniq_index(fs, key):
    idx = collections.defaultdict(list)
    for va, r in fs.items():
        k = key(r)
        if k is not None:
            idx[k].append(va)
    return {k: v[0] for k, v in idx.items() if len(v) == 1}


def close(a, b, tol=0.25):
    return abs(a - b) <= tol * max(a, b, 1)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--min-size", type=int, default=8)
    ap.add_argument("--ledger", default=os.path.join(os.path.dirname(ROOT), "openrecet", "docs", "port-ledger.json"))
    ap.add_argument("--out", default=os.path.join(EPHE, "xgame", "crosswalk.tsv"))
    a = ap.parse_args()
    C, R = load("steam"), load("recet")
    keep = lambda r: r["size"] >= a.min_size and not r["thunk"]
    Cc = {k: v for k, v in C.items() if keep(v)}
    Rr = {k: v for k, v in R.items() if keep(v)}
    match, tier = {}, {}
    used_r = set()

    def take(c, r, t):
        if c in match or r in used_r:
            return False
        match[c] = r
        used_r.add(r)
        tier[c] = t
        return True

    keys = [
        ("B", lambda r: (r["bhash"], r["size"])),
        ("M", lambda r: (r["mhash"], r["nb"], r["ne"]) if r["ninsn"] >= 6 else None),
        ("S", lambda r: tuple(r["strs"]) if r["strs"] else None),
    ]
    for t, key in keys:
        ci = uniq_index({k: v for k, v in Cc.items() if k not in match}, key)
        ri = uniq_index({k: v for k, v in Rr.items() if k not in used_r}, key)
        for k, c in ci.items():
            r = ri.get(k)
            if r is None:
                continue
            if t == "S" and not close(Cc[c]["size"], Rr[r]["size"]):
                continue
            take(c, r, t)
    # propagate through ordered callee lists
    changed = True
    while changed:
        changed = False
        for c, r in list(match.items()):
            cl, rl = C[c]["callees"], R[r]["callees"]
            if len(cl) != len(rl):
                continue
            for x, y in zip(cl, rl):
                if x in match or y in used_r or x not in Cc or y not in Rr:
                    continue
                if Cc[x]["nb"] == Rr[y]["nb"] and close(Cc[x]["size"], Rr[y]["size"]):
                    changed |= take(x, y, "P")
    ledger = {}
    if os.path.exists(a.ledger):
        for f in json.load(open(a.ledger))["functions"]:
            ledger[int(f["va"], 16)] = (f["status"], ",".join(s.replace("src/", "") for s in f["src"] if s.endswith(".c")))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w") as o:
        o.write("chan_va\trecet_va\ttier\tchan_size\trecet_size\trecet_status\trecet_src\n")
        for c in sorted(match):
            r = match[c]
            st, src = ledger.get(r, ("", ""))
            o.write("%08x\t%08x\t%s\t%d\t%d\t%s\t%s\n" % (c, r, tier[c], C[c]["size"], R[r]["size"], st, src))
    # summary
    def stats(fs, matched):
        n = len(fs); b = sum(v["size"] for v in fs.values())
        mn = sum(1 for k in fs if k in matched); mb = sum(fs[k]["size"] for k in fs if k in matched)
        return n, b, mn, mb
    lib_c = {k for k, v in Cc.items() if v["lib"]}
    n, b, mn, mb = stats(Cc, match)
    print("Chantelise functions (>= %d B, no thunks): %d, %d code bytes" % (a.min_size, n, b))
    print("matched to Recettear: %d functions (%.1f %%), %d bytes (%.1f %%)" % (mn, 100.0 * mn / n, mb, 100.0 * mb / b))
    tc = collections.Counter(tier.values())
    print("by tier: " + ", ".join("%s=%d" % (t, tc[t]) for t in "BMSP"))
    gl = {k: v for k, v in Cc.items() if k not in lib_c}
    n2, b2, mn2, mb2 = stats(gl, match)
    print("game code only (FLIRT lib excluded): %d fns, %d/%d matched (%.1f %%), bytes %.1f %%" % (n2, mn2, n2, 100.0 * mn2 / max(n2, 1), 100.0 * mb2 / max(b2, 1)))
    rn = len(Rr); rm = len(used_r)
    print("Recettear functions with a Chantelise twin: %d / %d (%.1f %%)" % (rm, rn, 100.0 * rm / rn))
    if ledger:
        sc = collections.Counter(ledger.get(r, ("?", ""))[0] for r in used_r)
        print("their openrecet status: " + ", ".join("%s=%d" % kv for kv in sc.most_common()))
        mods = collections.Counter()
        for r in used_r:
            for m in ledger.get(r, ("", ""))[1].split(","):
                if m:
                    mods[m] += 1
        print("openrecet modules most shared: " + ", ".join("%s=%d" % kv for kv in mods.most_common(25)))
    print("-> %s" % a.out)


if __name__ == "__main__":
    main()
