"""probelib.py — what every module's probes (tests/probes/<module>/probes.py) share: where things go, stand-ins, pokes, the line writer.

A probe = one call of a retail function on a made-up state, then the port's on the same (rhost --probe, tools/rhost/README.md). Line:
`FRAME VA ARG,ARG,.. VA=DWORD ..`. All helpers return or fill a dict {address: hex dword} (`pokes`); merge with {**a, **b}.

Scratch = an unused save slot of retail's .data (compared and put back like the rest):
  MUT   which planted bug is on (tools/port/planted.py)      H    the stand-ins' hash: every call and argument goes in, so order and values count
  EXIT  the way out: rhost puts the address of its exit there (a poke EXIT: "exit"); jumped to with [esp] a return address and [esp + 4]
        a code it ends this half of the probe as ExitProcess(code) would. How a half ended (returned, exited with which code) is compared
  RET   what stand-in k returns, RET + 4 k                    S1 .. S5, 0x200 bytes each, and AR: free for texts, structs, arrays
  FS, FDATA (made-up system's state), AR2, CPU, BUF           further on
"""
import os, random, struct, subprocess

X = 0x9C3C368 + 17068 * 2 + 0x1000
MUT, H, EXIT, RET = X + 0x520, X + 0x524, X + 0x528, X + 0x530
S1, S2, S3, S4, S5 = (X + 0x800 + 0x200 * k for k in range(5))
AR, FS, FDATA, AR2, CPU, BUF = X + 0x1800, X + 0x2000, X + 0x2100, X + 0x2500, X + 0x2700, X + 0x2800
CODE_FAKES, CODE_SYSTEM = 0x41FAA0, 0x41FE00              # game code no probe runs: stand-ins, then the compiled system (up to CODE_END)
CODE_END = 0x4210C0
CODE_MORE, CODE_MORE_END = CODE_END, 0x422B00             # stand-ins that find no room below CODE_SYSTEM (game code too)
NEXT = RET + 0x80                                         # what stand-in k returns from its second call on, NEXT + 4 k (Then)
IMPORTS = 0x4D1000                                        # below: .text (padded with nop), from here on data

SEED = "9e3779b9"                                         # the hash starts here: from 0, arguments that are 0 would not show
i = lambda v: "%x" % (v & 0xFFFFFFFF)
A4 = lambda v: struct.pack("<I", v & 0xFFFFFFFF)
W = lambda *v: b"".join(A4(x) for x in v)


def put(pokes, va, b):
    """bytes at va, filled up to whole dwords (the pokes start at va, aligned or not)"""
    assert 0x400000 <= va < 1 << 32, f"a poke at {va:#x}: no address of the game"
    b += (b"\x90" if va < IMPORTS else b"\0") * (-len(b) % 4)
    for q in range(0, len(b), 4):
        pokes[va + q] = "%x" % struct.unpack_from("<I", b, q)[0]
    return pokes


def mem(*pairs):
    """mem((S1, b"text\\0"), (S3, W(1, 2))) → pokes"""
    d = {}
    for va, b in pairs:
        put(d, va, b)
    return d


def cpu(*rows):
    """a processor of the probe's own: rows (leaf, eax, ebx, ecx, edx) that CPUID answers retail and the port with (rh_pin.c); any other leaf: 0. What is asked is hashed"""
    assert CPU == 0x9C47FC0 and len(rows) <= 10, "tools/rhost/rhost.h RH_PROBE_CPU"
    return put({}, CPU, W(0x55504321, 0, *(x for r in rows for x in r), 0xFFFFFFFF))


def jump(va, to):
    """retail's function at va becomes a jmp"""
    return put({}, va, b"\xe9" + A4(to - va - 5) + b"\x90" * 3)


# ---- stand-ins: x86 written here, for callees that are not under test ----
ROL = b"\xc1\x05" + A4(H) + b"\x05"                       # rol dword [H], 5
ADD = b"\x01\x05" + A4(H)                                 # add [H], eax


def _stamp(k):
    return ROL + b"\x81\x05" + A4(H) + A4(k * 0x10001 + 7)


