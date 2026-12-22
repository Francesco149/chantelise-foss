"""crt_text's probes: locale names, code page conversions, the changed environment, over a made-up system (system.c)."""
import os, struct

from probelib import *

FAIL = Fakes(exit=(0x4C2FBF, noreturn()))
SLOTS = dict(MultiByteToWideChar=0x4d10a4, WideCharToMultiByte=0x4d1180, GetStringTypeW=0x4d1084, GetStringTypeA=0x4d1088, LCMapStringW=0x4d107c, LCMapStringA=0x4d1080,
             CompareStringW=0x4d1060, CompareStringA=0x4d1064, GetCPInfo=0x4d10c8, SetEndOfFile=0x4d106c, GetLastError=0x4d1170, SetEnvironmentVariableA=0x4d105c,
             EnumSystemLocalesA=0x4d1098, GetLocaleInfoA=0x4d109c, IsValidCodePage=0x4d10a0, IsValidLocale=0x4d1148, GetUserDefaultLCID=0x4d1114, GetVersionExA=0x4d1188)
NAMES = 0x5370ac                                           # the categories' names, 12 bytes apart
FULL, ASKED, ID, CP = 0x537024, 0x536fa0, 0x9e9ff24, 0x9e9ff2c
CTYPE, LCP, WIDEST = 0x9ea00b8, 0x9ea00c8, 0x5374ec
LANG, CTRY, FOUND = 0x9ea0104, 0x9ea0108, 0x9ea010c
SP = 0x55555555


