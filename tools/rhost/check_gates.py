#!/usr/bin/env python3
"""check_gates.py — every G_SITES row (rh_hooks.c, tools/rhost/ports/) against the disassembly (seconds; run it before a corpus gate).

  python3 tools/rhost/check_gates.py [FN_VA..]      # default: every function of the table

A row { site, function, offset } is right when offset = spdelta's depth at the site - 4 x the arguments the port passes there
(read from the src/*.c call: gcn / gcN / shoot / sound / effect; a call form it cannot read is counted, not judged). Also listed:
a site the port calls through a gate and the table lacks (it would stop a run with `site not in G_SITES`).
"""
import concurrent.futures, glob, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import portreg   # noqa: E402  tools/rhost/ports/*.json: the rows of the newer modules
# spdelta takes an indirect call for a stdcall one; these rows were derived by hand (0x45e2e0: wsprintfA through esi is cdecl, its 12
# bytes are still pushed at 0x45e3d1 and the paths after it)
BY_HAND = {0x45e3d1: 0x220, 0x45e406: 0x214, 0x45e499: 0x214,
           0x45f35f: 0x164, 0x45f47c: 0x144,
           0x43ae2c: 0x10, 0x43ae51: 0x10, 0x43ae7c: 0x10, 0x43aeb1: 0x10,
           0x4610f6: 0x208,
           0x4c35cd: 0x108, 0x4c361c: 0x108, 0x4c362e: 0x108, 0x4c36ef: 0x10,
           0x4c7647: 0x258, 0x4c7668: 0x258, 0x4c767f: 0x258, 0x4c8580: 0x1d4}   # printf, scanf: the number functions, through their table, are cdecl; qsort: the comparator, through a pointer, is cdecl (spdelta --pops SITE=0);   # 0x45efa0: two wsprintfA (0x1c bytes) still pushed; after COM calls spdelta cannot size
# callees that return in st0: through a plain gate the value stays on the x87 stack (2026-12-19: four text calls, caught before a commit)
IN_ST0 = {0x466d00, 0x4676e0, 0x46c890, 0x41b7e0, 0x45d550}
HELPERS = {"shoot": 3, "sound": 1, "effect": 7, "effect_n": 7}   # ai.c's: (site, ..) with a fixed argument count


def port_args():
    """site VA -> argument count, from the port's gate calls"""
    out = {}
    for f in glob.glob(os.path.join(ROOT, "src", "*.c")):
        s = open(f).read()
        for m in re.finditer(r"\bgc[tr]?([0-9])\(\s*(0x4[0-9a-f]{5})u?\s*,", s):
            out[int(m[2], 16)] = int(m[1])
        for m in re.finditer(r"\bgcn\(\s*(0x4[0-9a-f]{5})u?\s*,[^,]+,\s*(\d+)\s*,", s):
            out[int(m[1], 16)] = int(m[2])
        if os.path.basename(f) == "ai.c":
            for m in re.finditer(r"\b(%s)\(\s*(0x4[0-9a-f]{5})u?\s*," % "|".join(HELPERS), s):
                out[int(m[2], 16)] = HELPERS[m[1]]
    return out


def st0_left():
    """gate calls that would leave a callee's st0 behind: they need callf / gcf"""
    out = []
    for f in sorted(glob.glob(os.path.join(ROOT, "src", "*.c"))):
        for m in re.finditer(r"(?<!\w)(?:gc[tr]?[0-9n]|g_gate\.call)\(\s*(0x4[0-9a-f]{5})u?\s*,\s*0x(4[0-9a-f]{5})u?", open(f).read()):
            if int(m[2], 16) in IN_ST0:
                out.append(f"{os.path.basename(f)}: {m[1]} -> 0x{m[2]}")
    return out


def depths(fn):
    t = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "ida", "spdelta.py"), hex(fn), *portreg.spdelta_args(fn)], capture_output=True, text=True).stdout
    return fn, {int(a, 16): int(d, 16) for a, d in re.findall(r"^([0-9a-f]{8})\s+depth\s+(0x[0-9a-f]+)", t, re.M)}


def main():
    src = open(os.path.join(HERE, "rh_hooks.c")).read()
    tab = src.split("static const gsite G_SITES[] = {", 1)[1].split("\n};", 1)[0]
    tab = re.sub(r"/\*.*?\*/", "", tab, flags=re.S)
    rows, odd = [], []
    for r in re.findall(r"\{([^{}]*)\}", tab):
        try:                                     # any C spelling of the three numbers: 0x8, 0, -4, (uint32_t)-4
            v = [int(re.sub(r"\(\w+\)|[uU\s]", "", x), 0) for x in r.split(",")]
            rows.append((v[0], v[1], v[2]))
        except (ValueError, IndexError):
            odd.append(r.strip())
    if odd:
        print(f"check_gates: {len(odd)} rows not understood, e.g. {{ {odd[0]} }}"); return 2
    rows += portreg.gates()
    only = {int(a, 16) for a in sys.argv[1:]}
    if only:
        rows = [r for r in rows if r[1] in only]
    args, bad, unread = port_args(), 0, 0
    with concurrent.futures.ThreadPoolExecutor(4) as ex:
        dep = dict(ex.map(depths, sorted({r[1] for r in rows})))
    for site, fn, off in rows:
        d, n = dep[fn].get(site), args.get(site)
        if site in BY_HAND:
            if BY_HAND[site] != off:
                print(f"BAD  0x{site:x}: offset 0x{off:x}, by hand 0x{BY_HAND[site]:x}"); bad += 1
        elif d is None or n is None:
            unread += 1
        elif d - 4 * n != off:
            print(f"BAD  0x{site:x} in 0x{fn:x}: offset 0x{off:x}, depth 0x{d:x} - 4*{n} = 0x{d - 4 * n:x}"); bad += 1
    if not only:
        for site in sorted(set(args) - {r[0] for r in rows}):
            print(f"MISSING  0x{site:x}: called by the port, not in G_SITES"); bad += 1
        for what in st0_left():
            print(f"ST0  {what} returns in st0: use callf"); bad += 1
    print(f"check_gates: {len(rows)} rows, {len(rows) - unread} judged, {unread} not judged, {bad} bad")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
