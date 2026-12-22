"""d3dx_core's probes: vertex formats and their conversion in bulk, spheres, buffers over stand-ins, the processor and the registry made up (system.c, probelib.cpu),
the math table and the two functions behind it."""
import os, struct

from probelib import *

FAKE = Fakes(new=(0x4C2132, 1), delete=(0x4C20EC, 1), amd=(0x4946F5, 0), sse=(0x49472D, 0), tab_amd=(0x4A4A85, 1), tab_sse2=(0x4A48A0, 1), tab_sse=(0x4A4790, 1))
SLOTS = dict(RegOpenKeyA=0x4D1000, RegQueryValueExA=0x4D1004, RegCloseKey=0x4D1008, GetProcAddress=0x4D1174, LoadLibraryA=0x4D1178, GetModuleHandleA=0x4D117C,
             IsProcessorFeaturePresent=0x4D1184, GetVersionExA=0x4D1188)
UV = (8, 12, 16, 4)
TABLE, STATE, MMX, NORMAL, MATRIX = 0x532658, 0x533518, 0x533514, 0x532670, 0x5326F4
ODD = (0x7F800001, 0xFF812345, 0x7FC00000, 0x7F800000, 0xFF800000, 0x80000000, 1, 0x80012345, 0x7F7FFFFF, 0x00800000)      # NaNs that signal, quiet, infinities, -0, denormals, the largest


def layout(fvf):
    """the FVF layout as the probes hand it to dx_convert: 16 dwords (offsets that are not there: 0x55..)"""
    at, pos, d = 0, fvf & 14, [fvf] + [0] * 6 + [0x55555555] * 7 + [0, 0]
    if pos == 2: at = 12
    elif pos == 4: at = 16
    elif pos >= 6: d[14] = pos // 2 - 2; at = 12 + 4 * d[14]
    for bit, k, n in ((0x10, 2, 12), (0x20, 3, 4), (0x40, 4, 4), (0x80, 5, 4)):
        if fvf & bit: d[k] = at; at += n
    d[15] = min(fvf >> 8 & 15, 8)
    size = [UV[fvf >> (16 + 2 * q) & 3] if q < d[15] else 0 for q in range(8)]
    for q in range(d[15]): d[6 + q] = at; at += size[q]
    d[1] = at
    return d, size


def converter(a, b):
    (f, fs), (t, ts) = layout(a), layout(b)
    ix = lambda d: bool(d[0] & 0x1000 and d[14])
    n = min(f[15], t[15])
    copy = [min(fs[q], ts[q]) if q < n else 0x66666666 for q in range(8)]
    zero = [ts[q] - copy[q] if q < n else 0x66666666 for q in range(8)]
    want, have = t[14] - ix(t), f[14] - ix(f)
    wc = min(want, have); wz = want - wc; last = int(ix(f) and wz > 0)
    both = [int(f[k] > 0 and t[k] > 0) for k in (2, 4, 5, 3)]
    return f + fs + t + ts + [n] + copy + zero + [wc, wz - last] + both + [int(ix(f) and ix(t)), last]


