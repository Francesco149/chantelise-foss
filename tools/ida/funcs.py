"""funcs.py — which functions the exe has: IDA's export (functions_ida.tsv), put right by tools/ida/missed.tsv.

IDA made no function of code it saw no call to (blocks reached by a tail jump out of a table of jumps, or through a pointer it did not follow),
and cut the head off a few. Everything that asks "which functions exist" reads them here. `tools/port/check_all_ported.py` finds new ones."""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
EPHE = os.environ.get("CHF_EPHE", "/mnt/ephemeral/chantelise-foss")
MISSED = os.path.join(HERE, "missed.tsv")
COLS = 9                                                    # va size name flirt_lib cc nargs callers callees proto


def missed():
    """[(va, size, name, the VA of IDA's headless function it takes the place of or 0)]"""
    out = []
    for line in open(MISSED, encoding="utf-8"):
        if line.strip() and not line.startswith("#"):
            va, size, name, cut = line.rstrip("\n").split("\t")[:4]
            out.append((int(va, 16), int(size), name, int(cut, 16) if cut != "-" else 0))
    return out


def rows(ed="steam", d=None):
    """{va: the nine columns of functions_ida.tsv}, by address"""
    d = d or os.path.join(EPHE, "decompiled-ida", ed)
    out = {}
    with open(os.path.join(d, "functions_ida.tsv"), encoding="utf-8") as f:
        next(f)
        for line in f:
            c = line.rstrip("\n").split("\t")
            out[int(c[0], 16)] = c
    if ed == "steam":
        for va, size, name, cut in missed():
            if va in out and int(out[va][1]) >= size:       # a later export has it
                continue
            old = (out.pop(cut, None) if cut else None) or out.get(va)
            out[va] = ["%08x" % va, str(size), name] + (old[3:] if old else ["0"] + [""] * (COLS - 4))
    return dict(sorted(out.items()))
