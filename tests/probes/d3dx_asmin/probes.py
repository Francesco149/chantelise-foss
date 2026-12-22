"""d3dx_asmin's probes: each function on a made-up assembler (the classifier over every word, the lexer at chosen places of chosen texts, the parser on
scripted tokens and with patched tables, the driver with a made-up parser and system, the error list, `def`, constructor and destructor), then whole
shaders through D3DXAssembleShader and the driver with this module and the writing half in the port's half (`^VA`). Callees: system.c."""
import importlib.util, os, struct

from probelib import *

OBJ = S1                                                  # the assembler, 0x3e8 bytes (S1 .. S2)
NAMES, SPARE = S3, S4                                     # texts of a list
AT = lambda k: AR + 0x80 * k                              # the arrays of the stacks: 0 names, 1 .. 7 stacks, 8 errors
TEXT, SRC, BIG = X + 0x4700, X + 0x4700, X + 0xA700       # a source text; the allocator's blocks
SCRIPT = FDATA + 0x40                                     # the made-up lexer's (token, how often)
MINE = [0x493190, 0x496d59, 0x496e02, 0x496fc7, 0x497ebf, 0x498d0e, 0x4991c7, 0x497bc9, 0x496e91, 0x4a5302]
ASMOUT = [0x4976de, 0x497787, 0x497828, 0x497c72, 0x497d48, 0x4983d7, 0x4a5143, 0x4a5153, 0x4a5161, 0x4a51cf, 0x4a5203, 0x4a520b, 0x4a521e, 0x4a524f]
GAME = [0x4d1280, 0x4d1790, 0x4d1f2c, 0x4d2830, 0x4d329c, 0x4d37ac, 0x4d3f48, 0x4d484c]      # the game's vertex shaders, read where they are
# offsets in the assembler
STACK = [0] + [0x14 + 0x10 * k for k in range(7)] + [0x84]
NAMES_, LINES, INTS, FLOATS, PARAMS, OPCODES, CONSTANTS, CODE, ERRORS = range(9)
FAILED, CBYTES, BYTES, NERR, PS, DEBUG, VERSION, SOURCE, LSTART, ATP, END = 0x98, 0x9c, 0xa0, 0xa4, 0xac, 0xb0, 0xb4, 0xb8, 0xbc, 0xc0, 0xc4
TOKEN, OPCODE, MODS, LINE, FILE, DLINE, DFILE, INSTMT, STLINE, USEERR, ERRLINE = 0xc8, 0x1c8, 0x1cc, 0x1d0, 0x1d4, 0x2d4, 0x2d8, 0x3d8, 0x3dc, 0x3e0, 0x3e4
# the parser's variables and byacc's tables (src/d3dx_asmin.c)
YYSS, YYVS, YYLVAL = 0x9e9fa30, 0x9e9f260, 0x9e9fe18
YYLHS, YYLEN, YYDEFRED, YYSINDEX, YYRINDEX, YYGINDEX, YYTABLE, YYCHECK = 0x533520, 0x533588, 0x5335f0, 0x5336e8, 0x5337b0, 0x533878, 0x5338a8, 0x533ab8
VS11, PS11, PS13, PS14 = 0xFFFE0101, 0xFFFF0101, 0xFFFF0103, 0xFFFF0104
W_VS, W_PS, W_DEF, OP0, OP1, OP2, OP3, OP4, ID, INT, FLOAT, END_ = range(257, 269)


def cstr(s):
    b = s if isinstance(s, bytes) else s.encode("latin1")
    return b + b"\0" * (4 - len(b) % 4)


def field(d, o, v):
    d[OBJ + o] = i(v)


def stack(d, k, items, room=None, error=0):
    """stack k of the assembler with these items (0 names, 1 .. 7, 8 errors)"""
    room = max(len(items), 16) if room is None else room
    assert len(items) <= 32 and room >= len(items)
    put(d, OBJ + STACK[k], W(AT(k) if room else 0, len(items), room, error))
    if room:
        put(d, AT(k), W(*(list(items) + [0x77000000 + k * 0x100 + q for q in range(len(items), min(32, len(items) + 3))])))


# ---- the classifier ----
WORDS = ["nop", "mov", "add", "sub", "mad", "mul", "dp3", "dp4", "frc", "lrp", "cnd", "cmp", "phase", "texcrd", "texkill", "texdepth", "texld", "bem",
         "texcoord", "tex", "texbem", "texbeml", "texreg2ar", "texreg2gb", "texm3x2pad", "texm3x2tex", "texm3x3pad", "texm3x3tex", "texm3x3spec",
         "texm3x3vspec", "texm3x2depth", "texdp3", "texreg2rgb", "texm3x3", "texdp3tex", "rcp", "rsq", "min", "max", "slt", "sge", "exp", "log", "lit",
         "dst", "m4x4", "m4x3", "m3x4", "m3x3", "m3x2", "expp", "logp"]
MODIFIERS = ["", "_x2", "_x4", "_x8", "_d2", "_d4", "_d8", "_sat", "_x2_sat", "_x4_sat", "_d8_sat", "_sat_x2", "_sat_sat", "_x2_x2", "_", "__",
             "___", "_x2_", "_sat_", "_x2_sat_", "_x2_sat_x", "_bogus", "_X2", "_SAT", "_x", "_x16", "_d1", "_satt", "_sa", "_x2x", "_123456789012345",
             "_1234567890123456", "_x2_123456789012345", "_x2_1234567890123456", "_x2__sat", "__sat"]


def classifier(P, add, fakes, R):
    def one(word, pixel, version):
        d = {**fakes, **mem((OBJ + TOKEN, cstr(word)))}
        field(d, PS, pixel)
        field(d, VERSION, version)
        field(d, OPCODE, 0x11111111)
        field(d, MODS, 0x22222222)
        add(0x496FC7, "@%x" % OBJ, d)

    for w in WORDS:
        one(w, 0, VS11)
        one(w, 1, PS11)
        one(w, R.choice([1, 2]), PS14)
        one(w, 1, R.choice([0, PS13, 0xFFFF0105, 0xFFFF0103, 0xFFFFFFFF, VS11]))
        one(w, 0, R.choice([0, PS14, 0xFFFF0200]))
    for m in MODIFIERS:
        for w in ["mov", "add", "texld", "tex", "rcp", "lrp", "phase", "nothing", "texm3x3vspec"]:
            one(w + m, 1, R.choice([PS11, PS14]))
        for w in ["mov", "mul", "rcp", "zz"]:
            one(w + m, 0, VS11)
    odd = ["", "n", "no", "nopp", "NOP", "Mov", "mov ", "xnop", "movx", "a", "abcdefghijklmn", "abcdefghijklmno", "abcdefghijklmnop", "abcdefghijklmnopq",
           "abcdefghijklmno_x2", "abcdefghijklmnop_x2", "texm3x3vspecxxx", "texm3x3vspecxxxx", "a" * 100, "a" * 255, "mov_" + "a" * 250,
           "\x80", "mov\xff", "_", "_mov", "_x2", "vs", "ps", "def", "mov_x2_" + "b" * 100, "mov_x2_" + "b" * 200, "add_sat_" + "c" * 200]
    for w in odd:
        for pixel in [0, 1]:
            one(w, pixel, R.choice([PS11, PS14, VS11]))
    for k in range(200):
        w = R.choice(WORDS + ["x", ""])
        if R.random() < .3:
            j = R.randrange(len(w) + 1)
            w = w[:j] + R.choice("_x2psdt3q") + w[j + R.randrange(2):]
        for q in range(R.choice([0, 1, 1, 2, 3])):
            w += "_" + R.choice(["x2", "x4", "x8", "d2", "d4", "d8", "sat", "", "y", "x", "d"])
        one(w, R.randrange(2), R.choice([0, VS11, PS11, PS13, PS14, 0xFFFF0105]))


