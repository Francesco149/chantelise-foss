"""d3dx_vcache's probes: the leaves on made-up lists and caches, then the order on made-up meshes (strips, fans, grids, closed bodies, islands, degenerate
and open edges, many equal valences), alone and behind its driver. Allocator and strip order: system.c."""
import os, struct

from probelib import *

FREE = 0xFFFF
NONE = 0xFFFFFFFF
# where things go: the lists, the mesh, its ranges, the cache, the arrays of faces
LISTS, MESH, TABLE, CACHE, ODDS = S1, S2, S3, S4, S5
HEAP, ADJ, IDX, PLACE, FACEAT, DADJ = AR, BUF, BUF + 0x180, BUF + 0x300, BUF + 0x400, BUF + 0x500
RECORDS, ENTRIES = AR + 0x400, AR + 0x700                 # the leaves' own

H16 = lambda v: struct.pack("<%dH" % len(v), *[x & 0xFFFF for x in v])
D32 = lambda v: W(*v)


# ---- meshes: a list of faces of three vertex numbers ----
def strip(n):
    return [(i, i + 1, i + 2) if i % 2 == 0 else (i + 1, i, i + 2) for i in range(n)]


def fan(n, closed):
    return [(0, 1 + i, 1 + (i + 1) % n if closed else 2 + i) for i in range(n)]


def grid(w, h, wrap=False):
    at = (lambda x, y: (y % h) * w + x % w) if wrap else (lambda x, y: y * (w + 1) + x)
    out = []
    for y in range(h):
        for x in range(w):
            a, b, c, d = at(x, y), at(x + 1, y), at(x, y + 1), at(x + 1, y + 1)
            out += [(a, b, c), (b, d, c)]
    return out


TETRA = [(0, 1, 2), (0, 3, 1), (1, 3, 2), (2, 3, 0)]
OCTA = [(0, 2, 4), (2, 1, 4), (1, 3, 4), (3, 0, 4), (2, 0, 5), (1, 2, 5), (3, 1, 5), (0, 3, 5)]
ICOSA = [(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11), (1, 5, 9), (5, 11, 4), (11, 10, 2), (10, 7, 6), (7, 1, 8),
         (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9), (4, 9, 5), (2, 4, 11), (6, 2, 10), (8, 6, 7), (9, 8, 1)]
CUBE = [(0, 2, 1), (0, 3, 2), (4, 5, 6), (4, 6, 7), (0, 1, 5), (0, 5, 4), (2, 3, 7), (2, 7, 6), (1, 2, 6), (1, 6, 5), (0, 4, 7), (0, 7, 3)]


def islands(*parts):
    out, base = [], 0
    for p in parts:
        out += [tuple(v + base for v in f) for f in p]
        base += 1 + max(v for f in p for v in f)
    return out


def shape(R, most=60):
    """one mesh of up to `most` faces"""
    k = R.randrange(11)
    if k == 0: f = strip(R.randrange(1, most + 1))
    elif k == 1: f = fan(R.randrange(1, 16), False)
    elif k == 2: f = fan(R.randrange(3, 16), True)
    elif k == 3: f = grid(R.randrange(1, 7), R.randrange(1, 6))
    elif k == 4: f = grid(R.randrange(3, 7), R.randrange(3, 6), True)
    elif k == 5: f = R.choice([TETRA, OCTA, ICOSA, CUBE])
    elif k == 6: f = islands(*[R.choice([strip(R.randrange(1, 8)), TETRA, fan(R.randrange(3, 8), True), grid(2, 2), strip(1)]) for q in range(R.randrange(2, 7))])
    elif k == 7:                                            # a soup: edges that are degenerate, shared by three, or a face's own
        nv, n = R.randrange(2, 12), R.randrange(1, 30)
        f = [tuple(R.randrange(nv) for c in range(3)) for q in range(n)]
    elif k == 8:                                            # a grid with faces gone
        f = [x for x in grid(R.randrange(3, 7), R.randrange(3, 6)) if R.random() < .75] or [(0, 1, 2)]
    elif k == 9: f = strip(R.randrange(1, 5)) if R.random() < .7 else [(0, 0, 1)] + fan(4, True) + [(2, 2, 2)]
    else: f = R.choice([ICOSA + [], grid(5, 5), grid(6, 5, True), grid(10, 3), grid(1, 30)])
    f = list(f)[:most]
    if R.random() < .7: R.shuffle(f)
    if R.random() < .6: f = [x[q:] + x[:q] for x in f for q in [R.randrange(3)]]
    if R.random() < .1: f = [(x[0], x[2], x[1]) if R.random() < .15 else x for x in f]      # turned over: no neighbours
    return f


