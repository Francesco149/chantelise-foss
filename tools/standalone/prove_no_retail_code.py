#!/usr/bin/env python3
"""prove_no_retail_code.py: a standalone run executes no retail code, and our binary holds none of retail's bytes.

`rhost.exe --standalone` maps the DATA sections of the user's own exe only; the code range is INT3 plus a 5-byte `jmp` into the
port at every ported entry (tools/rhost/rh_sa.c). This tool derives the claims again from the files, independently of the C side.
Forked 2026-12-22 from DioramaEngine's (itself from OpenSummoners').

  1. image: the copy rule (headers + every section without CNT_CODE / MEM_EXECUTE) takes no code: the copied sections are not
     executable and hold no function IDA knows
  2. bytes: our binary holds no 16-byte window of retail's sections; windows with no information of their own (boring()) and ASCII text the
     code has to spell (texty()) aside, and spans that say next to nothing (thin()). Code: a shared span must stay below 128 bytes and cover no whole retail function (the same C, the
     same encoding: listed). Data: none at all; every span is listed with our symbol and the functions that read retail's object
     (D3DX = from 0x47f000 on, else the game). A table belongs into src/ as RETAIL_STATIC (src/retail_data.h): then the bytes come
     from the user's exe. Spans in the harness' own objects (build/rhost/host: public GUIDs, format numbers) are listed, not counted: a
     product has none of them
  0. product: (chantelise-standalone.exe) the program itself: nothing executable in the game's range, the hook set, no way to map code; and no span of 2. is excused
  3. audit: (--audit RUN/standalone_audit.txt, repeatable) what the run wrote after sealing the image, before the first instruction

  python3 tools/standalone/prove_no_retail_code.py [--exe F] [--binary B ..] [--spans F] [--audit A ..]  |  --no-game (0. alone)
Exit 0 = every check that ran passes."""
import argparse
import bisect
import collections
import csv
import hashlib
import os
import re
import struct
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
EPHE = os.environ.get("CHF_EPHE", "/mnt/ephemeral/chantelise-foss")
IDA = os.path.join(EPHE, "decompiled-ida", "steam")
RETAIL = os.path.join(EPHE, "game", "chantelise.unpacked.exe")
RETAIL_SHA256 = "4f531e11c80efbe6bf6b65b74e9ba4e8149aad339350bdf8d23383c903437634"   # docs/reference/vendor-exe.md
LIB_LO = 0x47f000                                                                       # the static libraries: D3DX, libpng, libjpeg, zlib, CRT
SCN_CODE, SCN_EXEC = 0x20, 0x20000000
RETAIL_LO, RETAIL_HI = 0x400000, 0xbe8b000                                              # the game's image without .bind
PRODUCT = "chantelise-standalone.exe"
TABLES = ((0x47eb60, 256, 256), (0x47e120, 164, 272))                                   # address, rows, bytes of the state they describe
WIN = 16
MAXRUN = 128

SECS = (".text", ".rdata", ".data", ".data1")                                             # .rsrc: pictures and strings of the resource part, read by Windows

results = []


def check(name, ok, detail=""):
    results.append((name, ok))
    print(f"{'PASS' if ok else 'FAIL'}  {name}" + (f"\n      {detail}" if detail and not ok else ""), flush=True)


def info(msg):
    print(f"info  {msg}", flush=True)


def skip(msg):
    print(f"skip  {msg}", flush=True)


def pe(path):
    b = open(path, "rb").read()
    o = struct.unpack_from("<I", b, 0x3c)[0]
    nsec = struct.unpack_from("<H", b, o + 6)[0]
    optsz = struct.unpack_from("<H", b, o + 20)[0]
    ib, = struct.unpack_from("<I", b, o + 52)
    size_img, = struct.unpack_from("<I", b, o + 80)
    subsys, dllch = struct.unpack_from("<HH", b, o + 92)
    secs = []
    for i in range(nsec):
        s = o + 24 + optsz + 40 * i
        name = b[s:s + 8].rstrip(b"\0").decode("latin1")
        vs, va, rs, rp = struct.unpack_from("<IIII", b, s + 8)
        ch, = struct.unpack_from("<I", b, s + 36)
        secs.append(dict(name=name, va=ib + va, vs=vs or rs, rs=rs, rp=rp, raw=b[rp:rp + min(rs, vs or rs)], ch=ch))
    return dict(path=path, data=b, ib=ib, size=size_img, subsys=subsys, dllch=dllch, secs=secs)


