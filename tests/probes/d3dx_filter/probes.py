"""d3dx_filter's probes: the four filters between two made-up codecs (system.c) in every ratio of small sizes, over a heap that refuses each block in turn;
the triangle weights by themselves; the row objects."""
import os, struct

import probelib
from probelib import *

ROOM, ROOM_END = 0x9C4E140 + 17068, 0x9C4E140 + 17068 * 3      # the second and third save slot of save.dat's image
SOURCE, TARGET, HEAP = ROOM, ROOM + 0x1100, ROOM + 0x2200      # a codec is 0x106c bytes: only the fields read are written; HEAP: what c_new gives out
BLT, VS, VT = S1, S2, S3
MU, MV, MW, DITHER = 0x10000, 0x20000, 0x40000, 0x80000
WEIGHTS, BOX, LIN2, LIN3, TRI, LERP = 0x49B377, 0x49D6A9, 0x49DC3B, 0x49E021, 0x49E752, 0x49DB3B
NONE = 0xFFFF
ODD = (0x7F800001, 0xFF812345, 0x7FC00000, 0x7F800000, 0xFF800000, 0x80000000, 0xFFC54321, 0x7FA00007)      # NaNs, three of them signalling, infinities, -0


def make(build):
    P = Probes(17)
    R, add = P.random, P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build)
    sym = system.sym

    def heap(refused=NONE):
        return {**system.pokes, **jump(0x4C2132, sym["c_new"]), **jump(0x4C20EC, sym["c_delete"]), H: "12345678",
                FS + 8: i(HEAP), FS + 12: i(ROOM_END), FS + 16: "0", FS + 20: i(refused)}

    def blt(source, target, filt, kind=1, refused=NONE):
        """source, target = (width, height, depth)"""
        d = heap(refused)
        put(d, FDATA, W(*ODD))
        room = [4 * max(source[0], 1), 4 * target[0]]
        d.update({FS: i(kind), FS + 4: i(R.getrandbits(32)), FS + 24: i(room[0] if source[0] else 0), FS + 28: i(room[1])})
        put(d, BLT, W(SOURCE, TARGET, filt))
        for at, vt, size, slot, fn in ((SOURCE, VS, source, 4, "c_decode"), (TARGET, VT, target, 8, "c_encode")):
            put(d, vt, W(0xBAD0, 0xBAD4, 0xBAD8, 0xBADC))
            d[vt + slot] = i(sym[fn])
            d[at] = i(vt)
            put(d, at + 0x1058, W(*size, 0x4000 + 4 * size[0], 4))
        return d

    call = lambda va, *a, **k: add(va, "@%x,-" % BLT, blt(*a, **k))
    KINDS = (1, 1, 1, 0, 3, 3, 2, 4, 5)
    kind = lambda: R.choice(KINDS)
    junk = lambda: R.choice([0, 0, DITHER, 0x100, 0xABF00000 | 0x8000])
    pairs = lambda n: [(a, b) for a in range(1, n) for b in range(1, n)]
    shuffled = lambda n: R.sample(pairs(n), (n - 1) ** 2)
    depths = lambda: (R.randrange(1, 4), R.randrange(1, 4))

    # ---- the weights by themselves ----
    weigh = lambda n, m, wrap, refused=NONE: add(WEIGHTS, "%x,%x,%x" % (n, m, wrap), heap(refused))
    for a, b in pairs(18):
        for wrap in (0, 1): weigh(a, b, wrap)
    for k in range(400):
        n, m = R.choice([(1, R.randrange(1, 700)), (R.randrange(1, 500), 1), (R.randrange(17, 200), R.randrange(17, 200)), (R.randrange(17, 400), R.randrange(1, 60))])
        weigh(n, m, R.choice([0, 1, 1, 7]))
    for k in range(1, 9):
        for m in range(1, 9): weigh(1 << k, 1 << m, k & 1); weigh(1 << k, 1 << m, ~k & 1)
    for n, m in ((0, 0), (0, 5), (5, 0), (0xFFFFFFFF, 0), (0, 0x80000000)): weigh(n, m, 0); weigh(n, m, 1)
    for wrap in (0, 1): weigh(5, 7, wrap, 1)

    # ---- the row objects ----
    for v in (0, 0x55555555): add(0x49B361, "@%x,-" % S4, mem((S4, W(v, v, v, v))))
    for pixels in (0, HEAP, 0x1234): add(0x49B36E, "@%x,-" % S4, {**heap(), **mem((S4, W(pixels, 1, 2, 3)))})
    for n in (0, 1, 2, 5):
        for flags in (0, 1, 2, 3, 4, 0x101, 0xFFFFFF02, 0xFFFFFFFF):
            add(0x49B634, "@%x,%x" % (S4 + 4, flags), {**heap(), **mem((S4, W(n, *[R.choice([0, HEAP + 16 * q]) if q % 3 == 0 else q for q in range(3 * n + 3)])))})

    # ---- BOX: halves ----
    half = lambda n: 1 if n == 1 and R.random() < .8 else n >> 1
    sides = [(a, b) for a in range(0, 18) for b in range(0, 18)]
    for a, b in sides:
        d = R.choice([2, 2, 3, 4, 5, 6, 7])
        call(BOX, (a, b, d), (half(a), half(b), d >> 1), 5 | junk(), kind())
    for a, b in ((1, 1), (1, 2), (2, 1), (1, 6), (6, 1), (3, 3), (4, 6)):
        for d in (0, 1, 2, 3, 6):
            for q in range(3): call(BOX, (a, b, d), (max(a >> 1, 1), max(b >> 1, 1), d >> 1), 5 | junk(), kind())
        for refused in (1, 2): call(BOX, (a, b, 4), (max(a >> 1, 1), max(b >> 1, 1), 2), 5, 1, refused)
    for k in range(80): call(BOX, (4, 4, 2), (2, 2, 1), 5, kind())
    for s, t in (((8, 8, 4), (4, 4, 2)), ((1, 1, 2), (1, 1, 1)), ((9, 8, 4), (4, 4, 2))):
        call(BOX, s, t, 5)
        for q in range(3):
            for off in (-1, 1, 2): call(BOX, s, tuple(v + off * (p == q) & 0xFFFFFFFF for p, v in enumerate(t)), 5)
    for s, t in (((2, 4, 2), (2, 2, 1)), ((4, 2, 2), (2, 2, 1)), ((3, 4, 2), (3, 2, 1)), ((1, 4, 2), (0, 2, 1)), ((4, 1, 2), (2, 0, 1)), ((5, 4, 2), (1, 2, 1)), ((4, 5, 2), (2, 1, 1)), ((1, 1, 1), (1, 1, 1))): call(BOX, s, t, 5)
    for f in (0, 1, 2, 3, 4, 6, 0x50, 0x500, 0x10005, 0x105, 0xFFFFFF05): call(BOX, (4, 4, 2), (2, 2, 1), f)

    # ---- LINEAR, TRIANGLE: every ratio of 1 .. 17 in each direction ----
    for (a, b), (c, d) in zip(shuffled(18), shuffled(18)):
        call(LIN2, (a, c, 1), (b, d, 1), 3 | R.randrange(8) << 16 | junk(), kind())
        call(TRI, (a, c, 1), (b, d, 1), 4 | R.randrange(8) << 16 | junk(), kind())
    for (a, b), (c, d) in zip(shuffled(14), shuffled(14)):
        e, f = depths()
        call(LIN3, (a, c, e), (b, d, f), 3 | R.randrange(8) << 16 | junk(), kind())
    for a, b, c, d in ((1, 1, 1, 1), (4, 4, 4, 4), (1, 8, 1, 8), (8, 1, 8, 1), (3, 5, 5, 3), (2, 7, 7, 2), (1, 5, 5, 5), (6, 6, 1, 6)):
        for flags in range(8):
            for k in (1, 3):
                call(LIN2, (a, c, 1), (b, d, 1), 3 | flags << 16, k)
                call(TRI, (a, c, 1), (b, d, 1), 4 | flags << 16, k)
                e, f = depths()
                call(LIN3, (a, c, e), (b, d, f), 3 | flags << 16, k)
    for refused in range(1, 9):
        for a, b, c, d in ((3, 5, 4, 6), (5, 3, 6, 4), (1, 1, 1, 1)):
            for flags in (0, 3): call(LIN2, (a, c, 1), (b, d, 1), 3 | flags << 16, 1, refused); call(LIN3, (a, c, 2), (b, d, 3), 3 | flags << 16, 1, refused); call(TRI, (a, c, 1), (b, d, 1), 4 | flags << 16, 1, refused)
    for t in ((0, 3, 2), (3, 0, 2), (3, 3, 0), (0, 0, 0)): call(LIN2, (4, 4, 2), t, 3); call(LIN3, (4, 4, 2), t, 3)
    for f in (0, 1, 2, 4, 5, 0x30, 0x300, 0x103, 0xFFFFFF03): call(LIN2, (4, 4, 1), (3, 3, 1), f); call(LIN3, (4, 4, 1), (3, 3, 1), f)
    for f in (0, 1, 3, 5, 0xFFFFFFFF): call(TRI, (4, 4, 1), (3, 3, 1), f)
    for s, t in (((4, 4, 2), (3, 3, 1)), ((4, 4, 1), (3, 3, 2)), ((4, 4, 0), (3, 3, 1)), ((4, 4, 1), (3, 3, 0)), ((0, 4, 1), (3, 3, 1)), ((4, 0, 1), (3, 3, 1)), ((4, 4, 1), (0, 3, 1)), ((4, 4, 1), (3, 0, 1))): call(TRI, s, t, 4)

    # ---- what the bug step still wanted ----
    CONSTRUCT = 0x483BE3                                   # dx_construct, whose constructor does nothing: only a stand-in (4 arguments popped) sees it called
    code = probelib._args(30, 4)[:-1] + b"\xc2\x10\0"
    seen = {**put({}, CODE_MORE, code), **jump(CONSTRUCT, CODE_MORE), RET + 120: "0"}
    def construct(va, *a, **k): add(va, "@%x,-" % BLT, {**blt(*a, **k), **seen})
    for refused in (NONE, 1, 2, 3, 4, 5, 6, 7, 8):
        construct(BOX, (4, 4, 2), (2, 2, 1), 5, 1, refused)
        construct(BOX, (6, 1, 2), (3, 1, 1), 5, 1, refused)
        construct(LIN2, (3, 4, 1), (5, 6, 1), 3, 1, refused)
        construct(LIN3, (3, 4, 2), (5, 6, 3), 3, 1, refused)
        construct(TRI, (3, 4, 1), (5, 6, 1), 4, 1, refused)
    # a source without rows: the wrapped (from) or clamped (to) index is -1, which is also the sign for "no row there yet": retail decodes nothing
    for flags in range(8):
        for t in ((1, 1), (3, 2)):
            call(LIN2, (4, 0, 1), (t[0], t[1], 1), 3 | flags << 16)
            call(LIN3, (4, 0, 2), (t[0], t[1], 2), 3 | flags << 16)
    # made-up linear weights: any rows in any order, 0xffffffff and its neighbour among them. The first answer is x, the second y (and z)
    lerp = Fakes(lerp=(LERP, 1))
    half_ = 0x3F000000
    for ys in ((1, 2, 2, 0xFFFFFFFE), (1, 2, 2, 0xFFFFFFFF), (1, 2, 2, 5), (0xFFFFFFFE, 1, 1, 2), (0xFFFFFFFF, 1, 1, 2), (1, 0xFFFFFFFE, 2, 3), (1, 0xFFFFFFFF, 0xFFFFFFFF, 3),
               (1, 0xFFFFFFFE, 0xFFFFFFFE, 0xFFFFFFFF), (1, 2, 1, 2), (1, 2, 2, 1), (3, 3, 3, 3)):
        table = lambda v: W(*[x for a, b in zip(v[::2], v[1::2]) for x in (a, half_, b, 0x3E800000)])
        for va, d in ((LIN2, 1), (LIN3, 2)):
            add(va, "@%x,-" % BLT, {**blt((4, 4, d), (2, 2, d), 3), **lerp(lerp=Then(S4, S5)), H: "12345678", **mem((S4, table((0, 1, 3, 2))), (S5, table(ys)))})
    # shares at the bound: 1e-5 itself, and up to a thousandth above it; the room is what lies behind (put back after the probe)
    def wide(n, m, wrap): add(WEIGHTS, "%x,%x,%x" % (n, m, wrap), {**heap(), FS + 8: i(ROOM), FS + 12: i(ROOM + 0x14000)})
    for n, m, wrap in ((100, 3155, 1), (120, 3786, 1), (10, 1249, 0), (10, 1249, 1)): wide(n, m, wrap)
    # the estimate of the room: a ratio of more than 0.999 is not yet 1 (the block is refused: only its size counts)
    for n in (1001, 1500, 5000): weigh(n, n - 1, 0, 1); weigh(n, n - 1, 1, 1); weigh(n, 2 * n - 1, 0, 1)
    return P
