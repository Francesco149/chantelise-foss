"""d3dx_mesh's probes: 16-bit meshes of 0 to 50 faces on a made-up device and heap (system.c), each call that may fail failing in turn."""
import os, struct

from probelib import *

SLOT = 17068                                               # a save slot; two of them are ours while a probe runs: everything is put back
INPUT = 0x9C3C370                                          # what a probe starts with: buffers, their memory, the meshes' arrays
HEAP, HEAP_END = 0x9C40620, 0x9C41E20                      # what the stand-ins hand out: new, the buffers' memory, the buffers
MEMORY, OBJECTS = 0x9C41E20, 0x9C43E20
MESH, OTHER = S1, S2
DEVICE, DEVICE2, D3D, OUTER = S3, S3 + 0x20, S3 + 0x40, S3 + 0x60
OUT = S4                                                   # where a result goes
VT_DEVICE, VT_D3D, VT_BUFFER, VT_OUTER = FDATA, FDATA + 0x160, FDATA + 0x180, FDATA + 0x1C0
CACHE = 0x9E9F248                                          # the device asked last, size, restart length
VT16, VT32 = 0x4D6320, 0x4D62B0
ADJACENCY, VREMAP, ATTRIBUTES, FREMAP, TABLE, SHARED, R100 = 1, 2, 4, 8, 0x10, 0x20, 0x80
FIELDS = ("vtable fvf options flags ib_pool vb_pool ib_usage vb_usage d3d device vb stride n_vertices max_vertices vertex_remap ib locked adjacency attributes face_remap "
          "table n_table n_faces max_faces refs outer cache_size cache_restart").split()
CACH = 0x48434143
NEGATIVE, POSITIVE = (0x80004005, 0x8876086C, 0x80000000, 0xFFFFFFFF), (1, 2, 0x7FFFFFFF)


