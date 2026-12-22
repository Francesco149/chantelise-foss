"""d3dx_codec's probes: rows of every width at every dither position under the three kinds of dither table, floats of every sort, bytes of every value,
the colour key equal and nearly so, every format number through the factory; the other 35 constructors, the type conversion and a second vtable made
up (system.c)."""
import os, struct

from probelib import *

FAKE = Fakes(new=(0x4C2132, 1), delete=(0x4C20EC, 1))
OTHERS = (0x4A3034, 0x4A3050, 0x4A3258, 0x4A3274, 0x4A3561, 0x4A357D, 0x4A3599, 0x4A35B5, 0x4A35D1, 0x4A367A, 0x4A3705, 0x4A3913, 0x4A392F, 0x4A394B,
          0x4A3967, 0x4A399F, 0x4A3ABC, 0x4A3AD8, 0x4A3AF4, 0x4A3B15, 0x4A3B31, 0x4A3B4D, 0x4A3B69, 0x4A3B85, 0x4A3ED6, 0x4A3EEE, 0x4A3FD0, 0x4A3F06,
          0x4A3F1E, 0x4A3F36, 0x4A3BA1, 0x4A3E66, 0x4A3E82, 0x4A3EBA, 0x4A3FB8)
FORMATS = (20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 34, 40, 41, 50, 51, 52, 60, 61, 62, 63, 64, 65, 67, 70, 0x31545844, 0x32545844, 0x32595559,
           0x33545844, 0x34545844, 0x35545844, 0x36314C20, 0x36314C41, 0x36315220, 0x36315241, 0x59565955)
OBJ, OUT = X + 0x3000, X + 0x4200                          # a codec is 0x106c bytes: past the scratch probelib names, in the next save slot
VT_R, VT_A, FLAT, ORDERED = 0x4D7EE8, 0x4D7F08, 0x534238, 0x5342B8
K = struct.unpack("<f", W(0x3B808081))[0]                  # 1 / 255 as retail has it
F = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
ODD = (0x7F800001, 0xFF812345, 0x7FC00000, 0xFFC00001, 0x7F800000, 0xFF800000, 0x80000000, 0, 1, 0x80012345, 0x7F7FFFFF, 0xFF7FFFFF, 0x00800000,
       F(1e7), F(-1e7), F(8421504.5), F(8421505.0), F(-8421505.0), F(3e9 / 255), F(-3e9 / 255), F(1.0), F(-1.0), F(2.0), F(256 / 255))
# dx_codec's dwords (src/d3dx.h)
at = dict(vtable=0, format=1, kind=2, packed=3, key=4, palettised=5, pixels=6, key_r=7, key_g=8, key_b=9, key_a=10, dither=11, left=1036, top=1037, right=1038, bottom=1039,
          front=1040, back=1041, other_kind=1042, other_row=1043, pitch=1044, slice=1045, width=1046, height=1047, depth=1048, row_bytes=1049, pixel_bytes=1050)


def codec(obj=OBJ, **f):
    d = {}
    for n, v in f.items():
        d[obj + 4 * at[n]] = i(v)
    return d


def junk(obj=OBJ, value=0xA5A5A5A5, entries=(0, 1, 2, 127, 254, 255)):
    """every field, and some of the palette, holds something: what a function leaves alone stays it"""
    d = codec(obj, **{n: value for n in at})
    for e in entries:
        for q in range(4):
            d[obj + 0x30 + 16 * e + 4 * q] = i(value)
    return d