# ---- the lexer ----
def lexer(P, add, fakes, R):
    def one(text, at=0, version=VS11, line_start=None, end=None, pixel=None):
        data = text if isinstance(text, bytes) else text.encode("latin1")
        base = TEXT + R.randrange(4)
        d = {**fakes, H: SEED}
        put(d, base, data + b"\0" * 12)
        n = len(data) if end is None else end
        field(d, SOURCE, base)
        field(d, LSTART, base + (at if line_start is None else line_start))
        field(d, ATP, base + at)
        field(d, END, base + n)
        field(d, PS, R.randrange(2) if pixel is None else pixel)
        field(d, VERSION, version)
        field(d, LINE, R.randrange(1, 50))
        field(d, INSTMT, R.randrange(2))
        field(d, STLINE, R.randrange(50))
        field(d, OPCODE, 0x11111111)
        field(d, MODS, 0x22222222)
        put(d, OBJ + TOKEN, b"~" * 16)
        put(d, OBJ + FILE, b"#" * 16)
        add(0x497EBF, "@%x" % OBJ, d)

    def every(text, versions=(VS11,), starts=False):
        data = text if isinstance(text, bytes) else text.encode("latin1")
        for k in range(len(data) + 1):
            for v in versions:
                one(data, k, v)
                if starts:
                    one(data, k, v, line_start=max(0, k - 1))
                    one(data, k, v, line_start=k + 1)

    for t in ["", " ", "\n", " \t\r\v\f x", "; c\nx", ";", ";c", "//c\nx", "//", "//\n\n", "/*c*/x", "/**/x", "/*\n\n*/x", "/* never", "/*", "/*\n", "/**",
              "/***/x", "/*/x", "/*//*/x", "/", "/x", "/ /", "*/", "a/*x*/b", "\n\n  \n x", "x", "  x\n", "\r\n\r\n+", "/*\r\n*/.", "\0", "a\0b"]:
        every(t, (0, VS11))
    for t in ["#", "#\n", "# line 5\n", "#define a\nx", "x#line 5\n", " #line 5\n", "#line", "#line\n", "#line ", "#line 5", "#line 5\n", "#lines 7\nx",
              "#line7\nx", "#lin 5\nx", "#Line 5\n", "#line x\n", "#line -3\n", "#line \t 12 \t \n", "#line   0\n", '#line 5 "a"\nx', '#line 5"a"\n',
              '#line 5 a "b" c\n', '#line 5 "abc', '#line 5 "abc\nx', '#line 5 "', '#line 5 ""\n', '#line 5 "a"x"y"\n', '#line 5 "a\\\\b"\n',
              '#line 5 "a\\b"\n', '#line 5 "a\\\n', '#line 5 "a\\\\"\n', '#line 5 "\\\\\\\\x"\n', '#line 5 "\\\\\\"\n', '#line 4294967295 "n"\n',
              '#line 99999999999 "n"\n', '#line "f.vsh"\n', '#line 3 f.vsh\n', '#linexyz 8 "q"\n', '#line\t9\t"t"\r\n', '#line 5 "a\n"b"\n']:
        one(t, 0, VS11, line_start=0)
        one(t, 0, 0, line_start=0)
        one(t, t.find("#"), VS11, line_start=t.find("#"))
        one(t, t.find("#"), VS11, line_start=0 if t.find("#") else 1)
    one("#line 5 \"a\"\nx", 0, end=3, line_start=0)
    for n in [1, 2, 254, 255, 256, 300, 500]:
        one('#line %s "f"\n' % ("1" * n), line_start=0)
        one('#line 4 "%s"\n' % ("n" * n), line_start=0)
    one('#line 4 "%s\\\\%s"\n' % ("n" * 253, "m" * 20), line_start=0)

    # the text ends inside a comment or a `#line`, and more stands behind it that must not be read
    for t in ['#line 12 "ab\\\\c" x\n', '#line 7 "q"5 "r"', '#linex 3 "a\\\\"9', '#line  45 "z', '#line 5 77 "n\\', "x//y//", "x/*y*/z", "/**//", "/*x*/", "a//*"]:
        for k in range(len(t) + 1):
            one(t, 0, VS11, line_start=0, end=k)
    for t in ["\n#line 9\nx", "\n#x\ny", "a\n#line 3\n", '#line 123456789\n#line 5\nx', '#line 987654321012 "a"\n#line 42 "b"\nx',
              "#line 11111111111\n# line\n#line 2\nx"]:
        for v in [0, VS11]:
            one(t, 0, v, line_start=0)
    for n in [254, 255, 256, 257, 300]:
        one("#line %s\nx" % ("123456789" * 40)[:n], line_start=0)
    for t in ["1ex", "1e ", "1e,", "1e)", "1e\n", "2.e+x", "1ex5", "3e.."]:
        one(t)
    words = ["a", "Z", "ab_c1", "vs", "ps", "def", "vs1", "v", "p", "d", "de", "deff", "VS", "Ps", "Def", "nop", "mov_sat", "mov_x2", "add", "tex",
             "texld", "rcp", "r0", "c12", "oPos", "oT3", "a0", "v0_bx2", "x_", "x__y", "frc_", "phase"]
    for w in words:
        for tail in ["", " ", "\n", ".x", "[", ",", "+", "-", "_", "!", "\x80", "\xe9"]:
            one(w + tail, 0, R.choice([0, VS11, PS11, PS14]))
    for n in [253, 254, 255, 256, 257, 300]:
        for tail in ["", " y", "_y"]:
            one("q" * n + tail)
            one("7" * n + tail, 0, R.choice([0, VS11]))
    one("vs" + "_" * 300)
    one("add" + " " * 3, 0, end=3)
    one("addx", 0, end=3)
    one("12345", 0, end=3)

    numbers = ["0", "1", "123", "9", "1.", "1.5", "1.5.5", "1e5", "1E5", "1e+5", "1e-5", "1e", "1e+", "1ee5", "1.e+", "1.5f", "1f", "1ff", "2F", "12+3",
               "12-3", "1e5+2", "1e5-2", "5e++1", "007", "1..2", "3.14f,", "1.0e+10f", "1x", "1_", "1.x", "0x10", "4294967296", "1\n2", "1 2"]
    for t in numbers:
        for v in [0, VS11, 1]:
            one(t, 0, v)
            one("x" + t, 1, v)
    every("1.5e+3f", (0, VS11))
    one("e+5", 1, VS11)
    one("e+5", 1, 0)
    every("5+", (0, VS11))
    one("1.5", 0, VS11, end=1)
    one("1f", 0, VS11, end=1)

    for c in "+-,.[](){}:;*/#\"'!?@$%^&=<>|~`\\_\x01\x07\x7f":
        one(c, 0)
        one(c + "a", 0, 0)
        one(" " + c, 0)
    for c in range(0x80, 0x100):                           # as signed characters, to the C library's ctype as well
        one(bytes([c]), 0, R.choice([0, VS11]))
        one(bytes([0x61, c, 0x62]), 0)
        if c % 8 == 0:
            one(bytes([0x31, c]), 0)
    # the end and past it
    for extra in [0, 1, 2, 5]:
        one("ab", 2 + extra, end=2)
    one("", 0, end=0)
    every("vs.1.1\nmov r0.x, c[a0.x+2] ; c\n+add_sat r1, -r2, 1-r3\n", (0, VS11))
    every("def c0, 1.0, -2.5e3, +3, 4f // x\n/* y */ps . 1 . 4\n", (PS14,))
    pieces = ["a", "mov", "r0", " ", " ", "\n", ";", "//", "/*", "*/", "/", "*", "#", "#line ", "\"", "\\", "1", "5", ".", "e", "+", "-", "f", "_", "x2",
              ",", "[", "]", "def", "vs", "ps", "\x80", "\t"]
    for k in range(600):
        t = "".join(R.choice(pieces) for q in range(R.randrange(1, 14)))
        at = R.choice([0, 0, R.randrange(len(t) + 1)])
        one(t, at, R.choice([0, VS11, PS14]), line_start=R.choice([at, 0, at]))