def adjacency(R, faces, twice=False, holes=0.0):
    """neighbours, symmetric: [face][edge] = face or None. twice: two faces may be neighbours over more than one edge"""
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
                if out[g][j] is None and (twice or (g not in out[f] and (g != f or j == k))):
                    out[f][k], out[g][j] = g, f
                    break
    for f in range(len(faces)):
        for k in range(3):
            g = out[f][k]
            if g is not None and R.random() < holes:
                out[f][k] = None
                for j in range(3):
                    if out[g][j] == f:
                        out[g][j] = None
                        break
    return out


def ranges_of(R, n):
    """(first, count) rows over n faces: one, or several in order with gaps, empty ones, any order"""
    if R.random() < .5:
        return [(0, n)]
    out, at = [], 0
    while at < n and len(out) < 6:
        if R.random() < .2: at += R.randrange(1, 4)
        c = 0 if R.random() < .15 else R.randrange(1, max(2, n // 2 + 1))
        c = max(0, min(c, n - at))
        out.append((min(at, n), c))
        at += c
    if at < n and R.random() < .7: out.append((at, n - at))
    if R.random() < .2: R.shuffle(out)
    return out


def within(adj, ranges):
    """only neighbours of the same range (the driver's work)"""
    owner = {}
    for r, (first, c) in enumerate(ranges):
        for f in range(first, first + c):
            owner[f] = r
    return [[g if g is not None and f in owner and owner.get(g) == owner[f] else None for g in a] for f, a in enumerate(adj)]


# ---- the lists, built as retail builds them (to hand the leaves a state that hangs together) ----
class Lists:
    def __init__(self, adj, first=0):
        self.adj, self.first, n = adj, first, len(adj)
        self.heads, self.rec = [FREE] * 4, [[0, 0, FREE, FREE] for q in range(n)]
        for i in range(n):
            self.rec[i][1] = sum(g is not None for g in adj[i])
            self.link(i)

    def link(self, i):
        v = self.rec[i][1]
        old = self.heads[v]
        self.rec[i][3] = old
        if old != FREE: self.rec[old][2] = i
        self.heads[v] = i
        self.rec[i][2] = FREE

    def unlink(self, i):
        t, v, p, n = self.rec[i]
        if p != FREE:
            self.rec[p][3] = n
            if n != FREE: self.rec[n][2] = p
        else:
            self.heads[v] = n
            if n != FREE: self.rec[n][2] = FREE
        self.rec[i][2] = self.rec[i][3] = FREE

    def take(self, i):
        self.rec[i][0] = 1
        self.unlink(i)
        for g in self.adj[i]:
            if g is not None and not self.rec[g][0]:
                self.unlink(g)
                self.rec[g][1] -= 1
                self.link(g)

    def records(self):
        return b"".join(struct.pack("<BBHH", *r) for r in self.rec)


def words(adj, first=0):
    return H16([FREE if g is None else g + first for a in adj for g in a])


def lists_bytes(mesh=0x11111111, adjacent=ADJ, heads=(FREE,) * 4, faces=RECORDS, first=0, count=0, room=0, order=0, more=0x5555):
    return W(mesh, adjacent) + H16(heads) + W(faces) + H16([first, count, room, more]) + W(0x55555555, order)


def make(build):
    P = Probes(31)
    R, add = P.random, P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build)
    sym = system.sym
    fakes = {**system.pokes, **jump(0x4C2132, sym["c_new"]), **jump(0x4C20EC, sym["c_delete"]), **jump(0x48BFFC, sym["c_strips"])}

    def heap(fail=0, answer=0, fill=0, base=HEAP):
        d = {**fakes, H: "0", FS: i(base), FS + 4: "0", FS + 8: i(fail), FS + 12: i(answer)}
        return {**d, **mem((base, b"\xcc" * fill))}

    def junk(n):
        return bytes(R.randrange(256) for q in range((n + 3) & ~3))

    # ---- find ----
    pool = [0, 1, 2, 0xFFFF, 0x10000, 0x1FFFF, 0x12340001, 0xFFFFFFFF, 0x80000000]
    for k in range(60):
        three = [R.choice(pool[:4] if k % 2 else pool) for q in range(3)]
        v = R.choice(three + pool)
        add(0x48423C, "%x,%x" % (ODDS, v), mem((ODDS, D32(three))))
        add(0x484348, "%x,%x" % (ODDS, v | R.choice([0, 0, 0xABCD0000])), mem((ODDS, H16(three + [R.choice([v, v + 1])]))))

    # ---- the lists' ends ----
    for k in range(20):
        add(0x484D9B, "@%x,%x,%x,%x" % (LISTS, R.getrandbits(32), R.getrandbits(32), R.getrandbits(32)), mem((LISTS, b"\x55" * 36)))
        add(0x484DBE, "@%x,-" % LISTS, {**heap(), **mem((LISTS, lists_bytes(faces=R.choice([0, 0x1234, RECORDS]), order=R.choice([0, 0x5678, ENTRIES]))))})
    for k in range(60):
        heads = [FREE if R.random() < .6 else R.choice([0, 1, 7, 0xFFFE]) for q in range(4)]
        if k < 5: heads = [FREE] * k + [3] + [2] * (3 - k) if k < 4 else [FREE] * 4
        add(0x484DF4, "@%x,-" % LISTS, mem((LISTS, lists_bytes(heads=heads, first=R.choice([0, 1, 100, 0xFFFF, 0xFFF0])))))

    # ---- the cache ----
    cache = lambda at=0, pushed=0, size=0, entries=ENTRIES, z=0x55555555: W(z, at, pushed, size, entries)
    for size in (0, 1, 2, 3, 7, 12, 24, 40):
        for entries in (0, ENTRIES):
            for fail in (0, 1):
                add(0x484EAF, "@%x,-" % CACHE, {**heap(fail=fail, fill=96), **mem((CACHE, cache(5, 9, size, entries)), (ENTRIES, b"\x55" * 96))})
    add(0x484EAF, "@%x,-" % CACHE, {**heap(fail=1), **mem((CACHE, cache(5, 9, 0x80000001, 0)))})          # twice the size wraps: 2 bytes
    for size in (0, 1, 2, 5, 12, 24, 0x101, 0x200):
        for k in range(8):
            entries = [R.choice([FREE, 0, 1, 2, 3, R.randrange(40)]) for q in range(min(size, 0x110))] or [7]
            if size > len(entries): entries += [FREE] * (size - len(entries))
            v = R.choice([entries[0], entries[size - 1] if size else 7, R.choice(entries), 0x999, FREE]) | R.choice([0, 0, 0x30000])
            d = mem((CACHE, cache(size=size)), (AR, H16(entries[:size] + [v])))
            d.update(mem((CACHE, cache(size=size, entries=AR))))
            add(0x484EF7, "@%x,%x" % (CACHE, v), d)
    for size in (1, 2, 3, 12, 24):
        for at in {0, size - 1, size // 2, size, size + 1}:
            for k in range(3):
                v = R.choice([0, 5, FREE, 0x1FFFF, R.getrandbits(32)])
                add(0x484F1F, "@%x,%x" % (CACHE, v), mem((CACHE, cache(at, R.choice([0, 3, NONE]), size)), (ENTRIES, junk(96))))
    for size in (1, 2, 4, 12, 24):
        for k in range(20):
            entries = [R.choice([FREE, 0, 1, 2, 3, 4, 5]) for q in range(size)]
            v = R.choice([0, 1, 2, 3, 4, 5, 6]) | R.choice([0, 0x10000])
            add(0x489939, "@%x,%x,%x" % (CACHE, v, ODDS + 1), mem((CACHE, cache(R.randrange(size), R.randrange(100), size)), (ENTRIES, H16(entries + [9])), (ODDS, b"\x55" * 8)))

    # ---- edges ----
    for e in (0, 1, 2, 3, 4, 5, 0xFFFE, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFD, 0xFFFFFFFE, 0xFFFFFFFF):
        face = R.getrandbits(32)
        add(0x484F45, "%x,%x" % (ODDS + 0x20, ODDS), mem((ODDS, W(face, e)), (ODDS + 0x20, b"\x55" * 8)))
        add(0x484F45, "%x,%x" % (ODDS, ODDS), mem((ODDS, W(face, e, 0x66666666))))
        add(0x484F45, "%x,%x" % (ODDS + 4, ODDS), mem((ODDS, W(face, e, 0x66666666))))
    for k in range(120):
        faces = shape(R, 24)
        adj = adjacency(R, faces, twice=R.random() < .3, holes=R.choice([0, 0, .2]))
        if R.random() < .3:                                 # a neighbour that does not list the face back
            f, q = R.randrange(len(faces)), R.randrange(3)
            adj[f][q] = R.randrange(len(faces))
        f = R.randrange(len(faces))
        e = R.choice([0, 1, 2, 3, R.randrange(3)])
        d = mem((LISTS, lists_bytes(count=len(faces))), (ADJ, words(adj)), (ODDS, W(f | R.choice([0, 0x70000]), e)), (ODDS + 0x20, b"\x55" * 8))
        out = R.choice([ODDS + 0x20] * 6 + [ODDS])
        add(0x484FB0, "%x,%x,%x" % (out, ODDS, LISTS), d)

    # ---- unlink, link, lower ----
    def consistent(n):
        faces = shape(R, n)
        lists = Lists(adjacency(R, faces, holes=R.choice([0, .15, .5])))
        for f in R.sample(range(len(faces)), R.randrange(len(faces))):
            lists.take(f)
        return lists

    def state(lists, first=0, **kw):
        return mem((LISTS, lists_bytes(heads=lists.heads, first=first, count=len(lists.rec), **kw)), (RECORDS, lists.records()))

    def garbage(n, valence=3):
        """records that do not hang together: the order of reads and writes shows"""
        who = lambda: R.choice([FREE, R.randrange(n), R.randrange(n)])
        recs = b"".join(struct.pack("<BBHH", R.randrange(2), R.randrange(valence + 1), who(), who()) for q in range(n))
        return mem((LISTS, lists_bytes(heads=[who() for q in range(4)], count=n)), (RECORDS, recs))

    for k in range(60):
        lists = consistent(20)
        listed = [f for f, r in enumerate(lists.rec) if not r[0]]
        d, f = state(lists), R.choice(listed)
        add(0x4850D3, "@%x,%x" % (LISTS, f | R.choice([0, 0x10000])), d)
        taken = R.choice([f for f, r in enumerate(lists.rec) if r[0]] or listed)
        lists.unlink(taken)
        add(0x485157, "@%x,%x" % (LISTS, taken | R.choice([0, 0x10000])), state(lists))
    for k in range(100):
        n = R.choice([1, 2, 3, 5])
        add(R.choice([0x4850D3, 0x485157]), "@%x,%x" % (LISTS, R.randrange(n)), garbage(n))
    for k in range(20):                                    # a valence above the heads: a byte indexes on into what follows
        n = R.randrange(1, 5)
        recs = b"".join(struct.pack("<BBHH", 0, R.choice([255, 254, 100]), FREE, R.choice([FREE, R.randrange(n)])) for q in range(n))
        d = mem((LISTS, lists_bytes(count=n)), (RECORDS, recs), (LISTS + 0x1F0, junk(32)))
        add(0x4850D3, "@%x,%x" % (LISTS, R.randrange(n)), d)
        add(0x485157, "@%x,%x" % (LISTS, R.randrange(n)), d)
    for k in range(80):
        lists = consistent(20)
        first = R.choice([0, 0, 5, 300, 0xFFF0])
        listed = [f for f, r in enumerate(lists.rec) if not r[0]]
        f = R.choice(listed)
        d = state(lists, first)
        if lists.rec[f][1] == 0: d.update(mem((LISTS + 0x1F0, junk(32))))       # below 0: 255
        add(0x4851A3, "@%x,%x" % (LISTS, ((f + first) & 0xFFFF) | R.choice([0, 0x10000])), d)

    # ---- build ----
    def build_probe(faces, adj, first, count_word, room, want, order=0, existing=False, fail=0, arg_first=None, fakes_on=True):
        n = len(faces)
        d = mem((LISTS, lists_bytes(adjacent=(ADJ - 6 * first) & NONE, heads=[7, 7, 7, 7], faces=RECORDS if existing else 0, room=room, order=order)),
                (ADJ, words(adj, first)))
        if existing: d.update(mem((RECORDS, b"\x55" * (6 * n + 4))))
        if order: d.update(mem((order, b"\x55" * (4 * n + 4))))
        if fakes_on: d.update(heap(fail=fail, fill=min(0x400, ((6 * room + 31) & ~15) + ((4 * room + 31) & ~15) if room < 100 else 0x200)))
        add(0x489B87, "@%x,%x,%x,%x" % (LISTS, first if arg_first is None else arg_first, count_word, want), d)

    for k in range(100):
        faces = shape(R, 24 if k % 3 else 60)
        n = len(faces)
        first = R.choice([0, 0, 1, 7, 100, 0xFFFF - n, 0xFF00])
        adj = adjacency(R, faces, twice=R.random() < .2, holes=R.choice([0, 0, .2, .7]))
        want = R.choice([0, 0, 1, 0x100, 0x101, 0xFF])
        existing = R.random() < .15
        order = ENTRIES - 0x300 if existing and R.random() < .5 else 0
        build_probe(faces, adj, first, n | R.choice([0, 0, 0x50000]), R.choice([n, n, n + 3, n | 0x10000]) & 0xFFFF, want, order, existing,
                    arg_first=first | R.choice([0, 0, 0x20000]))
    for fail in (1, 2):
        for want in (0, 1):
            for n in (1, 5):
                build_probe(strip(n), adjacency(R, strip(n)), 0, n, n, want, fail=fail)
    for want in (0, 1):
        build_probe(strip(3), adjacency(R, strip(3)), 0, 0, 3, want)                       # no face
        build_probe(strip(3), adjacency(R, strip(3)), 9, 0x10000, 3, want)
        build_probe(TETRA, adjacency(R, TETRA), 0, 4, 4, want, fakes_on=False)             # the CRT's own heap
        build_probe(strip(8), adjacency(R, strip(8)), 3, 8, 8, want, fakes_on=False)

    # ---- take ----
    for k in range(120):
        faces = shape(R, 24)
        adj = adjacency(R, faces, holes=R.choice([0, 0, .15, .5]))
        lists = Lists(adj)
        for f in R.sample(range(len(faces)), R.randrange(len(faces))):
            lists.take(f)
        first = R.choice([0, 0, 5, 300, 0xFFFF - len(faces)])
        f = R.choice([f for f, r in enumerate(lists.rec) if not r[0]])
        order = ENTRIES - 0x300 if R.random() < .4 else 0
        d = state(lists, first, adjacent=(ADJ - 6 * first) & NONE, order=order)
        d.update(mem((ADJ, words(adj, first))))
        if order: d.update(mem((order, b"\x55" * (4 * len(faces) + 4))))
        add(0x489C83, "@%x,%x" % (LISTS, (f + first) | R.choice([0, 0x10000])), d)

    # ---- the order ----
    def mesh_bytes(n_faces, n_ranges, restart, size=0, indices=IDX):
        m = [0x55555555] * 28
        m[0x40 // 4], m[0x50 // 4], m[0x54 // 4], m[0x58 // 4], m[0x68 // 4], m[0x6C // 4] = indices, TABLE, n_ranges, n_faces, size, restart & NONE
        return W(*m)

    # behind the last range one that is none of the mesh's: nobody may read it
    rows = lambda rs, n: b"".join(W(k, first, count, 0, 0) for k, (first, count) in enumerate(list(rs) + [(0, n)]))

    def order_probe(faces, rs, cache_size, restart, holes=0.0, fail=0, real=False, n_faces=None, spare=0, twice=False):
        n = len(faces)
        adj = within(adjacency(R, faces, twice=twice, holes=holes), rs)
        room = max([c for f, c in rs], default=0) + spare
        owned = {f for first, c in rs for f in range(first, first + c)}
        place = [R.choice([f, FREE, 0x1234FFFF, R.randrange(n), 0x50000 + f]) if f not in owned else R.getrandbits(32) for f in range(n)]
        d = mem((LISTS, lists_bytes(mesh=MESH, faces=0, room=room, more=0x1111)), (MESH, mesh_bytes(n if n_faces is None else n_faces, len(rs), restart)),
                (TABLE, rows(rs, n)), (ADJ, words(adj)), (IDX, H16([v for f in faces for v in f])), (PLACE, D32(place)), (FACEAT, D32([0x55555555] * n)))
        if not real:
            d.update(heap(fail=fail, fill=((2 * cache_size + 31) & ~15) + ((6 * room + 31) & ~15) + 16))
        add(0x48C0F2, "@%x,%x,%x,%x,%x" % (MESH, LISTS, PLACE, FACEAT, cache_size), d)

    named = [strip(1), strip(2), strip(3), strip(7), strip(24), strip(60), fan(3, True), fan(6, True), fan(12, True), fan(6, False), grid(1, 1), grid(3, 3), grid(5, 5),
             grid(6, 5), grid(1, 30), grid(3, 3, True), grid(5, 4, True), grid(6, 5, True), TETRA, OCTA, ICOSA, CUBE, islands(TETRA, TETRA, TETRA), islands(strip(1), strip(1), strip(1), strip(1)),
             [(0, 0, 1)], [(0, 0, 0)], [(0, 0, 1), (1, 0, 2), (2, 0, 3)]]
    for faces in named:
        for cache_size, restart in ((12, 7), (12, 0), (1, 0), (3, 7), (16, 3), (R.randrange(1, 25), R.randrange(0, 12))):
            order_probe(faces, [(0, len(faces))], cache_size, restart)
    for k in range(450):
        faces = shape(R)
        size = R.randrange(1, 25)
        order_probe(faces, ranges_of(R, len(faces)), size, R.choice([0, 1, 2, 3, size // 2, size, size + 1, 7, NONE, R.randrange(0, 16)]),
                    holes=R.choice([0, 0, 0, .05, .15, .5]), spare=R.choice([0, 0, 2]))
    for k in range(30):
        faces = shape(R, 24)
        order_probe(faces, ranges_of(R, len(faces)), R.choice([4, 12]), 7, real=True)
    # two faces neighbours over more than one edge (the driver never hands that over): lists that count one neighbour twice
    for faces in ([(0, 1, 2), (2, 1, 0)], [(0, 1, 2), (1, 0, 3), (2, 1, 0)], [(0, 1, 2), (0, 2, 1), (0, 1, 2), (0, 2, 1)]):
        for cache_size, restart in ((12, 0), (12, 7), (3, 0)):
            order_probe(faces, [(0, len(faces))], cache_size, restart, twice=True)
    for k in range(60):
        faces = [tuple(R.randrange(4) for c in range(3)) for q in range(R.randrange(2, 16))]
        order_probe(faces, ranges_of(R, len(faces)), R.randrange(1, 17), R.randrange(0, 8), twice=True)
    for fail in (1, 2):
        for rs in ([(0, 8)], [(0, 4), (4, 4)]):
            order_probe(strip(8), rs, 12, 7, fail=fail)
    order_probe(strip(4), [], 12, 7)
    order_probe(strip(4), [(0, 0)], 12, 7)
    order_probe(strip(4), [(0, 4)], 12, 7, n_faces=0)
    order_probe(strip(5), [(1, 3)], 12, 7)

    # ---- the driver ----
    def driver(faces, rs, flags, cache_size, restart, twice=False, holes=0.0, wrong=0.0, bent=0.0, fail=0, answer=0, real=False, permute=True, adjacent=DADJ):
        n = len(faces)
        adj = adjacency(R, faces, twice=twice, holes=holes)
        face_at = list(range(n))
        if permute: R.shuffle(face_at)
        place = [0] * n
        for now, was in enumerate(face_at):
            place[was] = now
        entries = [[NONE if g is None else g for g in a] for a in adj]
        for a in entries:
            for q in range(3):
                if R.random() < wrong: a[q] = R.choice([NONE, R.randrange(n), a[(q + 1) % 3], a[(q + 2) % 3], 0x10000 + R.randrange(n), 0x7FFF0000 | R.randrange(n)])
        corners = [list(faces[face_at[now]]) for now in range(n)]
        for c in corners:
            for q in range(3):
                if R.random() < bent: c[q] = R.choice([R.choice(corners)[R.randrange(3)], 0xFFFF])
        d = mem((MESH, mesh_bytes(n, len(rs), restart, cache_size)), (TABLE, rows(rs, n)), (IDX, H16([v for c in corners for v in c] + [0x7777])), (PLACE, D32(place)),
                (FACEAT, D32(face_at)), (DADJ, D32([x for a in entries for x in a])))
        if not real:
            # ranges inside the mesh only: the made-up ones whose first + count wraps are skipped by the port and run with STRIPS, which allocates
            # nothing by the longest range (the block is 6 bytes a face of the mesh)
            room = max([c for f, c in rs if f + c <= n], default=0)
            d.update(heap(fail=fail, answer=answer, fill=((6 * n + 31) & ~15) + ((2 * (cache_size or 12) + 31) & ~15) + ((6 * room + 31) & ~15) + 16))
        add(0x48CA91, "@%x,%x,%x,%x,%x" % (MESH, flags, PLACE, FACEAT, adjacent), d)

    CACHE_FLAG, STRIPS = 0x04000000, 0x08000000
    for faces in named:
        driver(faces, [(0, len(faces))], CACHE_FLAG, 12, 7)
        driver(faces, [(0, len(faces))], STRIPS, 12, 7, permute=False)
    for k in range(140):
        faces = shape(R, 40)
        rs = ranges_of(R, len(faces))
        size = R.choice([1, 4, 12, 16, 24, R.randrange(1, 25)])
        driver(faces, rs, R.choice([CACHE_FLAG, CACHE_FLAG, 0, 1, 0x20000000 | CACHE_FLAG, 0xF3FFFFFF]), size, R.choice([0, 3, 7, size]),
               twice=R.random() < .3, holes=R.choice([0, 0, .2]), bent=R.choice([0, 0, .05]))
    for k in range(180):                                   # what the adjacency becomes, seen through the strip order's stand-in
        faces = shape(R, 40)
        driver(faces, ranges_of(R, len(faces)), R.choice([STRIPS, STRIPS, STRIPS | 1, 0xFBFFFFFF]), R.choice([0, 12]), 7, twice=R.random() < .6, holes=R.choice([0, .2]),
               wrong=R.choice([0, 0, .1, .4]), bent=R.choice([0, 0, .03, .2]), answer=R.choice([0, 1, 0x80004005, 0x8007000E]))
    for k in range(120):                                   # one neighbour listed twice, the edge it matches first in one row and second in another
        faces = R.choice([strip(R.randrange(2, 9)), fan(R.randrange(3, 9), True), TETRA, OCTA, grid(2, 2)])
        driver(faces, [(0, len(faces))], STRIPS, 12, 7, wrong=R.choice([.15, .3]), permute=k % 2 == 0)
    for first, count in ((5, 0xFFFFFFFE), (1, 0xFFFFFFFF), (8, 0xFFFFFFF8), (3, 0)):    # first + count wraps, or nothing: skipped
        driver(strip(8), [(first, count)], STRIPS, 12, 7)
        driver(strip(8), [(0, 8), (first, count)], STRIPS, 12, 7)
    for k in range(40):                                    # no cache at all (an R100): 12, and strips instead
        faces = shape(R, 24)
        driver(faces, ranges_of(R, len(faces)), R.choice([CACHE_FLAG, CACHE_FLAG | 1, CACHE_FLAG | STRIPS, 0]), 0, 7, answer=R.getrandbits(32))
    for flags in (0, CACHE_FLAG, STRIPS, CACHE_FLAG | STRIPS, NONE):
        for size in (0, 12):
            driver(strip(4), [(0, 4)], flags, size, 7, adjacent=0)
            driver(strip(4), [(0, 4)], flags, size, 7)
    for fail in (1, 2, 3):
        for flags in (CACHE_FLAG, STRIPS):
            driver(strip(8), [(0, 8)], flags, 12, 7, fail=fail, answer=5)
            driver(strip(8), [(0, 3), (3, 5)], flags, 12, 7, fail=fail, answer=5)
    for rs in ([], [(0, 0)], [(2, 0)], [(0, 3)], [(5, 3)], [(0, 8), (2, 3)], [(4, 4), (0, 4)]):
        driver(strip(8), rs, CACHE_FLAG, 12, 7)
        driver(strip(8), rs, STRIPS, 12, 7)
    for k in range(30):                                    # the CRT's own heap: what is freed is compared too
        faces = shape(R, 30)
        driver(faces, ranges_of(R, len(faces)), CACHE_FLAG, R.choice([4, 12]), 7, real=True)
    return P
