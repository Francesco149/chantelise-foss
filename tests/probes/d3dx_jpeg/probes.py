"""d3dx_jpeg's probes: the reader on any bytes, its error exit and the jump it ends in, every table and pool under it, over a made-up system (system.c).
Every size and count here is a small number of this file's own: nothing is built to the length a probe makes up."""
import os

from probelib import *

CINFO, ERR, SRC, MARK, CTL = S1, S2, S3, S4, S5
MEM, BLOCKS = BUF, AR2                                      # the memory manager, pools
CHUNKS = AR                                                 # what the stand-in heap hands out, 0x100 apart
STACK = BUF + 0x900                                         # where the error exit's jump goes
DATA = S2
ROWPTR, ROW, PIXELS = S5, AR2, AR
NOISE = 0xC7


def make(build):
    P = Probes(114)
    R, add = P.random, P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build)
    at = lambda name: system.sym["c_" + name]
    to = lambda va, name: jump(va, at(name))

    def sy(**f):
        v = {k: 0 for k in range(26)}
        v.update({2: CHUNKS, 18: 1, 19: PIXELS, 20: 8})
        v.update({int(k[1:]): x for k, x in f.items()})
        return {H: SEED, EXIT: "exit", **system.pokes, **{FS + 4 * k: i(x) for k, x in v.items()}}

    def noise(va, n, seed=0):
        """n dwords that show what is written and what is not"""
        return mem((va, W(*(0xA5000000 + (seed << 16) + 0x101 * k + NOISE for k in range(n)))))

    def cinfo(dead=False, **f):
        """the struct at S1 (noise but for the fields given by offset), its error manager at S2"""
        d = noise(CINFO, 106)
        d[CINFO] = i(ERR)
        for k, v in f.items():
            d[CINFO + int(k[1:], 16)] = i(v)
        d.update(noise(ERR, 34, 1))
        d.update(mem((ERR, W(at("die" if dead else "err"), at("emit"), at("say")))))
        return d

    # ---- the error manager, the source ----
    for k in range(3):
        add(0x4a7bf6, i(ERR), {**noise(ERR, 36, k)})
        add(0x4a7be5, i(CINFO), {CINFO: i(ERR), **noise(ERR, 34, k)})
    for data, size in ((0x12345678, 0x40), (0, 0), (DATA, 0xfffffffe), (0xffffffff, 1)):
        for src in (SRC, SRC + 0x14, SRC + 0x100):
            add(0x499e4a, i(CINFO), {CINFO + 0x14: i(src), **noise(src, 9, 2), src + 0x1c: i(data), src + 0x20: i(size)})
    add(0x49a85c, "-")

    # ---- MMX ----
    for edx in (0, 0x800000, 0x7fffff, 0xff7fffff, 0xffffffff, 0x1000000, 0x400000):
        add(0x4b48a6, "-", cpu((1, 0x633, 0x800000, 0x800000, edx)))

    # ---- the heap under the manager ----
    for r in (0, BLOCKS, 0x12345671):
        M = Fakes(malloc=(0x4C22AD, 1), free=(0x4C2140, 1))
        for size in (0, 0x50, 0xffffffff):
            add(0x4b8978, f"{i(CINFO)},{size:x}", M(malloc=r))
        add(0x4bec0b, f"{i(CINFO)},{r:x},50", M(free=r))
    for k in range(4):
        add(0x4b5766, i(CINFO), {**cinfo(o4=0x11111111), **sy(F1=0), **to(0x4b8978, "get_small"), **noise(CHUNKS, 24, k)})
    for dead in (False, True):
        add(0x4b5766, i(CINFO), {**cinfo(dead, o4=0x11111111), **sy(F1=1), **to(0x4b8978, "get_small"), **noise(CHUNKS, 24)})

    # ---- alloc_small ----
    SIZES = (0, 1, 2, 4, 7, 8, 9, 15, 16, 17, 0x18, 0x24, 0x5c, 0x100, 0x3b9ac9e8, 0x3b9ac9ef, 0x3b9ac9f0, 0x3b9ac9f1, 0x3b9ac9f8, 0x3b9aca00, 0x7fffffff, 0xfffffff0, 0xfffffff8, 0xfffffff9, 0xffffffff)
    SLOPS = (0x4d9d28, (1600, 16000, 0, 5000))

    def pool(pool_id, size, blocks, dead=False, slops=SLOPS[1], seed=0, **f):
        """blocks: the list of the pool asked for, as (used, left)"""
        d = {**cinfo(dead, o4=MEM), **sy(**f), **to(0x4b8978, "get_small"), **noise(MEM, 20, 3), **noise(CHUNKS, 32, seed)}
        d.update(mem((SLOPS[0], W(*slops))))
        head = (MEM + 0x30 + 4 * pool_id) & 0xffffffff
        d.update(mem((MEM + 0x30, W(0, 0, 0, 0))))
        for k, (used, left) in enumerate(blocks):
            b = BLOCKS + 0x20 * k
            d.update(mem((b, W(b + 0x20 if k + 1 < len(blocks) else 0, used, left, NOISE))))
        d[head] = i(BLOCKS if blocks else 0)                 # a bad id's "list" lies where retail then looks: it has to be one
        d[MEM + 0x48] = i(0x100)
        add(0x4b4e06, f"{i(CINFO)},{i(pool_id)},{size:x}", d)

    for pid in (0, 1):
        for size in SIZES:
            big = size > 0x3b9ac9f0 - 8
            pool(pid, size, [], dead=big, F1=0)
            pool(pid, size, [], F1=0)
            rounded = (size + 7) & ~7 & 0xffffffff
            for left in (rounded, rounded - 1, rounded + 1, 0x80000000, 0):
                pool(pid, size, [(8, left & 0xffffffff)], F1=0)
            pool(pid, size, [(0, 0), (16, rounded)], F1=0)
            pool(pid, size, [(0, rounded), (16, 0xffffffff)], F1=0)
        for blocks in ([(0, 0)], [(8, 4), (16, 7)], [(8, 4), (16, 4), (0, 0x40)]):
            for size in (8, 0x20, 0x41):
                pool(pid, size, blocks, F1=0)
        # malloc says no: the slop is halved down to 50
        for mask in (1, 2, 3, 7, 0xf, 0x1f, 0x3f, 0x7f, 0xff, 0x1ff, 0x3ff, 0x7ff, 0xffff):
            for blocks in ([], [(0, 0)]):
                pool(pid, 0x18, blocks, F1=mask)
                pool(pid, 0x18, blocks, dead=True, F1=mask)
    # the two tables of slops and their clamp
    for slop in (0, 1, 49, 50, 99, 100, 101, 102, 1600, 0x3b9ac9b8, 0x3b9ac9d0, 0x3b9ac9d8, 0x3b9ac9e8, 0x3b9ac9f0, 0x3b9ac9f1, 0x3b9aca00, 0x7fffffff, 0xffffffff):
        for pid in (0, 1):
            for size in (0x18, 0x20):
                slops = [7, 9, 11, 13]
                slops[pid] = slops[2 + pid] = slop
                for blocks, mask in (([], 0), ([(0, 0)], 0), ([], 1), ([], 0xfffffffe)):
                    pool(pid, size, blocks, slops=slops, F1=mask)
            slops = [1600, 16000, 5000, 6000]
            slops[pid] = slop
            pool(pid, 0x10, [], slops=slops, F1=3, dead=True)
    for pid in (-1, 2, 3, -0x80000000, 0x100):
        for dead in (False, True):
            for blocks in ([], [(0, 0x40)]):
                pool(pid, 0x10, blocks, dead=dead, F1=0)
    pool(0, 0x10, [], F1=0xffffffff, dead=False)

    # ---- the pools back ----
    ARRAYS = AR2 + 0x100

    def lists(pool_id, small, large, sarrays, barrays, dead=False, **f):
        """small / large: (used, left) of the chain of the pool asked for and of the other; sarrays: open flags"""
        d = {**cinfo(dead, o4=MEM), **sy(**{"F3": MEM, **f}), **to(0x4bec0b, "free_small"), **noise(MEM, 20, 3)}
        for base, chains, where in ((BLOCKS, small, 0x30), (BLOCKS + 0x80, large, 0x38)):
            for p, chain in enumerate(chains):
                for k, (used, left) in enumerate(chain):
                    b = base + 0x40 * p + 0x10 * k
                    d.update(mem((b, W(b + 0x10 if k + 1 < len(chain) else 0, used, left, NOISE))))
                d[MEM + where + 4 * p] = i(base + 0x40 * p if chain else 0)
        for n, flags in enumerate((sarrays, barrays)):
            base = ARRAYS + 0x80 * n
            for k, open_ in enumerate(flags):
                b = base + 0x38 * k
                d.update(noise(b, 14, 4 + k))
                d[b + 0x20] = i(0x00005a5a | open_ << 16 | 0x77000000)
                d[b + 0x24] = i(b + 0x38 if k + 1 < len(flags) else 0)
                d[b + 0x30] = i(at("close"))
            d[MEM + 0x40 + 4 * n] = i(base if flags else 0)
        d[MEM + 0x48] = i(0x10000)
        if pool_id == -1:
            d[MEM + 0x2c] = "0"
        add(0x4b5655, f"{i(CINFO)},{i(pool_id)}", d)

    CHAINS = ([], [(8, 16)], [(8, 16), (0, 0), (0x100, 0x200)])
    ARR = ([], [1], [0], [1, 0], [0, 1], [1, 2])
    for pid in (0, 1):
        for a in CHAINS:
            for b in CHAINS:
                small, large = [a, [(1, 2)]], [b, [(3, 4)]]
                if pid:
                    small, large = small[::-1], large[::-1]
                lists(pid, small, large, R.choice(ARR), R.choice(ARR))
        for s in ARR:
            lists(pid, [[(1, 1)], [(2, 2)]], [[], []], s, ARR[-1 - ARR.index(s)])
    for pid in (-1, 2, -0x80000000):
        for dead in (False, True):
            lists(pid, [[(1, 1)], [(2, 2)]], [[(3, 3)], [(4, 4)]], [], [], dead=dead)
    for k in range(4):
        d = {**cinfo(o4=MEM + 0x10 * k), **sy(F3=MEM), **to(0x4b5655, "pool"), **to(0x4bec0b, "free_small"), **noise(MEM, 24, k)}
        add(0x4b5736, i(CINFO), d)
    for m in (0, MEM, MEM + 8):
        for state in (0, 0xc8, 0xffffffff):
            add(0x4b583c, i(CINFO), {**cinfo(o4=m, o10=state), **sy(), **noise(MEM, 16), **({m + 0x28: i(at("self"))} if m else {})})
            add(0x4a5ef4, i(CINFO), {**cinfo(o4=m, o10=state), **sy(), **to(0x4b583c, "destroy")})

    # ---- the tables' making and resetting ----
    for k in range(3):
        d = {**cinfo(o4=MEM, o18c=0x55, o190=0x66), **sy(F4=CTL if k < 2 else CTL + 0x20), **mem((MEM, W(at("alloc")))), **noise(CTL, 16, k)}
        add(0x4b4db0, i(CINFO), d)
        d = {**cinfo(o4=MEM, o18c=0x55, o190=0x66), **sy(F4=MARK if k < 2 else MARK + 0x20), **mem((MEM, W(at("alloc")))), **noise(MARK, 32, k), **to(0x4a7a3e, "marker_reset")}
        add(0x4a7a68, i(CINFO), d)
        add(0x4a7a3e, i(CINFO), {**cinfo(o190=MARK + 4 * k), **noise(MARK, 32, k)})
        d = {**cinfo(o18c=CTL + 4 * k, o190=MARK), **sy(), **noise(CTL, 12, k), **mem((MARK, W(at("reset_marker"))))}
        d[ERR + 0x10] = i(at("reset_err"))
        add(0x4b4d68, i(CINFO), d)

    # ---- jpeg_CreateDecompress ----
    def create(version, size, dead=False, mmx_byte=2, mmx=1):
        d = {**cinfo(dead), **sy(F14=mmx), **to(0x4b5766, "mem"), **to(0x4a7a68, "whole"), **to(0x4b4db0, "whole"), **to(0x4b48a6, "probe_mmx")}
        d[0x5356e0] = i(0x31323300 | mmx_byte)
        add(0x4a5e34, f"{i(CINFO)},{i(version)},{size:x}", d)

    for version in (0x3d, 0x3c, 0x3e, 0, -1, 0x13d):
        for size in (0x1a8, 0x1a4, 0x1ac, 0, 0x101a8):
            create(version, size)
            if version != 0x3d or size != 0x1a8:
                create(version, size, dead=True)
    for byte in (0, 1, 2, 3, 0xff):
        for mmx in (0, 1, 0x80):
            create(0x3d, 0x1a8, mmx_byte=byte, mmx=mmx)

    # ---- consume_input, read_header ----
    STATES = (0, 1, 0x64, 0xc7, 0xc8, 0xc9, 0xca, 0xcb, 0xcc, 0xcd, 0xce, 0xcf, 0xd0, 0xd1, 0xd2, 0xd3, 0x100, 0xc8 + 0x100, 0x80000000, 0xffffffff, 0x7fffffff)

    def consumer(state):
        d = {**cinfo(o10=state, o14=SRC, o18c=CTL), **noise(SRC, 8, 2), **noise(CTL, 8, 3)}
        d[SRC + 8] = i(at("init_src"))
        d.update(mem((CTL, W(at("consume"), at("reset_ic")))))
        return d

    for state in STATES:
        for got in (0, 1, 2, 3):
            add(0x4a606c, i(CINFO), {**consumer(state), **sy(F15=got), **to(0x4a5ef9, "parms")})
        for got in (0, 1, 2, 3, 0x101, 0x102):
            for need in (0, 1, 0x100, 0x101):
                if state in (0xc8, 0xc9, 0xca) or (got + need) % 3 == 0:
                    add(0x4a61ad, f"{i(CINFO)},{need:x}", {**cinfo(o10=state), **sy(F15=got), **to(0x4a606c, "consume"), **to(0x4b581a, "abort")})
    for got in (2,):
        add(0x4a61ad, f"{i(CINFO)},1", {**cinfo(True, o10=0xc8), **sy(F15=got), **to(0x4a606c, "consume"), **to(0x4b581a, "abort")})
    add(0x4a606c, i(CINFO), {**consumer(0x10), **{ERR: i(at("die"))}, **sy(), **to(0x4a5ef9, "parms")})

    # ---- first_marker ----
    BYTES = S4

    def first(data, left, fails=0, refill=(0, 2), dead=False, at_=CINFO, **f):
        d = {**sy(F22=fails, F23=BYTES + 0x20 + refill[0], F24=refill[1], **f), **noise(SRC, 9, 2), **noise(ERR, 34, 1)}
        d.update(noise(at_, 106))
        d.update(mem((ERR, W(at("die" if dead else "err"), at("emit"), at("say")))))
        d.update({at_: i(ERR), at_ + 0x14: i(SRC), at_ + 0x178: "999"})
        d.update(mem((BYTES, bytes(data).ljust(0x20, b"\x11")), (BYTES + 0x20, bytes([0xff, 0xd8, 0x12, 0xff, 0xd8, 0x34, 0x56, 0x78]))))
        d.update(mem((SRC, W(BYTES, left))))
        d[SRC + 0x0c] = i(at("fill"))
        add(0x4a764d, i(at_), d)

    for data in ((0xff, 0xd8), (0xff, 0xd9), (0xfe, 0xd8), (0, 0), (0x42, 0x4d), (0xd8, 0xff), (0xff, 0xff), (0x7f, 0xd8), (0xff, 0x58)):
        for left in (0, 1, 2, 3, 100, 0x80000000, 0xffffffff):
            first(data, left, refill=(R.choice([0, 1, 3]), R.choice([0, 1, 2, 9])))
    for left in (0, 1, 2):
        for fails in (1, 2, 3):
            for refill in ((0, 1), (0, 2), (1, 1), (3, 0), (0, 0)):
                first((0xff, 0xd8), left, fails=fails, refill=refill)
                first((0, 0xd8), left, fails=fails, refill=refill, dead=True)

    ODD = AR + 0x100                                        # a cinfo whose address has bit 8: the BOOL lies over it
    assert ODD & 0x100
    for data, left, fails in (((0xff, 0xd8), 5, 0), ((0xff, 0xd8), 0, 1), ((0xff, 0xd8), 1, 1), ((0xff, 0xd8), 1, 0)):
        first(data, left, fails=fails, at_=ODD)

    # ---- read_markers ----
    STUBS = {**to(0x4a764d, "first"), **to(0x4a7576, "next"), **to(0x4a648c, "sof"), **to(0x4a6f46, "dht"), **to(0x4a71da, "dqt"), **to(0x4a6def, "dac"),
             **to(0x4a63fe, "soi"), **to(0x4a6787, "sos"), **to(0x4a74da, "skip"), **to(0x4a7403, "dri")}

    def markers(unread, after=(), saw_soi=1, refuse=0, dead=False):
        d = {**cinfo(dead, o178=unread, o190=MARK), **sy(F11=len(after), F12=refuse), **STUBS, **noise(MARK, 23, 5)}
        d[MARK + 0x50] = i(0x44440000 | saw_soi | 0x100 * (saw_soi ^ 1))
        d[MARK + 0x0c] = i(at("com"))
        for k in range(16):
            d[MARK + 0x10 + 4 * k] = i(at("app") if k % 2 == 0 else at("com"))
        d.update(mem((FDATA, W(*after, 0))))
        add(0x4a76e4, i(CINFO), d)

    for m in list(range(0, 0x103)) + [0x1c0, 0x1d8, 0x2e0, 0x80000000, 0x800000c0, 0xffffffff, 0xffffff00, 0x7fffffff]:
        markers(m)
        if 0xbe <= m <= 0x100 or m < 3:
            markers(m, after=(0xfe,), refuse=1)
            markers(m, after=(0xd9,))
            markers(m, after=(0xd0, 0xda))
    for soi in (0, 1):
        for after in ((), (0xd8, 0xd9), (0xc4, 0xdb, 0xc0, 0xda), (0xe0, 0xef, 0xfe, 0xdd, 0xdc, 0xd9), (1, 0xd7, 0xc9), (0, 0xd9), (0xc4, 0, 0xc4)):
            markers(0, after=after, saw_soi=soi)
    for m in (0xc4, 0xdb, 0xcc, 0xd8, 0xc0, 0xc2, 0xc9, 0xca, 0xe0, 0xe3, 0xfe, 0xdc, 0xdd, 0xda):
        for refuse in (0, 1, 2, 3):
            markers(m, after=(m, 0xd9), refuse=refuse)
    for m in (0x02, 0xc3, 0xc5, 0xcd):
        markers(m, dead=True)
    for _ in range(60):
        markers(0, after=tuple(R.choice([0xc0, 0xc1, 0xc2, 0xc4, 0xc9, 0xca, 0xcc, 0xd8, 0xda, 0xdb, 0xdc, 0xdd, 0xe1, 0xee, 0xfe, 0xd3, 1, 0xc7, 0xbf, 0xd9]) for _ in range(R.randrange(1, 6))),
                saw_soi=R.randrange(2), refuse=R.choice([0, 0, 1 << R.randrange(4)]))

    # ---- consume_markers ----
    def consume(got, multi=0, eoi=0, headers=0, sof=0, scans=(0, 0), dead=False):
        d = {**cinfo(dead, o18c=CTL, o190=MARK, o7c=scans[0], o84=scans[1]), **sy(F17=got), **noise(CTL, 8, 3), **noise(MARK, 23, 4), **to(0x4b48d8, "setup"), **to(0x4b4c9b, "pass")}
        d.update(mem((CTL + 0x10, bytes([multi, eoi, 0x5a, 0x5b, headers, 0x5c, 0x5d, 0x5e])), (MARK + 0x50, bytes([0x5f, sof, 0x60, 0x61]))))
        d[MARK + 4] = i(at("markers"))
        add(0x4b4cd5, i(CINFO), d)

    for got in (0, 1, 2, 3, 0x101, 0x102):
        for multi in (0, 1, 0x80):
            for headers in (0, 1, 0x80):
                consume(got, multi=multi, headers=headers, sof=R.choice([0, 1]), scans=R.choice([(1, 2), (2, 1), (3, 3)]))
        for eoi in (1, 0x80):
            consume(got, eoi=eoi, headers=1)
    for sof in (0, 1, 0x80):
        for headers in (0, 1):
            for scans in ((0, 0), (1, 2), (2, 1), (5, 5), (0x7fffffff, 0x80000000), (0x80000000, 0x7fffffff), (0, 0xffffffff), (0xffffffff, 0)):
                consume(2, sof=sof, headers=headers, scans=scans)
    consume(1, dead=True)
    consume(2, headers=1, sof=1, dead=True)

    # ---- the error exit and its jump: the buffer is one _setjmp3 would leave, with a landing that tells what it found ----
    for k in range(6):
        frame = SRC + 4 * k
        d = {**cinfo(), **sy(F25=ERR + 0x84), **noise(SRC, 24, k), 0x536f8c: "11111111", 0x536f90: "22222222", 0x536f94: "33333333"}
        d.update(mem((ERR + 0x84, W(frame, 0xb0b0b0b0 + k, 0xd1d1d1d1 + k, 0x51515151 + k, STACK - 4 * k, at("land"), 0, 0xffffffff, 0x56433230, 0))))
        add(0x499e2e, i(CINFO), d)

    # ---- the reader ----
    OUT = S1

    def self_(want):
        d = noise(OUT, 18, 6)
        d[OUT + 0x40] = i(want)
        return d

    def load(data, size=None, want=1, pokes=()):
        d = {**self_(want), **mem((DATA, bytes(data).ljust(0x40, b"\x22"))), **dict(pokes)}
        add(0x499e70, f"@{OUT:x},{i(DATA)},{len(data) if size is None else size:x}", d)

    TGA = bytes([0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0, 4, 0, 32, 8])
    BMP = b"BM" + W(0x40, 0, 0x36, 0x28)
    PLAIN = [b"", b"B", b"\xff", b"\xd8", b"\xff\xd8", b"\xff\xd9", b"\xff\x00", b"\x00\xd8", BMP, TGA, b"\x89PNG\r\n\x1a\n", bytes(range(32))]
    REAL = [b"\xff\xd8\xff\xd9", b"\xff\xd8\xff\xfe\x00\x04ab\xff\xd9", b"\xff\xd8\xff\xe0\x00\x02\xff\xd9", b"\xff\xd8\x00\x00\xff\xd9", b"\xff\xd8\xff\xd8", b"\xff\xd8\xff\xc3", b"\xff\xd8\xff\x02",
            b"\xff\xd8\xff\xdd\x00\x04\x00\x10\xff\xd9", b"\xff\xd8\xff\xd0\x01\xff\xd9"]
    for data in PLAIN + REAL:
        for want in (0, 1):
            load(data, want=want)
    for data, size in ((b"\xff\xd8\xff\xd9", 1), (b"\xff\xd8\xff\xd9", 0), (b"\xff\xd8", 0), (BMP, 1), (b"\xff", 1)):
        load(data, size=size)
    # each allocation refused in turn: the whole of it over the stand-in heap
    HEAP = {**to(0x4C22AD, "malloc"), **to(0x4C2140, "free")}
    for data in (BMP, TGA, b"\xff\xd8\xff\xd9"):
        for mask in (0, 1, 2, 6, 0xe, 0x1e, 0x3e, 0x7e, 0xfe, 0x3fe, 0xfffffffe, 0xffffffff):
            load(data, pokes={**sy(F1=mask), **HEAP, **noise(CHUNKS, 64)})

    # the sizes asked of alloc_small, and what the reader itself writes into what it gets
    for data in (BMP, b"\xff\xd8\xff\xd9"):
        for want in (0, 1):
            load(data, want=want, pokes={**sy(), **to(0x4b4e06, "small"), **noise(CHUNKS, 64, 9)})

    # past the header, with the decoder stood in for
    DECODER = {**to(0x4a61ad, "header"), **to(0x4a633d, "start"), **to(0x49465c, "usemmx"), **to(0x4b4f90, "sarray"), **to(0x4a62b9, "read"), **to(0x4a6106, "finish"), **to(0x4C2132, "new")}

    def decode(comps, width, height, line=0, step=1, want=1, new=PIXELS, rows=ROWPTR, mmx=1):
        sizes = width * comps * 4 if 0 < comps <= 4 and width <= 16 else 0
        assert sizes <= 0x100 and height <= 4
        load(BMP, want=want, pokes={**sy(F3=new, F4=rows, F5=comps, F6=width, F7=height, F8=line, F14=mmx, F18=step), **DECODER, ROWPTR: i(ROW), **noise(ROW, 24, 7), **noise(PIXELS, 64, 8)})
        if width == 5 and height == 3 and line == 0:
            load(BMP, want=want, pokes={**sy(F3=new, F4=rows, F5=comps, F6=width, F7=height, F18=step), **DECODER, **to(0x4b4e06, "small"), ROWPTR: i(ROW), **noise(ROW, 24, 7), **noise(PIXELS, 64, 8), **noise(AR + 0x200, 32, 9)})

    for comps in (1, 3):
        for width in (0, 1, 2, 3, 4, 5, 7, 8, 9, 13):
            for height in (0, 1, 3):
                decode(comps, width, height)
        for line, step in ((1, 1), (2, 1), (3, 1), (4, 1), (0, 2), (1, 2)):
            decode(comps, 5, 3, line=line, step=step)
        decode(comps, 5, 2, want=0)
        decode(comps, 5, 2, want=0x100)
        decode(comps, 5, 2, new=0)
        decode(comps, 5, 2, rows=0)
        decode(comps, 5, 2, mmx=0)
    for comps in (0, 2, 4, 5, 0x101, 0x103, 0xffffffff):
        decode(comps, 3, 2)
    # sizes that wrap: only what new[] is asked for shows, it says no
    for comps in (1, 3):
        for width, height in ((0x20000000, 0x10), (0x40000001, 4), (0x10001, 0x10001)):
            load(BMP, pokes={**sy(F3=0, F4=ROWPTR, F5=comps, F6=width, F7=height), **DECODER, ROWPTR: i(ROW)})
    return P