def is_code(s):
    return bool(s["ch"] & (SCN_CODE | SCN_EXEC))


def ida_functions():
    p = os.path.join(IDA, "functions_ida.tsv")
    if not os.path.exists(p):
        return None
    out = []
    for r in csv.reader(open(p), delimiter="\t"):
        if re.match(r"^[0-9a-f]{8}$", r[0]):
            out.append((int(r[0], 16), int(r[1]), r[2], r[3] == "1"))
    return sorted(out)


def ida_data_users():
    """retail data object VA → the functions that reference it (data_xrefs.tsv)"""
    p = os.path.join(IDA, "data_xrefs.tsv")
    if not os.path.exists(p):
        return None
    users = collections.defaultdict(set)
    for r in csv.reader(open(p), delimiter="\t"):
        if len(r) > 2 and re.match(r"^[0-9a-f]{8}$", r[0]) and re.match(r"^[0-9a-f]{8}$", r[2]):
            users[int(r[0], 16)].add(int(r[2], 16))
    return users


def symbols(path):
    try:
        out = subprocess.run(["i686-w64-mingw32-nm", "-n", path], capture_output=True, text=True).stdout
    except OSError:
        return [], []
    syms = []
    for line in out.splitlines():
        f = line.split()
        if len(f) == 3:
            syms.append((int(f[0], 16), f[2]))
    return syms, [s[0] for s in syms]


def sym_at(syms, keys, va):
    i = bisect.bisect_right(keys, va) - 1
    return syms[i][1].lstrip("_") if i >= 0 else "?"


# ------------------------------------------------------------------ 0. the product exe
def check_product(path):
    rel = os.path.relpath(path, ROOT)
    img = pe(path)
    check(f"product: {rel} is a GUI program at 0x{img['ib']:x}, fixed base", img["subsys"] == 2 and img["ib"] == 0x100000 and not img["dllch"] & 0x40,
          f"subsystem {img['subsys']} base {img['ib']:x} dllcharacteristics {img['dllch']:04x}")
    ex = [s for s in img["secs"] if s["ch"] & SCN_EXEC]
    check("product: everything executable in it is ours and ends below the game's image (" + ", ".join(f"{s['name']} {s['va']:08x}..{s['va'] + s['vs']:08x}" for s in ex) + ")",
          bool(ex) and all(s["va"] + s["vs"] <= RETAIL_LO for s in ex))
    over = [s for s in img["secs"] if s["va"] < RETAIL_HI and s["va"] + s["vs"] > RETAIL_LO]
    check(f"product: the game's range {RETAIL_LO:08x}..{RETAIL_HI:08x} is empty room in it (.bss: no bytes in the file, not executable)",
          len(over) == 1 and over[0]["rs"] == 0 and not over[0]["ch"] & SCN_EXEC and over[0]["va"] <= RETAIL_LO and over[0]["va"] + over[0]["vs"] >= RETAIL_HI,
          "; ".join(f"{s['name']} {s['va']:08x}+{s['vs']:x} raw {s['rs']}" for s in over))
    m = re.search(rb"(replace:[a-z0-9_]+(?:,replace:[a-z0-9_]+)*)\0", img["data"])
    want = harness().standalone_spec()
    check(f"product: the hook set built in is the gate's and the clock ({want.count(',') + 1} names)", bool(m) and m[1].decode() == want, "build again: tools/rhost/build.sh")
    # the source: compiled -DRH_PRODUCT, the copy of a code section is not there at all
    d = os.path.join(ROOT, "tools", "rhost")
    pre = subprocess.run(["i686-w64-mingw32-gcc", "-E", "-P", "-DRH_PRODUCT", "-DCHF_RHOST", "-I", d, os.path.join(d, "retail_map.h")], capture_output=True, text=True).stdout
    body = re.sub(r"\s+", " ", pre[pre.find("static int retail_map("):])
    skips = re.search(r"\bif \(code\) \{ memset\(base \+ sec\[i\]\.VirtualAddress, 0xCC, [^;]*\); continue; \} if \(raw\) memcpy\(", body)
    objs = sorted(o[:-2] for o in os.listdir(os.path.join(ROOT, "build", "rhost", "product")) if o.endswith(".o"))
    check("product: no way to map the game's code: as the preprocessor hands it over, retail_map fills every code section with INT3 and goes on; host files in it: " + " ".join(objs),
          bool(skips) and body.count("memcpy(base + sec[i]") == 1 and "-DRH_PRODUCT -c -o" in open(os.path.join(d, "build.sh")).read())


