#!/usr/bin/env python3
"""portreg.py — the registry of port modules: tools/rhost/ports/<module>.json, one file per module of src/.

  python3 tools/rhost/portreg.py gen DIR     # build.sh: the fragments rh_hooks.c includes, into DIR (build/rhost)
  python3 tools/rhost/portreg.py ls          # modules, functions, gate rows

rhost.py (VERIFY_HOOKS / HYBRID_HOOKS), check_gates.py, check_eax.py and tools/port/pb read it too: a new module is new files only.
Numbers are strings ("0x4c80db", "-0x4"). Format: tools/port/README.md. Anything not understood stops the build.
"""
import glob, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
DIR = os.path.join(HERE, "ports")
RET = ("eax", "void", "st0", "set")
FN_KEYS = {"name", "va", "call", "ret", "pops", "noeax", "entry", "steal", "jsite", "stride", "hybrid", "replace_only", "buf", "aligned"}
MOD_KEYS = {"title", "sources", "headers", "functions", "gates", "static"}


def num(s):
    if not isinstance(s, str) or not re.fullmatch(r"-?0x[0-9a-f]+", s):
        raise ValueError(f"{s!r}: want a string like \"0x4c80db\"")
    return int(s, 16)


class Fn:
    def __init__(self, d):
        odd = set(d) - FN_KEYS
        if odd:
            raise ValueError(f"{d.get('name')}: unknown keys {sorted(odd)}")
        self.name, self.va, self.call = d["name"], num(d["va"]), d["call"]
        self.ret = d.get("ret", "eax")            # eax: compared; void: EAX dead; st0: a double; set: `call` is a statement that sets r itself
        self.pops = d.get("pops", 0)
        self.noeax = d.get("noeax", self.ret in ("void", "st0"))
        self.fret = self.ret == "st0"
        self.entry, self.steal = d.get("entry", False), d.get("steal", 0)
        self.jsite = num(d["jsite"]) if "jsite" in d else 0
        self.replace_only = d.get("replace_only", "")   # why it has no shadow (files, devices)
        self.stride = 0 if self.replace_only or (d.get("entry") and not d.get("steal")) else d.get("stride", 1)   # every Nth call compared; 0: not in VERIFY_HOOKS (no shadow can enter a function reached through a pointer only)
        self.hybrid = d.get("hybrid", True)
        self.buf = num(d["buf"]) if "buf" in d else 0          # g_gate.buf: the frame depth of its lowest local the port uses
        self.aligned = d.get("aligned", False)                 # push ebp; mov ebp, esp; and esp, -8 (true) or -16 (16): offsets count from the aligned base
        if not re.fullmatch(r"[a-z][a-z0-9_]*", self.name) or self.ret not in RET or not 0x401000 <= self.va < 0x4d1000:
            raise ValueError(f"{self.name}: bad name, va or ret")
        if self.aligned not in (False, True, 16) or self.aligned == 1 and self.aligned is not True:
            raise ValueError(f"{self.name}: aligned is true (8) or 16")
        for k in ("pops", "steal", "stride"):
            if type(getattr(self, k)) is not int or getattr(self, k) < 0:
                raise ValueError(f"{self.name}: bad {k}")

    @property
    def id(self):
        return "H_M_" + self.name.upper()


class Module:
    def __init__(self, path):
        self.name = os.path.basename(path)[:-5]
        try:
            d = json.load(open(path))
            odd = set(d) - MOD_KEYS
            if odd:
                raise ValueError(f"unknown keys {sorted(odd)}")
            self.title, self.sources, self.headers = d["title"], d["sources"], d["headers"]
            self.functions = [Fn(f) for f in d["functions"]]
            self.gates = [(num(g[0]), num(g[1]), num(g[2]), g[3] if len(g) > 3 else "") for g in d.get("gates", [])]
            self.static = d.get("static", {})
            vas = {f.va for f in self.functions}
            for s, fn, _, _ in self.gates:
                if fn not in vas:
                    raise ValueError(f"gate 0x{s:x}: 0x{fn:x} is no function of this module")
        except (ValueError, KeyError, IndexError, TypeError) as e:
            raise SystemExit(f"portreg: {path}: {type(e).__name__}: {e}")


