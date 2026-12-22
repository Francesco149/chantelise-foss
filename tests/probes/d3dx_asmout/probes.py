"""d3dx_asmout's probes: the containers and the name readers, then the grammar's action on a made-up assembler with chosen stacks, token text, opcode word
and versions, then whole shaders through retail's front half (D3DXAssembleShader) with the module's functions in the port's half. Callees: system.c."""
import os, struct

from probelib import *

OBJ = S1                                                  # the assembler, 0x3e8 bytes
TEXT, NAMES, SRC = S3, S4, S5                             # the object's texts, names waiting, a source text
AT = lambda k: AR + 0x80 * k                              # the arrays of the stacks: 0 names, 1 .. 7 stacks, 8 errors
HEAP = BUF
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
    return P
