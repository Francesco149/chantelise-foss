"""d3dx_optimize's probes: the steps on made-up arrays, then the core, the clone and the two methods on made-up meshes of 1 to 50 faces (strips,
fans, grids, islands, degenerate and unused faces, unused vertices, attributes shared by two and three) on a made-up device and heap (system.c),
with every flag, every optional output, and each call that may fail failing in turn."""
import os, struct

from probelib import *

INPUT = 0x9C3C370                                          # a probe's own: buffers, their memory, arrays; two save slots are ours, put back after
INPUT_END, HEAP, MEMORY, OBJECTS, END = 0x9C3EF00, 0x9C3EF00, 0x9C42400, 0x9C44400, 0x9C448C0
MESH, SOURCE_MESH = S1, S2
DEVICE, D3D = S3, S3 + 0x40
OUT = S4                                                   # the outputs that are one dword, and lists of them
VT_DEVICE, VT_D3D, VT_BUFFER = FDATA, FDATA + 0x160, FDATA + 0x180
CACHE = 0x9E9F248                                          # the device asked last, its vertex cache
VT16 = 0x4D6320
ADJ, VREMAP, ATTR, FREMAP, TABLE, SHARED = 1, 2, 4, 8, 0x10, 0x20
FIELDS = ("vtable fvf options flags ib_pool vb_pool ib_usage vb_usage d3d device vb stride n_vertices max_vertices vertex_remap ib locked adjacency attributes face_remap "
          "table n_table n_faces max_faces refs outer cache_size cache_restart").split()
CACH = 0x48434143
NONE, GONE = 0xFFFF, 0xFFFFFFFF
SHARE, COMPACT, ATTRSORT, VCACHE, STRIPS, IGNORE, NOSPLIT, KEEP, PLACE_REMAP = 0x1000, 1 << 24, 1 << 25, 1 << 26, 1 << 27, 1 << 28, 1 << 29, 1 << 30, 1 << 31
BITS = (SHARE, COMPACT, ATTRSORT, VCACHE, STRIPS, IGNORE, NOSPLIT, KEEP, PLACE_REMAP)

H16 = lambda v: struct.pack("<%dH" % len(v), *[x & 0xFFFF for x in v])
D32 = lambda v: W(*v)