# ---- the parser ----
class Grammar:
    """token lists by the grammar's rules"""
    def __init__(self, R):
        self.R = R

    def number(self):
        R = self.R
        return R.choice([[], [], [ord("+")], [ord("-")]]) + [R.choice([INT, INT, FLOAT])]

    def register(self, depth):
        if depth < 3 and self.R.random() < .2:
            return [ID, ord("[")] + self.index(depth + 1) + [ord("]")]
        return [ID]

    def index(self, depth=0):
        R = self.R
        head = self.source(depth) if R.random() < .5 else [INT]
        return head + ([ord("+")] + self.index(depth + 1) if depth < 4 and R.random() < .3 else [])

    def source(self, depth=0):
        R = self.R
        s = self.register(depth) + ([ord("."), ID] if R.random() < .25 else [])
        return R.choice([[], [], [], [ord("-")], [INT, ord("-")]]) + s

    def statement(self):
        R = self.R
        n = R.choice([0, 1, 2, 3, 4])
        plus = [ord("+")] if R.random() < .2 else []
        out = plus + [OP0 + n]
        if n:
            out += self.register(0) + ([ord("."), ID] if R.random() < .3 else [])
            for q in range(n - 1):
                out += [ord(",")] + self.source()
        return out

    def program(self):
        R = self.R
        out = [R.choice([W_VS, W_PS]), ord("."), INT, ord("."), INT]
        for q in range(R.choice([0, 0, 1, 2, 3])):
            out += [W_DEF] + self.register(0)
            for k in range(4):
                out += [ord(",")] + self.number()
        for q in range(R.choice([0, 1, 1, 2, 3, 6])):
            out += self.statement()
        return out + [END_]


def runs_of(tokens):
    out = []
    for t in tokens:
        if out and out[-1][0] == t:
            out[-1][1] += 1
        else:
            out.append([t, 1])
    return out


