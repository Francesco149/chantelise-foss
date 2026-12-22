"""d3dx_adjacency's probes: the dot product, the two hashes' functions and the two methods on made-up meshes of 0 to 60 faces (strips, fans,
grids, closed bodies, islands, soups of edges shared by 3 to 6 faces and more, books of pages at equal and nearly equal angles, turned, double,
degenerate and unused faces) on a made-up vertex and index buffer and heap (system.c), representatives given, null, chained and merged, positions
equal bit for bit, +0 against -0, NaNs that are quiet and that signal, every epsilon (the sort of 0x48a770 is a stand-in, and in some probes
retail's own), each call that may fail failing in turn."""
import math, os, struct

from probelib import *

INPUT = 0x9C3C370                                          # a probe's own: buffers, their memory, arrays; two save slots are ours, put back after
INPUT_END, HEAP, END = 0x9C3EF00, 0x9C3EF00, 0x9C43E00
MESH, OUT = S1, S4
VT_MESH, VT_BUFFER = FDATA, FDATA + 0x180
VT16 = 0x4D6320
FIELDS = ("vtable fvf options flags ib_pool vb_pool ib_usage vb_usage d3d device vb stride n_vertices max_vertices vertex_remap ib locked adjacency attributes face_remap "
          "table n_table n_faces max_faces refs outer cache_size cache_restart").split()
NONE, GONE = 0xFFFF, 0xFFFFFFFF
IB_WRITEONLY = 0x400
NEGATIVE, POSITIVE = (0x80004005, 0x8876086C, 0x80000000, 0xFFFFFFFF), (1, 2, 0x7FFFFFFF)
QNAN, SNAN, NNAN, NSNAN, INF, NINF, MZERO, DENORMAL = 0x7FC00000, 0x7F800001, 0xFFC00000, 0xFF800123, 0x7F800000, 0xFF800000, 0x80000000, 1
ODD_VALUES = (QNAN, SNAN, NNAN, NSNAN, 0x7FC12345, INF, NINF, MZERO, 0, DENORMAL, 0x80000001, 0x7F7FFFFF, 0xFF7FFFFF, 0x3F800000, 0xBF800000, 0x1E3CE508, 0x5F000000)

H16 = lambda v: struct.pack("<%dH" % len(v), *[x & 0xFFFF for x in v])
D32 = lambda v: W(*v)


def bits(x):
    return struct.unpack("<I", struct.pack("<f", x))[0]


def stride_of(fvf):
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
CUBE = [(0, 2, 1), (1, 2, 3), (4, 5, 6), (5, 7, 6), (0, 1, 4), (1, 5, 4), (2, 6, 3), (3, 6, 7), (0, 4, 2), (2, 4, 6), (1, 3, 5), (3, 7, 5)]


def book(k, R):
    """k pages at one edge (0, 1), some turned the other way"""
    return [(0, 1, 2 + q) if R.random() < .5 else (1, 0, 2 + q) for q in range(k)]


def shape(R, most=60):
    k = R.randrange(11)
    if k == 0: f = strip(R.randrange(1, 30))
    elif k == 1: f = fan(R.randrange(3, 16), R.random() < .5)
    elif k == 2: f = grid(R.randrange(1, 6), R.randrange(1, 5))
    elif k == 3: f = islands(*[R.choice([strip(R.randrange(1, 6)), TETRA, fan(R.randrange(3, 7), True), grid(2, 2), strip(1)]) for q in range(R.randrange(2, 5))])
    elif k in (4, 5):                                       # a soup: degenerate faces, edges of many
        nv, n = R.randrange(3, 9), R.randrange(1, most + 1 if k == 5 else 20)
        f = [tuple(R.randrange(nv) for c in range(3)) for q in range(n)]
    elif k == 6: f = book(R.randrange(3, 8), R)
    elif k == 7: f = [(0, 0, 1)] + fan(4, True) + [(2, 2, 2), (1, 2, 1), (3, 4, 4)]
    elif k == 8: f = R.choice([CUBE, TETRA, CUBE + CUBE, TETRA + TETRA + TETRA])
    elif k == 9: f = [x for y in book(R.randrange(3, 6), R) for x in (y, y)]      # every face twice
    else: f = R.choice([grid(5, 5), grid(10, 2), strip(60), fan(48)])
    f = list(f)[:most]
    if R.random() < .6: R.shuffle(f)
    if R.random() < .5: f = [x[q:] + x[:q] for x in f for q in [R.randrange(3)]]
    if R.random() < .3: f = [(x[0], x[2], x[1]) if R.random() < .3 else x for x in f]
    if R.random() < .2: f = [x if R.random() < .85 else R.choice(f) for x in f]
    return f


