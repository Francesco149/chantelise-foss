#!/usr/bin/env python3
"""check_all_ported.py — is there code of the game nobody ported? The exe itself is asked, not IDA's list of functions.

  python3 tools/port/check_all_ported.py [-v]        # exit 1: an entry without a port row and without a reason (tools/port/no_row.tsv)
  python3 tools/port/check_all_ported.py --size VA    # how far the code from VA goes, for a line of tools/ida/missed.tsv

Walks the machine code from the entry point, WinMain and every code pointer in initialised data (tables of functions, static constructors) through
calls, jumps, jump tables and code addresses in instructions (window procedures, threads). An ENTRY = the target of a call, of a pointer, or of a jump out of its function.
Each entry in the game's range must have a row in rh_hooks.c or tools/rhost/ports/, or a line in no_row.tsv. An entry in no function at all
(IDA's and tools/ida/missed.tsv) is reported as such: 14 map scripts went unseen that way until 2026-12-22, reached by tail jumps only.
Of the libraries it counts what still runs as retail's code: tools/rhost/still_retail.tsv without what has a port row by now."""
import argparse, bisect, os, re, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path[:0] = [os.path.join(ROOT, "tools", "ida"), os.path.join(ROOT, "tools", "rhost")]
import funcs      # noqa: E402
import portreg    # noqa: E402

LO, HI = 0x401000, 0x47F000                                # the game's own code (docs/plans/libraries.md)
TEXT_HI = 0x4D1000
WINMAIN = 0x4662A0
EXE = os.path.join(os.environ.get("CHF_GAME", os.path.join(funcs.EPHE, "game")), "chantelise.unpacked.exe")
REASONS = os.path.join(HERE, "no_row.tsv")


class Code:
    def __init__(self):
        self.b = open(EXE, "rb").read()
        pe = struct.unpack_from("<I", self.b, 0x3C)[0]
        n, opt = struct.unpack_from("<H", self.b, pe + 6)[0], struct.unpack_from("<H", self.b, pe + 20)[0]
        self.start = 0x400000 + struct.unpack_from("<I", self.b, pe + 40)[0]
        head = [pe + 24 + opt + 40 * i for i in range(n)]
        self.sections = [struct.unpack_from("<IIII", self.b, h + 8) for h in head]
        self.data = [s for h, s in zip(head, self.sections) if self.b[h:h + 8].rstrip(b"\0") in (b".rdata", b".data", b".data1")]      # .rsrc is pictures
        self.ins = {}
        self.sweep(LO, TEXT_HI)

    def read(self, va, n):
        for size, rva, raw, off in self.sections:
            if rva <= va - 0x400000 < rva + raw:
                at = off + va - 0x400000 - rva
                return self.b[at:at + min(n, rva + raw - (va - 0x400000))]
        return b""

    def dword(self, va):
        b = self.read(va, 4)
        return struct.unpack("<I", b)[0] if len(b) == 4 else None

    def sweep(self, a, b):
        t = subprocess.run(["objdump", "-d", "-w", "-M", "intel", f"--start-address={a:#x}", f"--stop-address={b:#x}", EXE], capture_output=True, text=True, check=True).stdout
        for m in re.finditer(r"^\s*([0-9a-f]+):\t((?:[0-9a-f]{2} )+)\s*\t(.*)$", t, re.M):
            self.ins.setdefault(int(m[1], 16), (len(m[2].split()), m[3].split("#")[0].strip()))

    def at(self, va):
        """(length, text); objdump's sweep loses its place in the tables between functions: again from here then"""
        if va not in self.ins:
            self.sweep(va, va + 0x200)
        return self.ins.get(va, (1, "(bad)"))


