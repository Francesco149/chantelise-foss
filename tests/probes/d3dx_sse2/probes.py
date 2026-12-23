"""d3dx_sse2's probes: each routine of the SSE2 set over made-up vectors and matrices. What can show a difference in the last bit: ordinary numbers in
bulk; NaNs with payloads of their own, many of them at once (the order of an instruction's operands); zeros, denormals, infinities; matrices at and off
a multiple of 16 (retail's two paths); out on an input, partly or whole; the constants retail reads, now and then replaced (one read from the wrong
place shows); then the public functions with the table holding the routine."""
import struct

from probelib import *

f32 = lambda x: struct.unpack("<I", struct.pack("<f", x))[0]
ODD = (0, 0x80000000, 1, 0x80000001, 0x007FFFFF, 0x00800000, 0x80800000, 0x3F800000, 0xBF800000, 0x3F7FFFFF, 0x3F800001, 0x34000000, 0x7F7FFFFF, 0xFF7FFFFF,
       0x7F800000, 0xFF800000)
TABLE, STATE = 0x532658, 0x533518
MADE, HALF, THREE = 0x9EA0280, 0x9EA0260, 0x9EA0270

# the constants each family reads: (address, bytes)
SINES_A = [(0x535A00 + 16 * k, 16) for k in range(11)] + [(0x5359E0, 16), (0x5359F0, 16)]
SINES_B = [(0x535AB0 + 16 * k, 16) for k in range(20) if 0x535AB0 + 16 * k <= 0x535BE0]
HERMITE = [(0x535440, 16), (0x535430, 16), (0x535420, 16), (0x535410, 16)]
CATMULL = [(0x535400, 16), (0x5353F0, 16), (0x5353E0, 16), (0x5353D0, 16)]


