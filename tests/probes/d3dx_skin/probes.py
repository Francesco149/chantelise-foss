"""d3dx_skin's probes: the small methods on their own, then the creation on a made-up device and mesh (system.c), the influences and the tables on
made-up bones (ties, zeros, negatives, NaNs, more than four a vertex, a bone twice on a vertex, bones and vertices without any), and the
conversion whole: made-up meshes of 0 to 24 faces, 1 to 60 bones, palettes 1 to 30, the clone stood in for. Each call that may fail fails in
turn, each allocation is refused in turn."""
import os, struct

from probelib import *

INPUT, INPUT_END = 0x9C3C370, 0x9C3E800                    # a probe's own: bones, lists, meshes
HEAP, HEAP_END = INPUT_END, 0x9C458C0                      # what `new` hands out (below probelib's X)
SKIN, MESH, IB, DEVICE, OUT, BUFS = S1, S2, S3, S3 + 0x40, S4, S5
VT_DEVICE, VT_MESH, VT_IB, VT_VBUF, VT_NEW, VT_SKINP = FDATA, FDATA + 0x100, FDATA + 0x200, FDATA + 0x240, FDATA + 0x260, FDATA + 0x2C0
VT_SKIN16 = 0x4D6408
IID_UNKNOWN, IID_SKIN = 0x4DBEC8, 0x4D5D64
FIELDS = ("vtable bones n_bones vertex_most influences bone_table weight_table mesh n_attributes unknown_24 face_most valid refs blend mixed indexed "
          "matrices matrices_room vertices vertices_room vertex_rest").split()
NEG, POS = (0x80004005, 0x8876086C, 0x80000000, 0xFFFFFFFF), (1, 2, 0x7FFFFFFF)
OOM = 0x8007000E
# weights as bits: 0, -0, 1, a half, a quarter, -1, a quiet NaN, a signalling one, the negative ones, infinities, denormals, a third, the largest
ODD_W = (0, 0x80000000, 0x3F800000, 0x3F000000, 0x3E800000, 0xBF800000, 0x7FC00000, 0x7F800001, 0xFFC00123, 0xFF800002, 0x7F800000, 0xFF800000, 1,
         0x007FFFFF, 0x3EAAAAAB, 0x7F7FFFFF, 0x3F7FFFFF, 0x3DCCCCCD)

D32 = lambda v: W(*v)
H16 = lambda v: struct.pack("<%dH" % len(v), *[x & 0xFFFF for x in v])


