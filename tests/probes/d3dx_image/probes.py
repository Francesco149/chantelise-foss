"""d3dx_image's probes: every reader on made-up files, the loader over made-up readers, the PNG reader over a made-up libpng (system.c).
Every file is made here, small (a few pixels a side); no size in this file comes out of a made-up header: the heap stand-in refuses a
big one, and a picture that claims to be huge only meets retail's checks or that refusal."""
import os
import struct

import checks
from probelib import *

OBJ, INFO, PNGS, PNGI = S1, S2, S3, S4
POOL = 0x9C3C368 + 17068 * 3 + 0x94                        # an unused save slot and a half behind probelib's
HEAP, HEAP_SIZE = POOL, 0x3000
FILE = POOL + 0x3400                                       # the file being read
PAL, TRANS, OBJS = POOL + 0x4800, POOL + 0x4C00, POOL + 0x5000
PAD = b"\x00\x01" * 24                                     # behind every file: what an RLE reader that runs past it takes as "end of bitmap"
DDS_TABLE = 0x533d68
W16 = lambda *v: b"".join(struct.pack("<H", x & 0xffff) for x in v)


def fourcc(s):
    return struct.unpack("<I", s.encode())[0]


def make(build):
    P = Probes(113)
    R, add = P.random, P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build)
    at = lambda name: system.sym["c_" + name]
    to = lambda va, name: jump(va, at(name))
    HEAPED = {**to(0x4C2132, "new"), **to(0x4C20EC, "delete")}
    data = lambda n: bytes(R.randrange(256) for _ in range(n))

    def sy(**f):
        v = {k: 0 for k in range(64)}
        v.update({2: HEAP, 5: HEAP_SIZE, 50: OBJ})
        v.update({int(k[1:]): x for k, x in f.items()})
        return {H: SEED, **system.pokes, **HEAPED, **{FS + 4 * k: i(x) for k, x in v.items()}}

    def noise(va, n, seed=0):
        return mem((va, W(*(0xA5000000 + (seed << 16) + 0x101 * k + 0xC7 for k in range(n)))))

    def image(load=1, **f):
        """the image at OBJ: noise but for +0x40 and the offsets given (o4=..)"""
        d = noise(OBJ, 21, 6)
        d[OBJ + 0x40] = i(load)
        for k, v in f.items():
            d[OBJ + int(k[1:], 16)] = i(v)
        return d

    def reader(va, blob, size=None, load=1, fs=None, obj=None, pad=PAD, pokes=()):
        d = {**sy(**(fs or {})), **image(load, **(obj or {})), **mem((FILE, blob + pad)), **dict(pokes)}
        add(va, f"@{OBJ:x},{i(FILE)},{len(blob) if size is None else size & 0xffffffff:x}", d)

    # ---- CImage: the constructor, the two destructors ----
    for k in range(3):
        add(0x49968a, f"@{OBJ:x}", noise(OBJ, 21, k))
        add(0x49968a, f"@{OBJ + 4 * k:x}", noise(OBJ, 30, k))

    BLK = lambda k: POOL + 0x100 * k
    CHILD = lambda k: OBJS + 0x60 * k

    def node(va, pix=0, pal=0, own_p=0, own_q=0, mip=0, face=0, seed=1):
        d = noise(va, 21, seed)
        for off, v in ((4, pix), (8, pal), (0x38, own_p), (0x3c, own_q), (0x4c, mip), (0x50, face)):
            d[va + off] = i(v)
        return d

    for pix in (0, BLK(1)):
        for pal in (0, BLK(2)):
            for own_p in (0, 1, 0x100):
                for own_q in (0, 1, 0x100):
                    add(0x4996a3, f"@{OBJ:x}", {**sy(), **node(OBJ, pix, pal, own_p, own_q)})
    for mip in (0, 1):
        for face in (0, 1):
            d = {**sy(), **node(OBJ, BLK(1), BLK(2), 1, 1, CHILD(0) if mip else 0, CHILD(2) if face else 0)}
            d.update(node(CHILD(0), BLK(3), 0, 1, 0, CHILD(1), 0, 2))
            d.update(node(CHILD(1), BLK(4), BLK(5), 1, 1, seed=3))
            d.update(node(CHILD(2), BLK(6), BLK(7), 1, 1, CHILD(3), CHILD(4), 4))
            d.update(node(CHILD(3), 0, BLK(8), 0, 1, seed=5))
            d.update(node(CHILD(4), BLK(9), 0, 1, 0, seed=6))
            add(0x4996a3, f"@{OBJ:x}", d)
    for flags in (0, 1, 2, 3, 0x100, 0x101):
        for obj in (OBJ, CHILD(1)):
            add(0x4996fc, f"@{obj:x},{flags:x}", {**sy(), **to(0x4996a3, "dtor"), **node(obj, BLK(1), BLK(2), 1, 1)})

    # ---- the loader over made-up readers ----
    READERS = {**to(0x49b134, "bmp"), **to(0x499e70, "jpg"), **to(0x49a0e0, "tga"), **to(0x49a85d, "png"), **to(0x49adf3, "dds"), **to(0x49a587, "ppm"),
               **to(0x499718, "dib"), **to(0x4996fc, "del_image"), **to(0x49347d, "code16")}
    ORDER = (0, 5, 4, 1, 3, 2, 6)
    FAILS = (0x80004005, 0x8007000e, 0x80004001, 0xffffffff, 0x80000000)

    def chains(mips, faces, seed=7):
        """mips levels under the image and under each face hanging off it; returns the pokes, the first child, the next face"""
        d, k = {}, 0

        def chain(n):
            nonlocal k
            first = 0
            for j in reversed(range(n)):
                va = CHILD(k)
                k += 1
                d.update(node(va, mip=first, seed=seed + k))
                for off, v in ((0xc, 10 + k), (0x10, 20 + k), (0x14, 30 + k)):
                    d[va + off] = i(v)
                first = va
            return first
        child = chain(mips)
        face = 0
        for j in reversed(range(faces)):
            va = CHILD(k)
            k += 1
            sub = chain(mips if j % 2 == 0 else mips - 1 if mips else 0)
            d.update(node(va, mip=sub, face=face, seed=seed + k))
            for off, v in ((0xc, 40 + k), (0x10, 50 + k), (0x14, 60 + k)):
                d[va + off] = i(v)
            face = va
        return d, child, face

    def load(results, effects=None, info=INFO, want=1, mips=0, faces=0, fmt=0x15, size=(5, 3, 2), before=None, data_=0x1234560, n=0x40):
        """results / effects: by the reader's place in the order"""
        fs = {}
        for place, id_ in enumerate(ORDER):
            fs[f"F{10 + id_}"] = results[place] if place < len(results) else FAILS[0]
            fs[f"F{20 + id_}"] = (effects or {}).get(place, 0)
        d, child, face = chains(mips, faces)
        fs.update(F60=size[0], F61=size[1], F62=size[2], F63=fmt, F64=child, F65=face)
        obj = {"o4": 0, "o8": 0, "o38": 0, "o3c": 0, "o4c": 0, "o50": 0, **(before or {})}
        pokes = {**sy(**fs), **READERS, **image(0x55, **obj), **noise(INFO, 10, 11), **d}
        add(0x49b164, f"@{OBJ:x},{i(data_)},{n:x},{i(info)},{i(want)}", pokes)

    for place in range(8):
        for want in (0, 1, 0x100):
            load([FAILS[0]] * place + [0], want=want)
            load([FAILS[0]] * place + [0], want=want, info=0)
        for effects in (1, 3, 4, 0xc, 0xf, 2, 8, 0x10, 0x20, 0x30, 0x3f, 5, 0xa):
            load([FAILS[place % 5]] * place + [0], {k: effects for k in range(place + 1)})
            load([FAILS[0]] * place + [0], {k: effects for k in range(place)}, mips=2, faces=2)
    for rc in (1, 0x7fffffff, 0, 2) + FAILS:
        load([rc])
        load([FAILS[0], rc])
    load([FAILS[0]] * 7)
    for mips in (0, 1, 3):
        for faces in (0, 1, 5):
            for info in (0, INFO):
                load([0], {0: 0x3f}, mips=mips, faces=faces, info=info)
    for fmt in (0x14, 0x36315220, 0x36315241, 0x36314c20, 0x36314c41, 0, 0xffffffff):
        load([0], fmt=fmt - 0)
    for over in (4, 8, 0x30):                               # the description over the image: its zeros are read back
        load([0], info=OBJ + over)
        load([0], info=OBJ + over, mips=2)
    for size_ in ((0, 0, 0), (0xffffffff, 0x80000000, 7)):
        load([0], size=size_, mips=1)
    # what the object held before a failed reader is freed by its flags
    for before in ({"o4": 0x555000, "o38": 1}, {"o4": 0x555000}, {"o38": 1}, {"o8": 0x666000, "o3c": 1}, {"o8": 0x666000}, {"o3c": 1},
                   {"o4c": 0x777000}, {"o50": 0x888000}, {"o4": 0x555000, "o38": 1, "o8": 0x666000, "o3c": 1, "o4c": 0x777000, "o50": 0x888000}):
        load([FAILS[0], 0], before=before)

    # ---- DIB ----
    def dib(w, h, bits, comp=0, used=0, hsize=40, pal=b"", pixels=b"", masks=None, planes=1):
        head = W(hsize, w, h) + W16(planes, bits) + W(comp, 0, 0, 0, used, 0)
        if masks is not None and hsize >= 0x6c:
            head += W(*masks)
        head = head.ljust(min(hsize, 124), b"\x31")[:max(min(hsize, 124), 40)]
        if masks is not None and hsize < 0x6c:
            head += W(*masks[:3])
        return head + pal + pixels

    def load_dib(blob, size=None, **kw):
        reader(0x499718, blob, size, **kw)

    def entries(bits, used):
        n = used if used or bits > 8 else 1 << bits
        return data(4 * min(n, 300))

    def plain(w, h, bits, used=0, extra=0, load=1, **kw):
        stride = (bits * w + 31) // 32 * 4
        pal = entries(bits, used) if bits <= 8 or used else b""
        pix = data(min(stride * abs(h), 200) + extra)
        load_dib(dib(w, h, bits, used=used, pal=pal, pixels=pix), load=load, **kw)

    for bits in (1, 4, 8, 16, 24, 32):
        for w in (0, 1, 2, 3, 4, 5, 7, 8, 9):
            for h in (1, -1, 3, -3):
                if (w + h) % 2 == 0 or w in (5, 9):
                    plain(w, h, bits)
        for h in (0, 2, -2):
            plain(5, h, bits)
            plain(0, h, bits)
        plain(5, 3, bits, load=0)
        plain(5, -3, bits, load=0)
        plain(3, 2, bits, load=0x100)
    for bits in (0, 2, 3, 5, 7, 9, 15, 17, 23, 25, 31, 33, 40, 64, 0x108, 0x110, 0x8001):
        load_dib(dib(3, 2, bits, pixels=data(64)))
        load_dib(dib(3, 2, bits, used=2, pal=data(8), pixels=data(64)))
    for bits in (1, 4, 8):
        for used in (1, 2, 16, 255, 256, 257, 300):
            plain(3, 2, bits, used=used)
            plain(3, -2, bits, used=used)
    for bits in (16, 24, 32):
        for used in (1, 3):
            plain(3, 2, bits, used=used)
    # the header: sizes, planes, compression, heights
    good = dib(3, 2, 8, pal=data(1024), pixels=data(8))
    for size in (0, 1, 0x27, 0x28, 0x29, 0x427, 0x428, 0x429, len(good), 0xffffffff, 0x80000000):
        load_dib(good, size=size)
    for hsize in (0, 0x27, 0x28, 0x29, 0x6b, 0x6c, 0x7c, 0x80000000):
        load_dib(dib(3, 2, 24, hsize=hsize, pixels=data(32)))
    load_dib(dib(3, 2, 24, hsize=0x27, pixels=data(32)), size=0x100)
    for over in (0x50, 0x1000):                            # the header longer than the file
        load_dib(good[:4].replace(good[:4], W(over)) + good[4:], size=0x40)
    for size in (0x20, 0x27, 0x28, len(dib(2, 2, 24, used=2, pixels=data(64)))):
        load_dib(W(0xfffffffc) + dib(2, 2, 24, used=2, pixels=data(64))[4:], size=size)      # the pixels' offset wraps back into the file
    for bits in (9, 7, 8):
        load_dib(dib(2, 2, bits, comp=4, pal=data(1024), pixels=data(16)))
        load_dib(dib(2, 2, bits, comp=4, pixels=data(16)))
    # rows 0x200 wide and 0x800000 high (or nearly its negative) are no bytes at all: only the sign of the height tells the ways apart
    for bits, comp in ((8, 0), (8, 1), (8, 3)):
        for h in (0x00800000, 0xff7fffff, 0x00808000, -0x00800000):
            for load in (0, 1):
                load_dib(dib(0x200, h, bits, comp=comp, pal=data(1024), pixels=bytes([4, 0x35, 0, 1])), load=load)
    for bits, widths in ((1, (16, 17, 24, 25, 31, 32, 33, 40, 63, 64, 65)), (4, (8, 10, 11, 16, 17, 24))):
        for w in widths:
            plain(w, 2, bits)
            plain(w, -2, bits)
    for used in (0x3fffffff, 0x40000000, 0x40000002, 0x80000000, 0xffffffff):       # ... and by the palette's length
        load_dib(dib(2, 2, 24, used=used, pixels=data(64)))
        load_dib(dib(2, 2, 8, used=used, pixels=data(64)), load=0)
    for planes in (0, 2, 0x101, 0xffff):
        load_dib(dib(3, 2, 24, planes=planes, pixels=data(32)))
    for comp in (1, 2, 3, 4, 5, 6, 7, 0x101, 0x80000000, 0xffffffff):
        for h in (2, -2):
            for load in (0, 1):
                load_dib(dib(3, h, 24, comp=comp, pixels=data(8) + b"\x00\x01"), load=load)
    for w, h, bits in ((0x40000000, 1, 32), (0x20000000, 8, 24), (0x80000000, 2, 16), (0x10000, 0x10000, 8), (2, 0x40000000, 8), (0xffffffff, 1, 8), (0xffffffff, 2, 4),
                       (0xfffffff9, 1, 1), (0x55555555, 3, 24), (3, 0x80000000, 4), (3, 0x80000000, 8), (4, 0x7fffffff, 32), (4, -0x7fffffff, 32), (0x400, 0x100, 8)):
        if bits == 8 or bits == 4 or bits == 1:
            for load in (0, 1):
                load_dib(dib(w, h, bits, pal=data(4 << bits), pixels=data(32)), load=load)
        else:
            for load in (0, 1):
                load_dib(dib(w, h, bits, pixels=data(32)), load=load)
    for bits in (1, 8, 24):                                # no memory, for the palette and for the pixels
        for mask in (1, 2, 3):
            plain(5, 3, bits, fs={"F1": mask})
            plain(5, -3, bits, fs={"F1": mask})

    # bit fields: every format D3DX has a name for, and each mask of it off by something
    NAMED = [(32, 0xff0000, 0xff00, 0xff, 0), (32, 0xff0000, 0xff00, 0xff, 0xff000000), (32, 0x3ff, 0xffc00, 0x3ff00000, 0xc0000000),
             (32, 0xffff, 0xffff0000, 0, 0), (24, 0xff0000, 0xff00, 0xff, 0), (16, 0xff, 0xff, 0xff, 0xff00), (16, 0xf800, 0x7e0, 0x1f, 0),
             (16, 0x7c00, 0x3e0, 0x1f, 0), (16, 0x7c00, 0x3e0, 0x1f, 0x8000), (16, 0xf00, 0xf0, 0xf, 0xf000), (16, 0xf00, 0xf0, 0xf, 0), (16, 0xe0, 0x1c, 3, 0xff00)]
    ALPHAS = (0, 1, 0x8000, 0xf000, 0xff00, 0xff000000, 0xc0000000, 0x8001, 0x7fff)
    for bits, r, g, b, a in NAMED:
        for hsize in (0x28, 0x6b, 0x6c, 0x7c):
            for load in (0, 1):
                if hsize in (0x28, 0x6c) or load:
                    load_dib(dib(5, 2, bits, comp=3, hsize=hsize, masks=(r, g, b, a), pixels=data(48)), load=load)
        load_dib(dib(3, -2, bits, comp=3, masks=(r, g, b, a), pixels=data(48)))
        for k in range(4):
            values = [r, g, b, a]
            for v in (values[k] ^ 1, values[k] ^ 0x80000000, 0, values[k] + 1, values[k] - 1) + (ALPHAS if k == 3 else ()):
                m = list(values)
                m[k] = v & 0xffffffff
                load_dib(dib(2, 2, bits, comp=3, hsize=0x6c, masks=m, pixels=data(24)), load=0)
    for bits in (1, 4, 8, 15, 17, 23, 25, 31, 33):
        load_dib(dib(2, 2, bits, comp=3, hsize=0x6c, masks=(0xff0000, 0xff00, 0xff, 0), pixels=data(24)))
    for bits in (1, 4, 8, 15, 17, 23, 25, 31, 33, 0):       # a 16-bit format's masks under a depth that is none
        for other, r, g, b, a in NAMED:
            if other == 16:
                load_dib(dib(2, 2, bits, comp=3, hsize=0x6c, masks=(r, g, b, a), pixels=data(24)), load=0)
    for bits in (16, 24, 32):                              # masks of another depth
        for other, r, g, b, a in NAMED:
            if other != bits:
                load_dib(dib(2, 2, bits, comp=3, hsize=0x6c, masks=(r, g, b, a), pixels=data(24)), load=0)

    # run length coding
    def rle(bits, stream, w, h, size=None, **kw):
        comp = 1 if bits == 8 else 2
        load_dib(dib(w, h, bits, comp=comp, pal=data(4 << bits), pixels=bytes(stream)), size=size, **kw)

    def ops(bits, w, seed):
        out = bytearray()
        for _ in range(R.randrange(1, 9)):
            kind = R.randrange(6)
            if kind == 0:
                out += bytes([0, 0])
            elif kind == 1:
                out += bytes([R.randrange(1, w + 4), R.randrange(256)])
            elif kind == 2:
                out += bytes([0, 2, R.randrange(0, 4), R.randrange(0, 3)])
            else:
                n = R.randrange(3, 14)
                used = n if bits == 8 else (n + 1) // 2
                out += bytes([0, n]) + data(used + (used & 1))
        return out + b"\x00\x01"

    for bits in (4, 8):
        for n in range(1, 14):
            rle(bits, [n, 0x5a, 0, 0, n, 0xc3, 0, 1], 7, 4)
        for n in range(3, 16):
            rle(bits, bytes([0, n]) + data(24)[:((n if bits == 8 else (n + 1) // 2) + 1) & ~1] + bytes([2, 0x17, 0, 0, 3, 0x2b, 0, 1]), 9, 4)
        for dx, dy in ((0, 0), (1, 0), (0, 1), (3, 1), (2, 2), (5, 0), (0xff, 0), (0, 3)):
            rle(bits, [2, 0x41, 0, 2, dx, dy, 2, 0x52, 0, 0, 3, 0x63, 0, 2, 1, 1, 1, 0x74, 0, 1], 6, 4)
        for w, h in ((5, 1), (5, 3), (8, 2), (1, 5), (4, 0)):
            rle(bits, [w, 0x12, 0, 0] * 3 + [0, 1], w, h)
            rle(bits, [3, 0x34, 0, 0, 0, 0, 2, 0x56, 0, 1], w, h)
        rle(bits, [0, 1], 5, 3)
        rle(bits, [2, 0x11, 0, 1, 3, 0x22, 0, 0, 3, 0x23, 0, 1], 5, 3)              # nothing behind the end is read
        rle(bits, [0, 1, 0, 2, 1, 0, 5, 0x24, 0, 1], 5, 3)
        rle(bits, [9, 0x9a, 9, 0x9b, 0, 0, 1, 1, 0, 1], 5, 3)                       # runs over the line's and the buffer's end
        rle(bits, [2, 0x11, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0x22, 0, 1], 5, 2)           # below the buffer by ends of lines
        rle(bits, [4, 0x33], 5, 3, size=40 + (4 << bits))                           # no end: it reads on
        for k in range(60):
            w, h = R.randrange(1, 9), R.randrange(1, 5)
            rle(bits, ops(bits, w, k), w, h)
        rle(bits, [3, 0x44, 0, 1], 5, 3, load=0)
        rle(bits, [3, 0x44, 0, 1], 5, 3, fs={"F1": 2})
    for bits in (1, 16, 24, 32):                           # the coding under another depth's header
        for comp in (1, 2):
            load_dib(dib(6, 3, bits, comp=comp, pal=data(8) if bits == 1 else b"", pixels=bytes([4, 0x21, 0, 0, 0, 5]) + data(6) + b"\x00\x01"))

    # ---- BMP ----
    def bmp(blob, size=None, magic=b"BM", claimed=None, load=1):
        inner = blob
        head = magic + W(len(inner) + 14 if claimed is None else claimed, 0, 54)
        full = head + inner
        reader(0x49b134, full, size, load=load, pokes=to(0x499718, "dib"))

    INNER = dib(3, 2, 24, pixels=data(24))
    for magic in (b"BM", b"BA", b"MB", b"\x00\x00", b"bm"):
        bmp(INNER, magic=magic)
    for claimed in (0, 13, 14, len(INNER) + 13, len(INNER) + 14, len(INNER) + 15, 0x80000000, 0xffffffff):
        bmp(INNER, claimed=claimed)
    for size in (0, 1, 2, 5, 6, 13, 14, 15, len(INNER) + 13, len(INNER) + 14, len(INNER) + 15, 0xffffffff, 0x80000000):
        bmp(INNER, size=size, claimed=13)
        bmp(INNER, size=size)
    for load in (0, 1):
        bmp(INNER, load=load)

    # ---- TGA ----
    def tga(kind=2, depth=24, w=3, h=2, desc=0, ident=b"", cmap=0, first=0, length=0, cbits=0, palette=b"", pixels=None, idlen=None):
        head = bytes([len(ident) if idlen is None else idlen, cmap, kind]) + W16(first, length) + bytes([cbits]) + W16(7, 9, w, h) + bytes([depth, desc])
        if pixels is None:
            pixels = data(min(w * h, 100) * ((depth + 7) // 8))
        return head + ident + palette + pixels

    def load_tga(blob, size=None, **kw):
        reader(0x49a0e0, blob, size, **kw)

    def mapped(length, cbits, first=0):
        return dict(cmap=1, first=first, length=length, cbits=cbits, palette=data(length * ((cbits + 7) // 8)))

    def packets(w, h, bytes_, lines=1.0):
        out, left = bytearray(), int(w * h * lines + 0.5)
        while left > 0:
            n = R.randrange(1, max(2, min(w + 3, left + 2)))
            if R.randrange(2):
                out += bytes([0x80 | (n - 1)]) + data(bytes_)
            else:
                out += bytes([n - 1]) + data(n * bytes_)
            left -= n
        return bytes(out)

    for depth in (15, 16, 24, 32):
        for desc in (0, 0x10, 0x20, 0x30, 8, 0x28, 0xc0, 0x0f, 0xef):
            load_tga(tga(2, depth, desc=desc, w=3, h=3))
            load_tga(tga(10, depth, desc=desc, w=3, h=3, pixels=packets(3, 3, (depth + 7) // 8)))
    for desc in (0, 0x10, 0x20, 0x30):
        for kind, kw in ((3, {}), (1, mapped(4, 24))):
            load_tga(tga(kind, 8, desc=desc, w=4, h=3, **kw))
            load_tga(tga(kind + 8, 8, desc=desc, w=4, h=3, pixels=packets(4, 3, 1), **kw))
    for kind in (2, 10):
        for w, h in ((1, 1), (1, 4), (4, 1), (5, 2), (9, 3)):
            for desc in (0, 0x20, 0x10, 0x30):
                pix = packets(w, h, 3) if kind == 10 else None
                load_tga(tga(kind, 24, w=w, h=h, desc=desc, pixels=pix))
    for k in range(60):                                    # runs that cross lines, both ways
        w, h, depth = R.randrange(1, 7), R.randrange(1, 5), R.choice([8, 16, 24, 32])
        kind = 11 if depth == 8 else 10
        load_tga(tga(kind, depth, w=w, h=h, desc=R.choice([0, 0x10, 0x20, 0x30]), pixels=packets(w, h, depth // 8)))
    for head in (0x7f, 0xff, 0x80, 0x00):                  # the longest and shortest packets
        for desc in (0x20, 0x30, 0, 0x10):
            load_tga(tga(11, 8, w=16, h=12, desc=desc, pixels=bytes([head]) + data(128 if head == 0x7f else 1) + (bytes([0xff]) + data(1)) * 2))
    for kind in (0, 4, 5, 6, 7, 8, 12, 13, 14, 15, 16, 32, 0x82):
        load_tga(tga(kind, 24))
    for kind in (1, 2, 3, 9, 10, 11):
        for depth in (0, 1, 4, 7, 8, 9, 14, 15, 16, 17, 23, 24, 25, 31, 32, 33, 40, 128, 255):
            kw = mapped(2, 24) if kind & 3 == 1 else {}
            load_tga(tga(kind, depth, w=1, h=1, pixels=data(40), **kw), load=0 if depth % 8 else 1)
            load_tga(tga(kind, depth, w=2, h=1, pixels=data(80), **kw))
    for cmap in (0, 1, 2, 3, 0x80, 0x81, 0xff):
        for kind in (1, 2, 3):
            load_tga(tga(kind, 8 if kind != 2 else 24, cmap=cmap, length=2, cbits=24, palette=data(6)))
    for cbits in (0, 1, 7, 8, 9, 14, 15, 16, 17, 23, 24, 25, 31, 32, 33, 255):
        load_tga(tga(2, 24, cmap=1, length=2, cbits=cbits, palette=data(2 * ((cbits + 7) // 8))))
        load_tga(tga(1, 8, cmap=1, length=3, cbits=cbits, palette=data(3 * ((cbits + 7) // 8)), w=3, h=2))
        load_tga(tga(2, 24, cmap=0, length=2, cbits=cbits, palette=data(2 * ((cbits + 7) // 8))))
    for cbits in (15, 16, 24, 32):
        for first, length in ((0, 1), (0, 4), (1, 3), (5, 2), (0, 16), (3, 0), (0, 0)):
            load_tga(tga(1, 8, w=2, h=2, **mapped(length, cbits, first)))
        for k in range(6):
            load_tga(tga(9, 8, w=5, h=2, pixels=packets(5, 2, 1), **mapped(12, cbits, R.randrange(4))))
        load_tga(tga(1, 8, w=2, h=2, **mapped(3, cbits)), load=0)
    for first, length in ((0, 255), (0, 256), (1, 255), (1, 256), (0, 257), (255, 1), (256, 0), (256, 1), (0xffff, 0xffff), (0x100, 0)):
        for load in (0, 1):
            n = min(length, 260)
            load_tga(tga(1, 8, cmap=1, first=first, length=length, cbits=16, palette=data(2 * n), w=1, h=1), load=load)
    for ident in (b"", b"x", b"hello", b"z" * 40):
        for kind in (2, 10):
            pix = None if kind == 2 else packets(3, 2, 3)
            load_tga(tga(kind, 24, ident=ident, pixels=pix))
            load_tga(tga(kind, 24, ident=ident, pixels=pix, desc=0x20))
    for idlen in (1, 5, 200, 255):
        blob = tga(2, 24, idlen=idlen, pixels=data(18))
        load_tga(blob)
        for size in (18, 18 + idlen - 1, 18 + idlen, 18 + idlen + 1):
            load_tga(blob, size=size)
    for w, h in ((0, 2), (2, 0), (0, 0), (0x100, 1), (1, 0x100), (0x101, 0x101)):
        load_tga(tga(2, 24, w=w, h=h, pixels=data(32)))
    # cut at every byte of the header, the id, the map and the pixels
    whole = [tga(2, 16, w=2, h=2, ident=b"ab"), tga(1, 8, w=2, h=2, ident=b"c", **mapped(3, 24)), tga(10, 24, w=3, h=2, desc=0x20, pixels=packets(3, 2, 3)),
             tga(2, 24, w=2, h=2, desc=0x20), tga(3, 8, w=3, h=2)]
    for blob in whole:
        for cut in list(range(0, len(blob) + 1)) + [len(blob) + 1]:
            load_tga(blob, size=cut)
    for blob in whole:
        for mask in (1, 2, 3):
            load_tga(blob, fs={"F1": mask})
        load_tga(blob, load=0)
        load_tga(blob, load=0x100)
    # huge claims: retail's checks or the heap's refusal stop them before a byte is written
    for w, h, depth in ((0xffff, 0xffff, 32), (0xffff, 0xffff, 8), (0x4000, 0x4000, 24), (0x8000, 0x8000, 32), (0x8000, 0x4000, 32)):
        kind = 3 if depth == 8 else 2
        for desc in (0, 0x20, 0x30):
            load_tga(tga(kind, depth, w=w, h=h, desc=desc, pixels=b""))
        load_tga(tga(kind + 8, depth, w=w, h=h, pixels=b""))

    # ---- PPM ----
    def ppm(text, size=None, load=1, **kw):
        reader(0x49a587, text if isinstance(text, bytes) else text.encode("latin-1"), size, load=load, **kw)

    def body(w, h, maxval=255, sep=" ", top=None):
        return sep.join(str(R.randrange(0, (maxval if top is None else top) + 1)) for _ in range(3 * w * h))

    for w, h in ((1, 1), (2, 1), (1, 2), (3, 2), (4, 4), (9, 1)):
        for maxval in (255, 1, 7, 100, 254, 256, 1000, 65535):
            ppm(f"P3\n{w} {h}\n{maxval}\n{body(w, h, maxval)}\n")
            ppm(b"P6\n%d %d\n%d\n" % (w, h, maxval) + data(3 * w * h))
    for sep in (" ", "\n", "\t", "\r\n", "\v", "\f", "  \n  "):
        ppm(f"P3{sep}2{sep}1{sep}255{sep}{body(2, 1, sep=sep)}")
        ppm(f"P3{sep}2{sep}1{sep}255{sep}{body(2, 1, sep=sep)}{sep}")
    for note in ("#a\n", "# 9 9 9 \n", "#\n", " #x\r\n", "##\n#\n"):
        ppm(f"P3{note}2 1{note}255{note}{body(2, 1)}{note}")
        ppm(f"P3 {note}2 {note}1 {note}255 {note}" + body(2, 1, sep=f" {note}"))
        ppm(b"P6" + note.encode() + b"2 1" + note.encode() + b"255\n" + data(6))
    for bad in (b"", b"P", b"P1 1 1 1", b"P2 1 1 255 1", b"P4 1 1", b"P5 1 1 255 x", b"P7 1 1 255", b"p3 1 1 255 1 2 3", b"Q3 1 1 255 1 2 3", b"Q6 1 1 255\nabc",
                b"PP 1 1", b"P3", b"P6", b"P3 ", b"P6 ", b"P3x", b"P3 1x", b"P3 1 1 255 1 2 3#", b"P3 1 1 255 1 2 x", b"P3 -1 1 255 1 2 3", b"P3 1 1 255 1.5 2 3", b"P3 12#4",
                b"P3 0 1 255 1 2 3", b"P3 1 0 255 1 2 3", b"P3 1 1 0 1 2 3", b"P3 1 1 255 1 2 3 4", b"P3 1 1 255 1 2 3 x", b"P3 2 1 255 1 2 3", b"P6 1 1 255", b"P3 1 1 255",
                b"P3 1 1 255 ", b"P6 1 1 255 ", b"P6 1 1 0\nabc", b"P6 0 1 255\nabc", b"P3 0", b"P3 1 1 255 \x001 2 3", b"P3\xa0" b"1 1 255 1 2 3", b"P3 1 1 255 /", b"P3 1 1 255 :"):
        ppm(bad)
    for text in (b"P37 1 255 " + b"1 2 3 " * 17, b"P31 1 255 1 2 3 4 5 6 7 8 9 1 2 3 4 5 6 7 8 9 1 2 3 4 5 6 7 8 9 1 2 3", b"P37 1 255 1 2 3"):
        ppm(text)                                          # no gap behind the magic
    whole = b"P3 # c\n2 1\n255\n1 2 3 40 50 60"
    for cut in range(len(whole) + 1):
        ppm(whole, size=cut)
    whole = b"P6 # c\n2 1\n255\nabcdef"
    for cut in range(len(whole) + 1):
        ppm(whole, size=cut, pad=b"ghijklmnop" + PAD)
    # binary: the bytes between the header and the pixels
    for gap in (b"\n", b" ", b"\r", b"\r\n", b"\r\r\n", b"x", b"\n\n", b"\r\rz"):
        for w in (1, 2):
            ppm(b"P6 %d 1 255" % w + gap + b"ABCDEF"[:3 * w])
            ppm(b"P6 %d 1 255" % w + gap)
    # lengths that are no whole number of pixels read on past the file
    for n in (1, 2, 4, 5, 7):
        ppm(b"P6 3 1 255\n" + data(n), pad=data(24))
    ppm(b"P6 1 1 255\n" + data(3) + b"spare", )
    ppm(b"P6 1 1 255\n" + data(3) + b"spr", )
    # a comment that runs to the end of the file takes the size below zero: the bytes behind it are read
    for tail in (b"\n Z", b"\n 1 1 255 1 2 3 ", b"q#z\n9", b"  2 1 255 9 8 7 6 5 4 ", b"\n\n3 1 255 1"):
        for head in (b"P3 #", b"P3 #ab", b"P3 1 #c", b"P3 1 1 255 #d", b"P3 1 1 255 1 2 3#e"):
            ppm(head, pad=b"!" + tail + b" Z" + PAD)
    # values over the maximum, numbers that wrap, sizes that wrap
    for v in (256, 257, 511, 1000, 65535, 0x1000000, 0x1010101, 4294967295, 4294967296, 4294967297, 42949672960, 99999999999):
        ppm(f"P3 1 1 255 {v} 2 3")
        ppm(f"P3 1 1 255 1 {v} 3")
        ppm(f"P3 1 1 255 1 2 {v}")
        ppm(f"P3 1 1 {v} 1 2 3")
        ppm(f"P3 {v} 1 255 1 2 3")
    for maxval in (1, 2, 3, 100):
        ppm(f"P3 1 1 {maxval} {maxval + 1} {maxval + 7} {3 * maxval}")
    for maxval in (254, 255, 256, 257, 0x10000):
        ppm(b"P6 1 1 %d\n" % maxval + data(3))
    ppm(b"P6 1 1 7\n" + bytes([200, 100, 50]))
    for w, h in ((0x40000000, 1), (0x10000, 0x10000), (0x40000001, 1), (0x100, 0x100), (0x40000000, 4), (65537, 65537)):
        ppm(f"P3 {w} {h} 255 1 2 3 4 5 6")
        ppm(b"P6 %d %d 255\n" % (w, h) + data(12))
    for mask in (1, 2):
        ppm(b"P3 2 1 255 1 2 3 4 5 6", fs={"F1": mask})
        ppm(b"P6 2 1 255\nabcdef", fs={"F1": mask})
    for load in (0, 1):
        ppm(b"P3 2 1 255 1 2 3 4 5 6", load=load)
    for _ in range(40):                                    # odd files made of the parts
        parts = [R.choice(["1", "2", "3", "255", "0", " ", " ", "\n", "#", "x", "\t", "#\n"]) for _ in range(R.randrange(3, 24))]
        ppm("P3 " + " ".join(parts) if R.randrange(2) else "P3" + "".join(parts), pad=b"\n Z" + PAD)

    # ---- DDS ----
    exe = checks.Exe()
    ROWS = []
    while True:
        row = struct.unpack("<9I", exe.read(DDS_TABLE + 36 * len(ROWS), 36))
        if row[0] == 0:
            break
        ROWS.append(row)
        assert len(ROWS) < 64

    def dds(row, w=4, h=4, depth=0, mips=0, caps2=0, flags=0x1007, pfsize=32, magic=b"DDS ", values=None):
        fmt, _, pflags, cc, bits, r, g, b, a = row
        head = bytearray(data(124))
        v = {0: 124, 4: flags, 8: h, 12: w, 20: depth, 24: mips, 0x48: pfsize, 0x4c: pflags, 0x50: cc, 0x54: bits, 0x58: r, 0x5c: g, 0x60: b, 0x64: a, 0x6c: caps2}
        v.update(values or {})
        for off, x in v.items():
            head[off:off + 4] = A4(x)
        return magic + bytes(head)

    def load_dds(blob, size=0x10000, load=1, fs=None):
        reader(0x49adf3, blob, size, load=load, fs=fs, pad=data(16))

    by = {row[0]: row for row in ROWS}
    COMPRESSED = [by[fourcc(f"DXT{k}")] for k in (1, 2, 3, 4, 5) if fourcc(f"DXT{k}") in by]
    PACKED = [by[fourcc(f)] for f in ("UYVY", "YUY2") if fourcc(f) in by]
    MAIN = [by[21], by[20]] + [by[f] for f in (41, 50, 23) if f in by] + COMPRESSED + PACKED
    MASKS = {0x50: 4, 0x54: 0xc4462, 0x58: 0xe4040, 0x5c: 0xc4440, 0x60: 0xc4040, 0x64: 0x80003}
    for row in ROWS:
        load_dds(dds(row, 5, 3), 0x80 + 0x400 + 0x1000)
        load_dds(dds(row, 5, 3, flags=0x801007, depth=2))
        for off in MASKS:                                  # one field wrong: matters where the row's flags name it
            old = dict(zip((0x50, 0x54, 0x58, 0x5c, 0x60, 0x64), row[3:]))[off]
            load_dds(dds(row, 2, 2, values={off: old ^ 1}))
        load_dds(dds(row, 2, 2, values={0x4c: row[2] ^ 0x80000000}))
        load_dds(dds(row, 2, 2, values={0x4c: row[2] ^ 1}))
    for pfsize in (0, 31, 33, 0x120):
        load_dds(dds(MAIN[0], pfsize=pfsize))
    for magic in (b"DDS!", b"dds ", b"XDS ", b"DDS\x00"):
        load_dds(dds(MAIN[0], magic=magic))
    for size in (0, 3, 4, 5, 0x7f, 0x80, 0x81, 0x83, 0x84, 0xffffffff, 0x80000000, 0x80000083):
        load_dds(dds(MAIN[0], 1, 1), size)
    for row in MAIN:
        for w, h in ((1, 1), (2, 2), (3, 5), (8, 4), (7, 1), (1, 7), (0, 3), (3, 0), (16, 16)):
            load_dds(dds(row, w, h))
        for mips in (1, 2, 3, 4, 5):
            load_dds(dds(row, 8, 4, mips=mips))
            load_dds(dds(row, 5, 3, mips=mips, flags=0x801007, depth=3))
    TOTAL = {21: 4 * 4 * 4, fourcc("DXT1"): 8, fourcc("DXT5"): 16, fourcc("UYVY"): 32, 41: 0x400 + 16}
    for fmt, total in TOTAL.items():
        if fmt in by:
            for size in (total - 1, total, total + 1, 0x3ff, 0x400):
                load_dds(dds(by[fmt]), 0x80 + size)
    for row in [by[f] for f in (41, 40) if f in by]:       # palettes: 0x400 bytes before the pixels
        for size in (0, 0x3ff, 0x400, 0x40f, 0x410, 0x411, 0x1000):
            load_dds(dds(row, 4, 4, mips=2), 0x80 + size)
    for flags in (0x1007, 0x801007, 0x800000, 0x7fffff, 0xff7fffff, 0x1000000, 0x400000, 0x80, 0x8000, 0x80000000):
        for depth in (0, 1, 2, 3, 5):
            load_dds(dds(MAIN[0], 4, 4, depth=depth, flags=flags, mips=3))
    for caps2 in (0xfc00, 0xfe00, 0x200, 0x400, 0x800, 0x1000, 0x2000, 0x4000, 0x8000, 0x7c00, 0xf800, 0xfc00 | 0x200000, 0x3ff, 0xffff0000, 0x10000):
        for mips in (0, 2):
            load_dds(dds(MAIN[0], 4, 4, caps2=caps2, mips=mips))
    for row in (MAIN[0], COMPRESSED[0], MAIN[2]):
        load_dds(dds(row, 4, 4, caps2=0xfe00, mips=3), 0x80 + 0x1000)
        load_dds(dds(row, 4, 4, caps2=0xfc00, mips=2, flags=0x801007, depth=4), 0x80 + 0x2000)
        for size in (0x40, 0x41, 0x80, 0x150, 0x200):      # a cube cut short in one face or another
            load_dds(dds(row, 4, 4, caps2=0xfc00), 0x80 + size)
        for k in range(12):                                # no memory for one of the images
            load_dds(dds(row, 4, 4, caps2=0xfc00, mips=2), 0x80 + 0x2000, fs={"F1": 1 << k})
    for mips in (6, 100, 0xffffffff):                      # levels of 1 x 1 until the file or the heap is out
        for size in (0x80 + 100, 0x80 + 0x10000000):
            load_dds(dds(MAIN[0], 4, 4, mips=mips), size)
    load_dds(dds(MAIN[0], 0, 0, mips=0xffffffff))
    load_dds(dds(MAIN[0], 2, 2, mips=3), load=0)
    for w, h, d in ((0x40000000, 1, 1), (0x10000, 0x10000, 1), (0xffffffff, 0xffffffff, 1), (0x8000, 0x8000, 4), (3, 0x55555556, 1), (0x80000000, 2, 2)):
        for row in (MAIN[0], COMPRESSED[0], COMPRESSED[-1], PACKED[0]):
            load_dds(dds(row, w, h, depth=d, flags=0x801007, mips=2), 0x80 + 0x100)

    # ---- png_sig_cmp ----
    SIG = bytes([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a])
    variants = [SIG, b"\x00" * 16, b"\xff" * 16]
    for k in range(8):
        for delta in (1, -1):
            variants.append(SIG[:k] + bytes([(SIG[k] + delta) & 0xff]) + SIG[k + 1:])
    variants.append(SIG[:1] + b"\x00" + b"\xff" + SIG[3:])
    for start in (6, 7, 8):
        for blob in (SIG[:7] + b"\x00", SIG[:7] + b"\xff"):
            for count in (1, 2, 8):
                add(0x4aa0b2, f"{i(FILE)},{start:x},{count:x}", mem((FILE, blob + b"\x07" * 8)))
    for blob in variants:
        for start, count in ((0, 8), (0, 0), (0, 1), (1, 7), (0, 9), (0, 100)):
            add(0x4aa0b2, f"{i(FILE)},{start:x},{count:x}", mem((FILE, blob + b"\x01" * 8)))
    for start in (0, 1, 2, 5, 6, 7, 8, 9, 0xffffffff, 0x80000000):
        for count in (0, 1, 2, 3, 7, 8, 9, 0xffffffff, 0x80000000):
            add(0x4aa0b2, f"{i(FILE)},{start:x},{count:x}", mem((FILE, SIG[:3] + b"\x00" + SIG[4:] + b"\x02" * 8)))
            add(0x4aa0b2, f"{i(FILE)},{start:x},{count:x}", mem((FILE, SIG + b"\x02" * 8)))

    # ---- the PNG reader over a made-up libpng ----
    LIB = {**to(0x4a7d60, "create"), **to(0x4aa1b7, "info"), **to(0x4aa073, "read_fn"), **to(0x4a7e63, "read_info"), **to(0x4a8628, "ihdr"), **to(0x4a879c, "strip16"),
           **to(0x4a87ae, "packing"), **to(0x4a894f, "expand"), **to(0x4a85fd, "get_srgb"), **to(0x4a9fb0, "set_srgb"), **to(0x4a85d4, "get_gama"), **to(0x4a8919, "set_gamma"),
           **to(0x4a858e, "valid"), **to(0x4a8793, "bgr"), **to(0x4a87e0, "filler"), **to(0x4a7fd6, "update"), **to(0x4a85be, "channels"), **to(0x4a85a8, "rowbytes"),
           **to(0x4a839d, "read_image"), **to(0x4a86f9, "plte"), **to(0x4a872c, "trns"), **to(0x4a850d, "destroy")}
    f32 = lambda x: struct.unpack("<I", struct.pack("<f", x))[0]
    d64 = lambda x: struct.unpack("<II", struct.pack("<d", x))

    def png(color=2, depth=8, channels=None, w=3, h=2, rowbytes=None, load=1, prior=0x15, srgb=None, gama=None, valid=0, file_g=0.45455, screen_g=2.2, pal=4, trns=2,
            leave=None, mask=0, fail=0, blob=SIG + b"rest", size=None, info=PNGI, struct_=PNGS, strip=False, extra=None, rows=True, junk=0, chan_junk=0):
        if channels is None:
            channels = {0: 1, 2: 4, 3: 1, 4: 2, 6: 4}.get(color, 4)
            if valid & 0x10:
                channels = {0: 2, 2: 4, 3: 1}.get(color, channels)
        if valid & 0x18 == 0x10 and (color == 3 or (color not in (0, 2, 4, 6) and prior == 0x29)):
            trns = 0                                       # entries with alpha and no palette (libpng refuses such a file): retail goes through a pointer it never wrote
        if rowbytes is None:
            rowbytes = (w * channels * (2 if depth == 16 else 1)) & 0xffffffff
        fs = dict(F30=struct_, F31=info, F32=leave == "info", F33=w, F34=h, F35=depth, F36=color, F37=srgb is not None, F38=srgb or 0, F39=gama is not None,
                  F42=valid, F43=channels, F44=rowbytes, F45=leave == "image", F46=PAL, F47=pal, F48=TRANS, F49=trns, F52=rows, F53=junk, F55=chan_junk, F1=fail)
        if gama is not None:
            fs["F40"], fs["F41"] = gama if isinstance(gama, tuple) else d64(gama)
        d = {**LIB, **noise(PNGS, 0x50, 9), **noise(PNGI, 8, 10), **mem((PAL, bytes((7 * k + 3) & 0xff for k in range(0x330))), (TRANS, bytes((11 * k + 5) & 0xff for k in range(0x110))))}
        if strip:
            d.update(to(0x4a879c, "strip16_clear"))
        d[PNGS + 0x130] = i(file_g if isinstance(file_g, int) else f32(file_g))
        d[PNGS + 0x134] = i(screen_g if isinstance(screen_g, int) else f32(screen_g))
        d.update(extra or {})
        reader(0x49a85d, blob, size, load=load, fs=fs, obj={"o0": prior}, pokes=d)

    # the signature decides: what has it (a file cut inside it too, and one of no bytes) goes on to libpng
    for blob in variants[1:] + [b"BM123456", b"\x00\x00\x02" + b"\x00" * 15, b"\x89PNX\r\n\x1a\n"]:
        for size in (len(blob), 8, 1, 3, 0):
            png(blob=blob[:16], size=size, struct_=0)
    for color in (0, 2, 3, 4, 6):
        for depth in (1, 2, 4, 8):
            for valid in (0, 0x10, 8, 0x18):
                if valid in (0, 0x10) or color == 3:
                    png(color, depth, valid=valid, rows=depth == 8)
        png(color, load=0)
        png(color, depth=16, strip=color == 3)
        png(color, depth=16, valid=0x10, channels={0: 2, 2: 4, 3: 1, 4: 2, 6: 4}[color], strip=color == 3)
        for bad in (0, 1, 2, 3, 4, 5, 0x101, 0x104):
            png(color, channels=bad)
            png(color, depth=16, channels=bad, strip=color == 3)
    for color in (1, 5, 7, 8, 0x100, 0xffffffff):          # a type libpng would refuse: the format of the reader before stays
        for prior in (0x15, 0x16, 0x14, 0x32, 0x33, 0x29, fourcc(" R16"), fourcc("AR16"), fourcc(" L16"), fourcc("AL16")):
            for depth in (8, 16):
                if color == 1 or prior in (0x15, 0x14, 0x32):
                    lost = depth == 16 and prior not in (0x14, 0x15, 0x32, 0x33)       # no 16-bit name: out with E_FAIL
                    png(color, depth, prior=prior, channels=R.choice([1, 2, 3, 4]), strip=lost)
                    for c in (1, 2, 3, 4):
                        if color == 1 and depth == 8:
                            png(color, depth, prior=prior, channels=c, valid=0)
    for prior in (0x17, 0x1c, 0, 0x34, 0x13, 0x80000000, fourcc("AL16") + 1):
        png(1, 16, prior=prior, channels=1, strip=True)
    for depth in (0, 3, 7, 9, 15, 17, 0x80000000, 0xffffffff, 0x108, 0x110):
        for color in (0, 2, 3):
            png(color, depth)
    for color, valid in ((2, 0), (3, 0x18), (0, 0x10)):
        for srgb in (None, 0, 3, 0x12345678):
            for gama in (None, 0.45455, 1.0, (1, 0x7ff00000), (0x12345678, 0xfff80000)):
                if srgb is None or gama is None or gama == 1.0:
                    png(color, srgb=srgb, gama=gama, valid=valid)
    for w, h in ((0, 0), (0, 3), (3, 0), (1, 1), (5, 4), (8, 8), (2, 9)):
        for color in (2, 3, 6):
            png(color, w=w, h=h, valid=0x18 if color == 3 else 0)
            png(color, w=w, h=h, load=0)
    for rowbytes, h in ((0x100, 0x100), (0x40000000, 4), (0x80000000, 2), (1, 0x40000000), (1, 0x7fffffff), (0, 0x10000000), (0x1000, 1), (16, 0x3ff)):
        png(2, rowbytes=rowbytes, h=h, rows=False)
    for color in (2, 3):
        for k in range(4):                                 # no memory for the pixels, the row pointers, the palette
            png(color, fail=1 << k, valid=8)
        png(color, struct_=0)
        png(color, info=0)
        png(color, leave="info")
        png(color, leave="image", valid=8)
        png(color, leave="info", load=0)
        png(color, leave="image", fail=2)
    # the gamma table and the palette
    TINY = 0x358637bd                                      # 1e-6f, just under the double; the next one is over it
    for file_g, screen_g in ((0.45455, 2.2), (1.0, 1.0), (0.5, 2.0), (2.2, 2.2), (0.01, 1.0), (100.0, 100.0), (1e-3, 1e-2), (0, 2.2), (0.45455, 0), (-1.0, 2.2), (0.45455, -2.2),
                             (TINY, 2.2), (TINY + 1, 2.2), (2.2, TINY), (2.2, TINY + 1), (0x7fc00000, 2.2), (2.2, 0x7fc00000), (0x7f800000, 1.0), (1.0, 0x7f800000),
                             (0x3f800001, 0x3f7fffff), (1e30, 1e30), (1.5e-6, 1.5e-6), (0.9, 0.7)):
        png(3, pal=8, trns=3, valid=0x18, file_g=file_g, screen_g=screen_g)
    for _ in range(40):
        png(3, pal=8, trns=3, valid=0x18, file_g=R.choice([0.1, 0.45455, 0.7, 1.3]) * (1 + R.random() / 64), screen_g=R.choice([1.0, 1.8, 2.2, 2.5]))
    for pal, trns in ((0, 0), (1, 0), (0, 1), (1, 1), (4, 2), (2, 4), (255, 255), (256, 0), (256, 256), (0, 256), (257, 0), (3, 257), (0xffffffff, 2), (3, 0xffffffff),
                      (0x80000000, 0x80000000), (5, 5), (0x100, 0xff)):
        for valid in (0x18, 8, 0x10, 0):
            if pal <= 0x110 or pal >= 0x80000000:
                png(3, pal=pal, trns=trns, valid=valid)
    for color in (0, 2, 3, 6):
        png(color, valid=0x10, load=0)
    for color in (0, 2, 3, 4, 6):
        for prior in (0x1c, 0x32, fourcc("AL16")):
            png(color, prior=prior)
    for color, prior in ((0, 0x15), (0x01000000, 0x32), (0x02000000, 0x32), (2, 0x15)):
        for width in (3, 0x01000000, 0x02000001):
            png(color, depth=4, w=width, prior=prior, rows=False)
    for c in (1, 3, 4):                                     # a format with no channel count: the slot's old word is compared
        png(1, prior=0x17, channels=3, chan_junk=c)
        png(5, prior=0x1c, channels=c, chan_junk=c)
    # the counts and the gamma table as an earlier call might have left them
    for junk in (1, 2, 5, 0x01000002):                      # a high byte too: a count zeroed one byte off keeps it
        for valid in (0, 8, 0x10, 0x18):
            png(3, pal=8, trns=3, valid=valid, junk=junk, file_g=0)
            png(3, pal=8, trns=3, valid=valid, junk=junk)
    for file_g in (0, 0.45455):
        png(3, pal=256, trns=0, valid=8, junk=1, file_g=file_g)
        png(3, pal=256, trns=256, valid=0x18, junk=1, file_g=file_g)
    return P
