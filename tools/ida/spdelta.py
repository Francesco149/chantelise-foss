#!/usr/bin/env python3
"""spdelta.py — (forked from DioramaEngine 2026-12-08) the ESP depth at every call site of a retail function (for retail call gates).

  python3 tools/ida/spdelta.py 41dc20          # every call: site, callee, depth, args pushed since the depth was last flat
  python3 tools/ida/spdelta.py 41dc20 --all    # every instruction with its depth

depth = entry ESP (pointing at the return address) − ESP just before the `call` executes. A gate for a call site with n
argument dwords then runs at sp = entry − depth + 4n (rh_hooks.c gate_call's `sp`: the ESP before the arguments).
ESP is propagated along the control flow (both arms of a jcc, jmp targets, switch tables, fall-through after calls) as
every (address, depth) pair reachable — MSVC defers cdecl argument pops, so one address can be reached at several depths:
such call sites are marked SEVERAL (a gate there needs the path); a callee's own `ret N` (read from its bytes) is credited
after the call; an indirect call (`call reg`, `call [mem]`: COM methods, imports, function pointers) pops what was pushed
since the previous call or branch on the path unless an `add esp` follows it (cdecl) — --pops SITE=N overrides, --no-infer turns
the inference off (2026-11-28: before it, every COM call was taken as caller-clean); `and esp` restarts from the aligned base;
`__SEH_prolog4(S)` (`push S; push scopetable; call 0x502d90`) leaves ESP at entry − 0x24 − S (2026-11-29: its frame had been
missing from every depth below it).
Not arguments: the prologue's pushes (a `lea eax,[esp+N]` only when the SEH link follows) and a late `push R` right before R is
overwritten (a register save after early returns) — 2026-11-28: both had been taken as the next import call's arguments.
"""
import argparse, os, re, sys

sys.path.insert(0, os.path.dirname(__file__))
import show  # noqa: E402

EPHE = show.EPHE


def disasm(va, size):
    import io, contextlib
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        show.raw(va, size)
    ins = []
    for line in buf.getvalue().splitlines():
        m = re.match(r"\s*([0-9a-f]+):\t(?:[0-9a-f]{2} )+\s*\t(.*)$", line)
        if m:
            ins.append((int(m.group(1), 16), m.group(2).strip()))
    return ins


def exe_dwords(va, n):
    import struct
    exe = os.path.join(os.environ.get("CHF_GAME", "/mnt/ephemeral/chantelise-foss/game"), "chantelise.unpacked.exe")
    img = open(exe, "rb").read()
    pe = struct.unpack_from("<I", img, 0x3c)[0]
    nsec, opt = struct.unpack_from("<H", img, pe + 6)[0], struct.unpack_from("<H", img, pe + 20)[0]
    base = struct.unpack_from("<I", img, pe + 52)[0]
    for i in range(nsec):
        o = pe + 24 + opt + 40 * i
        vsize, sva, rsize, roff = struct.unpack_from("<IIII", img, o + 8)
        if base + sva <= va < base + sva + vsize:
            return list(struct.unpack_from("<%dI" % n, img, roff + va - base - sva))
    return []


def noreturn(funcs, va):
    """callees that never return (their fall-through is not a path)"""
    name = funcs[va][2] if va in funcs else ""
    return re.search(r"Throw|_exit\b|abort|_invalid_parameter|__report_gsfailure|_Xran|_Xlen", name) is not None


PROLOGUE = re.compile(r"(push\s+(e[a-ds][xip]|e[sd]i|0x[0-9a-f]+)$|sub\s+esp,|mov\s+ebp,esp$|and\s+esp,|mov\s+eax,(fs|ds):0x|"
                      r"xor\s+eax,esp$|mov\s+DWORD PTR \[esp\+0x[0-9a-f]+\],eax$|lea\s+eax,\[esp\+0x[0-9a-f]+\]$|mov\s+(DWORD PTR )?fs:0x0,eax$)")
SEH_LINK = re.compile(r"mov\s+(DWORD PTR )?fs:0x0,eax$")


def in_prologue(t, nxt_t):
    """the entry's register saves / SEH frame / cookie; `lea eax,[esp+N]` only as the SEH link (`mov fs:0,eax` next) —
    else it is the first call's argument (0x4ede50: `lea eax,[esp+..]; push eax; push 0x104; call [GetCurrentDirectoryA]`)"""
    if not PROLOGUE.match(t):
        return False
    return not t.startswith("lea") or (nxt_t is not None and SEH_LINK.match(nxt_t) is not None)