def _args(k, n):
    return _stamp(k) + b"".join(b"\x8b\x44\x24" + bytes([4 + 4 * q]) + ROL + ADD for q in range(n)) + b"\xa1" + A4(RET + 4 * k) + b"\xc3"


def _noreturn(k, n):
    """its last way: jmp [EXIT], which finds this function's first argument as the code"""
    return _args(k, n)[:-6] + b"\xff\x25" + A4(EXIT)


def _fields(k, offs):
    return _stamp(k) + b"\x8b\x44\x24\x04" + b"".join(b"\x8b\x48" + bytes([o]) + ROL + b"\x01\x0d" + A4(H) for o in offs) + b"\xa1" + A4(RET + 4 * k) + b"\xc3"


class noreturn:
    def __init__(self, n=1):
        assert n >= 1, "the first argument is the exit code"
        self.n = n


# what a stand-in can answer besides one value
class Then:
    """`first` at the first call, `then` from then on"""
    def __init__(self, first, then):
        self.first, self.then = first, then


class Runs:
    """the arguments into the hash as ever, then this code (eax, store, through) in place of a value"""
    def __init__(self, *code):
        self.code = b"".join(code)


eax = lambda v: b"\xb8" + A4(v)                                                    # mov eax, v
store = lambda va, v: b"\xc7\x05" + A4(va) + A4(v)                                  # mov dword [va], v
through = lambda k, v: b"\x8b\x44\x24" + bytes([4 + 4 * k]) + b"\xc7\x00" + A4(v)      # *argument k = v (changes eax)


class Fakes:
    """Fakes(name=(va, n), ..): cdecl stand-ins that hash their number, their n arguments and return a chosen value.
    n may be a tuple of offsets: the dwords there in the struct at the first argument are hashed instead. va None: no function
    replaced, only the code (its address: .at(name)), for a pointer. n = noreturn(count): a callee that never returns (__amsg_exit,
    exit): hashes, then ends the half with its first argument as the exit code; its value in the call is not used.
    Calling it, fake(malloc=BUF, free=0), gives the pokes; a value may be Then(first, then) or Runs(code)."""
    def __init__(self, **fns):
        self.fns, self.where, self.other = fns, {}, {}
        self.top, self.more = CODE_FAKES, CODE_MORE
        assert len(fns) <= (NEXT - RET) // 4, "too many stand-ins"
        for k, (n, (va, args)) in enumerate(fns.items()):
            code = _noreturn(k, args.n) if isinstance(args, noreturn) else _fields(k, args) if isinstance(args, tuple) else _args(k, args)
            self.where[n] = (k, self._room(code), code)

    def _room(self, code):
        size = (len(code) + 3) & ~3
        if self.top + size <= CODE_SYSTEM:
            at, self.top = self.top, self.top + size
        else:
            at, self.more = self.more, self.more + size
            assert self.more <= CODE_MORE_END, "too much code in stand-ins"
        return at

    def at(self, name):
        return self.where[name][1]

    def __call__(self, **returns):
        d = {H: SEED}
        for n, v in returns.items():
            k, at, code = self.where[n]
            if isinstance(v, (Then, Runs)):
                if isinstance(v, Then):
                    d[NEXT + 4 * k], end = i(v.then), b"\xa1" + A4(RET + 4 * k) + b"\x8b\x0d" + A4(NEXT + 4 * k) + b"\x89\x0d" + A4(RET + 4 * k)
                    v = v.first
                else:
                    end, v = v.code, None
                code = code[:-6] + end + b"\xc3"             # [:-6]: without `mov eax, [RET + 4 k]` and `ret`
                if code not in self.other:
                    self.other[code] = self._room(code)
                at = self.other[code]
            put(d, at, code)
            if v is not None:
                d[RET + 4 * k] = i(v)
            if isinstance(self.fns[n][1], noreturn):
                d[EXIT] = "exit"
            if self.fns[n][0]:
                d.update(jump(self.fns[n][0], at))
        return d


