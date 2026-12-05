#!/usr/bin/env python3
"""gen_knowledge.py — the repo's RE knowledge as an IDA "knowledge pack" (JSON) for
tools/ida/chf_ida_export.py (kb=...). Forked from DioramaEngine's.

  python3 tools/ida/gen_knowledge.py -o knowledge.steam.json [--edition steam|recet]

Sources, strongest last (a later source overrides an earlier one at the same VA):
  1. LEADS (steam) Recettear names through the crosswalk ($CHF_EPHE/xgame/crosswalk.tsv, then
     crosswalk_fuzzy.tsv at lower rank): a Chantelise fn whose Recettear twin is named by openrecet
     (port provenance in ../openrecet/src, or an entry point in ../recettear-mod-loader/docs/ENGINE-MAP.md)
     → `r_<name>_<VA>` + comment "lead(recet:0x…, tier T)". Leads, never evidence (CLAUDE.md).
     (recet) the same openrecet names applied at their own VAs (reading the reference export).
  2. GLOBALS below: Chantelise singletons established in docs/findings (cite the finding).
  3. PORT   src/*.c provenance: a C function whose leading comment names exactly one
     `FUN_<va>` → that C name (a VA claimed by two port functions is skipped).
Every applied name keeps the VA suffix so grep-by-address still works.
"""
import argparse
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.path.join(ROOT, "src")
EPHE = os.environ.get("CHF_EPHE", "/mnt/ephemeral/chantelise-foss")
RECET = os.environ.get("OPENRECET", os.path.join(os.path.dirname(ROOT), "openrecet"))
ENGINE_MAP = os.path.join(os.path.dirname(ROOT), "recettear-mod-loader", "docs", "ENGINE-MAP.md")

# Established Chantelise engine globals: va -> (name, C type or None, finding that proves it)
GLOBALS = {
}

FUN = re.compile(r"\bFUN_([0-9a-fA-F]{8})\b")
DEFN = re.compile(r"^(?:[A-Za-z_][\w\*]*[\s\*]+)*\**([A-Za-z_]\w*)\s*\([^;]*$")  # col-0 definition head


def sanitize(s):
    return re.sub(r"[^A-Za-z0-9_]", "_", s.replace("::", "__"))


def port_names(src):
    """VA -> port C function name from provenance comments directly above definitions"""
    claims = {}
    if not os.path.isdir(src):
        return {}
    for fn in sorted(os.listdir(src)):
        if not fn.endswith(".c"):
            continue
        comment = []
        for line in open(os.path.join(src, fn), encoding="utf-8", errors="replace"):
            s = line.strip()
            if s.startswith(("/*", "*", "//")):
                comment.append(s)
                continue
            m = DEFN.match(line) if line[:1].isalpha() else None
            if m and comment and m.group(1) not in ("if", "while", "for", "switch", "return", "sizeof"):
                vas = set(FUN.findall(" ".join(comment)))
                if len(vas) == 1:
                    claims.setdefault(int(vas.pop(), 16), set()).add(m.group(1))
            if s:
                comment = []
    return {va: next(iter(n)) for va, n in claims.items() if len(n) == 1}


CALLSITE = re.compile(r"\b([A-Za-z_]\w*)\s*\([^;]*\)\s*;\s*/\*\s*(?:engine\s+|retail\s+)?FUN_([0-9a-fA-F]{8})\b[^*]*\*/")


def callsite_names(src):
    """VA -> C callee name from call sites tagged `foo(...);  /* FUN_<va> */` (one name per VA)"""
    claims = {}
    if not os.path.isdir(src):
        return {}
    for fn in sorted(os.listdir(src)):
        if fn.endswith(".c"):
            for line in open(os.path.join(src, fn), encoding="utf-8", errors="replace"):
                for m in CALLSITE.finditer(line):
                    if m.group(1) not in ("if", "while", "for", "switch", "return", "sizeof"):
                        claims.setdefault(int(m.group(2), 16), set()).add(m.group(1))
    return {va: next(iter(n)) for va, n in claims.items() if len(n) == 1}


def engine_map_names():
    """VA -> name from ENGINE-MAP table rows `| what | `0x4xxxxx` | …` (single-word-ish labels)"""
    out = {}
    if not os.path.exists(ENGINE_MAP):
        return out
    row = re.compile(r"^\|\s*([^|`]+?)\s*\|\s*`0x(4[0-9a-f]{5})`\s*\|")
    for line in open(ENGINE_MAP, encoding="utf-8"):
        m = row.match(line)
        if m and len(m.group(1)) <= 32:
            out[int(m.group(2), 16)] = sanitize(m.group(1).strip().lower())
    return out


def recet_names():
    names = engine_map_names()
    names.update(callsite_names(os.path.join(RECET, "src")))
    names.update(port_names(os.path.join(RECET, "src")))  # port names win over ENGINE-MAP labels
    return names


def crosswalk_leads(rnames):
    names, cmts = {}, {}
    for fn, rank in (("crosswalk_fuzzy.tsv", 0), ("crosswalk.tsv", 1)):
        p = os.path.join(EPHE, "xgame", fn)
        if not os.path.exists(p):
            print("note: %s missing — run tools/xgame/crosswalk.py && fuzzy.py" % p, file=sys.stderr)
            continue
        for line in open(p, encoding="utf-8"):
            f = line.rstrip("\n").split("\t")
            if f[0] == "chan_va":
                continue
            cva, rva, tier = int(f[0], 16), int(f[1], 16), f[2]
            extra = (" score " + f[3]) if rank == 0 else ""
            nm = rnames.get(rva)
            cmts[cva] = "lead(recet:0x%x, tier %s%s)%s" % (rva, tier, extra, (": " + nm) if nm else "")
            if nm:
                names[cva] = "r_%s_%X" % (nm, cva)
    return names, cmts


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-o", "--out", required=True)
    ap.add_argument("--edition", default="steam", choices=["steam", "recet"])
    a = ap.parse_args()
    names, cmts, gtypes = {}, {}, {}
    rnames = recet_names()
    if a.edition == "recet":
        for va, nm in rnames.items():
            names[va] = "%s_%X" % (nm, va)
            cmts[va] = "openrecet: %s" % nm
        n_leads = len(names)
    else:
        names, cmts = crosswalk_leads(rnames)
        n_leads = len(names)
        for va, (nm, ty, why) in GLOBALS.items():
            names[va] = nm
            cmts[va] = why
            if ty:
                gtypes[va] = ty
        for va, nm in port_names(SRC).items():
            names[va] = "%s_%X" % (nm, va)
            cmts[va] = "port: src/ %s" % nm + ("; " + cmts[va] if va in cmts else "")
    kb = {"names": {"%x" % k: v for k, v in sorted(names.items())},
          "cmts": {"%x" % k: v for k, v in sorted(cmts.items())},
          "gtypes": {"%x" % k: v for k, v in sorted(gtypes.items())},
          "protos": {}, "decls": ""}
    with open(a.out, "w", encoding="utf-8") as f:
        json.dump(kb, f, indent=0)
    print("knowledge[%s]: %d names (%d recet leads; %d openrecet names known), %d comments, %d typed globals -> %s" % (
        a.edition, len(names), n_leads, len(rnames), len(cmts), len(gtypes), a.out))


if __name__ == "__main__":
    main()
