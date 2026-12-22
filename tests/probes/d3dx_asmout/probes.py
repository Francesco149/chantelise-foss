"""d3dx_asmout's probes: the containers and the name readers, then the grammar's action on a made-up assembler with chosen stacks, token text, opcode word
and versions, then whole shaders through retail's front half (D3DXAssembleShader) with the module's functions in the port's half. Callees: system.c."""
import os, struct

from probelib import *

OBJ = S1                                                  # the assembler, 0x3e8 bytes
TEXT, NAMES, SRC = S3, S4, S5                             # the object's texts, names waiting, a source text
AT = lambda k: AR + 0x80 * k                              # the arrays of the stacks: 0 names, 1 .. 7 stacks, 8 errors
HEAP = BUF
SHADER, BIG = X + 0x4700, X + 0xA700                      # whole shaders: the text, the allocator's blocks
OURS = [0x4976de, 0x497787, 0x497828, 0x497c72, 0x497d48, 0x4983d7, 0x4a5143, 0x4a5153, 0x4a5161, 0x4a51cf, 0x4a5203, 0x4a520b, 0x4a521e, 0x4a524f]
GAME = [0x4d1280, 0x4d1790, 0x4d1f2c, 0x4d2830, 0x4d329c, 0x4d37ac, 0x4d3f48, 0x4d484c]      # the game's vertex shaders, read where they are
# offsets in the assembler
STACK = [0] + [0x14 + 0x10 * k for k in range(7)] + [0x84]
NAMES_, LINES, INTS, FLOATS, PARAMS, OPCODES, CONSTANTS, CODE, ERRORS = range(9)
FAILED, CBYTES, BYTES, NERR, PS, DEBUG, VERSION, SOURCE, LSTART, ATP, END = 0x98, 0x9c, 0xa0, 0xa4, 0xac, 0xb0, 0xb4, 0xb8, 0xbc, 0xc0, 0xc4
TOKEN, OPCODE, MODS, LINE, FILE, DLINE, DFILE, INSTMT, STLINE, USEERR, ERRLINE = 0xc8, 0x1c8, 0x1cc, 0x1d0, 0x1d4, 0x2d4, 0x2d8, 0x3d8, 0x3dc, 0x3e0, 0x3e4
PS14 = 0xFFFF0104
DX_FAIL = 0x80004005
A0X = 0xB0000000
VERSIONS = [0, 0xFFFE0100, 0xFFFE0101, 0xFFFF0100, 0xFFFF0101, 0xFFFF0102, 0xFFFF0103, PS14, 0xFFFF0105, 0xFFFE0104, 0xFFFF0200]
F32 = lambda x: struct.unpack("<I", struct.pack("<f", x))[0]


def cstr(s):
    b = s if isinstance(s, bytes) else s.encode("latin1")
    return b + b"\0" * (4 - len(b) % 4)