def make(build):
    P = Probes(1515)
    R, add = P.random, P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build)
    sym = system.sym
    CODE = dict(system.pokes)
    CONVERT = jump(0x49F421, sym["c_convert"])
    SLOTS = mem((S5, W(0x49F41E, sym["c_decode"], sym["c_encode"], sym["c_quantise"])))
    SLOTS2 = mem((S5 + 0x20, W(0x49F41E, sym["c_decode2"], sym["c_encode"], sym["c_quantise"])))

    def state(**f):
        v = dict(ret=0, key=0, vtable=S5, row=0, swap=0)
        v.update(f)
        return {H: "0", **CODE, **{FS + 4 * k: i(v[n]) for k, n in enumerate(("ret", "key", "vtable", "row", "swap"))}}

    def value(k=None):
        k = R.randrange(10) if k is None else k
        if k == 0: return R.choice(ODD)
        if k == 1: return F(R.randrange(-3, 260) / 255)
        if k == 2: return F((R.randrange(-3, 260) + .5) / 255)
        if k in (3, 4):                                    # where times 255 plus a dither value is just about a whole number
            v = F((R.randrange(-2, 258) - R.choice([.5, .96875, .46875, .21875, .03125, .09375])) / 255)
            return v + R.randrange(-2, 3) & 0xFFFFFFFF
        if k == 5: return F(R.uniform(-2000, 2000))
        if k == 6: return R.getrandbits(32)
        return F(R.uniform(-.2, 1.2))

    floats = lambda n, k=None: [value(k) for _ in range(n)]
    byte_junk = lambda va, n: mem((va, b"\xcd" * n))

    # ---- the destructors ----
    for row in (0, BUF, 0x12345678):
        o = {**FAKE(delete=0), **junk(), **codec(other_row=row)}
        add(0x49F40B, "@%x,-" % OBJ, o)
        add(0x4A3B10, "@%x,-" % OBJ, o)
        for flag in (0, 1, 2, 3, 0x100, 0x101, 0xFFFFFFFE, 0xFFFFFFFF):
            add(0x4A3E9E, "@%x,%x" % (OBJ, flag), o)

    # ---- the control word ----
    for ecx in (0, FLAT, ORDERED, 0x12345678, 0xFFFF0000, 0x0000FFFF, 0x80008000, OBJ):
        add(0x49FBB2, "@%x,-" % ecx, {0x9E9FE40: "deadbeef"})

    # ---- the base constructor ----
    pal = lambda va: mem((va, bytes(R.randrange(256) for _ in range(1024))))
    ramp = mem((AR, bytes((q * 7 + q // 256) & 255 for q in range(1024))))

    def side(fmt, key=0, dither=0, palette=0, box=None, pitch=64, slice_pitch=256, pixels=BUF):
        box = box or (1, 2, 9, 7, 0, 1)
        return mem((S1, W(pixels, fmt, pitch, slice_pitch, 0, 0, 100, 100, 0, 1, *box, dither, key, palette)))

    KEYS = (0, 1, 0xFF000000, 0x00FF0000, 0x0000FF00, 0x80402010, 0xFFFFFFFF, 0x01000000, 0x00010000, 0x00000100)
    for fmt in (20, 21, 22, 39, 40, 41, 42, 0, 0x29000000 | 41, 0x31545844):
        for bits in (0, 1, 7, 8, 15, 24, 32, 0x80000000, 0xFFFFFFFF):
            for key in (0, R.choice(KEYS[1:]), R.getrandbits(32) | 1):
                dither = R.choice([0, 0, 1, 2, 0x100, 0x80000000])
                palette = R.choice([0, AR]) if fmt in (40, 41) else R.choice([0, AR, 0x1234])
                box = tuple(R.choice([0, 1, 3, 10, R.getrandbits(32)]) for _ in range(6))
                if fmt not in (40, 41) and R.random() < .8: continue
                args = "@%x,%x,%x,%x" % (OBJ, S1, bits, R.choice([0, 1, 2, 3, 0x80000000]))
                add(0x49FBD5, args, {**junk(), **side(fmt, key, dither, palette, box, R.choice([0, 3, 64, 0x40000000, R.getrandbits(32)]),
                                                     R.choice([0, 5, 256, 0x80000000, R.getrandbits(32)]), R.choice([0, BUF, R.getrandbits(32)])), **ramp})
    for key in KEYS + tuple(R.getrandbits(32) for _ in range(30)):
        for bits in (24, 32, 0):
            add(0x49FBD5, "@%x,%x,%x,%x" % (OBJ, S1, bits, 1), {**junk(), **side(20, key, R.choice([0, 1]), 0, (2, 3, 19, 11, 1, 4), 57, 911)})
    for n in range(6):                                     # every entry of a palette, and of none
        fmt = 40 + n % 2
        add(0x49FBD5, "@%x,%x,8,1" % (OBJ, S1), {**junk(entries=range(256) if n < 2 else (0, 255)), **side(fmt, R.getrandbits(32), 0, AR if n % 3 else 0), **(ramp if n != 4 else pal(AR))})
    for bytes_ in range(4):
        for bits in (0, 8):
            add(0x49FBD5, "@%x,%x,%x,%x" % (OBJ, S1, bits, 1), {**junk(), **side(21, 0, 0, 0, (bytes_, 1, bytes_ + 5, 3, 1, 2), 13, 101)})
    for va, ctor in ((0x4A2F04, 20), (0x4A3018, 21)):
        for key in (0, 0x80FF4001):
            for dither in (0, 1):
                add(va, "@%x,%x" % (OBJ, S1), {**junk(), **side(ctor, key, dither, AR, (1, 1, 6, 4, 0, 1), 40, 200)})

    # ---- what a constructor calls: the arguments ----
    LOOP = jump(0x483BE3, sym["c_construct"])
    for n in range(4):
        add(0x49FBD5, "@%x,%x,%x,%x" % (OBJ, S1, 8 * n, 1), {**state(), **LOOP, **junk(), **side(20 + n, 0, n & 1)})
        for va in (0x4A2F04, 0x4A3018):
            add(va, "@%x,%x" % (OBJ, S1), {**state(), **jump(0x49FBD5, sym["c_base"]), **junk(), **side(20, n, n & 1)})
    for theirs in (1, 2):
        for width in (0, 3, 0x80000001):
            for new in (BUF, 0):
                add(0x49FE3D, "@%x,%x" % (OBJ, S1), {**FAKE(new=new), **state(), **LOOP, **junk(), **codec(kind=1, width=width), **codec(S1, kind=theirs)})

    # ---- the row to convert in ----
    for mine, theirs in ((1, 1), (1, 2), (2, 1), (0, 3), (3, 3), (0x101, 1)):
        for width in (0, 1, 2, 5, 17, 0x80000001, 0x90000000):
            for new in (BUF, 0):
                add(0x49FE3D, "@%x,%x" % (OBJ, S1), {**FAKE(new=new), **junk(), **codec(kind=mine, width=width), **codec(S1, kind=theirs), **mem((BUF, b"\x55" * 272))})

    # ---- the colour key on a row of floats ----
    def key_row(n, key, odd):
        rows = []
        for _ in range(n):
            px = list(key)
            how = R.randrange(8)
            if how in (1, 2): q = R.randrange(4); px[q] = (px[q] + R.choice([1, -1])) & 0xFFFFFFFF
            elif how == 3: px[R.randrange(4)] = value()
            elif how == 4: px = floats(4)
            elif how == 5: px = [x ^ 0x80000000 if x & 0x7FFFFFFF == 0 else x for x in px]
            rows += px
        return rows

    keys = [[F(1 * K), F(0), F(255 * K), F(128 * K)], [F(0)] * 4, [0x80000000, 0, 0x80000000, 0], [0x7FC00000, F(1), F(1), F(1)], [F(1), F(1), F(1), 0x7F800001],
            [F(.5), 0x7F800000, 0xFF800000, 1]]
    for key in keys:
        for width in range(0, 18):
            o = {**codec(width=width, key_r=key[0], key_g=key[1], key_b=key[2], key_a=key[3]), **mem((AR, W(*key_row(width + 1, key, 0))))}
            add(0x49FF84, "@%x,%x" % (OBJ, AR), o)
        for q in range(4):                                 # one channel off at a time
            px = list(key); px[q] ^= 1
            add(0x49FF84, "@%x,%x" % (OBJ, AR), {**codec(width=2, key_r=key[0], key_g=key[1], key_b=key[2], key_a=key[3]), **mem((AR, W(*px, *key)))})
    for width in (0x10000000, 0x0FFFFFFF, 0x10000001, 0x20000002, 0x80000000, 0xFFFFFFFF):
        key = keys[0]
        add(0x49FF84, "@%x,%x" % (OBJ, AR), {**codec(width=width, key_r=key[0], key_g=key[1], key_b=key[2], key_a=key[3]), **mem((AR, W(*(key * 3))))})

    # ---- encoding ----
    def table(k):
        return mem((S4, W(*[value(k) for _ in range(32)])))

    def encode(va, width, y, z, dither, other=0, pitch=None, slice_pitch=None, kinds=None, row=None):
        pitch = R.choice([0, 0x40, 0x47, 4]) if pitch is None else pitch
        slice_pitch = R.choice([0, 0x80, 0x83, 8]) if slice_pitch is None else slice_pitch
        base = (AR + 0x100 - y * pitch - z * slice_pitch) & 0xFFFFFFFF
        d = {**byte_junk(AR, 0x500), **codec(width=width, dither=dither, other_kind=other, pixels=base, pitch=pitch, slice=slice_pitch, vtable=0x4D7EE8),
             **mem((S2, W(*(row or floats(4 * max(width, 1) if width < 100 else 68, kinds))))), 0x9E9FE40: "deadbeef"}
        if other:
            swapped = R.random() < .7
            d.update({**state(row=S3 if swapped else 0), **CONVERT, **mem((S3, W(*floats(4 * max(width, 1), kinds))))})
        add(va, "@%x,%x,%x,%x" % (OBJ, y, z, S2), d)

    for va in (0x49FFF4, 0x4A00E0):
        for dither in (FLAT, ORDERED):                     # every position of the 4 x 4
            for y in range(4):
                for z in range(4):
                    encode(va, R.choice([4, 5, 6, 7, 9]), y + 4 * R.randrange(3), z + 4 * R.randrange(3), dither)
        for width in range(0, 18):
            encode(va, width, R.randrange(8), R.randrange(8), R.choice([FLAT, ORDERED]))
        for k in range(60):
            encode(va, R.choice([1, 2, 4, 8, 17]), R.randrange(8), R.randrange(8), R.choice([FLAT, ORDERED]), kinds=R.choice([0, 1, 2, 3, 3, 4, 5, 6]))
        for k in range(30):                                # a table of the probe's own: its every entry, what may stand in one
            encode(va, R.choice([1, 4, 7]), R.randrange(4), R.randrange(4), S4, kinds=R.choice([None, 0, 1, 3]))
            P.all[-1][2].update(table(R.choice([None, 0, 5, 7])))
        for q in range(8):
            encode(va, 3, q, 7 - q, ORDERED, other=R.choice([1, 2, 0x80000000]))
        for y, z, p, s in ((4, 0, 0x40000000, 0), (0, 8, 0, 0x20000000), (0xFFFFFFFF, 0, 16, 0), (0, 0xFFFFFFFE, 0, 32), (5, 6, 0x33333333, 0x55555555)):
            encode(va, 2, y, z, ORDERED, pitch=p, slice_pitch=s)
        for n in range(4):                                 # out of range in one channel only: what spills where
            row = []
            for q in range(4): row += [F(2.5 + n) if c == q else F(-1.5 - n) if c == (q + 1) % 4 and n & 1 else F(.25 * c) for c in range(4)]
            encode(va, 4, 1, 2, FLAT, row=row)

    # ---- decoding ----
    def decode(va, width, row_bytes, y=0, z=0, pitch=0, slice_pitch=0, key=None, data=None, out=None):
        data = data or bytes(R.randrange(256) for _ in range(max(width * 4, min(row_bytes + 4, 0x100), 8)))
        base = (AR - y * pitch - z * slice_pitch) & 0xFFFFFFFF
        out = S1 if out is None else out
        d = {**mem((AR, data)), **codec(width=width, row_bytes=row_bytes, pixels=base, pitch=pitch, slice=slice_pitch, key=0 if key is None else 1)}
        d.update(mem((out, W(*[0x55555555] * min(4 * (max(width, row_bytes // 3) + 3), 0x100)))))
        if key is not None:
            d.update(codec(key_r=key[0], key_g=key[1], key_b=key[2], key_a=key[3]))
        add(va, "@%x,%x,%x,%x" % (OBJ, y, z, out), d)

    colour = lambda b, g, r, a: [F(r * K), F(g * K), F(b * K), F(a * K)]
    for width in range(0, 18):
        decode(0x4A1D83, width, 3 * width, R.randrange(4), R.randrange(4), 0x44, 0x81)
        decode(0x4A1E0F, width, R.choice([0, 3 * width, 5]), R.randrange(4), R.randrange(4), 0x44, 0x81)
    for row_bytes in (1, 2, 4, 5, 7, 11):
        decode(0x4A1D83, 2, row_bytes)
        decode(0x4A1D83, 2, row_bytes, key=[F(0)] * 4, data=bytes(64))
        decode(0x4A1D83, 5, row_bytes, key=colour(0, 0, 0, 255), data=bytes(64))
    for row_bytes in (0xFFFFFF00, 0xFFFFFFFF):             # past the end of the address space: the end lies before the start
        decode(0x4A1D83, 2, row_bytes)
    for width in (0x40000000, 0x80000000):                 # times 4: nothing
        decode(0x4A1E0F, width, 8, key=None, data=bytes(16))
        decode(0x4A1E0F, width, 8, key=[F(0)] * 4, data=bytes(16))
    for y, z, p, s in ((4, 0, 0x40000000, 0), (0, 8, 0, 0x20000000), (0xFFFFFFFF, 0, 16, 0), (3, 2, 0x55555555, 0x33333333)):
        decode(0x4A1D83, 3, 9, y, z, p, s)
        decode(0x4A1E0F, 3, 9, y, z, p, s)
    every = bytes(range(256))
    for va, step in ((0x4A1D83, 3), (0x4A1E0F, 4)):
        for start in range(0, 256, 32):                    # every byte value in every channel
            data = bytes((start + q // step + 61 * (q % step)) & 255 for q in range(32 * step))
            decode(va, 32, 32 * step, data=data, out=OUT)
        for k in range(30):
            px = [R.randrange(256) for _ in range(4)]
            width = R.choice([1, 2, 5, 9])
            data = b""
            for q in range(width + 1):
                p = list(px)
                if R.random() < .5: c = R.randrange(4); p[c] = (p[c] + R.choice([1, 255])) & 255
                data += bytes(p[:step])
            data += bytes(8)
            decode(va, width, step * width, key=colour(px[0], px[1], px[2], px[3] if step == 4 else 255), data=data)

    # ---- the key through the format and back ----
    def quantise(vtable, pixel_bytes, key, kind=1, other=0, extra=(), slots=None):
        d = {**state(swap=0, row=0), **CONVERT, **junk(), **codec(vtable=vtable, kind=kind, pixel_bytes=pixel_bytes, width=R.choice([0, 7, 0x1234]), row_bytes=R.getrandbits(32),
             pixels=R.getrandbits(32), dither=R.choice([ORDERED, FLAT, 0xDEAD]), key=R.choice([1, 2, 0xFF]), other_kind=other, other_row=R.getrandbits(32),
             pitch=R.choice([0, 64]), slice=R.choice([0, 256]), key_r=key[0], key_g=key[1], key_b=key[2], key_a=key[3]), 0x9E9FE40: "deadbeef", **(slots or {})}
        d.update(dict(extra))
        add(0x49FEB8, "@%x,-" % OBJ, d)

    for vtable, bytes_ in ((VT_R, 3), (VT_A, 4)):
        for key in (0, 1, 0x80402010, 0xFFFFFFFF, 0x7F123456):
            quantise(vtable, bytes_, colour(key & 255, key >> 8 & 255, key >> 16 & 255, key >> 24))
        for k in range(40):
            quantise(vtable, bytes_, floats(4, R.choice([None, 0, 2, 3, 6])))
        for other in (1, 2, 5):
            quantise(vtable, bytes_, floats(4), other=other)
        for kind in (0, 2, 3, 0x101):
            quantise(vtable, bytes_, floats(4), kind=kind, other=R.choice([0, 1, 7]))
    for kind in (0, 1, 2):
        for other in (0, 3):
            for swap in (0, S5 + 0x20):
                quantise(S5, R.choice([1, 2, 4]), floats(4, 7), kind=kind, other=other, slots={**SLOTS, **SLOTS2}, extra={FS + 16: i(swap)}.items())

    # ---- the codec of a format ----
    jumps = {}
    for k, va in enumerate(OTHERS):
        jumps.update(jump(va, sym["c_%x" % va]))

    def create(fmt, new=OBJ, key=0, stub_key=0, ret=0, box=(0, 0, 4, 1, 0, 1), dither=0):
        d = {**FAKE(new=new, delete=0), **state(ret=ret, key=stub_key, vtable=S5), **SLOTS, **jumps, **junk(entries=(0, 255)), **side(fmt, key, dither, 0, box, 16, 16, AR)}
        if ret > 1:
            d[ret] = i(S5)                                 # what the constructor returns is what the key is put through
        add(0x4A3FE8, i(S1), d)

    for k, fmt in enumerate(FORMATS):
        create(fmt, stub_key=R.choice([1, 0x100, 0x80000000]) if fmt not in (20, 21) else 0, key=R.getrandbits(32) | 1 if fmt in (20, 21) else 0)
        create(fmt, stub_key=0)
        create(fmt, new=0, stub_key=1, key=5)
        if fmt not in (20, 21):
            create(fmt, stub_key=1, ret=1)
            create(fmt, stub_key=1, ret=OBJ + 0x20)
    for fmt in (20, 21):
        for key in (0, 0xFF000000, 0x80402010, 0x00000001):
            for dither in (0, 1):
                create(fmt, key=key, dither=dither)
    near = {f + q & 0xFFFFFFFF for f in FORMATS for q in (-1, 1, 0x100, 0x10000, 0x80000000)} | set(range(0, 80)) | {0x7FFFFFFF, 0x80000000, 0xFFFFFFFF}
    for fmt in sorted(near - set(FORMATS)):
        create(fmt, stub_key=1, key=1)
    return P