def make(build):
    P = Probes(106)
    R, add = P.random, P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build, LOCALES=AR2, NAMED=FDATA)
    OS = system.imports(**SLOTS)
    to = lambda va, name: jump(va, system.sym["c_" + name])
    HEAP = {**to(0x4c22ad, "malloc"), **to(0x4c2140, "free"), **to(0x4c7dcc, "realloc")}
    z = lambda s: s + b"\0"

    def sy(bad=0, **f):
        """the system; bad: which calls fail, by bit; f: fields by number"""
        v = {0: 0, 1: bad, 2: 0, 3: 0x100, 4: 0, 5: 0, 6: 3, 7: 1, 13: 87, 14: 0x411, 15: 2, 16: 0, 17: 40, 18: 100, 19: 0, 20: 0x7fffffff, 21: 0x04070409, 22: 0x4e4, 23: 0x4e4,
             24: S5, 25: 0x61, 26: 0x82, 27: 1, 28: 0, 29: 0, 30: BUF, 31: 0, 32: 0, 33: 0, 34: 0, 35: 0}
        v.update({int(k[1:]): x for k, x in f.items()})
        return {H: SEED, **OS, **{FS + 4 * k: i(x) for k, x in v.items()}}

    # ---- texts ----
    words = [b"", b"a", b"A", b"ab", b"abc", b"abcd", b"abcde", b"abcdefgh", b"abcdefgH", b"ABCDEFGH", b"abd", b"\x80", b"\xff\x01", b"abc\xe9f", b"abcdE", b"zebra", b"Zebra", b"[", b"{", b"@", b"`", b"Z", b"z", b"\x01a", b"\x01b", b"\x01"]
    CASE = {b"\x01a": b"\x01b", b"[": b";", b"`": b"@", b"z": b"Z"}      # .. and the characters 32 below, which are none of their letters
    for x in words:
        for y in R.sample(words, 5) + [x] + [CASE[k] for k in CASE if k == x]:
            o, q = R.choice([(0, 0), (1, 0), (2, 3), (3, 1)])
            t = mem((S1 + o, z(x) + b"\x11"), (S2 + q, z(y) + b"\x22"))
            for va in (0x4cba30, 0x4cbbc0, 0x4cbc40, 0x4cefe0):
                add(va, f"{S1 + o:x},{S2 + q:x}", {**t, CTYPE: "0"})
            for n in (R.choice([0, 1]), R.randrange(2, 9), 0xffffffff):
                add(0x4cbc00, f"{S1 + o:x},{S2 + q:x},{n:x}", t)
                add(0x4cf070, f"{S1 + o:x},{S2 + q:x},{n:x}", {**t, CTYPE: "0"})
            lcid = R.choice(["411", "1"])
            up = R.choice([0, 0, 0x100, 0x8200])           # what tolower leaves above the low byte
            add(0x4cefe0, f"{S1 + o:x},{S2 + q:x}", {**t, CTYPE: lcid, **sy(F28=up), **to(0x4cc98c, "tolower")})
            for n in (R.choice([0, 1]), R.choice([2, 3, 5]), 9):
                add(0x4cf070, f"{S1 + o:x},{S2 + q:x},{n:x}", {**t, CTYPE: lcid, **sy(F28=up), **to(0x4cc98c, "tolower")})
        for y in R.sample(words, 4):
            add(0x4cad50, f"{S1 + R.randrange(4):x},{S2 + R.randrange(4):x}", mem((S1, b"QQQ" + z(x) + b"\x33" * 24), (S2, b"QQQ" + z(y) + b"\x44" * 6)))
        for c in (0, 0x61, 0x62, 0x64, 0x68, 0xff, 0x161, 0x80, 0xe9):
            add(0x4d0420, f"{S1 + R.randrange(4):x},{c:x}", mem((S1, b"QQQ" + z(x) + b"abdh\xff\0")))
            add(0x4d0391, f"{S1:x},{c:x}", {**mem((S1, z(x) + b"abdh\xff\0")), 0x9ea12bc: "0"})
    KIND = lambda b: put({}, 0x9ea13c0, b)
    lead = bytes([0] + [4 if 0x81 <= c <= 0x9f else 8 if c == 0x62 else 0 for c in range(255)])
    for s in (b"a\x81bc", b"\x81", b"", b"\x9fb\x81a", b"x\x81", b"ab", b"\x81b"):
        for c in (0, 0x61, 0x62, 0x81, 0x8162, 0x9f62, 0x8161, 0x8100, 0x10062, 0x63):
            add(0x4d0391, f"{S1:x},{c:x}", {**mem((S1, z(s) + b"bc\0")), **KIND(lead), 0x9ea12bc: "1"})
    for v, r in ((0, 10), (7, 10), (0xffffffff, 10), (0x80000000, 10), (-123, 10), (1234567, 10), (0xdeadbeef, 16), (-5, 16), (255, 2), (35, 36), (10, 11), (9, 10), (99, 10), (100, 10), (0xa0, 16)):
        add(0x4cef57, f"{i(v)},{S1:x},{r:x}", mem((S1, b"\x55" * 40)))
        for m in (0, 1, 2):
            add(0x4cef84, f"{i(v)},{S1:x},{r:x},{m:x}", mem((S1, b"\x55" * 40)))
    for s in (b"", b"0409", b"00000409", b"0000abcf", b"ABCF", b"g", b"G", b"@`", b"09af", b"\x80f", b"fffffffff"):
        add(0x4cc4c7, i(S1), mem((S1, z(s))))
    for s in (b"", b"abc", b"English_US", b"AZaz@", b"a[", b"a`", b"a{", b"1", b"\xe9a", b"[a", b"zZ1"):
        add(0x4cc500, i(S1), mem((S1, z(s) + b"q")))
    for n in (0, 1, 2, 3, 0xffffffff):
        add(0x4c3e9a, f"{S1:x},{n:x},{S2:x},{S3:x},{S4:x}", mem((S1, z(b"to:") + b"\x66" * 30), (S2, b"one\0"), (S3, b"\0"), (S4, b"three\0")))

    # ---- locale names ----
    forms = [b"", b".", b".1252", b"English", b"English_United States", b"English_United States.1252", b"English_United States.1252,x", b"_x", b"a.b", b"a_b_c", b"a_b.", b"a_b.c.d", b"a_b.c_d",
             b"a,b_c", b"a_b,c", b"a_.c", b"A" * 63, b"A" * 64, b"A" * 65 + b"_b", b"a_" + b"B" * 63, b"a_" + b"B" * 64, b"a_" + b"B" * 63 + b".9", b"C", b"CC", b"a_b.c,", b",", b"a_b.12,3"]
    parts = lambda l, c, n: z(l).ljust(0x40, b"\0") + z(c).ljust(0x40, b"\0") + z(n).ljust(8, b"\0")
    for f in forms:
        add(0x4c3ebf, f"{AR:x},{S1:x}", mem((AR, b"\x55" * 0x90), (S1, z(f) + b"zz")))
    for l, c, n in ((b"English", b"", b""), (b"English", b"United States", b"1252"), (b"", b"x", b""), (b"", b"", b"9"), (b"", b"", b"")):
        add(0x4c3f8b, f"{S1:x},{AR:x}", mem((S1, b"\x55" * 60), (AR, parts(l, c, n))))
    for f in forms + [b"kept", b"asked"]:
        for bad, q in ((0, 0), (1, 0), (0, 1)):
            for want in (0, 1, 2, 3):
                if want != 3 and R.random() < .6:
                    continue
                w = {**mem((S1, z(f)), (S2, b"\x55" * 0x90), (S3, W(SP, SP, SP)), (S4, W(SP)), (FULL, b"kept\0" + b"\x77" * 7), (ASKED, b"asked\0" + b"\x77" * 6), (ID, W(0x10002, 3, 4, 5))), **sy(bad, F23=q), **to(0x4cbc7a, "qualified")}
                add(0x4c3d7f, f"{S1:x},{S2:x},{S3 if want & 1 else 0:x},{S4 if want & 2 else 0:x},1", w)
    add(0x4c3d7f, f"0,{S2:x},{S3:x},{S4:x},1", mem((S2, W(SP)), (S3, W(SP)), (S4, W(SP))))

    def names(*n):
        """the names of LC_ALL .. LC_TIME (None: the library's "C")"""
        d = {NAMES: "0"}
        for k, x in enumerate(n):
            put(d, AR + 0x80 * k, z(x or b""))
            d[NAMES + 12 * (k + 1)] = i(AR + 0x80 * k if x is not None else 0x536f9c)
        return d
    SETS = [(None,) * 5, (b"x",) * 5, (b"x", b"x", b"y", b"x", b"x"), (b"x", b"y", b"x", b"y", b"x"), (b"a", b"x", b"x", b"x", b"x"), (b"x", b"x", b"x", b"x", b"b"), (None, b"C", None, None, None)]
    for s in SETS:
        add(0x4c3cc6, "-", {**names(*s), **sy(), **HEAP, **mem((BUF, b"\x55" * 0x40))})
        add(0x4c3cc6, "-", {**names(*s), **sy(), **HEAP, NAMES: i(S1), **mem((S1, b"old one\0" + b"\x55" * 0x40))})
    CATS = Fakes(setup=(None, 0), all=(0x4C3CC6, 0), free=(0x4C2140, 1))
    for k in range(1, 6):
        for bad in (0, 1, 2, 4):
            for r in (0, 1):
                for s in (SETS[0], SETS[1]):
                    add(0x4c3bab, f"{k:x},{S1:x}", {**names(*s), **sy(bad), **HEAP, **to(0x4c3d7f, "expand"), **CATS(setup=r), **mem((S1, b"asked\0"), (FDATA, b"Full_Name.1\0"), (BUF, b"\x55" * 32)),
                        **{0x9ea00b0 + 4 * q: i(0x1000 + q) for q in range(6)}, **{0x9ea00d0 + 4 * q: i(0x20002 * q + 7) for q in range(9)}, LCP: "aa", 0x9ea00cc: "bb", 0x5370b0 + 12 * k: i(CATS.at("setup"))})
    LISTS = [b"LC_COLLATE=x;LC_CTYPE=y;LC_MONETARY=z;LC_NUMERIC=q;LC_TIME=r", b"LC_CTYPE=y", b"LC_", b"LC_X", b"LC_=x", b"LC_CTYPE;x", b"LC_CTYPE=", b"LC_CTYPE=;", b"LC_CTYPE=;LC_TIME=x", b"LC_ALL=x", b"LC_NONE=x;LC_TIME=t",
             b"LC_TIME=t;", b"LC_TIME=t;x", b"LC_TIME=t;=x", b"LC_TIME=t;;", b"LC_TIME=t;LC_CTYPE=u;", b"LC_CTYP=x", b"LC_CTYPES=x", b"LC_COLLATE=x", b"LC_TIME=" + b"w" * 131, b"LC_TIME=t;LC_CTYPE=y", b"LC_TIME=t;LC_NONE"]
    ALL = {**to(0x4c3bab, "set_cat"), **to(0x4c3d7f, "expand")}
    for c in (-1, 6, 0x7fffffff, 0, 1, 2, 5):
        for n in (0, S1):
            add(0x4c39a5, f"{i(c)},{n:x}", {**names(*SETS[2]), **sy(), **ALL, **CATS(all=S4, free=0), NAMES: i(S3), **mem((S1, b"asked\0"), (FDATA, b"x\0"))})
    for t in LISTS + [b"L", b"LC", b"C", b"lC_X=x", b"Lx_TIME=t", b"LC-CTYPE=x", b"LC_X;Y=x;LC_TIME=t", b"LC_TIME=t;LC_X;Y=x;LC_CTYPE=u", b"LC_TIME=a=b"]:
        for bad in (0, 1, 2, 0xff):
            add(0x4c39a5, f"0,{S1:x}", {**names(*SETS[2]), **sy(bad), **ALL, **CATS(all=S4, free=0), NAMES: i(S3), **mem((S1, z(t)), (FDATA, b"new\0"))})
    for s in SETS:
        for bad in (0, 1, 2, 4, 8, 0x10, 0x20, 0x3e, 0x3c, 0x36):
            add(0x4c39a5, f"0,{S1:x}", {**names(*s), **sy(bad), **ALL, **CATS(all=S4, free=0), NAMES: i(S3), **mem((S1, b"asked\0"), (FDATA, b"x\0"))})

    def loc(lcid, lang, ctry, l3, c3, oem=b"437", ansi=b"1252"):
        return struct.pack("<I4s8s24s24s4s4s", lcid, oem, ansi, lang, ctry, l3, c3)
    LOC = [loc(0x409, b"English", b"United States", b"ENU", b"USA"), loc(0x809, b"English", b"United Kingdom", b"ENG", b"GBR", b"850"), loc(0xc0c, b"French (Canadian)", b"Canada", b"FRC", b"CAN", b"863"),
           loc(0x1009, b"English", b"Canada", b"ENC", b"CAN"), loc(0x40c, b"French", b"France", b"FRA", b"FRA"), loc(0x100c, b"French", b"Switzerland", b"FRS", b"CHE"),
           loc(0x411, b"Japanese", b"Japan", b"JPN", b"JPN", b"932", b"932"), loc(0x1c0a, b"", b"Nowhere", b"", b"NOW"), loc(0x1c0b, b"Q", b"Nowhere", b"Q", b"NOW")]
    where = lambda order: {**put({}, AR2, b"".join(LOC[k] for k in order))}
    INFO = {0x9ea0114: i(system.sym["f_GetLocaleInfoA"])}
    ORDERS = [tuple(range(9)), (6, 5, 4, 3, 2, 1, 0), (3, 0), (5, 2, 4), (1,)]
    ASK = [(b"English", b"United States"), (b"ENU", b"USA"), (b"ENG", b"GBR"), (b"English", b"USA"), (b"ENC", b"Canada"), (b"French", b"Canada"), (b"French (Canadian)", b"CAN"), (b"FRS", b"CHE"), (b"fr", b"CAN"),
           (b"Engl", b"Canada"), (b"English-x", b"Canada"), (b"ENU", b"CAN"), (b"Klingon", b"Canada"), (b"Klingon", b"Mars"), (b"French", b"Switzerland"), (b"English", b"Mars"), (b"FRC", b"FRA"), (b"1x", b"USA"),
           (b"Japanese", b"Japan"), (b"French (Swiss)", b"Switzerland"), (b"French", b"FRA"), (b"English", b"Japan"), (b"", b"Nowhere"), (b"Q", b"Nowhere"), (b"q", b"NOW"), (b"", b"Mars"), (b"Q", b"Mars")]
    TAKE = {0x9ea00f4: "77", 0x9ea00f8: "77", 0x9ea00fc: "77", 0x9ea0100: "77", 0x9ea0110: "77"}
    for l, c in ASK:
        t = {**mem((S1, z(l)), (S2, z(c))), LANG: i(S1), CTRY: i(S2), **INFO, **TAKE}
        for o in ORDERS:
            for bad in (0, 1 << R.randrange(6)):
                q = {**t, **sy(bad, F16=len(o)), **where(o)}
                add(0x4cbe4f, "-", {**q, FOUND: "0"})
                add(0x4cc0da, "-", {**q, FOUND: "0"}); add(0x4cc1ed, "-", {**q, FOUND: "0"})
        for f in (0x100, 0x200, 0x300, 0x301, 0x201, 0x101, 0x302, 0x304, 0x307, 4, 3, 7, 0xff, 0x2ff, 0):
            for va in (0x4cbe4f, 0x4cc0da, 0x4cc1ed):
                if R.random() < .3:
                    add(va, "-", {**t, **sy(F34=f + 1), FOUND: "0"})
        for k in range(9):                                 # the callbacks alone
            for found in (0, R.choice([1, 2, 3, 4, 0x100, 0x200, 0x300, 0x304, 0x201])):
                bad = R.choice([0, 0, 1, 2, 4, 4]) if l not in (b"", b"Q") else 0
                for sl, sc, n in ((len(l) == 3, len(c) == 3, 2 if len(l) == 3 else R.choice([len(l), 0, 3])), (0, 0, len(l)), (1, 0, len(l))):
                    q = {**t, **sy(bad, F16=9), **where(ORDERS[0]), 0x9ea00f8: i(sc), 0x9ea00fc: i(n), 0x9ea0100: i(sl), 0x9ea00f4: R.choice(["0", "123"]), FOUND: i(found),
                         **put({}, S3, b"0000%04x\0" % struct.unpack("<I", LOC[k][:4])[0])}
                    if (sl or l not in (b"", b"Q")) and R.random() < .5 and not (bad and found == 0):
                        continue
                    for va in (0x4cbed6, 0x4cc130, 0x4cc224):
                        add(va, i(S3), q)
    for k in range(-1, 11):
        for hi in (0, 0x50000):
            for odd in (0, 1):
                add(0x4cc32a, i(struct.unpack("<H", Exe16(0x537ce4 + 2 * k + odd))[0] + hi))
    for l in (0x409, 0x809, 0x1009, 0xc0c, 0x40c, 0x411, 0x7f):
        for whole in (0, 1):
            for n in (b"English", b"French (Canadian)", b"x1", b"1"):
                for bad, off in ((0, 0), (1, 0), (0, 1)):
                    add(0x4cc349, f"{l:x},{whole:x}", {**sy(bad, F16=9, F29=off), **where(ORDERS[0]), **INFO, **mem((S1, z(n))), LANG: i(S1)})
    for found in (0, 3, 0x200):
        add(0x4cc2aa, "-", {**sy(F14=0x809), FOUND: i(found), **TAKE})
    for s in (None, b"", b"ACP", b"OCP", b"1252", b"acp", b"ACPx", b"65001", b"x"):
        for bad in (0, 1):
            for l in (0x409, 0x809):
                add(0x4cc2c4, "0" if s is None else i(S1), {**sy(bad, F16=9), **where(ORDERS[0]), **INFO, 0x9ea0110: i(l), **mem((S1, z(s or b"")))})
    for bad in (0, 1):
        for v in (0, 1, 2, 3):
            add(0x4cc3ab, "-", sy(bad, F15=v))
    for row in range(-1, 29):                              # 27 rows; what lies behind them is not one
        l = struct.unpack("<I", Exe16(0x537840 + 0x2c * row, 4))[0] if 0 <= row < 28 else (0x409, 0xffffffff)[row > 0]
        for what in (1, 3, 7, 0xb, 0x1001, 0x1002, 0x1004, R.choice([0, 2, 4, 8, 0x1003, 0x1005, 0xc, 0x1000])):
            if 0 < row < 24 and R.random() < .6:
                continue
            for room in (R.choice([40, 0x78]), R.choice([0, 1, 2, 5, 0x80000000])):
                add(0x4cc3e1, f"{l:x},{what:x},{S1:x},{room:x}", {**sy(F16=1), **where((0,)), **mem((S1, b"\x55" * 0x7c))})
        add(0x4cc3e1, f"{l + 1 & 0xffffffff:x},1001,{S1:x},10", {**sy(F16=1), **where((0,))})
    TABLES = ((0x537db0, 0x40), (0x537cf8, 0x16))
    for t, n in TABLES:
        for k in [0, 1, n // 2, n - 1, n] + R.sample(range(n), 6):
            s = Text(struct.unpack("<I", Exe16(t + 8 * k, 4))[0])
            for s2 in (s, s.upper(), s + b"x", s[:-1]):
                add(0x4cbdf7, f"{t:x},{n:x},{S2:x}", mem((S1, z(s2)), (S2, W(S1, SP))))
        for hi in (-1, 0, 1, 2):
            add(0x4cbdf7, f"{t:x},{i(hi)},{S2:x}", mem((S1, z(Text(struct.unpack("<I", Exe16(t + 8, 4))[0]))), (S2, W(S1, SP))))
    for l, c, n in ((b"English", b"United States", b"1252"), (b"english", b"", b""), (b"american", b"", b"ACP"), (b"american", b"us", b"OCP"), (b"", b"england", b""), (b"", b"Canada", b"OCP"), (b"", b"", b""), (b"", b"", b"850"),
                    (b"Klingon", b"", b""), (b"", b"Mars", b""), (b"French", b"Canada", b"1252"), (b"japanese", b"", b"x"), (b"FRC", b"CAN", b"70000"), (b"English", b"United States", b"65536")):
        for bad in (0, *(1 << k for k in R.sample(range(24), 5))):
            for a, b in ((S3, S1), (0, S1), (S3, 0)):
                if (a, b) != (S3, S1) and bad:
                    continue
                add(0x4cbc7a, f"{AR:x},{a:x},{b if b else 0:x}", {**sy(bad, F16=9, F14=0x809), **where(ORDERS[0]), 0x9ea0114: R.choice(["0", INFO[0x9ea0114]]), **TAKE, FOUND: "3",
                    **mem((AR, parts(l, c, n)), (S1, b"\x55" * 0x90), (S3, W(SP, SP)))})
        for k in range(24):                                # each call that can fail
            if (l, n) in ((b"English", b"1252"), (b"", b"")) or R.random() < .1:
                add(0x4cbc7a, f"{AR:x},{S3:x},{S1:x}", {**sy(1 << k, F16=2), **where((0, 3)), **INFO, **TAKE, FOUND: "0", **mem((AR, parts(l, c, n)), (S1, b"\x55" * 0x90), (S3, W(SP, SP)))})
    for c, l in ((0x409, 0x809), (0x40c, 0xc0c), (0x411, 0x409)):      # language and country of different locales
        d = Fakes(default=(0x4CC2AA, 0))
        add(0x4cbc7a, f"{AR:x},{S3:x},{S1:x}", {**sy(F16=9), **where(ORDERS[0]), **INFO, **d(default=0), **mem((AR, parts(b"", b"", b"1252")), (S1, b"\x55" * 0x90), (S3, W(SP, SP))), 0x9ea00f4: i(l), 0x9ea0110: i(c)})
        k = put({}, 0x4cc2aa, b"\xc7\x05" + A4(FOUND) + A4(4) + b"\xc3")
        add(0x4cbc7a, f"{AR:x},{S3:x},{S1:x}", {**sy(F16=9), **where(ORDERS[0]), **INFO, **k, **mem((AR, parts(b"", b"", b"1252")), (S1, b"\x55" * 0x90), (S3, W(SP, SP))), 0x9ea00f4: i(l), 0x9ea0110: i(c)})
    TR = to(0x4cbdf7, "translate")
    PG = Fakes(page=(0x4CC2C4, 1))
    for l, c in ((b"", b""), (b"x", b""), (b"", b"x"), (b"English", b"Canada"), (b"\x01", b""), (b"", b"\x01"), (b"\x01", b"\x01")):
        for gone in (0, LANG, CTRY):
            add(0x4cbc7a, f"{AR:x},{S3:x},{S1:x}", {**sy(F16=9, F35=gone), **where(ORDERS[0]), **INFO, **TAKE, **TR, **mem((AR, parts(l, c, b"1252")), (S1, b"\x55" * 0x90), (S3, W(SP, SP)))})
    add(0x4cbc7a, f"0,{S3:x},{S1:x}", {**sy(F16=9, F14=0x809), **where(ORDERS[0]), **INFO, **TAKE, **PG(page=1252), **mem((S1, b"\x55" * 0x90), (S3, W(SP, SP)))})
    for nt, r in ((0, 1), (1, 1), (0, 0)):
        add(0x4cbc7a, f"{AR:x},{S3:x},{S1:x}", {**sy(0 if r else 1, F16=9, F15=1 + nt), **where(ORDERS[0]), 0x9ea0114: "0", **mem((AR, parts(b"english", b"us", b"")), (S1, b"\x55" * 0x90))})
    for f in (b"", b"english", b"English_USA.1252", b"french_canada", b"Klingon"):      # the whole chain
        for k in (0, 2, 5):
            add(0x4c39a5, f"{k:x},{S1:x}", {**sy(F16=9), **where(ORDERS[0]), 0x9ea0114: "0", **HEAP, **mem((S1, z(f))), 0x5370b0 + 24: "4c3e97", 0x5370b0 + 36: "4c3e97", 0x5370b0 + 48: "4c3e97", 0x5370b0 + 60: "4c3e97"})

    # ---- through Unicode ----
    kinds = (0, 1, 2, 3)
    for kind in kinds:
        for bad in (0, 1, 2, 3, 4, 8, 6):
            for cp in (0, 0x3a4):
                s, n = R.choice([(b"abc\0", 3), (b"abc\0", 0xffffffff), (b"x\0yz", 4), (b"q\0", 1)])
                m = {**mem((S1, s), (S2, b"\x55" * 32)), LCP: "4e4", CTYPE: "411"}
                for strict in (0, 1):
                    add(0x4ce08d, f"{R.choice([1, 2, 4]):x},{S1:x},{n:x},{S2:x},{cp:x},{R.choice([0, 0x409]):x},{strict:x}", {**m, **sy(bad, F2=R.choice([0, 0, 2]), F4=R.choice([0, 0, 1]), F33=R.choice([0, 1, 2])), 0x9ea0150: i(kind)})
                    for fl, room in ((0x100, 8), (0x100, 0), (0x400, 8), (0x400, 0), (0x400, 3), (0x400, 2), (0x500, 9)):
                        if kind != 1 and R.random() < .6:
                            continue
                        add(0x4ce32d, f"409,{fl:x},{S1:x},{n:x},{S2:x},{room:x},{cp:x},{strict:x}", {**m, **sy(bad, F6=R.choice([3, 3, 5])), 0x9ea0154: i(kind)})
    for n in (0, 1, 2):                                    # an empty text with a length
        for kind in (1, 2):
            add(0x4ce32d, f"409,100,{S1:x},{n:x},{S2:x},8,0,1", {**mem((S1, b"\0abc"), (S2, b"\x55" * 32)), **sy(), 0x9ea0154: i(kind), LCP: "4e4"})
            for m in (0, 1, 2):
                add(0x4cfece, f"411,1,{S1:x},{n:x},{S2:x},{m:x},0", {**mem((S1, b"\0abc"), (S2, b"\0xyz")), **sy(F8=2), 0x9ea0254: i(kind), LCP: "4e4"})
    LONG = {**mem((S1, z(b"long text " * 9)), (S2, z(b"other text" * 9)), (S3, b"\x55" * 0x180)), LCP: "4e4"}
    for n in (60, 90):                                     # room for all of it, zeros where nothing was written
        add(0x4ce08d, f"1,{S1:x},{n:x},{S3:x},0,0,0", {**LONG, **sy(F33=n - 5), 0x9ea0150: "1"})
        add(0x4ce32d, f"409,100,{S1:x},{n:x},{S3:x},80,0,0", {**LONG, **sy(F6=n), 0x9ea0154: "1"})
        add(0x4cfece, f"411,1,{S1:x},{n:x},{S2:x},{n:x},0", {**LONG, **sy(), 0x9ea0254: "1"})
    for bad in range(16):                                  # every call of the long way once
        for fl in (0x100, 0x400):
            add(0x4ce32d, f"409,{fl:x},{S1:x},3,{S2:x},8,0,1", {**mem((S1, b"abc\0"), (S2, b"\x55" * 32)), **sy(bad, F4=1), 0x9ea0154: "1", LCP: "4e4"})
            add(0x4ce32d, f"409,{fl:x},{S1:x},{R.choice([0, 0x80000000]):x},{S2:x},8,0,1", {**mem((S1, b"abc\0"), (S2, b"\x55" * 32)), **sy(bad), 0x9ea0154: i(R.choice([1, 2])), LCP: "4e4"})
    INFOS = [(1, 0x81, 0x9f), (2, 0x81, 0x9f), (2,), (2, 0x81, 0), (2, 0x81, 0x9f, 0xe0, 0xfc), (3, 0x90, 0x91, 0x61, 0x61), (2, 0x90, 0x91, 0x61, 0), (2, 0x81, 0, 0x90, 0xa0), (2, 0, 0x9f), (2, 1, 0x9f), (2, 1, 1)]
    fields = lambda inf: {f"F{k}": v for k, v in cpinfo(*inf).items()}
    for kind in kinds:
        for bad in (0, 1, 2, 3, 4, 8, 16, 32):
            for na, nb in ((3, 3), (0xffffffff, 0xffffffff), (1, 5), (5, 1)):
                if kind != 1 and R.random() < .5:
                    continue
                add(0x4cfece, f"411,1,{S1:x},{na:x},{S2:x},{nb:x},{R.choice([0, 0x3a4]):x}", {**mem((S1, b"abc\0de"), (S2, b"xy\0\0uv")), **sy(bad, F7=R.choice([1, 2, 3]), F4=R.choice([0, 1])), 0x9ea0254: i(kind), LCP: "4e4"})
    for inf in INFOS:
        for na, nb in ((0, 0), (0, 1), (1, 0), (0, 2), (2, 0), (0xffffffff, 0), (0, 0xffffffff)):
            for c in (0x81, 0x80, 0x9f, 0xa0, 0xe0, 0xfd, 0x61, 1, 0):
                if na + nb == 1 or R.random() < .2:
                    add(0x4cfece, f"411,1,{S1:x},{na:x},{S2:x},{nb:x},{R.choice([0, 0x3a4]):x}", {**mem((S1, bytes([c, 0x41, 0x42, 0])), (S2, bytes([c, 0x43, 0]))), **sy(R.choice([0, 0, 0, 1]), **fields(inf)), 0x9ea0254: "1", LCP: "4e4"})
    CMP = Fakes(compare=(0x4CFECE, 7))
    for n in (0, 1, 5):
        for r in (0, 1, 2, 3):
            add(0x4cfe21, f"{S1:x},{S2:x},{n:x}", {**CMP(compare=r), 0x9ea14c4: "411", 0x9ea12a4: "3a4"})
    KT = lambda *lead: put({}, AR, b"".join(struct.pack("<H", (0x8000 if c in lead else 0) | (1 if 0x41 <= c <= 0x5a or c >= 0xc0 else 0)) for c in range(256)))
    LOWER = {**to(0x4ce32d, "lcmap"), **Fakes(isctype=(0x4C80DB, 2))(isctype=0)}
    for c in (0, 0x40, 0x41, 0x5a, 0x5b, 0x61, 0xc0, 0xff, 0x100, 0x141, 0x8141, 0x9f61, 0x12345, 0xffffffff, 0xffffff41):
        add(0x4cc98c, i(c), {CTYPE: "0"})
        for r in (0, 1, 2, 3):
            for wide, isc in ((1, 0), (2, 0), (2, 1), (0, 0)):
                if c < 0x80000000 or wide == 2:
                    add(0x4cc98c, i(c), {CTYPE: "411", WIDEST: i(wide), **KT(0x81, 0x9f, 0x23), 0x5372e0: i(AR), **sy(F27=r), **LOWER, RET: i(isc)})
    for c in (0, 0x41, 0xff, 0x100, 0x8100, 0x30041, 0xffff):
        for lcid in (0, 0x411):
            for bad, odd in ((0, 0), (1, 0), (0, 1), (0, 2)):
                add(0x4cda4b, f"{S1:x},{c:x}", {**mem((S1, W(SP))), CTYPE: i(lcid), WIDEST: "2", LCP: "3a4", 0x9e9feb0: "77", **sy(bad, F5=odd)})
        add(0x4cda4b, f"0,{c:x}", {0x9e9feb0: "77"})
    for s in (b"\0", b"ab", b"\x81\0", b"\x81b", b"\x9f\x80", b"\xe9"):
        for n in (0, 1, 2, 3, 0x80000001):
            for wide in (1, 2, 3, 0xffffffff):
                for dst in (0, S2):
                    for bad in (0, 1):
                        if wide >= 3 and R.random() < .5:
                            continue
                        add(0x4ce1d6, f"{dst:x},{S1:x},{n:x}", {**mem((S1, s), (S2, W(SP))), CTYPE: "411", WIDEST: i(wide), LCP: "3a4", **KT(0x81, 0x9f), 0x5372e0: i(AR), 0x9e9feb0: "77", **sy(bad)})
        for dst in (0, S2):
            add(0x4ce1d6, f"{dst:x},{S1:x},1", {**mem((S1, s), (S2, W(SP))), CTYPE: "0"})
    add(0x4ce1d6, f"{S2:x},0,1", mem((S2, W(SP))))

    # ---- files ----
    def fds(*flags):
        """handles 32 .. : their flags; 40 handles in all"""
        return {**mem((S1, b"".join(W(0x100 + 4 * k, 0x0a0a0a00 | f) for k, f in enumerate(flags)))), 0x9ea14e4: i(S1), 0x9ea15e0: "28", 0x9e9feb0: "77", 0x9e9feb4: "66"}
    for fd in (32, 33, 34, 35, 39, 40, 41, 0xffffffff):
        for mode in (0x4000, 0x8000, 0, 0xc000):
            add(0x4cfdab, f"{fd:x},{mode:x}", fds(1, 0x81, 0x80, 0, 1, 1, 1, 0xff, 1, 1))
    FILE = {**to(0x4c7c52, "lseek"), **to(0x4c8c01, "write"), **Fakes(mode=(0x4CFDAB, 2), handle=(0x4CD5DB, 1))(mode=0x4000, handle=0x1234)}
    for size in (0, 99, 100, 101, 4195, 4196, 4197, 9000, 0xfffffff0):
        for bad in (0, 1, 2, 4, 8, 16):
            for err, some in ((0, 0x7fffffff), (5, 0x7fffffff), (5, 1000)):
                if (err, some) == (5, 0x7fffffff) or not bad:
                    add(0x4cf5a9, f"21,{size:x}", {**fds(1, 1), **sy(bad, F19=err, F20=some), **FILE})
    for bad in (4, 8):
        add(0x4cf5a9, "21,2000", {**fds(1, 1), **sy(bad, F19=6), **FILE})
    for fd in (34, 40, 0xffffffff):
        add(0x4cf5a9, f"{fd:x},5", {**fds(1, 1, 0), **sy(), **FILE})

    # ---- the environment, changed ----
    ES = [b"Z=", b"A=1", b"AB=2", b"PATHX=3", b"path=4", b"TZ", b"B"]

    def env(es=ES, table=S3, at=AR):
        d = {}
        for k, x in enumerate(es):
            put(d, at + 0x20 * k, z(x))
        return put(d, table, W(*(at + 0x20 * k for k in range(len(es))), 0, SP))
    SAME = Fakes(same=(0x4CFE21, 3))
    coll = put({}, 0x4cfe21, b"\xe9" + A4(0x4cbc00 - 0x4cfe21 - 5))       # as strncmp
    for n in (b"Z", b"A", b"AB", b"PATH", b"PATHX", b"TZ", b"T", b"B", b"C", b""):
        add(0x4d02d2, f"{S1:x},{len(n):x}", {**mem((S1, z(n))), **env(), 0x9e9fed8: i(S3), **coll})
    add(0x4d02d2, f"{S1:x},1", {**mem((S1, b"A\0")), **env([]), 0x9e9fed8: i(S3), **coll})
    add(0x4d02d2, f"{S1:x},1", {**mem((S1, b"A\0")), **env(), 0x9e9fed8: i(S3), **SAME(same=1)})
    DUP = to(0x4c397a, "strdup")
    for es in ([], ES[:1], ES):
        for bad in (0, 1):
            add(0x4d032a, i(S3), {**env(es), **sy(bad), **HEAP, **DUP, **FAIL(exit=0), **mem((BUF, b"\x55" * 48))})
    add(0x4d032a, "0", {})
    CPY = Fakes(copy=(0x4D032A, 1))
    for t in (b"A=9", b"A=", b"NEW=x", b"NEW=", b"=x", b"none", b"AB=", b"AB=7", b"path=", b"Z=1", b"PATHX=", b"TZ=UTC0", b"B=", b""):
        for tell in (0, 1):
            for bad in (0, 1, 2, 4):
                for frees in (0, S2):
                    if frees and bad:
                        continue
                    add(0x4d014b, f"{S1:x},{tell:x}", {**mem((S1, z(t) + b"\x55"), (S2, W(*[SP] * 20)), (BUF, b"\x55" * 32)), **env(), 0x9e9fed8: i(S3), 0x9e9fedc: "0", 0x9ea12bc: "0", **sy(bad, F31=frees), **HEAP, **coll})
            add(0x4d014b, f"{S1:x},{tell:x}", {**mem((S1, z(t))), **env(), 0x9e9fed8: i(S5), 0x9e9fedc: i(S5), 0x9ea12bc: "0", **sy(), **HEAP, **coll, **CPY(copy=S3)})
            for wide in (0, S4):
                for bad in (0, 1, 2, 4, 8):
                    for r in (0, 1):
                        if not (tell and wide) or t in (b"A=9", b"A="):
                            add(0x4d014b, f"{S1:x},{tell:x}", {**mem((S1, z(t)), (BUF, b"\x55" * 32)), 0x9e9fed8: "0", 0x9e9fedc: "1", 0x9e9fee0: i(wide), 0x9ea12bc: "0", **sy(bad), **HEAP, **coll,
                                                               **(wtomb(r, S3) if tell and wide else {}), **env()})
    add(0x4d014b, "0,1", {})
    for t in (b"\x81==x", b"A\x81==y"):                    # '=' as the second half of a character
        add(0x4d014b, f"{S1:x},0", {**mem((S1, z(t))), **env(), 0x9e9fed8: i(S3), 0x9e9fedc: "0", 0x9ea12bc: "1", **KIND(lead), **sy(), **HEAP, **coll})
    ENVS = Fakes(setenv=(0x4D014B, 2))
    for es in ([], [b"A=1"], [b"A=1", b"BB=22", b"=C:=x"]):
        for bad in (0, 1, 2, 4, 8, 16):
            d = {}
            for k, x in enumerate(es):
                put(d, AR + 0x40 * k, z(x).decode().encode("utf-16le"))
            add(0x4cfe60, "-", {**d, **put({}, S3, W(*(AR + 0x40 * k for k in range(len(es))), 0)), 0x9e9fee0: i(S3), **sy(bad), **HEAP, **ENVS(setenv=5), **mem((BUF, b"\x55" * 32))})
    return P


def cpinfo(size, *r):
    """CPINFO as the dwords F(8) .. F(12)"""
    return dict(zip(range(8, 13), struct.unpack("<5I", (struct.pack("<I2s", size, b"?\0") + bytes(r)).ljust(20, b"\0"))))


def wtomb(r, table):
    """___wtomb_environ: makes the narrow table, returns r"""
    return put({}, 0x4cfe60, b"\xc7\x05" + A4(0x9e9fed8) + A4(table) + b"\xb8" + A4(r) + b"\xc3")


_exe = None


def Exe16(va, n=2):
    global _exe
    if _exe is None:
        import checks
        _exe = checks.Exe()
    return _exe.read(va, n)


def Text(va):
    return Exe16(va, 80).split(b"\0")[0]