def parser(P, add, fakes, sym, R):
    base = {**fakes, **jump(0x497EBF, sym["c_lex"]), **jump(0x4983D7, sym["c_rule"]), **jump(0x496E91, sym["c_error"])}

    def one(tokens=None, pairs=None, patch=(), lval=0x1234abcd, extra=None):
        pairs = runs_of(tokens) if pairs is None else pairs
        if len(pairs) > 75:
            return
        d = {**base, H: SEED, FS + 16: "0", FS + 20: "0", 0x9E9FE38: i(OBJ)}
        put(d, SCRIPT, W(*[x for p in pairs for x in (p[0], p[1], p[-1] if len(p) > 2 else p[0])], 0, 0, 0))
        d[YYLVAL] = i(lval)
        put(d, YYLVAL + 4, W(0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27))     # yyval, yyvsp, yyssp, yychar, yyerrflag, yynerrs: all set by the parser
        put(d, YYVS, W(*[0x60000000 + k for k in range(8)]))
        put(d, YYSS, W(0x00070005, 0x000a0008))
        for va, b in patch:
            d.update(halves(va, b))
        if extra:
            d.update(extra)
        add(0x498D0E, "-", d)

    def halves(va, values):
        """int16 values at va, the other half of a dword as the exe has it"""
        import checks
        x = checks.Exe()
        start = va & ~3
        data = bytearray(x.read(start, (va + 2 * len(values) - start + 3) & ~3))
        data[va - start:va - start + 2 * len(values)] = struct.pack("<%dh" % len(values), *values)
        return put({}, start, bytes(data))

    g = Grammar(R)
    dot = ord(".")
    head = [W_VS, dot, INT, dot, INT]
    for k in range(260):
        one(g.program(), lval=R.getrandbits(32))
    for k in range(500):                                   # and broken ones
        t = g.program()
        for q in range(R.choice([1, 1, 2, 4])):
            j = R.randrange(len(t))
            what = R.randrange(4)
            new = R.choice([0, 256, W_VS, W_PS, W_DEF, OP0, OP1, OP2, OP3, OP4, ID, INT, FLOAT, END_, ord("+"), ord("-"), ord(","), ord("."), ord("["), ord("]"),
                            ord("("), 1, 46, 269, 1000, 70000, 0x7FFFFFFF, -1, -5, -128])
            if what == 0: del t[j]
            elif what == 1: t.insert(j, new)
            elif what == 2: t[j] = new
            else: t = t[:j]
            if not t:
                t = [new]
        one([x & 0xFFFFFFFF for x in t])
    for t in [[], [0], [END_], [W_VS], [W_VS, dot], head, head + [END_], head + [END_, END_], head + [END_, 0], head + [END_, W_VS], head + [OP0, END_, OP0]]:
        one(t)
    # tokens next to the edges of the tables: every one in every state reached, and numbers far out
    for prefix in [[], [W_VS], head, head + [OP1], head + [OP2, ID], head + [OP1, ID, ord("[")], head + [W_DEF, ID, ord(",")], head + [ord("+")]]:
        for t in list(range(0, 60, 3)) + list(range(90, 96)) + list(range(230, 280, 2)) + [256, 257, 263, 264, 265, 297, 298, 299, 300, 510, 511, 512, 600, 0x10000, 0x7FFFFFFF, 0x80000000, 0xFFFFFF00]:
            one(prefix + [t])
    # deep stacks: statements and index sums wait for the end of their list (500 places)
    for n in list(range(486, 502)) + [520, 700]:
        one(pairs=runs_of(head) + [[OP0, n], [END_, 1]])
    plus = ord("+")
    for n in list(range(486, 502)) + [520]:                  # an index sum of so many numbers, and statements before it
        for lead in [0, 1, 2, 7]:
            one(pairs=runs_of(head) + ([[OP0, lead]] if lead else []) + [[OP1, 1], [ID, 1], [ord("["), 1], [INT, n - 2 * lead, plus], [ord("]"), 1], [END_, 1]])
    # recovery: the exe's tables take `error` nowhere. Patched: a state that shifts it, at a free place of the tables, and what follows
    import checks
    x = checks.Exe()
    T = lambda a, n: list(struct.unpack("<%dh" % n, x.read(a, 2 * n)))
    sindex, table, check = T(YYSINDEX, 100), T(YYTABLE, 264), T(YYCHECK, 264)

    def takes_error(state, target):
        """state shifts `error` to target"""
        n = sindex[state]
        if not n:                                          # no shifts of its own: a row is made
            for k in range(263, 255, -1):
                if check[k] != 256:
                    n = k - 256
                    break
            yield YYSINDEX + 2 * state, [n]
        k = n + 256
        if 0 <= k <= 263:
            yield YYCHECK + 2 * k, [256]
            yield YYTABLE + 2 * k, [target]

    shifting = [s for s in range(100) if 0 <= sindex[s] + 256 <= 263 or not sindex[s]]
    for k in range(400):
        patches = []
        for s in [0 if R.random() < .5 else R.choice(shifting)] + [R.choice(shifting) for q in range(R.randrange(0, 4))]:
            patches += list(takes_error(s, R.choice([s, R.randrange(100)])))
        t = g.program()
        for q in range(R.choice([1, 2, 3, 6])):
            j = R.randrange(len(t) + 1)
            t.insert(j, R.choice([0, ID, INT, ord("("), ord(","), END_, OP0, 256]))
        one(t, patch=patches, lval=R.getrandbits(32))
    for target in [0, 1, 3, 5, 9, 20]:
        for bad in [[ord("(")], [ord("("), ord("(")], [W_VS, ord("("), 0], [W_VS, ord("("), ord(")"), ord("*")], [0], [END_]]:
            one(bad, patch=list(takes_error(0, target)))
            one(bad, patch=list(takes_error(0, target)) + list(takes_error(target, target)))
    for n in range(495, 503):                              # `error` shifted on a full stack
        one(pairs=runs_of(head) + [[OP0, n], [ord("("), 3]], patch=[pp for s in range(100) if s in shifting for pp in takes_error(s, s)][:120])
    # reductions of nothing (a rule of no symbols) grow the stack on the way to a state: the check after a goto
    for n in range(494, 501):
        for rule in [12, 13, 47, 48]:
            one(pairs=runs_of(head) + [[OP0, n], [OP1, 1], [ID, 1], [END_, 1]], patch=[(YYLEN + 2 * rule, [0])])
    for rule in range(1, 50):                              # each rule taking nothing, or one more than it has
        ln = T(YYLEN, 50)[rule]
        for new in [0, 2 if ln == 1 else ln - 1]:
            one(head + [W_DEF, ID, ord(","), INT, ord(","), ord("-"), FLOAT, ord(","), ord("+"), INT, ord(","), INT, OP2, ID, ord("."), ID, ord(","), INT, ord("-"), ID, END_],
                patch=[(YYLEN + 2 * rule, [new])])
    # entries at both edges of the table
    for row, table_of in [(0, YYSINDEX), (0, YYRINDEX)]:
        for n in [-300, -258, -1, 1, 6, 7, 0x107 - 257, 0x108 - 257, 0x107 - 256, 300, 0x7FFF, -0x8000]:
            for token in [W_VS, 0, 0x107, 0x108]:
                patches = [(table_of + 2 * row, [n])]
                k = n + token
                if -8 <= k < 270:
                    patches += [(YYCHECK + 2 * k, [token]), (YYTABLE + 2 * k, [5 if table_of == YYSINDEX else 3])]
                one([token, dot, INT], patch=patches)
    # the table's first entry and places just before it; a state with no row of its own although the table has one at the token's number
    for table_of in [YYSINDEX, YYRINDEX]:
        for n, token in [(-257, W_VS), (-259, W_VS), (-262, W_VS), (-2, 0), (-5, 0), (-40, 40)]:
            k = n + token
            one([token, dot, INT], patch=[(table_of, [n]), (YYCHECK + 2 * k, [token]), (YYTABLE + 2 * k, [5 if table_of == YYSINDEX else 3])])
    for token in [40, 41, 42, 59]:
        for table_of in [YYSINDEX, YYRINDEX]:
            one([token, dot, INT], patch=[(table_of, [0]), (YYCHECK + 2 * token, [token]), (YYTABLE + 2 * token, [5 if table_of == YYSINDEX else 3])])
    for rule in [0, 50, 51, 49, 1]:                          # numbers of rules the exe's tables never give
        patches = [(YYRINDEX, [20]), (YYCHECK + 2 * 60, [40]), (YYTABLE + 2 * 60, [rule])]
        if rule == 0:                                        # its row takes two symbols that are not there: nothing, to the start symbol
            patches += [(YYLEN, [0]), (YYLHS, [0])]
        one([40, 40], patch=patches)
    # the start symbol made with the end already read
    for rule in [13, 33]:
        one([0, 0], patch=[(YYRINDEX, [10]), (YYCHECK + 20, [0]), (YYTABLE + 20, [rule]), (YYLEN + 2 * rule, [0]), (YYLHS + 2 * rule, [0])])
    # `error` shifted from the first entry, and on a full stack from whatever state is on top
    one([40], patch=[(YYSINDEX, [-256]), (YYCHECK, [256]), (YYTABLE, [5])])
    for s_ in shifting:
        for n in [496, 497, 498, 499]:
            patches = list(takes_error(s_, s_))
            if patches:
                one(pairs=runs_of(head) + [[OP0, n], [40, 2]], patch=patches)
    for n in [-40, -5, -3, -1, 1, 0x104, 0x107, 0x108, 0x7000]:      # the gotos' exceptions
        for lhs in [1, 3, 11]:
            state_after = 0
            patches = [(YYGINDEX + 2 * lhs, [n])]
            for top in [0, 4, 5]:
                if -8 <= n + top < 270:
                    patches += [(YYCHECK + 2 * (n + top), [top]), (YYTABLE + 2 * (n + top), [7])]
            one(head + [OP0, END_], patch=patches)