def make(build):
    P = Probes(83)
    R = P.random

    def nan():
        """a NaN no other has: signalling or quiet, either sign"""
        return R.choice([0x7F800000, 0xFF800000, 0x7FC00000, 0xFFC00000]) | R.randrange(1, 0x3FFFFF)

    def num(kind):
        if kind == "plain": return f32(R.uniform(-4, 4))
        if kind == "mixed":
            x = R.random()
            if x < .06: return nan()
            if x < .2: return R.choice(ODD)
            if x < .3: return R.getrandbits(32)
            if x < .4: return f32(R.uniform(-1, 1) * 10.0 ** R.randrange(-38, 38))
            return f32(R.uniform(-4, 4))
        if kind == "nans": return nan() if R.random() < .6 else f32(R.uniform(-4, 4))
        if kind == "few": return R.choice([0, 0x80000000, 0x3F800000, 0xBF800000, 0x40000000, 0x3F000000])
        if kind == "tiny": return R.choice([0, 1, 0x80000002, f32(R.uniform(-1, 1) * 1e-20), f32(R.uniform(-1, 1) * 1e-38), f32(R.uniform(-1e-7, 1e-7))])
        if kind == "huge": return f32(R.uniform(-1, 1) * 10.0 ** R.randrange(15, 38))
        raise ValueError(kind)

    KINDS = ("plain", "plain", "plain", "mixed", "mixed", "nans", "nans", "few", "tiny", "huge")
    nums = lambda n, kind: [num(kind) for _ in range(n)]

    def poked(constants, pokes, often=.12):
        """now and then, other numbers where retail keeps its constants"""
        if constants and R.random() < often:
            for va, n in R.sample(constants, R.randrange(1, min(4, len(constants) + 1))):
                put(pokes, va, W(*[R.getrandbits(32) if R.random() < .3 else f32(R.uniform(-3, 3)) for _ in range(n // 4)]))
        return pokes

    ARGS = (S2 + 0x40, S3 + 0x40, S4 + 0x40, S5 + 0x40)
    OUT = S1 + 0x40
    OFF = [0] * 6 + [4, 8, 12, 16, 16, 20, 1, 2]           # 16 apart and odd ones too: retail asks the address's low four bits

    def lay(sizes, out, kind=None, alias=.3):
        """→ (pointers of the inputs, out, pokes): each input at its own place, some off a multiple of 16; out apart, or over an input"""
        kind = kind or R.choice(KINDS)
        at, pokes = [], {}
        put(pokes, OUT - 0x20, W(*[0xA5000000 + q for q in range(40)]))
        for k, n in enumerate(sizes):
            p = ARGS[k] + R.choice(OFF)
            put(pokes, p - 16, W(*[0x5A000000 + 64 * k + q for q in range(4)], *nums(n, kind), *[0x5B000000 + q for q in range(8)]))
            at.append(p)
        if len(at) > 1 and R.random() < .04:
            k, j = R.sample(range(len(at)), 2)
            if sizes[k] >= sizes[j]: at[j] = at[k]
        to = OUT + R.choice(OFF)
        if sizes and R.random() < alias:
            k = R.randrange(len(sizes))
            to = at[k] + R.choice([0, 0, 0, 4, -4, 8, -8, 12, 16, -16, 4 * (sizes[k] - 1), -4 * (out - 1), 32, 48, -32])
        return at, to, pokes

    def simple(va, out, sizes, constants=(), n=260, extra=()):
        for _ in range(n):
            at, to, pokes = lay(sizes, out)
            P.add(va, ",".join(i(x) for x in (to, *at, *[e() for e in extra])), poked(list(constants), pokes))

    # ---- through a matrix: (out, v, m) ----
    for va, out, v in ((0x4ABDA0, 4, 2), (0x4AD4D0, 4, 3), (0x4AD590, 4, 4), (0x4ABE40, 2, 2), (0x4AD410, 3, 3), (0x4ABDE0, 2, 2), (0x4ABE80, 3, 3)):
        simple(va, out, (v, 16), n=420)
    # ---- products ----
    for va in (0x4ABF80, 0x4AD800):
        simple(va, 16, (16, 16), n=420)
    for _ in range(260):
        at, _to, pokes = lay((16,), 1)
        P.add(0x4ACC50, i(at[0]), pokes)

    # ---- the inverse: (out, determinant, m) ----
    def singular():
        m = nums(16, "plain")
        how = R.randrange(6)
        r = lambda k: slice(4 * k, 4 * k + 4)
        if how == 0: m[r(1)] = m[r(0)]
        elif how == 1: m[r(3)] = [0] * 4
        elif how == 2: m = [0] * 16
        elif how == 3: m = [f32(x) for x in (1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1)]
        elif how == 4: m = [f32(x * 1e-20) for x in (1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1)]           # det 1e-80: 0 as a float
        else: m = [f32(R.choice((-1, 1)) * 10.0 ** 12) if q % 5 == 0 else 0 for q in range(16)]                       # det 1e48: inf
        return m

    for k in range(700):
        at, to, pokes = lay((16,), 16)
        if k % 5 == 0: put(pokes, at[0], W(*singular()))
        det = R.choice([S5, S5 + 4, 0, 0, at[0] + 4 * R.randrange(16), to + 4 * R.randrange(16)])
        put(pokes, S5, W(0x11111111, 0x22222222))
        P.add(0x4AC280, "%x,%x,%x" % (to, det, at[0]), pokes)

    # ---- quaternions ----
    simple(0x4AD080, 4, (4, 4), [(0x9EA2100, 16), (0x9EA20F0, 16), (0x9EA20E0, 16)], n=420)

    # ---- normalizing ----
    near = [0x34000000, 0x33FFFFFF, 0x34000001, 0x33800000, 0x34800000, 0, 0, 0x80000000, 1, 0xB4000000]        # 2^-23: the square is the floor itself
    for va, n, constants in ((0x4AD650, 3, [(0x9EA2180, 4), (0x9EA2184, 4), (0x9EA2188, 4)]), (0x4AD720, 4, [(0x9EA218C, 4), (0x9EA2190, 4), (0x9EA2194, 4)]),
                             (0x4AC5F0, 4, [(0x5353B0, 16), (0x5353C0, 16)]), (0x4AD110, 4, [(0x535560, 16), (0x535570, 16)])):
        simple(va, n, (n,), constants, n=520)
        for _ in range(120):
            at, to, pokes = lay((n,), n)
            v = [R.choice(near) if R.random() < .7 else 0 for _ in range(n)]
            put(pokes, at[0], W(*v))
            P.add(va, "%x,%x" % (to, at[0]), pokes)
        for k in range(n):                                       # one that is not 0, everywhere in turn
            for x in (0x3F800000, 0xFFC00123, 0x7F800456, 0x7F800000, 0x34000000, 0x33FFFFFF):
                at, to, pokes = lay((n,), n)
                put(pokes, at[0], W(*[x if q == k else 0 for q in range(n)]))
                P.add(va, "%x,%x" % (to, at[0]), pokes)

    # ---- planes ----
    simple(0x4ADB20, 4, (3, 3, 3), [(0x5355C0, 16), (0x5355D0, 16), (0x5355B0, 16)], n=600)
    for k in range(700):
        at, to, pokes = lay((4, 3, 3), 3)
        if k % 6 == 0:                                           # the line along the plane: nothing to divide by
            v = nums(3, "plain")
            put(pokes, at[1], W(*v)); put(pokes, at[2], W(*v))
        elif k % 6 == 1:
            put(pokes, at[0], W(0, 0, R.choice([0, 0x3F800000]), num("plain")))
            put(pokes, at[1], W(f32(1), f32(2), f32(3))); put(pokes, at[2], W(f32(5), f32(7), f32(3)))
        poked([(0x9E9FE80, 4)], pokes, .08)
        P.add(0x4ACB90, "%x,%x,%x,%x" % (to, *at), pokes)

    # ---- four dimensions, splines, barycentric ----
    simple(0x4AD960, 4, (4, 4, 4), [(0x5355A0, 16)], n=420)
    step = lambda: R.choice([0, 0x3F800000, 0x3F000000, f32(R.uniform(0, 1)), f32(R.uniform(0, 1)), f32(R.uniform(-3, 3)), num("mixed"), nan(), 0x80000000, 0x7F800000])
    for va, n, constants in ((0x4AC9F0, 2, HERMITE), (0x4AC890, 3, HERMITE), (0x4AC950, 4, HERMITE), (0x4AC750, 2, CATMULL), (0x4AC690, 3, CATMULL), (0x4AC7E0, 4, CATMULL)):
        simple(va, n, (n, n, n, n), constants, n=360, extra=(step,))
    for va, n in ((0x4ACB30, 2), (0x4ACA80, 3), (0x4ACAE0, 4)):
        simple(va, n, (n, n, n), n=360, extra=(step, step))

    # ---- shadow and reflection ----
    def flat(pokes, p):
        """planes whose normal is 0, or nearly, or one NaN"""
        how = R.randrange(5)
        if how == 0: put(pokes, p, W(0, 0, 0, num("plain")))
        elif how == 1: put(pokes, p, W(1, 0x80000001, 0, num("plain")))                      # squares that underflow to 0
        elif how == 2: put(pokes, p, W(*[nan() if q == R.randrange(3) else 0 for q in range(3)], num("plain")))
        elif how == 3: put(pokes, p, W(*[num("plain") if q == R.randrange(3) else 0 for q in range(3)], num("mixed")))
        else: put(pokes, p, W(f32(1e20), f32(R.uniform(-1, 1)), 0, num("plain")))          # squares that overflow

    for k in range(700):
        at, to, pokes = lay((4, 4), 16)
        if k % 4 == 0: flat(pokes, at[1])
        made = R.choice([0, 1, 2, 3, 3, 0xF0, 0xFD])
        put(pokes, MADE, W(made | 0x33445500))
        put(pokes, HALF, W(*[f32(R.uniform(-1, 1)) for _ in range(4)]))
        put(pokes, THREE, W(*[f32(R.uniform(-4, 4)) for _ in range(4)]))
        poked([(0x535620, 16), (0x5355E0, 16), (0x5355F0, 16), (0x535600, 16), (0x535610, 16), (0x9EA2220, 4), (0x9EA2224, 4)], pokes, .2)
        P.add(0x4ADC10, "%x,%x,%x" % (to, *at), pokes)
    for k in range(600):
        at, to, pokes = lay((4,), 16)
        if k % 4 == 0: flat(pokes, at[0])
        poked([(0x5356A0, 16), (0x535680, 4), (0x535690, 4), (0x535670, 16), (0x535660, 16), (0x535630, 16), (0x535640, 16), (0x535650, 16)], pokes, .2)
        P.add(0x4ADDA0, "%x,%x" % (to, at[0]), pokes)

    # ---- angles ----
    turns = [k * 1.5707963267948966 for k in range(-9, 10)]

    def angle():
        x = R.random()
        if x < .3: return f32(R.uniform(-7, 7))
        if x < .4: return f32(R.choice(turns)) + R.choice([0, 0, 1, -1]) & 0xFFFFFFFF
        if x < .5: return f32(R.uniform(-1e5, 1e5))
        if x < .6: return f32(R.uniform(-1, 1) * 10.0 ** R.randrange(5, 38))                # past 2^23: the rounding by adding it fails
        if x < .7: return R.choice(ODD)
        if x < .8: return nan()
        if x < .9: return R.getrandbits(32)
        return f32(R.uniform(-1e-3, 1e-3))

    for va, constants in ((0x4ADA10, SINES_A + [(0x9EA21D0, 16), (0x9EA21B0, 16), (0x9EA21C0, 16)]), (0x4ADA90, SINES_A + [(0x9EA2210, 16), (0x9EA2200, 16), (0x9EA21F0, 16), (0x9EA21E0, 16)])):
        for k in range(800):
            _at, to, pokes = lay((), 16)
            to = OUT + R.choice([0, 4, 8, 12])
            P.add(va, "%x,%x" % (to, angle()), poked(constants, pokes, .2))
    for k in range(1200):
        _at, to, pokes = lay((), 4)
        P.add(0x4ADFA0, "%x,%x,%x,%x" % (to, angle(), angle(), angle()), poked(SINES_B + [(0x9EA22C0, 4), (0x9EA22B0, 16), (0x9EA22A0, 16)], pokes, .2))

    # ---- the quaternion of a matrix (x87): every branch, ties, out on m ----
    quat = [(0x9EA227C, 4), (0x9EA2280, 4), (0x9EA2284, 4), (0x9EA2288, 4), (0x9EA2290, 4), (0x9EA2294, 4), (0x9EA2298, 4)]
    for k in range(1600):
        at, to, pokes = lay((16,), 4, alias=.4)
        if k % 2 == 0:
            values = R.choice([(-3, -2, -1, 0, 1), (-1, -0.5, 0, 0.5, 1), (-1, -1, -1, 1)])
            for q in range(3):
                put(pokes, at[0] + 20 * q, W(R.choice([f32(R.choice(values))] * 6 + [nan(), R.choice(ODD)])))
        if k % 40 == 0: put(pokes, 0x9EA2270, W(*[R.randrange(3) for _ in range(3)]))
        P.add(0x4ADE80, "%x,%x" % (to, at[0]), poked(quat, pokes, .15))

    # ---- the table's installer ----
    P.add(0x4A48A0, i(S1), put({}, S1, W(*[0xABC000 + q for q in range(58)])))

    # ---- the public functions with the routine in the table: retail jumps through it, the port must too ----
    def public(own, va, slot, out, sizes, extra=(), through=()):
        for _ in range(60):
            at, to, pokes = lay(sizes, out)
            pokes.update({TABLE + 4 * slot: i(own), STATE: "2"})
            P.through(own, va, ",".join(i(x) for x in (to, *at, *[e() for e in extra])), through, pokes)

    public(0x4AD4D0, 0x480049, 1, 4, (3, 16))
    public(0x4ABF80, 0x4806E0, 3, 16, (16, 16))
    public(0x4AD800, 0x4809A9, 4, 16, (16, 16))
    public(0x4AD650, 0x47FDD7, 7, 3, (3,))
    public(0x4ABE80, 0x4800E7, 10, 3, (3, 16))
    public(0x4AD720, 0x48211C, 21, 4, (4,))
    public(0x4ADC10, 0x4817D4, 27, 16, (4, 4))
    public(0x4ADA10, 0x4810C1, 30, 16, (), extra=(angle,))
    public(0x4ADA90, 0x48115D, 31, 16, (), extra=(angle,))
    public(0x4AD410, 0x4800FA, 6, 3, (3, 16), through=(0x4AD410,))     # src/d3dx_core.c, by a gate
    for _ in range(60):
        at, to, pokes = lay((16,), 16)
        det = R.choice([S5, 0])
        pokes.update({TABLE + 4 * 18: i(0x4AC280), STATE: "2", S5: "11111111"})
        P.through(0x4AC280, 0x480BF2, "%x,%x,%x" % (to, det, at[0]), (), pokes)
    return P
