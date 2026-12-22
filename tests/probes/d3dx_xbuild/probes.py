"""d3dx_xbuild's probes: made-up faces, vertices and corners of up to a few faces (and, for the two limits of 16-bit indices, 0xffff of them in a
stretch of .data) on d3dx_mesh's made-up device and heap (system.c); the mesh is retail's own in both halves."""
import math, os, struct

from probelib import *

INPUT, HEAP, MEMORY, OBJECTS, END = 0x9C3C370, 0x9C3E800, 0x9C42000, 0x9C44000, 0x9C448C0   # the input, then what the stand-ins hand out
DEVICE, D3D = S3, S3 + 0x40
OUT = S4                                                   # the mesh's place and the adjacency's
VT_DEVICE, VT_D3D, VT_BUFFER = FDATA, FDATA + 0x160, FDATA + 0x180
CACHE = 0x9E9F248                                          # the device asked last, size, restart length
FAR_VERTICES, FAR_FACES = 0x600000, 0xB00000               # .data the game has not touched: room for 0xffff of them
NONE = 0xFFFFFFFF

fl = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
ODD = [0x00000000, 0x80000000, 0x3F800000, 0xBF800000, 0x3F000000, 0x00000001, 0x807FFFFF, 0x00800000, 0x7F800000, 0xFF800000, 0x7FC00000, 0xFFC00000,
       0x7FC01234, 0xFFD00000, 0x7F800001, 0xFF800001, 0x7FA00000, 0x7F7FFFFF, 0xFF7FFFFF, 0x3F800001, 0x3F7FFFFF, 0x40000000, 0x41200000, 0x1E3CE508]


