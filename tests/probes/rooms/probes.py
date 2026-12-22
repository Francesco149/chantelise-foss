"""rooms' probes: each script on made-up states of its map: who lives, what is broken, the clock, the slot's marks, her place on each side of every limit.
Everything a script calls is a stand-in (system.c) that hashes its arguments and what was written before the call, and may change what the script reads next."""
import math, os, struct

from probelib import *

CALLEES = dict(warp=0x458C70, carry=0x46EA50, drawn=0x477510, chest=0x446DD0, held=0x429DC0, foes=0x44AE80, spawn=0x41DE00, clip=0x46C7D0, event=0x447400,
               effect=0x442580, shake=0x446A90, sound=0x47B710, wraiths=0x451FC0)
WARP, CARRY, DRAWN, CHEST, HELD, FOES, SPAWN, CLIP, EVENT, EFFECT, SHAKE, SOUND, WRAITHS = range(13)
STAIR, HALL, CAVE, SHIP, FOREST2, PIT, FCAVE = 0x44A440, 0x44A7A0, 0x44AB20, 0x44B350, 0x44CB70, 0x44CEB0, 0x44D280
VOLCANO, COLLISEUM, BRIDGE, SPIRAL, WATER, TOMB, TEMPEST = 0x44F1B0, 0x44B020, 0x450A50, 0x450EC0, 0x451D90, 0x452740, 0x4534E0
TICKS, STAGE = 0x9B27398, 0x9B27394
VAR = dict(t=TICKS, stage=STAGE, prompt=0x9B273A4, cleared=0x9DBE614, back=0x9DBE610, m0=0x9DBE6BC, m1=0x9DBE6C0, round=0x9B272BC, in_round=0x9B272B8, over=0x9B273EC,
           practice=0x9B272B0, map=0x9B272DC, slot=0x9B272AC, shown=0x9B27404, shown_at=0x9B27408, door=0x9DBE718, opened=0x9B27418, act=0x9C48ED0, act_for=0x9C48ED4,
           hits=0x9C48EC4, last=0x9DBE688, dead_n=0x5DFCA4, dead=0x5DDC6C, clock=0x9B272B4, wave=0x9C48EDC, sister=0x9C48C18)
REAL = dict(x=0x9C48D90, y=0x9C48D94, z=0x9C48D98, floor=0x9C48C10, sx=0x9C48C1C, sy=0x9C48C20, sz=0x9C48C24)
fl = lambda v: "%x" % struct.unpack("<I", struct.pack("<f", v))[0]


def around(*vs):
    """a limit: the float before, itself, the one after"""
    out = []
    for v in vs:
        n = struct.unpack("<i", struct.pack("<f", v))[0]
        out += [struct.unpack("<f", struct.pack("<i", q))[0] for q in ((n - 1, n, n + 1) if v else (0x80000001 - (1 << 32), 0, 1))]
    return out