# ------------------------------------------------------------------ 1. the image rule
def check_image(exe, funcs):
    text = [s for s in exe["secs"] if is_code(s)]
    copied = [s for s in exe["secs"] if not is_code(s)]
    info(f"the exe: copied {', '.join(s['name'] for s in copied)} (+ headers); never copied: "
         f"{', '.join(s['name'] for s in text)}")
    check("image: every copied section of the exe is data, not executable", all(not is_code(s) for s in copied))
    if funcs is None:
        skip(f"image: IDA functions not found ({IDA}): the function-in-a-copied-section test")
    else:
        hits = [(va, n, s["name"]) for va, sz, n, _ in funcs for s in copied if va < s["va"] + s["vs"] and va + sz > s["va"]]
        check(f"image: no IDA function (of {len(funcs)}) lies in a copied section", not hits,
              "; ".join(f"{n}@{va:08x} in {sec}" for va, n, sec in hits[:10]))

    def dens(raw):
        return raw.count(b"\x55\x8b\xec") / max(1, len(raw)) * (1 << 20)
    info("prologue 55 8B EC per MB: " + ", ".join(f"{s['name']} {dens(s['raw']):.1f}" for s in text + copied))
    return text


# ------------------------------------------------------------------ 2. retail bytes in our binaries
def lane_ap(w, k):
    """w is a slice of an arithmetic progression of k-byte little-endian integers (any phase: the lanes cut at the window's
    edges continue it)"""
    m = (1 << (8 * k)) - 1
    for p in range(k):
        full = [int.from_bytes(w[o:o + k], "little") for o in range(p, len(w) - k + 1, k)]
        if len(full) < 2:
            continue
        d = (full[1] - full[0]) & m
        if any((full[i + 1] - full[i]) & m != d for i in range(len(full) - 1)):
            continue
        first = (full[0] - d) & m          # the lane the window's head cuts into, then the run past its tail
        exp = first.to_bytes(k, "little")[k - p:] if p else b""
        for i in range(len(full) + 1):
            exp += ((full[0] + i * d) & m).to_bytes(k, "little")
        if exp[:len(w)] == w:
            return True
    return False


def boring(w):
    """a window with (next to) no information of its own — a 2-parameter pattern a compiler or a table of counters makes
    anywhere: <= 3 distinct bytes (fill, runs of 0 / 0xff); <= 2 distinct steps between neighbours (a run, a byte-wise
    progression with one plateau: MSVC's switch index bytes 00 00 01 02 ..); a slice of a progression of 16- / 32-bit
    integers (an identity order { 0, 1, 2 .. } as int32); or one <= 64-bit scalar among zeros (every non-zero byte inside one
    8-byte run: compiler-pooled literals next to alignment fill, 0.02f, the double 44.1)"""
    if len(set(w)) <= 3:
        return True
    if len({(w[i + 1] - w[i]) & 0xff for i in range(len(w) - 1)}) <= 2:
        return True
    if lane_ap(w, 2) or lane_ap(w, 4):
        return True
    nz = [i for i, c in enumerate(w) if c]
    return nz[-1] - nz[0] < 8


def texty(w):
    """a window of text — the names and format strings the code has to spell: (a) printable ASCII (+ NUL / tab /
    newlines) but <= 3 bytes, with >= 4 letters (an import's hint + name, API / file names), or (b) printable ASCII /
    NUL / tab / newlines only, at least half of it non-NUL, letters or not ("%02d:%02d:%03d", "* %s - %s *": strings are
    dense, a table of small floats / ints — 3 NULs in 4 — is not). Shift-JIS text is not text here: retail's messages
    are read from the user's exe like any other data."""
    p = sum(1 for c in w if 0x20 <= c < 0x7f or c in (0, 9, 10, 13))
    if p >= WIN - 3 and sum(1 for c in w if 0x41 <= c <= 0x5a or 0x61 <= c <= 0x7a) >= 4:
        return True
    return p == len(w) and sum(1 for c in w if c) >= WIN // 2