def stride(fvf):
    pos = fvf & 14
    n = 12 if pos == 2 else 16 if pos == 4 else 12 + 4 * (pos // 2 - 2) if pos >= 6 else 0
    n += 12 * bool(fvf & 0x10) + 4 * sum(bool(fvf & b) for b in (0x20, 0x40, 0x80))
    return n + sum((8, 12, 16, 4)[fvf >> (16 + 2 * q) & 3] for q in range(min(fvf >> 8 & 15, 8)))


def make(build):
    P = Probes(808)
    R, add = P.random, P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build, BUFFER_VT=VT_BUFFER)
    f = lambda n: system.sym["f_" + n]
    c = lambda n: system.sym["c_" + n]
    BASE = {**system.imports(GetProcessHeap=0x4D1160, HeapValidate=0x4D115C), **jump(0x494CD2, c("mute")), **jump(0x4C2132, c("zeroed")),
            **jump(0x4C20EC, c("delete")), **jump(0x495667, c("normals")), **jump(0x4953CC, c("colours")), **jump(0x48384D, f("offset")), H: "0"}
    for vt, slots in ((VT_DEVICE, {0x18: "GetDirect3D", 0x1C: "GetDeviceCaps", 0x5C: "CreateVertexBuffer", 0x60: "CreateIndexBuffer", 0x104: "GetInfo"}),
                      (VT_D3D, {0x14: "GetAdapterIdentifier"}), (VT_BUFFER, {0x2C: "Lock", 0x30: "Unlock"})):
        BASE.update({vt + o: i(f(n)) for o, n in {**slots, 4: "AddRef", 8: "Release"}.items()})
    for at, vt, refs in ((DEVICE, VT_DEVICE, 40), (D3D, VT_D3D, 60)):
        BASE.update(mem((at, W(vt, refs, 0, 0, 0))))

    def world(mode=0, step=12, **k):
        v = dict(count=0, fail_at=0, fail_with=0x80004005, answer=0, odd=0, news=0, new_fails_at=0, heap_top=HEAP, memory_top=MEMORY, object_top=OBJECTS,
                 adapter=3, vendor=0x10DE, chip=0x0150, info_answer=0)
        assert not set(k) - set(v), k
        v.update(k)
        w = list(v.values()) + [0x48434143, 1, 24, 16, D3D, mode, step]
        return {**BASE, **mem((FS, W(*w)), (CACHE, W(0, 0x91, 0x92)))}

    def pool():
        """→ (pokes, room(bytes, spare) → where): the input, filled from INPUT up"""
        d, top = {}, [INPUT]

        def room(b, pad=True):
            at, size = top[0], (len(b) + 15) & ~15
            top[0] += size + (16 if pad else 0)
            assert top[0] <= HEAP, "input full"
            put(d, at, b + (R.randbytes(size - len(b) + 16) if pad else b""))    # a copy or a read that goes too far shows
            return at

        return d, room

    def value(odd=0.3):
        return R.choice(ODD) if R.random() < odd else fl(R.choice([R.uniform(-2, 2), R.uniform(-1000, 1000), R.randrange(-4, 5) * .25, R.uniform(0, 1)]))

    def vertex(position=None, colour=None, uv=None, normal=None, first=0, nxt=None, set_=None, group=None, n_normals=0, row=0):
        position = [value() for q in range(3)] if position is None else position
        colour = [value() for q in range(4)] if colour is None else colour
        uv = [value() for q in range(2)] if uv is None else uv
        normal = [value() for q in range(3)] if normal is None else normal
        return (W(*position, *colour, *uv, *normal, first, first if nxt is None else nxt) + bytes([R.randrange(256) if set_ is None else set_, R.randrange(256)])
                + struct.pack("<HHHI", R.randrange(65536) if group is None else group, n_normals, R.randrange(65536), row))

    def face(points, flags=0, colour=None, material=None, group=None, junk=None):
        junk = R.randbytes(3) if junk is None else junk
        colour = [value() for q in range(4)] if colour is None else colour
        return (W(*points) + bytes([flags]) + junk + W(*colour, R.getrandbits(32), R.getrandbits(32) if material is None else material)
                + struct.pack("<HH", R.randrange(65536) if group is None else group, R.randrange(65536)))

    def corner(point, of, flags=1, uv=None, normal=None):
        uv = [value() for q in range(2)] if uv is None else uv
        normal = [value() for q in range(3)] if normal is None else normal
        return W(point, of) + bytes([flags]) + R.randbytes(3) + W(*uv, *normal)

    # ---- which corner of a face is at a point ----
    def corner_of(firsts, points, point, flags=0, junk=b"\0\0\0"):
        d, room = pool()
        v = room(b"".join(vertex(first=x) for x in firsts))
        fa = room(face(points, flags, junk=junk))
        add(0x494D62, "%x,%x,%x" % (fa, point, v), d)

    for points in ((0, 1, 2), (2, 1, 0), (1, 1, 1), (3, 3, 0), (0, 3, 3)):
        for point in range(4):
            corner_of((0, 1, 2, 3), points, point, flags=3)
            corner_of((0, 1, 0, 1), points, point, flags=2)
    for point in range(3):                                 # nowhere: the flags, read as a fourth point, are at it
        corner_of((0, 1, 2, 3), (3, 3, 3), point, flags=point)
    for q in range(60):
        n = R.randrange(1, 6)
        corner_of([R.randrange(n) for q in range(n)], [R.randrange(n) for q in range(3)], R.randrange(n))

    # ---- four floats → a colour ----
    def colour(v):
        d, room = pool()
        add(0x494D8C, "%x" % room(W(*v)), d)

    edges = list(ODD)
    for k in (0, 1, 2, 3, 63, 127, 128, 129, 200, 253, 254, 255, 256):
        for base in ((k - .5) / 255, k / 255, (k + .5) / 255):
            edges += [fl(base) + delta for delta in (-1, 0, 1) if 0 < fl(base) + delta < 1 << 32]
    for e in edges:
        for ch in range(4):
            v = [fl(.25), fl(.5), fl(.75), fl(.1)]
            v[ch] = e & 0xFFFFFFFF
            colour(v)
        colour([e & 0xFFFFFFFF] * 4)
    for q in range(200):
        colour([value(.2) for ch in range(4)])

    # ---- same attributes? ----
    def same(a, b):
        d, room = pool()
        add(0x495224, "%x,%x" % (room(a), room(b)), d)

    def filled(words):
        return vertex(words[:3], words[3:7], words[7:9], words[9:12], first=R.randrange(9), n_normals=R.randrange(9), row=R.randrange(9))

    for k in range(12):
        for x, y in [(0, 0x80000000), (0x7FC00000, 0x7FC00000), (0x7F800001, 0x7F800001), (0x3F800000, 0x3F800001), (0x3F800001, 0x3F800000),
                     (0x7FC00000, 0x3F800000), (0x3F800000, 0xFFC00000), (0xFF800000, 0xFF800000), (1, 2), (1, 1), (0x40000000, 0x3F800000)]:
            a = [fl(q * .125) for q in range(12)]
            bb = list(a)
            a[k], bb[k] = x, y
            same(filled(a), filled(bb))
    for q in range(40):
        a = [value(.15) for q in range(12)]
        same(filled(a), filled([x if R.random() < .93 else value() for x in a]))

    # ---- one more vertex ----
    def push(n, room_, cap=None, null=False, fails=0):
        d, room = pool()
        old = 0 if null else room(b"".join(vertex() for q in range(max(cap if cap is not None else max(n, room_), 1))))
        cells = room(W(old, n, room_))
        v = room(vertex([value(.5) for q in range(3)], set_=R.randrange(2)))
        add(0x4952A8, "%x,%x,%x,%x" % (cells, v, cells + 4, cells + 8), {**world(new_fails_at=fails), **d})

    for n, room_ in ((0, 0), (0, 1), (1, 1), (2, 2), (3, 3), (5, 5), (8, 8), (0, 2), (1, 2), (3, 8), (4, 3), (7, 0x80000000)):
        for fails in (0, 1):
            if fails and n != room_: continue
            push(n, room_, cap=n + 2, fails=fails)
    for n, room_ in ((0, 0), (7, 3), (2, 2), (0x1234, 0x99)):           # no array yet: what the counts held does not matter
        push(n, room_, null=True)

    # ---- a corner's attributes into its vertex ----
    def give(vertices, points, k, normal, uv, n=None, room_=None, flags=0, fails=0, junk=b"\0\0\0"):
        d, room = pool()
        nv = len(vertices) if n is None else n
        cap = nv if room_ is None else room_
        arr = room(b"".join(vertices) + b"".join(vertex() for q in range(max(cap, nv) - len(vertices))))
        cells = room(W(arr, nv, cap))
        fa = room(face(points, flags, junk=junk))
        np_ = room(W(*normal)) if normal is not None else 0
        up = room(W(*uv)) if uv is not None else 0
        add(0x4954F8, "%x,%x,%x,%x,%x,%x,%x" % (fa, k, np_, up, cells, cells + 4, cells + 8), {**world(new_fails_at=fails), **d})

    N0, N1 = [fl(1), fl(0), fl(0)], [fl(0), fl(1), fl(0)]
    U0, U1 = [fl(.25), fl(.5)], [fl(.75), fl(.5)]
    COL = [fl(.1), fl(.2), fl(.3), fl(.4)]

    def v_(normal, uv, set_, first, nxt, colour=COL):
        return vertex(colour=colour, uv=uv, normal=normal, first=first, nxt=nxt, set_=set_)

    for set_ in (0, 1, 7):
        for normal in (None, N0, N1):
            for uv in (None, U0, U1):
                for k in range(3):
                    give([v_(N0, U0, set_, 0, 0), v_(N0, U0, set_, 1, 1), v_(N0, U0, set_, 2, 2)], (2, 0, 1), k, normal, uv)
    for part in range(3):                                  # each word of the normal and of the texture coordinates, and what is equal as floats
        for x, y in ((fl(.5), fl(.625)), (0, 0x80000000), (0x7FC00000, 0x7FC00000), (0x7F800001, 0x7F800001), (0x3F800000, 0x7FC00000), (0x7FC00000, 0x3F800000)):
            have, want = [fl(2), fl(3), fl(4)], [fl(2), fl(3), fl(4)]
            have[part], want[part] = x, y
            give([v_(have, U0, 1, 0, 0)], (0, 0, 0), 0, want, None)
            give([v_(have, U0, 1, 0, 0)], (0, 0, 0), 0, want, U0)
            if part < 2:
                hu, wu = list(U0), list(U0)
                hu[part], wu[part] = x, y
                give([v_(N0, hu, 1, 0, 0)], (0, 0, 0), 0, None, wu)
                give([v_(N0, hu, 1, 0, 0)], (0, 0, 0), 0, N0, wu)
    # a ring 0 → 3 → 4 → 1 → 0 (vertex 2 alone): the corner looks from where its face is, a new copy goes in behind vertex 0
    for q in range(260):
        normals, uvs = [N0, N1, [0x7FC00000, 0, 0]], [U0, U1]
        ring = {0: 3, 3: 4, 4: 1, 1: 0, 2: 2}
        colours = [COL, [fl(.9)] * 4]
        vs = [v_(R.choice(normals), R.choice(uvs), R.choice([0, 1, 1, 1]), 2 if q_ == 2 else 0, ring[q_], R.choice(colours + [COL, COL])) for q_ in range(5)]
        at = R.choice([0, 3, 4, 1, 2])
        k = R.randrange(3)
        points = [R.randrange(5) for q_ in range(3)]
        points[k] = at
        give(vs, points, k, R.choice(normals + [None]), R.choice(uvs + [None, None]), room_=R.choice([5, 5, 6, 9]), fails=R.choice([0, 0, 0, 1]))
    for at in (0, 1, 2):                                   # corner 3: the flags are the index, and move
        for normal in (N0, N1):
            give([v_(N0, U0, 1, 0, 0), v_(N0, U0, 0, 1, 1), v_(N0, U0, 1, 2, 2)], (0, 1, 2), 3, normal, None, flags=at)

    # a vertex that gets its first normal and texture coordinates: every word of them differs
    for k in range(3):
        give([v_([fl(9), fl(8), fl(7)], [fl(6), fl(5)], 0, q, q) for q in range(3)], (0, 1, 2), k, [fl(1), fl(2), fl(3)], [fl(4), fl(3)])
    # which word is held against which: normals of zeroes and ones (the vertex's own `first`, 0, is a zero behind its normal, and the corner has its z behind its own)
    for q in range(64):
        have, want = [fl(float(q >> k & 1)) for k in range(3)], [fl(float(q >> (3 + k) & 1)) for k in range(3)]
        give([v_(have, U0, 1, 0, 0)], (0, 0, 0), 0, want + [have[2]], None)
        give([v_(have, U0, 1, 0, 0)], (0, 0, 0), 0, want + [have[2]], U0)

    # ---- faces, vertices, corners → a mesh ----
    def rows_of(data_fvf, n, extra=0):
        dwords = stride(data_fvf & ~14) // 4 + (((data_fvf & 14) >> 1) - 2 if data_fvf & 14 >= 6 else 0) + extra
        return dwords, W(*[R.choice([R.getrandbits(32), value()]) for q in range(dwords * n)])

    def build_(faces, vertices, corners, mesh_fvf=0x152, data=None, sets_before=0, by_reps=0, adjacency=None, options=0, device=DEVICE,
               out_adjacency=True, out=True, n_vertices=None, spare=0, stubs=False, create=None, own_attributes=False, **w):
        """faces, vertices, corners: lists of bytes. data: (fvf, row_bytes, rows) or None"""
        d, room = pool()
        fa = room(b"".join(faces)) if faces else room(b"\0" * 4)
        va = room(b"".join(vertices) + b"".join(vertex(set_=R.randrange(2), n_normals=R.randrange(4), first=R.randrange(3)) for q in range(spare)))
        co = room(b"".join(corners)) if corners else 0
        cells = room(W(fa, va, 0x55555555, 0x55555555))
        dp = 0
        if data is not None:
            rp = room(data[2]) if data[2] else 0
            dp = room(W(data[0], data[1], rp, sets_before))
        adj = 0
        if adjacency is not None:
            adj = room(W(*adjacency, 0, 0, 0))             # a row too far would be read as face 0
        jumps = {}
        if stubs:
            jumps.update({**jump(0x48766D, f("reps")), **jump(0x48B287, f("adjacency"))})
        if own_attributes:
            jumps.update({**jump(0x483AB0, f("lock_attributes")), **jump(0x483AE0, f("unlock_attributes"))})
        if create:
            jumps.update(jump(0x48C4DD, f("create")))
        add(0x495890, "%x,%x,%x,%x,%x,%x,%x,%x,%x,%x,%x,%x,%x,%x" % (cells, len(faces), cells + 4, len(vertices) if n_vertices is None else n_vertices, co,
            len(corners), dp, by_reps, adj, options, mesh_fvf, device, cells + 8 if out else 0, cells + 12 if out_adjacency else 0), {**world(**w), **jumps, **d})

    normals = [N0, N1, [fl(0), fl(0), fl(1)]]
    uvs = [U0, U1]

    def mesh(nv, nf, flags=None, corner_flags=(1, 1, 1, 0), odd_corners=True, rows=None):
        """a made-up mesh as the reader hands it over: → (faces, vertices, corners)"""
        vs = [vertex(colour=None, first=q, set_=R.randrange(2), n_normals=R.choice([0, 1, 2]), row=R.randrange(rows or 1)) for q in range(nv)]
        pts, faces, fls = [], [], []
        for q in range(nf):
            p = [R.randrange(nv) for k in range(3)] if R.random() < .2 or nv < 3 else R.sample(range(nv), 3)
            fg = R.choice([0, 1, 4, 5, 8, 9, 12, 13]) if flags is None else flags
            fg |= R.choice([0, 0, 0xF0, 0x20])
            pts.append(p)
            fls.append(fg)
            faces.append(face(p, fg))
        corners = []
        for q in range(nf):
            for k in R.sample(range(3), 3) if R.random() < .5 else range(3):
                if R.random() < .85:
                    corners.append(corner(pts[q][k], q, R.choice(corner_flags) | R.choice([0, 0, 0xFC]), uv=R.choice(uvs), normal=R.choice(normals)))
        if odd_corners and nf:
            corners.insert(R.randrange(len(corners) + 1), corner(R.randrange(nv), R.choice([nf, nf + 1, NONE]), 3))
        return faces, vs, corners

    def adjacency_of(nf):
        return [R.choice([NONE, NONE] + list(range(nf))) if nf else NONE for q in range(3 * nf)]

    MESHES = (0x152, 0x112, 0x12, 2, 0x52, 0x142, 0x1D2, 0x252, 0x116, 0x15A, 0x15E, 0x30152, 0x90252, 0x42, 0x92, 0x156)
    DATAS = (2, 4, 6, 8, 0xA, 0xC, 0xE, 0x12, 0x42, 0x82, 0x102, 0x202, 0x30102, 0x90202, 0x1C2, 0x1DE, 0x10, 0x40, 0xF2, 0x1E2, 0x22)

    # everything at once
    for q in range(330):
        nv, nf = R.randrange(1, 8), R.randrange(1, 5)
        faces, vs, cs = mesh(nv, nf, rows=4)
        data = None
        if R.random() < .45:
            dfvf = R.choice(DATAS)
            dwords, rows = rows_of(dfvf, 4, R.choice([0, 0, 1]))
            data = (dfvf, 4 * dwords + R.choice([0, 0, 1, 3]), rows)
        build_(faces, vs, cs, mesh_fvf=R.choice(MESHES), data=data, sets_before=R.choice([0, 1, 1, 2]), by_reps=R.randrange(2),
               adjacency=adjacency_of(nf) if R.random() < .35 else None, options=R.choice([0, 0, 0, 1, 0x220, 0x110]), out_adjacency=R.random() < .8,
               stubs=R.random() < .5, mode=R.choice([0, 0, 1, 2, 3]), spare=2 * nf, step=R.choice([4, 8, 12]))   # GROWS: a vertex a face from each stand-in
    # FVFData rows against each mesh format
    for dfvf in DATAS:
        for mfvf in (0x152, 0x2D2, 0x2, 0x15E, 0x158, 0x30252, 0x52):
            faces, vs, cs = mesh(3, 1, flags=0, odd_corners=False, rows=3)
            dwords, rows = rows_of(dfvf, 3)
            build_(faces, vs, cs, mesh_fvf=mfvf, data=(dfvf, 4 * dwords, rows), sets_before=R.choice([0, 1, 2]), out_adjacency=False, step=R.choice([4, 8]))
    for before in (0, 1, 2, 3, 9):
        for dfvf, mfvf in ((0x102, 0x252), (0x202, 0x352), (0x90202, 0x90352)):
            faces, vs, cs = mesh(3, 1, flags=0, odd_corners=False)
            dwords, rows = rows_of(dfvf, 1)
            build_(faces, vs, cs, mesh_fvf=mfvf, data=(dfvf, 4 * dwords, rows), sets_before=before, out_adjacency=False, step=8)
    for size in (8, 12, 16, 4):                            # each size of a set
        code = (8, 12, 16, 4).index(size)
        faces, vs, cs = mesh(3, 1, flags=0, odd_corners=False)
        dwords, rows = rows_of(0x102 | code << 16, 1)
        build_(faces, vs, cs, mesh_fvf=0x102 | code << 16, data=(0x102 | code << 16, 4 * dwords, rows), out_adjacency=False)
    # eight sets of texture coordinates in the row and in the mesh
    for before in (0, 1):
        for q in range(3):
            faces, vs, cs = mesh(3, 1, flags=0, odd_corners=False)
            dwords, rows = rows_of(0x802, 3)
            build_(faces, vs, cs, mesh_fvf=0x802, data=(0x802, 4 * dwords, rows), sets_before=before, out_adjacency=False, step=8)
    # the attributes' lock that fails, and one that gives memory that is not zero
    for fails in [0] + list(range(1, 16)):
        for with_, odd in ((0x80004005, 0), (0x80004005, 1), (1, 0)):
            vs = [vertex(first=k, set_=0) for k in range(4)]
            build_([face((0, 1, 2), 4), face((2, 1, 3), 0), face((3, 3, 1), 4)], vs, [corner(0, 0)], mesh_fvf=0x112, own_attributes=True, stubs=True, fail_at=fails,
                   fail_with=with_, odd=odd, out_adjacency=fails % 2 == 0)

    # faces with a point twice, with a corner that saves them; no face left, no vertex, no face
    for p in ((0, 0, 1), (0, 1, 0), (1, 0, 0), (0, 0, 0), (0, 1, 2)):
        for which in ((), (0, 1), (1, 0), (0, 2), (2, 0), (1, 2), (2, 1), (0, 1, 2)):
            vs = [vertex(first=q, set_=R.randrange(2)) for q in range(3)]
            cs = [corner(p[k], 0, 1, normal=normals[n % 3]) for n, k in enumerate(which)]
            good = [face((0, 1, 2), 4)] if R.random() < .5 else []
            fs = [face(p, 4)] + good + ([face((2, 2, 0), 4)] if R.random() < .3 else [])
            build_(fs, vs, cs, mesh_fvf=0x112, adjacency=adjacency_of(len(fs)) if R.random() < .5 else None, stubs=True)
    for nf in (0, 1, 2):
        faces = [face((0, 0, 0)) for q in range(nf)]
        build_(faces, [vertex(first=0)], [], stubs=True)
        build_([face((0, 1, 2)) for q in range(nf)], [vertex(first=q) for q in range(3)], [], n_vertices=0, stubs=True, mesh_fvf=2)
    # the given adjacency, with faces dropped here and there
    for q in range(60):
        nf = R.randrange(2, 7)
        kept = [R.random() < .6 for k in range(nf)]
        if not any(kept): kept[R.randrange(nf)] = True
        fs = [face(R.sample(range(5), 3) if k else [R.randrange(5)] * 3, R.choice([0, 4])) for k in kept]
        build_(fs, [vertex(first=k, set_=0) for k in range(5)], [], mesh_fvf=R.choice([2, 0x12]), adjacency=adjacency_of(nf), by_reps=R.randrange(2),
               options=R.choice([0, 0, 1]), stubs=True)
    # corners: every flag; a face that is none; a face number too far; texture coordinates of a corner
    for cf in (0, 1, 2, 3, 4, 0x80, 0xFE, 0xFF):
        for mfvf in (0x112, 0x102, 0x2, 0x152, 0x12):
            vs = [vertex(first=q, set_=R.randrange(2)) for q in range(3)]
            cs = [corner(q % 3, 0, cf, uv=uvs[q // 3], normal=normals[q // 3]) for q in range(6)]
            build_([face((0, 1, 2), 0)], vs, cs, mesh_fvf=mfvf, out_adjacency=R.random() < .5, stubs=True)
    for of in (1, 2, NONE, 0x80000000):
        build_([face((0, 1, 2))], [vertex(first=q) for q in range(3)], [corner(0, of), corner(1, 0)], stubs=True)
    build_([face((NONE, 1, 2)), face((0, 1, 2))], [vertex(first=q) for q in range(3)], [corner(0, 0), corner(1, 0), corner(1, 1)], stubs=True)
    # many copies: the array grows twice
    for q in range(12):
        vs = [vertex(first=k, set_=R.randrange(2)) for k in range(3)]
        fs = [face((0, 1, 2), 4) for k in range(5)]
        cs = [corner(k, f_, 1, normal=[fl(R.randrange(4)), fl(f_ % 3), 0]) for f_ in range(5) for k in range(3)]
        build_(fs, vs, cs, mesh_fvf=0x112, by_reps=q % 2, adjacency=adjacency_of(5) if q % 3 == 0 else None, stubs=q % 4 != 0)
    # face normals, from all kinds of positions; the sums brought to length 1
    special = lambda: R.choice(ODD) if R.random() < .5 else value(0)
    for q in range(420):
        nf = R.choice([1, 1, 2, 3])
        odd = R.choice([0, .15, .5, .9])
        def position():
            if odd and R.random() < odd: return R.choice(ODD)
            return fl(R.choice([R.uniform(-1, 1), R.uniform(-1e4, 1e4), R.randrange(-3, 4), R.uniform(-1, 1) * 10.0 ** R.randrange(-38, 39)]))
        vs = [vertex([position() for k in range(3)], first=k, n_normals=R.choice([0, 0, 1, 2, 3, 0xFFFF]), normal=[position() for k_ in range(3)]) for k in range(5)]
        fs = [face(R.sample(range(5), 3), R.choice([8, 8, 8, 9, 0]) if f_ else 8, group=R.choice([0, 1, 0xFFFF, R.randrange(65536)])) for f_ in range(nf)]
        build_(fs, vs, [], mesh_fvf=R.choice([0x12, 0x112]), mode=R.choice([0, 0, 0, 1]), out_adjacency=False)
    for x in ODD:                                          # one odd word in each place of the positions
        for place in range(9):
            words = [fl(k) for k in (1, 2, 3, 5, 7, 11, 13, 17, 23)]
            words[place] = x
            build_([face((0, 1, 2), 8)], [vertex(words[3 * k:3 * k + 3], first=k, n_normals=0) for k in range(3)], [], mesh_fvf=0x12, out_adjacency=False)
    for nn in (0, 1, 2, 3, 0x8000, 0xFFFF):
        for q in range(30):
            vs = [vertex(normal=[value(.4) for k_ in range(3)], n_normals=nn, first=k) for k in range(3)]
            build_([face((0, 1, 2), 8)], vs, [], mesh_fvf=0x12, out_adjacency=False)
    # colours of faces and normals to make up: who is asked, with what, and what a change of the counts does
    for mfvf in (2, 0x12, 0x42, 0x52):
        for flags in ((0, 1), (1, 1), (9, 8), (8, 9), (1, 0), (0xF9, 0x21)):
            for mode in (0, 2, 3):
                vs = [vertex(first=k, n_normals=1, set_=1) for k in range(4)]
                build_([face((0, 1, 2), flags[0]), face((2, 1, 3), flags[1])], vs, [corner(0, 0), corner(1, 1)], mesh_fvf=mfvf, mode=mode, spare=4, stubs=True)
    for fails in range(1, 14):
        for with_ in (0x80004005, 0x8007000E, 1):
            vs = [vertex(first=k, n_normals=1) for k in range(4)]
            build_([face((0, 1, 2), 9), face((2, 1, 3), 9)], vs, [corner(0, 0)], mesh_fvf=0x52, fail_at=fails, fail_with=with_, stubs=True)
    # every call that may fail, failing; every allocation refused
    def one(**k):
        vs = [vertex(first=q, set_=0) for q in range(4)]
        fs = [face((0, 1, 2), 4), face((2, 1, 3), 0), face((3, 3, 1), 4)]
        cs = [corner(0, 0, normal=N0), corner(1, 0, normal=N0), corner(2, 0, normal=N0), corner(2, 1, normal=N1), corner(1, 1, normal=N1), corner(3, 1, normal=N1)]
        build_(fs, vs, cs, mesh_fvf=0x152, **k)

    for options in (0, 1):
        for stubs in (True, False):
            for adj in (False, True):
                if adj and not stubs: continue
                for at in range(1, 34):
                    for with_, odd in ((0x80004005, 0), (0x80004005, 1), (1, 0)):
                        if (options or not stubs) and with_ == 1 and at % 3: continue
                        one(options=options, stubs=stubs, adjacency=adjacency_of(3) if adj else None, fail_at=at, fail_with=with_, odd=odd, by_reps=at & 1)
                for at in range(1, 14):
                    if at == 3: continue               # the new mesh's attributes get no memory: retail's resize writes through null (d3dx_mesh)
                    one(options=options, stubs=stubs, adjacency=adjacency_of(3) if adj else None, new_fails_at=at, by_reps=at & 1)
    for answer in (1, 0x7FFFFFFF):
        one(answer=answer, stubs=True)
        one(answer=answer, stubs=True, out_adjacency=False)
    for fvf in (0, 1, 0x10, 0x100):                        # no mesh for these
        build_([face((0, 1, 2))], [vertex(first=q) for q in range(3)], [], mesh_fvf=fvf, stubs=True)
    build_([face((0, 1, 2))], [vertex(first=q) for q in range(3)], [], device=0, stubs=True)
    # 0xffff vertices or faces: 32-bit indices are asked for (only what D3DXCreateMeshFVF is given is looked at)
    for n in (0xFFFE, 0xFFFF, 0x10000):
        for options in (0, 0x220):
            d, room = pool()
            fa = room(face((0, 1, 2)))
            cells = room(W(fa, FAR_VERTICES, 0x55555555, 0x55555555))
            add(0x495890, "%x,1,%x,%x,0,0,0,0,0,%x,2,%x,%x,%x" % (cells, cells + 4, n, options, DEVICE, cells + 8, cells + 12), {**world(), **jump(0x48C4DD, f("create")), **d})
        d, room = pool()
        cells = room(W(FAR_FACES, room(vertex()), 0x55555555, 0x55555555))
        put(d, FAR_FACES, W(0, 1, 2) + b"\0" * 4)
        add(0x495890, "%x,%x,%x,3,0,0,0,0,0,0,2,%x,%x,%x" % (cells, n, cells + 4, DEVICE, cells + 8, cells + 12), {**world(), **jump(0x48C4DD, f("create")), **d})
    return P
