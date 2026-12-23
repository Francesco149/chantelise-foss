#!/usr/bin/env python3
"""savecmp.py A.dat B.dat: every differing byte range of two save.dat files, named after docs/formats/save-dat.md; exit 1 if anything but play time differs."""
import struct, sys

SLOT = 0x42ac
FIELDS = [(0, "unused0"), (4, "magic"), (8, "play time"), (0xc, "max HP"), (0x10, "attack/defence/magic/mdef"), (0x20, "money"), (0x24, "equip places"),
          (0x26, "stones"), (0x28, "money spent"), (0x2c, "bag"), (0x322c, "times bought"), (0x342c, "times sold"), (0x362c, "items in bag"),
          (0x3630, "where saved"), (0x3631, "pad3631"), (0x3634, "worn"), (0x3670, "unused3670"), (0x36d4, "map chests"), (0x3738, "hidden chests"),
          (0x3a70, "got through"), (0x3ad4, "boss won"), (0x3b38, "best times"), (0x379c, "story flags"), (0x3cc8, "fish length"), (0x3e58, "fish held"),
          (0x3fe8, "sold to shop"), (0x41e8, "hints"), (0x4248, "survival best"), (0x4298, "pendant spent")]
FIELDS.sort()

def name(off):
    if off >= 3 * SLOT:
        return f"settings+{off - 3 * SLOT:#x}"
    at = off % SLOT
    f = [x for x in FIELDS if x[0] <= at][-1]
    return f"slot{off // SLOT + 1} {f[1]} (+{at:#x})"

def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    a, b = (open(p, "rb").read() for p in sys.argv[1:])
    if len(a) != len(b):
        sys.exit(f"sizes differ: {len(a)} {len(b)}")
    diff = [i for i in range(len(a)) if a[i] != b[i]]
    other, i = 0, 0
    while i < len(diff):
        j = i
        while j + 1 < len(diff) and diff[j + 1] - diff[j] <= 3 and name(diff[j + 1]).split(" (")[0] == name(diff[i]).split(" (")[0]:
            j += 1
        lo, hi = diff[i], diff[j] + 1
        if "play time" in name(lo):
            s = lo - lo % SLOT + 8
            print(f"{name(s)}: {struct.unpack_from('<I', a, s)[0]} -> {struct.unpack_from('<I', b, s)[0]} ticks")
        else:
            other += 1
            print(f"{name(lo)}: {a[lo:hi].hex()} -> {b[lo:hi].hex()}")
        i = j + 1
    print(f"savecmp: {len(diff)} bytes differ, {other} ranges other than play time")
    sys.exit(1 if other else 0)

main()
