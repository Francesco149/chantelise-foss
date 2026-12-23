"""crt_vector's probes: arrays of made-up objects, with a constructor and a destructor that note who came when."""
import os

from probelib import *


def make(build):
    P = Probes(425)
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build)
    d = {H: SEED, **system.pokes, **mem((BUF, W(*range(100, 400))))}
    made, gone = system.sym["c_make"], system.sym["c_unmake"]
    for size in (0, 4, 8, 0x1c, 0x48):
        for n in (0, 1, 2, 3, 7, 0xffffffff, 0x80000000):       # below 0: nothing
            P.add(0x4c25ef, f"{i(BUF)},{size:x},{n:x},{i(made)},{i(gone)}", d)
            if n != 0x80000000:                                 # one less is the largest number there is: two thousand million objects
                P.add(0x4c271f, f"{i(BUF)},{size:x},{n:x},{i(gone)}", d)
    for size in (0xfffffffc, 0xffffffe4):                       # downwards: the address wraps
        P.add(0x4c25ef, f"{i(BUF + 0x200)},{size:x},5,{i(made)},{i(gone)}", d)
        P.add(0x4c271f, f"{i(BUF + 0x200)},{size:x},5,{i(gone)}", d)
    return P