def reg_save(ins, i):
    """`push R` of a callee-saved register the function has not written before (in address order) and next overwrites
    without reading it: a late register save, not an argument — MSVC never passes its caller's EBX/ESI/EDI/EBP (0x4f2530:
    `push esi; mov esi,ds:[GetProcAddress]` after its early returns; 0x4d3e60: `push esi; push edi; lea esi,..; mov edi,..`).
    Written before (0x4da91f: `lea edi,..; push edi; mov edi,..`): an argument."""
    m = re.match(r"push\s+(ebx|esi|edi|ebp)$", ins[i][1])
    if not m:
        return False
    r = m.group(1)
    sub = {"ebx": r"\b(ebx|bx|bl|bh)\b", "esi": r"\b(esi|si)\b", "edi": r"\b(edi|di)\b", "ebp": r"\b(ebp|bp)\b"}[r]
    strop = re.compile(r"(rep\w* )?(movs|stos|lods|cmps|scas)")
    for _, t in ins[:i]:
        op, _, rest = t.partition(" ")
        dst = rest.strip().split(",")[0]
        if re.search(sub, dst) and op not in ("push", "cmp", "test") or (r in ("esi", "edi") and strop.match(t)):
            return False                                   # written (or a string op moved it) before: R holds a value
    for _, t in ins[i + 1:]:
        if strop.match(t) and r in ("esi", "edi"):
            return False
        if not re.search(sub, t):
            continue
        op, _, rest = t.partition(" ")
        ops = [o.strip() for o in rest.split(",")]
        if op in ("mov", "lea", "movzx", "movsx") and len(ops) == 2 and ops[0] == r and not re.search(sub, ops[1]):
            return True                                    # its next mention overwrites it
        if op == "xor" and ops == [r, r]:
            return True
        return False                                       # read first: an argument
    return False


_iat = None


def stdcall_indirect(t):
    """`call reg` / `call [reg+off]` (a COM method) or `call [iat]` (an import): stdcall; `call [data]` (a function pointer
    variable — wuvorbis' entry points, the CRT's): cdecl"""
    global _iat
    m = re.match(r"call\s+DWORD PTR ds:0x([0-9a-f]+)$", t)
    if not m:
        return True
    if _iat is None:
        _iat = set()
        p = os.path.join(EPHE, "decompiled-ida", "steam", "imports_ida.tsv")
        for l in open(p).readlines()[1:]:
            try:
                _iat.add(int(l.split("\t")[0], 16))
            except ValueError:
                pass
    return int(m.group(1), 16) in _iat


_ipops = None


def import_pops(t):
    """`call [iat]`: the import's own stdcall byte count (import_pops.tsv: from the mingw import libraries' decorated names
    `_Name@N`; wsprintfA = cdecl 0) — 2026-12-08: the inference took CRT start's register saves as GetVersion's arguments and
    WinMain's 4 pushes as GetModuleHandleA's. None = not an import (or not in the table): infer."""
    global _ipops
    m = re.match(r"call\s+DWORD PTR ds:0x([0-9a-f]+)$", t)
    if not m:
        return None
    if _ipops is None:
        _ipops = {}
        p = os.path.join(EPHE, "decompiled-ida", "steam", "import_pops.tsv")
        if os.path.exists(p):
            for l in open(p).readlines()[1:]:
                c = l.rstrip("\n").split("\t")
                _ipops[int(c[0], 16)] = int(c[2])
        else:
            print("spdelta: no %s (tools/ida/gen_import_pops.sh): import pops inferred" % p, file=sys.stderr)
    return _ipops.get(int(m.group(1), 16))


def caller_cleans(ins, i):
    """an `add esp,N` after the call before the next pop / other call / branch / ESP write: cdecl (0x4f3073: `call ebx;
    mov esi,eax; add esp,0xc`). Pushes and the same call again may come between: one deferred pop for both (0x4f30c7:
    `call ebp; push esi; push edi; call ebp; add esp,0x10`)"""
    for _, t in ins[i + 1:i + 12]:
        if re.match(r"add\s+esp,", t):
            return True
        if t.startswith("push") or t == ins[i][1]:
            continue
        if re.match(r"(pop|call|j\w+|ret|loop\w*)\b", t) or re.match(r"\w+\s+esp,", t):
            return False
    return False