def stride(fvf):
    pos = fvf & 14
    n = 12 if pos == 2 else 16 if pos == 4 else 12 + 4 * (pos // 2 - 2)
    n += 12 * bool(fvf & 0x10) + 4 * sum(bool(fvf & b) for b in (0x20, 0x40, 0x80))
    return n + sum((8, 12, 16, 4)[fvf >> (16 + 2 * q) & 3] for q in range(fvf >> 8 & 15))


def make(build):
    P = Probes(82)
    R, add = P.random, P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build, BUFFER_VT=VT_BUFFER)
    sym = system.sym
    f = lambda n: sym["f_" + n]
    BASE = {**system.imports(GetProcessHeap=0x4D1160, HeapValidate=0x4D115C), **jump(0x494CD2, sym["c_mute"]), H: "0"}
    ALLOC = {**jump(0x4C2132, sym["c_new"]), **jump(0x4C20EC, sym["c_delete"])}
    for vt, slots in ((VT_DEVICE, {0x18: "GetDirect3D", 0x1C: "GetDeviceCaps", 0x5C: "CreateVertexBuffer", 0x60: "CreateIndexBuffer", 0x104: "GetInfo", 0x11C: "DrawIndexedPrimitive",
                                   0x130: "SetVertexShader", 0x14C: "SetStreamSource", 0x154: "SetIndices"}),
                      (VT_D3D, {0x14: "GetAdapterIdentifier"}), (VT_BUFFER, {0x2C: "Lock", 0x30: "Unlock"}), (VT_OUTER, {})):
        BASE.update({vt + o: i(f(n)) for o, n in {**slots, 4: "AddRef", 8: "Release"}.items()})
    for at, vt, refs in ((DEVICE, VT_DEVICE, 40), (DEVICE2, VT_DEVICE, 50), (D3D, VT_D3D, 60), (OUTER, VT_OUTER, 70)):
        BASE.update(mem((at, W(vt, refs, 0, 0, 0))))
    BASE.update(mem((OUT, W(*[0x55555555] * 4))))

    top = [INPUT]

    def fresh():
        top[0] = INPUT

    def room(d, b):
        """bytes into the input → where"""
        at, size = top[0], (len(b) + 31) & ~15
        b += R.randbytes(size - len(b))                    # a copy that goes too far shows
        top[0] += size
        assert top[0] < INPUT + SLOT - 0x20, "input full"
        put(d, at, b)
        return at

    def world(real_heap=False, **k):
        v = dict(count=0, fail_at=0, fail_with=0x80004005, answer=0, odd=0, news=0, new_fails_at=0, heap_top=HEAP, memory_top=MEMORY, object_top=OBJECTS, adapter=3, vendor=0x10DE,
                 chip=0x0150, info_answer=0, info=(CACH, 1, 24, 16), d3d=D3D, asked=0, size=0x91, restart=0x92)
        assert not set(k) - set(v), k
        v.update(k)
        w = [v[n] for n in "count fail_at fail_with answer odd news new_fails_at heap_top memory_top object_top adapter vendor chip info_answer".split()] + list(v["info"]) + [v["d3d"]]
        return {**BASE, **({} if real_heap else ALLOC), **mem((FS, W(*w)), (CACHE, W(v["asked"], v["size"], v["restart"])))}

    words = lambda n: b"".join(struct.pack("<H", R.choice([R.randrange(60), R.getrandbits(16), 0xFFFF])) for q in range(n))
    dwords = lambda n: W(*[R.getrandbits(32) for q in range(n)])

    def buffer(d, b, refs=1):
        m = room(d, b) if b else 0
        return room(d, W(VT_BUFFER, refs, m, len(b), 0))

    def rows(n, attributes=None):
        return b"".join(W(q if attributes is None else attributes[q], R.randrange(9), R.randrange(1, 9), R.randrange(30), R.randrange(30)) for q in range(n))

    def mesh(at=MESH, nf=2, nv=3, fvf=0x112, flags=ATTRIBUTES, room_f=None, room_v=None, table=None, attributes=None, buffers=True, **k):
        """a mesh of nf faces and nv vertices with room for more, its arrays by its flags (table: bytes) → pokes"""
        d, rf, rv = {}, nf if room_f is None else room_f, nv if room_v is None else room_v
        v = dict(vtable=VT16, fvf=fvf, options=0, flags=flags, ib_pool=0x11, vb_pool=0x12, ib_usage=0x13, vb_usage=0x14, d3d=D3D, device=DEVICE, stride=stride(fvf), n_vertices=nv, max_vertices=rv,
                 locked=0, n_faces=nf, max_faces=rf, refs=1, outer=0, cache_size=0x5A5A, cache_restart=0x5B5B)
        v["vb"] = buffer(d, dwords((rv * v["stride"] + 3) // 4)) if buffers else 0
        v["ib"] = buffer(d, words(3 * rf)) if buffers else 0
        v["adjacency"] = room(d, words(3 * rf)) if flags & ADJACENCY and rf else 0
        v["attributes"] = room(d, W(*attributes) if attributes else dwords(rf)) if flags & ATTRIBUTES and rf else 0
        v["face_remap"] = room(d, words(rf)) if flags & FREMAP and rf else 0
        v["vertex_remap"] = room(d, words(rv)) if flags & VREMAP and rv else 0
        if table is None:
            table = rows(R.randrange(1, 4)) if flags & TABLE else b""
        table = table or b""
        v["table"], v["n_table"] = room(d, table) if table else 0, len(table) // 20
        assert not set(k) - set(v), k
        v.update(k)
        return {**d, **mem((at, W(*[v[n] for n in FIELDS])))}

    def probe(va, args, *pokes):
        d = {}
        for p in pokes:
            d.update(p)
        add(va, args, d)
        fresh()

    # ---- small methods ----
    for refs in (1, 2, 0, 7, 0x80000001):
        for outer in (0, OUTER):
            probe(0x483A47, i(MESH), world(), mesh(refs=refs, outer=outer))
            probe(0x489E66, i(MESH), world(), mesh(refs=refs, outer=outer, flags=0x1F))
    for gone in ((), ("d3d",), ("device",), ("vb",), ("ib",), ("d3d", "device", "vb", "ib"), ("adjacency", "attributes", "face_remap", "table", "vertex_remap")):
        for flags in (4, 0x1F):
            probe(0x4839CD, "@%x,-" % MESH, world(), mesh(flags=flags, vtable=0, **{n: 0 for n in gone}))
    for nf, nv in ((0, 1), (7, 9), (0x12345, 0x54321)):
        x = {**mesh(options=0x777), **{MESH + 4 * FIELDS.index("n_faces"): i(nf), MESH + 4 * FIELDS.index("n_vertices"): i(nv)}}
        for va in (0x48396F, 0x483B53, 0x483979, 0x483983): probe(va, i(MESH), x)
    for va in (0x483A63, 0x483B97, 0x483BBD):
        for out in (0, OUT): probe(va, "%x,%x" % (MESH, out), world(), mesh())
    for n in (0, 1, 3, 9):
        for table in (0, AR):
            for count in (0, OUT):
                for has in (0, 1):
                    x = mesh(table=rows(n)) if n else mesh()
                    if not has: x[MESH + 4 * FIELDS.index("table")] = "0"; x[MESH + 4 * FIELDS.index("n_table")] = i(n)
                    probe(0x48398D, "%x,%x,%x" % (MESH, table, count), world(), x, mem((AR, W(*[0x66666666] * 48))))
    for r in (0, 1, 0x8876086C):
        for flags in (0, 0x10, 0x800, 0x2000, 0xFFFFFFFF):
            w = world(answer=r)
            for va in (0x483A8D, 0x48393C): probe(va, "%x,%x,%x" % (MESH, flags, OUT), w, mesh())
            for va in (0x483C50, 0x483C6F): probe(va, "@%x,%x,%x" % (MESH, OUT, flags), w, mesh())
        for va in (0x48392C, 0x48395F): probe(va, i(MESH), world(answer=r), mesh())
    for flags in (0, 0x10, 0x800, 0x810, 0x20, 8, 0x11, 0xFFFFFFEF):
        for mf in (4, 0x14, 0xFF): probe(0x483AB0, "%x,%x,%x" % (MESH, flags, OUT), world(), mesh(flags=mf, table=rows(2)))
    for a in (0, MESH): probe(0x483AE0, i(a), {})
    for bit in [0] + [1 << q for q in range(18)] + [0x30, 0x300, 0x310, 0x230, 0x1FFFF, 0x1000 | 0x440]:
        for fvf in (0x112, 0x2152):
            probe(0x48A95E, "@%x,%x,%x,%x" % (MESH, DEVICE, fvf, bit), world(), mem((MESH, W(*[0x44444444] * 30))))
    for k in range(40):
        probe(0x48A95E, "@%x,%x,%x,%x" % (MESH, R.choice([DEVICE, DEVICE2]), R.choice([2, 0x12, 0x142, 0x10116]), R.getrandbits(17)), world(), mem((MESH, W(*[0x44444444] * 30))))

    # ---- drawing ----
    for k in range(120):
        nf = R.choice([0, 1, 2, 3, 6, 11, 50])
        kinds = R.choice([1, 2, 3])
        ids = [R.randrange(kinds) for q in range(nf)]
        probe(0x487547, "%x,%x" % (MESH, R.randrange(kinds + 1)), world(answer=R.choice([0, 0, 0x80004005])), mesh(nf=nf, nv=R.choice([3, 8]), attributes=ids))
    for ids in ((0, 1, 2), (0, 2, 1), (5, 1, 7), (3, 4, 0), (1,), (0,), (2, 2, 9), (1, 0), (7, 0, 7, 3)):
        for a in range(10): probe(0x487547, "%x,%x" % (MESH, a), world(), mesh(flags=0x14, table=rows(len(ids), ids)))
    for first in (0, 3):                                   # a row without faces; no rows; a row behind the last that would fit
        probe(0x487547, "%x,1" % MESH, world(), mesh(flags=0x14, table=W(0, 0, 3, 0, 5, 1, first, 0, 5, 6)))
        probe(0x487547, "%x,1" % MESH, world(), mesh(flags=0x14, table=rows(3), n_table=first and 1))
        probe(0x487547, "%x,0" % MESH, world(), mesh(flags=0x14, table=rows(3), n_table=0))
    for a in (0, 1): probe(0x487547, "%x,%x" % (MESH, a), world(), mesh(vb=0, attributes=[0, 1]))

    for ids, n, a in (((1, 1), 1, 1), ((1, 1), 2, 1), ((4, 5, 6), 3, 0x9ABCDEF1)):      # its own row is behind the last one, or not the first that fits; nowhere at all
        probe(0x487547, "%x,%x" % (MESH, a), world(), mesh(flags=0x14, table=rows(len(ids), ids), n_table=n))

    # ---- an array of dwords grows ----
    for old in (0, AR):
        for n in (0, 1, 2, 5, 9, 0x40):
            for used in (0, 1, 4):
                for had in (0, 1, 4, 5, 6):
                    if used > had: continue
                    for fails in (0, 1):
                        probe(0x48412B, "%x,%x,%x,%x" % (OUT, n, used, OUT + 4), world(new_fails_at=fails), mem((AR, dwords(12)), (OUT, W(old, had, 0x55555555))))

    # ---- resize ----
    def resize(faces, vertices, w={}, **m):
        probe(0x487AA7, "@%x,%x,%x" % (MESH, faces, vertices), world(**w), mesh(**m))

    sizes = [(0, 0), (1, 3), (2, 3), (3, 5), (12, 9), (50, 50)]
    for a in sizes:
        for bb in sizes:
            for flags in (4, 0x0F, SHARED | 4, 0, 0x8F, 1, 2, 8):
                nf, nv = a
                resize(bb[0], bb[1], dict(asked=R.choice([0, DEVICE, DEVICE2])), nf=nf, nv=nv, flags=flags, fvf=R.choice([2, 0x12, 0x112]) if nv > 20 else R.choice([0x12, 0x112, 0x152]),
                       buffers=nf > 0 or R.random() < .5)
    for a, bb in ((12, 13), (50, 51)): resize(bb, 3, nf=a); resize(1, bb, nv=a, nf=1, fvf=0x12)      # little is cleared behind what is copied
    for k in range(60):                                    # room that is not used
        nf, nv = R.randrange(1, 9), R.randrange(1, 9)
        resize(R.randrange(1, 14), R.randrange(1, 14), {}, nf=nf, nv=nv, room_f=nf + R.randrange(5), room_v=nv + R.randrange(5), flags=R.choice([4, 0xF, 0x24]), fvf=0x12)
    for nf in (0xFFFD, 0xFFFE, 0xFFFF, 0x10000, 0x80000001):
        resize(nf, 3, {}, nf=0, nv=0, flags=0, buffers=False)
        resize(3, nf, {}, nf=0, nv=0, flags=0, buffers=False)
    for fail in (*NEGATIVE, *POSITIVE):
        for at in range(1, 15):
            for odd in (0, 1):
                if fail in POSITIVE and odd: continue
                resize(5, 6, dict(fail_at=at, fail_with=fail, odd=odd), nf=2, nv=3, flags=4, fvf=0x12)
    for at in range(1, 9):                                 # only faces, only vertices
        for odd in (0, 1):
            resize(5, 3, dict(fail_at=at, odd=odd), nf=2, nv=3)
            resize(2, 6, dict(fail_at=at, odd=odd), nf=2, nv=3)
            resize(2, 3, dict(fail_at=at, odd=odd), nf=2, nv=3)
            resize(5, 6, dict(fail_at=at, odd=odd), nf=0, nv=0, buffers=False)
    for at in range(1, 6): resize(5, 6, dict(new_fails_at=at), nf=2, nv=3, flags=0x0F)
    for at in range(1, 4):                                 # each array alone, no memory for it
        for flag in (1, 2, 4, 8): resize(5, 6, dict(new_fails_at=at), nf=2, nv=3, flags=flag)
    for ok in (0, 2, 0x7FFFFFFF):                          # the vertex cache
        for asked in (0, DEVICE, DEVICE2):
            for flags in (4, 4 | R100):
                for vendor in (0x1002, 0x1001, 0x1003, 0x10DE):
                    for chip in (0x5143, 0x5144, 0x5145, 0x5147, 0x5148):
                        if vendor != 0x1002 and R.random() < .7: continue
                        resize(2, 3, dict(answer=ok, asked=asked, vendor=vendor, chip=chip), flags=flags)
        for answer in (0, 1, 2, 0x80004005, 0xFFFFFFFF, 0x7FFFFFFF):
            for info in ((CACH, 1, 24, 16), (CACH, 0, 24, 16), (CACH, 2, 16, 30), (CACH + 1, 1, 24, 16), (0, 0, 0, 0), (0, 1, 5, 6), (0x43414348, 1, 24, 16), (CACH, 0xFFFFFFFF, 0, 1)):
                resize(2, 3, dict(answer=ok, info_answer=answer, info=info, asked=R.choice([0, DEVICE2])), cache_size=R.choice([1, 9]), cache_restart=5)
    for size, restart in ((5, 9), (9, 5), (0, 1)): resize(2, 3, dict(asked=DEVICE, size=size, restart=restart), cache_size=1, cache_restart=7)

    # ---- copies ----
    def both(nf, nv, fa, fb, w={}, ta=None, tb=None):
        a, bb = mesh(MESH, nf=nf, nv=nv, flags=fa, fvf=0x12, table=ta), mesh(OTHER, nf=nf, nv=nv, flags=fb, fvf=0x12, table=tb)
        probe(0x488491, "@%x,%x" % (MESH, OTHER), world(**w), a, bb)

    for nf, nv in ((1, 3), (2, 4), (7, 5), (50, 20)):
        for bit in (0, 1, 2, 4, 8, 0x10, 0x1F, 0x20):
            for fa, fb in ((bit, bit), (bit, 0x1F), (0x1F, bit), (bit, 0)): both(nf, nv, fa, fb)
    for na in (0, 1, 3, 4):
        for nb in (1, 3, 5):
            for fa in (4, 0x14):
                for fails in (0, 1): both(2, 3, fa, 0x14, dict(new_fails_at=fails), ta=rows(na), tb=rows(nb))
    for nv in (0, 3):
        for nf in (0, 2):
            for odd in (0, 2):
                if odd and (nf or nv): continue
                both(nf, nv, 0x1F, 0x1F, dict(odd=odd))
    both(0, 0, 4, 4, dict(odd=2))
    for fail in (0x80004005, 0xFFFFFFFF, 1, 0x7FFFFFFF):
        for at in range(1, 10):
            for odd in (0, 1):
                both(2, 3, 0x14, 0x14, dict(fail_at=at, fail_with=fail, odd=odd))
    for ok in (1, 0x7FFFFFFF):
        for nv in (0, 3): both(2, nv, 4, 4, dict(answer=ok))

    def faces(w={}, nf=2, nv=3, flags=4, to_flags=4, fvf=0x12, table=None):
        a = mesh(MESH, nf=nf, nv=nv, flags=flags, fvf=fvf, table=table)
        bb = mesh(OTHER, nf=0, nv=0, flags=to_flags, fvf=fvf, buffers=False)
        probe(0x48AC87, "@%x,%x" % (MESH, OTHER), world(**w), a, bb)

    for nf, nv in ((1, 3), (2, 4), (7, 5), (50, 20)):
        for flags in (0, 1, 2, 4, 8, 0x10, 0x1F, 0x20, 0x80, 0x3F, 0x9F):
            for to_flags in (4, 0x24, 0xFF): faces(nf=nf, nv=nv, flags=flags, to_flags=to_flags)
    for flags in (4, 0x14):
        for table in (b"", rows(2)): faces(flags=flags, table=table)
    for flags, at in ((0x14, 2), (0x1F, 4), (0x1F, 5)):    # no memory for the vertex remap (nobody looks) or the table; for another array retail writes through 0
        faces(dict(new_fails_at=at), flags=flags, nf=3)
    for fail in (0x80004005, 0xFFFFFFFF, 1, 0x7FFFFFFF):
        for at in range(1, 12):
            for odd in (0, 1): faces(dict(fail_at=at, fail_with=fail, odd=odd), flags=0x14)

    FORMATS = (0x112, 0x12, 2, 0x152, 0x42, 0x116, 0x1118, 0x10112, 0x212, 0xE2)

    def vertices(wanted, w={}, **m):
        x = mesh(MESH, **m)
        to = buffer(x, W(*[0x77777777] * (4 + m.get("nv", 3) * stride(wanted) // 4)))
        probe(0x48BB54, "@%x,%x,%x" % (MESH, wanted, to), world(**w), x)

    for a in FORMATS:
        for bb in FORMATS:
            for nv in (0, 1, 3, 9): vertices(bb, fvf=a, nv=nv)
    vertices(0x112, fvf=0x112, nv=50); vertices(0x12, fvf=0x112, nv=50)
    for fail in (0x80004005, 0xFFFFFFFF, 1, 0x7FFFFFFF):
        for at in range(1, 5):
            for odd in (0, 1):
                for bb in (0x12, 0x112): vertices(bb, dict(fail_at=at, fail_with=fail, odd=odd), fvf=0x112)
    for bb in (0x12, 0x112): vertices(bb, dict(odd=2), fvf=0x112, nv=0)

    # ---- clones, new meshes: all of it ----
    def clone(asked, wanted, w={}, on=DEVICE, **m):
        probe(0x48AABE, "%x,%x,%x,%x,%x" % (MESH, asked, wanted, on, OUT), world(**w), mesh(MESH, **m))

    for bit in [0] + [1 << q for q in range(32)]:
        clone(bit, 0x112); clone(bit | 1, 0x112)
    for bit in range(18):
        for more in (0, 0x1000): clone(more, 0x112, options=1 << bit)
    for fvf in (0, 1, 3, 4, 5, 0x14, 0x114, 0x113, 6, 0xE, 0x100, 0x12, 0x112, 0x152):
        for share in (0, 0x1000):
            for wide in (0, 1): clone(share | wide, fvf, flags=R.choice([4, 0x1F]))
    for device in (DEVICE, DEVICE2):
        for o in (0, 0x1000, 1, 0x1001): clone(o, 0x112, on=device)
    for k in range(60):
        clone(R.choice([0, 0, 1, 0x1000, 0x1001, 0x220, 0x110]), R.choice([0x112, 0x12, 0x152]), nf=R.choice([1, 4, 20]), nv=R.choice([1, 3, 11]), flags=R.choice([4, 0x14, 0x1F, 0x24, 0x84]))
    for nf, nv in ((0x10000, 3), (0xFFFF, 3), (3, 0x10000), (3, 0xFFFF), (0x10001, 0x10001)):
        clone(0, 0x112, n_faces=nf, n_vertices=nv)
        clone(0x1000, 0x112, n_faces=nf, n_vertices=nv)
    for o in (0, 1, 0x1000, 0x1001):
        clone(o, 0x12, dict(new_fails_at=1)); clone(o, 0x112, dict(new_fails_at=1))
        clone(o, 0x112, dict(new_fails_at=3), flags=0x14)
        for fail in (0x80004005, 0xFFFFFFFF, 1, 0x7FFFFFFF):
            for at in range(1, 16):
                if fail != 0x80004005 and at < 9 and R.random() < .6: continue
                for odd in ((0, 1) if fail >> 31 else (0,)): clone(o, 0x112, dict(fail_at=at, fail_with=fail, odd=odd), flags=0x14)
                if not o & 0x1000: clone(o, 0x12, dict(fail_at=at, fail_with=fail), flags=0x14)

    def create(nf, nv, options, fvf, w={}, device=DEVICE, out=OUT):
        probe(0x48C4DD, "%x,%x,%x,%x,%x,%x" % (nf, nv, options, fvf, device, out), world(**w))

    for bit in [0] + [1 << q for q in range(32)]: create(2, 3, bit, 0x112); create(2, 3, bit | 1, 0x112)
    for fvf in (0, 1, 3, 4, 5, 0x14, 0x114, 0x113, 6, 0xE, 0x100, 0x12, 0x112, 0x152):
        for wide in (0, 1): create(2, 3, wide, fvf)
    for wide in (0, 1):
        create(0, 3, wide, 0x112); create(2, 0, wide, 0x112); create(2, 3, wide, 0x112, device=0); create(2, 3, wide, 0x112, out=0); create(1, 1, wide, 2); create(50, 40, wide, 0x112)
        create(2, 3, wide, 0x112, dict(new_fails_at=1))
        for fail in (0x80004005, 0xFFFFFFFF, 1, 0x7FFFFFFF):
            for at in range(1, 7): create(2, 3, wide, 0x112, dict(fail_at=at, fail_with=fail))
    for nf, nv in ((0x10000, 3), (0xFFFF, 3), (3, 0x10000), (3, 0xFFFF), (0x10001, 0x10001), (0xFFFFFFFF, 3)): create(nf, nv, 0, 0x112)
    for wide in (0, 1): create(3, 4, wide, 0x112, dict(real_heap=True))
    return P