class Walk:
    def __init__(self):
        self.code, self.fns = Code(), {va: int(c[1] or 0) for va, c in funcs.rows().items()}
        self.starts = sorted(self.fns)
        self.entries, self.odd = {}, []                     # entry → {what leads to it}

    def owner(self, va):
        """the function va is in; None in a gap between functions"""
        k = bisect.bisect_right(self.starts, va) - 1
        return self.starts[k] if k >= 0 and va < self.starts[k] + max(1, self.fns[self.starts[k]]) else None

    def gap(self, va):
        return bisect.bisect_right(self.starts, va)

    def table(self, at):
        out = []
        while (v := self.code.dword(at)) is not None and LO <= v < TEXT_HI and len(out) < 512:
            out.append(v)
            at += 4
        return out

    def body(self, fn):
        """walk one function → (its instructions' addresses, [(target, how)])"""
        mine, out, todo, home = set(), [], [fn], self.owner(fn)

        def inside(t):
            if t in self.fns:
                return t == fn
            return self.owner(t) == home if home is not None else self.owner(t) is None and self.gap(t) == self.gap(fn)

        def go(t, how):
            if inside(t):
                todo.append(t)
            elif self.owner(t) not in (None, t):            # a tail two functions share: walked as part of this one too
                self.odd.append(f"0x{fn:x} {how} the middle of 0x{self.owner(t):x} (0x{t:x})")
                todo.append(t)
            else:
                out.append((t, how))
        while todo:
            va, last = todo.pop(), ""
            while va not in mine:
                if va != fn and va in self.fns:
                    if last != "call":                      # after a call at a function's end nothing runs: it does not return
                        out.append((va, "runs on into"))
                    break
                n, t = self.code.at(va)
                op, _, arg = t.partition(" ")
                arg = arg.strip()
                if last == "call" and op in ("nop", "int3"):
                    break
                mine.add(va)
                near = re.fullmatch(r"0x([0-9a-f]+)", arg)
                if op == "(bad)":
                    self.odd.append(f"0x{fn:x}: no code at 0x{va:x}")
                    break
                if op == "call" and near:
                    out.append((int(near[1], 16), "calls"))
                elif op.startswith(("j", "loop")) and near:
                    go(int(near[1], 16), "jumps to")
                elif tab := re.search(r"\*4\+0x([0-9a-f]+)\]", arg) if op in ("jmp", "call") else None:
                    for v in self.table(int(tab[1], 16)):
                        go(v, "jumps by table to") if op == "jmp" else out.append((v, "calls by table"))
                elif op in ("mov", "push", "cmp", "lea", "add"):
                    if m := re.search(r"(?:^|,)0x([0-9a-f]{6})$", arg):
                        out.append((int(m[1], 16), "names"))
                if op.startswith("ret") or op in ("jmp", "int3"):
                    break
                last, va = op, va + n
        return mine, out

    def pointer(self, v):
        """can this number be the address of a function?"""
        return LO <= v < TEXT_HI and (v in self.fns or self.owner(v) is None and self.code.at(v)[1].split()[0] not in ("nop", "int3", "(bad)") and self.code.read(v - 1, 1) in b"\x90\xcc\xc3\0")

    def run(self):
        todo = [(self.code.start, "the exe's entry point"), (WINMAIN, "WinMain")]
        for size, rva, raw, off in self.code.data:
            for k, v in enumerate(struct.unpack_from(f"<{raw // 4}I", self.code.b, off)):
                if self.pointer(v):
                    todo.append((v, f"data 0x{0x400000 + rva + 4 * k:x}"))
        self.reached = 0
        while todo:
            va, how = todo.pop()
            if va in self.entries:
                self.entries[va].add(how)
                continue
            self.entries[va] = {how}
            mine, out = self.body(va)
            self.reached += len(mine)
            todo += [(t, f"0x{va:x} {h}") for t, h in out if LO <= t < TEXT_HI and (h != "names" or self.pointer(t))]


