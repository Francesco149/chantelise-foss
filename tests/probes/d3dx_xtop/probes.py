"""d3dx_xtop's probes: made-up .x object trees, meshes and material buffers on a made-up d3dxof.dll, mesh reader and heap (system.c), each call
that may fail failing in turn. The vector and matrix functions are retail's own in both halves."""
import itertools, os, struct

from probelib import *

INPUT, HEAP, MEMORY, END = 0x9C3C370, 0x9C3E800, 0x9C40800, 0x9C448C0   # the input, operator new's blocks, what the stand-ins hand out
OUT = S4                                                    # where results go
VT_MESH, VT_FILE, VT_ENUM, VT_DATA, VT_CHILD, VT_BUFFER, VT_VB = (FDATA + o for o in (0, 0x60, 0x80, 0xA0, 0xC0, 0xD0, 0xE0))
ID_MESH, ID_FRAME, ID_TRANSFORM = 0x4D6518, 0x4D6538, 0x4D6548
NONE, NO_DATA, FAIL = 0xFFFFFFFF, 0x88760B5A, 0x80004005
JUNK = 0x55555555
MARK = 1                                                    # a child that is no data object

fl = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
ODD = [0, 0x80000000, fl(1), fl(-1), 1, 0x807FFFFF, 0x7F800000, 0xFF800000, 0x7FC00000, 0x7FC01234, 0x7F800001, 0x7F7FFFFF, 0xFF7FFFFF]


