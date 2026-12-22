#!/usr/bin/env python3
"""show.py — print one function from the IDA export by VA or name.

  python3 tools/ida/show.py 4d3850            # pseudocode
  python3 tools/ida/show.py 4d3850 --asm      # disassembly
  python3 tools/ida/show.py 4d3850 --xrefs    # callers / callees / data refs
  python3 tools/ida/show.py 4d3850 --raw      # objdump of the exe's own bytes: operand sizes explicit (IDA's listing
                                              # names a typed stack slot without `qword ptr`: a double reads like a float)
  python3 tools/ida/show.py ArchiveFile__Load # by (sub)name, first match
  --ed recet reads the Recettear reference export (default steam).
"""
import argparse, os, re, struct, subprocess, sys, tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import funcs as funcs_of   # noqa: E402

EPHE = os.environ.get("CHF_EPHE", "/mnt/ephemeral/chantelise-foss")


def load_funcs(d):
    return funcs_of.rows(os.path.basename(os.path.normpath(d)), d)


def resolve(funcs, key):
    try:
        va = int(key, 16)
        if va in funcs:
            return va
        best = max((v for v in funcs if v <= va), default=None)
        if best is not None and va < best + int(funcs[best][1]):
            return best
    except ValueError:
        pass
    for v, c in sorted(funcs.items()):
        if key in c[2]:
            return v
    sys.exit("no function matches %s" % key)


def listing(path, va, size):
    """the lines of a function IDA has none of: by address"""
    out = []
    with open(path, encoding="utf-8") as f:
        for line in f:
            m = re.match(r"([0-9a-f]{8})\s", line)
            if m and va <= int(m[1], 16) < va + size:
                out.append(line)
    return "".join(out)


def block(path, va, header):
    want = re.compile(header % va)
    out, on = [], False
    with open(path, encoding="utf-8") as f:
        for line in f:
            if want.search(line):
                on = True
            elif on and line.startswith("/* ===== "):
                break
            if on:
                out.append(line)
    return "".join(out)


def raw(va, size):
    exe = os.path.join(os.environ.get("CHF_GAME", "/mnt/ephemeral/chantelise-foss/game"), "chantelise.unpacked.exe")
    img = open(exe, "rb").read()
    pe = struct.unpack_from("<I", img, 0x3c)[0]
    nsec, opt = struct.unpack_from("<H", img, pe + 6)[0], struct.unpack_from("<H", img, pe + 20)[0]
    base = struct.unpack_from("<I", img, pe + 52)[0]
    for i in range(nsec):
        o = pe + 24 + opt + 40 * i
        vsize, sva, rsize, roff = struct.unpack_from("<IIII", img, o + 8)
        if base + sva <= va < base + sva + vsize:
            code = img[roff + va - base - sva:roff + va - base - sva + size]
            break
    else:
        sys.exit("%08x: not in the exe" % va)
    with tempfile.NamedTemporaryFile(suffix=".bin") as t:   # objdump needs a seekable file
        t.write(code); t.flush()
        out = subprocess.run(["objdump", "-D", "-b", "binary", "-mi386", "-Mintel", "--adjust-vma=0x%x" % va, t.name],
                             capture_output=True, check=True).stdout.decode()
    sys.stdout.write(out[out.index("%x:" % va) - 2:] if ("%x:" % va) in out else out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("key")
    ap.add_argument("--ed", default="steam")
    ap.add_argument("--asm", action="store_true")
    ap.add_argument("--xrefs", action="store_true")
    ap.add_argument("--raw", action="store_true")
    a = ap.parse_args()
    d = os.path.join(EPHE, "decompiled-ida", a.ed)
    funcs = load_funcs(d)
    va = resolve(funcs, a.key)
    c = funcs[va]
    if a.raw:
        return raw(va, int(c[1]))
    if a.xrefs:
        name = lambda x: funcs[int(x, 16)][2] if x and int(x, 16) in funcs else "?"
        print("%08x %s size=%s cc=%s proto=%s" % (va, c[2], c[1], c[4], c[8]))
        print("callers:", ", ".join("%s(%s)" % (x, name(x)) for x in c[6].split(",") if x))
        print("callees:", ", ".join("%s(%s)" % (x, name(x)) for x in c[7].split(",") if x))
        with open(os.path.join(d, "data_xrefs.tsv"), encoding="utf-8") as f:
            refs = sorted({(l.split("\t")[0], l.split("\t")[1], l.split("\t")[4].strip()) for l in f
                           if l.split("\t")[2] == "%08x" % va})
        print("data:", ", ".join("%s %s(%s)" % (k, t, n) for t, n, k in refs))
        return
    lost = {v: cut for v, _, _, cut in funcs_of.missed()} if a.ed == "steam" else {}
    if a.asm and va in lost:
        text = listing(os.path.join(d, "all_ida.asm"), va, int(c[1]))
        if int((text or "0").split()[0], 16) != va:
            print("; IDA's listing has not all of it (--raw does)", file=sys.stderr)
        sys.stdout.write(text)
    elif a.asm:
        lines = []
        with open(os.path.join(d, "all_ida.asm"), encoding="utf-8") as f:
            on = False
            for line in f:
                if line.startswith("%08x " % va):
                    on = True
                if on:
                    if line == "\n":
                        break
                    lines.append(line)
        sys.stdout.write("".join(lines))
    elif va in lost and not lost[va]:
        sys.exit("%08x: IDA made no function of it (tools/ida/missed.tsv), so there is no pseudocode: --asm" % va)
    else:
        va = lost.get(va) or va                            # a head IDA cut off: the pseudocode stands under what it left
        sys.stdout.write(block(os.path.join(d, "all_ida.c"), va, r"^/\* ===== .* @ 0x%08x "))


if __name__ == "__main__":
    main()
