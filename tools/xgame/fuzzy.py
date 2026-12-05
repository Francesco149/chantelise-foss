#!/usr/bin/env python3
"""fuzzy.py — tier F of the Chantelise↔Recettear crosswalk: game-code functions whose bytes differ.

Why: the exact tiers (crosswalk.py B/M/S/P) match ~100 % of the static libraries (D3DX8, libpng/zlib,
MSVC6 CRT: Chantelise 0x478c50..) but ~5 % of the game code below. Recettear's game code keeps frame
pointers (push ebp/mov ebp,esp) where Chantelise's mostly does not, so instruction sequences shift.
This tier scores codegen-robust features instead:
  K  immediate constants (non-address, not 0/1/-1; floats appear as their bit patterns via .rdata refs
     only, so they are not here)                         Jaccard
  I  imported-API call sequence (names, in order)        Jaccard on 2-grams + unigram set
  T  string literals (lower-cased, recet/chante/recettear/chantelise → GAME)   Jaccard
  N  mnemonic multiset minus frame/stack noise           weighted Jaccard
score = 0.35 K + 0.25 I + 0.25 T + 0.15 N over the features both sides have (a feature absent on
both sides drops out and the weights renormalise); a pair needs score >= --min (0.55), size within
2x, and must be each other's best. Output appends tier-F rows to $CHF_EPHE/xgame/crosswalk_fuzzy.tsv.
LEADS ONLY: confirm by reading both decompiles before relying on a pair.
"""
import argparse
import collections
import json
import os
import re

EPHE = os.environ.get("CHF_EPHE", "/mnt/ephemeral/chantelise-foss")
NOISE = {"push", "pop", "mov", "lea", "leave", "retn", "sub", "add", "nop", "int3", "align"}
GAMEW = re.compile(r"chantelise|recettear|chante|recet")


def parse_asm(ed, lo, hi):
    p = os.path.join(EPHE, "decompiled-ida", ed, "all_ida.asm")
    fns = {}
    cur = None
    for line in open(p, encoding="utf-8", errors="replace"):
        if not line.strip():
            cur = None
            continue
        va = int(line[:8], 16)
        if cur is None:
            cur = va
            fns[cur] = {"mn": collections.Counter(), "imp": []}
        body = line[10:]
        mn = body.split(None, 1)[0] if body.strip() else ""
        if mn not in NOISE:
            fns[cur]["mn"][mn] += 1
        if mn == "call" and "ds:" in body:
            fns[cur]["imp"].append(body.split("ds:", 1)[1].split(";")[0].strip())
    return {k: v for k, v in fns.items() if lo <= k < hi}


def jac(a, b):
    if not a and not b:
        return None
    return len(a & b) / len(a | b)


