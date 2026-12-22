"""crt_end's probes: what the C runtime does to the open files at the program's end, over made-up FILEs and stand-ins (system.c); snprintf and scanf's
numbers both over stand-ins (each argument) and all the way down."""
import os

from probelib import *

N_FILES, TABLE, STAY, OLD_FILTER = 0x9ea12a0, 0x9ea0284, 0x9e9fef0, 0x9ea0220
N_FD, BLOCKS = 0x9ea15e0, 0x9ea14e0
SLOTS = dict(FlushFileBuffers=0x4d108c, GetLastError=0x4d1170, SetUnhandledExceptionFilter=0x4d1078)
REAL = dict(fflush=0x4c6874, fclose=0x4c216f, flush=0x4c68af, free=0x4c2140, commit=0x4cd618, osfhandle=0x4cd5db, strgtold12=0x4cdbbc, ld12tod=0x4ccdbd,
            ld12tof=0x4ccdd3, output=0x4c729d, flsbuf=0x4c7188)
FILES, OTHER = AR, AR + 0x400                               # made-up FILEs, 0x20 bytes each; a second table


def make(build):
    P = Probes(108)
    add = P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build)
    OS = system.imports(**SLOTS)

    def sy(*fakes, **f):
        """the system and the stand-ins named, F(k) = Fk (0 where not given)"""
        d = {H: SEED, **OS, **{FS + 4 * k: "0" for k in range(19)}}
        for n in fakes:
            d.update(jump(REAL[n], system.sym["c_" + n]))
        d.update({FS + 4 * int(k[1:]): i(v) for k, v in f.items()})
        return d

    at = lambda k: FILES + 0x20 * k

    def files(flags, answers=None, n=None):
        """a table of FILEs with these flags (None: no FILE there); answers: what the stand-in says of each"""
        d = {N_FILES: i(len(flags) if n is None else n), TABLE: i(S1)}
        put(d, S1, W(*(0 if x is None else at(k) for k, x in enumerate(flags)), at(1)))      # one more behind the end
        for k, x in enumerate(flags):
            put(d, at(k), W(0x1000 + k, 3, 0x1000, x or 0, k, 0, (answers or {}).get(k, 0), 0))
        return d

    # ---- the exit list's two ----
    STOP = Fakes(every=(0x4C690B, 0), closeall=(0x4CF551, 0))
    for stay in (0, 1, 0x80, 0xff, 0x100, 0xffffff00):       # one byte of it counts
        add(0x4cd714, "-", {**STOP(every=5, closeall=7), STAY: i(stay)})
    for was in (0, 1, 0x401230):
        add(0x4cebfd, "-", {**sy(), OLD_FILTER: i(was)})
    ALL = Fakes(flsall=(0x4C6914, 1))
    for r in (0, 3, 0xffffffff):
        add(0x4c690b, "-", ALL(flsall=r))
        add(0x4c6874, "0", ALL(flsall=r))

    # ---- all files ----
    F = [0x1, 0x2, 0x80, 0x82, 0x4, 0x100, None, 0x8c, 0, 0x7c, 0x42, 0x81]
    BAD = 0xffffffff
    for which in (1, 0, 2, BAD):
        for flags, answers in ((F, {}), (F, {1: BAD}), (F, {0: BAD, 3: BAD, 11: BAD}), (F, {1: 1, 10: 0xfffffffe}), (F[1:2], {}), (F[1:2], {0: BAD}), ([], {}), ([0x82] * 3, {0: BAD, 1: BAD, 2: BAD}), ([2, None], {})):
            add(0x4c6914, i(which), {**sy("fflush"), **files(flags, answers)})
        add(0x4c6914, i(which), {**sy("fflush"), **files([2, 2], n=BAD)})
        # the table shrinks, grows and moves while it is walked
        add(0x4c6914, i(which), {**sy("fflush", F0=at(1), F1=3), **files([2] * 6)})
        add(0x4c6914, i(which), {**sy("fflush", F0=at(1), F1=6), **files([2] * 6, n=2)})
        add(0x4c6914, i(which), {**sy("fflush", F2=at(1), F3=OTHER), **files([2] * 4), **mem((OTHER, W(at(3), at(2), at(0), 0)))})
        # … and all the way: real FILEs with nothing in them to write
        add(0x4c6914, i(which), files([0x42, 2, 1, None, 0x42]))
    for n in (0, 2, 3, 4, 5, 19, 20, 21, 22, 24):
        for answers in ({}, {3: BAD, 20: BAD}, {4: 1, 21: BAD}):
            add(0x4cf551, "-", {**sy("fclose", "free"), **files([(0x81, 2, 0x80, 1, 2, 0x82, 0x4c, 0, 1)[k % 9] for k in range(n)], answers)})
    add(0x4cf551, "-", {**sy("fclose", "free"), **files([None if k in (3, 20, 22) else 0 if k in (4, 21) else 2 for k in range(24)])})
    add(0x4cf551, "-", {**sy("fclose", "free"), **files([2] * 5, n=BAD)})
    add(0x4cf551, "-", {**sy("fclose", "free", F0=at(4), F1=5), **files([2] * 8)})
    add(0x4cf551, "-", {**sy("fclose", "free", F0=at(4), F1=8), **files([2] * 8, n=5)})
    second = mem((OTHER, W(*(at(k ^ 1) for k in range(24)))))
    add(0x4cf551, "-", {**sy("fclose", "free", F2=at(20), F3=OTHER), **files([2] * 24), **second})      # moved between a file's close and its free
    add(0x4cf551, "-", {**sy("fclose", "free", F5=at(20), F6=OTHER), **files([2] * 24), **second})      # … between its free and its end in the table

    # ---- one file ----
    for r in (0, 1, BAD):
        for flag in (2, 0x4002, 0xbfff, 0xffffffff, 0x4000):
            for change in (0, 0x4000):                       # the flag counts as the flush leaves it
                for c in (0, 1, BAD, 5):
                    if r == 0 or c == 5:
                        add(0x4c6874, i(at(2)), {**sy("flush", "commit", F4=change, F7=c), **files([2, 2, flag], {2: r})})
    add(0x4c6874, i(at(0)), files([0x42]))                   # all the way
    handles = {**mem((S2, b"".join(W(0x700 + k, (0, 1, 0x81, 0xfe, 0xff)[k % 5]) for k in range(33))), (S4, b"".join(W(0x800 + k, (1, 0, 0xfe)[k % 3]) for k in range(33)))), BLOCKS: i(S2), BLOCKS + 4: i(S4)}
    for n in (64, 33, 3):
        for fd in (0, 1, 2, 3, 4, 31, 32, 33, 34, 63, 64, 65, BAD, 0x80000001):
            for ok, error in ((1, 5), (0, 5), (0, 0), (2, 0), (0, BAD)):
                if ok == 1 or fd in (1, 2, 32, 34):
                    add(0x4cd618, i(fd), {**sy("osfhandle", F8=0x777, F9=ok, F10=error), **handles, N_FD: i(n), 0x9e9feb0: "55", 0x9e9feb4: "66"})
    add(0x4cd618, "1", {**sy(F9=1), **handles, N_FD: "40"})      # with the real _get_osfhandle

    # ---- texts with an end ----
    for r in (0, 1, 7, BAD):
        for room, used in ((10, 3), (10, 9), (10, 10), (10, 11), (0, 0), (1, 0), (1, 1), (0x80000000, 1), (0x80000001, 1), (BAD, 0)):
            d = {**sy("output", "flsbuf", F17=used, F18=r), **mem((S1, b"\x77" * 24), (S3, W(0x111, 0x222)))}
            add(0x4c3fde, f"{S1:x},{room:x},{S2:x},333,444", d)
            add(0x4c402f, f"{S1:x},{room:x},{S2:x},{S3:x}", d)
    text = mem((S1, b"\x77" * 40), (S2, b"%d-%s:%04x\0"), (S4, b"abc\0"), (S3, W(-12, S4, 0x2f)))
    for room in (0, 1, 2, 11, 12, 13, 40, 0x7fffffff):         # "-12-abc:002f": 12
        add(0x4c3fde, f"{S1:x},{room:x},{S2:x},{i(-12)},{S4:x},2f", text)
        add(0x4c402f, f"{S1:x},{room:x},{S2:x},{S3:x}", text)

    # ---- scanf's numbers ----
    BITS = dict(F11=0x89abcdef, F12=0x1234567, F13=0x3fff0000, F14=0x11223344, F15=0x55667788)
    before = mem((S2, b"\x77" * 16))
    for r in (0, 1, 2):
        d = {**sy("strgtold12", "ld12tod", "ld12tof", F16=r, **BITS), **before}
        add(0x4ccde9, f"{S2:x},{S1:x}", d)
        add(0x4cce16, f"{S2:x},{S1:x}", d)
        for what in (0, 1, 2, 0x100, BAD):
            add(0x4c46f5, f"{what:x},{S2:x},{S1:x}", d)
    CVT = Fakes(ld12cvt=(0x4CCC51, 3))
    for r in (0, 1, 2):
        add(0x4ccdd3, f"{S1:x},{S2:x}", {**CVT(ld12cvt=r), **before})
    for s in (b"0", b"1", b"-1.5", b"3.14159265358979", b"1e10", b"1e39", b"-1e39", b"1e-40", b"1e-46", b"1e308", b"1.8e308", b"5e-324", b"1e-330", b".5x", b"", b"x", b"16777217", b"0.1", b"-0"):
        d = {**mem((S1, s + b"\0")), **before}
        add(0x4ccde9, f"{S2:x},{S1:x}", d)
        add(0x4cce16, f"{S2:x},{S1:x}", d)
        for what in (0, 1):
            add(0x4c46f5, f"{what:x},{S2:x},{S1:x}", d)
    for x in ((0, 0, 0), (0, 0x80000000, 0x3fff8000), (0xffff0000, 0xffffffff, 0x3fffffff), (0, 0x80000000, 0xbfff8000), (0, 0, 0x7fff8000), (0, 1, 0x7fffc000), (0, 0x80000000, 0x40808000), (0, 0x80000000, 0x3f808000), (0, 0x80000000, 0x3f708000)):
        add(0x4ccdd3, f"{S1:x},{S2:x}", {**mem((S1, W(*x))), **before})
    return P