def make(build):
    P = Probes(1406)
    R = P.random
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build)
    base = dict(system.pokes)
    for n, va in CALLEES.items():
        base.update(jump(va, system.sym["c_" + n]))
    for e in range(128):
        base[0x580154 + 2848 * e] = "0"
    for o in range(100):
        base[0x9CE37B0 + 668 * o] = "0"
    look = [VAR[n] for n in ("t", "stage", "prompt", "cleared", "back", "m0", "m1", "round", "map", "shown", "shown_at", "opened", "last", "sister")] + [REAL[n] for n in ("x", "z", "sx", "sy", "sz")]
    put(base, FDATA, W(*look, 0))
    first = dict(t=100, stage=0, prompt=9, cleared=0, back=5, m0=0, m1=0, round=3, in_round=0, over=0, practice=0, map=5, slot=0, shown=7, shown_at=9, door=4, opened=0, act=0, act_for=0,
                 hits=0, last=0, dead_n=0, dead=0, clock=0, wave=77, sister=0, x=1.0, y=1.5, z=2.0, floor=1.5, sx=3.0, sy=4.0, sz=5.0)

    def add(va, foes=(), things=(), marks=0x02020202, seen=0, said=0, door_open=0, then=(), ret=(), raw=(), **k):
        """foes [(place, kind, state)], things [(place, kind, broken)]; then {callee: (address, value)} what a call changes, ret {callee: value}; raw {address: dword}"""
        v = {**first, **k}
        d = {H: "0", **base}
        for n, q in v.items():
            d[VAR[n] if n in VAR else REAL[n]] = (i if n in VAR else fl)(q)
        for m in range(4, 9):                                 # the maps about hers: a kind each
            d[0x9C5B01C + 6968 * m] = i(7 * m - 25)
        s = 0x9C3C368 + 17068 * v["slot"]
        for q in range(0, 48, 4):
            d[s + 0x3A70 + q] = d[s + 0x3AD4 + q] = i(marks)
        d[s + 0x37C9], d[s + 0x37FD] = i(seen), i(said)
        d[0x9CE3728 + 668 * v["door"] + 0x264] = i(door_open)
        for p, kind, state in foes:
            d[0x580150 + 2848 * p], d[0x580154 + 2848 * p] = i(kind), i(state)
        for p, kind, broken in things:
            d[0x9CE37B0 + 668 * p], d[0x9CE398C + 668 * p] = i(kind), i(broken)
        for c in range(16):
            at, q = dict(then).get(c, (0, 0))
            d[FS + 8 * c], d[FS + 8 * c + 4], d[FS + 128 + 4 * c] = i(at), i(q), i(dict(ret).get(c, 0x11 * c))
        P.add(va, "-", {**d, **dict(raw)})

    # where she goes: the ways on and back, every script with the values around its own limits
    FOES = [(), ((0, 5, 1),), ((127, 88, 1),), ((3, 88, 2),), ((3, 5, 2), (60, 88, 1)), ((9, 88, 1), (127, 88, 1)), ((2, 5, 3),)]
    AWAY = ((WARP, (REAL["y"], int(fl(-90.0), 16))), (CARRY, (REAL["z"], int(fl(-900.0), 16))))           # she is moved while she goes on: not back as well
    WAYS = dict(cleared=[0, 1, 2], practice=[0, 1, 2], in_round=[0, 1, 2], over=[0, 1], back=[0, 1], map=[5, 6], slot=[0, 1], t=[0, 58, 59, 60, 61, 300], foes=FOES,
                then=[(), ((WARP, (VAR["map"], 7)),), ((CARRY, (VAR["map"], 7)),), ((CHEST, (VAR["cleared"], 1)),), ((CHEST, (TICKS, 3)),), AWAY, AWAY], ret=[(), ((DRAWN, 12),)])
    things = lambda k: [(), ((0, k, 0),), ((99, k, 0),), ((0, k, 1), (99, k, 1)), ((5, k + 1, 0), (6, k - 1, 0)), ((7, k, 1), (8, k, 0), (50, k, 0))]
    slant = lambda f: [(x, q) for x in (-150.0, -26.0, 0.0, 33.25, 80.5, -61.7) for e in [f(x)] for q in around(struct.unpack("<f", struct.pack("<f", e))[0]) + [e - 9, e + 9]]
    ring = lambda cx, cz, r: [(cx + d * math.cos(a), cz + d * math.sin(a)) for d in (0.0, r / 2, r - .01, r + .01, r * 1.3, r * 3) for a in (0.3, 2.0, 3.9, 5.5)] + [(cx + r, cz), (cx, cz - r)]
    MAPS = {
        STAIR: dict(z=around(122.0, -117.0) + [0.0], things=things(3)),
        HALL: dict(z=around(77.0, -25.0) + [0.0, -60.0], y=around(10.0) + [-3.0], things=things(4)),
        CAVE: dict(z=around(115.0, -77.0) + [0.0], dead_n=[0, 1, 1, 1, 2], dead=[2, 3, 3, 3, 4], ret=[((HELD, q),) for q in (0, 1, 1, 1, 2)]),
        FOREST2: dict(z=around(107.0, -112.0) + [0.0], last=[0, 1, 2], then=WAYS["then"] + [((SPAWN, (VAR["cleared"], 2)),)]),
        FCAVE: dict(z=around(256.0, -90.0) + [0.0], act=[15, 16, 16, 17], act_for=[119, 120, 121, 500]),
        VOLCANO: dict(xz=slant(lambda x: (x + 146) * .5 + 240) + [(0.0, q) for q in around(-16.0)], y=around(115.0, 2.0) + [150.0, 1.0], things=things(4)),
        COLLISEUM: dict(y=around(-0.2) + [9.0, -9.0], m0=[0, 599, 600, 601, 7], then=[(), ((FOES_AT, (TICKS, 200)),), ((FOES_AT, (TICKS, 60)),), ((FOES_AT, (0x580154, 1)),)]),
        BRIDGE: dict(z=around(160.0, -251.0) + [0.0], seen=[0, 1], door_open=[0, 1], door=[4, 99], xz=[None] * 3 + ring(0.0, -147.0, 20.0) + ring(0.0, 79.0, 20.0), y=around(6.5) + [9.0, 0.0],
                     m0=[0, 1], m1=[0, 1]),
        SPIRAL: dict(xz=slant(lambda x: -1.3 - (x + 26) * .32) + [(x, z) for z in (-70.0, 0.0, 29.0, 90.25) for e in [-50 - (z - 29) * .58] for x in around(struct.unpack("<f", struct.pack("<f", e))[0]) + [e - 5, e + 5]],
                     y=around(150.0, 5.0) + [170.0, 0.0, 90.0], seen=[0, 1]),
        WATER: dict(x=around(112.0) + [0.0, 130.0], y=around(-22.0) + [0.0, -40.0], m0=[0, 1], t=[0, 58, 59, 60, 119, 120, 121], then=WAYS["then"] + [((WRAITHS, (TICKS, 5)),), ((WRAITHS, (0x580154, 2)),)]),
        TOMB: dict(z=around(116.0, -117.0) + [0.0, 130.0], y=around(0.0) + [30.0, -5.0], back=[0, 0, 1]),
        TEMPEST: dict(z=around(287.0, -230.0) + [0.0]),
    }
    for va, own in MAPS.items():
        sets = {**WAYS, **own}
        for _ in range(420):
            k = {n: R.choice(v) for n, v in sets.items()}
            xz = k.pop("xz", None)
            if xz:
                k["x"], k["z"] = xz
            add(va, **k)
    # each secret alone, on each side of every condition
    for foes in ((), ((1, 5, 1),)):
        for t in (58, 59, 60):
            for th in things(3) + things(4):
                for va in (STAIR, HALL, VOLCANO):
                    add(va, foes=foes, things=th, t=t, y=50.0)
            for n in (0, 1, 2):
                for held in (0, 1, 2):
                    for d in (2, 3, 4):
                        add(CAVE, foes=foes, t=t, dead_n=n, dead=d, ret=((HELD, held),))
    for va, cx, cz, r, ys, more in ((TOMB, 0.0, 106.0, 5.0, around(25.0) + [40.0, -40.0], [dict(hits=h) for h in (0, 1)]),
                                    (TEMPEST, -62.0, 257.0, 8.0, around(87.0) + [99.0, -99.0], [dict(clock=c) for c in (0, 1799, 1800, 1801)])):
        for x, z in ring(cx, cz, r):
            for m in more:
                for b in (0, 1):
                    add(va, x=x, z=z, y=R.choice(ys[2:4]), back=b, t=R.choice([59, 80]), **m)
        for y in ys:
            for t in (58, 59):
                add(va, x=cx + 1, z=cz - 1, y=y, back=0, t=t)
    for x, z in ring(100.0, -302.0, 10.0):
        for y, floor in ((-24.0, -24.0), (-24.0, -23.9), (-24.0, -24.1), (-22.5, -22.5)):
            for m in (0, 1):
                add(WATER, x=x, z=z, y=y, floor=floor, m0=m, t=R.choice([59, 90]))
    for y in around(-23.0) + [float("nan")]:
        for foes in FOES:
            add(WATER, x=101.0, z=-301.0, y=y, floor=y, foes=foes, t=R.choice([59, 130]))
    for cx, cy, cz in ((-0.87, 89.72, 46.72),):
        for _ in range(60):
            a, c, d = R.uniform(0, 6.28), R.uniform(-1, 1), R.choice([0.0, 1.0, 2.9, 2.99, 3.01, 3.1, 5.0])
            q = math.sqrt(1 - c * c)
            add(SPIRAL, x=cx + d * q * math.cos(a), y=cy + d * c, z=cz + d * q * math.sin(a), t=R.choice([58, 59, 200]))
        for d in ((3, 0, 0), (0, 3, 0), (0, 0, 3), (0, 4, 0), (4, 0, 0), (0, 0, 4), (2, 2, 2), (2.5, 2.5, 0), (2.5, 0, 2.5), (0, 2.5, 2.5), (1.5, 1.5, 1.5)):
            for s in (1, -1):
                add(SPIRAL, x=cx + s * d[0], y=cy + s * d[1], z=cz + s * d[2])
    near = struct.unpack("<3f", struct.pack("<3f", cx, cy, cz))
    for x, y in [(2.129908800125122, 89.74339294433594), (2.1299657821655273, 89.73432922363281), (2.129908561706543, 89.74342346191406), (2.1299567222595215, 89.73611450195312), (2.1299078464508057, 89.74351501464844), (2.1299095153808594, 89.74330139160156)]:      # where 0.87f and 0.87 lie on the two sides of the limit
        add(SPIRAL, x=x, y=y, z=near[2])
    for s in (-1, 1):
        for d in (2.9995, 3.0005):
            for n in range(3):
                add(SPIRAL, **{q: near[k] + (s * d if k == n else 0) for k, q in enumerate("xyz")})
    for t in (-1, 0, 1):
        for practice in (0, 1):
            for seen in (0, 1, 2):
                add(SPIRAL, t=t, practice=practice, seen=seen, then=((EVENT, (TICKS, 99)),), y=50.0, foes=R.choice(FOES))
    for cx, cz in ((0.0, -147.0), (0.0, 79.0)):
        for x, z in ring(cx, cz, 20.0):
            for y in (6.4, 6.5, 8.0):
                add(BRIDGE, x=x, z=z, y=y, m0=int(cz > 0), m1=int(cz < 0), t=R.choice([58, 59, 80]), foes=((1, 5, 1),))
    for door_open in (0, 1):
        for cleared in (0, 1, 2):
            for t in (58, 59, 70):
                add(BRIDGE, door_open=door_open, cleared=cleared, t=t, then=R.choice([(), ((SHAKE, (VAR["opened"], 3)),)]))
    for m0, m1, m2 in ((1, 0, 1), (0, 1, 1), (1, 1, 1), (1, 1, 0)):                # only the first two marks count
        add(BRIDGE, m0=m0, m1=m1, y=9.0, x=60.0, z=0.0, raw={0x9DBE6C4: i(m2)})
    for k, (x, y, z) in enumerate(((40.0, 3.0, -30.0), (-55.5, 7.75, 12.25), (17.3, -8.1, 91.7))):                # other places than the game's
        for q in (0, 1):
            t = {0x52A030 + 12 * q + 4 * n: fl(v) for n, v in enumerate((x, y, z))}
            for dx, dz in ((0, 0), (19, 0), (0, 19), (21, 0), (0, 21), (-14, 14), (-14.2, -14.2)):
                add(BRIDGE, x=x + dx, z=z + dz, y=9.0, raw=t)
    for practice in (0, 1):
        add(SPIRAL, x=-50.0, y=0.0, z=29.0, practice=practice)                    # on the line itself
    # the volcano's six vents
    VENT = [struct.unpack("<f", Exe_read(0x529EFC + 16 * k))[0] for k in range(6)]
    for t in (-222, -2, 0, 1, 218, 219, 220, 221, 440, 441):
        for h in VENT:
            add(VOLCANO, t=t, y=h - 9.0, foes=((1, 5, 1),), things=((1, 4, 0),))
    for h in VENT:
        for q in around(h - 8.0, h - 30.0) + [h - 20, h - 31, h - 7, h, h + 5]:
            for t in (0, 220):
                add(VOLCANO, t=t, y=q, foes=((1, 5, 1),), things=((1, 4, 0),))
    # the Lonely Ship
    for stage in (0, 1, 2):
        for t in (-1, 0, 1, 18, 19, 20, 38, 39, 40, 59, 60, 61, 90):
            for z in around(-45.0) + [0.0, -90.0]:
                add(SHIP, stage=stage, t=t, z=z, foes=R.choice(FOES), in_round=R.choice([0, 1, 2]), over=R.choice([0, 1]))
            for foes in FOES[:3]:
                add(SHIP, stage=stage, t=t, foes=foes, in_round=1, ret=((DRAWN, 9),), then=R.choice([(), ((SPAWN, (TICKS, 19)),), ((SPAWN, (TICKS, 61)),)]))
    for act in (15, 16, 17):
        for n in (119, 120, 121):
            for z in around(-166.0) + [-200.0, 0.0]:
                for then in ((), ((CHEST, (STAGE, 1)),)):
                    add(SHIP, act=act, act_for=n, z=z, then=then, t=R.choice([0, 80]))
                    add(FCAVE, act=act, act_for=n, z=z)
    # the forest: the last one and the chest; the pit
    for last in (0, 1):
        for cleared in (0, 1):
            for t in (58, 59, 60):
                for foes in FOES[:3]:
                    add(FOREST2, last=last, cleared=cleared, t=t, foes=foes)
    for t in (-5, 0, 50, 168, 169, 170, 171, 188, 189, 190, 191, 192, 217, 218, 219, 220, 300):
        for said in (0, 1):
            for w in (0, 77, 1000, -3):
                add(PIT, t=t, said=said, wave=w, x=R.uniform(-90, 90), y=R.uniform(-7, 40), z=R.uniform(-70, 90), then=R.choice([(), ((CLIP, (REAL["sy"], 0x40A00000)),), ((EVENT, (0x9C3C368 + 0x37FD, 0)),)]))
    for w in range(0, 157, 6):
        add(PIT, t=20, wave=w, y=-2.0)
    for v in (0.3, -0.3, 0.1, 0.35, -0.01, 0.0, 0.61, -0.72):
        add(PIT, t=200, sy=v, sz=-v)
    for y in around(-8.0) + [-40.0, 3.0]:
        for z in around(-76.0) + [0.0, -90.0]:
            for _ in range(10):
                k = {n: R.choice(v) for n, v in WAYS.items()}
                add(PIT, **{**k, "y": y, "z": z, "t": R.choice([10, 189, 190, 300])})
    # each way on, alone: open or not, in practice or not, with her moved while she goes, with the dword after the round's end set
    for va, k in ((STAIR, dict(z=125.0)), (HALL, dict(z=80.0)), (CAVE, dict(z=117.0)), (FOREST2, dict(z=109.0)), (FCAVE, dict(z=260.0)), (VOLCANO, dict(y=120.0, z=100.0)), (BRIDGE, dict(z=163.0)),
                  (SPIRAL, dict(y=160.0, z=-60.0)), (WATER, dict(x=115.0, y=-30.0)), (TOMB, dict(z=118.0)), (TEMPEST, dict(z=290.0)), (PIT, dict(y=-9.0)), (COLLISEUM, {}), (SHIP, dict(stage=1))):
        for cleared in (0, 1):
            for practice, in_round, over in ((0, 0, 0), (1, 0, 0), (1, 0, 1), (1, 1, 0)):
                for then in ((), AWAY):
                    add(va, **k, cleared=cleared, practice=practice, in_round=in_round, over=over, then=then, raw={0x9B273F0: "1"}, map=R.choice([5, 6]))
    # a place that is no number
    for va in (*MAPS, SHIP, PIT):
        for n in "xyz":
            for practice in (0, 1):
                add(va, **{n: float("nan")}, practice=practice, cleared=R.choice([0, 1]), t=R.choice([0, 80]), act=16, act_for=200)
        add(va, x=float("nan"), y=float("nan"), z=float("nan"), stage=1)
    return P


FOES_AT = 5


def Exe_read(va):
    import checks
    return checks.Exe().read(va, 4)