class Obj:
    """a made-up assembler: stacks[k] = (items, room or None, error)"""
    def __init__(self, R, **f):
        self.R = R
        self.stacks = [([], None, 0) for k in range(9)]
        self.f = {FAILED: 0, CBYTES: R.randrange(64) * 4, BYTES: R.randrange(64) * 4, NERR: R.randrange(3), PS: 0, DEBUG: 0, VERSION: 0xFFFE0101,
                  SOURCE: SRC, LSTART: SRC, ATP: SRC, END: SRC, OPCODE: R.getrandbits(32), MODS: R.getrandbits(32), LINE: R.randrange(1, 99),
                  DLINE: R.randrange(1, 99), INSTMT: R.randrange(2), STLINE: R.randrange(1, 99), USEERR: 0, ERRLINE: R.randrange(1, 99)}
        self.texts = {TOKEN: b"token", FILE: b"", DFILE: b""}
        self.strings = 0
        self.names = []                                   # texts waiting, bottom first
        self.null_names = False
        for k, v in f.items():
            setattr(self, k, v)

    def set(self, k, items, room=None, error=0):
        self.stacks[k] = (list(items), room, error)
        return self

    def pokes(self):
        R, d = self.R, {}
        img = bytearray(struct.pack("<I", 0xEEEEEEEE) * (0x3e8 // 4))
        put_ = lambda o, v: img.__setitem__(slice(o, o + 4), struct.pack("<I", v & 0xFFFFFFFF))
        at = NAMES
        stacks = list(self.stacks)
        if self.names:
            where = []
            for n in self.names:
                if n is None:
                    where.append(0)
                    continue
                b = cstr(n)
                where.append(at)
                put(d, at, b)
                at += len(b)
            assert at <= NAMES + 0x200
            stacks[NAMES_] = (where, stacks[NAMES_][1], stacks[NAMES_][2])
        for k, (items, room, error) in enumerate(stacks):
            if room is None:
                room = len(items) + R.choice([1, 3, 16 - len(items) % 16]) if items or R.random() < .5 else 0
            assert len(items) <= 32 and room >= len(items)
            where = AT(k) if room or items else 0
            put_(STACK[k], where)
            put_(STACK[k] + 4, len(items))
            put_(STACK[k] + 8, room)
            put_(STACK[k] + 12, error)
            if where:
                put(d, AT(k), W(*(items + [0x77000000 + k * 0x100 + q for q in range(len(items), min(32, len(items) + 4))])))
        put_(STACK[0] + 16, self.strings)
        put_(0xa8, 0x12345678)
        for o, v in self.f.items():
            put_(o, v)
        for o, t in self.texts.items():
            b = cstr(t)
            img[o:o + len(b)] = b
        put(d, OBJ, bytes(img))
        return d


# ---- shader texts of our own, for the whole assembler ----
def shaders():
    head = "vs.1.1\n"
    vs = [
        head + "nop\nmov r0, v0\nadd r1, r0, c1\nsub r2, r1, c2\nsub r2, r1, -c2\nmad r3, r0, r1, r2\nmul r4, r3, v1\nrcp r5.x, r4.w\nrsq r6.y, r4.x\n",
        head + "dp3 r0, v0, c0\ndp4 r0.x, v0, c1\nmin r1, r0, c2\nmax r2, r0, c3\nslt r3, r0, c4\nsge r4, r0, c5\n",
        head + "exp r0, r1.x\nlog r0, r1.y\nlit r2, r0\ndst r3, r0, r1\nfrc r4.xy, r0\nm4x4 oPos, v0, c0\nm4x3 r0, v0, c4\n",
        head + "m3x4 r0, v0, c0\nm3x3 r1, v3, c8\nm3x2 r2.xy, v0, c11\nexpp r3.x, r0.w\nlogp r4.x, r0.w\n",
        head + "mov oPos, v0\nmov oFog, c0.x\nmov oFog.x, c0.y\nmov oPts, c0.y\nmov oD0, v5\nmov oD1.xyz, v6\nmov oT0, v7\nmov oT3.xy, v7\n",
        head + "mov a0.x, r1.x\nmov r0, c[a0.x]\nmov r0, c[a0.x + 9]\nmov r0, c[9 + a0.x]\nmov r0, c[a0.x + 3 + 4]\nmov r0, c[3 + 4 + a0.x]\nmov r0, c[2 + 3]\nmov r0, c[5]\n",
        head + "mov r0.x, v0\nmov r0.y, v0.x\nmov r0.z, v0.yz\nmov r0.w, v0.zzzz\nmov r0.xyz, v0.wzyx\nmov r0.yw, v0.rgba\nmov r0.rgba, v0.abg\nmov r1, -v0.y\n",
        head + "def c0, 1.0, 2.5, -3.0, 4e1\ndef c1, 0, 1, -2, +3\ndef c95, +1.5, - 0.5, 1.e-3, .5\nmov r0, c0\n",
        head + "def c0, 4294967295, 16777217, -16777217, 1e40\ndef c1, 1.5f, 2f, 3, 4\nmov oPos, c0\n",
        "vs.1.0\nmov oPos, v0\n", "vs.2.0\nmov oPos, v0\n", "vs . 1 . 1\n// c\n; c\n/* c\n */\nmov oPos, v0 // end\n",
        head + "#line 40\nmov r0, v0\n#line 7 \"a.vsh\"\nmov r1, v1\nmov r2, v2\n#line 7 \"a.vsh\"\nmov r3, v3\n#line 90 \"dir\\\\b.vsh\"\nmov r4, v4\n",
        head + "".join("mov r%d, c%d\n" % (k % 12, k) for k in range(40)),
    ]
    ps = [
        "ps.1.1\ntex t0\ntex t1\nmul r0, t0, v0\nadd_x2 r0, r0, t1\nmul_sat r0.rgb, r0, c0\n+mov r0.a, t0\n",
        "ps.1.0\ntexcoord t0\ntexkill t1\ntexbem t1, t0\ntexbeml t2, t0\ntexreg2ar t1, t0\ntexreg2gb t2, t0\n",
        "ps.1.2\ntexm3x2pad t1, t0_bx2\ntexm3x2tex t2, t0_bx2\ntexm3x3pad t1, t0\ntexm3x3tex t3, t0\ntexm3x3spec t3, t0, c0\ntexm3x3vspec t3, t0\n",
        "ps.1.3\ntexm3x2depth t2, t0\ntexdp3 t1, t0\ntexreg2rgb t1, t0\ntexm3x3 t3, t0\ntexdp3tex t1, t0\n",
        "ps.1.1\nlrp r0, t0, r1, c0\ncnd r0, r0.a, r1, c1\ncmp r0, t0, r1, c2\ndp3_x4 r1, t0_bx2, v0_bx2\nsub_d2 r0, r0, -r1\nmad_d4_sat r0, 1 - r0, r1_bias, -r1_bx2\n",
        "ps.1.4\ntexld r0, t0\ntexcrd r1.rgb, t1\nbem r0.rg, t0, r1\nphase\ntexld r2, r0_dz\ntexld r3, t0_dw\nmul_x8 r0, r2_x2, r3_bias\nadd_d8 r0, -r0_x2, 1-r1\ntexdepth r5\ntexkill r0\nmov r0, r1.z\n",
        "ps.1.4\ntexld r0, t0_db\ntexld r1, t0_da\ndef c0, 1, 1, 1, 1\n",
        "ps.1.1\ndef c0, 1, 1, 1, 1\ndef c1, -0.5, 0.25, 2, -2\nmul r0, v0, c0\nmov r0, -c1\nmov r0, 1-c1\n",
        "ps.1.4\ndef c0, 1, 1, 1, 1\n" + "".join("mov r%d, c%d\n" % (k % 6, k % 8) for k in range(24)),
    ]
    bad = [
        "", "\n\n", "vs", "vs.1", "vs.1.1", "ps.1.1\n", "vs.1.1\nmov", "vs.1.1\nmov r0,", "vs.1.1\nmov r0 v0\nmov r1, v1\n", "mov r0, v0\n", "vs.1.1\nfoo r0\n",
        "vs.256.0\nmov r0, v0\n", "ps.1.300\nmov r0, v0\n", "vs.1.1\nmov q0, v0\n", "vs.1.1\nmov r0.q, v0\n", "vs.1.1\nmov r0.yx, v0.xyzwx\n", "vs.1.1\nmov r0, v0.q\n",
        "vs.1.1\nmov r9999999, v0\n", "vs.1.1\nmov r0, c[9999]\n", "vs.1.1\nmov r0, c[8000 + 200]\n", "vs.1.1\nmov r0, c[a0.x + 9999]\n", "vs.1.1\nmov r0, c[a0]\n",
        "vs.1.1\nmov r0, c[a0.y]\n", "vs.1.1\nmov r0, c[r0]\n", "vs.1.1\nmov r0, c[a0.x + a0.x]\n", "vs.1.1\nmov r0, v[a0.x]\n", "vs.1.1\nmov r0, v[5]\n",
        "vs.1.1\nmov r0, 1 - v0\n", "vs.1.1\n+mov r0, v0\n", "vs.1.1\n+nop\n+add r0, r0, r0\n+sub r0, r0, r0\n+mad r0, r0, r0, r0\n", "vs.1.1\nmov_x2 r0, v0\n",
        "vs.1.1\nmov r0, v0_bx2\n", "ps.1.1\nmov r0, c[a0.x]\n", "ps.1.1\nmov r0, c[t0 + 1]\n", "ps.1.4\nmov r0, -c0\nmov r0, 1-c0\nmov r0, c0_bias\nmov r0, -c0_bx2\n",
        "ps.1.4\nmov r0, -r0_dz\nmov r0, -r1_dw\nmov r0, 1 - r0_bx2\n", "ps.1.1\nmov r0, 1 - r0_x2\nmov r0, 0 - r0\nmov r0, 7 - r1\n", "ps.1.1\nmov r0, oPos\nmov oT0, r0\n",
        "vs.1.1\ndef v0, 1, 2, 3, 4\n", "vs.1.1\ndef c[a0.x], 1, 2, 3, 4\n", "vs.1.1\ndef c0, 1, 2, 3\n", "vs.1.1\nmov r0, v0\ndef c0, 1, 2, 3, 4\n",
        "vs.1.1\n#line 100 \"z.vsh\"\nmov q0, v0\nmov r0.q,\nv0\n", "vs.1.1\nmov\nr0.q\n,\nv9z\n\n\n", "vs.1.1\n/* never ends", "vs.1.1\n#define x 1\n",
        "vs.1.1\nmov r0, v0 v0\n", "vs.1.1\n)))\n(((\n", "vs.1.1\nvs.1.1\n", "vs.1.1\nmov r0, v0\nps.1.1\n",
    ]
    return vs, ps, bad


def whole(P, R, system):
    sym = system.sym
    base = {**system.pokes, **jump(0x4C2132, sym["c_new"]), **jump(0x4C20EC, sym["c_delete"])}

    def env(fail=0, ever=0):
        return {**base, H: SEED, FS: i(BIG), FS + 4: "0", FS + 8: i(fail), FS + 12: i(ever), **mem((S1, W(0x11111111, 0x22222222, 0x33333333)))}

    def assemble(text, flags, length=None, at=None, outs=(S1, S1 + 4, S1 + 8), **e):
        d = env(**e)
        if at is None:
            at, data = SHADER, text if isinstance(text, bytes) else text.encode("latin1")
            d.update(mem((SHADER, data + b"\0" * (4 - len(data) % 4))))
            length = len(data) if length is None else length
        P.through(0x4983D7, 0x493190, "%x,%x,%x,%x,%x,%x" % ((at, length, flags) + outs), OURS, d)

    vs, ps, bad = shaders()
    for t in vs + ps + bad:
        for flags in [2, 3]:
            assemble(t, flags)
    for t in vs[:3] + vs[-1:] + ps[:2] + bad[:4] + bad[14:16]:                 # with the runtime's validator, and without places for results
        for flags in [0, 1]:
            assemble(t, flags)
        assemble(t, 3, outs=(0, 0, 0))
        assemble(t, 2, outs=(0, S1 + 4, 0))
    import checks
    x = checks.Exe()
    for va in GAME:
        n = x.read(va, 4000).index(b"\0")
        for flags in [2, 3, 0]:
            assemble(None, flags, length=n, at=va)
    # the driver called by itself, with a file name and a line of the caller's, on an assembler with names already waiting: each allocation refused in turn
    # (once, and from then on). A name whose copy finds no memory is lost; with nothing under it retail reads a null pointer, so the spare ones
    spare, names, out = SHADER - 0x400, SHADER - 0x1000, SHADER - 0x100
    def driver(text, flags, file=None, line=0, **e):
        d = env(**e)
        data = text.encode("latin1")
        d.update(mem((SHADER, data + b"\0" * (4 - len(data) % 4)), (OBJ, b"\0" * 0x3e8), (spare, b"r0\0\0"), (names, W(*[spare] * 200))))
        d.update(mem((OBJ, W(names, 200, 208, 0, 400)), (0x9E9FE38, W(OBJ)), (out, W(0x11111111, 0x22222222, 0x33333333))))
        if file is not None:
            d.update(mem((SHADER - 0x200, file.encode("latin1") + b"\0" * (4 - len(file) % 4))))
        P.through(0x4983D7, 0x4991C7, "@%x,%x,%x,%x,%x,%x,%x,%x,%x" % (OBJ, SHADER, len(data), 0 if file is None else SHADER - 0x200, line, flags, out, out + 4, out + 8), OURS, d)

    for t in vs[:2] + ps[:1] + bad[10:14]:
        for file, line in [(None, 0), ("caller.vsh", 17), ("", 0)]:
            driver(t, 3, file, line)
    for t, flags in [(vs[7], 3), (vs[12], 3), (vs[13], 3), (bad[13], 3), (ps[0], 2), (ps[-1], 3)]:
        for n in list(range(1, 20)) + [21, 23, 26, 30, 35, 42]:
            driver(t, flags, "f.vsh" if n % 3 else None, fail=n, ever=n % 2)


def make(build):
    P = Probes(1108)
    R, add = P.random, P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build)
    sym = system.sym
    fakes = {**system.pokes, **jump(0x4C2132, sym["c_new"]), **jump(0x4C20EC, sym["c_delete"]), **jump(0x496E91, sym["c_error"]), **jump(0x497BC9, sym["c_def"])}

    def env(fail=0, ever=0, fill=0x400):
        d = {**fakes, H: SEED, FS: i(HEAP), FS + 4: "0", FS + 8: i(fail), FS + 12: i(ever)}
        return {**d, **mem((HEAP, b"\xcc" * fill))}

    def call(va, args, obj=None, extra=None, **e):
        add(va, args, {**env(**e), **(obj.pokes() if obj else {}), **(extra or {})})

    def failing():
        """mostly no failing allocation"""
        return dict(fail=R.choice([1, 1, 2, 3]), ever=R.randrange(2)) if R.random() < .15 else {}

    def word():
        return R.choice([0, 1, 2, 0x55, 0x1fff, 0x2000, 0xffff, 0x10000, 0x7fffffff, 0x80000000, 0xffffffff, A0X, R.getrandbits(32), R.getrandbits(32)])

    words = lambda n: [word() for q in range(n)]

    # ---- the containers ----
    for k in range(3):
        call(0x4A5143, "@%x" % OBJ, extra=mem((OBJ, bytes(R.randrange(256) for q in range(24)))))
        call(0x4A520B, "@%x" % OBJ, extra=mem((OBJ, bytes(R.randrange(256) for q in range(24)))))
    for items, count, room, err in [(0, 0, 0, 0), (AT(1), 0, 0, 5), (AT(1), 3, 16, 0), (0, 7, 9, 1)]:
        st = mem((OBJ, W(items, count, room, err)), (AT(1), W(*words(8))))
        call(0x4A5153, "@%x" % OBJ, extra=st)
        call(0x4A5203, "@%x" % OBJ, extra=st)
    for err in [0, 1, DX_FAIL, 0x8007000E, 0xffffffff, 0x80000000]:
        call(0x4A5203, "@%x" % OBJ, extra=mem((OBJ, W(AT(1), 1, 2, err))))
    # push: room 0, full, not full, no array; the allocation refused
    for count, room in [(0, 0), (0, 4), (1, 4), (3, 4), (4, 4), (15, 16), (16, 16), (31, 32), (32, 32), (5, 5), (1, 1)]:
        for null in [0, 1]:
            for fail in [0, 1]:
                items = 0 if null and count == room else AT(1)
                call(0x4A5161, "@%x,%x" % (OBJ, word()), extra=mem((OBJ, W(items, count, room, R.choice([0, 9]))), (AT(1), W(*words(32)))), fail=fail)
    # pop: empty and not, with and without a place for the value
    for count in [0, 0, 1, 2, 7]:
        for out in [0, AT(2), AT(2) + 4, OBJ + 16]:
            call(0x4A51CF, "@%x,%x" % (OBJ, out), extra=mem((OBJ, W(AT(1), count, 16, R.choice([0, 3]), 0x99999999)), (AT(1), W(*words(16))), (AT(2), W(5, 6))))
    # strings
    texts = ["", "x", "xyzw", "c12_bias", "a" * 3, "b" * 4, "d" * 5, "e" * 31, "f" * 32, "g" * 255, "\x80\xff"]
    for t in texts + [None]:
        for count, room in [(0, 0), (2, 8), (16, 16), (3, 3)]:
            st = mem((OBJ, W(AT(0) if room else 0, count, room, R.choice([0, 9]), R.randrange(1000))), (AT(0), W(*words(32))), (NAMES, cstr(t or "")))
            call(0x4A524F, "@%x,%x" % (OBJ, NAMES if t is not None else 0), extra=st, **failing())
    for count, room in [(0, 0), (2, 8), (16, 16), (3, 3)]:
        for fail, ever in [(1, 0), (1, 1), (2, 0)]:
            st = mem((OBJ, W(AT(0) if room else 0, count, room, 0, 40)), (AT(0), W(*words(32))), (NAMES, cstr("abc")))
            call(0x4A524F, "@%x,%x" % (OBJ, NAMES), extra=st, fail=fail, ever=ever)
    for items in [[], [0], [NAMES, 0, NAMES + 4, 0, 0, NAMES + 8], [0, 0], [NAMES] * 17]:
        for null in [0, 1]:
            st = mem((OBJ, W(0 if null else AT(0), len(items), 32, 0, 3)), (AT(0), W(*items, 0x123, 0x456)))
            call(0x4A521E, "@%x" % OBJ, extra=st)

    # ---- masks and swizzles ----
    def readers(va, extra_texts):
        ts = ["", "x", "y", "z", "w", "r", "g", "b", "a", "xy", "xz", "xw", "yz", "yw", "zw", "xyz", "xyw", "xzw", "yzw", "xyzw", "rgba", "rg", "ba",
              "xgza", "rybw", "yx", "xx", "wz", "ab", "xyzwx", "xyzwz", "q", "xq", "xyq", "xyzq", "X", "W", "x ", " x", ".x", "\x80", "x\xf8", "v", "s", "c", "h",
              "f", "i", "{", "`"] + extra_texts
        for k in range(80):
            ts.append("".join(R.choice("xyzwrgbaxyzwq.1_\xf0") for q in range(R.randrange(1, 8))))
        for k in range(60):
            ts.append("".join(R.choice("xyzwrgba") for q in range(R.randrange(1, 6))))
        for t in ts:
            o = Obj(R)
            call(va, "@%x,%x" % (OBJ, SRC), o, mem((SRC, cstr(t))))
        call(va, "@%x,0" % OBJ, Obj(R))

    readers(0x4976DE, ["".join(c for q, c in enumerate("xyzw") if m >> q & 1) for m in range(1, 16)])
    readers(0x497787, ["".join(R.choice("xyzw") for q in range(4)) for k in range(60)] + ["wwww", "zyxw", "xxxxx", "rrrrr", "abgr", "wxyz"])

    # ---- registers ----
    prefixes = ["v", "r", "c", "a", "t", "oPos", "oPts", "oFog", "oD", "oT"]
    odd = ["", "x", "V", "o", "oPosx", "oPo", "oP", "cc", "vv", "rr", "tt", "aa", "oDx", "p", "s", "\xe0", "_", "."]
    numbers = ["", "0", "1", "2", "7", "95", "96", "8191", "8192", "16383", "65536", "2147483648", "4294967295", "4294967296", "99999999999", "007"]
    suffixes = ["", "_bias", "_bx2", "_x2", "_dz", "_db", "_dw", "_da", "_biasx", "_bia", "_bx", "_bx2x", "_x4", "_x", "_d", "_dzz", "_", "x", ".x", "_BIAS", " ", "a0"]
    indexes = [0, 1, 5, 0x1fff, 0x2000, 0x2007, 0x3fff, 0x4000, A0X | 0x2000, 0xffffffff]

    def register(name, pixel=None, relative=None, index=None):
        pixel = R.randrange(2) if pixel is None else pixel
        relative = (1 if R.random() < .2 else 0) if relative is None else relative
        o = Obj(R)
        o.f[PS] = pixel * R.choice([1, 1, 2])
        o.f[VERSION] = R.choice(VERSIONS)
        call(0x497828, "@%x,%x,%x,%x" % (OBJ, SRC, R.choice(indexes) if index is None else index, relative * R.choice([1, 1, 7])), o, mem((SRC, cstr(name))))

    for pixel in [0, 1]:
        for p in prefixes:
            for n in ["", "0", "3"]:
                register(p + n, pixel, 0)
            register(p + R.choice(numbers), pixel, 0)
            register(p, pixel, 1)
            register(p + "3", pixel, 1)
        for p in odd:
            register(p + R.choice(["", "1"]), pixel, 0)
        for s in suffixes:
            register("v1" + s, pixel, 0)
            register(R.choice("rct") + "2" + s, pixel, 0)
            register("r" + s, pixel, 0)
    for n in numbers:
        register("c" + n, 0, 0)
        register("r" + n, 1, 0)
        register("c" + n, 0, 1)
        register("oD" + n, 0, 0)
    for k in range(40):
        register("c", R.randrange(2), 1, R.choice(indexes))
        register(R.choice(["v", "r", "cx", "c1", "c0", "a", ""]), R.randrange(2), 1, R.choice(indexes))
    for k in range(500):
        register(R.choice(prefixes + prefixes + odd) + R.choice(numbers[:6] + numbers) + (R.choice(suffixes) if R.random() < .4 else ""))

    # more text behind the name's end: a suffix stepped over by a byte too many would read it
    for s_ in ["_bias", "_bx2", "_x2", "_dz", "_db", "_dw", "_da"]:
        for tail in [b"z", b"_x2", b"7"]:
            call(0x497828, "@%x,%x,0,0" % (OBJ, SRC), Obj(R, f={**Obj(R).f, PS: 1}), mem((SRC, cstr(b"r1" + s_.encode() + b"\0" + tail))))

    # ---- debug tokens ----
    def code_stack(o, R=R):
        n = R.choice([0, 1, 5, 14, 15, 16])
        o.set(CODE, words(n), R.choice([n, n, n + 1, 32 if n < 32 else n, n + 2]))
        return o

    for k in range(120):
        length = k % 18 if k < 72 else R.choice([4, 5, 8, 12, 16, 17, 31, 64, 100, 200])
        o = code_stack(Obj(R))
        o.f[DEBUG] = 0 if k % 9 == 0 else R.choice([1, 1, 2])
        start = SRC + R.randrange(4)
        o.f[SOURCE], o.f[END] = start, start + length
        call(0x497C72, "@%x" % OBJ, o, mem((SRC, bytes(R.randrange(1, 256) for q in range(212)))), **failing())
    # a text so long that the comment token's length runs out of its bits: the first push is kept, the rest find no memory
    for length in [0x1fff8, 0x1fffb, 0x1fffc, 0x1fffd, 0x20000, 0x20005]:
        o = Obj(R).set(CODE, words(3), 4)
        o.f[DEBUG] = 1
        o.f[SOURCE], o.f[END] = 0x401000, 0x401000 + length
        call(0x497C72, "@%x" % OBJ, o, fail=1, ever=1)

    files = ["", "a", "ab", "abc", "abcd", "abcde", "abcdefg", "abcdefgh", "shader.vsh", "C:\\dir\\f.psh", "x" * 40, "\xfe\x80"]
    for k in range(200):
        o = code_stack(Obj(R))
        o.f[DEBUG] = 0 if k % 8 == 0 else 1
        f = R.choice(files)
        g = R.choice([f, f, R.choice(files), f + "z", f[:-1], f[:-1] + "Q"])
        o.texts[FILE], o.texts[DFILE] = f, g
        o.f[LINE] = R.choice([1, 2, 7, 0, 0xffffffff])
        o.f[DLINE] = R.choice([o.f[LINE], o.f[LINE], 0, 1, 2, 7])
        call(0x497D48, "@%x" % OBJ, o, **failing())

    # ---- the grammar's action ----
    def rule(n, o, extra=None, **e):
        call(0x4983D7, "@%x,%x" % (OBJ, n & 0xFFFFFFFF), o, extra, **e)

    def some(o, k, items, short=False):
        """the stack with what the rule wants on top of a few more; short: fewer than it wants"""
        if short:
            items = items[len(items) - R.randrange(len(items) + 1):] if items else []
            o.set(k, items)
        else:
            o.set(k, words(R.randrange(3)) + items)
        return o

    # numbers that no rule reads, and the ones that only report: with a stack that ran dry earlier
    errs = [0, 0, 1, 0x7fffffff, 0x80000000, DX_FAIL, 0x8007000E, 0xffffffff]
    for n in [0, 1, 2, 3, 6, 7, 8, 9, 11, 12, 45, 46, 51, 52, 53, 100, 0x80000004, 0xffffffff, 0x104]:
        o = Obj(R)
        for k in range(8):
            o.set(k, words(2), error=R.choice(errs))
        rule(n, o)
    for k in range(8):                                    # each stack's error alone, then with all behind it
        for e in [DX_FAIL, 0x80000000, 1, 0xffffffff]:
            o = Obj(R).set(k, words(1), error=e)
            rule(R.choice([0, 6, 45]), o)
        o = Obj(R)
        for q in range(k, 8):
            o.set(q, words(1), error=DX_FAIL)
        rule(12, o)
    for n in [4, 5]:
        for major, minor in [(1, 0), (1, 1), (1, 2), (1, 3), (1, 4), (2, 0), (0, 0), (255, 255), (256, 0), (0, 256), (1, 0xffffffff), (0x80000000, 1), (0x100, 0x100), (1, 255), (255, 1)]:
            o = Obj(R)
            o.f[PS] = R.randrange(2) * 5
            o.f[VERSION] = R.choice(VERSIONS)
            o.f[DEBUG] = R.randrange(2)
            rule(n, some(o, INTS, [major, minor]))
        for q in range(4):
            rule(n, some(Obj(R), INTS, [1, 1], True))
    for k in range(40):                                   # def
        o = some(Obj(R), PARAMS, [word()], k % 7 == 0)
        some(o, FLOATS, words(4), k % 5 == 0)
        rule(10, o)
    opcodes = [1, 2, 3, 4, 5, 9, 0x40000003, 0x40000002, 0x00010003, 0xffff0003, 0x00000103, 0x0000fffd, 0x40000001, 0x10003, 0x80000003, 7, 0x42]
    for n, params in zip(range(13, 18), range(5)):
        for k in range(140 if params == 3 else 30):
            o = Obj(R)
            o.f[PS] = R.randrange(2)
            some(o, OPCODES, [R.choice(opcodes), R.choice([0, 0x00100000, 0x01000000, 0x0f100000, R.getrandbits(32)])], k % 11 == 10)
            some(o, PARAMS, [R.getrandbits(32) if q % 2 else word() for q in range(params)], k % 13 == 12)
            code_stack(o)
            rule(n, o, **failing())
    for k in range(30):
        rule(18, some(Obj(R), PARAMS, [word()], k == 0))
        rule(23, some(Obj(R), PARAMS, [word()], k == 0))
        o = Obj(R)
        rule(31, o)

    masks = ["x", "y", "z", "w", "xyzw", "rgb", "xy", "zw", "a", "", None, "q", "yx", "xx"]
    swizzles = ["x", "w", "xyzw", "wzyx", "rgba", "yy", "xyz", "zz", "", None, "q", "xyzwx", "xq"]
    registers = [p + n for p in ["v", "r", "c", "a", "t", "oD", "oT"] for n in ["0", "1", "95"]] + ["oPos", "oFog", "oPts", "q1", "c9999", "c", "v1_bias", "r0_bx2"]
    def named(n, name, params, short=False):
        o = Obj(R)
        o.f[PS] = R.randrange(2)
        o.f[VERSION] = R.choice(VERSIONS)
        o.names = ([] if R.random() < .7 else ["below"]) + ([name] if name is not Ellipsis else [])
        o.strings = R.randrange(100)
        some(o, LINES, [R.randrange(1, 50)], short)
        some(o, PARAMS, params, short)
        rule(n, o, **failing())
    for m in masks:
        for q in range(3):
            named(19, m, [R.getrandbits(32)])
    # a destination that would be refused as a source: ps.1.4, a constant with a modifier
    for t in [0x21000001, 0x25000002, 0xa1000000]:
        for n, name in [(19, "x"), (19, "q")]:
            o = Obj(R)
            o.f[PS], o.f[VERSION], o.names = 1, PS14, [name]
            some(o, LINES, [3])
            some(o, PARAMS, [t])
            rule(n, o)
    for m in swizzles:
        for q in range(3):
            named(24, m, [R.getrandbits(32)])
    named(19, Ellipsis, [word()]); named(19, "x", [word()], True)
    named(24, Ellipsis, [word()]); named(24, "x", [word()], True)
    for name in registers:
        named(25, name, [])
    for k in range(50):
        named(26, R.choice(["c", "c", "c", "v", "r", "c1", "oPos"]), [R.choice(indexes)])
    named(25, "c1", [], True)
    named(26, "c", [5], True)

    # source modifiers: every value of the four bits, constant or not, ps.1.4 or not
    for n in [20, 21, 22]:
        for mod in range(16):
            for kind in [0x20000000, 0, 0x30000000, 0xa0000000]:
                for version, pixel in [(PS14, 1), (0xFFFF0103, 1), (0xFFFE0101, 0)] + [(PS14, 0)] * (n == 22):
                    if kind == 0xa0000000 and version != PS14:
                        continue
                    o = Obj(R)
                    o.f[VERSION], o.f[PS] = version, pixel
                    some(o, PARAMS, [kind | mod << 24 | R.randrange(8) | R.choice([0, 0x80000000, 0x00e40000])])
                    some(o, INTS, [R.choice([0, 1, 7])], R.random() < .05)
                    rule(n, o)
        rule(n, Obj(R))
        for version in VERSIONS:
            o = Obj(R)
            o.f[VERSION], o.f[PS] = version, 1
            rule(n, some(some(o, PARAMS, [0x21000001]), INTS, [1]))

    # the index expression
    a0s = [A0X, A0X | 1, A0X | 0x2000, 0xB0E40000, 0x30000000, 0xA0000000, 0xB0010000, 0, 0x90000000, 0x80000000, 0xffffffff]
    for t in a0s:
        for pixel in [0, 1]:
            o = Obj(R); o.f[PS] = pixel
            rule(27, some(o, PARAMS, [t]))
            for more in [5, 0x2005, 0, 0x2000, 0x1fff, 0xffffdfff]:
                o = Obj(R); o.f[PS] = pixel
                rule(29, some(o, PARAMS, [t, more]))
    rule(27, Obj(R))
    rule(29, Obj(R))
    for number in [0, 1, 0x1ffe, 0x1fff, 0x2000, 0x2001, 0x3fff, 0x4000, 0x80000000, 0xffffffff, 0xffffe000]:
        rule(28, some(Obj(R), INTS, [number]))
        for more in [0, 1, 0x1fff, 0x2000, 0x2001, 0x3fff, 0xffffffff, 0xB0000000, 0x12345678, 0xffffe000]:
            rule(30, some(some(Obj(R), INTS, [number]), PARAMS, [more]))
    rule(28, Obj(R))
    rule(30, Obj(R))
    for k in range(40):
        rule(30, some(some(Obj(R), INTS, [R.randrange(0x3000)]), PARAMS, [R.getrandbits(32)]), **failing())

    # opcodes: plain and with `+`
    for n in range(32, 42):
        for k in range(14):
            o = Obj(R)
            o.f[PS] = k & 1
            o.f[DEBUG] = k >> 1 & 1
            o.f[OPCODE] = R.choice(opcodes + [R.getrandbits(32)])
            o.texts[FILE], o.texts[DFILE] = R.choice(["", "f"]), R.choice(["", "f"])
            o.f[DLINE] = R.choice([o.f[LINE], 1])
            m = R.choice([0, 2, 15, 16])
            o.set(OPCODES, words(m), R.choice([m, m + 1, m + 2]))
            code_stack(o)
            rule(n, o, **failing())

    # numbers into floats
    ints = [0, 1, 2, 10, 0xffffff, 0x1000000, 0x1000001, 0x1000003, 0x3ffffff, 0x7fffffbf, 0x7fffffc0, 0x7fffffff, 0x80000000, 0x80000001, 0x80000080,
            0x80000081, 0xffffff7f, 0xffffff80, 0xffffffff, 0x01234567, 0xfedcba98]
    for n in [42, 43, 44]:
        for v in ints:
            rule(n, some(Obj(R), INTS, [v]))
        rule(n, Obj(R))
        for k in range(3):
            m = R.choice([0, 16])
            o = some(Obj(R), INTS, [R.getrandbits(32)])
            o.set(FLOATS, words(m), m)
            rule(n, o, **failing())
    for v in [0, 0x80000000, F32(1.0), F32(-2.5), 0x7f800000, 0xff800000, 0x7fc00000, 0x7f800001, 0xff800123, 0xffc00000, 1, 0x80000001, 0x007fffff, 0x7f7fffff]:
        rule(47, some(Obj(R), FLOATS, [v]))
    rule(47, Obj(R))

    # names and number texts
    for k, t in enumerate(["x", "c12", "xyzw", "", "a" * 255, "oPos", "v0_bx2"] * 3):
        o = Obj(R)
        o.texts[TOKEN] = t
        o.strings = R.randrange(100)
        m = R.choice([0, 3, 16])
        o.names = ["n%d" % q for q in range(m)]
        o.set(NAMES_, [], R.choice([m, m + 1]))
        o.set(LINES, words(m), R.choice([m, m + 1]))
        o.f[LINE] = R.randrange(1000)
        rule(48, o, **failing())
    for fail, ever in [(1, 0), (1, 1), (2, 0), (2, 1), (3, 0)]:
        o = Obj(R).set(LINES, [], 0)
        rule(48, o, fail=fail, ever=ever)
    for t in ["0", "1", "95", "4294967295", "99999999999999", "12abc", "007", "", "x", "2147483648"]:
        o = Obj(R)
        o.texts[TOKEN] = t
        m = R.choice([0, 1, 16])
        o.set(INTS, words(m), R.choice([m, m + 1]))
        rule(49, o, **failing())
    floats = ["0.", "0.0", "1.0", "0.5", "2.5e3", "1e5", "1e-5", "1.e+2", "3.14159265358979", "0.1", "123456789.5", "1e40", "1e-50", "16777217.0", "0.000000000000000000001",
              "340282356779733642999999999999999999999.", "1.17549435e-38", "7.0f", "1..2", "5", "1e", "2e+", "4294967296.5", "0e0",
              "1234567890123456789012345678901234567890.5"]
    for t in floats + ["%d.%d" % (R.randrange(10**6), R.randrange(10**9)) for q in range(30)] + ["%d.%de%d" % (R.randrange(10), R.randrange(10**12), R.randrange(-44, 39)) for q in range(30)]:
        o = Obj(R)
        o.texts[TOKEN] = t
        m = R.choice([0, 1, 16])
        o.set(FLOATS, words(m), R.choice([m, m + 1]))
        rule(50, o, **failing())
    whole(P, R, system)
    return P