def thin(b):
    """a whole span that says no more than one 64-bit number: at most 8 bytes that are not 0 (1, 3, 2 as integers; -30.0f behind a zero). A long table of small
    numbers has more of them and counts"""
    return sum(1 for c in b if c) <= 8


def harness_symbols():
    """the names defined in the harness' objects, local ones too"""
    d, out = os.path.join(ROOT, "build", "rhost", "host"), set()
    for o in sorted(os.listdir(d)) if os.path.isdir(d) else ():
        if o.endswith(".o"):
            out |= {n.lstrip("_") for _, n in symbols(os.path.join(d, o))[0]}
    return out


def check_bytes(exe, funcs, paths, spans_out=None):
    secs = {s["name"]: s for s in exe["secs"]}
    idx = {}
    for name in SECS:
        s = secs[name]
        r = s["raw"]
        for o in range(len(r) - WIN + 1):
            w = r[o:o + WIN]
            if w not in idx and not boring(w) and not texty(w):
                idx[w] = (name, o)
    info(f"retail windows indexed: {len(idx)} distinct {WIN}-byte windows of {" ".join(SECS)} (low-entropy and text aside)")
    starts = [f[0] for f in funcs] if funcs else []
    users = ida_data_users()
    objs = sorted(users) if users else []
    fname = {f[0]: f[2] for f in funcs} if funcs else {}

    def in_func(va):
        i = bisect.bisect_right(starts, va) - 1
        return i >= 0 and va < funcs[i][0] + funcs[i][1]

    def code_bytes(va, n):
        return sum(1 for v in range(va, va + n) if in_func(v)) if funcs else n

    def whole_fn(va, n):
        if not funcs:
            return None
        i = bisect.bisect_left(starts, va)
        while i < len(funcs) and funcs[i][0] < va + n:
            if funcs[i][1] >= 16 and funcs[i][0] + funcs[i][1] <= va + n:
                return funcs[i]
            i += 1
        return None

    def provenance(va):
        if not users:
            return "?", ""
        i = bisect.bisect_right(objs, va) - 1
        if i < 0:
            return "?", ""
        u = users[objs[i]]
        kind = "library" if u and all(x >= LIB_LO for x in u) else "game"
        return kind, f"obj {objs[i]:08x} read by {','.join(sorted(fname.get(x, f'{x:x}') for x in u)[:2])}"

    for path in paths:
        host = set() if os.path.basename(path) == PRODUCT else harness_symbols()      # nothing is excused in the product
        if not os.path.exists(path):
            skip(f"bytes: {path} not built")
            continue
        img = pe(path)
        syms, keys = symbols(path)
        code, data, few, theirs = [], [], [], []
        for s in img["secs"]:
            raw = s["raw"]
            o = 0
            while o < len(raw) - WIN + 1:
                t = idx.get(raw[o:o + WIN])
                if t is None:
                    o += 1
                    continue
                rs = secs[t[0]]["raw"]
                n = WIN
                while o + n < len(raw) and t[1] + n < len(rs) and raw[o + n] == rs[t[1] + n]:
                    n += 1
                k = 0
                while o - k > 0 and t[1] - k > 0 and raw[o - k - 1] == rs[t[1] - k - 1]:
                    k += 1
                sp = (s["va"] + o - k, t[0], secs[t[0]]["va"] + t[1] - k, n + k)
                # code: retail's side is .text and either IDA has a function there or ours is executable too (code
                # against code: IDA's function list has gaps, e.g. 0x4c20c5); else data (a switch table in .text)
                if t[0] == ".text" and (is_code(s) or code_bytes(sp[2], sp[3])):
                    code.append(sp)
                elif thin(rs[t[1] - k:t[1] + n]):
                    few.append(sp)
                else:
                    (theirs if sym_at(syms, keys, sp[0]) in host else data).append(sp)
                o += n
        rel = os.path.relpath(path, ROOT)
        long_ = [sp for sp in code if sp[3] >= MAXRUN]
        whole = [(sp, whole_fn(sp[2], sp[3])) for sp in code if whole_fn(sp[2], sp[3])]
        check(f"bytes: {rel} ({len(img['data']) >> 10} KB): no span shared with retail code is >= {MAXRUN} B or a whole "
              f"retail function ({len(code)} short spans, {sum(sp[3] for sp in code)} B, longest "
              f"{max((sp[3] for sp in code), default=0)} B)", not long_ and not whole,
              "; ".join(f"ours {sp[0]:08x} = retail {sp[2]:08x} +{sp[3]}" for sp in long_[:6]) +
              "; ".join(f" whole {f[2]}@{f[0]:08x}" for _, f in whole[:6]))
        by = collections.defaultdict(list)
        for sp in code:
            by[sym_at(syms, keys, sp[0])].append(sp)
        if code:
            info("  code spans by our function (the same C, the same encoding): " +
                 "; ".join(f"{fn} {len(v)}x <={max(x[3] for x in v)} B" for fn, v in sorted(by.items(), key=lambda kv: -len(kv[1]))[:12]))
        if spans_out:
            with open(spans_out, "w") as f:
                f.write("# ours\tsymbol\tretail_sec\tretail_va\tbytes\tkind\tobject\n")
                for sp in sorted(data):
                    kind, why = provenance(sp[2])
                    f.write(f"{sp[0]:08x}\t{sym_at(syms, keys, sp[0])}\t{sp[1]}\t{sp[2]:08x}\t{sp[3]}\t{kind}\t{why}\n")
            info(f"  data spans written to {spans_out}")
        if few or theirs:
            info(f"  not counted: {len(few)} spans of at most 8 bytes that are not 0; {len(theirs)} in the harness: " + " ".join(sorted({sym_at(syms, keys, sp[0]) for sp in theirs})))
        tot = collections.Counter()
        rows = collections.defaultdict(lambda: [0, 0, None])
        for sp in data:
            kind, why = provenance(sp[2])
            tot[kind] += sp[3]
            r = rows[(sym_at(syms, keys, sp[0]), kind)]
            r[0] += 1; r[1] += sp[3]; r[2] = r[2] or (sp, why)
        check(f"bytes: {rel}: no 16-byte window of retail data — {len(data)} spans, "
              f"{sum(sp[3] for sp in data)} B (" + ", ".join(f"{k} {v} B" for k, v in tot.most_common()) + ")",
              not data, "transcribed tables: " + "; ".join(
                  f"{sym} [{kind}] {n}x {b} B (ours {ex[0]:08x} = retail {ex[1]} {ex[2]:08x}, {why})"
                  for (sym, kind), (n, b, (ex, why)) in sorted(rows.items(), key=lambda kv: -kv[1][1])[:25])
              + ("; …" if len(rows) > 25 else ""))