# ---- errors, `def`, constructor, destructor, the error list's buffer ----
def errors(P, add, fakes, sym, R):
    base = {**fakes, **jump(0x4C2132, sym["c_new"]), **jump(0x4C20EC, sym["c_delete"])}

    def env(fail=0, ever=0):
        return {**base, H: SEED, FS: i(BIG), FS + 4: "0", FS + 8: i(fail), FS + 12: i(ever)}

    files = ["", "f.vsh", "C:\\x\\shader.psh", "n" * 200, "n" * 240, "n" * 255]
    formats = [(0x4D7900, []), (0x4D7BC4, []), (0x4D7B14, [SPARE]), (0x4D7BF8, [955]), (0x4D7AF0, [SPARE, 7])]
    fmt = TEXT + 0x400

    def one(file, message, args=(), token="def", **f):
        d = env(**{k: f.pop(k) for k in ["fail", "ever"] if k in f})
        d.update(mem((OBJ + FILE, cstr(file)), (OBJ + TOKEN, cstr(token)), (SPARE, cstr(f.pop("arg", "r9")))))
        if isinstance(message, str):
            put(d, fmt, cstr(message))
            message = fmt
        values = dict(line=7, in_statement=1, statement_line=3, code_bytes=4, use_error_line=0, error_line=9, n=R.randrange(3), failed=0)
        values.update(f)
        for o, k in [(LINE, "line"), (INSTMT, "in_statement"), (STLINE, "statement_line"), (BYTES, "code_bytes"), (USEERR, "use_error_line"), (ERRLINE, "error_line"), (NERR, "n"), (FAILED, "failed")]:
            field(d, o, values[k])
        count = R.choice([0, 1, 16])
        put(d, OBJ + 0x84, W(AT(8), count, 16, 0, 99))
        put(d, AT(8), W(*range(16)))
        add(0x496E91, ",".join("%x" % v for v in (OBJ, message) + tuple(args)), d)

    for in_statement in [0, 1]:
        for statement_line in [0, 3, 70000]:
            for code_bytes in [0, 4]:
                for token in ["def", "de", "defx", "mov", ""]:
                    one("f.vsh", 0x4D7900, token=token, in_statement=in_statement, statement_line=statement_line, code_bytes=code_bytes)
    for use in [0, 1, 5]:
        for line in [0, 1, 12, 0x80000000]:
            for error_line in [0, 4]:
                one("a", "syntax errors", use_error_line=use, line=line, error_line=error_line)
                one("a", "syntax erro", use_error_line=use, line=line, error_line=error_line, statement_line=0)
    for file in files:
        for fm, args in formats:
            one(file, fm, args, in_statement=R.randrange(2), statement_line=R.choice([0, 3]), code_bytes=R.choice([0, 4]))
        one(file, 0x4D7900, in_statement=1, statement_line=0)
        one(file, 0x4D7900, in_statement=1, statement_line=8, code_bytes=0)
        one(file, 0x4D7900, in_statement=1, statement_line=8)
    for n in [230, 250, 254, 255, 256, 257, 400]:
        one("f", "%s", [SPARE], arg="m" * n)
        one("f", "a%sb%s", [SPARE, SPARE], arg="m" * (n // 2))
    for fail, ever in [(1, 0), (1, 1), (2, 0)]:
        one("f", 0x4D7900, fail=fail, ever=ever)
        one("f", 0x4D7BC4, fail=fail, ever=ever)

    # the list as one text
    texts = [b"one", b"", b"two\n", b"a longer line than the others, with more than one dword to copy", b"x"]

    def buffer(items, characters=None, count=None, **e):
        d = env(**e)
        at, pointers = NAMES, []
        for t in items:
            if t is None:
                pointers.append(0)
                continue
            put(d, at, cstr(t))
            pointers.append(at)
            at += len(cstr(t))
        characters = sum(len(t) for t in items if t) if characters is None else characters
        put(d, OBJ, W(AT(0), len(items) if count is None else count, 32, 0, characters))
        put(d, AT(0), W(*pointers))
        d[SPARE] = "55555555"
        add(0x4A5302, "@%x,%x" % (OBJ, SPARE), d)

    for k in range(60):
        items = [R.choice(texts + [None]) for q in range(R.randrange(0, 6))]
        buffer(items)
    buffer([], characters=0)
    buffer([b"abc"], characters=0)
    buffer([], characters=5)
    buffer([None, None], characters=5)
    buffer([b"abc", b"de"], characters=9)
    for fail, ever in [(1, 0), (1, 1), (2, 0), (2, 1), (3, 0)]:
        buffer([b"abc", None, b"de"], fail=fail, ever=ever)

    # `def`
    def define(constant, pixel, values=None, room=None, **e):
        d = env(**e)
        d.update(jump(0x496E91, sym["c_error"]))
        field(d, PS, pixel)
        field(d, CBYTES, R.randrange(8) * 4)
        field(d, FAILED, 0)
        field(d, LINE, 5)
        n = 0 if room == 0 else R.choice([0, 3, 12, 15, 16])          # no array: nothing in it
        stack(d, CONSTANTS, [R.getrandbits(32) for q in range(n)], room if room is not None else R.choice([n, max(n, 16), n + 2]))
        put(d, SPARE, W(*(values or [R.getrandbits(32) for q in range(4)])))
        add(0x497BC9, "@%x,%x,%x" % (OBJ, constant, SPARE), d)

    for kind in [0, 0x10000000, 0x20000000, 0x30000000, 0x40000000, 0x60000000, 0x70000000]:
        for more in [0, 0x2000, 5, 0x1fff, 0x80000000, 0x00e40000, 0x000f0000, 0x1000, 0x4000]:
            define(kind | more, R.randrange(2))
    for k in range(60):
        define(0x20000000 | R.getrandbits(32) & ~0x70002000, R.choice([0, 1, 1, 2]))
    for pixel in [0, 1]:
        for fail, ever in [(1, 0), (1, 1), (2, 0)]:
            define(0xA00F0003, pixel, fail=fail, ever=ever, room=0)

    # constructor and destructor
    for k in range(6):
        d = env()
        put(d, OBJ, bytes(R.randrange(256) for q in range(0xb0)))
        d[0x9E9FE38] = i(R.getrandbits(32))
        add(0x496D59, "@%x" % OBJ, d)
    for k in range(24):
        d = env()
        for s in range(9):
            if s in (NAMES_, ERRORS):
                items = [R.choice([0, SPARE, SPARE + 4]) for q in range(R.randrange(4))]
                put(d, OBJ + STACK[s], W(R.choice([AT(s), AT(s), 0]) if s == ERRORS else (AT(s) if k % 3 else 0), len(items), 16, 0, 9))
                put(d, AT(s), W(*(items + [SPARE + 8])))
            else:
                put(d, OBJ + STACK[s], W(R.choice([AT(s), AT(s), 0]), R.randrange(3), 16, 0))
        add(0x496E02, "@%x" % OBJ, d)


# ---- the driver ----
IMPORTS_ = dict(reg_open=0x4D1000, reg_query=0x4D1004, reg_close=0x4D1008, module=0x4D117C, load=0x4D1178, proc=0x4D1174, heap=0x4D1160, heap_free=0x4D118C)


def world(sym, R, **over):
    """the made-up system's answers"""
    v = dict(parse=0, pixel=0, version=VS11, n=0, locale="C", no_copy=0, reg_open=1, reg_query=0, type=4, size=4, value=0, modules=0xF, no_proc=0, hr=0, said=None)
    v.update(over)
    name, said = TEXT + 0x600, TEXT + 0x640
    d = mem((name, cstr(v["locale"] or "")), (said, cstr(v["said"] or "")))
    words = [v["parse"], v["pixel"], v["version"], v["n"], name if v["locale"] is not None else 0, v["no_copy"], v["reg_open"], v["reg_query"], v["type"],
             v["size"], v["value"], v["modules"], v["no_proc"], v["hr"], said if v["said"] is not None else 0]
    put(d, FDATA, W(*words))
    return d


def system_pokes(system):
    sym = system.sym
    d = {**system.pokes}
    d.update(system.imports(**IMPORTS_))
    for va, n in [(0x4C2132, "c_new"), (0x4C20EC, "c_delete"), (0x4C39A5, "c_setlocale"), (0x4C397A, "c_strdup"), (0x4C2140, "c_free")]:
        d.update(jump(va, sym[n]))
    return d


def driver(P, add, system, R):
    sym = system.sym
    base = {**system_pokes(system), **jump(0x498D0E, sym["c_parse"]), **jump(0x497C72, sym["c_debug"])}

    def one(flags=0, constants=True, code=True, errors=True, pixel=0, constant_items=None, code_items=None, constant_bytes=None, code_bytes=None,
            failed=0, texts=(), file=None, line=0, source=None, length=None, fail=0, ever=0, nerr=None, junk=False, **w):
        d = {**base, H: SEED, FS: i(BIG), FS + 4: "0", FS + 8: i(fail), FS + 12: i(ever), FS + 16: "0", FS + 20: "0"}
        constant_items = [R.getrandbits(32) for q in range(R.choice([0, 5, 6, 12]))] if constant_items is None else constant_items
        code_items = [R.getrandbits(32) for q in range(R.choice([1, 2, 5, 9]))] if code_items is None else code_items
        d.update(world(sym, R, pixel=pixel, version=w.pop("version", PS11 if pixel else VS11), **w))
        for o in range(FAILED, ERRLINE + 4, 4):
            if o not in (0x84,):
                d[OBJ + o] = "a5a5a5a5"
        d[0x9E9FE38] = i(OBJ)
        stack(d, CONSTANTS, constant_items)
        stack(d, CODE, code_items)
        field(d, FAILED, failed)
        field(d, CBYTES, 4 * len(constant_items) if constant_bytes is None else constant_bytes)
        field(d, BYTES, 4 * len(code_items) if code_bytes is None else code_bytes)
        field(d, NERR, len(texts) if nerr is None else nerr)
        if junk:                                           # what the buffers hold before they are written
            put(d, BIG, b"\xcc" * 0x180)
        at, pointers = NAMES, []
        for t in texts:
            put(d, at, cstr(t))
            pointers.append(at)
            at += len(cstr(t))
        put(d, OBJ + 0x84, W(AT(8), len(texts), 16, 0, sum(len(t) for t in texts)))
        put(d, AT(8), W(*pointers, *[0] * (4 - len(pointers) % 4)))
        put(d, SRC, b"vs.1.1\nnop\0\0\0\0\0\0")
        if file is not None:
            put(d, TEXT + 0x200, cstr(file))
        outs = [S5, S5 + 4, S5 + 8]
        for o in outs:
            d[o] = "99999999"
        # without a code buffer retail reads the checker's input through the file name: a crash, so not asked then
        if not code and not (flags & 2 or (code_bytes == 0 or (code_bytes is None and not code_items)) or w.get("no_proc") or not w.get("modules", 0xF) & 0xC):
            flags |= 2
        args = [OBJ, SRC if source is None else source, 11 if length is None else length, 0 if file is None else TEXT + 0x200, line, flags,
                outs[0] if constants else 0, outs[1] if code else 0, outs[2] if errors else 0]
        add(0x4991C7, "@" + ",".join("%x" % v for v in args), d)

    for pixel in [0, 1]:
        for constants in [True, False]:
            for code in [True, False]:
                for errors in [True, False]:
                    for flags in [0, 2, 3]:
                        one(flags=flags, constants=constants, code=code, errors=errors, pixel=pixel, said=R.choice([None, "bad shader"]), hr=R.choice([0, 0x80004005]))
    for source, length in [(0, 5), (SRC, 0), (0, 0)]:
        for k in range(3):
            one(source=source, length=length, constants=k & 1 == 0, code=k & 2 == 0, errors=k != 1)
    for locale in ["C", "c", "", "German_Germany.1252", "Cx", None]:
        for no_copy in [0, 1]:
            one(flags=2, locale=locale, no_copy=no_copy)
            one(flags=0, locale=locale, no_copy=no_copy, constants=False, code=False, code_items=[1], no_proc=1)
    for line in [0, 1, 2, 77, 0xFFFFFFFF]:
        for flags in [2, 3]:
            one(flags=flags, line=line, file=None)
            one(flags=flags, line=line, file="shader.vsh")
    for file in ["", "a", "abcd", "n" * 100, "n" * 255, "n" * 300]:
        one(flags=2, file=file)
    for parse in [0, 1, 2]:
        for failed in [0, 1]:
            for errors in [True, False]:
                one(parse=parse, failed=failed, errors=errors, texts=["first", "second"], flags=R.choice([0, 2]))
                one(parse=parse, failed=failed, errors=errors, texts=[], flags=R.choice([0, 2]))
    for n in [0, 1, 7]:
        one(n=n, texts=[], flags=2)
        one(n=n, texts=["x"], flags=2)
        one(n=n, texts=[""], flags=0)
    for version in [0, 0xFFFE0100, 0xFFFF0104]:
        for code_items in [[], [1, 2, 3]]:
            for flags in [0, 2]:
                one(version=version, code_items=code_items, flags=flags, pixel=version >> 16 == 0xFFFF)
                one(version=version, code_items=code_items, flags=flags, errors=False)
    # bytes and items that do not agree: an empty stack pops zeros
    for constant_items, constant_bytes, code_items, code_bytes in [([], 20, [1], 4), ([1, 2], 16, [3], 12), ([1, 2, 3], 4, [4, 5], 4), ([9], 0, [], 8)]:
        for pixel in [0, 1]:
            one(constant_items=constant_items, constant_bytes=constant_bytes, code_items=code_items, code_bytes=code_bytes, pixel=pixel, flags=2)
    for n in range(12):
        items = [R.getrandbits(32) for q in range(n)]
        one(constant_items=items, code_items=items[::-1] + [7], pixel=n & 1, flags=2)
    # the runtime's validator
    for modules in range(16):
        for reg in [dict(reg_open=0, value=0), dict(reg_open=0, value=1)]:
            one(modules=modules, errors=bool(modules & 1), pixel=modules >> 1 & 1, said=R.choice([None, "no"]), hr=R.choice([0, 1, 0x88760b59]), **reg)
    for over in [dict(reg_open=1), dict(reg_open=2), dict(reg_query=1), dict(reg_query=2), dict(type=3), dict(type=1), dict(size=3), dict(size=8),
                 dict(value=0), dict(value=2), dict(value=0x100), dict(value=0x80000000), {}]:
        v = dict(reg_open=0, value=1, modules=0xF)
        v.update(over)
        for pixel in [0, 1]:
            one(pixel=pixel, **v)
    for hr in [0, 1, 2, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0x80004005]:
        for said in [None, "", "x", "Validate: something is wrong with the shader, at length, over many words"]:
            for errors in [True, False]:
                one(hr=hr, said=said, errors=errors, pixel=R.randrange(2), texts=R.choice([[], ["before"]]))
    for pixel in [0, 1]:
        one(flags=1, pixel=pixel)
        one(flags=1, pixel=pixel, hr=0x80004005, said="no")
        for flags in [2, 0]:
            one(flags=flags, pixel=pixel, junk=True)
            one(flags=flags, pixel=pixel, junk=True, constant_items=[], code_items=[])
        one(flags=2, pixel=pixel, texts=["left over"], nerr=0)
    for pixel in [0, 1]:
        for said in [None, "s"]:
            one(no_proc=1, pixel=pixel, said=said, texts=["t"])
            one(no_proc=1, pixel=pixel, said=said, constants=False)
            one(no_proc=1, pixel=pixel, said=said, code=False)
            one(modules=0, pixel=pixel, said=said, code=False, texts=["t"])
    one(code=False, constants=False, no_proc=1, no_copy=1)
    # each allocation refused
    for n in range(1, 11):
        for ever in [0, 1]:
            for pixel in [0, 1]:
                one(fail=n, ever=ever, pixel=pixel, texts=["a", "b"], said="c", hr=0x80004005)
            one(fail=n, ever=ever, texts=["a"], flags=2, failed=1)
            one(fail=n, ever=ever, flags=2)


# ---- whole shaders ----
def asmout_shaders():
    p = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "d3dx_asmout", "probes.py")
    s = importlib.util.spec_from_file_location("asmout_probes", p)
    m = importlib.util.module_from_spec(s)
    s.loader.exec_module(m)
    return m.shaders()


def own_shaders():
    vs, ps = "vs.1.1\n", "ps.1.4\n"
    out = []
    # every opcode word with its parameters, in its own kind of shader; every modifier
    params = {"nop": 0, "phase": 0, "texkill": 1, "texdepth": 1, "texcoord": 1, "tex": 1, "mad": 4, "lrp": 4, "cnd": 4, "cmp": 4, "add": 3, "sub": 3, "mul": 3,
              "dp3": 3, "dp4": 3, "bem": 3, "min": 3, "max": 3, "slt": 3, "sge": 3, "dst": 3, "m4x4": 3, "m4x3": 3, "m3x4": 3, "m3x3": 3, "m3x2": 3,
              "texm3x3spec": 3}
    line = lambda w, regs: w + " " * bool(params.get(w, 2)) + ", ".join(regs[:params.get(w, 2)]) + "\n"
    for start in range(0, len(WORDS), 6):
        group = WORDS[start:start + 6]
        out.append(vs + "".join(line(w, ["r0", "v0", "c1", "r2"]) for w in group))
        out.append("ps.1.1\n" + "".join(line(w, ["r0", "t0", "c1", "r1"]) for w in group))
        out.append(ps + "".join(line(w, ["r0", "t0", "c1", "r1"]) for w in group))
    out += [ps + "".join("mov%s r0, t0\n" % m for m in MODIFIERS[k:k + 4]) for k in range(0, len(MODIFIERS), 4)]
    for m in MODIFIERS:
        out.append("ps.1.1\nadd%s r0, t0, r1\n" % m)
    for v in ["vs.1.0", "vs.1.1", "ps.1.0", "ps.1.1", "ps.1.2", "ps.1.3", "ps.1.4", "vs.0.0", "vs.1.2", "vs.2.0", "ps.1.5", "ps.2.0", "vs.255.255",
              "vs.256.1", "ps.1.256", "VS.1.1", "Vs.1.1", "PS.1.1", "vs.1", "vs1.1", "vs_1_1", "vs.1.1.1", "vs.+1.1", "vs.-1.1", "vs.1.1f", "vs.1f.1",
              "vs . 1 . 1", "vs/**/./**/1//\n.;\n1"]:
        out.append(v + "\nmov r0, v0\n")
        out.append(v)
    out += [vs + "MOV r0, v0\n", vs + "Mov r0, v0\n", vs + "mov R0, v0\n", vs + "mov r0.X, v0\n", vs + "mov oPOS, v0\n",
            vs + "mov r0, v0", vs + "mov r0, v0 ; no newline", vs + "mov r0, v0 /* open", vs + "mov r0, v0 /", vs + "mov r0, v0 #", vs + "#",
            vs + "mov r0, v0\n\0mov r1, v1\n", vs + "mov r0, v0\0", vs + "mov r0, v0\n\x80garbage", vs + "mov r0, v0\n\xff", vs + "mov r0, \xe9\n",
            vs + "m\xf6v r0, v0\n", vs + "mov r0, v0\n\x1a", vs + "mov r0, v0\n" + "q" * 300, vs + "mov r0, " + "v" * 300 + "\n",
            vs + "mov r0, v" + "0" * 260 + "1\n", vs + "def c0, " + "1" * 300 + ", 2, 3, 4\n", vs + "def c0, 1." + "1" * 300 + ", 2, 3, 4\n",
            vs + "def c0, 1e+5, 1e-5, 2.5f, 3f\n", vs + "def c0, 1, 2, 3, 4\ndef c1, 1, 2, 3, 4\nmov r0, c0\n", ps + "def c7, 1, 0, -1, 0.5\nmov r0, c7\n",
            vs + "def c0, 1, 2, 3, 4\n", ps + "def c0, 1, 2, 3, 4\n", vs + "def r0, 1, 2, 3, 4\nmov r0, v0\n", vs + "def c[0], 1, 2, 3, 4\nmov r0, v0\n",
            vs + "def c[a0.x], 1, 2, 3, 4\nmov r0, v0\n", vs + "def c9000, 1, 2, 3, 4\nmov r0, v0\n", vs + "def c0, 1, 2, 3, 4, 5\n",
            vs + "nop\ndef c0, 1, 2, 3, 4\n", vs + "nop\ndef\n", vs + "nop def c0, 1, 2, 3, 4\n",
            vs + "mov r0,\n\n\nv0\n", vs + "mov r0,\n\n", vs + "mov r0\n", vs + "\n\nmov\n", "\n\n vs.1.1 mov r0, v0 mov r1, v1", "vs.1.1\nmov r0, v0 v1\n",
            "mov r0, v0\nvs.1.1\n", ";\n", "// only\n", "/* only */", " ", "\n", "\0", "\x80", "def", "vs", "ps.1.1 def c0",
            vs + '#line 10 "a.vsh"\nfoo\n', vs + '#line 0\nmov r0 v0\n', vs + '#line 1\nmov q0, v0\n', vs + '#line 5 "%s"\nfoo\n' % ("n" * 300),
            vs + "#pragma x\nfoo\n#x\nmov r0, v0\n", vs + "mov r0, v0\n# line 3\n",
            vs + "nop\n" * 494, vs + "nop\n" * 495, vs + "nop\n" * 496, vs + "nop\n" * 497, vs + "nop\n" * 498, vs + "nop\n" * 500,
            vs + "mov r0, c[" + "0+" * 250 + "0]\n", vs + "mov r0, c[" + "0+" * 200 + "0]\n", vs + "def c0,1,2,3,4\n" * 200 + "nop\n",
            vs + "mov r0.q, v0\n" * 12, vs + "bogus\n" * 3, vs + "mov q0, q1\nmov q2, q3\n"]
    return out


def whole(P, add, system, R):
    sym = system.sym
    base = {**system_pokes(system)}
    OUT = S5

    def env(fail=0, ever=0, **w):
        d = {**base, H: SEED, FS: i(BIG), FS + 4: "0", FS + 8: i(fail), FS + 12: i(ever), FS + 16: "0", FS + 20: "0"}
        d.update(world(sym, R, parse=0, **w))
        d.update(mem((OUT, W(0x11111111, 0x22222222, 0x33333333))))
        return d

    def assemble(text, flags, at=None, length=None, outs=(OUT, OUT + 4, OUT + 8), **e):
        d = env(**e)
        if at is None:
            at, data = SHADER, text if isinstance(text, bytes) else text.encode("latin1")
            put(d, SHADER, data + b"\0" * (4 - len(data) % 4))
            length = len(data) if length is None else length
        P.through(0x493190, 0x493190, "%x,%x,%x,%x,%x,%x" % ((at, length, flags) + outs), MINE[1:] + ASMOUT, d)

    spare, names = TEXT + 0x300, TEXT + 0x1800 - 0x800

    def drive(text, flags, file=None, line=0, **e):
        d = env(**e)
        data = text.encode("latin1")
        put(d, SHADER, data + b"\0" * (4 - len(data) % 4))
        put(d, OBJ, b"\0" * 0x3e8)
        d[0x9E9FE38] = i(OBJ)
        if e.get("fail"):
            # names already waiting: a name whose copy finds no memory is lost, and with nothing under it retail reads through a null pointer
            put(d, spare, b"r0\0\0")
            put(d, names, W(*[spare] * 120))
            put(d, OBJ, W(names, 120, 128, 0, 240))
        if file is not None:
            put(d, TEXT + 0x200, cstr(file))
        P.through(0x4991C7, 0x4991C7, "@%x,%x,%x,%x,%x,%x,%x,%x,%x" % (OBJ, SHADER, len(data), 0 if file is None else TEXT + 0x200, line, flags, OUT, OUT + 4, OUT + 8),
                  [v for v in MINE if v != 0x4991C7] + ASMOUT, d)

    vs, ps, bad = asmout_shaders()
    mine = own_shaders()
    for t in vs + ps + bad + mine:
        data = t.encode("latin1")
        if len(data) > 3000:
            assemble(t, 2)
            continue
        assemble(t, R.choice([2, 2, 3]))
    for k, t in enumerate(vs[:4] + ps[:3] + bad[:6] + mine[::9]):
        if len(t) > 2000:
            continue
        for flags in [0, 1]:
            assemble(t, flags, said=R.choice([None, "validator's words"]), hr=R.choice([0, 0, 0x80004005]), pixel=0)
        assemble(t, 3, outs=(0, 0, 0))
        assemble(t, 2, outs=(0, OUT + 4, 0))
        assemble(t, 3, outs=(OUT, 0, OUT + 8))
    import checks
    x = checks.Exe()
    for va in GAME:
        n = x.read(va, 4000).index(b"\0")
        for flags in [2, 3, 0, 1]:
            assemble(None, flags, at=va, length=n)
    for length in [0, 1, 3, 7, 10, 14]:
        assemble("vs.1.1\nmov r0, v0\n", 2, length=length)
    for at, length in [(0, 5), (0, 0)]:
        assemble(None, 2, at=at, length=length)
    for t in vs[:2] + ps[:1] + bad[10:14] + mine[-6:-3]:
        if len(t) > 2000:
            continue
        for file, line in [(None, 0), ("caller.vsh", 17), ("", 0)]:
            drive(t, 3, file, line)
    for t, flags in [(vs[7], 3), (vs[12], 3), (bad[13], 0), (ps[0], 2), (ps[-1], 3), (vs[7], 0), (bad[-1], 0)]:
        for n in list(range(1, 24)) + [26, 30, 35, 42, 50]:
            drive(t, flags, "f.vsh" if n % 3 == 0 else None, fail=n, ever=n % 2, said="said")


SHADER = TEXT + 0x800


def make(build):
    P = Probes(1110)
    R, add = P.random, P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build)
    sym = system.sym
    fakes = {**system.pokes}
    classifier(P, add, fakes, R)
    lexer(P, add, {**fakes, **jump(0x496E91, sym["c_error"])}, R)
    parser(P, add, fakes, sym, R)
    errors(P, add, fakes, sym, R)
    driver(P, add, system, R)
    whole(P, add, system, R)
    return P