def stride(fvf):
    pos = fvf & 14
    n = 12 if pos == 2 else 16 if pos == 4 else 12 + 4 * (pos // 2 - 2)
    n += 12 * bool(fvf & 0x10) + 4 * sum(bool(fvf & b) for b in (0x20, 0x40, 0x80))
    return n + sum((8, 12, 16, 4)[fvf >> (16 + 2 * q) & 3] for q in range(fvf >> 8 & 15))


# ---- meshes: a list of faces of three vertex numbers ----
def strip(n):
    return [(i, i + 1, i + 2) if i % 2 == 0 else (i + 1, i, i + 2) for i in range(n)]


def fan(n, closed=False):
    return [(0, 1 + i, 1 + (i + 1) % n if closed else 2 + i) for i in range(n)]


def grid(w, h):
    at = lambda x, y: y * (w + 1) + x
    out = []
    for y in range(h):
        for x in range(w):
            a, b, c, d = at(x, y), at(x + 1, y), at(x, y + 1), at(x + 1, y + 1)
            out += [(a, b, c), (b, d, c)]
    return out


def islands(*parts):
    out, base = [], 0
    for p in parts:
        out += [tuple(v + base for v in f) for f in p]
        base += 1 + max(v for f in p for v in f)
    return out


TETRA = [(0, 1, 2), (0, 3, 1), (1, 3, 2), (2, 3, 0)]


def shape(R, most=50):
    k = R.randrange(8)
    if k == 0: f = strip(R.randrange(1, most + 1))
    elif k == 1: f = fan(R.randrange(3, 16), R.random() < .5)
    elif k == 2: f = grid(R.randrange(1, 6), R.randrange(1, 5))
    elif k == 3: f = islands(*[R.choice([strip(R.randrange(1, 6)), TETRA, fan(R.randrange(3, 7), True), grid(2, 2), strip(1)]) for q in range(R.randrange(2, 6))])
    elif k == 4:                                            # a soup: degenerate faces, edges of many
        nv, n = R.randrange(2, 12), R.randrange(1, 20)
        f = [tuple(R.randrange(nv) for c in range(3)) for q in range(n)]
    elif k == 5: f = strip(R.randrange(1, 6))
    elif k == 6: f = [(0, 0, 1)] + fan(4, True) + [(2, 2, 2)]
    else: f = R.choice([grid(5, 5), grid(10, 2), strip(50), fan(48)])
    f = list(f)[:most]
    if R.random() < .6: R.shuffle(f)
    if R.random() < .5: f = [x[q:] + x[:q] for x in f for q in [R.randrange(3)]]
    return f


def adjacency(R, faces, holes=0.0):
    """neighbours: [face][edge] = face or None"""
    out = [[None] * 3 for f in faces]
    ends = {}
    for f, x in enumerate(faces):
        for k in range(3):
            ends.setdefault((x[k], x[(k + 1) % 3]), []).append((f, k))
    for f, x in enumerate(faces):
        for k in range(3):
            if out[f][k] is not None:
                continue
            for g, j in ends.get((x[(k + 1) % 3], x[k]), []):
                if out[g][j] is None and g not in out[f] and g != f:
                    out[f][k], out[g][j] = g, f
                    break
    return [[None if g is None or R.random() < holes else g for g in a] for a in out]


def attributes(R, n, kind=None):
    k = R.randrange(9) if kind is None else kind
    if k == 0: return [0] * n
    if k == 1: return [R.choice([1, 7, 0x80000000])] * n
    if k == 2: return sorted(R.randrange(3) for q in range(n))
    if k == 3: return [R.randrange(3) for q in range(n)]
    if k == 4: return [R.choice([9, 2, 5]) for q in range(n)]                       # gaps, none 0
    if k == 5: return [R.randrange(30) for q in range(n)]                           # many
    if k == 6: return [(n - q) * 3 for q in range(n)]                                # all different, descending: the list grows
    if k == 7: return [R.choice([0, 1, 0x7FFFFFFF, 0x80000001, GONE, 0x80000000]) for q in range(n)]
    return sorted((R.randrange(4) for q in range(n)), reverse=R.random() < .5)


def make(build):
    P = Probes(96)
    R, add = P.random, P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build, BUFFER_VT=VT_BUFFER)
    sym = system.sym
    f = lambda n: sym["f_" + n]
    BASE = {**system.imports(GetProcessHeap=0x4D1160, HeapValidate=0x4D115C), **jump(0x494CD2, sym["c_mute"]), H: SEED}
    ALLOC = {**jump(0x4C2132, sym["c_new"]), **jump(0x4C20EC, sym["c_delete"])}
    STAND = {**jump(0x4896DB, sym["c_in_place"]), **jump(0x4833DF, sym["c_adjacency"]), **jump(0x484844, sym["c_grow_dwords"]), **jump(0x4848E2, sym["c_grow_words"])}
    for vt, slots in ((VT_DEVICE, {0x18: "GetDirect3D", 0x1C: "GetDeviceCaps", 0x5C: "CreateVertexBuffer", 0x60: "CreateIndexBuffer", 0x104: "GetInfo"}),
                      (VT_D3D, {0x14: "GetAdapterIdentifier"}), (VT_BUFFER, {0x2C: "Lock", 0x30: "Unlock"})):
        BASE.update({vt + o: i(f(n)) for o, n in {**slots, 4: "AddRef", 8: "Release"}.items()})
    for at, vt, refs in ((DEVICE, VT_DEVICE, 40), (D3D, VT_D3D, 60)):
        BASE.update(mem((at, W(vt, refs, 0, 0, 0))))
    BASE.update(mem((OUT, W(*[0x55555555] * 8))))

    top = [INPUT]

    def fresh():
        top[0] = INPUT

    def room(d, b):
        """bytes into the input → where"""
        at, size = top[0], (len(b) + 31) & ~15
        b += R.randbytes(size - len(b))                    # a copy that goes too far shows
        top[0] += size
        assert top[0] <= INPUT_END, "input full"
        put(d, at, b)
        return at

    def world(real_heap=False, stand=False, **k):
        v = dict(count=0, fail_at=0, fail_with=0x80004005, answer=0, odd=0, news=0, new_fails_at=0, heap_top=HEAP, memory_top=MEMORY, object_top=OBJECTS, adapter=3, vendor=0x10DE,
                 chip=0x0150, info_answer=0, info=(CACH, 1, 24, 16), d3d=D3D, grows=0, grow_fails_at=0, late_answer=0, asked=DEVICE, size=12, restart=7)
        assert not set(k) - set(v), k
        v.update(k)
        w = [v[n] for n in "count fail_at fail_with answer odd news new_fails_at heap_top memory_top object_top adapter vendor chip info_answer".split()] + list(v["info"])
        w += [v[n] for n in "d3d grows grow_fails_at late_answer".split()]
        return {**BASE, **({} if real_heap else ALLOC), **(STAND if stand else {}), **mem((FS, W(*w)), (CACHE, W(v["asked"], v["size"], v["restart"])))}

    def probe(va, args, *pokes):
        d = {}
        for p in pokes:
            d.update(p)
        add(va, args, d)
        fresh()

    def fields(at, v):
        return mem((at, W(*[v.get(n, 0) for n in FIELDS])))

    def buffer(d, b, refs=1):
        """a buffer object of the made-up device → (object, memory)"""
        m = room(d, b)
        return room(d, W(VT_BUFFER, refs, m, len(b), 0)), m

    # junk of DWORDs that as indices point at no memory (system.c does the same with what `new` hands out)
    junk = lambda n: b"".join(R.randbytes(3) + b"\x3b" for q in range((n + 3) // 4))

    # ---- the qsort callback ----
    for a in (0, 1, 7, 0x7FFFFFFF, 0x80000000, 0x80000001, GONE):
        for b in (0, 1, 0x7FFFFFFF, 0x80000000, GONE):
            probe(0x483740, "%x,%x" % (OUT, OUT + 4), mem((OUT, W(a, b))))

    # ---- compaction, vertex order ----
    def some_faces(n, nv, unused=0.0):
        out = [tuple(R.randrange(nv) for c in range(3)) for q in range(n)]
        return [(NONE, R.choice([NONE, x[1]]), x[2]) if R.random() < unused else x for x in out]

    def small_mesh(d, faces, nv, at=MESH, **v):
        v.setdefault("locked", room(d, H16([q for x in faces for q in x] + [0x7777])))
        d.update(fields(at, {**dict(vtable=VT16, n_faces=len(faces), n_vertices=nv), **v}))

    for k in range(90):
        n, nv = R.choice([0, 1, 2, 3, 8, 20, 50]), R.randrange(1, 40)
        d = {H: SEED}
        small_mesh(d, some_faces(n, nv, R.choice([0, 0, .3, 1])), nv)
        place, face_at, vmap = (room(d, junk(4 * m + 16)) for m in (n, n, nv))
        probe(0x4845AC, "@%x,%x,%x,%x" % (MESH, place, face_at, vmap), d)
        d = {H: SEED}
        faces = some_faces(n, nv)
        small_mesh(d, faces, nv)
        perm = list(range(n))
        R.shuffle(perm)
        face_at = room(d, D32([NONE if R.random() < .15 else x | R.choice([0, 0, 0x50000, 0xFFFF0000]) for x in perm] + [GONE]))
        order = room(d, junk(4 * nv + 16))
        probe(0x484692, "@%x,%x,%x" % (MESH, face_at, order), d)

    # ---- the attributes in use ----
    def ids_probe(faces, attrs, w={}, stand=False):
        d = world(**w)
        small_mesh(d, faces, 64, attributes=room(d, D32(attrs + [0x1234])))
        probe(0x484714, "@%x,%x,%x" % (MESH, OUT, OUT + 4), d)

    for k in range(160):
        n = R.choice([0, 1, 2, 5, 12, 25, 50])
        ids_probe(some_faces(n, 20, R.choice([0, 0, 0, .3, 1])), attributes(R, n))
    for n in (9, 10, 11, 20, 21, 41, 50):                     # the list: 10, 20, 40, 80
        ids_probe(some_faces(n, 20), [q * 5 % 251 for q in range(n)])
        for fail in (1, 2, 3, 4): ids_probe(some_faces(n, 20), [q for q in range(n)], dict(new_fails_at=fail))
    for attrs in ([0, 0, 0], [5, 5, 0, 0, 5], [0, 1, 0, 1], [3, 0, 3]):
        ids_probe(some_faces(len(attrs), 9), list(attrs))
        ids_probe([(NONE, 1, 2)] + some_faces(len(attrs) - 1, 9), list(attrs))

    # ---- one face remapped, two swapped ----
    for k in range(120):
        n, nv = R.randrange(1, 12), R.randrange(1, 20)
        d = {H: SEED}
        faces = some_faces(n, nv, R.choice([0, .3]))
        beside = room(d, H16([R.choice([NONE, R.randrange(n)]) for q in range(3 * n)] + [0x7777]))
        small_mesh(d, faces, nv, flags=R.choice([0, ADJ, ADJ | ATTR, ATTR | FREMAP, 0x1F, 0xFFFFFFFE]), adjacency=beside,
                   attributes=room(d, D32([R.getrandbits(32) for q in range(n)])), face_remap=room(d, H16([R.getrandbits(16) for q in range(n + 2)])))
        vmap = room(d, D32([R.choice([R.randrange(60), NONE, 0x54321, R.getrandbits(32)]) for q in range(nv)]))
        place = room(d, D32([R.choice([R.randrange(n), NONE, 0x12345, R.getrandbits(32)]) for q in range(n)]))
        face = R.randrange(n)
        probe(0x484BBE, "@%x,%x,%x,%x" % (MESH, face, vmap, place), d)
    for k in range(120):
        n = R.randrange(1, 10)
        d = {H: SEED}
        small_mesh(d, some_faces(n, 30), 30, flags=R.choice([0, ADJ, ATTR, FREMAP, ADJ | ATTR | FREMAP, 0x1F, ~ADJ & 0x1F, ~ATTR & 0x1F, ~FREMAP & 0x1F]),
                   adjacency=room(d, H16([R.getrandbits(16) for q in range(3 * n + 1)])), attributes=room(d, D32([R.getrandbits(32) for q in range(n)])),
                   face_remap=room(d, H16([R.getrandbits(16) for q in range(n + 1)])))
        a = R.randrange(n)
        b = a if R.random() < .2 else R.randrange(n)
        probe(0x484CBF, "@%x,%x,%x" % (MESH, a, b), d)

    # ---- sort by attribute ----
    def sort_probe(faces, attrs, keep, table, w={}, unused=0.0, face_at=None, n_vertices=None):
        """table: None or a list of (attribute, first face, faces, first vertex, vertices)"""
        n = len(faces)
        nv = n_vertices or (max([v for x in faces for v in x if v != NONE] or [0]) + 1)
        d = world(**w)
        if face_at is None:
            face_at = [q for q in range(n) if R.random() >= unused]
            face_at = [q | R.choice([0, 0, 0, 0x30000]) for q in face_at] + [NONE] * (n - len(face_at))
        rows = room(d, b"".join(W(*r) for r in table)) if table is not None else 0
        small_mesh(d, faces, nv, attributes=room(d, D32(attrs + [0x1234])), table=rows, n_table=len(table) if table is not None else R.randrange(3),
                   flags=R.choice([ATTR, ATTR | TABLE, 0x0F, 0x1F]))
        place, fa, vmap = room(d, junk(4 * n + 16)), room(d, D32(face_at + [GONE])), room(d, junk(4 * nv + 16))
        probe(0x489072, "@%x,%x,%x,%x,%x" % (MESH, place, fa, vmap, keep), d)

    def table_for(faces, attrs, order="sorted", ranges="right", drop=False):
        """the rows an old table might have for these attributes: vertex ranges that fit a sort, or that do not"""
        ids = sorted(set(attrs), key=lambda a: a)
        if order == "shuffled": R.shuffle(ids)
        if drop and len(ids) > 1: ids = ids[:-1]
        used, rows = [], []
        for a in ids:
            mine = [v for x, b in zip(faces, attrs) if b == a for v in x if v not in used]
            lo = min(mine) if mine else 0
            hi = max(mine) + 1 if mine else 0
            used += mine
            if ranges == "right": first, count = 0, 64
            elif ranges == "tight": first, count = lo, hi - lo
            else: first, count = R.choice([(lo + 1, hi - lo), (lo, max(hi - lo - 1, 0)), (0, lo), (hi, 4), (GONE, 3), (2, GONE)])
            rows.append((a, R.randrange(9), R.randrange(9), first, count))
        return rows

    for k in range(260):
        faces = shape(R, R.choice([3, 8, 20, 50]))
        attrs = attributes(R, len(faces))
        keep = R.choice([0, 0, 1, IGNORE])
        table = R.choice([None, table_for(faces, attrs), table_for(faces, attrs, "shuffled", "tight"), table_for(faces, attrs, ranges="wrong")])
        sort_probe(faces, attrs, keep, table, unused=R.choice([0, 0, .2, 1]))
    for k in range(60):
        faces = shape(R, 12)
        attrs = attributes(R, len(faces), R.choice([3, 4]))
        sort_probe(faces, attrs, IGNORE, table_for(faces, attrs, R.choice(["sorted", "shuffled"]), R.choice(["right", "tight", "wrong"])))
    for k in range(20):                                       # an attribute the table does not name
        faces = strip(R.randrange(3, 9))
        attrs = [q % 3 for q in range(len(faces))]
        sort_probe(faces, attrs, IGNORE, table_for(faces, attrs, drop=True))
    for keep in (0, IGNORE):
        for table in (None, [(1, 0, 0, 0, 40), (0, 0, 0, 0, 40)], []):
            for fail in (1, 2, 3, 4):
                sort_probe(strip(6), [1, 0, 1, 0, 0, 1], keep, table, dict(new_fails_at=fail))
            for fail in (1, 2):
                sort_probe(strip(12), [q for q in range(12)], keep, table, dict(new_fails_at=fail))
        sort_probe(strip(6), [1, 0, 1, 0, 0, 1], keep, None, dict(real_heap=True))

    # ---- vertices that attributes share ----
    def split_probe(faces, attrs, w={}, stand=False, extra=0, unused=0.0):
        n = len(faces)
        nv = max([v for x in faces for v in x] or [0]) + 1 + extra
        d = world(stand=stand, **w)
        faces = [(NONE, x[1], x[2]) if R.random() < unused else x for x in faces]
        small_mesh(d, faces, nv, attributes=room(d, D32(attrs + [0x1234])))
        probe(0x48946B, "@%x,%x,%x" % (MESH, OUT, OUT + 4), d)

    for k in range(220):
        faces = shape(R, R.choice([3, 8, 20, 50]))
        split_probe(faces, attributes(R, len(faces)), stand=R.random() < .5, extra=R.choice([0, 0, 3]), unused=R.choice([0, 0, 0, .2]))
    for attrs in ([0, 1, 2], [0, 1, 0, 1], [0, 1, 2, 3, 4, 5], [2, 2, 1, 1, 2, 0], [GONE, GONE, 0], [0, GONE, 0, GONE]):
        for faces in (fan(len(attrs)), strip(len(attrs)), [(0, 1, 2)] * len(attrs)):
            for stand in (False, True):
                split_probe(faces, list(attrs), stand=stand)
    for faces, attrs in ((fan(5), [0, 1, 2, 3, 4]), ([(0, 1, 2)] * 3, [0, 1, 2])):
        for fail in range(1, 8):
            split_probe(faces, list(attrs), dict(new_fails_at=fail))
            split_probe(faces, list(attrs), dict(grow_fails_at=fail), stand=True)
        split_probe(faces, list(attrs), dict(real_heap=True))
    split_probe(strip(1), [3], dict(new_fails_at=1))
    split_probe([], [], stand=True)

    # ---- faces to their places ----
    def permute_probe(n, nv, place, flags, w={}, unused=0.0):
        d = world(**w)
        faces = some_faces(n, nv, unused)
        small_mesh(d, faces, nv, flags=flags, adjacency=room(d, H16([R.choice([NONE, R.randrange(n or 1)]) for q in range(3 * n + 1)])),
                   attributes=room(d, D32([R.getrandbits(32) for q in range(n + 1)])), face_remap=room(d, H16([R.getrandbits(16) for q in range(n + 1)])))
        probe(0x489820, "@%x,%x,%x" % (MESH, room(d, D32(place + [0x6666])), room(d, D32([R.choice([R.randrange(nv), NONE, 0x54321]) for q in range(nv)]))), d)

    for k in range(300):
        n = R.choice([0, 1, 2, 3, 5, 9, 20, 50])
        nv = R.choice([1, 3, 12, 60])
        place = list(range(n))
        R.shuffle(place)
        kind = R.randrange(4)
        if kind == 1: place = [NONE if R.random() < .25 else x for x in place]
        if kind == 2: place = [R.choice([x, NONE, R.randrange(n)]) for x in place]                  # not a permutation
        if kind == 3 and n:                                   # compacted: the kept ones to the front, in some order
            keep = [q for q in range(n) if R.random() < .7]
            to = list(range(len(keep)))
            R.shuffle(to)
            place = [NONE] * n
            for q, t in zip(keep, to):
                place[q] = t
        permute_probe(n, nv, place, R.choice([0, ADJ, ATTR, FREMAP, ADJ | ATTR | FREMAP, ADJ | ATTR]), unused=R.choice([0, 0, .2]))
    for n in (0, 4):
        permute_probe(n, 3, [3, 2, 1, 0][:n], 0x0D, dict(new_fails_at=1))
        permute_probe(n, 9, [1, 0, 3, 2][:n], 0x0D, dict(real_heap=True))

    # ---- the core, the clone, the methods ----
    def full_mesh(d, at, faces, nv, attrs, fvf=0x12, flags=ATTR, options=0, max_vertices=None, locked=False, table=None, cache=(12, 7), vb=True, refs=1):
        n = len(faces)
        s = stride(fvf)
        ib, ib_memory = buffer(d, H16([q for x in faces for q in x] + [0x7777]))
        v = dict(vtable=VT16, fvf=fvf, options=options, flags=flags, ib_pool=0x11, vb_pool=0x12, ib_usage=0x13, vb_usage=0x14, d3d=D3D, device=DEVICE, stride=s,
                 n_vertices=nv, max_vertices=nv if max_vertices is None else max_vertices, ib=ib, n_faces=n, max_faces=n, refs=refs, cache_size=cache[0], cache_restart=cache[1])
        if locked: v["locked"] = ib_memory
        if flags & ADJ: v["adjacency"] = room(d, H16([R.choice([NONE, R.randrange(n)]) for q in range(3 * n)]))
        v["attributes"] = room(d, D32(attrs + [0x1234]))
        if flags & FREMAP: v["face_remap"] = room(d, H16([R.randrange(200) for q in range(n)]))
        if flags & VREMAP:                                    # before it two WORDs: retail reads there for the vertices past the last used one
            v["vertex_remap"] = room(d, H16([0, 1 % nv] + [R.randrange(nv) for q in range(nv)])) + 4
        if table is not None:
            v["table"] = room(d, b"".join(W(*r) for r in table))
            v["n_table"] = len(table)
        if vb and v["max_vertices"]:
            v["vb"] = buffer(d, junk(nv * s))[0]
        d.update(fields(at, v))
        return v

    def mesh_case(faces=None, attrs=None, most=50):
        faces = shape(R, most) if faces is None else faces
        attrs = attributes(R, len(faces)) if attrs is None else attrs
        return faces, attrs

    def outputs(d, faces, which, holes=0.0):
        """which: 1 adjacency in, 2 adjacency out, 4 the same array, 8 face remap, 16 vertex remap"""
        n = len(faces)
        adj = adj_out = face_remap = vertex_remap = 0
        if which & 1: adj = room(d, D32([GONE if g is None else g for a in adjacency(R, faces, holes) for g in a]))
        if which & 2: adj_out = adj if which & 4 and adj else room(d, D32([0x66666666] * (3 * n + 2)))
        if which & 8: face_remap = room(d, D32([0x66666666] * (n + 2)))
        if which & 16: vertex_remap = OUT
        return adj, adj_out, face_remap, vertex_remap

    def ranges_table(n):
        """rows that cover n faces in order"""
        rows, at = [], 0
        while at < n:
            c = R.randrange(1, n - at + 1)
            rows.append((len(rows), at, c, R.randrange(9), R.randrange(9)))
            at += c
        return rows

    def core(flags, faces=None, attrs=None, mode="clone", which=None, w={}, fvf=None, source_fvf=None, mesh_flags=None, unused=None, extra=None, cache=None, stand=False, most=50,
             table=None):
        faces, attrs = mesh_case(faces, attrs, most)
        if unused is None: unused = 0 if flags & KEEP and flags & (VCACHE | STRIPS) else R.choice([0, 0, .2])
        nv = max(v for x in faces for v in x) + 1 + (R.choice([0, 0, 0, 2, 5]) if extra is None else extra)
        faces = [(NONE, x[1], x[2]) if R.random() < unused else x for x in faces]
        fvf = fvf or R.choice([0x12, 0x112, 2, 0x42])
        source_fvf = source_fvf or (fvf if R.random() < .7 else R.choice([0x12, 0x112, 2, 0x142]))
        if mesh_flags is None: mesh_flags = R.choice([ATTR, ATTR, ADJ | ATTR, ATTR | FREMAP, ATTR | VREMAP, ADJ | ATTR | FREMAP | VREMAP, ATTR | SHARED])
        if which is None: which = R.randrange(32)
        d = world(stand=stand, **w)
        table = ranges_table(len(faces)) if table is None and (flags & KEEP or R.random() < .2) else table or None      # False: none
        if cache is None: cache = R.choice([(12, 7), (12, 7), (16, 3), (0, 0), (1, 0), (24, 16)])
        full_mesh(d, MESH, faces, nv, attrs, fvf=fvf, flags=mesh_flags, max_vertices=0 if mode == "clone" else nv, locked=True, table=table, cache=cache, vb=mode != "clone")
        source = buffer(d, junk(nv * stride(source_fvf)), refs=3)[0] if mode == "clone" else 0
        adj, adj_out, face_remap, vertex_remap = outputs(d, faces, which, R.choice([0, 0, .2]))
        probe(0x48D405, "@%x,%x,%x,%x,%x,%x,%x,%x" % (MESH, flags, adj, adj_out, face_remap, vertex_remap, source, source_fvf), d)

    ALL = [sum(b for q, b in enumerate(BITS) if k >> q & 1) for k in range(1 << len(BITS))]
    FEW = [0, COMPACT, ATTRSORT, VCACHE, STRIPS, ATTRSORT | IGNORE, VCACHE | IGNORE, VCACHE | STRIPS, SHARE | ATTRSORT, PLACE_REMAP | VCACHE, KEEP | VCACHE, KEEP | ATTRSORT]
    for flags in ALL:                                         # every combination once
        if flags:
            core(flags, which=R.choice([31, 27, 9, 1, 3, 25, 19, 11, R.randrange(32)]), mode=R.choice(["clone", "clone", "inplace"]), most=R.choice([4, 12, 30]))
    for flags in FEW:
        for which in range(32):
            core(flags or PLACE_REMAP, which=which, most=10, mode="clone" if which % 3 else "inplace")
        for mode in ("clone", "inplace"):
            for k in range(5):
                core(flags or COMPACT, mode=mode, which=R.choice([31, 27, 29]))
    for flags in (0, GONE, 0x00FFEFFF, *[1 << q for q in range(24) if q != 12], *[COMPACT | 1 << q for q in range(24) if q != 12]):
        core(flags, faces=strip(3), attrs=[0, 1, 0], which=R.choice([31, 1]), mesh_flags=R.choice([ATTR, ATTR | VREMAP]))
    for which in (2, 6, 10, 18, 26, 30):                      # adjacency out without one in
        core(VCACHE, faces=strip(3), attrs=[0, 0, 1], which=which)
    core(KEEP | ATTRSORT, faces=strip(3), attrs=[0, 1, 0], which=31)
    for flags in (ATTRSORT | IGNORE, VCACHE | IGNORE, IGNORE):   # splits are an error here
        for attrs in ([0, 0, 0], [0, 1, 0]):
            core(flags, faces=strip(3), attrs=attrs, which=25)
            core(flags, faces=[(0, 1, 2), (3, 4, 5), (6, 7, 8)], attrs=attrs, which=25, extra=3)
    for mode in ("clone", "inplace"):                          # stand-ins for what is not ported
        for flags in (COMPACT, ATTRSORT, VCACHE):
            for late in (0, 1, 0x80004005, 0x8007000E):
                for attrs in ([0, 0, 0, 0], [0, 1, 0, 1]):
                    core(flags, faces=strip(4), attrs=attrs, mode=mode, which=R.choice([7, 15, 31]), stand=True, w=dict(late_answer=late), mesh_flags=ATTR)
                    core(flags, faces=strip(4), attrs=attrs, mode=mode, which=3 | R.choice([0, 8]), stand=True, w=dict(late_answer=late), mesh_flags=ATTR)
    for k in range(60):
        core(R.choice([COMPACT, VCACHE, ATTRSORT, ATTRSORT | IGNORE, STRIPS]), mode="inplace", stand=True, w=dict(late_answer=R.choice([0, 0, 1])))
    for k in range(40):                                        # a vertex buffer to move a mesh into: the same format, and another one
        core(R.choice([VCACHE, ATTRSORT]), faces=fan(R.randrange(3, 9)), attrs=None, mode="inplace", which=25, fvf=R.choice([0x12, 0x112]), source_fvf=R.choice([0x12, 0x112, 2]),
             mesh_flags=R.choice([ATTR, ATTR | VREMAP, ATTR | VREMAP | ADJ | FREMAP]))
    # a vertex past the last used one: the copy and the old remap are read before their starts
    for extra in (1, 3):
        for flags in (COMPACT, VCACHE, VCACHE | IGNORE):
            for fvf, source_fvf in ((0x12, 0x12), (0x112, 0x12)):
                core(flags, faces=strip(4), attrs=[0] * 4, which=17, extra=extra, fvf=fvf, source_fvf=source_fvf, mesh_flags=ATTR | VREMAP)
    CASES = (dict(flags=VCACHE, faces=fan(5), attrs=[0, 1, 0, 1, 0], which=27, mode="clone", mesh_flags=ATTR | VREMAP, fvf=0x112, source_fvf=0x12),
             dict(flags=VCACHE, faces=strip(4), attrs=[1, 1, 0, 0], which=25, mode="clone", mesh_flags=ATTR, fvf=0x12, source_fvf=0x12),
             dict(flags=COMPACT, faces=strip(4), attrs=[1, 1, 0, 0], which=25, mode="inplace", mesh_flags=ATTR),
             dict(flags=ATTRSORT, faces=fan(4), attrs=[0, 1, 0, 1], which=31, mode="inplace", mesh_flags=ATTR | VREMAP),
             dict(flags=VCACHE | SHARE, faces=strip(4), attrs=[0, 0, 0, 0], which=25, mode="inplace", mesh_flags=ATTR | SHARED))
    for case in CASES:
        for answer in (0, 1, 0x7FFFFFFF):
            core(w=dict(answer=answer), cache=(12, 7), unused=0, extra=0, **case)
        for fail in range(1, 17):
            for with_, odd in ((0x80004005, 0), (0x80004005, 1), (1, 0)):
                core(w=dict(fail_at=fail, fail_with=with_, odd=odd), cache=(12, 7), unused=0, extra=0, **case)
        for fail in range(1, 30):                             # no vertex remap: retail does not look whether its first allocation worked and writes through 0
            core(w=dict(new_fails_at=fail), cache=(12, 7), unused=0, extra=0, **{**case, "mesh_flags": case["mesh_flags"] & ~VREMAP})
        core(w=dict(real_heap=True), unused=0, extra=1, table=False, **{**case, "mesh_flags": case["mesh_flags"] & ~VREMAP})   # nothing made up may be freed

    def method(va, flags, faces=None, attrs=None, which=None, w={}, options=0, mesh_flags=None, fvf=None, to_fvf=None, extra=None, unused=None, stand=False, most=30, cache=(12, 7)):
        faces, attrs = mesh_case(faces, attrs, most)
        if unused is None: unused = 0 if flags & KEEP else R.choice([0, 0, .2])
        nv = max(v for x in faces for v in x) + 1 + (R.choice([0, 0, 2]) if extra is None else extra)
        faces = [(NONE, x[1], x[2]) if R.random() < unused else x for x in faces]
        fvf = fvf or R.choice([0x12, 0x112])
        to_fvf = to_fvf or (fvf if R.random() < .7 else R.choice([0x12, 0x112, 2]))
        if mesh_flags is None: mesh_flags = R.choice([ATTR, ADJ | ATTR, ATTR | FREMAP, ATTR | VREMAP, ADJ | ATTR | FREMAP | VREMAP, ATTR | TABLE])
        if which is None: which = R.randrange(32)
        d = world(stand=stand, **w)
        table = ranges_table(len(faces)) if mesh_flags & TABLE or flags & KEEP else None
        full_mesh(d, SOURCE_MESH, faces, nv, attrs, fvf=fvf, flags=mesh_flags, options=options, table=table, cache=cache)
        adj, adj_out, face_remap, vertex_remap = outputs(d, faces, which, R.choice([0, 0, .2]))
        tail = "%x,%x,%x,%x" % (adj, adj_out, face_remap, vertex_remap)
        if va == 0x48FC31:
            probe(va, "@%x,%x,%s,%x,%x" % (SOURCE_MESH, flags, tail, to_fvf, OUT + 4), d)
        elif va == 0x48DCA8:
            probe(va, "%x,%x,%s,%x" % (SOURCE_MESH, flags, tail, OUT + 4), d)
        else:
            probe(va, "%x,%x,%s" % (SOURCE_MESH, flags, tail), d)

    MESHOPTS = [0, COMPACT, ATTRSORT, VCACHE, STRIPS, VCACHE | IGNORE, COMPACT | SHARE, VCACHE | SHARE, ATTRSORT | SHARE]
    for va in (0x48FC31, 0x48DCA8, 0x48DE4A):
        for q in range(32):                                    # every bit, alone and beside an order
            method(va, 1 << q, faces=strip(3), attrs=[0, 0, 0], which=25, unused=0)
            method(va, VCACHE | 1 << q, faces=strip(3), attrs=[0, 1, 0], which=25, unused=0)
        for bit in range(18):
            for flags in (VCACHE, VCACHE | SHARE, VCACHE | 2, VCACHE | 2 | SHARE):
                method(va, flags, faces=strip(2), attrs=[0, 0], which=9, options=1 << bit, unused=0, mesh_flags=ATTR)
        for o in (0x1000, 0x1220, 0x8110, 0x10, 0x1002):
            for flags in (VCACHE, VCACHE | SHARE, VCACHE | 2, VCACHE | 2 | SHARE, 0x4000 | VCACHE):
                method(va, flags, faces=strip(3), attrs=[0, 0, 0], which=25, options=o, unused=0)
        for flags in MESHOPTS:
            for k in range(14):
                method(va, flags | R.choice([0, 0, PLACE_REMAP, COMPACT]), most=R.choice([4, 12, 30, 50]))
        for k in range(30):
            method(va, R.choice(MESHOPTS), stand=True, w=dict(late_answer=R.choice([0, 1])))
        for case in (dict(faces=strip(4), attrs=[1, 1, 0, 0], mesh_flags=ATTR), dict(faces=fan(4), attrs=[0, 1, 0, 1], mesh_flags=ADJ | ATTR)):
            for flags in (VCACHE, VCACHE | SHARE):
                for fail in range(1, 30):
                    method(va, flags, which=25, w=dict(fail_at=fail), fvf=0x112, to_fvf=0x12, unused=0, extra=0, **case)
                    if fail < 24 and fail % 2: method(va, flags, which=25, w=dict(fail_at=fail, fail_with=1), fvf=0x112, to_fvf=0x112, unused=0, extra=0, **case)
                    if fail < 16: method(va, flags, which=25, w=dict(fail_at=fail, odd=1), fvf=0x112, to_fvf=0x112, unused=0, extra=0, **case)
                for fail in range(1, 34):                      # the second is the new mesh's attribute array: retail writes through 0 without it
                    if fail != 2 or va == 0x48DE4A:
                        method(va, flags, which=25, w=dict(new_fails_at=fail), fvf=0x112, to_fvf=0x112, unused=0, extra=0, **case)
            method(va, VCACHE, which=27, w=dict(real_heap=True), unused=0, extra=1, **case)
    # ---- what a first round of planted changes got past ----
    for n in (1, 3, 7):                                        # behind the last face of the maps lies another that must not be read
        d = {H: SEED}
        faces = some_faces(n + 1, 20)
        small_mesh(d, faces, 20, n_faces=n)
        probe(0x484692, "@%x,%x,%x" % (MESH, room(d, D32(list(range(n + 1)))), room(d, junk(96))), d)
        d = world()
        small_mesh(d, faces, 20, n_faces=n, attributes=room(d, D32([q % 2 for q in range(n + 1)])), flags=ATTR)
        place, fa, vmap = room(d, D32([NONE] * (n + 2))), room(d, D32(list(range(n + 1)))), room(d, junk(96))
        probe(0x489072, "@%x,%x,%x,%x,0" % (MESH, place, fa, vmap), d)
    for listed in ([NONE, 0, 1], [0, NONE, 2], [NONE, NONE, 1], [2, NONE, NONE], [NONE, 3, NONE, 1]):     # a face map with holes: it is written anew
        n = len(listed)
        d = world()
        small_mesh(d, some_faces(n, 12), 12, attributes=room(d, D32([1, 0, 1, 0][:n])), flags=ATTR)
        place, fa, vmap = room(d, D32([NONE] * (n + 2))), room(d, D32(listed + [GONE])), room(d, junk(64))
        probe(0x489072, "@%x,%x,%x,%x,0" % (MESH, place, fa, vmap), d)
    d = world()                                                # none listed, by the low WORD alone: the whole DWORD is written anew, the first one too
    small_mesh(d, some_faces(3, 12), 12, attributes=room(d, D32([0, 1, 0])), flags=ATTR)
    probe(0x489072, "@%x,%x,%x,%x,0" % (MESH, room(d, D32([NONE] * 5)), room(d, D32([0x5FFFF] * 3 + [GONE])), room(d, junk(64))), d)
    for attrs in ([0, 1, 0], [1, 0, 1], [0, 0, 1], [1, 1, 0]):  # a table without attribute 0: the search for it ends at the table's size, not at a 0 behind
        d = world()
        d.update(mem((HEAP, b"\x3b" * 0x200)))
        small_mesh(d, strip(3), 5, attributes=room(d, D32(attrs + [0x1234])), table=room(d, W(1, 0, 0, 0, 64)), n_table=1, flags=ATTR)
        place, fa, vmap = room(d, D32([NONE] * 8)), room(d, D32([0, 1, 2, GONE])), room(d, junk(64))
        probe(0x489072, "@%x,%x,%x,%x,%x" % (MESH, place, fa, vmap, IGNORE), d)
    # a chain that ends at a dropped face: the byte 0xffff past the marks is zero here, so a change that looks there goes on
    for place in ([1, NONE], [2, NONE, 1], [1, 2, NONE]):
        n = len(place)
        d = world()
        d[(HEAP + 0xFFFF) & ~3] = "0"
        small_mesh(d, some_faces(n, 9), 9, flags=ATTR, attributes=room(d, D32(list(range(n)))))
        probe(0x489820, "@%x,%x,%x" % (MESH, room(d, D32(place + [0x6666])), room(d, D32(list(range(9))))), d)
    for flags in (COMPACT, ATTRSORT, VCACHE):                  # no table although one is asked for; every face unused (nothing maps to vertex 0)
        core(flags | KEEP, faces=strip(3), attrs=[0, 0, 0], which=25, table=False, mesh_flags=ATTR, unused=0, extra=0)
        core(flags, faces=strip(3), attrs=[0, 1, 0], which=17, unused=1.0, extra=0, mode="clone", mesh_flags=ATTR, fvf=0x12, source_fvf=0x12)
        core(flags, faces=strip(2), attrs=[0, 0], which=25, unused=1.0, extra=1, mode="clone", mesh_flags=ATTR, fvf=0x112, source_fvf=0x12)
    for flags in (0, COMPACT, ATTRSORT, VCACHE, COMPACT | PLACE_REMAP, ATTRSORT | SHARE):     # OptimizeInplace of a mesh that shares its vertices
        for attrs in ([0, 0, 0, 0, 0], [0, 1, 0, 1, 0], [2, 2, 1, 1, 1]):
            for mesh_flags in (ATTR | SHARED, ATTR | SHARED | VREMAP):
                method(0x48DE4A, flags or COMPACT, faces=fan(5), attrs=list(attrs), which=25, mesh_flags=mesh_flags, unused=0, extra=2)
    return P