def make(build):
    P = Probes(6)
    R, add = P.random, P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build, VBUF_VT=VT_VBUF, NEWMESH_VT=VT_NEW, HEAP_END=HEAP_END)
    sym = system.sym
    f = lambda n: sym["f_" + n]
    BASE = {**system.pokes, H: SEED}
    ALLOC = {**jump(0x4C2132, sym["c_new"]), **jump(0x4C20EC, sym["c_delete"])}
    for vt, slots in ((VT_DEVICE, {0x1C: "caps", 0x24: "created", 0xC8: "set_state", 0xCC: "get_state"}),
                      (VT_MESH, {0x10: "m0x10", 0x14: "m0x14", 0x18: "fvf", 0x1C: "m0x1c", 0x20: "options", 0x24: "m0x24", 0x28: "clone", 0x30: "m0x30", 0x34: "m0x34",
                                 0x38: "m0x38", 0x3C: "m0x3c", 0x40: "m0x40", 0x44: "m0x44", 0x48: "table", 0x50: "reps", 0x58: "m0x58", 0x5C: "m0x5c"}),
                      (VT_IB, {0x2C: "lock", 0x30: "unlock"}), (VT_VBUF, {0xC: "pointer"}), (VT_NEW, {0x38: "lock_vertices", 0x3C: "unlock"}),
                      (VT_SKINP, {0x58: "m0x1c"})):
        BASE.update({vt + o: i(f(n)) for o, n in {**slots, 4: "AddRef", 8: "Release"}.items()})
    BASE.update(mem((DEVICE, W(VT_DEVICE, 40, 0)), (OUT, W(*[0x55555555] * 8))))

    top = [INPUT]

    def fresh():
        top[0] = INPUT

    def room(d, b):
        """bytes into the input → where"""
        at, size = top[0], (len(b) + 15) & ~15 or 16
        b += bytes(R.randrange(1, 256) for q in range(min(4, size - len(b)))) + b"\xee" * max(0, size - len(b) - 4)   # a copy that goes too far shows
        top[0] += size
        assert top[0] <= INPUT_END, "input full"
        put(d, at, b)
        return at

    def world(real_heap=False, **k):
        v = dict(count=0, fail_at=0, fail_with=0x80004005, answer=0, odd=0, news=0, new_fails_at=0, new_max=0x1400, heap_top=HEAP, blend=4, blend2=4, caps_calls=0,
                 indexes=255, shaders=0xFFFE0101, behaviour=0x40, rs_value=1, options=0x220, format=0x112, n_attributes=1, reps=0, va=3, vb=0, mul=7, add=1, late=0, ones_behind=0)
        assert not set(k) - set(v), k
        v.update(k)
        return {**BASE, **({} if real_heap else ALLOC), **mem((FS, W(*v.values())))}

    def probe(va, args, *pokes):
        d = {}
        for p in pokes:
            d.update(p)
        add(va, args, d)
        fresh()

    def skin(at=SKIN, **k):
        v = dict(vtable=VT_SKIN16, bones=0, n_bones=0, vertex_most=0x71, influences=0x72727272, bone_table=0, weight_table=0, mesh=MESH, n_attributes=0x73, unknown_24=0x74,
                 face_most=0x75, valid=0, refs=1, blend=4, mixed=0x76, indexed=1, matrices=0, matrices_room=0x77, vertices=0, vertices_room=0x78, vertex_rest=0x79)
        assert not set(k) - set(v), k
        v.update(k)
        return mem((at, W(*v.values())))

    def mesh(d, nv=3, faces=(), attributes=None, **k):
        """the mesh object (dx_mesh) with its index buffer → d"""
        indices = room(d, H16([q for x in faces for q in x] + [0x7777]))
        put(d, IB, W(VT_IB, 30, indices))
        x = dict.fromkeys(range(28), 0x5A5A5A5A)
        x.update({0: VT_MESH, 9: DEVICE, 12: nv, 15: IB, 16: 0, 18: room(d, D32(list(attributes) if attributes is not None else [0] * len(faces))), 22: len(faces), 24: 10})
        for n, v in k.items():
            x[dict(options=2, device=9, n_vertices=12, n_faces=22)[n]] = v
        d.update(mem((MESH, W(*[x[q] for q in range(28)]))))
        return d

    def bones(d, lists, spare=0, spare_n=0):
        """lists: [(vertices, weights as bits)] → the array (its count before it)"""
        rows = b""
        for vs, ws in lists:
            rows += W(len(vs), room(d, D32(list(vs))), room(d, D32(list(ws)))) if vs else W(0, 0, 0)
        return room(d, W(len(lists)) + rows + W(*[spare_n, 0, 0] * spare)) + 4

    def weight(odd=.2):
        if R.random() < odd:
            return R.choice(ODD_W)
        return struct.unpack("<I", struct.pack("<f", R.choice([R.random(), R.random() * 4, R.choice([.25, .5, .125]), R.random() * 1e-3])))[0]

    def influences(nv, nb, most, odd=.2, lone=.1, twice=.15):
        """per bone [(vertex, weight)], every vertex in 0 .. most of them"""
        lists = [[] for q in range(nb)]
        for v in range(nv):
            n = 0 if R.random() < lone else R.randrange(1, most + 1) if most else 0
            chosen = []
            for q in range(n):
                if chosen and R.random() < twice:
                    chosen.append(R.choice(chosen))
                else:
                    chosen.append(R.randrange(nb))
            tie = weight(odd) if R.random() < .25 else None
            for b in chosen:
                lists[b].append((v, tie if tie is not None and R.random() < .8 else weight(odd)))
        for x in lists:
            if R.random() < .5:
                R.shuffle(x)
        return [([v for v, w in x], [w for v, w in x]) for x in lists]

    def counts(nv, lists):
        n = [0] * nv
        for vs, ws in lists:
            for v in vs:
                n[v] += 1
        return n

    def tables(d, nv, lists, most=None):
        """the per-vertex tables as 0x485edb leaves them, unsorted → (influences, bone_table, weight_table, most)"""
        n = [0] * nv
        for vs, ws in lists:
            for v in vs:
                n[v] += 1
        m = max(n + [0]) if most is None else most
        bt, wt = [0] * (nv * m), [0] * (nv * m)
        at = [0] * nv
        for b, (vs, ws) in enumerate(lists):
            for v, w in zip(vs, ws):
                if at[v] < m:
                    bt[m * v + at[v]], wt[m * v + at[v]] = b, w
                at[v] += 1
        return room(d, D32(n)), room(d, D32(bt)) if bt else room(d, W(0)), room(d, D32(wt)) if wt else room(d, W(0)), m

    # ---- bone sets ----
    sets = [[0] * 8, [0xFFFFFFFF] * 8, [1, 0, 0, 0, 0, 0, 0, 0], [0] * 7 + [0x80000000], [0x80000001] * 8]
    sets += [[R.getrandbits(32) for q in range(8)] for k in range(20)] + [[1 << R.randrange(32) if R.random() < .5 else 0 for q in range(8)] for k in range(20)]
    for s in sets:
        probe(0x483493, "@%x,-" % S5, mem((S5, D32(s))))
        probe(0x483483, "@%x,-" % S5, mem((S5, D32(s))))
    for k in range(60):
        a, b = R.choice(sets), R.choice(sets)
        out = R.choice([S5 + 0x80, S5, S5 + 0x40, S5 + 4])
        probe(0x48F7A1, "@%x,%x,%x" % (out, S5, S5 + 0x40), mem((S5, D32(a)), (S5 + 0x40, D32(b)), (S5 + 0x80, D32([0x44444444] * 8))))

    # ---- bones ----
    for k in range(4):
        probe(0x4834B7, "@%x,-" % S5, mem((S5, D32([R.getrandbits(32) for q in range(4)]))))
    for v, w in ((0, 0), (0x1111, 0), (0, 0x2222), (0x1111, 0x2222), (0x3333, 0x3333)):
        probe(0x4834C4, "@%x,-" % S5, world(), mem((S5, W(5, v, w, 9))))
    for flags in (0, 1, 2, 3, 4, 5, 0x102, 0x101, 0xFFFFFFFE, 0xFFFFFFFD):
        for n in (0, 1, 2, 5):
            d = {}
            rows = b"".join(W(q + 1, 0x1000 + q, 0x2000 + q) for q in range(max(n, 1)))
            at = room(d, W(n) + rows) + 4
            probe(0x483C05, "@%x,%x" % (at, flags), world(), d)

    # ---- the object's small methods ----
    for k in range(3):
        probe(0x489EFA, "@%x,-" % SKIN, mem((SKIN, D32([R.getrandbits(32) for q in range(24)]))))
    for refs in (0, 1, 2, 7, 0x80000000, 0xFFFFFFFF):
        probe(0x4861E0, i(SKIN), skin(refs=refs))
        d = {}
        probe(0x489EE2, i(SKIN), world(), skin(refs=refs), mesh(d))

    def dtor_skin(d, have, nb=2):
        mesh(d)
        k = {}
        if "bones" in have:
            k["bones"] = bones(d, [([1], [2])] * nb)
            k["n_bones"] = nb
        for q, name in enumerate(("influences", "bone_table", "weight_table", "matrices", "vertices")):
            k[name] = 0x4444000 + 16 * q if name in have else 0
        k["mesh"] = MESH if "mesh" in have else 0
        return skin(vtable=0x12345678, **k)
    every = ("bones", "influences", "bone_table", "weight_table", "matrices", "vertices", "mesh")
    for have in [every, ()] + [tuple(x for x in every if x != y) for y in every] + [(y,) for y in every]:
        d = {}
        x = dtor_skin(d, have)
        probe(0x48616D, "@%x,-" % SKIN, world(), d, x)
    for flags in (0, 1, 2, 3, 0x100, 0x101, 0xFFFFFFFE):
        d = {}
        x = dtor_skin(d, every)
        probe(0x489E12, "@%x,%x" % (SKIN, flags), world(), d, x)

    u = [0, 0, 0xC0, 0x46000000]
    s = [0x82A53844, 0x409EF322, 0x2E99E9A2, 0x9D060411]
    ids = [u, s] + [[R.getrandbits(32) for q in range(4)] for k in range(2)]
    for own in (u, s):                                       # all but one dword right
        for q in range(4):
            for bit in (0, R.randrange(1, 32)):
                ids.append([x ^ (1 << bit if j == q else 0) for j, x in enumerate(own)])
    for g in ids:
        d = mem((S5, D32(g)), (IID_UNKNOWN, D32(u)), (IID_SKIN, D32(s)))
        probe(0x485829, "%x,%x,%x" % (SKIN, S5, OUT), skin(vtable=VT_SKINP), world(), d)
    probe(0x485829, "%x,%x,%x" % (SKIN, IID_SKIN, OUT), skin(vtable=VT_SKINP), world())
    probe(0x485829, "%x,%x,%x" % (SKIN, IID_UNKNOWN, OUT), skin(vtable=VT_SKINP), world())
    # an out pointer into the id: written before it is read
    probe(0x485829, "%x,%x,%x" % (SKIN, S5, S5), skin(vtable=VT_SKINP), world(), mem((S5, D32([0, 0, 0xC0, 0x46000000]))))

    # ids of our own at the two addresses, every dword different: each is read for the one it stands in
    u2, s2 = [0x11111111, 0x22222222, 0x33333333, 0x44444444], [0x55555555, 0x66666666, 0x77777777, 0x88888888]
    for g in [u2, s2, [u2[0], u2[1], u2[2], s2[3]]] + [[x ^ (j == q) for j, x in enumerate(own)] for own in (u2, s2) for q in range(4)]:
        probe(0x485829, "%x,%x,%x" % (SKIN, S5, OUT), skin(vtable=VT_SKINP), world(), mem((S5, D32(g)), (IID_UNKNOWN, D32(u2)), (IID_SKIN, D32(s2))))

    # ---- what the mesh answers ----
    for answer in (0, 1, 0x8876086C):
        w = world(answer=answer, options=answer + 5, format=answer + 6)
        d = {}
        mesh(d)
        for va in (0x48627C, 0x48628C, 0x48629C, 0x4858BD, 0x486229, 0x48625C, 0x48626C):
            probe(va, i(SKIN), w, d, skin())
        for va in (0x4862AC, 0x4861ED, 0x486201, 0x486215):
            probe(va, "%x,%x" % (SKIN, OUT + 4), w, d, skin())
        for va in (0x485870, 0x485888):
            probe(va, "%x,%x,%x" % (SKIN, 0x1230 + answer, OUT + 4), w, d, skin())
        for flags in (0, 0x10, 0x800, 0x810, 0x11, 0xFFFFFFEF, 8, 0x20):
            for valid in (0, 7, 2, 0xFFFFFFFF, 5):
                probe(0x486239, "%x,%x,%x" % (SKIN, flags, OUT + 4), w, d, skin(valid=valid))
        for out in (OUT, SKIN + 0x1C):
            probe(0x4858A0, "%x,%x" % (SKIN, out), w, d, skin())

    # ---- bone influences: how many, read, set ----
    for n in (0, 1, 3):
        d = {}
        lists = [([R.getrandbits(20) for q in range(R.randrange(0, 9))], None) for k in range(n)]
        lists = [(v, [R.getrandbits(32) for q in v]) for v, x in lists]
        at = bones(d, lists, spare=2, spare_n=7)
        for b in (0, 1, n - 1, n, n + 1, 0xFFFFFFFF, 0x80000000):
            b &= 0xFFFFFFFF
            d2 = dict(d)
            probe(0x4858CD, "%x,%x" % (SKIN, b), d2, skin(bones=at, n_bones=n))
            d2 = dict(d)
            probe(0x4858EA, "%x,%x,%x,%x" % (SKIN, b, BUFS, BUFS + 0x60), d2, skin(bones=at, n_bones=n), mem((BUFS, W(*[0x66666666] * 48))))
    # the vertices copied over the object's own pointer to the bones: the weights come from the bones it then names
    for k in range(4):
        d = {}
        other = bones(d, [([1, 2], [R.getrandbits(32), R.getrandbits(32)])])
        at = bones(d, [([other], [R.getrandbits(32)])])
        probe(0x4858EA, "%x,0,%x,%x" % (SKIN, SKIN + 4, BUFS), d, skin(bones=at, n_bones=1), mem((BUFS, W(*[0x66666666] * 8))))

    for k in range(50):
        d = {}
        n = R.choice([0, 1, 2, 5])
        old = R.choice([0, 0, 1, 4])
        at = bones(d, [([R.getrandbits(20) for q in range(old)], [R.getrandbits(32) for q in range(old)]), ([], [])], spare=1)
        b = R.choice([0, 0, 1, 2])
        if old == 0 and b == 0:
            d.update(mem((at + 4, W(0x1234, 0x5678))))
        src = room(d, D32([R.getrandbits(32) for q in range(n + 1)]))
        wsrc = room(d, D32([R.choice(ODD_W) for q in range(n + 1)]))
        w = world(new_fails_at=R.choice([0, 0, 0, 1, 2]))
        probe(0x4862C0, "%x,%x,%x,%x,%x" % (SKIN, b, n, src, wsrc), w, d, skin(bones=at, n_bones=2, valid=R.choice([7, 0xFF, 3, 0]), bone_table=R.choice([0, 0x111]),
                                                                        weight_table=R.choice([0, 0x222])))
    for fails in (0, 1, 2):                                   # a count whose bytes wrap to 4
        d = {}
        at = bones(d, [([1, 2], [3, 4])])
        src = room(d, D32([0x11, 0x22]))
        probe(0x4862C0, "%x,0,40000001,%x,%x" % (SKIN, src, src + 4), world(new_fails_at=fails), d, skin(bones=at, n_bones=1, valid=7))

    # ---- init, attach, create ----
    def init_probe(va, args, n=3, nv=7, have=0, w={}, options=0x220):
        d = {}
        mesh(d, nv)
        k = dict(bones=have, blend=0x99, mixed=0x98, indexed=0x97, refs=9, n_bones=0x55, mesh=MESH if va == 0x483E6F else 0x31313130)
        probe(va, args, world(**{**w, "options": options}), d, skin(**k))

    for n in (0, 1, 2, 5, 30, 60, 0x1000000):
        for have in (0, 0x1234560):
            for nv in (0, 1, 7, 40):
                init_probe(0x483E6F, "@%x,%x" % (SKIN, n), n, nv, have, w=dict(behaviour=R.choice([0x40, 0x80, 0x20]), blend2=3))
    init_probe(0x483E6F, "@%x,3" % SKIN, nv=0x40000001)
    init_probe(0x483E6F, "@%x,3" % SKIN, nv=0x40000000)
    for blend in (0, 1, 2, 3, 4, 0x100, 0x80000000, 0xFFFFFFFF):
        for beh in (0, 0x10, 0x20, 0x40, 0x80, 0x50, 0x90, 0xC0, 0x60, 0x100, 0x1000, 0xFFFFFF2F):
            init_probe(0x483E6F, "@%x,2" % SKIN, w=dict(blend=blend, blend2=blend ^ 6, behaviour=beh, indexes=R.choice([0, 1, 255]),
                                                       shaders=R.choice([0, 0xFFFE0101, 0xFFFE0100]), rs_value=R.getrandbits(32)))
    for idx in (0, 1, 255, 0x80000000):
        for vs in (0, 0xFFFE0100, 0xFFFE0101, 0xFFFE0102, 0xFFFF0101, 0xFFFD0101, 0x101, 0xFFFFFFFF):
            init_probe(0x483E6F, "@%x,2" % SKIN, w=dict(indexes=idx, shaders=vs))
    for beh in (0x40, 0x80, 0x20):
        for at in range(1, 7):
            for r in (NEG[0], 1):
                for odd in (0, 2):
                    for have in (0, 0x1234560):
                        init_probe(0x483E6F, "@%x,2" % SKIN, have=have, w=dict(behaviour=beh, fail_at=at, fail_with=r, odd=odd, blend2=3))
        for fails in (1, 2, 3):
            for have in (0, 0x1234560):
                init_probe(0x483E6F, "@%x,2" % SKIN, have=have, w=dict(behaviour=beh, new_fails_at=fails))
    for n in (0, 5):                                          # no state comes back: what the variable held is set
        for have in (0, 0x1234560):
            init_probe(0x483E6F, "@%x,%x" % (SKIN, n), have=have, w=dict(behaviour=0x80, odd=2))
    for options in (0, 1, 0x10, 0x40, 0x400, 0x440, 0x3BF, 0x10000, 0x10040, 0xFFFF0000, 0xFFFFFBBF, 0x220, 0x441):
        for answer in (0, 1, NEG[0]):
            init_probe(0x4864D6, "@%x,%x,2" % (SKIN, MESH), w=dict(answer=answer), options=options)
            init_probe(0x48650A, "@%x,%x,1234560,2" % (SKIN, MESH), w=dict(answer=answer), options=options)
    for n in (0, 1, 4):
        for bn in (0, 0x1234560):
            init_probe(0x48650A, "@%x,%x,%x,%x" % (SKIN, MESH, bn, n))
    # creation: with the attach and the deletes stood in for
    stand = {**jump(0x48650A, sym["c_attach"]), **jump(0x489E12, sym["c_delete16"]), **jump(0x489EB6, sym["c_ctor32"]), **jump(0x486156, sym["c_attach"]),
             **jump(0x489DF6, sym["c_delete32"])}
    for options in (0, 1, 2, 0x221, 0x220):
        for answer in (0, 1, NEG[0], 0x80000000, 0x7FFFFFFF):
            for fails in (0, 1):
                d = {}
                mesh(d)
                probe(0x48C43F, "%x,%x,%x,%x" % (MESH, 3, 0x1234560, OUT), world(options=options, answer=answer, new_fails_at=fails), d, stand)
    for n, bn, fail in ((0, 0, 0), (3, 0, 0), (3, 0, 1), (3, 0, 2), (3, 0, 3), (2, 1, 0), (2, 1, 1), (2, 1, 2), (2, 1, 3)):
        for answer in (0, NEG[0]):
            d = {}
            mesh(d)
            at = bones(d, [([0], [1])] * n) if bn else 0
            probe(0x48C43F, "%x,%x,%x,%x" % (MESH, n, at, OUT), world(new_fails_at=fail, answer=answer, options=0x220 if answer == 0 else 0x40, blend2=3), d)

    # ---- influences counted, tables built ----
    for k in range(220):
        d = {}
        nv, nb = R.randrange(1, 12), R.randrange(1, 9)
        most = R.choice([0, 1, 2, 3, 4, 5, 6, 8, 12])
        if nv * most > 60: nv = 60 // most
        lists = influences(nv, nb, most)
        if k % 25 == 0: lists = []
        mesh(d, nv)
        at = bones(d, lists)
        inf = room(d, D32([R.getrandbits(32) for q in range(nv)]))
        x = skin(bones=at, n_bones=len(lists), influences=inf, valid=R.choice([0, 0, 0, 1, 6]), vertex_most=R.choice([0, 0x71]))
        probe(0x48594E, "%x,%x" % (SKIN, R.choice([0, OUT, OUT, SKIN + 0xC])), world(), d, x)
    for k in range(420):
        d = {}
        nv, nb = R.randrange(1, 11), R.randrange(1, 9)
        most = R.choice([0, 1, 2, 3, 4, 4, 5, 5, 6, 6, 8, 12])
        if nv * most > 48: nv = 48 // most
        lists = influences(nv, nb, most, odd=R.choice([0, .2, .5, 1]), lone=R.choice([0, .1, .4]))
        mesh(d, nv)
        at = bones(d, lists)
        inf = room(d, D32([R.getrandbits(32) for q in range(nv)]))
        m = max(counts(nv, lists) + [0])
        fake = R.random() < .2
        preset = m + R.choice([0, 0, 1, 2, 5]) if fake else 0x71
        x = skin(vtable=VT_SKINP if fake else VT_SKIN16, bones=at, n_bones=len(lists), influences=inf, valid=R.choice([0, 0, 0, 2, 0xFB]), vertex_most=preset,
                 bone_table=R.choice([0, 0x5550]), weight_table=R.choice([0, 0x6660]))
        jumps = {} if fake else {VT_SKIN16 + 0x58: i(0x48594E)}
        probe(0x485EDB, "@%x,-" % SKIN, world(), d, x, jumps)
    for kind in ([(0x3F000000,) * 6], [(0, 0, 0, 0, 0, 0)], [(0x80000000,) * 5], [(0xBF800000, 0xBF000000, 0xBE800000, 0xBE000000, 0xBD800000)],
                 [(0x3E800000, 0x3F000000, 0, 0x3F800000, 0x3F400000, 0x3F600000)], [(0x3F800000, 0, 0, 0x3F000000, 0x3E800000)],
                 [(0x3E800000, 0, 0, 0, 0x3F000000)], [(0x7FC00000, 0x3F000000, 0x7F800001, 0x3E800000, 0x3F800000)],
                 [(0x3F800000, 0x7F800001, 0x7F800001, 0, 0)], [(0x7F800001,) * 5], [(1, 2, 3, 4, 5, 6)], [(6, 5, 4, 3, 2, 1)]):
        ws = kind[0]
        d = {}
        mesh(d, 2)
        at = bones(d, [([0], [w]) for w in ws] + [([1], [0x3F800000])])
        inf = room(d, D32([9, 9]))
        probe(0x485EDB, "@%x,-" % SKIN, world(), d, skin(bones=at, n_bones=len(ws) + 1, influences=inf), {VT_SKIN16 + 0x58: i(0x48594E)})
    for r in (NEG[0], NEG[2], 1, 0):
        for fails in (0, 1, 2):
            for bt in (0, 0x5550):
                d = {}
                mesh(d, 3)
                at = bones(d, [([0, 1], [1, 2]), ([1], [3])])
                inf = room(d, D32([9, 9, 9]))
                probe(0x485EDB, "@%x,-" % SKIN, world(answer=r, new_fails_at=fails), d,
                      skin(vtable=VT_SKINP, bones=at, n_bones=2, influences=inf, vertex_most=2, bone_table=bt, weight_table=bt and bt + 16, valid=0))
    d = {}
    mesh(d, 3)
    probe(0x485EDB, "@%x,-" % SKIN, world(), d, skin(valid=4))

    # ---- a face's bones ----
    def face_list(nf, nv):
        return [tuple(R.randrange(nv) for c in range(3)) for q in range(nf)]

    for k in range(200):
        d = {}
        nv, nb, nf = R.randrange(1, 9), R.choice([1, 2, 4, 9, 30]), R.choice([0, 1, 2, 5, 8])
        most = R.choice([0, 1, 2, 4, 5, 6])
        if nv * most > 36: nv = 36 // most
        lists = influences(nv, nb, most, odd=.1)
        mesh(d, nv, face_list(nf, nv))
        ready = R.random() < .6
        if ready:
            inf, bt, wt, m = tables(d, nv, lists)
            x = skin(vertex_most=m, influences=inf, bone_table=bt, weight_table=wt, valid=R.choice([4, 5, 4, 4, 6, 7]))
        else:
            x = skin(bones=bones(d, lists), n_bones=nb, influences=room(d, D32([7] * nv)), valid=R.choice([0, 0, 1]))
        jumps = {VT_SKIN16 + 0x58: i(0x48594E)}
        probe(0x486385, "%x,%x" % (SKIN, R.choice([0, OUT, OUT, SKIN + 0x28])), world(new_fails_at=R.choice([0] * 12 + [1, 2, 3])), d, x, jumps)

    # ---- weights limited ----
    for k in range(380):
        d = {}
        nv, nb = R.randrange(1, 9), R.randrange(1, 9)
        most = R.choice([0, 1, 2, 3, 4, 5, 6, 8])
        if nv * most > 40: nv = 40 // most
        if k % 30 == 0: nv = 0
        lists = influences(nv, nb, most, odd=R.choice([0, .1, .4, 1]), lone=.1) if nv else [([], [])] * nb
        reps = [q if R.random() < .5 else R.randrange(nv) for q in range(nv)]
        mesh(d, nv)
        at_reps = room(d, D32(reps)) if reps else 0
        inf, bt, wt, m = tables(d, nv, lists)
        ready = R.random() < .8
        x = skin(vertex_most=m, influences=inf, bone_table=bt, weight_table=wt, valid=4) if ready else skin(bones=bones(d, lists), n_bones=nb, influences=inf, valid=0)
        limit = R.choice([0, 1, 2, 2, 3, 3, 4, 4, 6, 0xFFFFFFFF])
        adjacency = R.choice([0, 0x1230, 0x1230])
        w = world(reps=at_reps, answer=R.choice([0] * 8 + [1, NEG[0]]), new_fails_at=R.choice([0] * 9 + [1] + ([2] if not ready else [])))
        probe(0x48F7F3, "@%x,%x,%x" % (SKIN, limit, adjacency), w, d, x, {VT_SKIN16 + 0x58: i(0x48594E)})
    for k in range(60):                                       # NaNs in the sum: which of two comes out
        d = {}
        nv = 3
        lists = [([0, 1, 2], [R.choice(ODD_W[6:10] + (0x3F000000,)) for q in range(3)]) for b in range(R.randrange(2, 6))]
        mesh(d, nv)
        at_reps = room(d, D32([R.randrange(3) for q in range(3)]))
        inf, bt, wt, m = tables(d, nv, lists)
        probe(0x48F7F3, "@%x,%x,%x" % (SKIN, R.randrange(1, m + 1), R.choice([0, 0x1230])), world(reps=at_reps), d,
              skin(vertex_most=m, influences=inf, bone_table=bt, weight_table=wt, valid=4))

    # a vertex that is its own representative is not copied onto itself: a signalling NaN under the limit stays one
    for k in range(8):
        d = {}
        nv = 4
        lists = [([0, 1, 2], [0x3F000000] * 3), ([0, 1], [0x3E800000] * 2), ([0, 1, 3], [0x3E800000, 0x7F800001 + k, 0x3F800000]), ([3], [0xFF800001 + k])]
        reps = [0, 1, R.choice([2, 0, 1]), 3]
        mesh(d, nv)
        at_reps = room(d, D32(reps))
        inf, bt, wt, m = tables(d, nv, lists)
        probe(0x48F7F3, "@%x,%x,1230" % (SKIN, 2), world(reps=at_reps), d, skin(vertex_most=m, influences=inf, bone_table=bt, weight_table=wt, valid=4))

    # ---- how many attributes ----
    for n in (0, 1, 2, 3, 4, 5, 7, 8, 9, 255, 256, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF):
        for valid in (0, 0x40):
            d = {}
            mesh(d, 9, face_list(3, 9), attributes=[0, 1, 2])
            probe(0x4909D3, "@%x,%x,%x" % (SKIN, OUT, OUT + 4), world(n_attributes=n, answer=R.choice([0, NEG[0]]), odd=1), d, skin(n_attributes=0x71))
    for nf in (0, 1, 4, 12):
        for fails in (0, 1, 2):
            for leave in (0, 1):
                d = {}
                mesh(d, 9, face_list(nf, 9), attributes=[R.randrange(6) for q in range(nf)])
                probe(0x4909D3, "@%x,%x,%x" % (SKIN, OUT, OUT + 4), world(n_attributes=0x5A5A5A5A if leave else 0, new_fails_at=fails, answer=leave and NEG[0]), d,
                      skin(n_attributes=R.choice([0, 3])))

    # ---- the conversion ----
    def convert(nf=4, nv=6, nb=4, most=3, palette=8, faces=None, attributes=None, lists=None, options=0x220, mesh_options=0x220, w={}, given=(), indexed=1, mixed=0,
                blend=4, n_bones=None, odd=.05, adjacency=None, valid=0):
        d = {}
        if faces is None: faces = face_list(nf, nv)
        nf = len(faces)
        if attributes is None:
            attributes = R.choice([[0] * nf, [R.randrange(2) for q in range(nf)], [R.choice([3, 9, 0xFFFFFFFF]) for q in range(nf)], sorted(R.randrange(3) for q in range(nf))])
        if lists is None: lists = influences(nv, nb, most, odd=odd)
        mesh(d, nv, faces, attributes)
        reps = room(d, D32([q if R.random() < .6 else R.randrange(nv) for q in range(nv)]))
        at = bones(d, lists)
        inf = room(d, D32([5] * nv))
        remap = room(d, D32([0x77] * (nf + 1))) if "faces" in given else 0
        x = skin(bones=at, n_bones=len(lists) if n_bones is None else n_bones, influences=inf, indexed=indexed, mixed=mixed, blend=blend, valid=valid, vertex_most=0x71)
        args = "%x,%x,%x,%x,%x,%x,%x,%x,%x,%x" % (SKIN, options, (0x1230 if R.random() < .5 else 0) if adjacency is None else adjacency, palette,
                                                  0x4560 if "adjacency" in given else 0, OUT, OUT + 4, remap, OUT + 8 if "vertices" in given else 0, OUT + 12)
        probe(0x490A55, args, world(reps=reps, **{"options": mesh_options, **w}), d, x, {VT_SKIN16 + 0x58: i(0x48594E), **jump(0x48FC31, sym["c_optimize"])})

    def some(k, **over):
        nv = R.randrange(3, 10)
        most = R.choice([0, 1, 2, 2, 3, 3, 4, 4, 5, 6])
        nb = R.choice([1, 2, 3, 4, 6, 9, 17, 33, 60])
        nf = R.choice([0, 1, 2, 3, 4, 6, 8, 12])
        a = dict(nf=nf, nv=nv, nb=nb, most=most, palette=R.choice([4, 5, 6, 8, 12, 16, 24, 30]), indexed=R.choice([1, 1, 1, 0]), mixed=R.choice([0, 1]),
                 blend=R.choice([2, 3, 4, 4, 4, 5, 6, 256]), format=None, given=tuple(x for x in ("faces", "vertices", "adjacency") if R.random() < .5))
        del a["format"]
        a.update(over)
        a.setdefault("w", {})
        a["w"] = {"format": R.choice([0x112, 0x152, 0x102, 0x142, 0x1118, 2, 0x212, 0x10112, 0x113, 0x1011F]), "va": R.choice([1, 2, 3, 5]), "vb": R.choice([0, 1, 3]),
                  "mul": R.choice([1, 3, 7]), "add": R.randrange(5), **a["w"]}
        convert(**a)

    for k in range(260):
        some(k)
    for k in range(80):                                       # palettes just large enough, or not for every face
        most = R.choice([1, 2, 3, 4])
        nf = R.choice([3, 5, 8, 12])
        some(k, most=most, nf=nf, nv=R.randrange(4, 10), nb=R.choice([8, 16, 40]), palette=R.choice([2 * most, 3 * most - 1, 3 * most, 3 * most + 2, most + 1]), blend=4,
             indexed=1, w=dict(new_max=0x300))
    for k in range(70):                                       # more groups than the guess: many faces, few bones, attributes apart
        nf = R.choice([8, 12, 16])
        some(k, nf=nf, nv=8, nb=R.choice([1, 2, 3, 4]), most=R.choice([1, 2]), palette=R.choice([4, 6, 8, 12]), attributes=[(q * R.choice([1, 3, 5])) % R.choice([3, 5, 8, 16]) for q in range(nf)],
             indexed=1, blend=4)
    for nb in (1, 2, 3, 4, 5, 6, 8, 9, 10, 11, 20, 47, 59, 60):   # the guess: 1.2 bones and a palette
        for palette in (4, 5, 7, 12, 30):
            if (nb + palette) % 3 == 0 or nb < 12:
                some(0, nf=3, nv=5, nb=nb, most=2, palette=palette, indexed=1, blend=4)
    for nf in (6, 14, 24):                                    # one face a group, up to the growth's next steps
        some(0, nf=nf, nv=3 * min(nf, 8), nb=3, most=1, palette=4, attributes=list(range(nf)), faces=[(3 * (q % 8), 3 * (q % 8) + 1, 3 * (q % 8) + 2) for q in range(nf)], indexed=1, blend=4)
    # a guess of no groups at all (the sum wraps with such a palette): the groups' array grows from nothing; the combinations' table then gets no memory
    for k, nf in enumerate((1, 2, 3)):
        for fails in (6, 7, 8, 9, 10):
            some(0, nf=nf, nv=4, nb=2, most=1, palette=0xFFFFFFFF, attributes=[0] * nf, indexed=1, blend=4, given=(), lists=None, w=dict(new_fails_at=fails))
    # the guess is 1.2 bones and a palette less 1, over the palette: a little over 1.2 is a group more here
    for nb in (174, 184):
        some(0, nf=1, nv=3, nb=nb, most=1, palette=4, indexed=1, blend=4, given=())
    # ... and times 1.2 as a double, which a float shows only with millions of bones (the tables are ready, so no bone is read; the groups get no memory)
    for nb in (4200004, 4200009, 0x1000004):
        d = {}
        mesh(d, 3, [(0, 1, 2)], [0])
        inf, bt, wt, m = tables(d, 3, [([0, 1, 2], [0x3F800000] * 3)])
        probe(0x490A55, "%x,220,0,1,0,%x,%x,0,0,%x" % (SKIN, OUT, OUT + 4, OUT + 12), world(), d, skin(n_bones=nb, vertex_most=m, influences=inf, bone_table=bt, weight_table=wt, valid=4),
              {**jump(0x48FC31, sym["c_optimize"])})
    # sets that are moved when the array grows: several of them, their bones apart
    for nb, palette, nf in ((10, 4, 8), (10, 4, 12), (16, 6, 9), (20, 8, 10)):
        lists = [([], [])] * nb
        for q in range(nf):
            lists[(q * 3 + 1) % nb] = (lists[(q * 3 + 1) % nb][0] + [q], lists[(q * 3 + 1) % nb][1] + [0x3F800000])
        some(0, nf=nf, nv=nf, nb=nb, palette=palette, faces=[(q, q, q) for q in range(nf)], attributes=list(range(nf)), lists=lists, indexed=1, blend=4, given=())
    for k in range(2):                                        # ... the last bones of the 256
        nb, nf = 256, 4
        lists = [([], [])] * nb
        for q, b in enumerate((255, 248, 250, 3)):
            lists[b] = ([q], [0x3F800000])
        some(0, nf=nf, nv=nf, nb=nb, palette=300, faces=[(q, q, q) for q in range(nf)], attributes=list(range(nf)), lists=lists, indexed=1, blend=4, given=())
    # no face after the last: the room behind each block is all ones, which reads as "not placed" one past the faces' group numbers
    for nf in (8, 3, 5):
        d = {}
        mesh(d, 3, [(0, 1, 2)] * nf, [5] * (nf + 1))
        lists = [([0, 1], [0x3F800000] * 2), ([2], [0x3F800000])]
        inf, bt, wt, m = tables(d, 3, lists)
        x = skin(bones=bones(d, lists), n_bones=2, vertex_most=m, influences=inf, bone_table=bt, weight_table=wt, valid=4)
        # a palette of 300: what lies where one face more would have its bones still fits
        probe(0x490A55, "%x,220,0,12c,0,%x,%x,0,0,%x" % (SKIN, OUT, OUT + 4, OUT + 12), world(ones_behind=1), d, x, {**jump(0x48FC31, sym["c_optimize"])})
    # tables that name a bone the object does not count
    for k in range(6):
        d = {}
        nf, nv = 3, 5
        mesh(d, nv, face_list(nf, nv), [0] * nf)
        lists = influences(nv, 4, 2)
        inf, bt, wt, m = tables(d, nv, lists)
        x = skin(bones=bones(d, lists), n_bones=R.choice([1, 2, 3]), vertex_most=m, influences=inf, bone_table=bt, weight_table=wt, valid=4)
        probe(0x490A55, "%x,220,0,8,0,%x,%x,0,0,%x" % (SKIN, OUT, OUT + 4, OUT + 12), world(), d, x, {**jump(0x48FC31, sym["c_optimize"])})

    for bits in ((0, 31), (32, 63), (64, 95), (96, 127), (128, 159), (160, 191), (192, 223), (224, 255)):
        nb = max(bits) + 1
        lists = [([], [])] * nb
        for q, b in enumerate(bits):
            lists[b] = ([q, 2], [0x3F800000, 0x3F000000])
        lists = list(lists)
        convert(nf=2, nv=4, nb=nb, faces=[(0, 1, 2), (1, 2, 3)], lists=lists, palette=8, attributes=[0, 0], indexed=1)
    for fails in range(1, 17):                                # every allocation refused, with the outputs asked for and not
        for given in ((), ("faces", "vertices")):
            for blend in (2, 4):
                some(0, nf=5, nv=6, nb=4, most=3, palette=12, blend=blend, given=given, indexed=1, w=dict(new_fails_at=fails))
    for at in range(1, 16):                                    # every call that may fail
        for r in (NEG[0], 1):
            some(0, nf=4, nv=5, nb=4, most=3, palette=12, blend=2, indexed=1, w=dict(fail_at=at, fail_with=r), given=R.choice([(), ("faces", "vertices")]))
    for r in (NEG[0], 1):
        for odd in (0, 1):
            for given in ((), ("faces",), ("vertices",)):
                some(0, nf=4, nv=5, nb=3, most=2, palette=8, blend=4, indexed=1, given=given, w=dict(answer=r, odd=odd))
    for options in (1, 0x2000, 0x20000, 0x40000000, 0x80000000, 0x200000, 0xE0FE2000, 0x2001, 0x1000000, 0x10000, 0x1FFFDFFE, 0x1F01DFFE, 0, 0x110, 0x10):
        some(0, options=options, nf=3, indexed=1)
        some(0, options=options, nf=3, n_bones=0)
    for mo in (0, 1, 0x220, 0x221, 0x440, 0xFFFFFFFF):
        for r in (0, 1, NEG[0]):
            some(0, n_bones=0, mesh_options=mo, options=R.choice([0x220, 0, 0x10]), w=dict(answer=r))
    for indexed in (0, 1, 2):
        for mixed in (0, 1, 2):
            for blend in (0, 1, 2, 3, 4, 5, 8):
                some(0, nf=3, nv=6, nb=4, most=R.choice([3, 5, 6]), palette=16, indexed=indexed, mixed=mixed, blend=blend)
    for most in (1, 4, 5, 6, 8, 12):
        for blend in (4, 6, 12, 256):
            some(0, nf=4, nv=4, nb=12, most=most, palette=30, blend=blend, indexed=1, lists=None)
    return P
