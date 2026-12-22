"""imports' probes: the three slots of the import table hold a stand-in that hashes its arguments."""
import os

from probelib import *


def make(build):
    P = Probes(109)
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build)
    OS = {H: SEED, **system.imports(DirectInput8Create=0x4d1010, Direct3DCreate8=0x4d1258, DirectXFileCreate=0x4d1260)}
    for r in (0, 1, 0x80070057):
        d = {**OS, FS: i(r)}
        P.add(0x47fb60, "400000,800,4d5cb4,9e6f6a0,0", d)
        P.add(0x47fb60, "1,2,3,4,5", d)
        P.add(0x4c2090, "dc", d)
        P.add(0x4c2090, "0", d)
        P.add(0x4c2096, i(S1), d)
    return P
