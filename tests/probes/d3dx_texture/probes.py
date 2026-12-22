"""d3dx_texture's probes: formats and their distances (every pair of the table's rows), the nearest format on a made-up card, the requirements over caps
and sizes of every kind, the lock of surfaces of every kind, copies between surfaces, the mip filters, and textures from made-up images and from
image files, on a made-up device whose textures and surfaces have memory behind them (system.c). Callees are stood in for where what they are handed
is the point, and run as retail's where the whole path is.

Left out, because retail reads what no call wrote (its own stack): a GetDesc, GetLevelDesc, GetDeviceCaps or GetDisplayMode that fails without
writing (system.c's always write), a GetDirect3D or GetDevice that writes no object. A size above 0x80000000 on a card that wants powers of two
never ends in retail: the caps here clamp it first."""
import os, struct

import checks
from probelib import *

ROOM = 0x9C4E140 + 17068                                   # the second and third save slot of save.dat's image
DEV, D3D, SWAP = ROOM, ROOM + 0x20, ROOM + 0x30
VT_DEV, VT_D3D, VT_TEX, VT_SURF, VT_CUBE, VT_SWAP = (ROOM + o for o in (0x100, 0x180, 0x1C0, 0x200, 0x240, 0x3F0))
OBJS, MEM, HEAP, ROOM_END = ROOM + 0x400, ROOM + 0x1000, ROOM + 0x3000, ROOM + 0x8000
# pre-built objects of a probe's own lie below what the system hands out
OWN_OBJ, OWN_MEM = ROOM + 0x400, ROOM + 0x1000
SYS_OBJ, SYS_MEM = ROOM + 0xA00, ROOM + 0x2000
PAL, PALOUT = AR, AR + 0x400                               # 1024 bytes each
FILE = ROOM + 0x2C00                                       # an image file
ROW, ENTRY, TEMPLATE = 0x4D7078, 0x24, 0x533510
UNKNOWN_ROW, KINDS = 0x4D7050, 0x4D7688
DESC_F, DESC_W, DESC_H, DESC_D = 57, 58, 59, 60
F = "count fail with_ stray accept seed limit objs mem news newfail blocks scount sfail swith top nswap txcount near levels1 stype sdither".split()

FORMAT, DISTANCE, NEAREST, PNG, LSFM, REQ, CHECK, CREATE = 0x493302, 0x493326, 0x49339B, 0x49347D, 0x4934AE, 0x493660, 0x49398A, 0x4939B2
LSFS, FILTER, WHOLE, FROMFILE, LOCK, UNLOCK, DTOR = 0x493A18, 0x493C44, 0x493F28, 0x49459B, 0x49EC98, 0x49EC0E, 0x49EC93
LOAD, LVFM, LVFV, BLT, MUTE, JPG, PNGR, IMGDTOR = 0x49B164, 0x49358D, 0x493BBE, 0x49EAF4, 0x494CD2, 0x499E70, 0x49A85D, 0x4996A3
INVALID, FAILED, NOMEM, NOTAVAIL = 0x8876086C, 0x80004005, 0x8007000E, 0x8876086A
BAD = (0x80004005, 0x8876086C, 0x80000000, 0xFFFFFFFF, 0x8007000E)
GOOD = (0, 1, 0x7FFFFFFF)
fourcc = lambda s: struct.unpack("<I", s.encode())[0]
DXT = [fourcc("DXT%d" % k) for k in range(1, 6)]
YUV = [fourcc("YUY2"), fourcc("UYVY")]
PNG16 = [fourcc(" L16"), fourcc("AL16"), fourcc(" R16"), fourcc("AR16")]
NONE = 0xFFFFFFFF
W16 = lambda *v: b"".join(struct.pack("<H", x & 0xffff) for x in v)