def stride(fvf):
    pos = fvf & 14
    n = 12 if pos == 2 else 16 if pos == 4 else 12 + 4 * (pos // 2 - 2) if pos >= 6 else 0
    n += 12 * bool(fvf & 0x10) + 4 * sum(bool(fvf & b) for b in (0x20, 0x40, 0x80))
    return n + sum((8, 12, 16, 4)[fvf >> (16 + 2 * q) & 3] for q in range(min(fvf >> 8 & 15, 8)))


def make(build):
    P = Probes(94)
    R, add = P.random, P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build)
    f = lambda n: system.sym["f_" + n]
    c = lambda n: system.sym["c_" + n]
    BASE = {**system.imports(GetModuleHandleA=0x4D117C, LoadLibraryA=0x4D1178, GetProcAddress=0x4D1174, GetLastError=0x4D1170),
            **jump(0x49179C, f("Read")), **jump(0x48C43F, f("Skin")), **jump(0x483C05, f("Bones")), **jump(0x48C4DD, f("CreateMesh")),
            **jump(0x4834E3, f("CreateBuffer")), **jump(0x4C2132, c("new")), **jump(0x4C20EC, c("delete")), H: SEED}
    for vt, slots in ((VT_MESH, {0x0C: "Pointer", 0x10: "NumFaces", 0x14: "NumVertices", 0x18: "FVF", 0x20: "Options", 0x28: "Clone", 0x30: "GetVB", 0x38: "LockVB",
                                 0x3C: "UnlockVB", 0x40: "LockIB", 0x44: "UnlockIB", 0x58: "LockAttributes", 0x5C: "UnlockAttributes"}),
                      (VT_FILE, {0x0C: "CreateEnum", 0x14: "Register"}), (VT_ENUM, {0x0C: "NextTop"}),
                      (VT_DATA, {0x14: "GetData", 0x18: "GetType", 0x1C: "NextChild"}), (VT_BUFFER, {0x0C: "Pointer"}), (VT_VB, {0x2C: "Lock", 0x30: "Unlock"})):
        BASE.update({vt + o: i(f(n)) for o, n in {**slots, 4: "AddRef", 8: "Release"}.items()})
    BASE.update({VT_CHILD: i(f("QueryInterface")), VT_CHILD + 4: i(f("AddRef")), VT_CHILD + 8: i(f("Release"))})

    class Case:
        """one probe's input, built from INPUT up"""
        def __init__(self):
            self.d, self.top = {}, INPUT
            self.file = self.words(VT_FILE, 7)
            self.enum = self.words(VT_ENUM, 8)
            self.list = 0

        def room(self, b):
            at, size = self.top, (len(b) + 15) & ~15
            self.top += size + 16
            assert self.top <= HEAP, "input full"
            put(self.d, at, b + R.randbytes(size - len(b) + 16))       # a copy or a read that goes too far shows
            return at

        def words(self, *v):
            return self.room(W(*v))

        def text(self, s):
            return self.room(s.encode("latin1") + b"\0")

        def materials(self, names):
            """D3DXMATERIALs with these texture names (None: none)"""
            ptr = [0 if n is None else self.text(n) for n in names]
            return self.room(b"".join(R.randbytes(68) + A4(p) for p in ptr)) if names else self.words(0)

        def buffer(self, mem, size=0, refs=5):
            return self.words(VT_BUFFER, refs, mem, size, 0)

        def values(self):
            return fl(R.uniform(-9, 9)) if R.random() < .85 else R.choice(ODD)

        def blocks(self, nv, nf, fvf, options, ib=None, adjacency=None, attributes=None):
            """→ vertex, index, attribute blocks, adjacency"""
            wide = options & 1
            vb = self.room(W(*[self.values() for q in range(nv * stride(fvf) // 4)])) if nv else self.words(0)
            if ib is None:
                ib = [R.choice([R.randrange(max(nv, 1)), R.randrange(max(nv, 1)), NONE if wide else 0xFFFF, 0xFFFE]) for q in range(3 * nf)]
            ibm = self.room(struct.pack("<%d%s" % (len(ib), "I" if wide else "H"), *ib)) if ib else self.words(0)
            at = self.words(*(attributes if attributes is not None else [R.randrange(3) for q in range(nf)])) if nf else self.words(0)
            if adjacency is None:
                adjacency = [R.choice([NONE, NONE, R.randrange(max(nf, 1)), 0, 0xFFFFFFFE, 0xFFFF]) for q in range(3 * nf)]
            return vb, ibm, at, (self.words(*adjacency) if adjacency else self.words(0))

        def mesh(self, nv=3, nf=1, fvf=0x12, options=0, vertices_say=None, faces_say=None, refs=3, **k):
            """a stand-in mesh → (object, adjacency block)"""
            vb, ib, at, adj = self.blocks(nv, nf, fvf, options, **k)
            return self.words(VT_MESH, refs, nv if vertices_say is None else vertices_say, nf if faces_say is None else faces_say, fvf, options,
                              vb, ib, at, 0, 0, 0), adj

        # ---- the tree of a file ----
        def node(self, kind, data=0, size=0, children=(), spec=0):
            guid = self.room(bytes.fromhex(kind)) if isinstance(kind, str) else kind      # a copy of an id, or one of the exe's
            kids = self.words(*children, 0)
            return self.words(VT_DATA, 1, guid, data, size, kids, 0, spec)

        def spec(self, hr=0, nv=3, nf=1, fvf=0x12, options=0, mats=("a.tga",), bones=0, **k):
            vb, ib, at, adj = self.blocks(nv, nf, fvf, options, **k)
            names = list(mats or ())
            return self.words(hr, nv, nf, fvf, options, len(names), self.materials(names) if mats is not None else 0, adj, vb, ib, at, bones)

        def mesh_node(self, **k):
            return self.node(ID_MESH, spec=self.spec(**k))

        def matrix(self, m):
            return self.room(W(*m))

        def transform(self, m=None):
            return self.node(ID_TRANSFORM, data=self.matrix(m or matrix()), size=64)

        def frame(self, *children):
            return self.node(ID_FRAME, children=children)

        def top_list(self, *nodes):
            self.list = self.words(*nodes, 0)

        def world(self, **k):
            v = dict(count=0, fail_at=0, fail_with=FAIL, answer=0, odd=0, news=0, new_fails_at=0, heap_top=HEAP, top=MEMORY, module=0x12340000,
                     library=0x23450000, proc=1, nle=0, le=(5, 5, 5), file=self.file, enum=self.enum, list=self.list)
            assert not set(k) - set(v), k
            v.update(k)
            le = v.pop("le")
            names = list(v)
            w = [v[n] for n in names[:names.index("file")]] + list(le) + [v["file"], v["enum"], v["list"]]
            return mem((FS, W(*w)))

        def add(self, va, args, out=None, **k):
            d = {**BASE, **self.world(**k), **mem((OUT, W(*(out if out is not None else [JUNK] * 8)))), **self.d}
            add(va, ",".join("%x" % (a & NONE) for a in args), d)

    def matrix(kind=None):
        kind = kind or R.choice(["any", "any", "move", "mirror", "scale", "odd", "one"])
        one = [fl(1 if q % 5 == 0 else 0) for q in range(16)]
        if kind == "one":
            return one
        if kind == "move":
            one[12:15] = [fl(R.uniform(-9, 9)) for q in range(3)]
            return one
        if kind in ("mirror", "scale"):
            for q in (0, 5, 10):
                one[q] = fl(R.choice([-1, -3, 2, .125]) if kind == "mirror" else R.uniform(.01, 40))
            return one
        m = [fl(R.uniform(-2, 2)) for q in range(16)]
        if kind == "odd":
            m[R.randrange(16)] = R.choice(ODD)
        return m

    NAMES = [None, "", "a", "ab", "abc", "tex.tga", "water_01.bmp", "x" * 31]

    def names(n):
        return [R.choice(NAMES) for q in range(n)]

    # ---- materials into one buffer ----
    def pack(nm, **k):
        x = Case()
        x.add(0x494E91, [x.materials(nm), len(nm), OUT], **k)

    for n in range(6):
        for q in range(4 if n else 1):
            pack(names(n))
    for nm in ([None], [""], ["", ""], [None, "a"], ["a", None], ["abc", "de", "f"], ["x" * 31, "", None, "y"]):
        pack(nm)
    for fail in (FAIL, NONE):
        for odd in (0, 1):
            pack(["a", "bc"], fail_at=1, fail_with=fail, odd=odd)
    for ok in (1, 0x7FFFFFFF):
        pack(["a"], answer=ok)
        pack([], answer=ok)

    # ---- two material buffers into one ----
    def join(a, b, n1=None, n2=None, **k):
        x = Case()
        ba = x.buffer(x.materials(a)) if a is not None else 0
        bb = x.buffer(x.materials(b)) if b is not None else 0
        x.add(0x494F8A, [ba, len(a or ()) if n1 is None else n1, bb, len(b or ()) if n2 is None else n2, OUT], **k)

    for a in (None, [], ["a"], [None, "bcd"]):
        for b in (None, [], ["ef"], ["", None, "g"]):
            join(a, b)
            join(a, b, answer=1)
    for fail in (FAIL, NONE, 1):
        for at in (1, 2, 3):
            for odd in (0, 1):
                join(["a", "bb"], ["ccc"], fail_at=at, fail_with=fail, odd=odd)
    join(["a"], ["b"], new_fails_at=1)
    join(["a"], ["b"], n1=0x38E38E3, n2=1, new_fails_at=1)          # 72 * n wraps: 0x20 asked, refused
    join(["a"], ["b"], n1=0x1FFFFFFF, n2=2, new_fails_at=1)
    join(["a"], ["b"], n1=100, n2=1)                                # more than the heap gives
    join(None, ["a"], n1=9, n2=9)
    join(["a"], None, n1=9, n2=9)
    for q in range(20):
        join(names(R.randrange(1, 4)), names(R.randrange(1, 4)))

    # ---- two meshes into one ----
    def meshes(m1={}, m2={}, n1=2, n2=1, mats=(1, 1), adj=(1, 1), outs=(1, 1, 1, 1), null=(), device=0x1234000, **k):
        x = Case()
        a, aa = x.mesh(**m1)
        b, ba = x.mesh(**m2)
        ma = x.buffer(x.materials(names(n1))) if mats[0] else 0
        mb = x.buffer(x.materials(names(n2))) if mats[1] else 0
        args = [a, aa if adj[0] else 0, ma, n1, b, ba if adj[1] else 0, mb, n2, device] + [OUT + 4 * q if outs[q] else 0 for q in range(4)]
        for q in null:
            args[q] = 0
        x.add(0x49125C, args, **k)

    M = lambda nv=3, nf=1, **k: dict(nv=nv, nf=nf, **k)
    for nv1, nf1, nv2, nf2 in ((3, 1, 3, 1), (4, 2, 3, 1), (3, 1, 5, 4), (0, 0, 3, 1), (3, 1, 0, 0), (0, 0, 0, 0), (7, 4, 1, 2), (1, 3, 2, 3)):
        for o1, o2 in ((0, 0), (1, 1), (1, 0), (0, 1)):
            meshes(M(nv1, nf1, options=o1), M(nv2, nf2, options=o2))
    for o1, o2 in ((0x220, 0x220), (0x220, 0x221), (0x221, 0x220), (0x110, 0x220), (0x1001, 1), (0, 0x10000)):
        meshes(M(4, 2, options=o1), M(3, 2, options=o2))
    for fvf1, fvf2 in ((0x12, 0x12), (0x112, 0x112), (2, 0x112), (0x112, 2), (0x52, 0x112), (0x102, 0x12), (0x22, 0x12), (0x12, 0x22), (0x10102, 0x102),
                       (0x102, 0x10102), (0x142, 0x142), (6, 0x12), (0x42, 0x82), (0x202, 0x112)):
        for o1, o2 in ((0, 0), (1, 0)):
            meshes(M(3, 2, fvf=fvf1, options=o1), M(2, 1, fvf=fvf2, options=o2))
    for a in ((0, 0), (0, 1), (1, 0)):
        meshes(M(3, 2), M(3, 2), adj=a)
        meshes(M(3, 2), M(3, 2), mats=a)
        meshes(M(3, 2, options=1), M(3, 2, options=1), adj=a, mats=a)
    for outs in itertools.product((0, 1), repeat=3):
        meshes(outs=(1,) + outs)
        meshes(outs=(1,) + outs, mats=(0, 0))
    for null in ((0,), (4,), (9,), (0, 4), (0, 9), (4, 9)):
        meshes(null=null)
    for n1, n2 in ((0, 0), (0, 3), (3, 0), (1, 1), (5, 2)):
        meshes(M(3, 2), M(3, 3), n1=n1, n2=n2)
    meshes(M(3, 1), M(3, 1), n1=0x80000000, n2=1, mats=(0, 0))       # the second's numbers wrap
    meshes(M(3, 1), M(3, 1, attributes=[NONE]), n1=7, mats=(0, 0))
    for wide in (0, 1):                                              # every kind of index and neighbour on both sides
        none = NONE if wide else 0xFFFF
        ib = [0, 1, 2, none, 0xFFFE, 3, none, none, 0]
        meshes(M(4, 3, options=wide, ib=ib, adjacency=[NONE, 0, 1, 2, NONE, 0xFFFF, 0xFFFFFFFE, NONE, 0]),
               M(4, 3, options=wide, ib=ib, adjacency=[NONE, 0, 1, 2, NONE, 0xFFFF, 0xFFFFFFFE, NONE, 0]))
        meshes(M(0xC, 1, options=wide, ib=[0, 1, 2]), M(4, 3, options=wide, ib=ib))
    for big in (0xFFFD, 0xFFFE, 0xFFFF, 0x10000, 0x10001):            # where 16 bits end (the new mesh is refused above 16)
        for side in (0, 1):
            small = M(1, 1)
            for key in ("vertices_say", "faces_say"):
                m = [small, small]
                m[side] = M(1, 1, **{key: big})
                meshes(*m)
                other = [M(1, 1), M(1, 1)]
                other[side] = M(1, 1, **{key: big - 1})
                meshes(other[0], other[1])
    for key in ("vertices_say", "faces_say"):                        # the sums wrap; the new mesh (the 6th call that may fail) is refused
        meshes(M(3, 1, **{key: NONE}), M(3, 1, **{key: 3}), fail_at=6)
        meshes(M(3, 1, **{key: 0x80000000}), M(3, 1, **{key: 0x80000000}), fail_at=6)
    for fvf2, o2 in ((0x12, 0), (0x112, 1)):                          # every call failing, with and without its writing
        for at in range(1, 27):
            for odd in (0, 1):
                meshes(M(4, 2), M(3, 1, fvf=fvf2, options=o2), fail_at=at, odd=odd)
    for fvf1, fvf2 in ((0x112, 0x12), (0x12, 0x102)):                 # only the second cloned; both
        for at in (1, 2):
            for fail in (FAIL, NONE):
                for odd in (0, 1):
                    meshes(M(3, 1, fvf=fvf1), M(3, 1, fvf=fvf2), fail_at=at, fail_with=fail, odd=odd)
    for fail in (NONE, 1, 0x7FFFFFFF):
        for at in range(1, 18):
            meshes(M(4, 2, fvf=2), M(3, 1), fail_at=at, fail_with=fail, odd=1)
    for at in (1, 2):
        for odd in (0, 1):
            meshes(new_fails_at=at, odd=odd)
    for ok in (1, 0x7FFFFFFF):
        meshes(M(4, 2), M(3, 1, fvf=0x112), answer=ok)
    for q in range(120):
        fvfs = [2, 0x12, 0x112, 0x52, 0x102, 0x142]
        meshes(M(R.randrange(1, 7), R.randrange(0, 5), fvf=R.choice(fvfs), options=R.choice([0, 0, 1, 0x220, 0x221])),
               M(R.randrange(1, 7), R.randrange(0, 5), fvf=R.choice(fvfs), options=R.choice([0, 0, 1, 0x220, 0x221])),
               n1=R.randrange(4), n2=R.randrange(4), mats=(R.randrange(2), R.randrange(2)), adj=(R.randrange(2), R.randrange(2)))

    # ---- one mesh object into a skinned mesh ----
    def skin(spec=dict(), args=(1,) * 6, options=0, device=0x1234000, **k):
        x = Case()
        node = x.node(ID_MESH, spec=x.spec(**spec))
        adj, mats, n, nm, offs, out = (OUT + 4 * q if args[q] else 0 for q in range(6))
        x.add(0x4929B6, [node, options, device, adj, mats, n, nm, offs, out], **k)

    for bones in (0, 0x9C3C000):
        for hr in (0, FAIL, NO_DATA, 1):
            skin(dict(hr=hr, bones=bones))
            skin(dict(hr=hr, bones=bones, mats=None), answer=1)
    for gone in range(32):                                            # outputs not asked for: only when all goes well
        skin(args=tuple(0 if q < 5 and gone >> q & 1 else 1 for q in range(6)))
    for gone in (32, 33, 34, 36, 40, 48, 63):
        for hr in (0, FAIL):
            skin(dict(hr=hr), args=tuple(0 if gone >> q & 1 else 1 for q in range(6)))
    for options in (1, 0x220, 0x110, NONE):
        skin(options=options)
    for fail in (FAIL, NONE, NO_DATA, 1, 0x7FFFFFFF):
        for at in (1, 2, 3):
            for odd in (0, 1):
                for bones in (0, 0x9C3C000):
                    for hr in (0, FAIL):
                        skin(dict(bones=bones, hr=hr), fail_at=at, fail_with=fail, odd=odd)
    skin(dict(bones=0x9C3C000), odd=1, answer=FAIL)

    # ---- one data object of the file ----
    def walk(build, m=None, so_far=None, cells=(0, 1, 2, 3), **k):
        """build(case) → the node; so_far: None = nothing yet, else (mesh kwargs, materials, their number); cells: which of the four cells at OUT
        the mesh, the adjacency, the materials and their number are given (the same one twice: what is released is cleared first)"""
        x = Case()
        node = build(x)
        under = x.matrix(m or matrix())
        if so_far is None:
            out = [0, JUNK, JUNK, JUNK]
        else:
            mk, have, count = so_far
            mesh, adj = x.mesh(**mk)
            out = [mesh, x.buffer(adj), x.buffer(x.materials(have)) if have is not None else 0, count]
        x.add(0x492ACE, [node, under, k.pop("options", 0x220), k.pop("device", 0x1234000)] + [OUT + 4 * q for q in cells], out=out, **k)

    SO_FAR = (M(3, 1), ["z.tga"], 1)
    ONE = lambda **k: (lambda x: x.mesh_node(**k))
    # the adjacency's cell is the mesh's (so the mesh is asked for the pointer: none, having no vertex), or the materials' (with none counted)
    walk(ONE(), so_far=(M(0, 1), ["z"], 1), cells=(0, 0, 2, 3))
    walk(ONE(), so_far=(M(0, 1), None, 0), cells=(0, 0, 2, 3))
    walk(ONE(), so_far=(M(3, 1), ["z"], 0), cells=(0, 1, 1, 3))
    walk(ONE(mats=None), so_far=(M(3, 1), ["z"], 0), cells=(0, 1, 1, 3))
    FVFS = (2, 0x12, 0x112, 0x52, 0x152, 0x212, 6, 0x42, 0x10112)
    for fvf in FVFS:
        for kind in ("one", "move", "mirror", "scale", "any", "odd"):
            walk(ONE(nv=R.randrange(1, 4), fvf=fvf), m=matrix(kind))
    for nv in (0, 1, 5, 7):
        walk(ONE(nv=nv))
        walk(ONE(nv=nv, fvf=2), so_far=SO_FAR)
    for hr in (0, 1, FAIL, NO_DATA, NONE):
        for so in (None, SO_FAR):
            walk(ONE(hr=hr), so_far=so)
            walk(ONE(hr=hr), so_far=so, odd=1)
    walk(ONE(mats=None))
    walk(ONE(mats=()), so_far=(M(3, 1), None, 0))
    walk(ONE(mats=("a", "b")), so_far=(M(4, 2, fvf=0x112, options=1), ["c", None], 2))
    walk(ONE(), so_far=(M(3, 1), None, 3))
    for options, device in ((0, 0x1111000), (1, 0x2222000)):
        walk(ONE(options=options & 1), options=options, device=device)

    def other(kind_hex, **k):
        return lambda x: x.node(kind_hex, **k)

    ids = {ID_MESH: "44ab823dda62cf11ab390020af71e433", ID_FRAME: "46ab823dda62cf11ab390020af71e433", ID_TRANSFORM: "413ff2f68676cf118f520040333594a3"}
    for known in ids.values():                                        # ids that differ from a known one in one bit of one dword
        for word in range(4):
            b = bytearray.fromhex(known)
            b[4 * word + R.randrange(4)] ^= 1 << R.randrange(8)
            walk(lambda x: x.node(b.hex(), spec=x.spec(), children=(x.mesh_node(),), data=x.matrix(matrix("any")), size=64))
        walk(lambda x: x.node(known, spec=x.spec(), data=x.matrix(matrix("any")), size=64))
    for fail in (FAIL, NONE, 1):
        for at in (1, 2):
            for odd in (0, 1):
                walk(lambda x: x.transform(), fail_at=at, fail_with=fail, odd=odd)
    for size in (0, 63, 64, 65):
        walk(lambda x: x.node(ID_TRANSFORM, data=x.matrix(matrix("any")), size=size))
    for kind in ("one", "move", "mirror", "odd", "any"):
        walk(lambda x: x.transform(), m=matrix(kind))
        walk(lambda x: x.transform(matrix(kind)))

    TREES = {
        "empty": lambda x: x.frame(),
        "one": lambda x: x.frame(x.mesh_node()),
        "placed": lambda x: x.frame(x.transform(), x.mesh_node()),
        "late": lambda x: x.frame(x.mesh_node(), x.transform(), x.mesh_node()),
        "twice": lambda x: x.frame(x.transform(), x.transform(), x.mesh_node()),
        "nested": lambda x: x.frame(x.transform(matrix("move")), x.frame(x.transform(matrix("mirror")), x.mesh_node())),
        "ref first": lambda x: x.frame(MARK, x.mesh_node()),
        "ref last": lambda x: x.frame(x.mesh_node(), MARK),
        "ref only": lambda x: x.frame(MARK),
        "ref between": lambda x: x.frame(x.mesh_node(), MARK, x.mesh_node()),
        "unknown": lambda x: x.frame(x.node("00112233445566778899aabbccddeeff"), x.mesh_node()),
        "unknown last": lambda x: x.frame(x.node("00112233445566778899aabbccddeeff")),
        "no data": lambda x: x.frame(x.mesh_node(hr=NO_DATA), x.mesh_node()),
        "bad": lambda x: x.frame(x.mesh_node(), x.mesh_node(hr=FAIL), x.mesh_node()),
    }
    for name, tree in TREES.items():
        walk(tree)
        walk(tree, so_far=SO_FAR)
        walk(tree, answer=1)
        walk(tree, answer=0x7FFFFFFF, so_far=SO_FAR)
    for so in (None, SO_FAR):                                         # every call failing
        for at in range(1, 30):
            for odd in (0, 1):
                walk(ONE(fvf=0x112), so_far=so, fail_at=at, odd=odd)
    for at in range(1, 16):
        for fail, odd in ((FAIL, 0), (NONE, 1), (1, 1)):
            walk(TREES["ref between"], fail_at=at, fail_with=fail, odd=odd)
    for at in range(1, 8):
        for odd in (0, 1):
            walk(TREES["placed"], fail_at=at, odd=odd)
    for at in (1, 2):
        walk(ONE(), so_far=SO_FAR, new_fails_at=at)

    # ---- a whole file ----
    def load(build, args=(1, 1, 1, 1), name="model.x", options=0x220, device=0x1234000, mesh_out=True, count=None, **k):
        x = Case()
        x.top_list(*build(x))
        adj, mats, n = (OUT + 4 * (q + 1) if args[q] else 0 for q in range(3))
        x.add(0x492E98, [x.text(name) if name is not None else 0, options, device, adj, mats, n, OUT if mesh_out else 0],
              out=None if count is None else [JUNK, JUNK, JUNK, count], **k)

    FILES = {
        "none": lambda x: [],
        "frame only": lambda x: [x.frame(x.transform())],
        "one": lambda x: [x.mesh_node()],
        "bare": lambda x: [x.mesh_node(mats=None)],
        "no materials": lambda x: [x.mesh_node(mats=())],
        "two": lambda x: [x.mesh_node(), x.mesh_node(fvf=0x112)],
        "framed": lambda x: [x.node("00112233445566778899aabbccddeeff"), x.frame(x.transform(), x.mesh_node()), x.mesh_node()],
        "moved twice": lambda x: [x.transform(), x.frame(x.mesh_node()), x.transform(), x.mesh_node()],
        "bad second": lambda x: [x.mesh_node(), x.mesh_node(hr=FAIL)],
        "skipped": lambda x: [x.mesh_node(hr=NO_DATA)],
        "failing": lambda x: [x.frame(x.mesh_node(), MARK)],
    }
    for name, file in FILES.items():
        load(file)
        load(file, args=(0, 0, 0))
        load(file, answer=1)
    for gone in range(8):
        args = tuple(0 if gone >> q & 1 else 1 for q in range(3))
        for name in ("one", "no materials", "bare", "two", "bad second"):
            load(FILES[name], args=args)
    for name in ("none", "frame only", "skipped"):
        load(FILES[name], count=0)
        load(FILES[name], count=0, answer=1)
    load(FILES["one"], name=None)
    load(FILES["one"], mesh_out=False)
    load(FILES["one"], name=None, mesh_out=False, args=(0, 0, 0))
    load(FILES["one"], name="")
    for module in (0, 0x12340000):
        for library in (0, 0x23450000):
            for proc in (0, 1):
                load(FILES["one"], module=module, library=library, proc=proc)
    for le in ((5, 6, 7), (0x12345, 0x23456, 0x34567), (0, 5, 6), (5, 0, 0), (0x80070002, 9, 8), (NONE, 2, 3), (1, 0x80004005, 1), (0x7FFFFFFF, 0xFFFF0001, 2),
               (0x80000000, 0x10000, 4), (0, 0, 0)):
        load(FILES["one"], proc=0, le=le)
        load(FILES["one"], module=0, library=0, le=le, args=(0, 0, 0))
    for name in ("one", "two"):
        for at in range(1, 34):
            for odd in (0, 1):
                load(FILES[name], fail_at=at, odd=odd)
    for name in ("no materials", "bare"):
        for at in range(1, 24):
            for odd in (0, 1):
                load(FILES[name], fail_at=at, odd=odd)
                if odd:
                    load(FILES[name], args=(0, 0, 0), fail_at=at, fail_with=NONE, odd=odd)
    for at in range(1, 20):
        load(FILES["framed"], fail_at=at, fail_with=1, odd=1)
        load(FILES["framed"], fail_at=at, fail_with=0x8876086C, args=(0, 1, 0))
    return P
