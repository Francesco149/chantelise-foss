"""d3dx_sprite's probes: a sprite on a made-up device (system.c), every answer of the card, the texture and the viewport that the code tells apart,
rectangles and angles of every kind, both kinds of vertex, the math functions both real and stood in for."""
import math, os, struct

from probelib import *

import checks

SPRITE, IID, RECT, DEVICE, DEVICE2, TEXTURE, HEAP = S1, S2, S2 + 0x40, S3, S3 + 0x20, S3 + 0x40, S3 + 0x100
SCALING, CENTRE, TRANSLATION, OUT, MATRIX = S4, S4 + 0x20, S4 + 0x40, S4 + 0x60, AR
VT_DEVICE, VT_TEXTURE, VT_OWN = FDATA, FDATA + 0x160, FDATA + 0x1C0
VT_SPRITE = 0x4D7808
CREATE, CTOR, INIT, DTOR, DELETE = 0x493263, 0x496D3B, 0x4962EF, 0x4962AF, 0x493174
QUERY, ADDREF, RELEASE, GETDEV, BEGIN, DRAW, DRAWT, END, LOST, RESET = 0x4963F9, 0x49499E, 0x49643D, 0x496364, 0x496455, 0x496891, 0x496968, 0x49638A, 0x4963B5, 0x4963F4
STATE = ("count fail_at fail_with answer flip_at flip_off flip_xor sprite news new_fails_at new_at token block_writes caps_bg prim src dst how_bg behavior "
         "view0 view1 view2 view3 view4 view5 format width height sbegin send sdraw sets_begun matrix moved").split()
FIELDS = "vtable refs device begun before own blend clips".split()
NEGATIVE, POSITIVE = (0x80004005, 0x8876086C, 0x80000000, 0xFFFFFFFF), (1, 2, 0x7FFFFFFF)
fl = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
ODD_FLOATS = [0, 0x80000000, 0x3F800000, 0xBF800000, 0x3F000000, 0x7F800000, 0xFF800000, 0x7FC00000, 0xFFC00001, 0x7FA00001, 0xFF800002, 1, 0x80000001, 0x007FFFFF, 0x00800000, 0x7F7FFFFF, 0xFF7FFFFF]
ANGLES = [0, 0x80000000] + [fl(k * math.pi / 8) for k in range(-18, 19) if k] + ODD_FLOATS[2:] + [fl(x) for x in (1e-20, 3e-39, 100.0, -1000.5, 1e10, 1e19, 2.0 ** 62, 2.0 ** 63, 2.0 ** 64, -2.0 ** 64, 1e30, 1.8446e19)]