_pops = {}


SEH_PROLOG4 = {}   # __SEH_prolog4 VA → extra bytes beyond the plain prolog4 (MSVC6 Chantelise: none found yet)


EH_PROLOG = 0x4C3558   # __EH_prolog: `mov eax, handler; call`; pushes the state, the handler, fs:0 and ebp where its return address was: 0x10 (2026-12-22)


MATH_TABLE, MATH_DEFAULTS, MATH_SLOTS = 0x532658, 0x532740, 57     # D3DX's vector functions: `jmp [slot]`; the C ones behind the defaults are stdcall like all the others


def math_default(t):
    """the C function behind a D3DX math jump, or None"""
    m = re.match(r"jmp\s+DWORD PTR ds:0x([0-9a-f]+)$", t)
    k = (int(m.group(1), 16) - MATH_TABLE) // 4 if m else -1
    if not 0 <= k < MATH_SLOTS:
        return None
    exe = os.path.join(os.environ.get("CHF_GAME", "/mnt/ephemeral/chantelise-foss/game"), "chantelise.unpacked.exe")
    with open(exe, "rb") as f:
        f.seek(0xdc800 + MATH_DEFAULTS + 4 * k - 0x4de000)               # .data: raw 0xdc800, 0x4de000
        return int.from_bytes(f.read(4), "little")


