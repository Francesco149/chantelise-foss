"""d3dx_font's probes: the font and its glyph cache on a made-up GDI, device, textures and sprite (system.c): every list of caches, every call failing,
what is read again after a call changed under it, texts smaller, equal and larger than their rectangle under every flag, both kinds of card."""
import os, struct

from probelib import *

import checks

CACHE, CACHE2, CACHE3, FONT, COM = S1, S4, S5, S2, S3
OUT, IID, RECT, TEXT, LOGFONT = S2 + 0x60, S2 + 0x70, S2 + 0x80, S2 + 0xA0, S2 + 0x100
TEXTURES, SURFACES, SPRITE, SPRITE2, DEVICE, DEVICE2 = S3, S3 + 0x80, S3 + 0x100, S3 + 0x110, S3 + 0x120, S3 + 0x130
ROOM = 0x9C4E140 + 17068                                    # the second and third save slot of save.dat's image
DIB, LOCK = ROOM + 0x14, ROOM + 0x6014
VT_DEVICE, VT_TEXTURE, VT_SURFACE, VT_SPRITE_OBJ, VT_OWN = FDATA, FDATA + 0x150, FDATA + 0x190, FDATA + 0x1C0, FDATA + 0x1F0
CACHES = 0x9E9FE60
VT_FONT = 0x4D77DC
CREATE, CREATEI, CTOR, INIT, DTOR, DELETE = 0x4932CF, 0x4931F4, 0x496294, 0x496108, 0x4960CE, 0x493158
QUERY, RELEASE, GETDEV, GETLF, BEGIN, DRAWA, DRAWW, END, LOST, RESET = 0x496238, 0x49627C, 0x496166, 0x49618C, 0x4961B0, 0x4961CE, 0x4961F4, 0x4961BF, 0x49621A, 0x496229
CGET, CCTOR, CINIT, CTEX, CDTOR, CDELETE, CRELEASE, CBACK, CBEGIN, CEND, CLOST, CDRAW = 0x4A5DBF, 0x4A53EA, 0x4A576B, 0x4A5682, 0x4A5435, 0x4A552E, 0x4A575F, 0x4A573C, 0x4A554A, 0x4A55D7, 0x4A5607, 0x4A58AC
STATE = ("count fail_at fail_with flip_at flip_addr flip_xor news new_fails_at new_at caps2 bg platform nbytes calc_l calc_t calc_w calc_h drawn "
         "dib dib_size dib_new lock lock_size pitch font dc bitmap selected req_w req_h req_fmt textures surfaces made sprite").split()
IMPORT = dict(GetObjectA=0x4D1030, CreateFontIndirectA=0x4D1034, DeleteObject=0x4D103C, CreateCompatibleDC=0x4D1020, CreateDIBSection=0x4D104C,
              SetBkMode=0x4D1028, SetBkColor=0x4D1050, SetTextColor=0x4D1040, SelectObject=0x4D1038, DeleteDC=0x4D1048, GetVersionExA=0x4D1188,
              WideCharToMultiByte=0x4D1180, DrawTextW=0x4D11A4, DrawTextA=0x4D11A8)
DYNAMIC = 0x20000000
ALL = 0xFFFFFFFF
NEGATIVE, POSITIVE = (0x80004005, 0x8876086C, 0x80000000, ALL), (1, 0x7FFFFFFF)