# ---- positions: three dwords a vertex ----
def positions(R, n, kind=None):
    k = R.randrange(9) if kind is None else kind
    if k == 0:                                              # integers: equal distances, equal normals
        return [tuple(bits(float(R.randrange(0, 4))) for c in range(3)) for q in range(n)]
    if k == 1:                                              # flat: every cosine 1 or -1, give or take the rounding
        return [(bits(R.uniform(-2, 2)), bits(R.uniform(-2, 2)), 0) for q in range(n)]
    if k == 2:                                              # a tilted plane, full mantissas
        a, b = R.uniform(-1, 1), R.uniform(-1, 1)
        return [(bits(x), bits(y), bits(a * x + b * y)) for q in range(n) for x, y in [(R.uniform(-3, 3), R.uniform(-3, 3))]]
    if k in (3, 4):                                         # anywhere
        return [tuple(bits(R.uniform(-5, 5)) for c in range(3)) for q in range(n)]
    if k == 5:                                              # magnitudes far apart
        return [tuple(bits(R.uniform(-1, 1) * 10.0 ** R.choice([-20, -7, -1, 0, 6, 19])) for c in range(3)) for q in range(n)]
    if k == 6:                                              # a few places only: faces without area, equal points
        few = [tuple(bits(R.choice([0.0, 1.0, .5])) for c in range(3)) for q in range(R.randrange(2, 5))]
        return [R.choice(few) for q in range(n)]
    out = [tuple(bits(R.uniform(-2, 2)) for c in range(3)) for q in range(n)]
    for q in range(n):                                      # some odd ones
        if R.random() < (.25 if k == 7 else .06):
            out[q] = tuple(R.choice(ODD_VALUES) if R.random() < .6 else v for v in out[q])
    return out


def pages(R, k):
    """positions for a book: the edge along x, each page's third point by an angle and a length, angles repeating"""
    angles = [R.choice([0, 30, 45, 45.00001, 90, 90, 135, 180, 180, 225, 270, 315, R.uniform(0, 360)]) for q in range(k)]
    out = [(bits(0.0),) * 3, (bits(1.0), 0, 0)]
    for t in angles:
        r, x = R.choice([1.0, 3.0, 0.1, R.uniform(.3, 7)]), R.choice([.5, 0.0, 1.0, R.uniform(-1, 2)])
        out.append((bits(x), bits(r * math.cos(math.radians(t))), bits(r * math.sin(math.radians(t)))))
    return out