def make(build):
    P = Probes(12)
    R, add = P.random, P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build, ROOM=ROOM)
    sym = system.sym
    exe = checks.Exe()
    rows = [(ROW + ENTRY * k, struct.unpack("<9I", exe.read(ROW + ENTRY * k, ENTRY))) for k in range(43)]
    FORMATS = [r[1][0] for r in rows]
    by_format = {r[1][0]: r[0] for r in rows}

    CODE = dict(system.pokes)
    HEAPED = {**jump(0x4C2132, sym["c_new"]), **jump(0x4C20EC, sym["c_delete"])}
    STAND = dict(mute=(MUTE, "c_mute"), load=(LOAD, "c_load"), lsfm=(LSFM, "c_lsfm"), lvfm=(LVFM, "c_lvfm"), lsfs=(LSFS, "c_lsfs"), lvfv=(LVFV, "c_lvfv"),
                 filter=(FILTER, "c_filter"), blt=(BLT, "c_blt"), lock=(LOCK, "c_lock"), unlock=(UNLOCK, "c_unlock"), near=(NEAREST, "c_near"),
                 req=(REQ, "c_req"), whole=(WHOLE, "c_whole"), jpg=(JPG, "c_noread"), png=(PNGR, "c_noread"))

    def stand(*names):
        d = {}
        for n in names:
            va, s = STAND[n]
            d.update(jump(va, sym[s]))
        return d

    VT = mem((VT_DEV, W(0, sym["f_AddRef"], sym["f_Release"])), (VT_DEV + 0x18, W(sym["f_GetDirect3D"], sym["f_GetDeviceCaps"], sym["f_GetDisplayMode"])),
             (VT_DEV + 0x50, W(sym["f_CreateTexture"], sym["f_CreateVolumeTexture"], sym["f_CreateCubeTexture"])),
             (VT_DEV + 0x6C, W(sym["f_CreateImageSurface"], sym["f_CopyRects"], sym["f_UpdateTexture"])),
             (VT_D3D, W(0, sym["f_AddRef"], sym["f_Release"])), (VT_D3D + 0x28, W(sym["f_CheckDeviceFormat"])),
             (VT_SWAP, W(0, sym["f_AddRef"], sym["f_Release"])),
             (VT_SURF, W(0, sym["f_AddRef"], sym["f_Release"], sym["f_GetDevice"])), (VT_SURF + 0x1C, W(sym["f_GetContainer"], sym["f_GetDesc"], sym["f_LockRect"], sym["f_UnlockRect"])),
             (DEV, W(VT_DEV, 10)), (D3D, W(VT_D3D, 20)), (SWAP, W(VT_SWAP, 30)))
    for vt, level in ((VT_TEX, "f_FlatLevel"), (VT_CUBE, "f_CubeLevel")):
        put(VT, vt, W(0, sym["f_AddRef"], sym["f_Release"]))
        put(VT, vt + 0x28, W(sym["f_GetType"]))
        put(VT, vt + 0x34, W(sym["f_GetLevelCount"], sym["f_GetLevelDesc"], sym[level]))

    CAPS = {15: 0x1C000 | 0x2 * 0, 22: 4096, 23: 4096, 24: 256, 26: 4096}

    def caps(**k):
        """D3DCAPS8 by dword: TextureCaps 15, MaxTextureWidth 22, Height 23, MaxVolumeExtent 24, MaxTextureAspectRatio 26"""
        c = [0xCA000000 + q for q in range(53)]
        v = dict(CAPS)
        v.update({int(n[1:]): x for n, x in k.items()})
        for q, x in v.items():
            c[q] = x
        return mem((FDATA, W(*c)))

    def world(cap=None, mode=(800, 600, 60, 22), accepted=(), desc=(0, 0, 0, 0), own=False, stubs=("mute",), heap=True, **k):
        v = {n: 0 for n in F}
        v.update(limit=64, objs=SYS_OBJ if own else OBJS, mem=SYS_MEM if own else MEM, top=HEAP)
        assert not set(k) - set(v), k
        v.update(k)
        d = {**CODE, **VT, H: SEED, **(HEAPED if heap else {}), **stand(*stubs), **(caps() if cap is None else cap)}
        put(d, FS, W(*[v[n] for n in F]))
        put(d, FDATA + 4 * 53, W(*mode, *desc))
        put(d, FDATA + 4 * 64, W(*accepted, 0))
        return d

    def probe(va, args, *pokes):
        d = {}
        for p in pokes:
            d.update(p)
        add(va, args, d)

    def through(own, va, args, *pokes):
        d = {}
        for p in pokes:
            d.update(p)
        P.through(own, va, args, [own], d)

    line = lambda *v: ",".join(map(i, v)) if v else "-"
    junk = lambda n: W(*[R.getrandbits(32) for q in range(n)])
    some = lambda seq, k: [R.choice(seq) for q in range(k)]

    def desc_of(fmt=21, kind=0, bits=32, ch=(0, 8, 8, 8, 8), may=1):
        return W(fmt, kind, bits, *ch, may)

    # ---- the table of formats ----
    for f in FORMATS + [0, 1, 2, 19, 32, 33, 35, 36, 49, 53, 66, 68, 72, 74, 76, 78, 81, 100, 0x31545843, 0x36545844, NONE, 0x80000000, fourcc("XXXX")]:
        probe(FORMAT, line(f), mem((TEMPLATE, W(ROW + 43 * ENTRY))))
    for f in [20, 21, 41, DXT[0], fourcc("AR16"), 0, 999]:
        for end in (0, ROW - 4, ROW, ROW + 1, ROW + ENTRY, ROW + 2 * ENTRY, ROW + ENTRY * 2 + 1, ROW + ENTRY * 10, ROW + ENTRY * 41, ROW + ENTRY * 43):
            probe(FORMAT, line(f), mem((TEMPLATE, W(end))))
    for k in (0, 1, 21, 42):
        probe(FORMAT, line(21), mem((ROW + ENTRY * k, W(21))))           # the first row that says so
        probe(FORMAT, line(77777), mem((ROW + ENTRY * k, W(77777))))

    # ---- the distance ----
    def dist(wanted, row, *pokes):
        probe(DISTANCE, "@%x,$%x" % (wanted, row), *pokes)

    all_rows = [r[0] for r in rows] + [UNKNOWN_ROW]
    for a in all_rows:
        for b in all_rows[::1 if a in (by_format[20], by_format[21], by_format[41], by_format[fourcc("DXT3")], by_format[50], UNKNOWN_ROW) else 5]:
            dist(a, b)
    BITS = (0, 0, 1, 2, 4, 5, 6, 8, 10, 16, 24, 32, 255, 0x10000, 0x01000000, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF)
    for q in range(500):
        ch = lambda: tuple(R.choice(BITS[:12] if q % 4 else BITS) for c in range(5))
        a, b = desc_of(R.getrandbits(32), R.randrange(5), R.randrange(65), ch()), desc_of(R.getrandbits(32), R.randrange(5), R.randrange(65), ch())
        dist(S1, S2, mem((S1, a), (S2, b)), mem((KINDS, W(*[R.choice((1, 1, 1, 0, 2)) for c in range(25)]))) if q % 3 == 0 else {})
    for k in range(5):
        for n in (0, 1, 2):
            ch = [0] * 5
            ch[k] = 8
            for other in (0, 4, 8, 16):
                oc = [0] * 5
                oc[k] = other
                dist(S1, S2, mem((S1, desc_of(ch=ch)), (S2, desc_of(ch=oc))))
                oc[(k + 1 + n) % 5] = 3
                dist(S1, S2, mem((S1, desc_of(ch=ch)), (S2, desc_of(ch=oc))))

    # ---- the nearest format ----
    def nearest(device, usage, rtype, wanted, *pokes, **w):
        probe(NEAREST, line(device, usage, rtype, wanted), world(**w), *pokes)

    for q, f in enumerate(FORMATS + [0]):
        a = by_format.get(f, UNKNOWN_ROW)
        nearest(0, 0, 3, a)
        nearest(DEV, R.choice((0, 1, 2, 0x200)), R.choice((3, 4, 5)), a, mode=(1, 2, 3, R.choice((20, 21, 22, 23))), cap=caps(c0=q, c1=100 + q))
        for acc in (2, 3, 7):
            nearest(DEV, 0, 3, a, accept=acc, seed=R.getrandbits(32))
        nearest(DEV, 1, 3, a, accept=1, accepted=R.sample(FORMATS, R.randrange(1, 9)))
    for q in range(400):
        ch = tuple(R.choice((0, 0, 1, 2, 4, 5, 6, 8, 10, 16)) for c in range(5))
        nearest(R.choice((0, DEV)), 0, 3, S1, mem((S1, desc_of(R.choice(FORMATS + [0, 0, 0]), R.randrange(5), 32, ch))),
                accept=R.choice((0, 2, 2, 5, 16)), seed=R.getrandbits(32))
    for k in range(1, 50):
        nearest(DEV, 0, 3, by_format[DXT[2]], fail=k, with_=R.choice(BAD + GOOD[1:]))
    for k in range(1, 5):
        for r in BAD[:2] + GOOD[1:]:
            nearest(DEV, 0, 3, by_format[20], fail=k, with_=r, accept=1, accepted=(21, 22))
    nearest(DEV, 0, 3, by_format[20], accept=1, accepted=())              # none
    nearest(DEV, 0, 3, by_format[21], accept=1, accepted=(fourcc("DXT1"),))
    # ties: rows made equally near, their bits and their places
    for bits in ((16, 16), (16, 32), (32, 16), (24, 24), (0, 0), (0xFFFFFFFF, 1), (1, 0xFFFFFFFF), (0x80000000, 1)):
        for pokes in ({}, mem((TEMPLATE, W(ROW + 3 * ENTRY)))):
            table = {}
            for k, b in enumerate(bits + (bits[0],)):
                put(table, ROW + ENTRY * k, desc_of(100 + k, 0, b, (0, 8, 8, 8, 8), 1))
            for device in (0, DEV):
                nearest(device, 0, 3, S1, mem((S1, desc_of(5, 0, 32, (0, 4, 8, 8, 8)))), table, mem((TEMPLATE, W(ROW + 3 * ENTRY))))
    for may in (0, 1, 2):
        table = {}
        for k in range(4):
            put(table, ROW + ENTRY * k, desc_of(100 + k, 0, 32, (0, 8, 8, 8, 8), may if k < 2 else 1))
        for f in (100, 101, 103, 5, 0):
            nearest(0, 0, 3, S1, mem((S1, desc_of(f, 0, 32, (0, 8, 8, 8, 8))), (TEMPLATE, W(ROW + 4 * ENTRY))), table)
    for first in (0, 100):
        table = put({}, ROW, desc_of(first, 0, 32, (0, 8, 8, 8, 8), 1))
        nearest(0, 0, 3, S1, mem((S1, desc_of(0, 0, 32, (0, 8, 8, 8, 8))), (TEMPLATE, W(ROW + ENTRY))), table)
    # a distance of all ones but one still wins over the unknown row, whatever the bits; a row of format 0 is skipped before the card is asked
    for bits in (1, 32, 33, 64):
        table = put({}, ROW, desc_of(100, 0, bits, (0xFFFFFFFF, 8, 8, 8, 8), 1))
        nearest(0, 0, 3, S1, mem((S1, desc_of(5, 0, 32, (1, 8, 8, 8, 8))), (TEMPLATE, W(ROW + ENTRY))), table)
    for wanted in (0, 5, 100):
        table = {}
        put(table, ROW, desc_of(0, 0, 32, (0, 8, 8, 8, 8), 1))
        put(table, ROW + ENTRY, desc_of(100, 0, 32, (0, 10, 10, 10, 10), 1))
        for device in (0, DEV):
            nearest(device, 0, 3, S1, mem((S1, desc_of(wanted, 0, 32, (0, 8, 8, 8, 8))), (TEMPLATE, W(ROW + 2 * ENTRY))), table)
    for end in (ROW, ROW + ENTRY, ROW - 8):
        for device in (0, DEV):
            nearest(device, 0, 3, by_format[21], mem((TEMPLATE, W(end))))
    # the device's answers are read where they were asked
    nearest(DEV, 0x200, 5, by_format[22], mode=(9, 8, 7, 6), cap=caps(c0=3, c1=4), accept=1, accepted=(23,))

    # ---- the four PNG codes ----
    for f in PNG16 + [v + d for v in PNG16 for d in (-1, 1)] + FORMATS + [0, NONE]:
        probe(PNG, line(f), {H: SEED})

    # ---- requirements ----
    SIZES = (NONE, 0, 1, 2, 3, 4, 5, 7, 8, 15, 16, 17, 31, 63, 100, 255, 256, 257, 511, 640, 1023, 1024, 4095, 4096, 4097, 0x10000, 0x10001, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFE)
    OUT = S2

    def req(w, h, d, mips, fmt, pool, rtype, usage=0, device=DEV, cap=None, near=21, stubs=("mute", "near"), ptr=None, **kw):
        """sizes: a value, or None for a null pointer; ptr: which dword each pointer names (aliasing)"""
        vals = [w, h, d, mips, fmt]
        ptr = ptr or (0, 1, 2, 3, 4)
        a = [0 if vals[k] is None else OUT + 4 * ptr[k] for k in range(5)]
        words = [0xBB000000 + k for k in range(8)]
        for k in (4, 3, 2, 1, 0):
            if vals[k] is not None:
                words[ptr[k]] = vals[k]
        probe(REQ, "$%x," % (usage & NONE) + line(device, *a, pool, rtype), world(cap=cap, near=near, stubs=stubs, **kw), mem((OUT, W(*words))))

    POW = (0, 2, 0x20000, 0x40000, 0x60002)
    MIP = (0, 0x4000, 0x8000, 0x10000, 0x1C000)

    def rcaps(textures=None, **k):
        c = dict(c15=(textures if textures is not None else R.choice(MIP) | R.choice(POW) | R.choice((0, 0x20)) | R.choice((0, 0x100))),
                 c22=R.choice((1, 8, 64, 256, 1024, 4096, 0x80000000)), c23=R.choice((1, 8, 64, 256, 2048, 4096, 0x80000000)),
                 c24=R.choice((1, 8, 64, 512, 0x80000000)), c26=R.choice((0, 1, 2, 8, 4096, 0x10000)))
        c.update(k)
        return caps(**c)

    for device in (0, DEV):
        for usage in (0, 1, 2, 3, 4, 8, 9, 0x10, 0x20, 0x100, 0x200, 0x20B, 0x400, 0x80000000, NONE, 0xFFFFFFFE):
            req(8, 8, 1, 1, 21, 0, 3, usage, device)
    for pool in (0, 1, 2, 3, 4, 5, 0x80000000, NONE):
        for f in (0, 21, 99, DXT[0]):
            for near in (21, 0, DXT[1]):
                req(8, 8, 1, NONE, f, pool, 3, near=near)
    for rtype in (3, 4, 5, 6, 0):
        for w in (None, NONE, 0, 1, 5):
            for h in (None, NONE, 0, 1, 7):
                req(w, h, R.choice((None, NONE, 0, 1, 3)), R.choice((None, NONE, 0, 1, 2)), R.choice((None, 21)), R.choice((0, 3)), rtype, cap=rcaps())
    for d in (None, NONE, 0, 1, 2, 3, 100, 257):
        for rtype in (3, 4):
            req(8, 8, d, None, None, 0, rtype, cap=rcaps(0x1C000))
            req(8, 8, d, NONE, 21, 1, rtype, cap=rcaps(0x1C000 | 0x60002))
    for mips in (None, NONE, 0, 1, 2, 3, 4, 5, 9, 10, 11, 12, 100, 0x80000000):
        for w, h, d in ((256, 4, 1), (4, 256, 1), (2, 2, 256), (1, 1, 1), (640, 480, 1), (0, 0, 1)):
            for rtype in (3, 4):
                req(w, h, d, mips, 21, R.choice((0, 1, 3)), rtype, cap=caps(c15=0x1C000, c22=1024, c23=1024, c24=1024))
    req(0, 0, 0, NONE, 21, 0, 3, cap=caps(c22=0, c23=0, c26=0))           # nothing left
    req(8, 8, 8, NONE, 21, 0, 4, cap=caps(c24=0))
    for q in range(900):
        rtype = R.choice((3, 3, 3, 4, 5))
        pick = lambda: R.choice((R.choice(SIZES), R.randrange(1, 4100), 1 << R.randrange(13), (1 << R.randrange(1, 13)) + R.choice((-1, 1))))
        cap = rcaps()
        deep = pick()
        if deep > 0x80000000 and deep != NONE:           # the depth is clamped for volumes only: retail would never end
            deep = 0x80000000
        req(pick(), pick(), deep, R.choice((NONE, 0, 1, 2, 20, None)), R.choice((21, 20, 22, 41, DXT[0], DXT[4], 0)), R.choice((0, 0, 1, 2, 3)), rtype,
            R.choice((0, 0, 0x200, 1)), cap=cap, near=R.choice((21, 20, DXT[0], DXT[2], DXT[4], fourcc("DXT6"), fourcc("DXT0"), YUV[0])))
    for f in DXT + [fourcc("DXT0"), fourcc("DXT6"), fourcc("DXS1"), 0x31545744, 0x31555844, 0x32545845] + YUV:
        for pool in (0, 3):
            for w, h in ((1, 1), (5, 6), (4, 8), (13, 2), (0, 0)):
                req(w, h, None, NONE, f, pool, 3, near=f, cap=caps(c15=0x1C000))
    # each cap bit alone, against each type, with sizes that are no powers of two
    for bit in (2, 0x20, 0x100, 0x4000, 0x8000, 0x10000, 0x20000, 0x40000):
        for tex in (bit, bit | 0x1C000, 0x1C000 & ~bit, 0x7C122 & ~bit, 0x7C122):
            for rtype in (3, 4, 5, 6):
                req(12, 20, 3, NONE, 21, 0, rtype, cap=caps(c15=tex, c26=2))
    for w, h, d in ((8, 8, 3), (8, 6, 1), (6, 8, 1), (8, 8, 1), (7, 7, 7)):
        for rtype in (3, 4, 5):
            req(w, h, d, NONE, 21, 0, rtype, cap=caps(c15=0x1C100))
    for aspect in (0, 1, 2, 3, 8, 0x10000, 0x80000000, NONE):
        for w, h in ((64, 1), (1, 64), (64, 8), (8, 64), (100, 100), (0x10000, 3), (3, 0x10000), (17, 2)):
            req(w, h, None, NONE, 21, 0, 3, cap=caps(c26=aspect, c15=0x4000))
            req(w, h, None, NONE, 21, 0, 3, cap=caps(c26=aspect, c15=0x4020))
    # the pointers: one dword under several names shows the order of reading and writing
    for ptr in ((0, 0, 0, 0, 0), (0, 0, 1, 2, 3), (0, 1, 0, 2, 3), (0, 1, 2, 0, 3), (0, 1, 2, 3, 0), (1, 0, 0, 2, 3), (0, 1, 1, 2, 3), (0, 1, 2, 2, 3), (0, 1, 2, 3, 3),
                (0, 1, 2, 3, 1), (0, 1, 2, 3, 2), (2, 1, 0, 0, 0), (3, 3, 2, 1, 0)):
        for rtype, tex in ((3, 0x1C000), (4, 0x1C000 | 0x40000), (5, 0x1C000 | 0x20000)):
            for pool in (0, 3):
                req(12, 40, 6, NONE, 21, pool, rtype, cap=caps(c15=tex), ptr=ptr)
                req(NONE, 5, 3, 2, DXT[0], pool, rtype, cap=caps(c15=tex), ptr=ptr, near=DXT[1])
    for k in (1,):
        for r in BAD[:2]:
            req(12, 20, 1, NONE, 21, 0, 3, cap=caps(c15=0x1C000), fail=k, with_=r)
    for q in range(60):                                    # the real search for a format
        req(R.choice((3, 16, NONE)), R.choice((5, 8, NONE)), None, NONE, R.choice(FORMATS + [0]), R.choice((0, 1, 2)), R.choice((3, 4, 5)), stubs=("mute",),
            accept=R.choice((0, 2, 5)), seed=R.getrandbits(32))

    # ---- D3DXCheckTextureRequirements, D3DXCreateTexture: what they hand on ----
    for q in range(40):
        a = [R.choice((0, DEV)) if q % 8 == 0 else DEV, R.choice((0, S2)), R.choice((0, S2 + 4)), R.choice((0, S2 + 8)), R.choice((0, 1, 0x200, NONE, 0x400)), R.choice((0, S2 + 12)), R.randrange(5)]
        put_ = mem((S2, W(33, 17, NONE, 20)))
        probe(CHECK, line(*a), world(stubs=("mute", "req"), sfail=R.choice((0, 0, 1)), swith=R.choice(BAD + GOOD)), put_,
              mem((FDATA + 4 * 196, W(R.choice((0, 7)), R.choice((0, 9)), 0, R.choice((0, 3)), R.choice((0, 23))))))
        probe(CHECK, line(*a), world(stubs=("mute", "near"), near=R.choice((21, 0))), put_)
    for device in (0, DEV):
        for out in (0, S3):
            for usage in (0, 1, 0x200, NONE, 0xFFFFFFFE):
                probe(CREATE, line(device, 8, 6, 0, usage, 21, 1, out), world(stubs=("mute", "req")), mem((S3, W(0x33333333))),
                      mem((FDATA + 4 * 196, W(16, 12, 0, 2, 22))))
    for r in BAD + GOOD:
        probe(CREATE, line(DEV, 8, 6, 2, 0, 21, 0, S3), world(stubs=("mute", "req"), sfail=1, swith=r), mem((S3, W(0x33333333))), mem((FDATA + 4 * 196, W(4, 4, 0, 1, 21))))
        probe(CREATE, line(DEV, 8, 6, 2, 0, 21, 0, S3), world(stubs=("mute", "req"), fail=1, with_=r), mem((S3, W(0x33333333))), mem((FDATA + 4 * 196, W(4, 4, 0, 1, 21))))
        probe(CREATE, line(DEV, 8, 6, 2, 0, 21, 0, S3), world(stubs=("mute", "req"), fail=1, with_=r, stray=1), mem((S3, W(0x33333333))), mem((FDATA + 4 * 196, W(4, 4, 0, 1, 21))))
    for q in range(20):
        probe(CREATE, line(DEV, R.choice((NONE, 0, 5, 16)), R.choice((NONE, 3, 8)), R.choice((NONE, 0, 1, 3)), R.choice((0, 1)), R.choice((21, 20, DXT[0], 0)), R.randrange(4), S3),
              world(stubs=("mute", "near"), near=R.choice((21, 23, 0))), mem((S3, W(0x33333333))))

    # ---- surfaces of a probe's own ----
    SURF, SURF2, OLD, OLD2, TEX = (OWN_OBJ + o for o in (0, 0x40, 0x80, 0xC0, 0x100))
    LOCKOBJ, SIDE, RECT, RECT2 = S4, S5, S3, S3 + 0x40

    def bpp(f):
        return 3 if f == 20 else 4 if f in (21, 22) or 31 <= f < 35 or 62 <= f < 68 else 1 if f in (27, 28, 41, 50, 52) else 2

    def shape(fmt, w, h):
        """pitch and size of a surface's memory, as the made-up device would give it"""
        if fmt & 0xFFFFFF == 0x545844:
            pitch = (w + 3 >> 2) * (8 if fmt >> 24 == ord("1") else 16) + 8
            return pitch, pitch * max((h + 3) >> 2, 1)
        pitch = w * bpp(fmt) + 8
        return pitch, pitch * max(h, 1)

    def surf(at, fmt=21, w=8, h=8, usage=0, pool=1, cont=0, tex=0, internal=0, mem_at=OWN_MEM, rtype=1):
        pitch, size = shape(fmt, w, h)
        assert size <= 0x800, (fmt, w, h)
        return mem((at, W(VT_SURF, 1, cont, tex, internal, fmt, rtype, usage, pool, w, h, mem_at, pitch, size)))

    OLDS = {**surf(OLD, 21, 2, 2, mem_at=OWN_MEM + 0x800), **surf(OLD2, 23, 3, 2, mem_at=OWN_MEM + 0x880)}

    def texture_of(at, levels, type_=3):
        return mem((at, W(VT_TEX, 1, type_, levels, 1)))

    def prev(flags=0, surface=0, staging=0, device=0):
        return mem((LOCKOBJ, W(flags, surface, staging, device)))

    # ---- the lock's destructor and Unlock ----
    for flags in (0, 1, 2, 3, 0x10000, 0x10001, 0xFFFFFFFE, NONE):
        for s in (0, OLD):
            for st in (0, OLD2):
                for d in (0, DEV):
                    for va in (UNLOCK, DTOR):
                        probe(va, "@%x,-" % LOCKOBJ, world(own=True), OLDS, prev(flags, s, st, d))
    for k in range(1, 6):
        for r in (BAD[0], 1):
            probe(UNLOCK, "@%x,-" % LOCKOBJ, world(own=True, fail=k, with_=r), OLDS, prev(0, OLD, OLD2, DEV))

    # ---- Lock ----
    LFLAGS = (0, 1, 0x10000, 0x20000, 0x10001, 0x20001, 0x30000, 2, 0xFFFEFFFF, 0xFFFDFFFE, 0x40000, 0x8000)

    def lock(rect=None, flags=0, palette=0, key=0, old=None, surface=None, extra=None, **kw):
        """rect: (l, t, r, b) or None; surface: keyword arguments of surf()"""
        sk = dict(surface or {})
        pokes = [world(own=True, **kw), OLDS, surf(SURF, **sk), old if old is not None else prev()]
        if rect is not None:
            pokes.append(mem((RECT, W(*rect))))
        pokes.append(mem((SIDE, junk(19))))
        probe(LOCK, "@%x,%x,%x,%x,%x,%x,%x" % (LOCKOBJ, SIDE, SURF, palette, RECT if rect is not None else 0, key, flags), *pokes, extra or {})

    def edges(n):
        return [0, 1, 2, 3, 4, 5, max(n - 4, 0), max(n - 3, 0), max(n - 2, 0), max(n - 1, 0), n, n + 1, n + 3, NONE, NONE - 3, 0x80000000, 0x7FFFFFFF]

    def a_rect(w, h):
        l, t = R.randrange(w + 1), R.randrange(h + 1)
        l, t = R.choice((l, 0, l & ~3)), R.choice((t, 0, t & ~3))
        return (l, t, R.choice((w, R.randrange(l, w + 1), l, min(w, (l + 4) & ~3))), R.choice((h, R.randrange(t, h + 1), t, min(h, (t + 4) & ~3))))

    SIZES_L = ((8, 8), (12, 10), (16, 16), (6, 6), (5, 3), (1, 1), (4, 4), (7, 9))
    # each edge of the rectangle, at and past every bound
    for w, h in ((12, 10), (8, 8)):
        for q in range(4):
            for v in edges(w if q in (0, 2) else h):
                r = [1, 2, 7, 6]
                r[q] = v
                lock(tuple(r), R.choice((0, 1)), surface=dict(w=w, h=h))
    for r in ((0, 0, 0, 0), (12, 10, 12, 10), (13, 0, 13, 0), (0, 11, 0, 11), (3, 0, 2, 5), (0, 3, 5, 2), (NONE, 0, 5, 5), (0, NONE, 5, 5), (0, 0, NONE, 5), (0, 0, 5, NONE),
              (0x80000000, 0, 0x80000000, 1), (0, 0x80000000, 1, 0x80000000), (5, 0, 0x80000000, 1), (0, 0, 12, 10), (0, 0, 12, 9), (0, 0, 11, 10), (0, 1, 12, 10), (1, 0, 12, 10)):
        for flags in (0, 1):
            for pool in (0, 1):
                lock(r, flags, surface=dict(w=12, h=10, pool=pool))
    # who may be locked as it is
    conts, texes = (0, SWAP, 1), (0, TEX, TEX + 0x20)
    INTERNAL = (0, 0x04000000, 0x200, 0x04000200, 0xFBFFFFFF, 0xFFFFFFFF, 0x08000000, 0x02000000, 1)
    LOCKTEX = {**texture_of(TEX, 1), **texture_of(TEX + 0x20, 3)}
    for pool in (0, 1, 2):
        for usage in (0, 0x200, 0x1, 0x201):
            for flags in (0, 1, 0x10000, 0x20000):
                for tex in texes:
                    for rect in (None, (0, 0, 8, 8), (1, 1, 5, 5)):
                        lock(rect, flags, surface=dict(pool=pool, usage=usage, tex=tex, cont=R.choice(conts), internal=R.choice(INTERNAL)), extra=LOCKTEX)
    for cont in conts:
        for internal in INTERNAL:
            for flags in LFLAGS:
                lock(R.choice((None, (2, 2, 6, 6))), flags, surface=dict(pool=0, cont=cont, internal=internal, usage=R.choice((0, 1))), extra=LOCKTEX)
    for tex in texes:
        for flags in LFLAGS:
            for rect in (None, (0, 0, 8, 8), (0, 0, 4, 4)):
                lock(rect, flags, surface=dict(pool=0, usage=0x200, tex=tex), extra=LOCKTEX)
    # the blocks of the compressed and packed formats
    BLOCKY = DXT + YUV + [21, 23, 41, fourcc("DXT0"), fourcc("DXT6"), fourcc("DXS1"), fourcc("YUY3"), 999]
    for q in range(1400):
        fmt = R.choice(DXT + DXT + YUV + YUV + BLOCKY)
        w, h = R.choice(SIZES_L)
        if fmt in YUV and q % 3 == 0:
            w, h = R.choice(((5, 4), (7, 2), (9, 9), (6, 5)))
        rect = a_rect(w, h) if q % 9 else None
        pool = R.choice((0, 1, 1, 2))
        lock(rect, R.choice((0, 0, 1, 0x10000, 0x10001)), surface=dict(fmt=fmt, w=w, h=h, pool=pool, cont=R.choice((0, SWAP)), internal=R.choice((0, 0x04000000))))
    for fmt in DXT[::2] + YUV:
        for w, h in ((8, 8), (6, 6), (5, 5), (2, 2)):
            for rect in ((0, 0, w, h), (0, 0, w, h - 1), (0, 0, w - 1, h), (1, 0, w, h), (0, 1, w, h), (0, 0, min(w, 4), min(h, 4)), (0, 0, (w + 3) & ~3, h), (w // 2, h // 2, w, h)):
                if rect[2] <= w and rect[3] <= h and rect[0] <= rect[2] and rect[1] <= rect[3]:
                    for flags in (0, 0x10000):
                        lock(rect, flags, surface=dict(fmt=fmt, w=w, h=h))
    # the last lock goes first
    for q in range(80):
        lock(R.choice((None, (1, 1, 5, 5))), R.choice((0, 0x10000)), old=prev(R.choice((0, 1)), R.choice((0, OLD)), R.choice((0, OLD2)), R.choice((0, DEV))),
             surface=dict(pool=R.choice((0, 1))), palette=R.getrandbits(32), key=R.getrandbits(32))
    # every call failing
    for sk, flags, rect, extra in ((dict(pool=0, cont=0, internal=0), 0, (1, 1, 5, 5), {}), (dict(pool=0, cont=SWAP), 0, None, {}),
                                   (dict(pool=0, usage=0x200, tex=TEX), 0, None, LOCKTEX), (dict(), 0x10000, (1, 1, 5, 5), {}), (dict(), 0, (1, 1, 5, 5), {}), (dict(), 0, None, {})):
        for k in range(1, 9):
            for r in (BAD[0], BAD[1], 1):
                for stray in (0, 1):
                    lock(rect, flags, surface=sk, extra=extra, fail=k, with_=r, stray=stray, old=prev(0, OLD, OLD2, DEV))
    # a surface nobody can make a twin of
    for sk in (dict(fmt=21, w=8, h=8), dict(fmt=DXT[0], w=6, h=6)):
        lock(None, 0x10000, surface=sk, limit=4)
        lock((1, 1, 3, 3), 0x10000, surface=sk, limit=4)

    # ---- D3DXLoadSurfaceFromMemory: the two sides it makes ----
    IMAGE = FILE                                           # pixels in memory
    ODD = lambda: (R.getrandbits(32), R.getrandbits(32), R.getrandbits(32), R.getrandbits(32))

    def lsfm(surface=SURF, dpal=0, drect=None, memory=IMAGE, fmt=21, pitch=32, spal=0, rect=(0, 0, 4, 4), filt=1, key=0, stubs=("mute", "lock", "unlock", "blt"), side=None, **kw):
        pokes = [world(own=True, stubs=stubs, **kw), OLDS, surf(SURF, 21, 8, 8), mem((FDATA + 4 * 176, side or junk(19)))]
        if rect is not None:
            pokes.append(mem((RECT, W(*rect))))
        probe(LSFM, line(surface, dpal, RECT2 if drect else 0, memory, fmt, pitch, spal, RECT if rect is not None else 0, filt, key),
              *pokes, mem((RECT2, W(*(drect or (0, 0, 0, 0))))))

    for surface in (0, SURF):
        for memory in (0, IMAGE):
            for rect in (None, (1, 2, 3, 4)):
                for filt in (NONE, 1):
                    lsfm(surface=surface, memory=memory, rect=rect, filt=filt)
    for filt in (NONE, 0, 1, 2, 3, 4, 5, 6, 0x10001, 0x70005, 0x80000, 0x80004, 0xF0003, 0xFFFFFFFE):
        lsfm(filt=filt, key=R.getrandbits(32), dpal=R.getrandbits(32), drect=ODD(), spal=R.getrandbits(32), fmt=R.getrandbits(32), pitch=R.getrandbits(32), rect=ODD())
    for q in range(40):
        lsfm(memory=R.getrandbits(32) | 1, fmt=R.choice(FORMATS), pitch=R.getrandbits(32), rect=ODD(), filt=R.choice((1, 3, 0x80005)), key=R.getrandbits(32),
             spal=R.getrandbits(32), dpal=R.getrandbits(32), drect=ODD() if q % 2 else None)
    for r in BAD + GOOD:
        for k in (1, 2, 3, 4):
            lsfm(sfail=k, swith=r, stubs=("mute", "lock", "unlock", "blt"))
    for k in range(1, 6):
        lsfm(fail=k, with_=BAD[0], stubs=("mute", "blt"))
        lsfm(fail=k, with_=1, stubs=("mute", "blt"), rect=(0, 0, 4, 4), drect=(1, 1, 5, 5))
    # the source's dither is what lies in retail's frame (through a thunk that writes it there, so that both halves have the same)
    for value in (0, 1, 0x80000, 0x5342B8, NONE):
        for stubs in (("mute", "lock", "unlock", "blt"), ("mute", "blt")):
            through(LSFM, sym["c_slot"], line(SURF, 0, 0, IMAGE, 21, 32, 0, RECT, 3, 0), world(own=True, stubs=stubs, sdither=1), surf(SURF, 21, 8, 8),
                    mem((RECT, W(0, 0, 4, 4)), (FDATA + 4 * 202, W(LSFM, value)), (FDATA + 4 * 176, junk(19))))

    # the whole way, with retail's blitter on small pictures
    COLOURS = (20, 21, 22, 23, 24, 25, 26, 50, 51)

    def pixels(n, sort=0):
        return bytes(R.choice((0, 255, 128, R.randrange(256))) if sort else R.randrange(256) for q in range(n))

    def real_lsfm(dfmt, dw, dh, sfmt, sw, sh, filt, key=0, drect=None, srect=None, spal=False, dpal=False, jumps=True, **kw):
        pitch = sw * bpp(sfmt) + R.choice((0, 0, 4))
        pokes = [world(own=True, **kw), surf(SURF, dfmt, dw, dh), mem((IMAGE, pixels(min(pitch * sh, 0x300), 1))), mem((RECT, W(*(srect or (0, 0, sw, sh)))))]
        if drect:
            pokes.append(mem((RECT2, W(*drect))))
        if spal or dpal:
            pokes.append(mem((PAL, pixels(1024, 1)), (PALOUT, pixels(1024, 1))))
        args = line(SURF, PALOUT if dpal else 0, RECT2 if drect else 0, IMAGE, sfmt, pitch, PAL if spal else 0, RECT, filt, key)
        # through the thunk that puts 1 where the source's dither comes from: retail's frame holds what was there, the port's half junk
        through(LSFM, sym["c_slot"], args, *pokes, mem((FDATA + 4 * 202, W(LSFM, 1))))

    for q in range(220):
        sfmt = R.choice(COLOURS)
        dfmt = R.choice((21, 22, 23, 26, 21, 21))
        sw, sh = R.choice(((4, 4), (8, 8), (5, 3), (1, 1), (2, 6), (7, 5)))
        dw, dh = R.choice(((sw, sh), (4, 4), (8, 8), (max(sw // 2, 1), max(sh // 2, 1)), (3, 5)))
        real_lsfm(dfmt, dw, dh, sfmt, sw, sh, R.choice((1, 2, 3, 4, 5, NONE, 0x80004, 0x70003)), key=R.choice((0, 0, 0xFF000000, 0xFF808080)))
    for q in range(20):
        real_lsfm(21, 4, 4, 41, 4, 4, R.choice((1, 3, 5)), spal=True)
        real_lsfm(R.choice((21, 23)), 6, 6, 21, 8, 8, R.choice((1, 2, 4)), drect=(1, 1, 5, 4), srect=(2, 0, 6, 8))

    # ---- D3DXLoadSurfaceFromSurface ----
    A, B = SURF, SURF2
    MEMB = OWN_MEM + 0x600

    def lsfs(dst=A, src=B, dpal=0, spal=0, drect=None, srect=None, filt=1, key=0, a=None, b=None, pals=None, stubs=("mute", "lsfm"), **kw):
        a, b = dict(a or {}), dict(b or {})
        pokes = [world(own=True, stubs=stubs, **kw), surf(A, **a), surf(B, mem_at=MEMB, **b)]
        if drect:
            pokes.append(mem((RECT, W(*drect))))
        if srect:
            pokes.append(mem((RECT2, W(*srect))))
        if pals:
            pokes.append(mem((PAL, pals[0]), (PALOUT, pals[1])))
        probe(LSFS, line(dst, dpal, RECT if drect else 0, src, spal, RECT2 if srect else 0, filt, key), *pokes)

    for dst in (0, A):
        for src in (0, B):
            lsfs(dst=dst, src=src)
    lsfs(dst=A, src=A)
    base = bytes(R.randrange(256) for q in range(1024))
    changed = lambda at: base[:at] + bytes([base[at] ^ 1]) + base[at + 1:]
    for dp, sp in ((0, 0), (PAL, PAL), (PALOUT, PALOUT), (PAL, 0), (0, PAL), (PAL, PALOUT), (PALOUT, PAL)):
        for other in (base, changed(0), changed(1023), changed(512), changed(4)):
            lsfs(dpal=dp, spal=sp, pals=(base, other))
    for filt in (0, 1, 2, 3, 4, 5, 0x10005, 0x80005, 0x70005, 0x10004, 0x80004, NONE, 0xFFFF0005, 0x00050000, 6):
        for key in (0, 1, 0xFF000000):
            lsfs(filt=filt, key=key)
            lsfs(filt=filt, key=key, dst=A, src=A)
    # sizes equal or not, from the rectangles and from the surfaces
    for drect in (None, (0, 0, 8, 8), (1, 2, 5, 7), (2, 2, 10, 10), (0, 0, 8, 7), (0, 0, 7, 8), (5, 5, 1, 1)):
        for srect in (None, (0, 0, 8, 8), (0, 0, 4, 5), (3, 1, 11, 9), (0, 0, 4, 4), (1, 1, 5, 6), (4, 4, 0, 0)):
            lsfs(drect=drect, srect=srect)
    for aw, ah in ((8, 8), (8, 6), (6, 8), (4, 4)):
        for bw, bh in ((8, 8), (8, 6), (6, 8), (4, 4), (12, 8)):
            lsfs(a=dict(w=aw, h=ah), b=dict(w=bw, h=bh))
            lsfs(a=dict(w=aw, h=ah), b=dict(w=bw, h=bh), drect=(0, 0, 4, 4))
            lsfs(a=dict(w=aw, h=ah), b=dict(w=bw, h=bh), srect=(0, 0, 4, 4))
    for k in range(1, 14):
        for r in (BAD[0], BAD[1], 1):
            for stray in (0, 1):
                lsfs(fail=k, with_=r, stray=stray, a=dict(pool=0, cont=SWAP), b=dict(pool=0, cont=SWAP), drect=(0, 0, 4, 4) if k % 2 else None)
    for r in BAD + GOOD:
        lsfs(sfail=1, swith=r, filt=5)
        lsfs(sfail=1, swith=r, filt=5, stubs=("mute", "lsfm", "lock", "unlock"), extra_side=None) if False else None
        for k in (1, 2, 3):
            lsfs(sfail=k, swith=r, filt=5, stubs=("mute", "lsfm", "lock", "unlock"))
    for q in range(60):                                    # what the lock made goes on
        lsfs(dst=R.choice((A, B)), src=B, filt=R.choice((5, 1)), key=R.getrandbits(32), dpal=R.choice((0, PAL)), spal=R.choice((0, PALOUT)),
             drect=R.choice((None, (0, 0, 2, 2))), srect=R.choice((None, (1, 1, 3, 3))), pals=(base, changed(7)),
             stubs=R.choice((("mute", "lsfm"), ("mute", "lsfm", "lock", "unlock"))), b=dict(pool=R.choice((0, 1, 2)), cont=R.choice((0, SWAP)), fmt=R.choice((21, DXT[0]))))
    for q in range(60):                                    # the whole way
        lsfs(dst=A, src=R.choice((A, B)), filt=R.choice((1, 2, 3, 4, 5)), a=dict(w=4, h=4, fmt=R.choice((21, 23))), b=dict(w=R.choice((4, 8)), h=4, pool=R.choice((0, 2))),
             stubs=("mute",), drect=R.choice((None, (0, 0, 3, 3))), srect=R.choice((None, (1, 1, 4, 4))))

    # ---- D3DXFilterTexture ----
    TEXAT = OWN_OBJ + 0x100                                # behind SURF .. OLD2
    FSURF = OWN_OBJ + 0x200

    def tex(rtype=3, levels=3, w=8, h=8, fmt=21, faces=None, real=False):
        faces = faces or (6 if rtype == 5 else 1)
        d = mem((TEXAT, W(VT_CUBE if rtype == 5 else VT_TEX, 1, rtype, levels, faces)))
        ptrs, at, m = [], FSURF, OWN_MEM
        for f in range(faces):
            for l in range(levels):
                sw, sh = max(w >> l, 1), max(h >> l, 1)
                ptrs.append(at)
                d.update(surf(at, fmt, sw, sh, mem_at=m if real else OWN_MEM))
                at += 0x38
                m += (shape(fmt, sw, sh)[1] + 3) & ~3
        assert at <= SYS_OBJ and m <= SYS_MEM, (rtype, levels)
        put(d, TEXAT + 20, W(*ptrs))
        return d

    def filt(texture=TEXAT, pal=0, level=0, f=NONE, t=None, stubs=("mute", "lsfs", "lvfv"), desc=(0, 0, 0, 0), **kw):
        probe(FILTER, line(texture, pal, level, f), world(own=True, stubs=stubs, desc=desc, **kw), t if t is not None else tex())

    filt(texture=0)
    for stype in (1, 2, 6, 7, 0x10003, NONE):
        filt(stype=stype)
    for rtype in (3, 4, 5):
        t = tex(rtype, 3 if rtype != 5 else 2)
        for f in (NONE, 0, 1, 2, 3, 4, 5, 6, 0x10002, 0x20005, 0x40003, 0x80002, 0x80005, 0x102, 0x105, 0x70000, 0xFFFFFF02):
            filt(f=f, t=t, pal=R.choice((0, PAL)))
        for level in (0, 1, 2, 3, NONE, NONE - 1, 0x80000000):
            for f in (5, 3):
                filt(level=level, f=f, t=t)
        for d in ((8, 8, 8), (6, 8, 8), (8, 6, 8), (8, 8, 6), (0, 8, 8), (8, 0, 8), (1, 1, 1), (7, 7, 7), (0x80000000, 2, 4), (12, 16, 16), (16, 12, 16), (16, 16, 12),
                  (12, 4, 4), (4, 12, 4), (4, 4, 12), (12, 4, 8), (8, 12, 4), (4, 8, 12), (12, 2, 2), (2, 12, 2), (2, 2, 12)):
            filt(t=t, desc=(d[0], d[1], d[2], 0))
    for levels in (1, 2, 4, 5):
        for f in (5, 1):
            filt(f=f, t=tex(3, levels, 16, 16))
            filt(f=f, t=tex(3, levels, 16, 16), level=levels - 1)
    for rtype, levels in ((3, 3), (4, 3), (5, 2)):
        t = tex(rtype, levels)
        for k in range(1, 26 if rtype != 5 else 60, 1 if rtype != 5 else 3):
            for f in (5, 3):
                for stray in (0, 1):
                    filt(f=f, t=t, fail=k, with_=R.choice(BAD[:2] + GOOD[1:]) if k % 3 else BAD[0], stray=stray)
        for k in range(1, 14, 1 if rtype != 5 else 2):
            for r in (BAD[0], 1):
                filt(f=5, t=t, sfail=k, swith=r)
                filt(f=3, t=t, sfail=k, swith=r)
    for k in range(1, 12):
        filt(f=NONE, t=tex(5, 2), fail=k, with_=BAD[1])
    filt(f=5, t=tex(3, 3), levels1=5)                     # more levels said than there are
    filt(f=3, t=tex(3, 3), levels1=5)
    filt(f=5, t=tex(4, 3), levels1=5, stray=1)
    filt(f=5, t=tex(5, 2), levels1=4, stray=1)
    for f in (1, 2, 3, 4, 5, NONE):                       # the whole way
        filt(f=f, t=tex(3, 3, 4, 4, real=True), stubs=("mute",))
        filt(f=f, t=tex(3, 3, 6, 5, 23, real=True), stubs=("mute",))
        filt(f=f, t=tex(3, 3, 8, 2, real=True), stubs=("mute",))

    # ---- a texture from an image: the loader stood in for ----
    ARGS17 = "device data size width height depth mips usage format pool filt mipfilt key info palette type out".split()
    OUT_AT, INFO_AT = S2 + 0x80, S2 + 0x100

    def image(fmt=21, w=4, h=4, d=1, pal=0, nxt=0, face=0, pix=None, k=0):
        """a CImage's 21 dwords: the box says the whole image, pitches that tell the levels apart"""
        pix = 0x77000000 + 0x1000 * k if pix is None else pix
        return [fmt, pix, pal, w, h, d, 0, 0, w, h, 0, d, 4 * w + 8 * k, 4 * w * h + k, 0, 0, 1, 3, 2, nxt, face]

    def chain(mips=1, faces=1, fmt=21, w=8, h=8, pal=0, d=1):
        """-> (the first image's dwords, the pokes of the others)"""
        others, slots = {}, [s + 0x54 * q for s in (S3, S4, S5, AR2) for q in range(6)]
        heads = []
        next_face = 0
        for f in reversed(range(faces)):
            next_mip, first = 0, None
            for m in reversed(range(mips)):
                words = image(fmt, max(w >> m, 1), max(h >> m, 1), d, pal, next_mip, next_face if m == 0 else 0, k=1 + f * 8 + m)
                if f == 0 and m == 0:
                    first = words
                else:
                    at = slots.pop()
                    others.update(mem((at, W(*words))))
                    next_mip = at
            if f:
                next_face = next_mip
        return first, others

    def whole(imips=1, faces=1, fmt=21, w=8, h=8, pal=0, d=1, info_type=3, stubs=("mute", "load", "lsfm", "lvfm", "filter"), cap=None, out_req=None, palwords=None, extra=None, **kw):
        a = dict(device=DEV, data=0x66000000, size=123, width=0, height=0, depth=1, mips=0, usage=0, format=0, pool=1, filt=1, mipfilt=5, key=0, info=0, palette=0, type=3, out=OUT_AT)
        world_keys = set(F) | {"accepted", "mode", "desc", "own", "heap"}
        a.update({n: kw.pop(n) for n in list(kw) if n in a})
        assert set(kw) <= world_keys, set(kw) - world_keys
        first, others = chain(imips, faces, fmt, w, h, PAL if pal else 0, d)
        pokes = [world(stubs=stubs, cap=cap, **kw), mem((FDATA + 4 * 128, W(*first)), (FDATA + 4 * 160, W(w, h, d, imips, fmt, info_type, 2))), others,
                 mem((OUT_AT, W(0x33333333)), (INFO_AT, junk(7))), extra or {}]
        if pal:
            pokes.append(mem((PAL, palwords or junk(256))))
        if a["palette"]:
            pokes.append(mem((PALOUT, junk(256))))
        if out_req is not None:
            pokes.append(mem((FDATA + 4 * 196, W(*out_req))))
        probe(WHOLE, line(*[a[n] for n in ARGS17]), *pokes)

    for n in ("device", "data", "size", "out"):
        whole(**{n: 0})
    for n in ((0, 0), (0, 3), (0, NONE), (INFO_AT, 0), (INFO_AT, NONE), (INFO_AT, 3)):
        for it in (3, 5):
            whole(info=n[0], type=n[1], info_type=it, faces=6 if it == 5 else 1)
    for rtype in (3, 4, 5, 2, 6, NONE):
        for pool in (0, 1, 2, 3):
            for usage in (0, 0x200):
                for mips, mf in ((2, 5), (1, 1)):
                    whole(mips, 6 if rtype == 5 else 1, type=rtype, pool=pool, usage=usage, info_type=4, mipfilt=mf, filt=R.choice((1, 3)), d=2 if rtype == 4 else 1)
    # the faces of a cube
    for faces in (1, 2, 5, 6, 7):
        for t in (5, NONE):
            for mips in (1, 2):
                whole(mips, faces, type=t, info_type=5, info=R.choice((0, INFO_AT)))
    # sizes and levels left open or named
    for n, v in (("width", 0), ("width", NONE), ("width", 4), ("width", 1), ("height", NONE), ("height", 5), ("depth", 0), ("depth", NONE), ("depth", 3)):
        for t in (3, 4):
            whole(2, type=t, d=2, w=12, h=6, **{n: v})
    for imips in (1, 2, 3, 4):
        for mips in (0, 1, 2, 3, 4, 5, NONE):
            for mf in (1, 2, 3, 4, 5):
                whole(imips, mips=mips, mipfilt=mf, filt=3, w=16, h=8)
            whole(imips, mips=mips, mipfilt=4, filt=1, w=16, h=8)
    # the filters' defaults and the bits that decide who makes the other levels
    for filt_ in (NONE, 1, 2, 3, 4, 5, 0x80001, 0x70001, 0x101, 0x80004, 0x10003, 0):
        for mf in (NONE, 1, 2, 3, 4, 5, 0x80002, 0x102, 0x70005, 0x80001, 0):
            whole(R.choice((1, 2)), filt=filt_, mipfilt=mf, mips=R.choice((0, 3)), w=8, h=8, type=R.choice((3, 3, 3, 5)), faces=6 if False else 1)
    for filt_ in (NONE, 1, 3, 5):
        for mf in (NONE, 1, 3, 5):
            whole(2, 6, type=5, filt=filt_, mipfilt=mf)
    # the format: the file's, the key's, the caller's
    ALL = FORMATS + PNG16 + [999]
    for f in ALL:
        for key in (0, 0xFF102030):
            for pool in (1, 3):
                whole(fmt=f, key=key, pool=pool, stubs=("mute", "load", "lsfm", "filter"), w=4, h=4)
        whole(fmt=f, key=0x00000001, stubs=("mute", "load", "lsfm", "filter", "near"), near=R.choice((0, 21, 26, 41)), usage=R.choice((0, 1, NONE)), w=4, h=4)
    for f in (0, 21, 20, 23, 40, 41, DXT[0], 999):
        for wanted in (0, 20, 21, 40, 41, 50):
            whole(fmt=wanted or 22, format=f, pool=R.choice((1, 3)), pal=wanted in (40, 41), palette=R.choice((0, PALOUT)), key=R.choice((0, 0x80FF0000)))
    for near in (0, 20, 21, 22, 40, 41, PNG16[2]):
        for pool in (1, 3):
            whole(fmt=22, key=5, pool=pool, stubs=("mute", "load", "lsfm", "filter", "near"), near=near)
    # a colour key and a kind without alpha: which kinds look for one with it (rows of the table made so)
    for kind in (0, 1, 2, 3, 4, 5):
        for alpha in (0, 1):
            for f in (21, 22):
                whole(fmt=f, key=0xFF00FF00, stubs=("mute", "load", "lsfm", "filter", "near"), near=R.choice((0, 26)), w=4, h=4,
                      extra=mem((by_format[f], desc_of(f, kind, 32, (0, alpha, 8, 8, 8)))))
    # palettes: the key compared with red and blue exchanged, alpha in the entries, who gets the palette
    def palette_words(key, opaque, holes):
        words = [(R.getrandbits(24) | 0xFF000000) if opaque else R.getrandbits(32) for q in range(256)]
        swapped = (key & 0xFF00FF00) | (key >> 16 & 0xFF) | (key & 0xFF) << 16
        for q in holes:
            words[q] = R.choice((swapped, key, swapped ^ 0x01000000, swapped ^ 1, swapped ^ 0x100, swapped ^ 0x10000))
        words[holes[0]] = swapped
        return W(*words)

    for key in (0xFF112233, 0x11223344, 0, 0xFF000000, NONE):
        for f in (41, 40):
            for palette in (0, PALOUT):
                whole(fmt=f, pal=1, key=key, palette=palette, palwords=palette_words(key, True, (0, 1, 128, 255)), format=R.choice((0, f)))
                whole(fmt=f, pal=1, key=key, palette=palette, palwords=palette_words(key, False, (3, 4)), format=R.choice((0, f)))
    for at in (0, 1, 2, 127, 254, 255):                     # one entry that is not opaque
        for f in (41, 40):
            words = [R.getrandbits(24) | 0xFF000000 for q in range(256)]
            words[at] &= R.choice((0x00FFFFFF, 0xFEFFFFFF, 0x7FFFFFFF))
            whole(fmt=f, pal=1, palwords=W(*words), format=f, pool=R.choice((1, 3)))
    for f in (21, 40, 41):
        whole(fmt=f, pal=0, format=f, palette=PALOUT, key=0x55667788)
        whole(fmt=f, pal=0, format=f, palette=0, key=0x55667788)
    # requirements stood in for: any size, any number of levels
    for q in range(300):
        rtype = R.choice((3, 3, 3, 4, 5))
        imips = R.randrange(1, 5)
        req_ = (R.choice((1, 4, 8, 16, 0)), R.choice((1, 4, 8, 16, 0)), R.choice((1, 3, 0)), R.choice((1, 2, 3, 4, 5, 9)), R.choice((0, 21, 23, 40, 41)))
        whole(imips, 6 if rtype == 5 else 1, type=rtype, stubs=("mute", "load", "lsfm", "lvfm", "filter", "req"), out_req=req_, pool=R.choice((0, 0, 1, 3)),
              usage=R.choice((0, 0, 0x200, NONE)), mipfilt=R.choice((1, 3, 5)), filt=R.choice((1, 3, 5)), mips=R.choice((0, 2, NONE)), width=R.choice((0, 4)),
              key=R.getrandbits(32) if q % 3 == 0 else 0, palette=R.choice((0, PALOUT)), format=R.choice((0, 21)), pal=q % 4 == 0, fmt=R.choice((21, 41, 20)))
    for r in BAD + GOOD:
        whole(2, stubs=("mute", "load", "lsfm", "lvfm", "filter", "req"), sfail=2, swith=r, out_req=(0, 0, 0, 0, 0))
    # every callee and every call of the device failing
    for rtype, imips, mips, mf, pool in ((3, 2, 3, 4, 0), (3, 1, 3, 5, 0), (3, 2, 2, 1, 1), (5, 2, 3, 4, 0), (5, 1, 2, 5, 1), (4, 2, 3, 4, 0), (4, 1, 2, 5, 0), (3, 1, 1, 1, 0)):
        for k in range(1, 12 if rtype != 5 else 34, 1 if rtype != 5 else 3):
            for r in (BAD[0], 1):
                whole(imips, 6 if rtype == 5 else 1, type=rtype, mips=mips, mipfilt=mf, pool=pool, filt=3, sfail=k, swith=r, w=4, h=4)
        for k in range(1, 70 if rtype == 3 and mips == 3 else 24, 1 if rtype != 5 else 2):
            for stray in (0, 1):
                whole(imips, 6 if rtype == 5 else 1, type=rtype, mips=mips, mipfilt=mf, pool=pool, filt=3, fail=k, with_=R.choice(BAD[:3]), stray=stray, w=4, h=4)
        whole(imips, 6 if rtype == 5 else 1, type=rtype, mips=mips, mipfilt=mf, pool=pool, limit=2, w=4, h=4)
    for limit in (0, 3, 7):
        whole(2, pool=0, limit=limit)
    # the card's caps decide the size
    for q in range(60):
        whole(R.choice((1, 3)), w=R.choice((3, 5, 12, 16)), h=R.choice((3, 6, 10)), cap=caps(c15=R.choice((0, 2, 0x4000, 0x4002, 0x1C002)), c22=R.choice((4, 16, 64)), c23=16),
              mipfilt=R.choice((1, 5)), filt=R.choice((1, 3)), stubs=("mute", "load", "lsfm", "filter", "near"), near=R.choice((21, 23, DXT[0])))

    # ---- a texture from an image file: retail's loader, the whole way ----
    def bmp(w, h, bits, pal=b""):
        pitch = (w * bits // 8 + 3) & ~3
        head = W(40, w, h) + W16(1, bits) + W(0, 0, 0, 0, 0, 0)
        body = head + pal + bytes(R.choice((0, 255, R.randrange(256))) for q in range(pitch * h))
        return b"BM" + W(len(body) + 14, 0, 54 + len(pal)) + body

    def tga(w, h, depth, desc=0):
        return bytes([0, 0, 2]) + W16(0, 0) + bytes([0]) + W16(0, 0, w, h) + bytes([depth, desc]) + bytes(R.randrange(256) for q in range(w * h * depth // 8))

    def ppm(w, h):
        return b"P6\n%d %d\n255\n" % (w, h) + bytes(R.randrange(256) for q in range(3 * w * h))

    def dds(w, h, mips=1, cube=False, pf=(0x41, 0, 32, 0xFF0000, 0xFF00, 0xFF, 0xFF000000), pal=b""):
        head = [0] * 31
        head[0], head[1], head[2], head[3], head[6] = 124, 0x1007 | (0x20000 if mips > 1 else 0), h, w, mips
        head[18], head[19:26], head[27] = 32, pf, 0xFE00 if cube else 0
        size = 0
        for f in range(6 if cube else 1):
            for m in range(mips):
                size += max(w >> m, 1) * max(h >> m, 1) * pf[2] // 8
        return b"DDS " + W(*head) + pal + bytes(R.choice((0, 255, R.randrange(256))) for q in range(size))

    def from_file(blob, size=None, stubs=("mute", "jpg", "png"), jumps=False, **kw):
        a = dict(width=0, height=0, depth=1, mips=0, usage=0, format=0, pool=1, filt=NONE, mipfilt=NONE, key=0, info=INFO_AT, palette=0, type=3)
        world_keys = set(F) | {"cap", "accepted", "mode", "desc"}
        a.update({n: kw.pop(n) for n in list(kw) if n in a})
        assert set(kw) <= world_keys, set(kw) - world_keys
        d = {}
        for p in (world(stubs=stubs, **kw), mem((FILE, blob)), mem((OUT_AT, W(0x33333333)), (INFO_AT, junk(7))), mem((PALOUT, junk(256))) if a["palette"] else {}):
            d.update(p)
        a.update(device=DEV, data=FILE, size=len(blob) if size is None else size, out=OUT_AT)
        probe(WHOLE, line(*[a[n] for n in ARGS17]), d)

    for q in range(24):
        w, h = R.choice(((4, 4), (8, 8), (5, 3), (2, 2), (1, 1), (8, 4)))
        blob = R.choice((bmp(w, h, 24), bmp(w, h, 32), bmp(w, h, 8, W(*[R.getrandbits(32) for c in range(256)])), tga(w, h, 24), tga(w, h, 32, 32), ppm(w, h),
                         dds(w, h), dds(w, h, 3), dds(w, h, pf=(0x40, 0, 16, 0xF800, 0x7E0, 0x1F, 0))))
        from_file(blob, filt=R.choice((NONE, 1, 2, 3, 4, 5)), mipfilt=R.choice((NONE, 1, 3, 5)), pool=R.choice((0, 1)), mips=R.choice((0, 1, 2)),
                  key=R.choice((0, 0xFF000000, 0xFFFFFFFF)), width=R.choice((0, 0, 4)), format=R.choice((0, 0, 23)))
    from_file(bmp(4, 4, 24), size=3)
    from_file(b"nothing at all, and long enough to be looked at by every reader there is" + bytes(64))
    for t in (5, NONE):
        from_file(dds(2, 2, 2, cube=True), type=t)
        from_file(dds(4, 4, 1, cube=True), type=t, pool=0)
    for p in (0, PALOUT):
        from_file(dds(4, 4, pf=(0x20, 0, 8, 0, 0, 0, 0), pal=W(*[R.getrandbits(32) for c in range(256)])), palette=p)

    # ---- D3DXCreateTextureFromFileInMemoryEx: fifteen arguments become seventeen ----
    for q in range(40):
        a = [R.getrandbits(32) for c in range(14)] + [R.getrandbits(32)]
        probe(FROMFILE, line(*a), world(stubs=("mute", "whole"), sfail=q % 2, swith=R.choice(BAD + GOOD)))

    return P
