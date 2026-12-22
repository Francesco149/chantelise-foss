"""d3dx_blt's probes: the ways of a blt between two made-up codecs (system.c) over a made-up heap that refuses each block in turn, in every ratio of small
sizes; the 2 x 2 box filters of 8888 pixels on random bytes, rows apart, backwards and into themselves; the chooser with stand-ins and with processors
of its own; Blt with every way answering; and whole blts with retail's codecs on small pictures."""
import os, struct

import probelib
from probelib import *

ROOM, ROOM_END = 0x9C4E140 + 17068, 0x9C4E140 + 17068 * 3       # the second and third save slot of save.dat's image
SOURCE, TARGET, HEAP = ROOM, ROOM + 0x1100, ROOM + 0x2200       # a codec is 0x106c bytes: only the fields read are written; HEAP: what c_new gives out
PIX, PIX2 = ROOM + 0x3000, ROOM + 0x5800                        # memory of the pictures (no heap block is made where it is used)
BLT, VS, VT, TSIDE, SSIDE = S1, S2, S2 + 0x100, S3, S4
MMX_STATE, BOXES = 0x533514, 0x534230
CTOR, DTOR, C_BOX, CALLER, MMX, CHOOSE = 0x49B339, 0x49B343, 0x49BC82, 0x49BDA8, 0x49BEC1, 0x49BFD7
COPY, CONVERT, NONE_, POINT, BOX, RUN = 0x49CC57, 0x49CD8F, 0x49CE80, 0x49D082, 0x49D286, 0x49EAF4
OTHERS = (0x49C03E, 0x49C06F, 0x49C1BF, 0x49C2E3, 0x49C432, 0x49C585, 0x49C6C4, 0x49C75F, 0x49C8AB, 0x49C9CC, 0x49CB18)
WAYS = (0x49CC57, 0x49CD8F, 0x49CE80, 0x49D082, 0x49D286, 0x49D6A9, 0x49DC3B, 0x49E021, 0x49E752, 0x49B680)
NEVER = 0xFFFF
FAIL, NOMEM = 0x80004005, 0x8007000E
DITHER = 0x80000
ODD = (0x7F800001, 0xFF812345, 0x7FC00000, 0x7F800000, 0xFF800000, 0x80000000, 0xFFC54321, 0x7FA00007)
FORMATS = (20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 50, 51, 52)
NOFORMATS = (0, 1, 19, 31, 32, 33, 34, 40, 41, 42, 49, 53, 54, 60, 0x31545844, 0x7FFFFFFF, 0x80000000, 0x80000015, 0x80000032, 0xFFFFFFFF)