def make(build):
    P = Probes(48766)
    R, add = P.random, P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build)
    sym = system.sym
    f = lambda n: sym["f_" + n]
    BASE = {**system.pokes, H: SEED}
    ALLOC = {**jump(0x4C2132, sym["c_new"]), **jump(0x4C20EC, sym["c_delete"])}
    SORT = jump(0x48A770, sym["c_sort"])
    BASE.update(jump(0x483BE3, sym["f_Construct"]))
    BASE.update({VT_BUFFER + 0x2C: i(f("Lock")), VT_BUFFER + 0x30: i(f("Unlock")), VT_MESH + 0x4C: i(f("Convert"))})

    top = [INPUT]

    def fresh():
        top[0] = INPUT

    def room(d, b):
        """bytes into the input → where"""
        at, size = top[0], (len(b) + 15) & ~15
        b += R.randbytes(size - len(b))                    # a copy that goes too far shows
        top[0] += size
        assert top[0] <= INPUT_END, "input full"
        put(d, at, b)
        return at

    # junk of dwords that as indices point at no memory
    junk = lambda n: b"".join(R.randbytes(3) + b"\x3b" for q in range((n + 3) // 4))

    def world(real_heap=False, stand_sort=True, **k):
        v = dict(count=0, fail_at=0, fail_with=0x80004005, answer=0, odd=0, news=0, new_fails_at=0, heap_top=HEAP, convert=0x123, order=0, given=0)
        assert not set(k) - set(v), k
        v.update(k)
        w = [v[n] for n in "count fail_at fail_with answer odd news new_fails_at heap_top convert order given".split()]
        return {**BASE, **({} if real_heap else ALLOC), **(SORT if stand_sort else {}), **mem((FS, W(*w)))}

    def probe(va, args, *pokes):
        d = {}
        for p in pokes:
            d.update(p)
        add(va, args, d)
        fresh()

    def vertex_bytes(pos, stride):
        return b"".join(W(*p) + R.randbytes(stride - 12) for p in pos) + R.randbytes(16)

    def buffer(d, b):
        m = room(d, b)
        return room(d, W(VT_BUFFER, 1, m, len(b), 0))

    def mesh(d, faces, pos, fvf=2, stride=None, table=None, options=0, real=True, unused=(), **k):
        """the mesh object and its two buffers. unused: faces whose first index is 0xffff"""
        stride = stride_of(fvf) if stride is None else stride
        idx = [v for q, x in enumerate(faces) for v in ((NONE,) + tuple(x[1:]) if q in unused else x)]
        v = dict(vtable=VT16 if real else VT_MESH, fvf=fvf, options=options, flags=4, stride=stride, n_vertices=len(pos), n_faces=len(faces), refs=1)
        v["vb"] = buffer(d, vertex_bytes(pos, max(stride, stride_of(fvf))))
        v["ib"] = buffer(d, H16(idx + [0x7777, 0x7777]))
        v["table"], v["n_table"] = (room(d, b"".join(W(q, a, b, R.randrange(9), R.randrange(9)) for q, (a, b) in enumerate(table))), len(table)) if table else (R.getrandbits(32), 0)
        v.update(k)
        d.update(mem((MESH, W(*[v.get(n, 0x5A5A5A5A) for n in FIELDS]))))
        return d

    def nv_of(faces, more=0):
        return max([3] + [v + 1 for x in faces for v in x]) + more

    # ---- the dot product of two faces' normals ----
    def dot(pos, a, stride=12, pokes={}):
        d = dict(pokes)
        v = room(d, vertex_bytes(pos, stride))
        probe(0x486D59, ",".join("%x" % x for x in (*a, v, stride)), world(), d)

    for k in range(500):
        pos = positions(R, 6, R.choice([None, 2, 3, 3, 4, 5]))
        dot(pos, (0, 1, 2, 3, 4, 5), R.choice([12, 12, 16, 24, 32]))
    for k in range(120):                                    # the same face twice, a face and its mirror, shared corners
        pos = positions(R, 4, R.choice([1, 2, 3, 6, 0]))
        dot(pos, R.choice([(0, 1, 2, 0, 1, 2), (0, 1, 2, 1, 2, 0), (0, 1, 2, 2, 1, 0), (0, 1, 2, 1, 0, 3), (0, 0, 1, 0, 1, 2), (0, 1, 2, 3, 3, 3), (1, 1, 1, 0, 1, 2)]))
    for v in ODD_VALUES:                                    # one odd value in each place
        for at in range(6):
            for c in range(3):
                pos = positions(R, 6, 3)
                pos[at] = tuple(v if q == c else x for q, x in enumerate(pos[at]))
                if R.random() < .35: dot(pos, (0, 1, 2, 3, 4, 5))
    for k in range(150):                                    # any corner of the six anywhere, the first too
        pos = positions(R, 8, R.choice([2, 3, 4]))
        dot(pos, R.sample(range(8), 6), R.choice([12, 16]))
    NANS = (QNAN, SNAN, NNAN, NSNAN, 0x7FC12345, 0x7F812345)
    for k in range(400):                                    # two and more NaNs: which one comes through, signalling ones from memory
        pos = positions(R, 6, 3)
        for q in range(R.randrange(2, 7)):
            at, c = R.randrange(6), R.randrange(3)
            pos[at] = tuple(R.choice(NANS + (INF, NINF)) if j == c else x for j, x in enumerate(pos[at]))
        dot(pos, (0, 1, 2, 3, 4, 5))
    for k in range(60):                                     # nearly without area
        base = [bits(R.uniform(-3, 3)) for c in range(3)]
        near = lambda: tuple(x + R.choice([0, 0, 1, -1, 2]) for x in base)
        dot([near(), near(), near(), tuple(base), near(), near()], (0, 1, 2, 3, 4, 5))

    # ---- the edges' hash: removal and the best match ----
    def chains(d, entries, size):
        """entries (v1, v2, v3, face), in chain order → the table"""
        at = [room(d, W(*e, 0x11111111)) for e in entries] if entries else []
        heads = [0] * size
        for q in reversed(range(len(entries))):
            s = entries[q][0] % size
            put(d, at[q] + 16, W(heads[s]))
            heads[s] = at[q]
        return room(d, W(*heads, 0x22222222))

    for k in range(300):
        size = R.choice([1, 1, 2, 3, 7])
        v = lambda: R.randrange(R.choice([2, 3, 6]))
        entries = [(v(), v(), v(), R.randrange(6)) for q in range(R.choice([0, 1, 2, 3, 4, 6, 9]))]
        d = {}
        t = chains(d, entries, size)
        if entries and R.random() < .8:
            e = R.choice(entries)
            ask = [e[0], e[1], e[3]]
            if R.random() < .25:                            # one of the three wrong
                q = R.randrange(3)
                ask[q] += R.choice([size, 1, -1, 0x10000])
        else:
            ask = [v(), v(), R.randrange(6)]
        probe(0x486C2D, "%x,%x,%x,%x,%x" % (ask[0] & GONE, ask[1] & GONE, ask[2] & GONE, t, size), world(), d)
    for k in range(3):                                      # three alike: the first goes
        d = {}
        t = chains(d, [(1, 2, 3, 4), (1, 2, 5, 4), (1, 2, 6, 4)][k:], 2)
        probe(0x486C2D, "1,2,4,%x,2" % t, world(), d)

    def best(pos, entries, ask, size, none=GONE, stride=12):
        d = {}
        v = room(d, vertex_bytes(pos, stride))
        t = chains(d, entries, size)
        probe(0x486C7B, ",".join("%x" % x for x in (*ask, t, size, none, v, stride)), world(), d)

    for k in range(700):
        # the asking face is (v2, v1, v3) = (1, 0, 2); candidates go from v1 = 0 to v2 = 1
        n = R.choice([1, 2, 2, 3, 3, 4, 5, 6])
        if R.random() < .6:
            pos = pages(R, n + 1)
        else:
            pos = positions(R, n + 3, R.choice([1, 2, 3, 6, 0, 7]))
        third = [3 + q for q in range(n)]
        if R.random() < .5: third = [R.choice(third) for q in third]                  # the same third point: the same cosine
        if R.random() < .3: third = [R.choice([2, third[0]]) for q in third]           # the asking face's own
        entries = [(0, 1, t, 10 + q) for q, t in enumerate(third)]
        for q in range(R.choice([0, 0, 1, 2, 3])):          # others in between: another end, another chain
            entries.insert(R.randrange(len(entries) + 1), R.choice([(0, 2, 3, 30), (2, 1, 0, 31), (1, 0, 2, 32), (4, 1, 0, 33), (0, 4, 2, 34)]))
        if R.random() < .06: entries = [e for e in entries if e[:2] != (0, 1)]        # nothing to find
        size = R.choice([1, 1, 2, 4, 5])
        none = R.choice([GONE] * 9 + [10, 11, 0])
        best(pos, entries, (0, 1, 2), size, none, R.choice([12, 12, 12, 24]))
    for k in range(40):                                     # an empty chain
        best(positions(R, 4, 3), [(1, 0, 2, 3)][:k & 1], (R.randrange(3), 1, 2), R.choice([1, 3, 5]))

    # ---- the positions' hash ----
    def insert(pos, vertex, size, chain, faces, lists, count=None, heads=None):
        """chain: (position dwords, vertex) from the head on; faces: indices; lists: {vertex: [corners]}"""
        d = {}
        nv = len(pos)
        v = room(d, vertex_bytes(pos, 12))
        entries = room(d, junk(20 * (len(chain) + 2)))
        slot = sum(pos[vertex]) % (1 << 32) % size
        head = [R.choice([0, 0, entries + 20 * q]) if chain else 0 for q in range(size)]
        nxt = 0
        for q in reversed(range(len(chain))):
            put(d, entries + 20 * q, W(*chain[q][0], chain[q][1], nxt))
            nxt = entries + 20 * q
        head[slot] = nxt
        t = room(d, W(*head, 0x22222222))
        vc, next_corner = [GONE] * nv, [GONE] * (3 * len(faces) + 1)
        for w, cs in lists.items():
            prev = None
            for c in cs:
                if prev is None: vc[w] = c
                else: next_corner[prev] = c
                prev = c
        a, b = room(d, W(*vc)), room(d, W(*next_corner))
        ib = room(d, H16([v for x in faces for v in x] + [0x7777]))
        put(d, OUT, W(len(chain) if count is None else count, 0x33333333))
        probe(0x48B705, ",".join("%x" % x for x in (v + 12 * vertex, vertex, t, entries, size, a, b, ib, OUT, OUT + 4)), world(), d)

    VALUES = [0.0, -0.0, 1.0, 2.0, -1.0, 0.5]
    for k in range(600):
        nv = R.randrange(3, 9)
        few = [tuple(bits(R.choice(VALUES)) for c in range(3)) for q in range(R.randrange(1, 4))]
        few += [(p[1], p[0], p[2]) for p in few[:1]]        # the same sum of dwords, another point
        if R.random() < .3: few += [tuple(R.choice(ODD_VALUES) if R.random() < .4 else x for x in p) for p in few]
        pos = [R.choice(few) for q in range(nv)]
        faces = [tuple(R.randrange(nv) for c in range(3)) for q in range(R.randrange(1, 6))]
        lists = {}
        for c, w in enumerate(w for x in faces for w in x):
            lists.setdefault(w, []).insert(0, c)
        if R.random() < .3: lists = {w: R.sample(c, R.randrange(len(c) + 1)) for w, c in lists.items()}
        chain = []
        for q in range(R.choice([0, 1, 1, 2, 3, 5])):
            w = R.randrange(nv)
            chain.append((pos[w] if R.random() < .7 else R.choice(few), w if R.random() < .9 else 0x10000 + w))
        insert(pos, R.randrange(nv), R.choice([1, 1, 2, 3, 5, 16]), chain, faces, lists)
    # +0 against -0 in each place, the chain the same or not; a face whose corner k is the point, for each k
    for c in range(3):
        for size in (1, 2, 3, 7):
            a = [bits(1.0)] * 3
            a[c] = 0
            b = list(a)
            b[c] = MZERO
            insert([tuple(a), tuple(b), tuple(a)], 1, size, [(tuple(a), 0)], [(0, 2, 2)], {1: []})
    for k in range(3):
        face = tuple(0 if q == k else 1 for q in range(3))
        same = [(bits(2.0),) * 3] * 3
        for size in (1, 4):
            insert(same, 1, size, [(same[0], 0)], [face], {1: [(k + 1) % 3]})
            insert(same, 1, size, [(same[0], 0), (same[0], 2)], [(1, 1, 1), face], {1: [2, 3 + (k + 1) % 3]})
    for v in ODD_VALUES:
        for c in range(3):
            p = tuple(v if q == c else bits(1.0) for q in range(3))
            insert([p, p, p], 1, 1, [(p, 0)], [(2, 2, 2)], {})

    # ---- ConvertPointRepsToAdjacency ----
    def reps_of(R, n, kind=None):
        k = R.randrange(7) if kind is None else kind
        if k <= 1: return None
        if k == 2: return list(range(n))
        if k == 3: return [R.randrange(max(1, n // 2)) for q in range(n)]                         # merged
        if k == 4: return [max(0, q - 1) for q in range(n)]                                        # chained: one step only counts
        if k == 5:
            r = list(range(n))
            for q in range(n):
                if R.random() < .3: r[q] = R.randrange(n)
            return r
        return [R.choice([0, 1, 2]) % n for q in range(n)]                                         # nearly everything one

    def convert(faces, pos, reps=None, adj=True, w={}, **m):
        d = {}
        mesh(d, faces, pos, **m)
        r = room(d, D32(reps)) if reps is not None else 0
        a = room(d, junk(12 * len(faces) + 48)) if adj else 0
        probe(0x48766D, "%x,%x,%x" % (MESH, r, a), world(**w), d)

    def table_of(R, n):
        k = R.randrange(6)
        if k <= 2: return None
        cuts = sorted(R.sample(range(n + 1), min(n + 1, R.randrange(2, 5)))) if n else [0, 0]
        ranges = [(a, b - a) for a, b in zip([0] + cuts, cuts + [n])]
        if k == 4: R.shuffle(ranges)
        if k == 5: ranges = [x for x in ranges if R.random() < .6] or [(0, 0)]                  # faces that no range has
        return ranges

    for k in range(650):
        faces = shape(R)
        nv = nv_of(faces, R.choice([0, 0, 1, 7]))
        pos = positions(R, nv)
        if R.random() < .15: pos = pages(R, nv - 2) if nv >= 5 else pos
        unused = set(q for q in range(len(faces)) if R.random() < .1) if R.random() < .2 else ()
        convert(faces, pos, reps_of(R, nv), table=table_of(R, len(faces)), unused=unused, fvf=R.choice([2, 2, 2, 0x12]) if len(faces) < 30 else 2,
                stride=R.choice([None, None, None, 16]) if len(faces) < 30 else None, w=dict(answer=R.choice([0, 0, 0, 1])))
    for k in range(500):                                    # books: pages share one edge, at equal and nearly equal angles
        n = R.randrange(3, 8)
        faces = book(n, R)
        if R.random() < .5: faces = [x[q:] + x[:q] for x in faces for q in [R.randrange(3)]]
        if R.random() < .3: faces += [R.choice(faces) for q in range(R.randrange(1, 4))]
        pos = pages(R, n)
        if R.random() < .15: pos = [tuple(R.choice(ODD_VALUES) if R.random() < .1 else x for x in p) for p in pos]
        convert(faces, pos, None if R.random() < .8 else [q if R.random() < .85 else R.randrange(2) for q in range(n + 2)])
    for k in range(150):                                    # edges shared by many, few vertices: chains longer than one
        nv = R.choice([3, 4, 5, 6, 9, 12])
        faces = [tuple(R.sample(range(nv), 3)) for q in range(R.choice([2, 4, 8, 16, 40, 60]))]
        convert(faces, positions(R, nv, R.choice([0, 1, 2, 3, 6])), reps_of(R, nv, R.choice([0, 2, 4])))
    # sizes of the table: every number of vertices from 3 on, so every collision pattern of vertices / 3
    for nv in (3, 4, 5, 6, 7, 8, 9, 11, 12, 15, 18, 21, 33, 60, 120):
        for k in range(3):
            faces = [tuple(R.sample(range(min(nv, 12)), 3)) for q in range(12)]
            convert(faces, positions(R, nv, 3))
    for nv in (1, 2, 3):                                    # no edge at all: with fewer than 3 vertices nothing may be divided
        convert([(0, 0, 0)] * 3, positions(R, nv, 3))
        convert([(0, 0, 0), (0, 0, 0)], positions(R, nv, 3), [0] * nv)
    for faces in ([], [(0, 1, 2)], [(0, 1, 2), (2, 1, 0)]):
        for adj in (True, False):
            convert(faces, positions(R, 3, 3), adj=adj)
            convert(faces, positions(R, 3, 3), adj=adj, options=IB_WRITEONLY)
    for bit in [1 << q for q in range(32)] + [GONE & ~IB_WRITEONLY]:
        convert(grid(1, 1), positions(R, 4, 3), options=bit)
    # ranges that overlap: more edges than the mesh has faces for, which is noticed afterwards
    for table in ([(0, 2), (0, 2)], [(0, 2), (1, 1)], [(0, 1), (0, 1), (0, 1)], [(0, 2), (2, 0)], [(0, 3)], [(1, 1), (0, 1)], [(0, 0)], [(2, 0), (0, 2)]):
        for k in range(3):
            faces = R.choice([[(0, 1, 2), (1, 0, 3)], [(0, 1, 2), (0, 1, 3)], [(0, 1, 2), (0, 0, 3)]])
            convert(faces, positions(R, 6, 3), table=table)
    for k in range(20):                                     # a range that reaches behind the faces the mesh says it has
        faces = [(0, 1, 2), (1, 0, 3), (2, 1, 4), (0, 2, 5)]
        convert(faces, positions(R, 6, 3), table=R.choice([[(0, 4)], [(2, 2)], [(0, 2), (2, 2)], [(3, 1), (0, 1)]]), n_faces=R.choice([2, 3]))
    # the representatives lie in the output itself: they are read again after it has been written. Face 1 names its corner at the far end of
    # face 0's first edge by a vertex whose representative the clearing of the output takes away between the match and the look for which edge of
    # face 1 it was: not found, and the word behind the neighbour's three is written
    for shared, other in ((0, 1), (1, 2), (2, 0)):
        for k in range(4):
            n = 4 + k                                        # vertices whose representatives lie before the output
            e = [0, 1, 2]
            aliased, plain = n + 3, 3                        # vertex n + 3's representative is adjacency[3]; vertex 3's is its own
            face1 = [aliased, e[shared], plain]              # the edge from the far end of face 0's edge `shared` back to its beginning
            faces = [(0, 1, 2), tuple(face1[k % 3:] + face1[:k % 3])]
            pos = positions(R, n + 8, 3)
            d = {}
            mesh(d, faces, pos)
            before = list(range(n))
            after = [GONE] * 8
            after[3] = e[other]                              # what stands for it while the edges are gathered
            at = room(d, D32(before + after) + junk(64))
            probe(0x48766D, "%x,%x,%x" % (MESH, at, at + 4 * n), world(), d)
    for fail in (*NEGATIVE, *POSITIVE):
        for at in range(1, 6):
            for odd in (0, 1):
                if odd and fail in POSITIVE: continue
                if fail != 0x80004005 and R.random() < .6: continue
                convert(grid(2, 1), positions(R, 6, 3), w=dict(fail_at=at, fail_with=fail, odd=odd, answer=R.choice([0, 0, 1])))
    for ans in (0, 1, 2, 0x7FFFFFFF):
        convert(grid(2, 1), positions(R, 6, 3), w=dict(answer=ans))
        # a lock that succeeds and leaves no pointer: the indices' where there is no face, the vertices' where no two edges are compared.
        # (With a face, retail reads through the pointer it did not get.)
        for at in (1, 2):
            convert([], positions(R, 3, 3), w=dict(fail_at=at, fail_with=ans, odd=2, answer=ans))
        convert(islands(strip(1), strip(1)), positions(R, 6, 3), w=dict(fail_at=2, fail_with=ans, odd=2, answer=R.choice([0, 1])))
    for at in (1, 2):
        convert(grid(2, 1), positions(R, 6, 3), w=dict(new_fails_at=at))
        convert([], positions(R, 3, 3), w=dict(new_fails_at=at))
    for k in range(3):
        convert(grid(3, 2), positions(R, 12, 3), w=dict(real_heap=True))

    # ---- GenerateAdjacency ----
    def split(faces, pos, share=.3):
        """corners get vertices of their own at the same position"""
        out, new = [], list(pos)
        for x in faces:
            y = []
            for v in x:
                if R.random() < share or len(new) >= 110:
                    y.append(v)
                else:
                    new.append(pos[v])
                    y.append(len(new) - 1)
            out.append(tuple(y))
        return out, new

    def signs(pos, p=.3):
        return [tuple(MZERO if x == 0 and R.random() < p else x for x in q) for q in pos]

    def generate(faces, pos, eps, adj=True, w={}, stand_sort=True, real=None, **m):
        d = {}
        real = R.random() < .5 if real is None else real
        mesh(d, faces, pos, real=real, **m)
        a = room(d, junk(12 * len(faces) + 48)) if adj else 0
        probe(0x48B287, "%x,%x,%x" % (MESH, eps, a), world(stand_sort=stand_sort, **w), d)

    def welded(most=22, kind=None):
        faces = shape(R, most)
        nv = nv_of(faces)
        pos = positions(R, nv, kind)
        if R.random() < .8: faces, pos = split(faces, pos, R.choice([0, 0, .3, .7]))
        if R.random() < .4: pos = signs(pos)
        if R.random() < .15: pos = [R.choice(pos) for q in pos]
        return faces, pos

    # the positions' own places: epsilon 0 and -0
    for k in range(420):
        faces, pos = welded(kind=R.choice([None, 0, 3, 6, 7]))
        generate(faces, pos, R.choice([0, 0, 0, MZERO]), fvf=R.choice([2, 2, 2, 0x12]), stride=R.choice([None] * 6 + [16, 28]),
                 w=dict(answer=R.choice([0, 0, 0, 1]), convert=R.choice([0, 0, 1, 0x8876086C])))
    for nv in (3, 4, 5, 6, 8, 9, 12, 24, 48, 100):
        for k in range(3):
            pos = [tuple(bits(float(R.randrange(3))) for c in range(3)) for q in range(nv)]
            faces = [tuple(R.sample(range(nv), 3)) for q in range(min(20, nv))]
            generate(faces, signs(pos), 0)
    # every epsilon: which way it goes, and with what the sort is called
    EPS = [0, MZERO, DENORMAL, 0x80000001, 0x00800000, bits(1e-6), bits(-1e-6), bits(1.0), bits(-1.0), bits(0.5), INF, NINF, QNAN, SNAN, NNAN, NSNAN, 0x7F7FFFFF, 0xFF7FFFFF]
    for eps in EPS:
        for how in (0, 1, 2, 3):
            faces, pos = split(grid(2, 1), positions(R, 6, 0), .5)
            generate(faces, signs(pos), eps, w=dict(order=how))
        faces, pos = split(TETRA, positions(R, 4, 7), 0)
        generate(faces, pos, eps, w=dict(order=2))
    # the sweep: integers, so that distances and their differences in x equal epsilon exactly
    for k in range(600):
        faces = shape(R, 16)
        nv = nv_of(faces)
        if R.random() < .5:
            pos = [(bits(float(R.randrange(4))), bits(float(R.choice([0, 0, 1, 2]))), bits(float(R.choice([0, 0, 2])))) for q in range(nv)]
            eps = bits(R.choice([1.0, 2.0, 3.0, 1.5, 0.5, -1.0, -2.0, 2.2360680, 1.4142135, 1.4142137]))
        else:
            step = R.choice([1e-3, .1, 1.0])
            pos = [tuple(bits(R.randrange(3) * step + R.uniform(-.3, .3) * step) for c in range(3)) for q in range(nv)]
            eps = bits(R.uniform(.05, 1.5) * step)
        if R.random() < .6: faces, pos = split(faces, pos, R.choice([0, .3, .7]))
        if R.random() < .1: pos = [tuple(R.choice(ODD_VALUES) if R.random() < .1 else x for x in p) for p in pos]
        how = R.choice([2, 2, 2, 3, 0, 1, 4])
        given = 0
        d = {}
        real = R.random() < .5
        mesh(d, faces, pos, real=real, stride=R.choice([None] * 5 + [16]), fvf=R.choice([2, 2, 0x12]))
        if how == 4:
            order = list(range(len(pos)))
            R.shuffle(order)
            given = room(d, W(*order))
        a = room(d, junk(12 * len(faces) + 48))
        probe(0x48B287, "%x,%x,%x" % (MESH, eps, a), world(order=how, given=given, answer=R.choice([0, 0, 1])), d)
    # the sum of the three squares against epsilon's square: a distance on the boundary
    for a, b, c, e in ((3, 4, 0, 5), (1, 2, 2, 3), (2, 3, 6, 7), (0, 0, 1, 1), (1, 4, 8, 9)):
        for perm in ((a, b, c), (c, a, b), (b, c, a)):
            for scale in (1.0, 1 / 3, 0.1, 7.3):
                for d_eps in (-1, 0, 1):
                    pos = [(0, 0, 0), tuple(bits(x * scale) for x in perm), (bits(100.0), bits(100.0), 0)]
                    generate([(0, 2, 2), (1, 2, 2)], pos, bits(e * scale) + d_eps, w=dict(order=R.choice([2, 3])))
    for k in range(200):                                    # … and near it with full mantissas
        a = [R.uniform(-1, 1) for c in range(3)]
        b = [a[c] + R.uniform(-1, 1) for c in range(3)]
        fa, fb = [struct.unpack("<f", struct.pack("<f", x))[0] for x in a], [struct.unpack("<f", struct.pack("<f", x))[0] for x in b]
        dist = math.sqrt(sum((x - y) ** 2 for x, y in zip(fa, fb)))
        pos = [tuple(bits(x) for x in a), tuple(bits(x) for x in b), (bits(100.0), bits(100.0), 0)]
        generate([(0, 2, 2), (1, 2, 2)], pos, bits(dist) + R.choice([-1, 0, 0, 1]), w=dict(order=2))
    # retail's own sort, as it comes
    for k in range(60):
        faces, pos = welded(16, R.choice([0, 3, 2]))
        generate(faces, pos, bits(R.choice([.001, 1.0, 2.0, -1.0])), stand_sort=False)
    # nothing to weld: no vertices, one, two
    for eps in (0, bits(1.0)):
        generate([], [], eps)
        generate([], positions(R, 3, 3), eps)
    for nv in (1, 2):
        for k in range(3):
            generate([(0, 0, 0)] * 2, positions(R, nv, 3)[:nv], bits(1.0), w=dict(order=k))
    for bit in [1 << q for q in range(32)] + [GONE & ~IB_WRITEONLY]:
        faces, pos = split(grid(1, 1), positions(R, 4, 3), .5)
        generate(faces, pos, R.choice([0, bits(.5)]), options=bit)
    for adj in (True, False):
        for options in (0, IB_WRITEONLY):
            for eps in (0, bits(1.0)):
                generate(grid(1, 1), positions(R, 4, 3), eps, adj=adj, options=options)
    for eps in (0, bits(1.0)):
        for fail in (*NEGATIVE, *POSITIVE):
            for at in range(1, 10):
                for odd in (0, 1):
                    if odd and fail in POSITIVE: continue
                    if (fail != 0x80004005 or at > 4) and R.random() < .75: continue
                    faces, pos = split(grid(2, 1), positions(R, 6, 3), .5)
                    generate(faces, pos, eps, w=dict(fail_at=at, fail_with=fail, odd=odd, answer=R.choice([0, 0, 1])))
        for ans in (0, 1, 0x7FFFFFFF):
            faces, pos = split(grid(2, 1), positions(R, 6, 3), .5)
            generate(faces, pos, eps, w=dict(answer=ans))
            # a lock that succeeds and leaves no pointer: with no vertex to read (and no face, for the indices')
            for at in (1, 2):
                generate([], [], eps, w=dict(fail_at=at, fail_with=ans, odd=2))
            generate([], positions(R, 3, 3), eps, w=dict(fail_at=1, fail_with=ans, odd=2))
        for at in range(1, 11):
            for real in (True, False):
                faces, pos = split(grid(2, 1), positions(R, 6, 3), .5)
                generate(faces, pos, eps, real=real, w=dict(new_fails_at=at))
    for k in range(3):
        faces, pos = split(grid(3, 2), positions(R, 12, 3), .5)
        generate(faces, pos, 0, w=dict(real_heap=True))
        generate(faces, pos, bits(1.0), w=dict(real_heap=True), stand_sort=False)
    return P