def modules():
    out = [Module(p) for p in sorted(glob.glob(os.path.join(DIR, "*.json")))]
    for what, seen in (("function name", [f.name for m in out for f in m.functions]), ("function VA", [hex(f.va) for m in out for f in m.functions]),
                       ("gate site", [hex(g[0]) for m in out for g in m.gates])):
        twice = sorted({x for x in seen if seen.count(x) > 1})
        if twice:
            raise SystemExit(f"portreg: {what} twice in the registry: {twice}")
    return out


def functions():
    return [f for m in modules() for f in m.functions]


def gates():
    return [g[:3] for m in modules() for g in m.gates]


def verify_hooks():
    return {f.name: f.stride for f in functions() if f.stride}


def hybrid_hooks():
    return [f.name for f in functions() if f.hybrid]


def spdelta_args(va):
    """--pops for the indirect calls of the function at VA that spdelta cannot size (static.pops)"""
    return [x for m in modules() for q in m.static.get("pops", {}).get(hex(va), []) for x in ("--pops", q)]


def fragments(mods):
    def case(f):
        c = {"eax": f"r = {f.call};", "void": f"r = f->eax; {f.call};", "st0": f"r = f->eax; f->r_st0 = {f.call};", "set": f.call}[f.ret]
        return f"    case 0x{f.va:x}u: {c} break;\n"

    def row(f):
        flags = "".join([", .noeax = 1" if f.noeax else "", ", .entry = 1" if f.entry else "", ", .fret = 1" if f.fret else "",
                         f", .steal = {f.steal}" if f.steal else "", f", .jsite = 0x{f.jsite:x}u" if f.jsite else ""])
        how = "NULL, NULL" if f.replace_only else "pre_fs, post_gen"
        return f'    [{f.id}] = {{ "{f.name}", 0x{f.va:x}u, {f.pops}, {how}, rep_gen{flags} }},\n'

    def site(g):
        return f"    {{ 0x{g[0]:x}u, 0x{g[1]:x}u, {hex(g[2])} }},{'   /* ' + g[3] + ' */' if g[3] else ''}\n"

    each = lambda fmt: "".join(fmt(m, f) for m in mods for f in m.functions)
    return {
        "port_headers.inc": "".join(f'#include "{h}"\n' for m in mods for h in m.headers),
        "port_enum.inc": each(lambda m, f: f"    {f.id},\n"),
        "port_sites.inc": "".join(f"    /* {m.name} */\n" + "".join(map(site, m.gates)) for m in mods),
        "port_dispatch.inc": each(lambda m, f: case(f)),
        "port_rows.inc": each(lambda m, f: row(f)),
        "port_bases.inc": each(lambda m, f: f"    if (fn == 0x{f.va:x}u) return (entry - 4) & ~{7 if f.aligned is True else 15}u;\n" if f.aligned else ""),
        "port_bufs.inc": each(lambda m, f: f'    if (fn == 0x{f.va:x}u) return (char *)(uintptr_t)(gc_ctx((int)fn, "buf") - 0x{f.buf:x}u);\n' if f.buf else ""),
    }


def main():
    if sys.argv[1:2] == ["gen"] and len(sys.argv) == 3:
        for n, t in fragments(modules()).items():
            p = os.path.join(sys.argv[2], n)
            with open(p + ".tmp", "w") as f:
                f.write("/* generated by tools/rhost/portreg.py from tools/rhost/ports/ */\n" + t)
            os.replace(p + ".tmp", p)
    elif sys.argv[1:] == ["ls"]:
        for m in modules():
            print(f"{m.name:16s} {len(m.functions):3d} functions {len(m.gates):4d} gate rows   {m.title}")
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