def make(build):
    P = Probes(81)
    R, add = P.random, P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build)
    sym = system.sym
    OS = system.imports(**SLOTS)

    def fs(**f):                                           # F(k)=.. by name
        names = dict(open=0, key=1, query=2, type=3, value=4, first=5, close=6, version=7, major=8, minor=9, build=10, platform=11, feature=12, here=13, here_d=14, dll=15, dll_d=16,
                     proc=17, proc_d=18, mute=19, mute_d=20, f6=21, f7=22, f10=23, normal=24, matrix=25, init=26, wrote=27, peek=28)
        v = dict(open=0, key=0x77, query=0, type=4, value=0, version=1, major=5, minor=1, build=2600, platform=2, feature=0x31, here=0x100, here_d=0x200, dll=0x300, dll_d=0x400,
                 mute=0x51, mute_d=0x52, normal=0x53, matrix=0x54)
        v.update(f)
        return {H: "0", **OS, **{FS + 4 * k: i(v.get(n, 0)) for n, k in names.items()}}

    def fl(lo=-100.0, hi=100.0, odd=0.0):
        return R.choice(ODD) if R.random() < odd else struct.unpack("<I", struct.pack("<f", R.uniform(lo, hi)))[0]

    def fvf(pos=None, sets=None):
        return (R.randrange(8) * 2 if pos is None else pos) | R.randrange(16) << 4 | (R.randrange(10) if sets is None else sets) << 8 | R.choice([0, 0x1000]) | R.randrange(65536) * R.choice([0, 1, 1]) << 16

    full = lambda n, v=0x55555555: W(*[v] * n)

    # ---- vertex formats ----
    for pos in range(0, 16, 2):
        for bits in range(16):
            for sets in range(16):
                v = pos | bits << 4 | sets << 8 | R.randrange(65536) * R.choice([0, 1, 1]) << 16 | R.choice([0, 0x1000]) | R.randrange(2)
                add(0x483536, i(v))
                if R.random() < (.6 if sets < 10 else .15):
                    add(0x48374D, "@%x,%x" % (S1, v), mem((S1, full(18))))
                    R.random() < .15 and add(0x485567, i(v))
    for q in range(8):
        for size in range(4):
            v = 2 | (q + 1) << 8 | size << (16 + 2 * q)
            add(0x483536, i(v)); add(0x48374D, "@%x,%x" % (S1, v), mem((S1, full(18)))); add(0x485567, i(v))
    for k in range(400): add(0x4911E4, "%x,%x" % (fvf(), fvf()))
    for bit in (0x10, 0x20, 0x40, 0x80, 0x1000):
        for a, b in ((bit, 0), (0, bit), (bit, bit)): add(0x4911E4, "%x,%x" % (2 | a, 2 | b))
    for a in range(0, 16, 2):
        for b in range(0, 16, 2): add(0x4911E4, "%x,%x" % (a, b))
    for a in range(10):
        for b in range(10): add(0x4911E4, "%x,%x" % (2 | a << 8, 2 | b << 8))
    for n in range(9):
        for k in range(12): add(0x483871, "@%x,%x" % (S1, S2), mem((S1, W(*layout(fvf(sets=n))[0])), (S2, full(9))))
    three = W(0x7F800001, 0x3F800000, 0x12345678)
    for k in range(60):
        d = layout(fvf())[0]
        x = mem((S1, W(*d)), (S2, full(50)), (S3, three))
        add(0x483815, "@%x,%x,%x" % (S1, S2, S3), x); add(0x483831, "@%x,%x,%x" % (S1, S2, R.getrandbits(32)), x); add(0x49505E, "@%x,%x,%x" % (S1, S2, S3), x)
    for pos in range(0, 16, 2):
        for ix in (0, 0x1000, 0x0800, 0x2000): add(0x483831, "@%x,%x,%x" % (S1, S2, 0x12345678), mem((S1, W(*layout(pos | ix)[0])), (S2, full(12))))

    # ---- conversion ----
    pairs = [(a, b) for a in range(0, 16, 2) for b in range(0, 16, 2)]
    cases = [(fvf(a) & ~0x1000 | x, fvf(b) & ~0x1000 | y) for a, b in pairs for x in (0, 0x1000) for y in (0, 0x1000)]
    cases += [(fvf() & ~0xF0 | a << 4, fvf() & ~0xF0 | b << 4) for a in range(16) for b in range(16)]
    cases += [(fvf(sets=a), fvf(sets=b)) for a in range(9) for b in range(9)]
    cases += [(2 | (q + 1) << 8 | a << (16 + 2 * q), 2 | (q + 1) << 8 | b << (16 + 2 * q)) for q in (0, 1, 7) for a in range(4) for b in range(4)]
    for a, b in cases:
        c = converter(a, b)
        add(0x4851D4, "@%x,%x,%x" % (S1, a, b), mem((S1, full(75, 0x66666666))))
        src = [fl(0, .5, R.choice([0, 0, .06, .5])) if q < 8 and R.random() < .9 else R.getrandbits(32) for q in range(48)]
        if c[3]: src[c[3] // 4] = fl(0, 9, .3)
        add(0x48533C, "@%x,%x,%x" % (S1, S3, S4), mem((S1, W(*c)), (S3, W(*src)), (S4, full(52, 0x77777777))))
    for k in range(250):                                   # flags that do not fit the layouts: each is looked at by itself
        c = converter(fvf(), fvf())
        for q in R.sample(range(0x43, 0x49), 2): c[q] = R.choice([0, 1, 2])
        for q in (0x41, 0x42): c[q] = R.randrange(4)
        add(0x48533C, "@%x,%x,%x" % (S1, S3, S4), mem((S1, W(*c)), (S3, W(*[fl(0, 1, .05) for q in range(48)])), (S4, full(64, 0x77777777))))

    # ---- spheres ----
    for n in (0, 1, 2, 3, 5, 7, 10, 33):
        for k in range(20):
            v = R.choice([2, 0x12, 0x112, 0x152, 4, 6, 0x10106])
            step = layout(v)[0][1] // 4
            lo, hi = R.choice([(-1, 1), (-1000, 1000), (5, 5.001), (0, 1e-20), (-1e19, 1e19)])
            pts = [fl(lo, hi, .02 if k == 3 else .3 if k > 15 else 0) for q in range(n * step)]
            if n * step > 300: continue
            add(0x48557D, "%x,%x,%x,%x,%x" % (AR, n, v, S1, S2), mem((AR, W(*pts, 0x49742400, 0xC9742400, 0x49742400)), (S1, full(4)), (S2, full(2))))
    for a in ("0,2,2,%x,%x" % (S1, S2), "%x,2,2,0,%x" % (AR, S2), "%x,2,2,%x,0" % (AR, S1), "%x,0,2,0,%x" % (AR, S2)):
        add(0x48557D, a, mem((AR, W(*[fl() for q in range(8)])), (S1, full(4)), (S2, full(2))))
    for k in range(60):                                    # two points as far from the middle but for a rounding: which one is taken
        a = [fl(-3, 3) for q in range(3)]
        add(0x48557D, "%x,2,2,%x,%x" % (AR, S1, S2), mem((AR, W(*a, *[fl(-3, 3) if R.random() < .4 else x for x in a], 0x49742400, 0, 0)), (S1, full(4)), (S2, full(2))))

    # ---- arrays, buffers ----
    for n in (0, 1, 2, 5, -1, -7):
        for size in (4, 12, 0x44):
            for c in (sym["c_ctor"], 0x483C8E): add(0x483BE3, "%x,%x,%x,%x" % (AR, size, n & 0xFFFFFFFF, c), {**fs(), **mem((AR, full(100)))})
    for v in (0, 5, 0x9C46000): add(0x483C8E, "@%x,-" % v)
    BVT = {**mem((S5, W(0, 0, 0, 0, 0, sym["c_dtor"], sym["c_init"])))}
    slots = {0x4D773C + 0x14: i(sym["c_dtor"]), 0x4D773C + 0x18: i(sym["c_init"])}
    for size in (0, 1, 0x40, 0x123):
        for r in (0, 1, 0x80004005, 0x8007000E, 0x7FFFFFFF):
            for new in (BUF, 0): add(0x4834E3, "%x,%x" % (size, S1), {**fs(init=r), **slots, **FAKE(new=new, delete=0), **mem((BUF, full(8)), (S1, full(2)))})
        add(0x4834E3, "%x,%x" % (size, S1), mem((S1, full(2))))
    add(0x4834E3, "40,%x" % S1, {**FAKE(new=0, delete=0), **mem((S1, full(2)))})
    add(0x494BDB, "@%x,-" % S1, mem((S1, full(6))))
    for vt in (0x4D773C, 0x4D7758, 0):
        for data in (0, BUF):
            x = {**FAKE(new=0, delete=0), **mem((S1, W(vt, 3, 8, data, 0x55555555)))}
            add(0x494963, "@%x,-" % S1, x)
            for flag in (0, 1, 2, 3, 0xFFFFFFFE, 0x101): add(0x494B78, "@%x,%x" % (S1, flag), x)
    for new in (0, BUF, 1, 0xFFFFFFFF):
        for size in (0, 7, 0x1000): add(0x494978, "@%x,%x" % (S1, size), {**FAKE(new=new), **mem((S1, full(6)))})
    for refs in (0, 1, 2, 3, 0x80000001, 0xFFFFFFFF): add(0x4949AB, i(S1), {**fs(), **BVT, **mem((S1, W(S5, refs, 0x10, 0x1234, 0x55)))})
    for data in (0, 0x1234): add(0x4949CB, i(S1), mem((S1, W(0, 1, 0x10, data, 0x55))))

    # ---- the registry, the processor ----
    NAME = mem((S3, b"AValue\0"))
    for op in (0, 2):
        for q in (0, 2, 234):
            for ty, want in ((4, 4), (1, 4), (4, 1), (0, 0), (5, 4), (3, 4)):
                for first in (0, 1): add(0x4945DB, "%x,%x,%x,%x" % (want, S3, S1, R.choice([4, 8, 0])), {**fs(open=op, query=q, type=ty, value=0x99, first=first), **NAME, **mem((S1, full(2)))})
    GENU = (0x756E6547, 0x6C65746E, 0x49656E69)
    leaf0 = lambda n=1: (0, n, *GENU)
    leaf1 = lambda d, c=0: (1, 0x633, 0x1234, c, d)
    for d in (0, 0x800000, 0x7FFFFF, 0xFF7FFFFF, 0xFFFFFFFF, 0x400000, 0x1000000, 0x2000000): add(0x494637, "-", cpu(leaf0(), leaf1(d, ~d & 0xFFFFFFFF)))
    for n in (0, 1, 2, 0x80000000):
        for d in (0, 0x2000000, 0x4000000, 0x6000000, 0x1000000, 0x8000000, 0xF9FFFFFF, 0xFFFFFFFF): add(0x49472D, "-", cpu(leaf0(n), leaf1(d, ~d & 0xFFFFFFFF)))
    for st in (-1, 0, 1, 5, -7):
        for f in (dict(open=2), dict(query=2), dict(value=0), dict(value=1), dict(value=9, type=1), dict(value=0x80000000), dict(value=1, type=3), dict(value=1, type=5), dict(value=1, query=234), dict(value=1, query=2, wrote=1), dict(value=0, query=2, wrote=1)):
            for d in (0, 0x800000): add(0x49465C, "-", {**fs(**f), MMX: i(st), **cpu(leaf0(), leaf1(d))})
    OLD = [(1, 4, 0, 950), (1, 4, 10, 1998), (1, 4, 10, 2222), (1, 4, 90, 3000), (1, 4, 9, 9999), (1, 4, 11, 1), (1, 4, 10, 0x1055D), (1, 4, 10, 0x1055C), (1, 4, 10, 1373), (1, 4, 10, 1372), (1, 4, 10, 1374), (1, 3, 99, 9999),
           (1, 5, 0, 0), (1, 0x80000000, 0, 0), (2, 5, 1, 2600), (2, 4, 0, 1381), (0, 5, 1, 2600), (3, 5, 1, 2600), (0, 0, 0, 0)]
    for pl, ma, mi, bu in OLD:
        for ok in (0, 1, 7):
            for feature in (6, 7, 10):
                d = fs(platform=pl, major=ma, minor=mi, build=bu, version=ok)
                add(0x4947D2, i(feature), {**d, **FAKE(amd=0x71, sse=R.choice([0, 0xC, 4, 8, 0xF3, 0xFF]))})
                R.random() < .3 and add(0x4947D2, i(feature), {**d, **cpu(leaf0(), leaf1(0x6000000), (0x80000000, 0x80000004, 0, 0, 0), (0x80000001, 0, 0, 0, 0x80000000))})
            for feature in R.sample((0, 1, 5, 8, 9, 11, 3), 2): add(0x4947D2, i(feature), {**fs(platform=pl, major=ma, minor=mi, build=bu, version=ok), **FAKE(amd=0x71, sse=0xC)})
    for a in (0, sym["c_mute"]):
        for b in (0, sym["c_mute_debug"]):
            for f in (dict(), dict(here=0), dict(here_d=0), dict(here=0, here_d=0), dict(dll=0), dict(dll_d=0), dict(dll=0, dll_d=0)):
                for pa in (0, sym["c_mute"]):
                    for pb in (0, sym["c_mute_debug"]):
                        if (a or b) and R.random() < .6: continue
                        add(0x494CD2, i(R.choice([0, 1])), {**fs(**{**f, "proc": pa, "proc_d": pb}), 0x9E9F258: i(a), 0x9E9F254: i(b)})

    # ---- the math table ----
    junk = {TABLE + 4 * q: i(0xABC000 + q) for q in range(58)}
    feature = jump(0x4947D2, sym["c_feature"])
    installers = lambda: FAKE(tab_amd=0, tab_sse2=0, tab_sse=0)
    for state in (0xFFFF, 0, 3, 0xFFFFFFFF, 0x1FFFF):
        for f in (dict(open=2), dict(value=0), dict(value=1), dict(value=2), dict(value=1, type=1), dict(query=2)):
            for has in ((0, 0, 0), (1, 0, 0), (0, 1, 0), (0, 0, 1), (1, 1, 1), (4, 0, 8)):
                if state != 0xFFFF and R.random() < .8: continue
                add(0x494886, R.choice(["1", "1", "7"]), {**fs(**f, f6=has[0], f7=has[1], f10=has[2]), **feature, **installers(), **junk, STATE: i(state), H: "0"})
        add(0x494886, "0", {**fs(), **junk, STATE: i(state)})
        add(0x494886, "1", {**fs(open=2), **junk, STATE: i(state), **cpu(leaf0(), leaf1(0x800000))})
    for v in (1, 2): add(0x494886, i(v), {**fs(open=2, f6=0), **feature, **installers(), **junk, STATE: "ffff", H: "0"})      # no value: neither argument counts as the switch
    add(0x4A5107, i(S1), mem((S1, full(60))))
    seven = [S1 + 0x40 * q for q in range(7)]
    commas = lambda v: ",".join(i(x) for x in v)
    for k in range(4):
        d = {**fs(normal=0x53 + k), NORMAL: i(sym["f_normal"]), MATRIX: i(sym["f_matrix"]), STATE: "0"}
        a, b = commas(R.sample(seven, 3)), commas(R.sample(seven, 7))
        add(0x4800FA, a, d); add(0x4800ED, a, d); add(0x4814D8, b, d); add(0x4814C7, b, d)
    vec = lambda n, odd=0.0: W(*[fl(-3, 3, odd) for q in range(n)])
    MATS = lambda odd=0.0: mem((S1, vec(16, odd)), (S2, vec(4, odd)), (S3, full(18)))
    for k in range(3):                                     # the stubs have the table filled whatever their slot says, and ask with 1
        d = {**fs(peek=1), **feature, **installers(), **MATS(), STATE: "ffff", H: "0", NORMAL: i(sym["f_normal"]), MATRIX: i(sym["f_matrix"])}
        add(0x4800ED, "%x,%x,%x" % (S3, S2, S1), d); add(0x4814C7, commas([S3, 0, 0, S2, 0, S1, S1 + 16]), d)
    for k in range(6):                                     # the first call of all: the table still as the exe has it
        d = {**fs(open=2), **MATS(), STATE: "ffff", NORMAL: "4800ed", MATRIX: "4814c7", **cpu(leaf0(), leaf1(0x800000))}
        for va in (0x4800FA, 0x4800ED): add(va, "%x,%x,%x" % (S3, S2, S1), d)
        for va in (0x4814D8, 0x4814C7): add(va, commas([S3, 0, 0, S2, 0, S1, S1 + 16]), d)
    for k in range(240): add(0x4A4DD4, "%x,%x,%x" % (R.choice([S3, S3, S2, S1 + 16, S1]), S2, S1), MATS((.4, .15, 0, 0)[k % 4]))
    for mask in range(64):
        for k in range(8):
            at = [S1 + 0x20 * q for q in range(6)]
            d = mem((S3, full(18)), *[(p, vec(4, (0, 0, 0, 0, .08, .15, .4, .8)[k])) for p in at])
            if k == 0: d.update(mem((at[1], W(0, 0, 0, 0x3F800000)), (at[4], W(0, 0, 0x3F3504F3, 0x3F3504F3))))
            add(0x482B53, commas([S3] + [p if mask >> q & 1 else 0 for q, p in enumerate(at)]), d)
    return P
