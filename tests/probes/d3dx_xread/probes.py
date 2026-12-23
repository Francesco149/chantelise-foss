"""d3dx_xread's probes: the arrays and the two buffers on their own, the name table on made-up fill levels, and the reader on made-up
IDirectXFileData objects (system.c): every template of a mesh alone, together, in other orders, twice, as a reference, with a near miss of its
id, with counts that do not fit; every method that fails in turn, every allocation refused in turn. The mesh builder and the material packer are
stood in for (what they are told goes into the hash, the arrays are in the compared heap)."""
import os, struct

import checks
from probelib import *

INPUT, HEAP, HEAP_END = 0x9C3C370, 0x9C3E800, 0x9C458C0   # a probe's own: objects and their data; then what `new` hands out (below probelib's X)
OUT = S4                                                   # adjacency, materials, their number, mesh, pm info, its size, names, matrices, bones, their number
VT_DATA, VT_REF, VT_MESH, LOCALES, MESH = FDATA, FDATA + 0x40, FDATA + 0x80, FDATA + 0x90, FDATA + 0xC0
VT_AL, VT_NAMES = 0x4D7758, 0x4D7778
DEVICE = 0xD3D0D3D0
NONE = 0xFFFFFFFF
T = dict(materials=0x4D6558, coords=0x4D6568, normals=0x4D6578, filename=0x4D6588, colours=0x4D6598, header=0x4D65A8, duplicates=0x4D65B8,
         adjacency=0x4D65C8, weights=0x4D65D8, pm=0x4D65E8, fvf=0x4D6618)
END = 0x887603F2
FAILS = (0x80004005, 0x887603F2, 0x8007000E, 0xFFFFFFFF, 0x80000000, 1)

fl = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
ODD = [0x00000000, 0x80000000, 0x3F800000, 0xBF800000, 0x3F000000, 0x00000001, 0x807FFFFF, 0x7F800000, 0xFF800000, 0x7FC00000, 0xFFC00000,
       0x7F800001, 0xFF800001, 0x7FA00000, 0x7F7FFFFF, 0xFF7FFFFF, 0x3F800001, 0x3F7FFFFF, 0x40000000, 0x3B808081]