def rows():
    """{va: name} of every port row"""
    s = open(os.path.join(ROOT, "tools", "rhost", "rh_hooks.c")).read()
    for name, va in re.findall(r"#define (VA_\w+)\s+0x([0-9a-f]+)u", "".join(open(os.path.join(ROOT, "tools", "rhost", f)).read() for f in ("rhost.h", "retail_map.h")) + s):
        s = s.replace(f", {name},", f", 0x{va}u,")
    out = {int(v, 16): n for n, v in re.findall(r'\{ "(\w+)", 0x([0-9a-f]+)u', s)}
    out.update((int(v, 16), "evt_cmds") for v in re.findall(r"\bCMD\(\d+, 0x([0-9a-f]+)u", s))
    return {**out, **{f.va: f.name for f in portreg.functions()}}


def reasons():
    out = {}
    for line in open(REASONS, encoding="utf-8"):
        if line.strip() and not line.startswith("#"):
            vas, why = line.rstrip("\n").split("\t")
            out.update((int(va, 16), why) for va in vas.split())
    return out


def kept(have):
    """tools/rhost/still_retail.tsv against the rows → (functions, bytes, [what is wrong])"""
    known, n, size, bad = funcs.rows(), 0, 0, []
    for line in open(os.path.join(ROOT, "tools", "rhost", "still_retail.tsv"), encoding="utf-8"):
        if not line.strip() or line.startswith("#"):
            continue
        va, sz, name, who = line.rstrip("\n").split("\t")
        v = int(va, 16)
        if v not in have:
            n, size = n + 1, size + int(sz)
        if v < HI or v not in known or known[v][1:3] != [sz, name]:
            bad.append(f"still_retail.tsv: {va} {sz} {name} is no such function of the libraries")
    return n, size, bad


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("-v", action="store_true", help="also: jumps into the middle of another function, reasons in use")
    ap.add_argument("--size", metavar="VA")
    a = ap.parse_args()
    w = Walk()
    if a.size:
        va = int(a.size, 16)
        mine, out = w.body(va)
        end = max(x + w.code.at(x)[0] for x in mine)
        print(f"0x{va:x}: {len(mine)} instructions, up to 0x{end:x}: {end - va} bytes; leads to " + ", ".join(sorted({f"0x{t:x}" for t, _ in out})))
        return 0
    w.run()
    have, why = rows(), reasons()
    mine = sorted(v for v in w.entries if v < HI)
    bare = [v for v in mine if v not in have]
    bad = []
    for v in bare:
        if v in why:
            if a.v:
                print(f"no row  0x{v:x}: {why[v]}")
            continue
        n = w.fns.get(v)
        what = f"{n} bytes" if n else "in no function of IDA's or of tools/ida/missed.tsv"
        bad.append(f"0x{v:x} has no port row and no reason: {what}; {', '.join(sorted(w.entries[v])[:3])}")
    bad += [f"0x{v:x} is in no function of IDA's or of tools/ida/missed.tsv (add it: --size)" for v in mine if v in have and v not in w.fns]
    bad += [f"no_row.tsv: 0x{v:x} {'has a row' if v in have else 'is not reached'}: take it out" for v in why if v in have or v not in w.entries]
    if a.v:
        for x in w.odd:
            print("odd    ", x)
        idle = [v for v in w.fns if LO <= v < HI and v not in w.entries]
        print(f"functions nothing leads to: {len(idle)}, without a row: {' '.join(hex(v) for v in idle if v not in have) or 'none'}")
    n, size, wrong = kept(have)
    bad += wrong
    for x in bad:
        print("BAD ", x)
    print(f"libraries: {n} functions, {size} bytes still retail's in a --standalone-lib run")
    print(f"check_all_ported: {len(mine)} entries of the game, {len(mine) - len(bare)} with a port row, {len(bare) - sum(v not in why for v in bare)} without one for a reason, {len(bad)} bad")
    return 1 if bad or len(mine) < 900 else 0


if __name__ == "__main__":
    sys.exit(main())