def make(build):
    P = Probes(19)
    R, add = P.random, P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build)
    f = lambda n: system.sym["f_" + n]
    exe = checks.Exe()
    iids = [exe.read(a, 16) for a in (0x4D82C0, 0x4DBEC8)]
    BASE = {**system.pokes, H: SEED, **jump(0x4C2132, system.sym["c_new"]), **jump(0x4C20EC, system.sym["c_delete"])}
    for vt, slots in ((VT_DEVICE, {4: "AddRef", 8: "Release", 0x1C: "GetDeviceCaps", 0x24: "GetCreationParameters", 0x94: "SetTransform", 0xA4: "GetViewport", 0xC8: "SetRenderState",
                                   0xD0: "BeginStateBlock", 0xD4: "EndStateBlock", 0xD8: "ApplyStateBlock", 0xDC: "CaptureStateBlock", 0xE0: "DeleteStateBlock", 0xF4: "SetTexture",
                                   0xFC: "SetTextureStageState", 0x120: "DrawPrimitiveUP", 0x130: "SetVertexShader", 0x14C: "SetStreamSource"}),
                      (VT_TEXTURE, {0x38: "GetLevelDesc"}),
                      (VT_OWN, {4: "SAddRef", 0x10: "SBegin", 0x18: "SDraw", 0x1C: "SEnd"})):
        BASE.update({vt + o: i(f(n)) for o, n in slots.items()})
    BASE.update(mem((DEVICE, W(VT_DEVICE, 40)), (DEVICE2, W(VT_DEVICE, 50)), (TEXTURE, W(VT_TEXTURE, 60)), (OUT, W(0x55555555, 0x66666666))))

    def world(**k):
        v = dict(count=0, fail_at=0, fail_with=0x80004005, answer=0, flip_at=0, flip_off=0, flip_xor=0, sprite=SPRITE, news=0, new_fails_at=0, new_at=HEAP, token=0x1000, block_writes=0,
                 caps_bg=0, prim=0, src=0, dst=0, how_bg=0, behavior=0, view0=5, view1=7, view2=640, view3=480, view4=0, view5=0x3F800000, format=22, width=256, height=128,
                 sbegin=0, send=0, sdraw=0, sets_begun=0, matrix=0x3F000000, moved=0)
        assert not set(k) - set(v), k
        v.update(k)
        return {**BASE, **mem((FS, W(*[v[n] for n in STATE])))}

    def sprite(at=SPRITE, **k):
        v = dict(vtable=VT_SPRITE, refs=1, device=DEVICE, begun=0, before=0x111, own=0x222, blend=1, clips=0)
        assert not set(k) - set(v), k
        v.update(k)
        return mem((at, W(*[v[n] for n in FIELDS])))

    def probe(va, args, *pokes):
        d = {}
        for p in pokes:
            d.update(p)
        add(va, args, d)

    junk = lambda n: W(*[R.getrandbits(32) for q in range(n)])
    this = "@%x,-" % SPRITE

    # ---- its life ----
    for k in range(6):
        probe(CTOR, this, world(), mem((SPRITE, junk(10))))
        probe(RESET, i(SPRITE), world(answer=R.choice((0, 1, 0x80004005))), sprite())
    for refs in (0, 1, 2, 0x7FFFFFFF, 0xFFFFFFFF, R.getrandbits(32)):
        probe(ADDREF, i(SPRITE), world(), sprite(refs=refs))

    def card(**k):
        return world(**k)

    bits = lambda bit: (0, bit, 0xFFFFFFFF ^ bit, 0xFFFFFFFF)
    init_args = "@%x,%x" % (SPRITE, DEVICE)
    for bg in (0, 0xFFFFFFFF):
        for prim in bits(0x200):
            for behavior in bits(0x10):
                probe(INIT, init_args, card(caps_bg=bg, how_bg=bg, prim=prim, behavior=behavior, src=R.choice(bits(0x10)), dst=R.choice(bits(0x20))), mem((SPRITE, junk(8))))
        for src in bits(0x10):
            for dst in bits(0x20):
                probe(INIT, init_args, card(caps_bg=bg, how_bg=bg, src=src, dst=dst, prim=R.choice(bits(0x200)), behavior=R.choice(bits(0x10))), mem((SPRITE, junk(8))))
    for k in range(1, 4):                                   # the answers are not looked at: the structs are written all the same
        for r in NEGATIVE[:2] + POSITIVE[:1]:
            probe(INIT, init_args, card(fail_at=k, fail_with=r, prim=0x200, src=0x10, dst=0x20), mem((SPRITE, junk(8))))
    probe(INIT, "@%x,0" % SPRITE, card(), mem((SPRITE, junk(8))))
    probe(INIT, "@%x,%x" % (SPRITE, DEVICE2), card(prim=0x200), mem((SPRITE, junk(8))))
    probe(INIT, init_args, card(flip_at=1, flip_off=8, flip_xor=DEVICE ^ DEVICE2), mem((SPRITE, junk(8))))

    # ---- creating, releasing ----
    for device, out in ((0, OUT), (DEVICE, 0), (0, 0), (DEVICE, OUT), (DEVICE2, OUT + 4)):
        for fails in (0, 1):
            probe(CREATE, "%x,%x" % (device, out), world(new_fails_at=fails, src=0x10, dst=0x20))
    for prim, behavior, src, dst in ((0x200, 0, 0, 0x20), (0, 0x10, 0x10, 0), (0, 0, 0x10, 0x20)):
        probe(CREATE, "%x,%x" % (DEVICE, OUT), world(prim=prim, behavior=behavior, src=src, dst=dst))
    for device in (0, DEVICE, DEVICE2):
        for before in (0, 0x111):
            for own in (0, 0x222):
                for r in (0, 0x80004005):
                    probe(DTOR, this, world(answer=r), sprite(vtable=0x12345678, device=device, before=before, own=own, begun=1))
                for flags in (0, 1, 2, 3, 0xFFFFFFFE, 0xFFFFFFFF):
                    probe(DELETE, "@%x,%x" % (SPRITE, flags), world(), sprite(vtable=0x12345678, device=device, before=before, own=own))
                probe(LOST, i(SPRITE), world(answer=R.choice((0, 0x80004005))), sprite(device=device, before=before, own=own, begun=R.randrange(2)))
    for k in (1, 2):
        probe(DTOR, this, world(flip_at=k, flip_off=8, flip_xor=DEVICE ^ DEVICE2), sprite())
        probe(LOST, i(SPRITE), world(flip_at=k, flip_off=8, flip_xor=DEVICE ^ DEVICE2), sprite())
        probe(LOST, i(SPRITE), world(flip_at=k, flip_off=0x10, flip_xor=0x111), sprite())
    for refs in (1, 2, 3, 0, 0x80000000, 0xFFFFFFFF):
        for device in (0, DEVICE):
            probe(RELEASE, i(SPRITE), world(), sprite(refs=refs, device=device))
    for device in (DEVICE, DEVICE2):
        for out in (0, OUT, OUT + 4, SPRITE + 8):
            probe(GETDEV, "%x,%x" % (SPRITE, out), world(), sprite(device=device))

    # ---- QueryInterface ----
    asked = list(iids) + [iids[0][:8] + iids[1][8:], iids[1][:8] + iids[0][8:], bytes(16), junk(4)]
    for iid in iids:
        for q in range(4):
            for bit in (1, 0x80000000):
                b = bytearray(iid)
                b[4 * q:4 * q + 4] = A4(struct.unpack_from("<I", iid, 4 * q)[0] ^ bit)
                asked.append(bytes(b))
    for iid in asked:
        probe(QUERY, "%x,%x,%x" % (SPRITE, IID, OUT), world(), sprite(vtable=VT_OWN, refs=R.randrange(9)), mem((IID, iid)))
    for iid in iids:
        probe(QUERY, "%x,%x,%x" % (SPRITE, IID, OUT), world(), sprite(), mem((IID, iid)))
        probe(QUERY, "%x,%x,%x" % (SPRITE, IID, SPRITE + 4), world(), sprite(vtable=VT_OWN), mem((IID, iid)))

    # ---- Begin, End ----
    sizes = (0, 1, 2, 3, 7, 480, 640, 1000, 1024, 0xFFFFFF, 0x1000001, 0x7FFFFFFF, 0x80000000, 0x80000001, 0xFFFFFFFF)

    def view(w, h):
        return dict(view0=R.getrandbits(32), view1=R.getrandbits(32), view2=w, view3=h)

    for before in (0, 0x111):
        for clips in (0, 1, 0x80000000):
            for blend in (0, 1, 2):
                for begun in (0, 1, 7):
                    probe(BEGIN, i(SPRITE), world(**view(640, 480)), sprite(before=before, own=0 if before == 0 else 0x222, clips=clips, blend=blend, begun=begun))
    for w in sizes:
        probe(BEGIN, i(SPRITE), world(**view(w, R.choice(sizes))), sprite(before=R.choice((0, 0x111))))
        probe(BEGIN, i(SPRITE), world(**view(R.choice(sizes), w)), sprite(before=R.choice((0, 0x111))))
    for q in range(80):
        probe(BEGIN, i(SPRITE), world(**view(R.randrange(1, 4097), R.randrange(1, 4097) if q & 1 else R.getrandbits(32))), sprite())
    probe(BEGIN, i(SPRITE), world(), sprite(device=DEVICE2, before=0))
    for clips in (0, 1):
        for blend in (0, 1):                                # 2 passes of at most 47 calls, then 4
            for k in range(1, 100, 1 if (clips, blend) == (0, 1) else 7):
                probe(BEGIN, i(SPRITE), world(fail_at=k, fail_with=R.choice(NEGATIVE + POSITIVE)), sprite(before=0, own=0, clips=clips, blend=blend))
            for k in (1, 2, 3, 4):
                probe(BEGIN, i(SPRITE), world(fail_at=k), sprite(clips=clips, blend=blend))
        for writes in (0, 1):
            probe(BEGIN, i(SPRITE), world(answer=0x80004005, block_writes=writes), sprite(before=0, own=0, clips=clips))
    # what is read again after a call: the device, what the card can do
    for off, xor in ((8, DEVICE ^ DEVICE2), (0x1C, 1), (0x18, 1)):
        for k in range(1, 100, 1):
            probe(BEGIN, i(SPRITE), world(flip_at=k, flip_off=off, flip_xor=xor), sprite(before=0, own=0, clips=0, blend=1))
        for k in range(1, 90, 3):
            probe(BEGIN, i(SPRITE), world(flip_at=k, flip_off=off, flip_xor=xor), sprite(before=0, own=0, clips=1, blend=0))
    for off, xor in ((0x10, 0x333), (0x14, 0x444)):
        for k in (1, 2):
            probe(BEGIN, i(SPRITE), world(flip_at=k, flip_off=off, flip_xor=xor), sprite(before=0x111, own=0x222))
    for begun in (0, 1, 2, 0xFFFFFFFF):
        for r in (0, 1, 0x80004005):
            probe(END, i(SPRITE), world(answer=r), sprite(begun=begun, before=R.choice((0, 0x111))))
    probe(END, i(SPRITE), world(flip_at=1, flip_off=0xC, flip_xor=5), sprite(begun=1, device=DEVICE2))

    # ---- Draw: the vectors it makes of its arguments ----
    stood_in = jump(0x4814D8, f("Transformation"))
    number = lambda: R.choice((R.choice(ODD_FLOATS), fl(R.uniform(-800, 800)), R.getrandbits(32)))
    pair = lambda: W(number(), number())

    def draw(angle, have=7, colour=None, tex=TEXTURE, rect=RECT, real=False, vectors=None, **k):
        a = [SPRITE, tex, rect, SCALING if have & 1 else 0, CENTRE if have & 2 else 0, angle, TRANSLATION if have & 4 else 0, R.getrandbits(32) if colour is None else colour]
        s, c, t = vectors or (pair(), pair(), pair())
        probe(DRAW, ",".join(map(i, a)), world(**k), {} if real else stood_in, sprite(vtable=VT_OWN, begun=R.randrange(2)), mem((SCALING, s), (CENTRE, c), (TRANSLATION, t)))

    for have in range(8):
        for angle in (0, 0x80000000, fl(0.5), 0x7FC00000):
            draw(angle, have, sdraw=R.choice((0, 1, 0x80004005)), matrix=R.getrandbits(32))
    for angle in ANGLES:
        draw(angle, R.randrange(8))
    for q in range(150):
        draw(fl(R.uniform(-7, 7)) if q % 3 else R.getrandbits(32), R.randrange(8), tex=R.choice((0, TEXTURE, R.getrandbits(32))), rect=R.choice((0, RECT)))
    for q in range(60):                                     # the real D3DXMatrixTransformation
        ordinary = lambda: W(fl(R.uniform(-3, 3)), fl(R.uniform(-3, 3)))
        draw(R.choice((0, fl(R.uniform(-7, 7)), R.choice(ANGLES))), R.randrange(8), real=True, vectors=(ordinary(), ordinary(), ordinary()) if q % 4 else None)

    # ---- DrawTransform ----
    moved = jump(0x4800E7, f("TransformCoord"))
    OPAQUE = 0xFF808080

    def matrix(kind):
        if kind == "any":
            return mem((MATRIX, W(*[number() for q in range(16)])))
        m = [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1]
        for q in (0, 1, 4, 5, 12, 13, 14):
            m[q] = R.uniform(-2, 2)
        if kind == "w":
            m[3], m[7], m[15] = R.uniform(-.01, .01), R.uniform(-.01, .01), R.uniform(.5, 2)
        return mem((MATRIX, W(*map(fl, m))))

    def rectangle(w, h):
        """one inside a texture of w by h"""
        l, t = R.randrange(w + 1), R.randrange(h + 1)
        return (l, t, R.choice((l, w, R.randrange(l, w + 1), R.randrange(l, 0x80000000))), R.choice((t, h, R.randrange(t, h + 1), R.randrange(t, 0x80000000))))

    def drawt(rect=None, colour=OPAQUE, transform=0, clips=0, blend=1, begun=1, tex=TEXTURE, own=True, extra=None, **k):
        a = [SPRITE, tex, RECT if rect is not None else 0, MATRIX if transform else 0, colour]
        r = mem((RECT, W(*rect))) if rect is not None else {}
        probe(DRAWT, ",".join(map(i, a)), world(**k), sprite(vtable=VT_OWN if own else VT_SPRITE, clips=clips, blend=blend, begun=begun), r, matrix(transform) if transform else {}, extra or {})

    for clips in (0, 1):
        for blend in (0, 1):
            for begun in (0, 1):
                for rect in (None, (1, 2, 30, 40)):
                    for transform in (0, "plain"):
                        drawt(rect, R.getrandbits(32), transform, clips, blend, begun)
    drawt(tex=0)
    drawt(tex=0, rect=(5, 0, 1, 0))
    # the rectangle's six refusals, at and past each edge; signed compares against the texture's size
    edge = (-0x80000000, -2, -1, 0, 1, 99, 100, 101, 200, 0x7FFFFFFF)
    for q in range(4):
        for v in edge:
            r = [10, 20, 30, 40]
            r[q] = v
            drawt(tuple(r), width=100, height=100)
    for l, t, r, b, w, h in ((100, 0, 100, 0, 100, 50), (101, 0, 101, 0, 100, 50), (0, 50, 0, 50, 100, 50), (0, 51, 0, 51, 100, 50), (7, 0, 6, 0, 9, 9), (0, 7, 0, 6, 9, 9),
                             (100, 101, 100, 101, 100, 101), (0, 0, 0, 0, 0, 0), (0, 0, 5, 5, 0, 0), (1, 0, 5, 5, 0x80000000, 9), (0, 1, 5, 5, 9, 0xFFFFFFFF), (0, 0, 5, 5, 0x80000000, 0x80000000),
                             (3, 3, 0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF), (0x7FFFFFFE, 0x1000001, 0x7FFFFFFF, 0x1000003, 0x7FFFFFFF, 0x7FFFFFFF)):
        for clips in (0, 1):
            drawt((l, t, r, b), width=w, height=h, clips=clips, begun=R.randrange(2))
    for w in sizes:
        for clips in (0, 1):
            drawt(None, clips=clips, width=w, height=R.choice(sizes), transform=R.choice((0, "plain")))
            drawt(None, clips=clips, width=R.choice(sizes), height=w)
    for q in range(300):                                    # texel coordinates that do not divide evenly, sizes a float cannot hold
        big = q % 5 == 0
        w, h = (R.randrange(1, 0x7FFFFFFF), R.randrange(1, 0x7FFFFFFF)) if big else (R.randrange(1, 3000), R.randrange(1, 3000))
        drawt(rectangle(w, h), R.getrandbits(32), R.choice((0, 0, "plain", "w", "any")), q % 2, R.randrange(2), R.randrange(2), width=w, height=h)
    # which texture formats blend with an opaque colour
    formats = list(range(0, 66)) + [0x31545844, 0x32545844, 0x33545844, 0x34545844, 0x35545844, 0x36545844, 0x32545843, 0x32545845, 0x80000015, 0x80000033, 0xFFFFFFFF, 116, 100, 101, 114]
    for fmt in formats:
        drawt(None, OPAQUE, format=fmt, blend=R.randrange(2))
    for colour in (0, 0x00FFFFFF, 0xFF000000, 0xFFFFFFFF, 0xFE000000, 0x7F000000, 0x80FFFFFF, 0x01000000, 0xFEFFFFFF):
        for fmt in (22, 21):
            drawt(None, colour, format=fmt, blend=R.randrange(2), clips=R.randrange(2))
    # Begin and End of the sprite's own, and what they answer
    for sbegin in (0, 1, 0x80004005, 0xFFFFFFFF, 0x80000000):
        for send in (0, 1, 0x8876086C):
            drawt(None, begun=0, sbegin=sbegin, send=send, sets_begun=R.randrange(2), clips=R.randrange(2))
            drawt(None, begun=1, sbegin=sbegin, send=send)
    drawt(None, begun=0, sets_begun=1)
    drawt(None, begun=0x100, sets_begun=1)
    for k in range(1, 6):
        for r in (0x80004005, 1):
            drawt(None, clips=k & 1, begun=0, fail_at=k, fail_with=r, transform="plain")
        for off, xor in ((8, DEVICE ^ DEVICE2), (0x1C, 1), (0x18, 1), (0xC, 1)):
            for clips in (0, 1):
                drawt(None, clips=clips, begun=R.randrange(2), flip_at=k, flip_off=off, flip_xor=xor)
    # vertices through a stand-in for D3DXVec3TransformCoord: what comes back is used as it is, but for the half pixel, z and rhw
    for moved_to in (0, 0x7FA00001, 0x7FC00000, 0xFF800000, 0x3F000000, 0x3EFFFFFF, 0x4B000000, 0x4B7FFFFF, 0x00000001, 0x7F7FFFFF, 0xBF000000):
        for clips in (0, 1):
            drawt((1, 2, 30, 40), transform="plain", clips=clips, moved=moved_to, extra=moved)
    for q in range(20):
        drawt(rectangle(500, 300), transform=R.choice(("plain", "any")), clips=q & 1, moved=R.getrandbits(32) if q > 9 else 0, width=500, height=300, extra=moved)
    # the whole path: the sprite's own Begin and End, the real vtable
    for clips in (0, 1):
        for before in (0, 1):
            drawt((0, 0, 16, 16), R.getrandbits(32), "plain", clips, begun=0, own=False)
        drawt(None, begun=1, clips=clips, own=False)

    return P