def make(build):
    P = Probes(18)
    R, add = P.random, P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build)
    exe = checks.Exe()
    iids = [exe.read(a, 16) for a in (0x4D82D0, 0x4DBEC8)]
    BASE = {**system.imports(**IMPORT), H: SEED}
    for va, n in ((0x49398A, "f_Requirements"), (0x4939B2, "f_Texture"), (0x493263, "f_Sprite"), (0x4934AE, "f_Load"), (0x4C2132, "c_new"), (0x4C20EC, "c_delete")):
        BASE.update(jump(va, system.sym[n]))
    for vt, slots in ((VT_DEVICE, {4: "AddRef", 8: "Release", 0x1C: "GetDeviceCaps", 0x24: "GetCreationParameters", 0xC8: "SetRenderState", 0xD0: "BeginStateBlock",
                                   0xD4: "EndStateBlock", 0xD8: "ApplyStateBlock", 0xDC: "CaptureStateBlock", 0xE0: "DeleteStateBlock"}),
                      (VT_TEXTURE, {8: "Release", 0x3C: "GetSurfaceLevel"}),
                      (VT_SURFACE, {8: "Release", 0x24: "LockRect", 0x28: "UnlockRect"}),
                      (VT_SPRITE_OBJ, {8: "Release", 0x10: "Begin", 0x14: "Draw", 0x1C: "End", 0x20: "OnLost"}),
                      (VT_OWN, {4: "AddRef"})):
        BASE.update({vt + o: i(system.sym["f_" + n]) for o, n in slots.items()})
    for k in range(8):
        BASE.update(mem((TEXTURES + 0x10 * k, W(VT_TEXTURE, 10 + k)), (SURFACES + 0x10 * k, W(VT_SURFACE, 20 + k))))
    BASE.update(mem((SPRITE, W(VT_SPRITE_OBJ, 30)), (SPRITE2, W(VT_SPRITE_OBJ, 31)), (DEVICE, W(VT_DEVICE, 40)), (DEVICE2, W(VT_DEVICE, 50)),
                    (OUT, W(0x55555555, 0x66666666)), (TEXT, b"Chantelise, a tale of two sisters\0")))

    def world(head=0, **k):
        v = dict(count=0, fail_at=0, fail_with=0x80004005, flip_at=0, flip_addr=OUT + 8, flip_xor=0, news=0, new_fails_at=0, new_at=AR, caps2=0, bg=0, platform=2,
                 nbytes=5, calc_l=0, calc_t=0, calc_w=20, calc_h=6, drawn=16, dib=DIB, dib_size=0x1000, dib_new=DIB + 0x40, lock=LOCK, lock_size=0x200, pitch=0x50,
                 font=0x600, dc=0x300, bitmap=0x400, selected=0x700, req_w=0, req_h=0, req_fmt=0, textures=TEXTURES, surfaces=SURFACES, made=0, sprite=SPRITE)
        assert not set(k) - set(v), k
        v.update(k)
        return {**BASE, **mem((FS, W(*[v[n] for n in STATE])), (CACHES, W(head)))}

    def cache(at=CACHE, textures=None, surfaces=None, bw=64, bh=32, **k):
        v = dict(refs=1, device=DEVICE, current=0, sprite=SPRITE, dynamic=0, format=21, width=16, height=4, begun=0, before=0x111, own=0x222, dc=0x300,
                 bitmap=0x400, bitmap_before=0x500, bits=DIB, bits_format=21, font_before=0, next=0)
        assert not set(k) - set(v), k
        v.update(k)
        t = [TEXTURES + 0x10 * q for q in range(8)] if textures is None else textures
        s = [SURFACES + 0x10 * q for q in range(8)] if surfaces is None else surfaces
        header = (40, bw, bh, 0x00200001, 0, 0, 0, 0, 0, 0)
        return mem((at, W(v["refs"], v["device"], v["current"], v["sprite"], *t, *s, v["dynamic"], v["format"], v["width"], v["height"], v["begun"], v["before"],
                          v["own"], v["dc"], *header, v["bitmap"], v["bitmap_before"], v["bits"], v["bits_format"], v["font_before"], v["next"])))

    def field(name, at=CACHE):
        return at + dict(refs=0, device=4, current=8, sprite=0xC, textures=0x10, surfaces=0x30, dynamic=0x50, format=0x54, width=0x58, height=0x5C, begun=0x60,
                         before=0x64, own=0x68, dc=0x6C, bw=0x74, bh=0x78, planes=0x7C, bitmap=0x98, bitmap_before=0x9C, bits=0xA0, bits_format=0xA4,
                         font_before=0xA8, next=0xAC)[name]

    junk = lambda n: W(*[R.getrandbits(32) for q in range(n)])
    logfont = lambda: bytes(R.randrange(1, 256) for q in range(60))

    def font(at=FONT, vtable=VT_FONT, refs=1, handle=0x600, lf=None, cache=CACHE, device=DEVICE):
        return mem((at, W(vtable, refs, handle) + (lf or logfont()) + W(cache, device)))

    def probe(va, args, *pokes):
        d = {}
        for p in pokes:
            d.update(p)
        add(va, args, d)

    this = lambda at=CACHE: "@%x,-" % at

    # ---- constructors ----
    for k in range(6):
        probe(CTOR, this(FONT), world(), mem((FONT, junk(22))))
        probe(CCTOR, this(), world(), mem((CACHE, junk(46))))

    # ---- GetLogFont, GetDevice, QueryInterface ----
    for out in (0, LOGFONT, OUT, FONT + 0x10, FONT + 8, FONT + 0xC, FONT + 0x14):
        probe(GETLF, "%x,%x" % (FONT, out), world(), font(), mem((LOGFONT, junk(16))) if out == LOGFONT else {})
    for out in (0, OUT, OUT + 4, FONT + 0x4C, FONT + 8):
        for device in (DEVICE, DEVICE2):
            probe(GETDEV, "%x,%x" % (FONT, out), world(), font(device=device))
    asked = list(iids) + [iids[0][:8] + iids[1][8:], iids[1][:8] + iids[0][8:], bytes(16), junk(4)]
    for iid in iids:
        for q in range(4):
            for bit in (1, 0x80000000):
                b = bytearray(iid)
                b[4 * q:4 * q + 4] = A4(struct.unpack_from("<I", iid, 4 * q)[0] ^ bit)
                asked.append(bytes(b))
    for iid in asked:
        probe(QUERY, "%x,%x,%x" % (FONT, IID, OUT), world(), font(vtable=VT_OWN, refs=R.randrange(9)), mem((IID, iid)))
    for iid in iids:
        probe(QUERY, "%x,%x,%x" % (FONT, IID, FONT + 4), world(), font(vtable=VT_OWN), mem((IID, iid)))

    # ---- the lists of caches ----
    def chain(*devices, **k):
        """caches at S1, S4, S5 with these devices, linked in that order"""
        at = (CACHE, CACHE2, CACHE3)
        d = {}
        for q, dev in enumerate(devices):
            d.update(cache(at[q], device=dev, refs=R.choice((1, 2, 0x7FFFFFFF)), next=at[q + 1] if q + 1 < len(devices) else 0, **k))
        return d, (at[0] if devices else 0)

    for devices in ((), (DEVICE,), (DEVICE2,), (DEVICE2, DEVICE), (DEVICE2, DEVICE2, DEVICE), (DEVICE, DEVICE), (DEVICE2, DEVICE, DEVICE), (DEVICE2, DEVICE2)):
        d, head = chain(*devices)
        for device in (DEVICE, DEVICE2):
            probe(CGET, "%x,%x" % (device, OUT), world(head=head), d)
    d, head = chain(DEVICE2)
    probe(CGET, "%x,%x" % (DEVICE, OUT), world(head=head, new_fails_at=1), d)
    for k in range(1, 34):                                  # init failing at each of its calls
        for dynamic in (0, DYNAMIC):
            probe(CGET, "%x,%x" % (DEVICE, OUT), world(head=head, caps2=dynamic, fail_at=k, fail_with=R.choice(NEGATIVE)), d)
        probe(CGET, "%x,%x" % (DEVICE, OUT), world(fail_at=k, fail_with=0))

    # ---- the cache's init and textures ----
    def fresh():
        """junk as operator new leaves it, but for the textures and surfaces the constructor clears: init then makes them"""
        return mem((CACHE, junk(4) + bytes(64) + junk(24)))

    probe(CINIT, "@%x,%x" % (CACHE, DEVICE), world(), mem((CACHE, junk(44))))       # textures there already: none made
    for caps2 in (0, DYNAMIC, ALL, ALL ^ DYNAMIC, 0x10000000, 0x40000000):
        for bg in (0, ALL):
            probe(CINIT, "@%x,%x" % (CACHE, DEVICE), world(head=R.choice((0, CACHE2)), caps2=caps2, bg=bg), fresh())
    for caps2 in (0, DYNAMIC):
        for k in range(1, 34):
            for bad in (R.choice(NEGATIVE), 0, 1):
                probe(CINIT, "@%x,%x" % (CACHE, DEVICE), world(head=CACHE2, caps2=caps2, fail_at=k, fail_with=bad), fresh())
        probe(CINIT, "@%x,%x" % (CACHE, DEVICE2), world(caps2=caps2, req_w=128, req_h=64, req_fmt=26, dc=0x1234, bitmap=0x5678, selected=0x9ABC), fresh())
        # read again after a call: the device, the handles
        for k in range(1, 34):
            for name, xor in (("device", DEVICE ^ DEVICE2), ("dc", 7), ("bitmap", 7), ("width", 3), ("height", 3), ("format", 3)):
                if name in ("device", "dc") or k > 3:
                    probe(CINIT, "@%x,%x" % (CACHE, DEVICE), world(caps2=caps2, flip_at=k, flip_addr=field(name), flip_xor=xor), fresh())
    none = [0] * 8
    for dynamic in (0, DYNAMIC, 1, ALL):
        for t0 in (0, TEXTURES, 1):
            probe(CTEX, this(), world(), cache(dynamic=dynamic, textures=[t0] + none[1:], surfaces=none))
        probe(CTEX, this(), world(made=R.randrange(8)), cache(dynamic=dynamic, textures=none, surfaces=none, width=64, height=16, format=21))
        probe(CTEX, this(), world(req_w=R.randrange(1, 300), req_h=R.randrange(1, 300), req_fmt=25), cache(dynamic=dynamic, textures=none, surfaces=none))
        for k in range(1, 19):
            for bad in (R.choice(NEGATIVE), 1):
                probe(CTEX, this(), world(fail_at=k, fail_with=bad), cache(dynamic=dynamic, textures=none, surfaces=none))
        for k in range(1, 19):
            for name, xor in (("device", DEVICE ^ DEVICE2), ("dynamic", DYNAMIC), ("width", 3), ("height", 5), ("format", 6)):
                probe(CTEX, this(), world(flip_at=k, flip_addr=field(name), flip_xor=xor), cache(dynamic=dynamic, textures=none, surfaces=none))
    probe(CTEX, this(), world(), cache(textures=[0] + [0x1111] * 7, surfaces=[0x2222] * 8))

    # ---- putting down ----
    def some(k):
        """a cache with this set of things (bits of k) still there"""
        t = [TEXTURES + 0x10 * q if k >> 0 & 1 or R.random() < .3 else 0 for q in range(8)]
        s = [SURFACES + 0x10 * q if k >> 1 & 1 or R.random() < .3 else 0 for q in range(8)]
        has = lambda bit, v: v if k >> bit & 1 else 0
        return dict(textures=t, surfaces=s, before=has(2, 0x111), own=has(3, 0x222), sprite=has(4, SPRITE), device=has(5, DEVICE), dc=has(6, 0x300),
                    font_before=has(7, 0x800), bitmap_before=has(8, 0x500), bitmap=has(9, 0x400))

    for k in [0, 1023] + [1 << q for q in range(10)] + [1023 ^ (1 << q) for q in range(10)] + [R.randrange(1024) for q in range(30)]:
        v = some(k)
        if not v["device"]:
            v["before"] = v["own"] = 0                      # retail does not look at the device there
        probe(CDTOR, this(), world(head=CACHE), cache(**v))
        probe(CBACK, this(), world(), cache(**v))
        probe(CLOST, this(), world(), cache(dynamic=R.choice((0, DYNAMIC, 1)), **v))
    for q in range(8):                                      # one surface, one texture alone
        t, s = list(none), list(none)
        t[q], s[7 - q] = TEXTURES + 0x10 * q, SURFACES + 0x10 * (7 - q)
        probe(CDTOR, this(), world(), cache(textures=t, surfaces=s))
        probe(CLOST, this(), world(), cache(textures=t, surfaces=s, dynamic=DYNAMIC))
    for dynamic in (0, DYNAMIC):
        for before in (0, 0x111):
            for own in (0, 0x222):
                for sprite in (0, SPRITE):
                    probe(CLOST, this(), world(), cache(dynamic=dynamic, before=before, own=own, sprite=sprite))
                    probe(CLOST, this(), world(), cache(dynamic=dynamic, before=before, own=own, sprite=sprite, device=0))
    flips = (("device", DEVICE ^ DEVICE2), ("before", 0x333), ("own", 0x444), ("sprite", SPRITE ^ SPRITE2), ("dc", 7), ("bitmap", 7), ("bitmap_before", 7),
             ("font_before", 0x800), ("dynamic", DYNAMIC))
    for k in range(1, 26):
        for name, xor in flips:
            v = dict(font_before=0x800, dynamic=DYNAMIC)
            if name != "device" or k < 3:
                probe(CDTOR, this(), world(head=CACHE, flip_at=k, flip_addr=field(name), flip_xor=xor), cache(**v))
            if k < 20:
                probe(CLOST, this(), world(flip_at=k, flip_addr=field(name), flip_xor=xor), cache(**v))
    for name, xor in (("surfaces", SURFACES ^ (SURFACES + 0x10)), ("textures", TEXTURES ^ (TEXTURES + 0x10))):
        for k in range(1, 20):
            probe(CDTOR, this(), world(flip_at=k, flip_addr=field(name) + 4 * R.randrange(8), flip_xor=xor), cache())
            probe(CLOST, this(), world(flip_at=k, flip_addr=field(name) + 4 * R.randrange(8), flip_xor=xor), cache(dynamic=DYNAMIC))
    for n in (0, 1, 2, 3):                                  # out of the list: first, middle, last, not in it, alone, none
        d, head = chain(*[DEVICE] * n)
        for me in (CACHE, CACHE2, CACHE3):
            own = {} if me in (CACHE, CACHE2, CACHE3)[:n] else cache(me, next=R.choice((0, CACHE)))
            probe(CDTOR, this(me), world(head=head), d, own)
    for flags in (0, 1, 2, 3, ALL - 1, ALL):
        d, head = chain(DEVICE2, DEVICE, DEVICE2)
        probe(CDELETE, "@%x,%x" % (CACHE2, flags), world(head=head), d)
        probe(CDELETE, "@%x,%x" % (CACHE, flags), world(head=CACHE), cache(**some(R.randrange(1024) | 32)))
    for refs in (1, 2, 3, 0, 0x80000000, ALL):
        probe(CRELEASE, this(), world(head=CACHE), cache(refs=refs))

    # ---- Begin, End ----
    for begun in (0, 1, 7, ALL):
        for before in (0, 0x111):
            for own in (0, 0x222):
                probe(CBEGIN, this(), world(), cache(begun=begun, before=before, own=own))
                probe(BEGIN, i(FONT), world(), font(), cache(begun=begun, before=before, own=own))
        probe(CEND, this(), world(), cache(begun=begun, before=R.choice((0, 0x111))))
        probe(END, i(FONT), world(), font(cache=CACHE2), cache(CACHE2, begun=begun))
        probe(BEGIN, i(FONT), world(), font(cache=CACHE2), cache(CACHE2, begun=begun, before=0))
    for k in range(1, 12):
        probe(CBEGIN, this(), world(fail_at=k, fail_with=R.choice(NEGATIVE + POSITIVE)), cache(before=0, own=0))
        probe(CEND, this(), world(fail_at=k, fail_with=R.choice(NEGATIVE + POSITIVE)), cache(begun=1))
        for name, xor in (("device", DEVICE ^ DEVICE2), ("sprite", SPRITE ^ SPRITE2), ("before", 0x333), ("own", 0x444), ("begun", 1)):
            probe(CBEGIN, this(), world(flip_at=k, flip_addr=field(name), flip_xor=xor), cache(before=0, own=0))
            probe(CBEGIN, this(), world(flip_at=k, flip_addr=field(name), flip_xor=xor), cache())
            probe(CEND, this(), world(flip_at=k, flip_addr=field(name), flip_xor=xor), cache(begun=1))

    # ---- OnLostDevice, OnResetDevice ----
    for dynamic in (0, DYNAMIC):
        probe(LOST, i(FONT), world(), font(cache=CACHE2), cache(CACHE2, dynamic=dynamic))
        probe(RESET, i(FONT), world(), font(cache=CACHE2), cache(CACHE2, dynamic=dynamic, textures=none, surfaces=none))
        probe(RESET, i(FONT), world(), font(), cache(dynamic=dynamic))
        probe(RESET, i(FONT), world(fail_at=2), font(), cache(dynamic=dynamic, textures=none, surfaces=none))

    # ---- the font's life ----
    def linked(cache_refs=1, **k):
        return {**cache(refs=cache_refs, **k)}

    for handle in (0, 0x600):
        for device in (0, DEVICE, DEVICE2):
            for c in (0, CACHE):
                for refs in (1, 2):
                    probe(DTOR, this(FONT), world(head=CACHE), font(vtable=0x12345678, handle=handle, cache=c, device=device), linked(refs, font_before=R.choice((0, 0x800))))
    for k in range(1, 6):                                   # read again: the cache after the old font is back, handle and device after that
        probe(DTOR, this(FONT), world(head=CACHE, flip_at=k, flip_addr=FONT + 0x48, flip_xor=CACHE ^ CACHE2), font(), cache(refs=3, font_before=0x800, next=CACHE2), cache(CACHE2, refs=5))
        probe(DTOR, this(FONT), world(head=CACHE, flip_at=k, flip_addr=FONT + 8, flip_xor=0x33), font(), linked(2, font_before=0x800))
        probe(DTOR, this(FONT), world(head=CACHE, flip_at=k, flip_addr=FONT + 0x4C, flip_xor=DEVICE ^ DEVICE2), font(), linked(2, font_before=0x800))
    for flags in (0, 1, 2, 3, ALL - 1, ALL):
        for device in (0, DEVICE):
            probe(DELETE, "@%x,%x" % (FONT, flags), world(head=CACHE), font(device=device), linked(2))
    for refs in (1, 2, 3, 0, 0x80000000, ALL):
        probe(RELEASE, i(FONT), world(head=CACHE), font(refs=refs), linked(2, font_before=0x800))

    lf = lambda: mem((LOGFONT, logfont()))
    d, head = chain(DEVICE)
    for device, at, out in ((0, LOGFONT, OUT), (DEVICE, 0, OUT), (DEVICE, LOGFONT, 0), (0, 0, 0), (DEVICE, LOGFONT, OUT), (DEVICE2, LOGFONT, OUT + 4)):
        probe(CREATEI, "%x,%x,%x" % (device, at, out), world(head=head), d, lf())
    probe(CREATEI, "%x,%x,%x" % (DEVICE, LOGFONT, OUT), world(head=head, new_fails_at=1), d, lf())
    probe(CREATEI, "%x,%x,%x" % (DEVICE, LOGFONT, OUT), world(new_fails_at=2), lf())
    for k in range(1, 36):
        probe(CREATEI, "%x,%x,%x" % (DEVICE, LOGFONT, OUT), world(fail_at=k, fail_with=R.choice((0, 0x80004005)), caps2=R.choice((0, DYNAMIC))), lf())
    for k in (1, 2):
        probe(CREATEI, "%x,%x,%x" % (DEVICE, LOGFONT, OUT), world(head=head, fail_at=k, fail_with=0), d, lf())

    for device, at in ((0, LOGFONT), (DEVICE, 0), (0, 0)):
        probe(INIT, "@%x,%x,%x" % (FONT, device, at), world(head=head), d, lf(), mem((FONT, junk(22))))
    for device in (DEVICE, DEVICE2):
        for h_ in (0x600, 0, ALL):
            probe(INIT, "@%x,%x,%x" % (FONT, device, LOGFONT), world(head=head, font=h_), d, lf(), mem((FONT, junk(22))))
    probe(INIT, "@%x,%x,%x" % (FONT, DEVICE, LOGFONT), world(new_fails_at=1), lf(), mem((FONT, junk(22))))
    for k in (1, 2):
        probe(INIT, "@%x,%x,%x" % (FONT, DEVICE, LOGFONT), world(head=head, flip_at=k, flip_addr=FONT + 8, flip_xor=5), d, lf(), mem((FONT, junk(22))))
    for src in (FONT + 8, FONT + 0x10):                     # the LOGFONT copied over itself, forwards
        probe(INIT, "@%x,%x,%x" % (FONT, DEVICE, src), world(head=head), d, mem((FONT, junk(22))))

    for hfont, out, dev in ((0x600, OUT, DEVICE), (0, OUT, DEVICE2), (0x123, 0, DEVICE), (0x600, OUT, 0)):
        probe(CREATE, "%x,%x,%x" % (dev, hfont, out), world(head=head), d)
    probe(CREATE, "%x,600,%x" % (DEVICE, OUT), world(head=head, fail_at=1, fail_with=0), d)
    for k in range(2, 6):
        probe(CREATE, "%x,600,%x" % (DEVICE, OUT), world(head=head, fail_at=k, fail_with=0), d)

    # ---- DrawText ----
    TEXT_ARGS = dict(text=TEXT, count=5, rect=(3, 7, 43, 19), flags=0, colour=0xFF123456)

    def draw(flags=0, rect=(3, 7, 43, 19), calc=(20, 6), wide=None, text=TEXT, count=5, colour=None, via=None, font_=0x600, head=0, extra=None, k=None, **c):
        colour = R.getrandbits(32) if colour is None else colour
        knobs = dict(calc_w=calc[0] & ALL, calc_h=calc[1] & ALL)
        knobs.update(k or {})
        box = mem((RECT, W(*rect))) if rect is not None else {}
        r = RECT if rect is not None else 0
        if via:
            probe(via, ",".join(map(i, (FONT, text, count, r, flags, colour))), world(head=head, **knobs), font(), cache(**c), box, extra or {})
        else:
            probe(CDRAW, "@%x,%x,%x,%x,%x,%x,%x,%x" % (CACHE, font_, text, count & ALL, r, flags & ALL, colour, wide or 0), world(head=head, **knobs), cache(**c), box, extra or {})

    # every flag combination against text smaller, equal and larger than the rectangle (40 x 12)
    sizes = [(w, h) for w in (20, 40, 52) for h in (6, 12, 17)]
    for bits in range(64):
        flags = sum(v for q, v in enumerate((1, 2, 4, 8, 0x100, 0x400)) if bits >> q & 1)
        for q, calc in enumerate(sizes):
            junk_bits = R.choice((0, 0, 0x10, 0x20, 0x8000, 0xFFFF0800 & ~0x400))
            draw(flags | junk_bits, calc=calc, begun=R.randrange(2), width=R.choice((16, 64)), height=R.choice((4, 16)), dynamic=0 if q & 1 else DYNAMIC, k=dict(calc_l=R.choice((0, 5, ALL - 2)), calc_t=R.choice((0, 9))))
    # places left of and above the screen, centres of negative sums, rectangles far out and inside out
    for l, t in ((-30, -9), (-21, 0), (0, -7), (-1, -1), (0x7FFFFF00, 3), (3, 0x7FFFFF00), (-0x80000000, -0x80000000), (2000, 1100), (16777217, 33554433)):
        for flags in (0, 1, 2, 4, 8, 5, 10, 0x105, 0x10A):
            draw(flags, rect=(l & ALL, t & ALL, (l + 40) & ALL, (t + 12) & ALL), calc=R.choice(((20, 6), (52, 17), (41, 13))), width=64, height=16)
    for flags in (0, 1, 2, 4, 8, 5, 0x400, 0x401, 0x40A, 0x405):
        for rect in ((40, 12, 3, 7), (3, 7, 3, 19), (3, 7, 43, 7), (3, 7, 3, 7), (9, 9, 2, 30)):
            draw(flags, rect=rect, calc=(21, 7))
    for flags in (0x100, 0x105, 0x10A):                     # no clipping: the rectangle's size does not matter
        for rect in ((3, 7, 4, 8), (3, 7, 3, 7), (40, 12, 3, 7)):
            draw(flags, rect=rect, calc=(33, 9))
    for q in range(120):                                    # odd differences: halves that round
        l, t = R.randrange(-60, 60), R.randrange(-60, 60)
        w, h = R.randrange(0, 41), R.randrange(0, 13)
        draw(R.choice((1, 4, 5, 9, 6, 0x101, 0x104)), rect=(l & ALL, t & ALL, (l + w) & ALL, (t + h) & ALL), calc=(R.randrange(0, 45), R.randrange(0, 14)), width=64, height=16)
    # nothing to draw, nothing to draw it with
    for text, rect in ((0, (3, 7, 43, 19)), (TEXT, None), (0, None)):
        for wide in (0, 1):
            draw(rect=rect, text=text, wide=wide)
    for calc in ((0, 0), (0, 6), (20, 0), (1, 1), (1, 6), (20, 1)):
        for begun in (0, 1):
            draw(calc=calc, begun=begun)
            draw(0x100, calc=calc, begun=begun, format=22)
    # tiles: more than one each way, a cut last one, the textures' eight taken in turn and round
    for current in (0, 1, 6, 7, 3):
        for dynamic in (0, DYNAMIC, 1):
            for fmt in (21, 22):
                draw(rect=(3, 7, 93, 29), calc=(R.choice((65, 70, 90, 100)), R.choice((17, 22, 25))), current=current, dynamic=dynamic, format=fmt, bits_format=21,
                     width=R.choice((16, 32, 64)), height=R.choice((8, 16)), bw=128, bh=32, k=dict(dib_size=0x4000, lock_size=0x1200, pitch=0x110))
    for width, height in ((1, 1), (7, 3), (20, 6), (21, 7), (19, 5), (10, 2), (64, 16)):
        for fmt in (21, 22, 25, 26):
            draw(calc=(20, 6), width=width, height=height, format=fmt, current=R.randrange(8), bits_format=R.choice((21, 22)), k=dict(pitch=4 * width + R.choice((0, 4, 16, 36)), lock_size=min(0x200, (4 * width + 36) * height + 0x40)))
    for bw in (64, 65, 31, 21, 20):
        for calc in ((20, 6), (21, 7), (13, 5)):
            draw(calc=calc, bw=bw, bh=R.choice((8, 32)), format=R.choice((21, 22)), bits_format=21)
    # the DIB grows: by halves, only when one side is larger, kept when GDI gives none
    for bw, bh in ((8, 8), (20, 6), (19, 6), (20, 5), (40, 12), (39, 12), (40, 11), (2, 2), (3, 9), (9, 3), (64, 4), (4, 32)):
        for calc in ((20, 6), (40, 12), (37, 11)):
            draw(bw=bw, bh=bh, calc=calc, format=R.choice((21, 22)), k=dict(dib_size=0x1800))
    for q in range(60):
        bw, bh = R.randrange(2, 70), R.randrange(2, 24)
        draw(0x100, bw=bw, bh=bh, calc=(R.randrange(1, 90), R.randrange(1, 24)), width=32, height=16, k=dict(dib_size=0x4000, lock_size=0x900, pitch=0x90))
    for k in (1, 2, 3, 4, 5, 6):
        for bad in (0, 1, 0x80004005):
            draw(bw=8, bh=4, k=dict(fail_at=k, fail_with=bad))
    for bitmap in (0, 0x1234):
        draw(bw=8, bh=4, bitmap=0x999, k=dict(bitmap=bitmap, drawn=7))
    # another depth in the header: retail takes the header's (GDI never writes it: only a made-up one)
    for depth in (24, 8, 16, 31, 33, 0x40, 4):
        for fmt in (21, 22):
            draw(calc=(20, 6), format=fmt, bits_format=21, extra=mem((CACHE + 0x7C, W(depth << 16 | 1))), k=dict(dib_size=0x1000))
            draw(0x100, calc=(13, 5), format=fmt, bw=16, extra=mem((CACHE + 0x7C, W(depth << 16 | 1))), k=dict(dib_size=0x1000))
            draw(calc=(20, 6), bw=4, bh=4, format=fmt, extra=mem((CACHE + 0x7C, W(depth << 16 | 1))))
    # rows that are no whole dwords (8 and 24 bits with an odd width): the pitch rounds up
    for depth, bw in ((8, 65), (8, 66), (8, 67), (24, 67), (24, 65), (24, 66)):
        for fmt in (21, 22):
            draw(calc=(20, 6), format=fmt, bw=bw, extra=mem((CACHE + 0x7C, W(depth << 16 | 1))), k=dict(dib_size=0x1000))
    # a locked texture with no pitch: no row is written
    for pitch in (0, 1, 4):
        draw(calc=(20, 6), k=dict(pitch=pitch))
    # empty DIB rows: bits past the end
    for bits, bh in ((ALL - 0xFF, 32), (ALL - 3, 8)):
        draw(calc=(20, 6), bits=bits, format=22, bw=64, bh=bh, width=64, k=dict(fail_at=3, fail_with=0x80004005))
    # the old font is remembered once
    for before in (0, 0x800):
        for selected in (0x700, 0):
            draw(font_before=before, k=dict(selected=selected), font_=R.getrandbits(32))
            draw(0x400, font_before=before, k=dict(selected=selected))
    for count in (-1, 0, 1, 33):
        draw(count=count)
    # each call failing, with every depth of the loop
    for fmt in (21, 22):
        for begun in (0, 1):
            for dynamic in (0, DYNAMIC):
                for n in range(1, 36):
                    draw(rect=(3, 7, 43, 19), calc=(36, 10), format=fmt, begun=begun, dynamic=dynamic, current=R.choice((0, 7)),
                         k=dict(fail_at=n, fail_with=R.choice((0x80004005, 0x80004005, 0x80000000, 1, 0))))
    # what is read again after a call changed under it
    flips = (("device", DEVICE ^ DEVICE2), ("current", 1), ("sprite", SPRITE ^ SPRITE2), ("dc", 7), ("dynamic", DYNAMIC), ("format", 21 ^ 22), ("width", 2), ("height", 1),
             ("bits", 0x40), ("bits_format", 3), ("bw", 16), ("bh", 1), ("planes", 0x00380000), ("font_before", 0x800), ("begun", 1), ("before", 0x333), ("own", 0x444), ("bitmap", 7))
    for n in range(1, 30):
        for name, xor in flips:
            fmt = R.choice((21, 22))
            draw(rect=(3, 7, 43, 19), calc=(36, 10), format=fmt, current=R.randrange(2), dynamic=R.choice((0, DYNAMIC)), begun=0,
                 bw=R.choice((64, 64, 8)), k=dict(flip_at=n, flip_addr=field(name), flip_xor=xor, dib_size=0x1400))
        for name, xor in (("surfaces", SURFACES ^ (SURFACES + 0x10)), ("textures", TEXTURES ^ (TEXTURES + 0x10))):
            draw(rect=(3, 7, 43, 19), calc=(36, 10), format=R.choice((21, 22)), k=dict(flip_at=n, flip_addr=field(name), flip_xor=xor))
    # ---- wide text ----
    wide_text = mem((TEXT, "Chantelise".encode("utf-16-le") + b"\0\0"))
    for platform in (0, 1, 2, 3, ALL):
        for nbytes in (0, 1, 3, 4, 5, 33, 48):
            draw(R.choice((0, 0x400, 1)), wide=1, count=R.choice((-1, 0, 5, 10)), extra=wide_text, k=dict(platform=platform, nbytes=nbytes, bg=R.choice((0, 2, ALL))))
    for wide in (2, ALL):
        for platform in (1, 2):
            draw(wide=wide, extra=wide_text, k=dict(platform=platform))
    for k in range(1, 8):
        for platform in (1, 2):
            draw(wide=1, extra=wide_text, k=dict(platform=platform, fail_at=k, fail_with=0))
    # through the interface: what the two methods hand on
    for via in (DRAWA, DRAWW):
        for q in range(8):
            draw(R.choice((0, 1, 0x400, 0x105)), via=via, count=R.choice((-1, 3, 7)), extra=wide_text if via == DRAWW else None, k=dict(platform=R.choice((1, 2))))
        draw(via=via, rect=None)
        draw(via=via, text=0)
    return P