# ------------------------------------------------------------------ 3. a run's audit
def harness():
    sys.path.insert(0, os.path.join(ROOT, "tools", "rhost"))
    import rhost   # noqa: E402
    return rhost


def hook_set():
    rhost = harness()
    return {re.sub(r"^replace:", "", h) for h in rhost.HYBRID_HOOKS.split(",")} if isinstance(rhost.HYBRID_HOOKS, str) else set(rhost.HYBRID_HOOKS)



def check_tables(exe, funcs):
    """the two tables DirectInput's library put into the code section, the only thing taken from there (rh_sa.c TABLES)"""
    text = next(s for s in exe["secs"] if s["name"] == ".text")
    rdata = next(s for s in exe["secs"] if s["name"] == ".rdata")
    bad = []
    for lo, n, size in TABLES:
        for k in range(n):
            guid, off, kind, flags = struct.unpack_from("<4I", text["raw"], lo - text["va"] + 16 * k)
            if (guid and not rdata["va"] <= guid < rdata["va"] + rdata["rs"]) or off >= size or kind & 0x7f000000 or flags > 0x800:
                bad.append(f"{lo + 16 * k:08x}")
        bad += [f[2] for f in funcs or () if not f[2].startswith("nullsub") and f[0] < lo + 16 * n and f[0] + f[1] > lo]      # IDA takes the c3 of an object's number for an empty function
    check("image: the two tables taken from the code section (" + ", ".join(f"{lo:08x}..{lo + 16 * n:08x}" for lo, n, _ in TABLES) +
          ") are DirectInput's lists of objects, every row, and no function", not bad, " ".join(bad[:8]))


