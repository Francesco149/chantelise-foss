"""crt_start's probes: the entry point, exit, the library's own error messages, over a made-up system (system.c). Most of them end in ExitProcess."""
import os

from probelib import *

SLOTS = dict(GetModuleHandleA=0x4d117c, GetProcAddress=0x4d1174, LoadLibraryA=0x4d1178, SetUnhandledExceptionFilter=0x4d1078, UnhandledExceptionFilter=0x4d10bc, IsBadCodePtr=0x4d1070,
             TerminateProcess=0x4d1158, GetCurrentProcess=0x4d1154, GetModuleFileNameA=0x4d110c, GetStdHandle=0x4d10d8, WriteFile=0x4d116c, GetVersion=0x4d1130,
             GetCommandLineA=0x4d1134, GetStartupInfoA=0x4d1138)
APP, SET_APP, BANNER = 0x9e9ff20, 0x536f74, 0x9ea0088
FIRST, END, LEAVING, EXITING, STAY = 0x9ea1610, 0x9ea160c, 0x9e9fef8, 0x9e9fef4, 0x9e9fef0
SP = 0x55555555
INSIDE = 0x58fffbec                                        # in the entry point's frame, "in the __try": the game's stack at a probe (log: probe-state esp=) - 0xc; put back like all below it


