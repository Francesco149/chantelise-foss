"""clock's probes: the two counters and timeGetTime are stand-ins with the answers below."""
import os
import random

from probelib import *


def make(build):
    P = Probes(465)
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build)
    OS = {H: SEED, **system.imports(Frequency=0x4d1104, Counter=0x4d1108, Timer=0x4d1250)}

    def ask(freq, count, writes=3, says=1, timer=0x1234567):
        words = [writes, freq & 0xffffffff, freq >> 32 & 0xffffffff, count & 0xffffffff, count >> 32 & 0xffffffff, says, timer]
        P.add(0x465f30, "-", {**OS, **{FS + 4 * k: i(w) for k, w in enumerate(words)}})

    for f in (1000000, 10000000, 3579545, 2_400_000_000, 1 << 32, 5 << 32, 1, 1000, -10000000):
        for c in (1, 999, f - 1, f, f + 1, 86400 * f, 49 * 86400 * f, 50 * 86400 * f, 1 << 32, 7 << 32, -5, (1 << 63) - 1, (1 << 61) + 12345):
            ask(f, c)
    for w in range(4):                               # a counter that writes nothing
        for says in (0, 1):
            ask(10000000, 123456789, w, says)
    for f, c in ((0, 5), (5, 0), (0, 0), (1 << 32, 1), (0, 1 << 32), (1, 1 << 32), (0x500000000, 0x700000000)):
        for t in (0, 77, 0xffffffff):
            ask(f, c, 3, 0, t)
    r = random.Random(465)
    for _ in range(100):
        ask(r.randrange(1, 1 << r.randrange(1, 40)), r.randrange(1 << r.randrange(1, 63)))
    return P