def make(build):
    P = Probes(1616)
    R, add = P.random, P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build)
    sym = system.sym
    CODE = dict(system.pokes)
    HEAPED = {**jump(0x4C2132, sym["c_new"]), **jump(0x4C20EC, sym["c_delete"]), **jump(0x483BE3, sym["c_construct"])}
    junk_words = [R.getrandbits(32) | 1 for _ in range(64)]

    def state(kind=1, refused=NEVER, big=0, answers=(), seed=None):
        d = {**CODE, H: SEED}
        for k, v in enumerate((kind, R.getrandbits(32) if seed is None else seed, HEAP, ROOM_END, 0, refused, big, 0)):
            d[FS + 4 * k] = i(v)
        put(d, FDATA, W(*ODD))
        put(d, FDATA + 64, W(*answers, *[0] * (16 - len(answers))))
        return d

    def codec(at, vt, size, fmt=21, **more):
        f = dict(vtable=vt, format=fmt, kind=1, packed=1, key=0, palettised=0, pixels=PIX if at == SOURCE else PIX2, pitch=4 * size[0], slice=4 * size[0] * size[1],
                 width=size[0], height=size[1], depth=size[2], row=4 * size[0], pixel=4)
        f.update(more)
        where = dict(vtable=0, format=1, kind=2, packed=3, key=4, palettised=5, pixels=6, pitch=1044, slice=1045, width=1046, height=1047, depth=1048, row=1049, pixel=1050)
        return {at + 4 * where[n]: i(v) for n, v in f.items()}

    VTABLES = mem((VS, W(sym["c_dtor"], sym["c_decode"], sym["c_encode"])), (VT, W(sym["c_dtor"], sym["c_decode"], sym["c_encode"])))

    def blt(source, target, filt, sf=21, tf=21, smore={}, tmore={}, **st):
        """source, target = (width, height, depth)"""
        d = {**state(**st), **HEAPED, **VTABLES, **codec(SOURCE, VS, source, sf, **smore), **codec(TARGET, VT, target, tf, **tmore)}
        put(d, BLT, W(SOURCE, TARGET, filt))
        put(d, HEAP, W(*junk_words))
        return d

    call = lambda va, *a, **k: add(va, "@%x,-" % BLT, blt(*a, **k))
    kind = lambda: R.choice((0, 1, 1, 1, 2, 3, 3, 3, 4, 5))
    pairs = lambda n: [(a, b) for a in range(1, n) for b in range(1, n)]
    shuffled = lambda n: R.sample(pairs(n), (n - 1) ** 2)

    # ---- the object ----
    for v in (0, 0x55555555, 0xFFFFFFFF):
        add(CTOR, "@%x,-" % BLT, mem((BLT, W(v, v ^ 1, v ^ 2, v ^ 3))))
    for s in (0, SOURCE):
        for t in (0, TARGET):
            for f in (0, 0x80005):
                add(DTOR, "@%x,-" % BLT, {**blt((2, 2, 1), (1, 1, 1), 5), **mem((BLT, W(s, t, f)))})

    # ---- the box filters on memory ----
    def pixels(va, n, sort):
        if sort == 0: return put({}, va, bytes(R.randrange(256) for _ in range(n)))
        if sort == 1: return put({}, va, bytes(R.choice((0, 1, 2, 3, 0x7F, 0x80, 0xFC, 0xFD, 0xFE, 0xFF)) for _ in range(n)))
        if sort == 2: return put({}, va, b"\xff" * n)
        return put({}, va, bytes(R.choice((0xFF, 0xFE, 0x03, 0x01)) if q % 4 == sort % 4 else R.randrange(4) for q in range(n)))

    def filt(va, w, h, pitch=None, tpitch=None, source=PIX, target=PIX2, sort=None, extra={}):
        pitch = 4 * w + 4 if pitch is None else pitch
        tpitch = 4 * ((w + 1) // 2) + 4 if tpitch is None else tpitch
        n = min((abs(pitch) * (h + 1) + 4 * w + 64), 1200)
        d = {**CODE, H: SEED, **pixels(PIX - 16, n + 32, R.choice((0, 0, 0, 1, 1, 2, 3, 4, 5, 6)) if sort is None else sort), **extra}
        add(va, "%x,%x,%x,%x,%x,%x" % (target, source & 0xFFFFFFFF, w, h, pitch & 0xFFFFFFFF, tpitch & 0xFFFFFFFF), d)

    for va in (C_BOX, MMX):
        for w in range(0, 18):
            for h in (0, 1, 2, 3, 4, 7):
                filt(va, w, h)
        for w in (4, 8, 12, 16):
            for h in (2, 4, 5):
                for sort in range(7):
                    filt(va, w, h, 4 * w, 2 * w, sort=sort)
        for w in (2, 3, 4, 8):
            for off in (-9, -8, -4, -3, -1, 0, 1, 2, 4, 6, 8, 12, 16, 20):            # into itself
                filt(va, w, 4, target=PIX + off, sort=0)
                filt(va, w, 6, 4 * w, 4 * ((w + 1) // 2), target=PIX + 4 * w * 2 + off, sort=1)
            for pitch in (-20, -4, 0, 1, 2, 3, 13, 4 * w - 4, 64):
                filt(va, w, 4, pitch, sort=0)
                filt(va, w, 4, tpitch=pitch, target=PIX2 + 200, sort=0)
        for w, h, pitch in ((4, 0, 0), (4, 5, 0), (0, 0x10000, 0x10000), (0, 2, 0x80000000), (4, 0x40000000, 16), (4, 2, -16), (8, 1, -32)):
            filt(va, w, h, pitch, 8)
    # the MMX one compares its ends as signed numbers: an end over 2^31 is before the start (the C one would read there)
    for w, h, pitch in ((4, 2, 0x40000000), (4, 1, 0x7FFFFFF0), (8, 4, 0x20000000), (0x20000000, 2, 32), (0x1FFFFFF0, 3, 32), (0x40000000, 2, 16), (0x80000004, 0, 16)):
        filt(MMX, w, h, pitch, 8)
    # ... and hands a width that is no multiple of 4 to the C one: that call's arguments
    STAND = jump(0x49BC82, sym["c_box"])
    for w in (1, 2, 3, 5, 6, 7, 9, 0xFFFFFFFF, 0x80000002, 4, 8):
        for ret in (0, 0x1234):
            h_ = 1 if w in (4, 8) else R.randrange(1, 9)
            add(MMX, "%x,%x,%x,%x,%x,%x" % (PIX2, PIX, w, h_, 40, 24), {**state(answers=(ret,)), **STAND})

    # ---- the chooser ----
    def six(): return "%x,%x,%x,%x,%x,%x" % (PIX2, PIX, 4 * R.randrange(1, 5), R.randrange(1, 5), 64, 32)
    stands = {**jump(0x49BC82, sym["c_box"]), **jump(0x49BEC1, sym["c_box2"]), **jump(0x49BDD9, sym["c_box3"])}
    for mmx in (0, 1, 2, 0xFFFFFFFF, 0x80000000):
        for ret in (0, 7):
            add(CHOOSE, six(), {**state(answers=(ret, mmx)), **stands, **jump(0x49465C, sym["c_mmx"]), BOXES: "11111111", BOXES + 4: "22222222"})
    def leaf1(mmx): return (1, 0, 0, 0, 0x800000 if mmx else 0x777FFFFF)
    for mmx in (0, 1):
        for st in (-1, 0, 1):
            for w in (3, 4, 8):
                d = {**CODE, H: SEED, MMX_STATE: i(st), BOXES: i(0x49BFD7), BOXES + 4: i(0x49C00F), **cpu((0, 1, 0x756E6547, 0x6C65746E, 0x49656E69), leaf1(mmx)),
                     **pixels(PIX, 200, 0)}
                add(CHOOSE, "%x,%x,%x,%x,%x,%x" % (PIX2, PIX, w, 4, 4 * w, 2 * w), d)

    # ---- the caller of the 8888 one ----
    for k in range(24):
        ret = R.choice((0, 1, FAIL, 0x12345678))
        d = blt((R.randrange(1, 99), R.randrange(1, 99), 1), (R.randrange(1, 99), R.randrange(1, 99), 1), 5,
                smore=dict(pixels=R.getrandbits(32), pitch=R.getrandbits(32)), tmore=dict(pixels=R.getrandbits(32), pitch=R.getrandbits(32)), answers=(ret,))
        add(CALLER, "@%x,-" % BLT, {**d, BOXES: i(sym["c_box"]), BOXES + 4: i(sym["c_box2"])})

    # ---- copy ----
    COPYING = jump(0x49BAF4, sym["c_49baf4"])
    def copy(size=(3, 2, 1), tsize=None, sf=21, tf=None, smore={}, tmore={}, data=0, ret=0, extra={}):
        d = blt(size, tsize or size, 0x80001, sf, sf if tf is None else tf, smore, tmore, answers=(ret,))
        for q in list(d):
            if HEAP <= q < HEAP + 256: del d[q]
        d.update(COPYING)
        d.update(pixels(PIX - 16, data, 0))
        d.update(pixels(PIX2 - 16, data and 96, 0))
        d.update(extra)
        add(COPY, "@%x,-" % BLT, d)

    for w in (0, 1, 2, 3, 4, 5, 7, 8, 13):
        for h, depth in ((1, 1), (3, 1), (2, 2), (0, 1), (1, 0), (2, 3)):
            row = R.choice((w, 2 * w, 3 * w, 4 * w, 4 * w))
            pitch, tpitch = row + R.randrange(0, 9), row + R.randrange(0, 9)
            common = dict(row=row)
            copy((w, h, depth), smore=dict(pitch=pitch, slice=pitch * h + R.randrange(9), **common),
                 tmore=dict(pitch=tpitch, slice=tpitch * h + R.randrange(9), row=row), data=600)
    for off in (-9, -5, -4, -3, -2, -1, 0, 1, 2, 3, 4, 5, 8, 16, 21):                  # into itself
        for row in (1, 4, 7, 8, 11, 16, 23):
            copy((4, 3, 2), smore=dict(pitch=24, slice=80), tmore=dict(pitch=24, slice=80, row=row, pixels=PIX + off), data=200)
    for pitch in (-32, -16, -1, 0):                                                    # rows backwards, or all the same
        copy((4, 3, 2), smore=dict(pitch=pitch, pixels=PIX + 200, slice=-100), tmore=dict(pitch=16, slice=48), data=600)
        copy((4, 3, 2), smore=dict(pitch=16, slice=48), tmore=dict(pitch=pitch, pixels=PIX2 + 200, slice=-100), data=600)
    for off in (-1, 1):
        for at in range(3):
            size = [3, 2, 2]
            size[at] += off
            copy((3, 2, 2), tuple(size), data=64)
    for sf, tf in ((21, 20), (20, 21), (21, 0x80000015), (0, 1), (0x31545844, 0x31545844), (41, 41)):
        copy(sf=sf, tf=tf, data=64)
    for key in (1, 0x80000000, 0xFFFFFFFF):
        copy(smore=dict(key=key), data=64)
        copy(tmore=dict(key=key), data=64)
    for ret in (0, 1, FAIL, 0x55555555):
        copy(tmore=dict(packed=0), ret=ret)
        copy(smore=dict(packed=0), data=64, ret=ret)
    pal = [R.getrandbits(32) for _ in range(8)]
    for palettised in (0, 1, 2, 0x80000000):
        for at in (None, 0, 1, 0x1FC, 0x3FC, 0x3FF, 0x400, 0x401, 0x800, 0xFFC):
            d = {}
            for where in (SOURCE + 0x30, TARGET + 0x30):
                for off in (0, 0x1F8, 0x3F8, 0x400, 0x7F8, 0xFF8):
                    put(d, where + off, W(*pal[:2]))
            if at is not None:
                d[TARGET + 0x30 + (at & ~3)] = i(pal[0] ^ (0xFF << 8 * (at & 3)))
                if at & ~3 not in (0, 0x1F8, 0x3F8, 0x400, 0x7F8, 0xFF8):
                    d[SOURCE + 0x30 + (at & ~3)] = i(pal[0])
            copy(tmore=dict(palettised=palettised), extra=d, data=64)
            if at is None:
                copy(smore=dict(palettised=palettised), extra={**d, TARGET + 0x30: i(~pal[0])}, data=64)

    # ---- conversion at the same size ----
    for w in (0, 1, 2, 5, 17):
        for h in (0, 1, 3):
            for depth in (0, 1, 3):
                call(CONVERT, (w, h, depth), (w, h, depth), R.choice((0, 1, 5, 0x123)), R.choice((20, 21)), R.choice((20, 21, 40)), kind=kind())
    for off in (-1, 1):
        for at in range(3):
            size = [4, 3, 2]
            size[at] += off
            call(CONVERT, (4, 3, 2), tuple(size), 1)
    for refused in (1, 2):
        call(CONVERT, (4, 3, 2), (4, 3, 2), 1, refused=refused)

    # ---- NONE ----
    small = (0, 1, 2, 3, 5)
    for k in range(260):
        s = tuple(R.choice(small) if q < 2 else R.choice((0, 1, 1, 2, 3)) for q in range(3))
        t = tuple(s[q] if R.random() < .25 else R.choice(small) if q < 2 else R.choice((0, 1, 1, 2, 3)) for q in range(3))
        call(NONE_, s, t, 1 | R.choice((0, 0, DITHER, 0x100, 0xFFFF0000)), kind=kind())
    for a, b in shuffled(8):
        call(NONE_, (a, 2, 2), (b, 3, 1), 1, kind=kind())
        call(NONE_, (3, a, 1), (2, b, 2), 1, kind=kind())
        call(NONE_, (2, 3, a), (3, 2, b), 1, kind=kind())
    for refused in (1, 2):
        for s, t in (((3, 2, 2), (5, 4, 3)), ((6, 2, 1), (2, 2, 1))):
            call(NONE_, s, t, 1, refused=refused)
    for f in (0, 2, 3, 4, 5, 0x100, 0x10100, 0x80002):
        call(NONE_, (3, 2, 1), (2, 3, 1), f)

    # ---- POINT ----
    # no target of size 0: retail divides by it (an exception, not guarded)
    for (a, b), (c, d) in zip(shuffled(18), shuffled(18)):
        e, f = R.choice(((1, 1), (1, 1), (1, 3), (3, 1), (2, 3), (3, 2), (5, 3), (3, 7)))
        call(POINT, (a, c, e), (b, d, f), 2 | R.choice((0, 0, DITHER, 0x70100)), kind=kind())
    for a, b in shuffled(8):
        call(POINT, (3, 2, a), (2, 3, b), 2, kind=kind())
    for s, t in (((0, 3, 1), (4, 2, 1)), ((3, 0, 1), (2, 4, 1)), ((3, 3, 0), (2, 2, 4)), ((0, 0, 0), (3, 3, 3)), ((40, 1, 1), (7, 1, 1)), ((7, 1, 1), (40, 1, 1))):
        call(POINT, s, t, 2, kind=kind())
    for s in (0xFFFF, 0x10000, 0x10001, 0x10005, 0x1FFFF, 0x7FFFFFFF, 0xFFFFFFFF):   # s << 16 keeps 16 bits of s
        for n in (1, 3, 5):
            call(POINT, (3, s, 1), (2, n, 1), 2)
            call(POINT, (3, 2, s), (2, 2, n), 2)
    for s in (0x10001, 0x10005, 0x2000A):             # a row of 16 s bytes: the stand-in's one block for all of them
        for n in (1, 3, 5):
            call(POINT, (s, 2, 1), (n, 2, 1), 2, big=ROOM + 0x6000)
    for h_, n in ((0x8000, 3), (0xFFFF, 2), (0xFFFF, 7)):
        call(POINT, (2, h_, 1), (2, n, 1), 2)
    for refused in (1, 2):
        call(POINT, (3, 2, 2), (5, 4, 3), 2, refused=refused)
    for f in (0, 1, 3, 4, 5, 0x102, 0x200, 0x80001):
        call(POINT, (3, 2, 1), (2, 3, 1), f)

    # ---- BOX ----
    STANDS = {**jump(CALLER, sym["c_49bda8"])}
    for va in OTHERS:
        STANDS.update(jump(va, sym["c_%x" % va]))

    def box(s, t, filt=5, sf=21, tf=None, ret=0, smore={}, **st):
        d = blt(s, t, filt, sf, sf if tf is None else tf, {**dict(pixel=R.randrange(1, 9), row=R.randrange(100, 200)), **smore}, {}, answers=(ret,), **st)
        add(BOX, "@%x,-" % BLT, {**d, **STANDS})

    half = lambda n: 1 if n == 1 and R.random() < .8 else n >> 1
    for a in range(0, 18):
        for b in range(0, 18):
            box((a, b, 1), (half(a), half(b), 1), 5 | R.choice((DITHER, DITHER, 0, 0x100 | DITHER)), R.choice((20, 21, 22, 40)), ret=R.choice((0, FAIL)), kind=kind())
    for a, b in ((2, 2), (4, 4), (6, 2), (2, 6), (17, 9), (3, 3), (3, 2), (2, 3)):
        for k in range(4):
            box((a, b, 1), (a >> 1, b >> 1, 1), 5 | DITHER, kind=k + 1)
            box((a, b, 1), (a >> 1, b >> 1, 1), 5, ret=FAIL, kind=k)
    for fmt in FORMATS + NOFORMATS:
        for ret in (0, 1, FAIL, 0x7FFFFFFF, 0x80000000):
            box((4, 4, 1), (2, 2, 1), 5, fmt, ret=ret)
    for fmt in FORMATS:
        for a, b in ((1, 1), (1, 4), (4, 1), (2, 2), (3, 3), (2, 1), (1, 2)):
            box((a, b, 1), (max(a >> 1, 1), max(b >> 1, 1), 1), 5, fmt)
        box((4, 4, 1), (2, 2, 1), 5 | DITHER, fmt)
        box((4, 4, 1), (2, 2, 1), 5, fmt, fmt + 1)
        box((4, 4, 1), (2, 2, 1), 5, fmt, fmt - 1)
    for a, b in ((1, 1), (1, 6), (6, 1), (4, 6), (5, 5), (2, 2)):
        for refused in (1, 2, 3):
            box((a, b, 1), (max(a >> 1, 1), max(b >> 1, 1), 1), 5 | DITHER, refused=refused)
        for k in (3, 3, 3, 5, 2):
            box((a, b, 1), (max(a >> 1, 1), max(b >> 1, 1), 1), 5 | DITHER, kind=k)
    for k in range(120):
        a, b = R.choice((2, 4, 6, 8)), R.choice((1, 2, 4))
        box((a, b, 1), (a >> 1, max(b >> 1, 1), 1), 5 | DITHER, kind=R.choice((3, 3, 2, 5, 1)))
    for s, t in (((8, 8, 1), (4, 4, 1)), ((9, 9, 1), (4, 4, 1)), ((1, 1, 1), (1, 1, 1))):
        for q in range(3):
            for off in (-1, 1, 2):
                box(s, tuple(v + off * (p == q) & 0xFFFFFFFF for p, v in enumerate(t)))
        for d in (0, 2):
            box((s[0], s[1], d), t)
    for s, t in (((2, 4, 1), (2, 2, 1)), ((4, 2, 1), (2, 2, 1)), ((3, 4, 1), (3, 2, 1)), ((1, 4, 1), (0, 2, 1)), ((4, 1, 1), (2, 0, 1)), ((5, 4, 1), (1, 2, 1)),
                 ((4, 5, 1), (2, 1, 1)), ((2, 2, 1), (1, 2, 1)), ((2, 2, 1), (2, 1, 1))):
        box(s, t)
        box(s, t, 5, ret=FAIL)
    for f in (0, 1, 2, 3, 4, 6, 0x50, 0x500, 0x105, 0xFFFFFF05, 0x10005, 0x70005, 0x80105):
        box((4, 4, 1), (2, 2, 1), f)
    # rows of 16 w bytes where 16 w or 32 w is over 2^32, or a row too big: what is asked of new
    for w, t in ((0x10000002, 0x8000001), (0x8000002, 0x4000001), (0x800, 0x400)):
        for hh in (1, 2):
            for refused in (1, 2):
                box((w, hh, 1), (t, 1, 1), 5 | DITHER, refused=refused)

    # ---- Blt: every way answering ----
    WAYING = {**jump(0x4A3FE8, sym["c_create"]), **jump(0x49FE3D, sym["c_convert"])}
    for va in WAYS:
        WAYING.update(jump(va, sym["c_%x" % va]))

    def run(filt, made=(TARGET, SOURCE), conv=0, ways=(FAIL,) * 10):
        d = {**state(answers=(0, *made, conv, *ways)), **WAYING, **VTABLES, TARGET: i(VT), SOURCE: i(VS)}
        put(d, BLT, W(0x11111111, 0x22222222, 0x33333333))
        put(d, TSIDE, W(*junk_words[:19]))
        put(d, SSIDE, W(*junk_words[19:38]))
        add(RUN, "@%x,%x,%x,%x" % (BLT, TSIDE, SSIDE, filt & 0xFFFFFFFF), d)

    for first in range(11):
        for ok in (0, 1, 0x7FFFFFFF):
            for bad in (FAIL, NOMEM, 0x80000000, 0xFFFFFFFF):
                if ok and bad != FAIL: continue
                run(R.choice((1, 2, 5, 0x80004, 0x70003)), ways=tuple(bad if k < first else ok if k == first else R.choice((0, FAIL)) for k in range(10)))
    for f in (0, 1, 2, 3, 4, 5, 6, 7, 0xFFFF, 0x10000, 0x10001, 0x20005, 0x40005, 0x80000, 0x80001, 0xF0005, 0x100001, 0x100000, 0xFFF00001, 0x80000001, 0x101, 0x105,
              0x8005, 0x200005, 0x10000005, 0x1000001):
        run(f, ways=(0,) + (FAIL,) * 9)
        run(f)
    for made in ((0, SOURCE), (TARGET, 0), (0, 0)):
        for f in (3, 0x80003):
            run(f, made)
    for conv in (1, 0x7FFFFFFF, FAIL, NOMEM, 0x80000000, 0xFFFFFFFF):
        run(3, conv=conv, ways=(FAIL, 0) + (FAIL,) * 8)
        run(3, conv=conv)

    # ---- whole blts: retail's codecs on small pictures, every way of the module's the port's ----
    MINE = (COPY, CONVERT, NONE_, POINT, BOX, CALLER, CHOOSE, C_BOX, MMX)

    def side(va, fmt, size, pitch, pix, box=None, key=0):
        w, h_, d_ = size
        box = box or (0, 0, w, h_, 0, d_)
        return mem((va, W(pix, fmt, pitch, pitch * h_, 0, 0, w, h_, 0, d_, *box, R.getrandbits(1), key, 0)))

    def whole(filt, sf, tf, s, t, sbox=None, tbox=None, key=0, pointers=(0x49BFD7, 0x49C00F), st=-1, mmx=1):
        bs, bt = (3 if sf == 20 else 4), (3 if tf == 20 else 4)
        sp, tp = bs * s[0] + R.randrange(4), bt * t[0] + R.randrange(4)
        assert sp * s[1] * s[2] < 0x1C00 and tp * t[1] * t[2] < 0x1C00
        d = {H: SEED, **side(TSIDE, tf, t, tp, PIX2, tbox), **side(SSIDE, sf, s, sp, PIX, sbox, key), **pixels(PIX, sp * s[1] * s[2] + 24, R.choice((0, 0, 1))),
             **pixels(PIX2, tp * t[1] * t[2] + 8, 0), BOXES: i(pointers[0]), BOXES + 4: i(pointers[1]), MMX_STATE: i(st),
             **cpu((0, 1, 0x756E6547, 0x6C65746E, 0x49656E69), leaf1(mmx))}
        put(d, BLT, W(0x11111111, 0x22222222, 0x33333333))
        P.through(RUN, RUN, "@%x,%x,%x,%x" % (BLT, TSIDE, SSIDE, filt), MINE, d)

    sizes = lambda: (R.randrange(1, 9), R.randrange(1, 7), 1)
    for sf in (20, 21):
        for tf in (20, 21):
            for s in ((1, 1, 1), (4, 4, 1), (5, 3, 1), (8, 6, 1), (3, 2, 2)):
                whole(R.choice((1, 2, 5, 0x80005)), sf, tf, s, s)
            whole(2, sf, tf, (4, 4, 1), (4, 4, 1), key=R.choice((0xFF000000, 0x00FF00FF)))
            for f in (1, 2, 3, 4, 5, 0x80001, 0x80002, 0x80004, 0x80005):
                s = sizes()
                t = sizes() if f & 7 != 5 else (max(s[0] >> 1, 1), max(s[1] >> 1, 1), 1)
                whole(f, sf, tf, s, t)
    for w, h_ in ((2, 2), (4, 4), (8, 2), (6, 4), (5, 5), (12, 6), (16, 4), (1, 4), (4, 1), (9, 7), (10, 3)):
        for mmx in (0, 1):
            whole(5, 21, 21, (w, h_, 1), (max(w >> 1, 1), max(h_ >> 1, 1), 1), mmx=mmx)
        whole(5, 21, 21, (w, h_, 1), (max(w >> 1, 1), max(h_ >> 1, 1), 1), pointers=(0x49BEC1, 0x49BEC1), st=1)
        whole(5, 20, 20, (w, h_, 1), (max(w >> 1, 1), max(h_ >> 1, 1), 1))
    for f in (1, 2, 3, 4, 5):
        whole(f, 21, 21, (8, 6, 1), (8, 6, 1), sbox=(1, 1, 5, 5, 0, 1), tbox=(2, 1, 6, 5, 0, 1))
        whole(f, 21, 20, (8, 8, 1), (8, 8, 1), sbox=(0, 0, 8, 8, 0, 1), tbox=(2, 2, 6, 6, 0, 1))
    return P