# ---- a made-up system: C functions compiled to a flat blob, put over retail's import slots ----
class System:
    """System(source.c, build_dir): freestanding C, built with HASH, FS, FDATA, EXIT (+ defines) as addresses. .sym {name: va}; .pokes the
    code; a function that must not return calls (*(void (__stdcall **)(u))EXIT)(code) (with the poke EXIT: "exit"). .imports(slot=0x4d10c0, ..) sends import slots to f_<slot>. stdcall functions f_*, cdecl c_*. Nothing of it is committed."""
    def __init__(self, source, build, **defines):
        os.makedirs(build, exist_ok=True)
        out = os.path.join(build, os.path.splitext(os.path.basename(source))[0])
        run = lambda *a: subprocess.run(a, check=True, capture_output=True, text=True).stdout
        defs = [f"-D{k}=0x{v:x}u" for k, v in {"HASH": H, "FS": FS, "FDATA": FDATA, "EXIT": EXIT, **defines}.items()]
        run("i686-w64-mingw32-gcc", "-Os", "-ffreestanding", "-fno-asynchronous-unwind-tables", "-fomit-frame-pointer", "-fno-builtin", "-fno-jump-tables",
            "-mno-stack-arg-probe", "-march=i686", "-c", "-o", out + ".o", *defs, source)
        run("i686-w64-mingw32-ld", "--image-base=0x400000", "-Ttext=0x%x" % CODE_SYSTEM, "-e", "0", "-o", out + ".exe", out + ".o")
        run("i686-w64-mingw32-objcopy", "-O", "binary", "-j", ".text", out + ".exe", out + ".bin")
        odd = [l.split()[1] for l in run("i686-w64-mingw32-objdump", "-h", out + ".o").splitlines() if l.split()[1:2] and l.split()[1] in (".data", ".rdata", ".bss") and int(l.split()[2], 16)]
        assert not odd, f"{source}: only code is taken from it, and it has {odd} (tables, strings: poke them)"
        self.code = open(out + ".bin", "rb").read()           # not trimmed: the zeros at its end can be a `ret 4`'s
        assert len(self.code) < CODE_END - CODE_SYSTEM, f"{source}: {len(self.code)} bytes"
        self.sym = {}
        for line in run("i686-w64-mingw32-nm", out + ".exe").splitlines():
            a, kind, n = line.split() if len(line.split()) == 3 else (0, "", "")      # else: a name of the linker's, nowhere defined
            if kind == "T" and n[1:3] in ("f_", "c_"):
                self.sym[n[1:].split("@")[0]] = int(a, 16)
        self.pokes = put({}, CODE_SYSTEM, self.code)

    def imports(self, **slots):
        return {**self.pokes, **{va: i(self.sym["f_" + n]) for n, va in slots.items()}}


# ---- the list ----
class Probes:
    """add(va, "arg,arg", pokes): arguments in hex, "-" = none, "@ecx,.." = thiscall, "$edx,.." (behind ECX's) = a register argument in EDX"""
    def __init__(self, seed, frame=9000):
        self.random, self.frame, self.all = random.Random(seed), frame, []

    def add(self, va, args, pokes=None):
        self.all.append((va, args, pokes or {}))

    def through(self, own, va, args, jumps, pokes=None):
        """a probe of retail code that stays retail's, around ported functions: retail's `va` in both halves, in the port's half with `jumps` (VAs of rows)
        into the port. Counted as a probe of `own` (one of the module's functions); --mutants does not pick it for that function"""
        self.all.append((own, args, pokes or {}, va, tuple(jumps)))

    def line(self, p, extra=()):
        s = "%d %x %s " % (self.frame, p[3] if len(p) > 3 else p[0], p[1]) + "".join("^%x " % v for v in (p[4] if len(p) > 3 else ()))
        s += " ".join("%x=%s" % (a, v) for a, v in {**p[2], **dict(extra)}.items())
        if len(s) > 32766 or sum(a < 0x4DE000 for a in p[2]) > 1024:      # rh_probe_boundary's buffers
            raise SystemExit(f"probe of 0x{p[0]:x}: {len(s)} characters, {len(p[2])} pokes: too long for --probe")
        return s


def write(path, lines):
    with open(path, "w") as f:
        f.write("\n".join(lines) + "\n")