def callee_pops(funcs, va):
    if va in _pops:
        return _pops[va]
    n = 0
    if va in funcs:
        c = funcs[va]
        code = disasm(va, int(c[1]))
        for a, t in code:
            m = re.match(r"ret\s+0x([0-9a-f]+)", t)
            if m:
                n = int(m.group(1), 16)
                break
        else:
            to = math_default(code[0][1]) if len(code) == 1 else None
            if to in funcs and to != va:
                n = callee_pops(funcs, to)
            elif len(code) == 1 and code[0][1].startswith("jmp") and c[4] == "stdcall":
                n = 4 * int(c[5] or 0)                     # an import thunk (jmp [iat]): the DLL's stdcall pops its args
    _pops[va] = n
    return n


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("key")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--pops", action="append", default=[], help="SITE=N bytes a call pops (indirect ones, and direct ones it cannot size)")
    ap.add_argument("--at", action="append", default=[], help="VA=DEPTH known depth")
    ap.add_argument("--no-infer", action="store_true", help="indirect calls pop nothing unless --pops")
    a = ap.parse_args()
    funcs = show.load_funcs(os.path.join(EPHE, "decompiled-ida", "steam"))
    fva = show.resolve(funcs, a.key)
    ins = disasm(fva, int(funcs[fva][1]))
    idx = {v: i for i, (v, _) in enumerate(ins)}
    extra_pops = {int(k, 16): int(v, 0) for k, v in (s.split("=") for s in a.pops)}
    depth = {int(k, 16): int(v, 0) for k, v in (s.split("=") for s in a.at)}
    notes = []
    seen = {}                                              # address -> every depth it is reached at
    work = [(fva, 0, 0)] + [(v, d, 0) for v, d in depth.items()]
    prologue = True                                        # the entry's register saves / SEH / cookie: not arguments
    align = []
    while work:
        v, d, pend = work.pop()
        while v in idx:
            if d in seen.setdefault(v, set()) or len(seen[v]) >= 8:
                break
            seen[v].add(d)
            t = ins[idx[v]][1]
            nxt = ins[idx[v] + 1][0] if idx[v] + 1 < len(ins) else None
            op = t.split()[0]
            nxt_t = ins[idx[v] + 1][1] if idx[v] + 1 < len(ins) else None
            if prologue and not in_prologue(t, nxt_t):
                prologue = False
            if op == "push":
                d += 4
                if not prologue and not reg_save(ins, idx[v]):
                    pend += 4
            elif op == "pop":
                d -= 4
                pend = max(0, pend - 4)
            elif re.match(r"sub\s+esp,0x([0-9a-f]+)$", t):
                d += int(re.match(r"sub\s+esp,0x([0-9a-f]+)$", t).group(1), 16)
            elif re.match(r"add\s+esp,0x([0-9a-f]+)$", t):
                d -= int(re.match(r"add\s+esp,0x([0-9a-f]+)$", t).group(1), 16)
            elif re.match(r"lea\s+esp,\[esp\+0x0\]$", t):
                pass                                       # alignment padding
            elif re.match(r"and\s+esp,0x([0-9a-f]+)$", t):
                if not align:
                    align.append((d, int(re.match(r"and\s+esp,0x([0-9a-f]+)$", t).group(1), 16)))
                d = 0                                      # depths below: from the aligned base
            elif re.match(r"(and|mov|lea)\s+esp,", t):
                break                                      # the epilogue (mov esp, ebp …): depth unknown after
            elif op == "call":
                m = re.match(r"call\s+0x([0-9a-f]+)$", t)
                if m and noreturn(funcs, int(m.group(1), 16)):
                    break                                  # _CxxThrowException, exit …: nothing falls through
                if m and int(m.group(1), 16) in SEH_PROLOG4 and idx[v] >= 2:
                    # __SEH_prolog4(S): `push S; push scopetable; call` — it allocates S + the SEH record + 3 saves + the
                    # cookie and returns with ESP = entry − 0x24 − S (2026-11-29: before, its frame was not counted)
                    ms = re.match(r"push\s+0x([0-9a-f]+)$", ins[idx[v] - 2][1])
                    if ms:
                        d = d - 8 + 0x24 + int(ms.group(1), 16) + SEH_PROLOG4[int(m.group(1), 16)]
                    pend = 0
                    v = nxt
                    continue
                if m and int(m.group(1), 16) == EH_PROLOG:
                    d += 0x10
                elif m and v in extra_pops:                # said by hand: a `jmp [table]` thunk to a stdcall has no `ret N` of its own
                    d -= extra_pops[v]
                elif m:
                    d -= callee_pops(funcs, int(m.group(1), 16))
                elif v in extra_pops:
                    d -= extra_pops[v]
                elif import_pops(t) is not None:
                    d -= import_pops(t)                    # an import: its real stdcall argument bytes
                elif not a.no_infer and not caller_cleans(ins, idx[v]) and stdcall_indirect(t):
                    d -= pend                              # stdcall (COM / an import): its pushed arguments
                pend = 0
            elif op in ("ret", "retn"):
                break
            elif op == "jmp":
                m = re.match(r"jmp\s+0x([0-9a-f]+)$", t)
                if m and int(m.group(1), 16) in idx:
                    v = int(m.group(1), 16)
                    continue
                jt = re.match(r"jmp\s+DWORD PTR \[\w+\*4\+0x([0-9a-f]+)\]$", t)
                if jt:                                     # a switch: every table entry inside the function
                    for tgt in exe_dwords(int(jt.group(1), 16), 64):
                        if tgt not in idx:
                            break
                        work.append((tgt, d, 0))
                elif not m:
                    notes.append("%08x: %s — indirect jump (targets not followed)" % (v, t))
                break
            elif op.startswith("j") or op.startswith("loop"):
                m = re.search(r"0x([0-9a-f]+)$", t)
                if m and int(m.group(1), 16) in idx:
                    work.append((int(m.group(1), 16), d, 0))
                pend = 0                                   # arguments never straddle a branch
            v = nxt
    depth = {v: min(ds) for v, ds in seen.items()}
    multi = {v: sorted(ds) for v, ds in seen.items() if len(ds) > 1}
    for v, t in ins:
        dd = depth.get(v)
        if a.all:
            print("%08x  %6s  %s" % (v, "?" if dd is None else "/".join("%#x" % x for x in multi.get(v, [dd])), t))
        elif t.startswith("call"):
            m = re.match(r"call\s+0x([0-9a-f]+)$", t)
            name = funcs[int(m.group(1), 16)][2] if m and int(m.group(1), 16) in funcs else t[5:]
            dd = multi.get(v, dd)
            txt = "?" if dd is None else ("/".join("%#x" % x for x in dd) + "  ← SEVERAL (deferred pops)") if isinstance(dd, list) else "%#x" % dd
            print("%08x  depth %6s  %s" % (v, txt, name))
    if align:
        print("NOTE depths after the `and esp` are below the aligned base ((entry - %#x) & %#x)" % align[0])
    for n in notes:
        print("NOTE", n)


if __name__ == "__main__":
    main()