def make(build):
    P = Probes(107)
    R, add = P.random, P.add
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build)
    OS = system.imports(**SLOTS)
    at = lambda name: system.sym["c_" + name]
    to = lambda va, name: jump(va, at(name))

    def sy(bad=0, **f):
        v = {0: 0, 1: bad, 2: 0, 3: 0x111, 4: 0x222, 5: 6, 6: 0x401230, 7: 1, 8: 0, 9: 1, 10: 0x12, 11: 0x23f00206, 12: S1, 13: 1, 14: 1, 15: 0x5550003, 16: 0, 17: 0, 18: 33, 19: 1, 20: 0, 21: 0, 22: 0, 23: 0, 24: 0, 25: 0}
        v.update({int(k[1:]): x for k, x in f.items()})
        return {H: SEED, EXIT: "exit", **OS, **{FS + 4 * k: i(x) for k, x in v.items()}}

    # ---- the processor, numbers ----
    add(0x4c45ce, "-")
    add(0x4c209c, "-", {**sy(), 0x9e9feac: "55", 0x537100: "1", 0x537104: "1"})
    for cw in (0x37f, 0x7f):                                 # a precision to be put right
        add(0x4c209c, "-", {**sy(F2=1, F24=cw), 0x9e9feac: "55"})
    for bad in (0, 1, 2):
        for r in (0, 1, 7):
            add(0x4c460c, "-", sy(bad, F2=r))
    for hi in (0x7ff00000, 0xfff00000, 0x7ff80000, 0xfff80000, 0x7ff00001, 0x7ff40000, 0x7ff7ffff, 0xfff00001, 0xfff40000, 0x7fffffff, 0xffffffff, 0x3ff00000, 0, 0x80000000, 0x7fe00000, 0x7fefffff, 0xffe80000, 0x7fe80000,
               0x7ff80001, 0x6ff80000, 0x5ff00000, 0x3ff80000):
        for lo in (0, 1, 0x80000000):
            add(0x4c9c95, f"{lo:x},{hi:x}")

    # ---- what is called back ----
    NEW = Fakes(new=(None, 1))
    for r in (0, 1, 5, 0x80000000):
        add(0x4c6f85, "1234", {**NEW(new=r), 0x9e9ff50: i(NEW.at("new"))})
    add(0x4c6f85, "1234", {0x9e9ff50: "0"})
    for prev in (0, 0x401230):
        add(0x4cebec, "-", {**sy(F6=prev), 0x9ea0220: "77"})
    for r in (0, 1, 5):
        add(0x4cec42, "401230", sy(F8=r))
    for rec in ((0xe06d7363, 3, 0x19930520), (0xe06d7363, 3, 0x19930521), (0xe06d7363, 4, 0x19930520), (0xe06d7363, 2, 0x19930520), (0xe06d7364, 3, 0x19930520), (0xc0000005, 2, 0)):
        for prev in (0, system.sym["f_prev"]):
            for badptr in (0, 1):
                for r in (0, 1, 0xffffffff):
                    if prev or not (badptr or r):
                        add(0x4ceba6, i(S1), {**sy(F8=badptr, F23=r), **to(0x4c7f15, "terminate"), 0x9ea0220: i(prev), **mem((S1, W(S2, SP)), (S2, W(rec[0], 1, 2, 3, rec[1], rec[2])))})

    # ---- exit ----
    F_ = Fakes(a=(None, 0), b=(None, 0), c=(None, 0), pre=(None, 0), term=(None, 0))
    f = F_.at
    LISTS = [None, [], [0], [f("a")], [f("a"), f("b"), f("c")], [f("a"), 0, f("b")], [0, f("a"), 0], [f("a"), at("again"), f("b")], [f("a"), f("b"), at("shorter"), f("c")], [f("a"), at("leave"), f("b")]]

    def leaving(l, pre=(0, 0), term=(0, 0), was=0):
        d = {**F_(a=0, b=0, c=0, pre=0, term=0), FIRST: "0" if l is None else i(S1), END: "0" if l is None else i(S1 + 4 * len(l)), LEAVING: i(was), EXITING: "0", STAY: "55555555"}
        put(d, S1, W(*(l or []), SP))
        return {**d, **mem((0x4de144, W(*pre)), (0x4de150, W(*term))), 0x4de14c: i(f("b")), 0x4de158: i(f("c"))}      # what lies behind a table is not called
    TABLES = [((0, 0), (0, 0)), ((0, f("pre")), (0, f("term"))), ((f("pre"), 0), (f("term"), f("term"))), ((f("pre"), at("leave")), (0, f("term"))), ((0, f("pre")), (at("leave"), f("term")))]
    for l in LISTS:
        for pre, term in TABLES:
            for quick, stay in ((0, 0), (1, 0), (0, 1), (1, 1), (0, 0x100), (0, 0x1ff), (2, 2)):
                if pre[1] == f("pre") or R.random() < .4:
                    q = R.choice([(0, 0), (1, 0), (0, 1), (1, 1)])
                    add(0x4c2d3a, f"{R.choice([0, 7, 0xffffffff]):x},{quick:x},{stay:x}", {**sy(F20=R.choice([0, 1, 1]), F21=q[0], F22=q[1]), **leaving(l, pre, term, R.choice([0, 0, 1, 2]))})
            for va in (0x4c2d18, 0x4c2d29):
                add(va, f"{R.choice([0, 7, 0xffffffff]):x}", {**sy(F20=1, F21=R.choice([0, 1])), **leaving(l, pre, term)})
    for was in (0, 1, 2, 0xffffffff):
        for q in ((0, 0), (0, 1), (1, 0), (1, 1)):
            add(0x4c2d3a, f"7,{q[0]:x},{q[1]:x}", {**sy(), **leaving(LISTS[4], *TABLES[1], was)})
    DO = Fakes(doexit=(0x4C2D3A, 3))
    DOX = Fakes(doexit=(0x4C2D3A, noreturn(3)))
    for code in (0, 5):
        for d in (DO, DOX):
            add(0x4c2d18, i(code), {**sy(), **d(doexit=0)})
            add(0x4c2d29, i(code), {**sy(), **d(doexit=0)})

    # ---- its own error messages ----
    NUMBERS = (2, 8, 9, 10, 16, 17, 18, 19, 24, 25, 26, 27, 28, 120, 121, 122, 252, 255, 0, 1, 11, 254, SP)
    LENGTHS = [b"C:\\g\\x.exe", b"", b"y" * 58, b"y" * 59, b"y" * 60, b"y" * 61, b"C:\\" + b"0123456789" * 9 + b".exe", b"z" * 259]
    ROW = {0x53771c: i(S1), S1: "616161"}                    # what lies behind the last row is taken for one more, number 0 (retail: no text, a crash)
    for n in NUMBERS:
        for app, by in ((0, 1), (0, 2), (1, 2), (2, 1), (2, 2), (3, 1), (0, 0)):
            if n in (2, 252, 255, 10) or R.random() < .4:
                add(0x4c9927, i(n), {**sy(), **to(0x4ceb1d, "box"), APP: i(app), SET_APP: i(by), **ROW, **mem((FDATA, LENGTHS[0] + b"\0"))})
    for t in LENGTHS:
        for ok in (0, 1):
            add(0x4c9927, "a", {**sy(F9=ok), **to(0x4ceb1d, "box"), APP: "2", **mem((FDATA, t + b"\0"))})
    add(0x4c9927, "1234", {**sy(), **to(0x4ceb1d, "box"), APP: "2", **mem((FDATA, b"x\0")), 0x537718: "1234", 0x53771c: i(S1), S1: "616161"})      # the row after the last is looked at
    add(0x4c9927, "1234", {**sy(), **to(0x4ceb1d, "box"), APP: "2", **mem((FDATA, b"x\0")), **ROW, 0x537720: "1234", 0x537724: i(S1)})
    MSG = Fakes(write=(0x4C9927, 1), hook=(None, 0), banner=(0x4C98EE, 0))
    for app in (0, 1, 2, 3):
        for by in (0, 1, 2):
            for hook in (0, MSG.at("hook")):
                add(0x4c98ee, "-", {**MSG(write=0, hook=0), APP: i(app), SET_APP: i(by), BANNER: i(hook)})
    QUIT = Fakes(write=(0x4C9927, 1), banner=(0x4C98EE, 0), quit=(None, noreturn()))
    for app in (0, 1, 2):
        for e in (9, 28):
            add(0x4c2fbf, i(e), {**sy(), **QUIT(write=0, banner=0, quit=0), APP: i(app), 0x536f70: i(QUIT.at("quit"))})
            add(0x4c2fe4, i(e), {**sy(), **QUIT(write=0, banner=0), APP: i(app)})
            add(0x4c2fbf, i(e), {**sy(), **to(0x4ceb1d, "box"), **leaving(LISTS[4], *TABLES[1]), **mem((FDATA, b"x.exe\0")), APP: i(app)})             # all the way: ExitProcess(255)
            add(0x4c2fe4, i(e), {**sy(), **to(0x4ceb1d, "box"), **mem((FDATA, b"x.exe\0")), APP: i(app)})
    T = mem((S1, b"text\0"), (S2, b"title\0"))
    f_ = lambda name: system.sym["f_" + name]
    for bad in (0, 1, 2, 4, 8, 12):
        for w, p in ((0x111, 0x222), (0, 0x222), (0x111, 0)):
            add(0x4ceb1d, f"{S1:x},{S2:x},12010", {**sy(bad, F3=w, F4=p), **T, 0x9ea0214: "0", 0x9ea0218: "55", 0x9ea021c: "66"})
    for act, pop in ((0, 0), (1, 0), (0, 1), (1, 1)):
        for w in (0, 0x111):
            add(0x4ceb1d, f"{S1:x},{S2:x},{R.choice([0, 0x30]):x}", {**sy(F3=w), **T, 0x9ea0214: i(f_("MessageBoxA")), 0x9ea0218: i(f_("GetActiveWindow") * act), 0x9ea021c: i(f_("GetLastActivePopup") * pop)})

    # ---- exceptions as signals ----
    CODES = [0xc0000005, 0xc000001d, 0xc0000096, 0xc000008d, 0xc000008e, 0xc000008f, 0xc0000090, 0xc0000091, 0xc0000092, 0xc0000093]
    INFO = lambda code: mem((S1, W(S2, SP)), (S2, W(code, 0, 0, 0)))
    for c in CODES + [0, 3, 0xc0000094, 0xc0000004]:
        for n in (10, 0, 1, 5, 9, 11):
            add(0x4c941b, i(c), {0x537680: i(n)})
        for hs in (0, 1, 5, 2, at("handler")):
            for r in (0, 1, 0xffffffff):
                if hs == 2 or (r and hs):
                    continue
                for first, n in ((3, 7), (3, 0), (4, 2), (3, 0xffffffff)):
                    if first == 3 and n == 7 or hs == at("handler"):
                        add(0x4c92da, f"{c:x},{S1:x}", {**sy(F7=r), **INFO(c), **{0x537608 + 12 * k: i(hs) for k in range(10)}, 0x537678: i(first), 0x53767c: i(n), 0x9e9ff7c: "abc", 0x537684: "8c"})
    add(0x4c941b, "1234", {0x537680: i(26), 0x53772c: "1234"})
    for hs in (5, at("handler")):                            # a signal's number stays whole
        add(0x4c92da, f"c0000005,{S1:x}", {**sy(), **INFO(0xc0000005), 0x537604: "b00000b", 0x537608: i(hs)})
    add(0x4c92da, f"{0x1234:x},{S1:x}", {**sy(), **INFO(0x1234), 0x537630: "1234", 0x537638: i(at("handler")), 0x537684: "8c"})      # a row of SIGFPE's with a code of no kind
    add(0x4c92da, f"{0x1234:x},{S1:x}", {**sy(), **INFO(0x1234), 0x537630: "1234", 0x537634: "8", 0x537638: i(at("handler")), 0x537684: "8c"})

    # ---- the entry point ----
    S = Fakes(env=(0x4C97BC, 0), argv=(0x4C956F, 0), envp=(0x4C94B6, 0), cinit=(0x4C2CEB, 0), line=(0x4C945E, 0), exit=(0x4C2D18, noreturn()), fast=(0x4C2FE4, noreturn()), quick=(0x4C2D29, noreturn()))
    GO = {**S(env=S3, argv=0, envp=0, cinit=0, line=S4, exit=0, fast=0, quick=0), **to(0x4c5c1b, "heap_init"), **to(0x4c7aa7, "ioinit"), **jump(0x4662a0, f_("WinMain")),
          0x9e9febc: "55", 0x9e9fec0: "55", 0x9e9fec4: "55", 0x9e9fec8: "55", 0x9ea1600: "55", 0x9e9ff18: "55"}
    for v in (0x23f00206, 0xc0000a04, 0, 0xffffffff, 0x1db10106):
        add(0x4c2ec9, "-", {**sy(F11=v), **GO})
    for told, flags, show in ((0, 0, 0), (1, 0, 3), (1, 1, 3), (1, 1, 0xabcd0005), (1, 2, 3), (1, 0x101, 0xffff), (1, 0x100, 1)):
        for code in (0, 1, 0xffffffff):
            add(0x4c2ec9, "-", {**sy(F13=told, F14=flags, F15=show, F18=code), **GO})
    add(0x4c2ec9, "-", {**sy(F19=0), **GO})                  # no heap
    add(0x4c2ec9, "-", {**sy(1), **GO})
    HANDLED = {0x537600: "1234", 0x537604: "b", 0x537608: "5"}
    for where in (1, 3):                                     # an exception in WinMain, in the set-up: the filter says go on, end, or leaves it to who is above
        for code in (0x1234, 0x80001234, 0x20000001):
            for r in (0xffffffff, 1, 0):
                add(0x4c2ec9, "-", {**sy(F16=code, F17=where, F7=r), **GO})
                add(0x4c2ec9, "-", {**sy(F16=code, F17=where, F7=r), **GO, **HANDLED})
    add(0x4c2ec9, "-", {**sy(F17=4), **GO})
    for r in (1, 0xffffffff, 0):                             # before the __try: nobody asks the filter
        add(0x4c2ec9, "-", {**sy(F16=0x1234, F17=2, F7=r), **GO, **HANDLED, INSIDE: "1"})
        for h in ({}, HANDLED):                              # in the __try's own handler: nor there
            add(0x4c2ec9, "-", {**sy(F16=0x1234, F17=1, F7=r), **GO, **h, **to(0x4c2d29, "quick")})
    ALL = {k: v for k, v in GO.items() if not 0x4c2d18 <= k < 0x4c2d40}                    # with retail's exit and _exit behind it
    for x in ({}, dict(F16=0x1234, F17=1, F7=1)):
        add(0x4c2ec9, "-", {**sy(**x), **ALL, **leaving(LISTS[4], *TABLES[1]), **{k: v for k, v in GO.items() if k < IMPORTS and not 0x4c2d18 <= k < 0x4c2d40}})
    return P