def check_audit(path, funcs):
    lines = open(path, errors="replace").read().splitlines()
    kv, ranges, thunks, tables = {}, [], [], []
    for l in lines:
        f = l.split()
        if not f or l.startswith("#"):
            continue
        if f[0] == "range":
            a, b = f[2].split("..")
            ranges.append((f[1], int(a, 16), int(b, 16), int(f[4], 16), f[5]))
        elif f[0] == "table":
            tables.append(tuple(int(x, 16) for x in f[1].split("..")))
        elif f[0] == "thunk":
            thunks.append((int(f[1], 16), f[4] if len(f) > 4 else "?"))
        else:
            kv.setdefault(f[0], f[1:])
    tag = os.path.relpath(path, ROOT) if path.startswith(ROOT) else path
    check(f"audit {tag}: verdict OK", kv.get("verdict") == ["OK"], " ".join(kv.get("verdict", ["missing"])))
    badr = [r for r in ranges if (r[3] & (SCN_CODE | SCN_EXEC)) and r[4] == "copied"]
    check(f"audit: {len(ranges)} ranges taken from the file, every copied one data (code sections: CODE-not-copied)",
          ranges and not badr, "; ".join(f"{r[0]} {r[1]:08x}" for r in badr))
    check("audit: from the code section only DirectInput's two tables", tables == [(lo, lo + 16 * n) for lo, n, _ in TABLES], str(tables))
    cr = kv.get("code_range", [])
    other = int(cr[cr.index("other") + 1]) if "other" in cr else -1
    check(f"audit: the code range is INT3 but for {len(thunks)} entry thunks (other bytes: {other})", other == 0)
    rw = kv.get("retail_text_windows_compared", [])
    same = int(rw[rw.index("identical") + 1]) if "identical" in rw else -1
    cmp_ = rw[0] if rw else "?"
    check(f"audit: no 16-byte window of retail .text in memory ({cmp_} compared, identical {same})", same == 0)
    check("audit: nothing executable outside the code range", kv.get("exec_outside_code_range") == ["0"])
    info("audit: dep " + " ".join(kv.get("dep", [])) + "; exe " + " ".join(kv.get("exe", [])[:1]))
    names = {n for _, n in thunks}
    want = hook_set()
    missing = sorted(want - names)
    # a template's copies share one name (one row each): names are compared, not counts
    check(f"audit: the thunks are the gate's hook set ({len(names)} names / {len(thunks)} thunks; spec {len(want)})",
          not missing, f"not thunked: {missing[:12]}")
    if funcs:
        fvas = {f[0] for f in funcs}
        noent = [(va, n) for va, n in thunks if va not in fvas]
        info(f"audit: {len(noent)} thunks at entries IDA did not define as functions: " +
             " ".join(f"{n}@{va:x}" for va, n in noent[:8]))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--exe", default=RETAIL, help="the user's exe, unpacked (tools/setup/unsteamstub21.py)")
    ap.add_argument("--binary", action="append", help="our exe (repeatable; default rhost.exe and chantelise-standalone.exe of build/rhost)")
    ap.add_argument("--audit", action="append", default=[], help="a run's standalone_audit.txt (repeatable)")
    ap.add_argument("--spans", help="write every retail-data span here (TSV: ours, symbol, retail VA, ..)")
    ap.add_argument("--no-game", action="store_true", help="the product's own checks only: what a machine without the game can prove (CI)")
    a = ap.parse_args()
    if a.no_game:
        p = os.path.join(ROOT, "build", "rhost", PRODUCT)
        check_product(p) if os.path.exists(p) else check(f"product: {p} is built", False)
        return verdict()
    funcs = ida_functions()
    h = hashlib.sha256(open(a.exe, "rb").read()).hexdigest()
    check(f"image: {a.exe} is the supported build (sha256 {h[:16]}..)", h == RETAIL_SHA256)
    exe = pe(a.exe)
    check_image(exe, funcs)
    check_tables(exe, funcs)
    bins = a.binary or [os.path.join(ROOT, "build", "rhost", n) for n in ("rhost.exe", PRODUCT)]
    for p in bins:
        if os.path.basename(p) == PRODUCT:
            check_product(p) if os.path.exists(p) else check(f"product: {p} is built", False)
    check_bytes(exe, funcs, bins, a.spans)
    for p in a.audit:
        check_audit(p, funcs) if os.path.exists(p) else check(f"audit {p} exists", False)
    return verdict()


def verdict():
    nfail = sum(1 for _, ok in results if not ok)
    print(f"\n{'PROVEN' if not nfail else 'NOT PROVEN'}: {len(results) - nfail}/{len(results)} checks pass", flush=True)
    return 1 if nfail else 0


if __name__ == "__main__":
    sys.exit(main())