def make(build):
    P = Probes(49179)
    R, add = P.random, P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build, VT_DATA=VT_DATA, TOO_MUCH=0x2000)
    c = lambda n: system.sym["c_" + n]
    f = lambda n: system.sym["f_" + n]
    BASE = {**system.pokes, **jump(0x4C2132, c("new")), **jump(0x4C20EC, c("delete")), **jump(0x4C2140, c("free")), **jump(0x4C39A5, c("setlocale")),
            **jump(0x4C397A, c("strdup")), **jump(0x495890, c("build")), **jump(0x494E91, c("pack")), H: SEED}
    OBJECT = {0: "QueryInterface", 4: "AddRef", 8: "Release"}
    for vt, slots in ((VT_DATA, {**OBJECT, 0x14: "GetData", 0x18: "GetType", 0x1C: "GetNextObject"}), (VT_REF, {**OBJECT, 0x14: "Resolve"}),
                      (VT_MESH, OBJECT)):
        BASE.update({vt + o: i(f(n)) for o, n in slots.items()})
    BASE.update(mem((LOCALES, b"C\0\0\0German\0\0Cx\0\0c\0\0\0"), (MESH, W(VT_MESH, 1))))
    C_LOCALE, GERMAN, CX, SMALL_C = LOCALES, LOCALES + 4, LOCALES + 12, LOCALES + 16

    top = [INPUT]

    def place(d, b):
        """bytes into the input → where"""
        at, size = top[0], (len(b) + 4 + 15) & ~15
        top[0] += size
        assert top[0] <= HEAP, "input full"
        put(d, at, b + R.randbytes(4))                       # a copy or a read that goes too far shows
        return at

    def world(**k):
        v = dict(count=0, fail_at=0, fail_with=0x80004005, answer=0, odd=0, news=0, new_fails_at=0, heap_top=HEAP, locale=GERMAN, no_dup=0, build=0, pack=0, mesh=MESH)
        assert not set(k) - set(v), k
        v.update(k)
        return {**BASE, **mem((FS, W(*v.values())))}

    def probe(va, args, *pokes):
        d = {}
        for p in pokes:
            d.update(p)
        add(va, args, d)
        top[0] = INPUT

    def value(odd=0.3):
        return R.choice(ODD) if R.random() < odd else fl(R.choice([R.uniform(-2, 2), R.uniform(-100, 100), R.randrange(-4, 9) * .25, R.uniform(0, 1)]))

    values = lambda n, odd=0.3: [value(odd) for q in range(n)]

    # ======== the arrays ========
    def arrays(n, fails=0, top_=0):
        for va in (0x495090, 0x4951A6, 0x4957C8):
            d = mem((OUT, W(0x55555555, 0x66666666)))
            probe(va, "%x,%x" % (OUT, n), world(new_fails_at=fails, heap_top=HEAP + top_), d)

    for n in (0, 1, 2, 3, 7, 20, 100):
        arrays(n)
    arrays(5, fails=1)
    arrays(1000)                                             # refused: too much
    for k in range(4):
        d = {}
        at = place(d, R.randbytes(0x40))
        probe(0x49507E, "@%x" % at, world(), d)

    # ======== the aligned buffer ========
    for size in (0, 1, 15, 16, 17, 64, 200, 0x1FF0, 0x1FF1, 0xFFFFFFF0, 0xFFFFFFF8, 0xFFFFFFFF):
        for shift in (0,) if size > 64 else (0, 4, 1):
            probe(0x494C7B, "%x,%x" % (size, OUT), world(heap_top=HEAP + shift), mem((OUT, W(0x55555555))))
    for fails in (1, 2):
        probe(0x494C7B, "%x,%x" % (40, OUT), world(new_fails_at=fails), mem((OUT, W(0x55555555))))
    for shift in range(17):                                  # every distance to the next multiple of 16
        d = {}
        at = place(d, W(VT_AL, 1, 0x5A5A5A5A, 0x5A5A5A5A))
        probe(0x494A16, "@%x,%x" % (at, 24), world(heap_top=HEAP + shift), d)
    for size in (0, 1, 0xFFFFFFF0, 0xFFFFFFF1, 0x3000):
        d = {}
        at = place(d, W(VT_AL, 1, 0x5A5A5A5A, 0x5A5A5A5A))
        probe(0x494A16, "@%x,%x" % (at, size), world(heap_top=HEAP + 8), d)
    d = {}
    at = place(d, W(VT_AL, 1, 0x5A5A5A5A, 0x5A5A5A5A))
    probe(0x494A16, "@%x,%x" % (at, 24), world(new_fails_at=1), d)

    def aligned(moved, null=False):
        """an aligned buffer whose data was moved by `moved`"""
        d = {}
        block = place(d, bytes([moved]) * 48)
        data = 0 if null else block + 24
        if data:
            put(d, data - 4, bytes([0x11, 0x22, 0x33, moved]))
        at = place(d, W(0x12345678, 2, 40, data))
        return at, d

    for moved in (1, 2, 7, 8, 15, 16, 0, 0x80, 0xFF):
        at, d = aligned(moved) if moved < 24 else aligned(16)
        put(d, at + 12, W(at - 16))
        put(d, at - 20, bytes([0, 0, 0, moved]))
        probe(0x4949DF, "@%x" % at, world(), d)
    at, d = aligned(5, null=True)
    probe(0x4949DF, "@%x" % at, world(), d)
    for flags in (0, 1, 2, 3):
        for null in (False, True):
            at, d = aligned(8, null)
            probe(0x4949FA, "@%x,%x" % (at, flags), world(), d)

    # ======== the name table ========
    def names(d, size, data, nxt, lowest, refs=1):
        return place(d, W(VT_NAMES, refs, size, data, nxt, lowest))

    for k in range(3):
        d = {}
        at = place(d, R.randbytes(0x20))
        probe(0x494BF3, "@%x" % at, world(), d)
    for data in (0, 1):
        d = {}
        block = place(d, R.randbytes(32)) if data else 0
        at = names(d, 32, block, block + 8, block + 20)
        probe(0x494C25, "@%x" % at, world(), d)
        for flags in (0, 1, 2, 3):
            probe(0x494C09, "@%x,%x" % (at, flags), world(), d)
    for size in (0, 1, 32, 33, 100, 0x2000, 0x2001, 0xFFFFFFFF):
        d = {}
        at = names(d, 0x5A5A5A5A, 0x5A5A5A5A, 0x5A5A5A5A, 0x5A5A5A5A)
        probe(0x494A47, "@%x,%x" % (at, size), world(), d)
        probe(0x494C2A, "%x,%x" % (size, OUT), world(), mem((OUT, W(0x55555555))))
    for fails in (1, 2):
        probe(0x494C2A, "%x,%x" % (64, OUT), world(new_fails_at=fails), mem((OUT, W(0x55555555))))
    d = {}
    at = names(d, 7, 0x5A5A5A5A, 0x5A5A5A5A, 0x5A5A5A5A)
    probe(0x494A47, "@%x,%x" % (at, 64), world(new_fails_at=1), d)

    def add_name(size, texts, new, fails=0, spare=None, used_front=None, gap=64):
        """a table of `size` bytes that holds `texts`, then `new`; spare: instead of size, so many bytes free between pointers and texts.
        The block lies in the input, with `gap` bytes around it for what is written outside"""
        d = {}
        strings = b"".join(t + b"\0" for t in texts)
        if spare is not None:
            size = 4 * len(texts) + spare + len(strings)
        block = place(d, R.randbytes(gap + size + gap)) + gap
        low, at_text, pointers = block + size - len(strings), block + size, []
        for t in texts:
            at_text -= len(t) + 1
            pointers.append(at_text)
        b = bytearray(R.randbytes(size))
        for k, p in enumerate(pointers):
            b[4 * k:4 * k + 4] = A4(p)
            b[p - block:p - block + len(texts[k]) + 1] = texts[k] + b"\0"
        put(d, block, bytes(b))
        obj = names(d, size, block, block + 4 * len(pointers), low)
        text = place(d, new + b"\0")
        probe(0x494A6B, "@%x,%x" % (obj, text), world(new_fails_at=fails), d)

    for spare in range(0, 14):                               # the text and its pointer just fit, just do not
        add_name(0, [b"ab", b"c"], b"defg", spare=spare)
    for size in (8, 9, 10, 11, 15, 16, 20, 25, 30, 35, 40, 45, 50, 100, 101):      # 1.2 times, rounded down
        add_name(size, [b"q" * (size - 6)], b"z")
        add_name(size, [b"q" * (size - 6)], b"z" * (size // 3))
    for new in (b"", b"a", b"abc", b"abcdefgh" * 4, b"x" * 100):
        add_name(32, [b"one", b"two", b"three"], new)
        add_name(32, [b"root_bone", b"a"], new, fails=1)
    add_name(0, [], b"")
    add_name(0, [], b"name")                                 # a byte in front of the block
    add_name(4, [], b"name")
    add_name(5, [], b"a")
    add_name(64, [b"a"] * 8, b"bcd" * 9)
    for size in (0x80000000, 0x90000001, 0xFFFFFFF0, 0xD5555556, 0x2000):      # the size is unsigned on its way through the FPU
        d = {}
        obj = names(d, size, INPUT + 0x1000, INPUT + 0x1000 + 4 * 1, INPUT + 0x1000)
        text = place(d, b"abc\0")
        probe(0x494A6B, "@%x,%x" % (obj, text), world(), d)

    # ======== the reader ========
    class Scene:
        """the objects of one probe: d the pokes"""
        def __init__(self):
            self.d = {}

        def object(self, kind, data, type_, children=None, size=None):
            at = place(self.d, data)
            list_ = place(self.d, W(*children, 0)) if children is not None else 0
            return place(self.d, W(kind, 1, at, len(data) if size is None else size, type_, list_, 0))

        def data(self, what, data, children=None, size=None):
            type_ = T[what] if isinstance(what, str) else what
            return self.object(VT_DATA, data, type_, children, size)

        def ref(self, target):
            return place(self.d, W(VT_REF, 1, target, 0, 0, 0, 0))

        def stranger(self):
            """an object that answers neither question"""
            return place(self.d, W(VT_DATA, 1, 0, 0, 0, 0, 0))

        def near(self, what, word):
            """the id of a template but for one dword"""
            at = T[what]
            words = list(struct.unpack("<4I", exe.read(at, 16)))
            words[word] ^= 1
            return place(self.d, W(*words))

    exe = checks.Exe()

    # ---- the templates ----
    def coords(s, nv, n=None, **k):
        return s.data("coords", W(nv if n is None else n, *values(2 * nv)), **k)

    def colour(odd=0.3):
        return R.choice(ODD) if R.random() < odd else fl(R.choice([R.random(), R.choice([0, 1, 2, -1]), (R.randrange(256) + R.choice([-.5, 0, .5])) / 255]))

    def colours(s, rows):
        """rows: (vertex, r, g, b, a) or a vertex"""
        out = []
        for r in rows:
            out += list(r) if isinstance(r, tuple) else [r, colour(), colour(), colour(), colour()]
        return s.data("colours", W(len(rows), *out))

    def normals(s, faces, nn=4, nf=None, lengths=None, index=None, what="normals"):
        """faces: the mesh's polygons; the normal faces have their lengths unless told. index(f, k) → the normal of a corner"""
        rows = []
        for q, poly in enumerate(faces):
            n = len(poly) if lengths is None else lengths[q]
            rows += [n] + [index(q, k) if index else R.randrange(nn) for k in range(n)]
        return s.data(what, W(nn, *values(3 * nn), len(faces) if nf is None else nf, *rows))

    def by_vertex(s, nv, nf, n=None, faces=None):
        n = nv if n is None else n
        return s.data("normals", W(n, *values(3 * n), nf if faces is None else faces, *values(3 * nf)))

    def duplicates(s, firsts, n=None, orig=None):
        n = len(firsts) if n is None else n
        return s.data("duplicates", W(n, n if orig is None else orig, *firsts))

    def adjacency(s, ntri, n=None):
        n = 3 * ntri if n is None else n
        return s.data("adjacency", W(n, *[R.randrange(ntri + 1) if ntri else 0 for q in range(3 * ntri)]))

    def texture(s, name=b"tex.bmp"):
        text = place(s.d, name + b"\0")
        return s.data("filename", W(text))

    def material(s, textures=()):
        return s.data(R.choice([0x4D5CD4, T["pm"]]), W(*values(11)), children=list(textures))

    def materials(s, n, listed, objects, **k):
        return s.data("materials", W(n, len(listed), *listed), children=objects, **k)

    def pm(s, size):
        return s.data("pm", R.randbytes(size) if size else b"", size=size)

    def header(s, bones, a=4, b=12, **k):
        return s.data("header", struct.pack("<HHH", a, b, bones) + R.randbytes(2), **k)

    def weights(s, name, vertices, n=None):
        text = place(s.d, name + b"\0")
        n = len(vertices) if n is None else n
        return s.data("weights", W(text, n, *vertices, *values(len(vertices)), *values(16)))

    def fvf(s, fvf_, ndwords, rows=None, have=None):
        have = ndwords if have is None else have
        return s.data("fvf", W(fvf_, ndwords, *[R.getrandbits(32) for q in range(min(have, 24))]))

    POLY = {"one": (3, [[0, 1, 2]]), "quad": (4, [[0, 1, 2, 3]]), "two": (4, [[0, 1, 2], [2, 1, 3]]),
            "mix": (6, [[0, 1, 2], [2, 1, 3, 4], [5, 4, 3, 2, 1], [1, 3, 5, 0, 2, 4]])}

    def read(shape="two", children=None, nv=None, faces=None, out=None, delta=0, positions=None, tail=(), data_bytes=None, size=None, alias=(), **w):
        """children(s, nv, faces, ntri) → the mesh's children; out: which of the ten pointers are 0; alias: (k, j) = pointer k is pointer j's;
        delta: bytes the size is off; data_bytes, size: the mesh's data as they are"""
        s = Scene()
        if faces is None:
            nv, faces = POLY[shape]
        ntri = sum(max(len(p) - 2, 0) for p in faces)
        body = W(nv, *(values(3 * min(nv, 40)) if positions is None else positions), len(faces))
        for p in faces:
            body += W(len(p), *p)
        blob = body + W(*tail) if tail else body
        if data_bytes is not None:
            blob = data_bytes
        kids = children(s, nv, faces, ntri) if children else []
        obj = s.object(VT_DATA, blob, 0, kids, size=len(body) + delta if size is None else size)
        o = [OUT + 4 * k for k in range(10)]
        for k, j in alias:
            o[k] = o[j]
        for k in out or ():
            o[k] = 0
        adj, mat, nmat, mesh_out, pm_, pmsize, names_, matr, bones_, nbones = o
        args = [obj, w.pop("options", 0x220), DEVICE, adj, mat, nmat, mesh_out, pm_, pmsize, names_, matr, bones_, nbones]
        s.d.update(mem((OUT, W(*[0x55550000 + k for k in range(10)]))))
        probe(0x49179C, ",".join("%x" % x for x in args), world(**w), s.d)

    PM = (4, 5)                                              # most probes want no progressive mesh: without these, normals are by corner
    plain = lambda **k: read(out=PM, **k)

    # -- the arguments, the locale, the mesh's own data --
    for shape in POLY:
        plain(shape=shape)
        read(shape=shape)
    for k in range(10):
        read(out=(k,))
    read(out=tuple(range(10)))
    read(out=tuple(x for x in range(10) if x != 3))
    for loc in (C_LOCALE, GERMAN, CX, SMALL_C):
        plain(locale=loc)
        plain(locale=loc, delta=4)
    plain(no_dup=1)
    plain(no_dup=1, locale=C_LOCALE)
    for answer in (1,):
        plain(answer=answer)
    plain(nv=0, faces=[[0, 1, 2]])
    plain(nv=3, faces=[])
    plain(nv=0, faces=[])
    for delta in (-1, 1, 4, -4, -8, 1000, -20, -100):
        plain(delta=delta, tail=(3, 0, 1, 2))
        plain(shape="mix", delta=delta, tail=(5, 0, 1, 2, 3, 4))
    for n in (0, 1, 2):
        plain(nv=3, faces=[[0, 1, 2], list(range(n))])
        plain(nv=3, faces=[list(range(n)), [0, 1, 2]])
    plain(nv=3, faces=[[0, 1, 2]], delta=-16)
    plain(nv=2, faces=[[0, 1, 1]] * 2, delta=-4)
    plain(nv=3, faces=[[0, 1, 2]] * 3, delta=-16, tail=(3, 0, 1, 2))     # too few faces within the size
    for bad in (3, 4, NONE, 0x80000000):                     # an index past the vertices, at every place
        for k in range(5):
            p = [0, 1, 2, 0, 1]
            p[k] = bad
            plain(nv=3, faces=[[0, 1, 2], p])
    # counts that make the walk wrap: 4 * count + 4 is 4, 0, -20
    pos = values(9)
    for c_ in (0x40000000, 0x80000000, 0xC0000000):          # a face of 2 ** 30 corners is one dword: the size is just enough, the walk ends right
        plain(nv=3, faces=[[0, 1, 2]], data_bytes=W(3, *pos, 1, c_), size=48)
    jumps = pos[:5] + [5] + pos[6:]                          # back into the positions and forward to the end: only the size's own check says no
    plain(nv=3, faces=[[0, 1, 2]], data_bytes=W(3, *jumps, 2, 0xFFFFFFFA), size=48)
    plain(nv=3, faces=[[0, 1, 2]], data_bytes=W(3, *pos, 2, 3, 0, 1, 2, 0xFFFFFFFD), size=52)      # past the end and back onto it
    plain(nv=3, faces=[[0, 1, 2]], data_bytes=W(3, *pos, 1, 3, 0, 1, 2, NONE), size=64)            # enough faces, a word that stands still behind
    plain(nv=3, faces=[[0, 1, 2]], data_bytes=W(3, *pos, 2, 3, 0, 1, 2, NONE), size=60)            # one too few within the size, the same behind it
    for n in (7, 12, 20):
        plain(nv=n, faces=[list(range(n))])
    plain(nv=3, faces=[[0, 1, 2]], positions=[0x7FC00000, 0x7F800001, 0x80000000, 1, 2, 3, 4, 5, 6])

    # -- texture coordinates, colours --
    for shape in ("one", "mix"):
        plain(shape=shape, children=lambda s, nv, fs, nt: [coords(s, nv)])
        for n in (0, 1, NONE):
            plain(shape=shape, children=lambda s, nv, fs, nt: [coords(s, nv, n)])
    plain(shape="mix", children=lambda s, nv, fs, nt: [coords(s, nv, nv + 1)])
    plain(children=lambda s, nv, fs, nt: [coords(s, nv), coords(s, nv)])
    for _ in range(6):
        plain(shape="mix", children=lambda s, nv, fs, nt: [colours(s, [R.randrange(nv) for q in range(R.randrange(1, 7))])])
    plain(children=lambda s, nv, fs, nt: [colours(s, [])])
    for bad in (4, 5, NONE):
        plain(children=lambda s, nv, fs, nt: [colours(s, [0, bad, 1])])
        plain(children=lambda s, nv, fs, nt: [colours(s, [bad])])
    for k in (0, 1, 2, 127, 128, 254, 255, 256):            # the edges of the rounding, per channel
        for base in ((k - .5) / 255, k / 255, (k + .5) / 255):
            rows = [(q, *[(fl(base) + q - 1) & NONE] * 4) for q in range(3)]
            plain(children=lambda s, nv, fs, nt: [colours(s, rows)])
    for q in range(0, len(ODD), 4):
        rows = [(k, ODD[(q + k) % len(ODD)], ODD[(q + k + 1) % len(ODD)], ODD[(q + k + 2) % len(ODD)], ODD[(q + k + 3) % len(ODD)]) for k in range(4)]
        plain(children=lambda s, nv, fs, nt: [colours(s, rows)])
    for a, b_, cc, dd in ((0x3F800000, 0, 0, 0), (0, 0x3F800000, 0, 0), (0, 0, 0x3F800000, 0), (0, 0, 0, 0x3F800000), (0x3E800000, 0x3F000000, 0x3F400000, 0x3DCCCCCD)):
        plain(children=lambda s, nv, fs, nt: [colours(s, [(1, a, b_, cc, dd)])])

    # -- normals by corner, by vertex --
    for shape in POLY:
        plain(shape=shape, children=lambda s, nv, fs, nt: [normals(s, fs)])
    plain(children=lambda s, nv, fs, nt: [normals(s, fs), normals(s, fs, nn=2)])
    for nf in (0, 1, 3, NONE):
        plain(children=lambda s, nv, fs, nt: [normals(s, fs, nf=nf)])
    for lengths in ([0, 3], [1, 3], [2, 3], [4, 3], [3, 2], [3, 4], [NONE, 3]):
        plain(children=lambda s, nv, fs, nt: [normals(s, fs, lengths=[min(x, 8) for x in lengths])])
    plain(nv=3, faces=[[0, 1], [0, 1, 2]], children=lambda s, nv, fs, nt: [normals(s, fs)])
    for f_ in range(2):
        for k in range(4):
            for bad in (4, NONE):
                plain(shape="mix", children=lambda s, nv, fs, nt: [normals(s, fs, index=lambda q, j: bad if (q, j) == (f_ * 3, k) else j % 4)])
    plain(shape="mix", children=lambda s, nv, fs, nt: [normals(s, fs, nn=0, index=lambda q, j: 0)])
    for shape in ("one", "mix"):
        read(shape=shape, children=lambda s, nv, fs, nt: [by_vertex(s, nv, len(fs))])
    for n, nfaces in ((3, None), (5, None), (0, None), (4, 1), (4, 3), (4, 0), (3, 1)):
        read(children=lambda s, nv, fs, nt: [by_vertex(s, nv, len(fs), n, nfaces)])

    # -- duplication indices, adjacency --
    for firsts in ([0, 1, 2, 3], [0, 0, 2, 3], [0, 0, 0, 0], [0, 1, 0, 1], [3, 3, 3, 3], [0, 1, 1, 1], [2, 1, 2, 2]):
        plain(children=lambda s, nv, fs, nt: [duplicates(s, firsts)])
        plain(children=lambda s, nv, fs, nt: [duplicates(s, firsts), normals(s, fs)])
    for firsts in ([1, 2, 2, 3], [1, 2, 3, 0], [1, 0, 2, 3], [0, 0, 1, 3], [1, 1, 1, 2], [4, 0, 0, 0], [0, 1, 2, NONE], [0, 1, 5, 3]):     # no first of its own, past the end
        plain(children=lambda s, nv, fs, nt: [duplicates(s, firsts)])
    for n, orig in ((3, None), (5, None), (0, None), (4, 5), (4, 0), (4, 3), (4, NONE)):
        plain(children=lambda s, nv, fs, nt: [duplicates(s, [0, 1, 2, 3], n, orig)])
    plain(children=lambda s, nv, fs, nt: [duplicates(s, [0, 0, 2, 2]), duplicates(s, [0, 1, 2, 3])])
    for shape in ("one", "mix"):
        plain(shape=shape, children=lambda s, nv, fs, nt: [adjacency(s, nt)])
    for n in (0, 1, 5, 7, 9, NONE):
        plain(children=lambda s, nv, fs, nt: [adjacency(s, nt, n)])
    plain(children=lambda s, nv, fs, nt: [adjacency(s, nt), adjacency(s, nt)])

    # -- materials --
    def full(n, listed, textures=lambda q: 1, ref=0, objects=None):
        def kids(s, nv, fs, nt):
            objs = []
            for q in range(n if objects is None else objects):
                m = material(s, [texture(s, b"t%d_%d.bmp" % (q, j)) for j in range(textures(q))])
                objs.append(s.ref(m) if ref >> q & 1 else m)
            return [materials(s, n, listed, objs)]
        return kids

    for n in (1, 2, 3):
        for textures in (lambda q: 0, lambda q: 1, lambda q: q):
            plain(shape="mix", children=full(n, [R.randrange(n) for q in range(4)], textures))
    for listed in ([], [1], [1, 0], [1, 1, 1]):
        plain(shape="mix", children=full(2, listed))
    for listed in ([1, 0, 1], [1, 0, 1, 0], [0, 1, 0, 1, 1]):        # more faces listed than there are: the mesh's data is read on (a face of
        plain(children=full(2, listed), tail=(2, 0, 0) * 3)          # two corners is 3 dwords and has no triangle)
    plain(children=full(2, [0, 1, 9]), tail=(2, 0, 0))     # a face of two corners has no triangle: its index is not looked at
    plain(children=full(2, [0, 1], textures=lambda q: int(q < 2), objects=3))      # the extra one is written whole, past the array
    plain(children=full(1, [0, 0], textures=lambda q: 0, objects=2))
    for bad in (2, 3, NONE, 0x80000000):
        plain(children=full(2, [0, bad]))
        plain(shape="mix", children=full(2, [bad, 0, 1, 1]))
    for objects in (0, 1, 3):
        plain(children=full(2, [0, 1], objects=objects))
    plain(children=full(2, [0, 1], ref=1))
    plain(children=full(2, [0, 1], ref=3))
    plain(children=full(0, []))
    plain(children=full(0, [0, 1], objects=2))
    plain(children=lambda s, nv, fs, nt: full(2, [0, 1])(s, nv, fs, nt) + full(1, [0])(s, nv, fs, nt))
    plain(children=lambda s, nv, fs, nt: full(1, [0, 0])(s, nv, fs, nt) + full(2, [1, 0], textures=lambda q: 2)(s, nv, fs, nt))
    plain(children=lambda s, nv, fs, nt: full(2, [1, 1])(s, nv, fs, nt) + full(0, [])(s, nv, fs, nt))
    for n in (0x72, 0x80):                                    # no room for so many: refused
        plain(children=lambda s, nv, fs, nt: [materials(s, n, [0], [])])
    out_mat = lambda **k: read(out=PM + (1,), **k)
    out_mat(children=full(2, [0, 1]))
    read(out=PM + (2,), children=full(2, [0, 1]))
    plain(pack=0x8007000E, children=full(2, [0, 1]))
    plain(pack=1, children=full(2, [0, 1]))

    def odd_materials(s, nv, fs, nt):
        """what stands among a material's textures: another template, a near miss, a reference to a name"""
        t = texture(s, b"a.bmp")
        kids = [s.data("coords", W(1)), s.data(s.near("filename", 3), W(place(s.d, b"no\0"))), s.ref(texture(s, b"by_reference.tga")), t]
        return [materials(s, 1, [0, 0], [material(s, kids)])]

    plain(children=odd_materials)
    plain(children=lambda s, nv, fs, nt: [materials(s, 1, [0], [material(s, [texture(s, b"")])])])
    plain(children=lambda s, nv, fs, nt: [materials(s, 1, [0], [material(s, [texture(s, b"x" * 41)])])])
    plain(children=lambda s, nv, fs, nt: [materials(s, 1, [0], [s.stranger()])])
    plain(children=lambda s, nv, fs, nt: [materials(s, 1, [0], [material(s, [s.stranger()])])])
    plain(children=lambda s, nv, fs, nt: [materials(s, 1, [0], [material(s, [s.ref(0)])])])
    plain(children=lambda s, nv, fs, nt: [materials(s, 1, [0], [s.ref(0)])])

    # -- progressive mesh info --
    for size in (0, 1, 2, 3, 4, 5, 7, 16, 17):
        read(children=lambda s, nv, fs, nt: [pm(s, size)])
    plain(children=lambda s, nv, fs, nt: [pm(s, 8)])
    read(children=lambda s, nv, fs, nt: [pm(s, 8), pm(s, 12)])
    read(children=lambda s, nv, fs, nt: [s.data("pm", b"", size=0x3000)])

    # -- bones --
    def skinned(n, weights_, counts=None, names_=None, before=0, **hk):
        def kids(s, nv, fs, nt):
            rows = []
            for q in range(weights_):
                count = R.randrange(4) if counts is None else counts[q]
                rows.append(weights(s, names_[q] if names_ else b"bone%d" % q, [R.randrange(nv) for j in range(min(count, 6))], count))
            h_ = header(s, n, **hk)
            return rows[:before] + [h_] + rows[before:]
        return kids

    for n in (0, 1, 2, 3):
        for w_ in range(n + 1):
            plain(children=skinned(n, w_))
    plain(children=skinned(2, 3))                            # one more than there is room for
    plain(children=skinned(3, 2, before=1))
    plain(children=skinned(3, 2, before=2))
    plain(children=lambda s, nv, fs, nt: [weights(s, b"lone", [0, 1])])
    for k in (6, 7, 8):                                      # no names, no matrices, no bones asked for (the number of bones is always written)
        read(out=PM + (k,), children=skinned(2, 2))
        read(out=PM + (k,), children=skinned(2, 1))
        read(out=PM + (k,), children=skinned(2, 1), build=0x80004005)
    for count in (0, 1, 5, 6, 0x40000001, 0x40000000):
        plain(children=skinned(2, 1, counts=[count]))
    plain(children=skinned(1, 1, counts=[0x2000]))
    plain(children=skinned(2, 2, names_=[b"a_very_long_bone_name_that_fills_the_table_of_sixty_four_bytes_and_then_some", b"b"]))
    plain(children=skinned(4, 4, names_=[b"n" * 40, b"o" * 40, b"p" * 40, b"q" * 40]))
    for n in (0x100, 0x2AA, 0x2AB, 0x8000, 0xFFFF):
        plain(children=lambda s, nv, fs, nt: [header(s, n)])
    for n in (64, 128):
        plain(children=lambda s, nv, fs, nt: [header(s, n)])
    plain(children=lambda s, nv, fs, nt: skinned(2, 1)(s, nv, fs, nt) + skinned(1, 1)(s, nv, fs, nt))
    plain(children=lambda s, nv, fs, nt: skinned(1, 1)(s, nv, fs, nt) + skinned(2, 1)(s, nv, fs, nt), build=0x80004005)

    # -- FVFData --
    for f_ in (2, 0x12, 0x13, 0x52, 0x53, 0x152, 0x252, 0x800, 0x852, 0x952, 0x1852, 0x752, 0xF52, 0x10102, 0xFFFF0112, 0xAAAA0342):
        plain(children=lambda s, nv, fs, nt: [fvf(s, f_, 8)])
        plain(children=lambda s, nv, fs, nt: [fvf(s, f_, 8), coords(s, nv)])
    plain(children=lambda s, nv, fs, nt: [coords(s, nv), normals(s, fs), colours(s, [0])])
    plain(children=lambda s, nv, fs, nt: [coords(s, nv), colours(s, [0])])
    plain(children=lambda s, nv, fs, nt: [colours(s, [0]), normals(s, fs)])
    for n in (0, 1, 3, 4, 7, 9, 23, 0x40000002, 0x80000000):
        plain(children=lambda s, nv, fs, nt: [fvf(s, 0x40, n, have=min(n & 0xFF, 24))])
    plain(children=lambda s, nv, fs, nt: [fvf(s, 0x40, 4), fvf(s, 0x10, 8)])
    plain(children=lambda s, nv, fs, nt: [fvf(s, 0x40, 0x1000)])

    # -- what is passed over --
    def passed_over(s, nv, fs, nt):
        return [s.stranger(), s.ref(coords(s, nv)), s.data(0x4D5CD4, W(1, 2)), s.data(s.near("coords", 0), W(9)), s.ref(s.stranger())]

    plain(children=passed_over)
    read(children=passed_over)
    for what in T:
        for word in range(4):
            read(children=lambda s, nv, fs, nt: [s.data(s.near(what, word), W(*[0] * 8))])
    plain(odd=1, children=lambda s, nv, fs, nt: [s.stranger(), coords(s, nv), s.stranger()])
    plain(build=0x80004005)
    plain(build=1)
    plain(build=0x88760B5A, children=full(1, [0]))

    # -- two of the pointers the same variable: what is written last stands --
    for k, j in ((1, 0), (2, 0), (2, 1), (6, 0), (6, 2)):
        plain(alias=((k, j),))
        plain(alias=((k, j),), children=full(1, [0]))
    for k, j in ((8, 0), (8, 6), (7, 0), (6, 8), (9, 0), (6, 7)):
        plain(alias=((k, j),), children=skinned(2, 1))

    # -- everything, in other orders --
    def everything(order, pm_=False):
        def kids(s, nv, fs, nt):
            made = dict(coords=lambda: coords(s, nv), colours=lambda: colours(s, [0, 3, 1]),
                        normals=lambda: by_vertex(s, nv, len(fs)) if pm_ else normals(s, fs), duplicates=lambda: duplicates(s, [0, 1, 0, 3]),
                        adjacency=lambda: adjacency(s, nt), materials=lambda: full(2, [1, 0], textures=lambda q: 1, ref=2)(s, nv, fs, nt)[0],
                        header=lambda: header(s, 2), weights=lambda: weights(s, b"arm", [0, 2]), fvf=lambda: fvf(s, 0x40, 4), pm=lambda: pm(s, 8))
            return [made[n]() for n in order]
        return kids

    ALL = ["coords", "colours", "normals", "duplicates", "adjacency", "materials", "header", "weights", "fvf"]
    for q in range(8):
        order = list(ALL)
        R.shuffle(order)
        plain(children=everything(order))
    plain(children=everything(ALL))
    read(children=everything(ALL + ["pm"], True))
    plain(children=everything(ALL), answer=1)

    # -- every method refused in turn, every allocation --
    FEW = ["normals", "materials", "header", "weights", "fvf", "adjacency"]
    for n in range(1, 64):
        plain(children=everything(FEW), fail_at=n)
    for n in range(1, 64, 3):
        for code in (1, END):
            plain(children=everything(FEW), fail_at=n, fail_with=code)
    for n in range(1, 30):
        plain(children=everything(FEW), new_fails_at=n)
    for n in range(1, 8):
        read(children=everything(["pm", "normals", "coords"], True), new_fails_at=n)
        plain(children=skinned(1, 1, counts=[2]), new_fails_at=n, answer=1)
    for n in range(1, 25):
        plain(children=lambda s, nv, fs, nt: [materials(s, 2, [0, 1], [s.ref(material(s, [s.ref(texture(s))])), material(s, [texture(s)])])], fail_at=n)
    return P