def wjac(a, b):
    if not a and not b:
        return None
    keys = set(a) | set(b)
    return sum(min(a[k], b[k]) for k in keys) / sum(max(a[k], b[k]) for k in keys)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--min", type=float, default=0.55)
    ap.add_argument("--chan-hi", type=lambda s: int(s, 0), default=0x478C50, help="end of Chantelise game code")
    ap.add_argument("--recet-hi", type=lambda s: int(s, 0), default=0x49097C, help="end of Recettear game code")
    a = ap.parse_args()
    fp = {}
    for ed in ("steam", "recet"):
        fp[ed] = {}
        for line in open(os.path.join(EPHE, "decompiled-ida", ed, "fingerprints.jsonl"), encoding="utf-8"):
            r = json.loads(line)
            fp[ed][r["va"]] = r
    done = set()
    xw = os.path.join(EPHE, "xgame", "crosswalk.tsv")
    used_r = set()
    for line in open(xw).readlines()[1:]:
        c, r = line.split("\t")[:2]
        done.add(int(c, 16))
        used_r.add(int(r, 16))
    A = parse_asm("steam", 0x401000, a.chan_hi)
    B = parse_asm("recet", 0x401000, a.recet_hi)

    def feats(ed, va, asm):
        r = fp[ed][va]
        imp = asm["imp"]
        return {"K": set(r["consts"]), "I": set(imp) | {(x, y) for x, y in zip(imp, imp[1:])},
                "T": {GAMEW.sub("GAME", s.lower()) for s in r["strs"]}, "N": asm["mn"], "size": r["size"]}

    FA = {va: feats("steam", va, x) for va, x in A.items() if va in fp["steam"] and va not in done and fp["steam"][va]["size"] >= 24}
    FB = {va: feats("recet", va, x) for va, x in B.items() if va in fp["recet"] and va not in used_r and fp["recet"][va]["size"] >= 24}
    # candidate generation: share a constant, an import, a string, or similar size+mnemonic profile
    inv = collections.defaultdict(set)
    for vb, f in FB.items():
        for k in f["K"]:
            inv[("K", k)].add(vb)
        for k in f["I"]:
            inv[("I", k)].add(vb)
        for k in f["T"]:
            inv[("T", k)].add(vb)
    W = {"K": 0.35, "I": 0.25, "T": 0.25, "N": 0.15}

    def score(fa, fb):
        if not (0.5 <= fa["size"] / fb["size"] <= 2.0):
            return 0.0
        tot = wsum = 0.0
        for k, w in W.items():
            s = wjac(fa[k], fb[k]) if k == "N" else jac(fa[k], fb[k])
            if s is None:
                continue
            tot += w * s
            wsum += w
        if wsum < 0.4:   # only the mnemonic profile: too weak alone
            return 0.0
        return tot / wsum

    best_a = {}
    cand_b = collections.defaultdict(list)
    for va, fa in FA.items():
        cands = set()
        for k in fa["K"]:
            s = inv.get(("K", k))
            if s and len(s) < 40:
                cands |= s
        for k in fa["I"]:
            s = inv.get(("I", k))
            if s and len(s) < 40:
                cands |= s
        for k in fa["T"]:
            cands |= inv.get(("T", k), set())
        sc = sorted(((score(fa, FB[vb]), vb) for vb in cands), reverse=True)
        if sc and sc[0][0] >= a.min:
            best_a[va] = sc[0]
            for s, vb in sc[:5]:
                cand_b[vb].append((s, va))
    rows = []
    for va, (s, vb) in sorted(best_a.items()):
        if max(cand_b[vb])[1] == va:
            rows.append((va, vb, "F", s))
    # tier G: call-graph — an unmatched pair whose callees map onto each other through the matching so
    # far (exact tiers + F + earlier G rounds); score = 0.6 callee-Jaccard + 0.4 feature score;
    # >= 2 shared mapped callees, mutual best, iterated to a fixpoint.
    m = {}
    for line in open(xw).readlines()[1:]:
        c, r = line.split("\t")[:2]
        m[int(c, 16)] = int(r, 16)
    for va, vb, t, s in rows:
        m[va] = vb
    callers_b = collections.defaultdict(set)
    for vb in FB:
        for x in fp["recet"][vb]["callees"]:
            callers_b[x].add(vb)
    for rnd in range(20):
        used = set(m.values())
        best = {}
        back = collections.defaultdict(list)
        for va, fa in FA.items():
            if va in m:
                continue
            mc = {m[x] for x in fp["steam"][va]["callees"] if x in m}
            if len(mc) < 2:
                continue
            cands = set()
            for x in mc:
                cands |= callers_b.get(x, set())
            sc = []
            for vb in cands:
                if vb in used:
                    continue
                cb = set(fp["recet"][vb]["callees"])
                inter = len(mc & cb)
                if inter < 2:
                    continue
                allc = len(set(fp["steam"][va]["callees"]) | cb) or 1
                g = inter / max(len(fp["steam"][va]["callees"]), len(cb), 1)
                f = score(fa, FB[vb])
                tot = 0.6 * g + 0.4 * f
                if tot >= 0.5 and 0.5 <= fa["size"] / FB[vb]["size"] <= 2.0:
                    sc.append((tot, vb))
            if sc:
                sc.sort(reverse=True)
                best[va] = sc[0]
                back[sc[0][1]].append((sc[0][0], va))
        new = 0
        for va, (s, vb) in best.items():
            if max(back[vb])[1] == va:
                m[va] = vb
                rows.append((va, vb, "G", s))
                new += 1
        if not new:
            break
    out = os.path.join(EPHE, "xgame", "crosswalk_fuzzy.tsv")
    n = len(rows)
    hist = collections.Counter("%s%.1f" % (t, s) for va, vb, t, s in rows)
    with open(out, "w") as o:
        o.write("chan_va\trecet_va\ttier\tscore\tchan_size\trecet_size\n")
        for va, vb, t, s in sorted(rows):
            o.write("%08x\t%08x\t%s\t%.3f\t%d\t%d\n" % (va, vb, t, s, FA[va]["size"], FB[vb]["size"]))
    gb = sum(fp["steam"][v]["size"] for v in A if v in fp["steam"])
    fb_ = sum(fp["steam"][int(l.split("\t")[0], 16)]["size"] for l in open(out).readlines()[1:])
    eb = sum(fp["steam"][v]["size"] for v in done if v < a.chan_hi)
    print("game code (< %#x): %d fns, %d bytes; exact tiers %d bytes (%.1f %%); fuzzy F+G %d fns, %d bytes (%.1f %%)"
          % (a.chan_hi, len(A), gb, eb, 100.0 * eb / gb, n, fb_, 100.0 * fb_ / gb))
    print("tier/score histogram:", dict(sorted(hist.items())))
    print("->", out)


if __name__ == "__main__":
    main()
