#!/usr/bin/env python3
"""check_docs.py [FILE.md ..] — docs/engine/ and docs/formats/ against src/: every cited source file, function and address exists there.

A citation is in backticks: `actor.c`, `src/actor.h`, `actor_tick()` (with the brackets = "this is a function"), `0x9dbe5b0`. An address that src/ does not
hold is fine when the line says (unported), (library), (file) for an offset in a file, or cites openrecet (recet:0x..). Also lists the src/*.c no document mentions (--cover)."""
import argparse, glob, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("files", nargs="*")
    ap.add_argument("--cover", action="store_true", help="src/*.c that no document of the two directories mentions")
    a = ap.parse_args()
    src = {os.path.basename(p): open(p, errors="replace").read() for p in glob.glob(os.path.join(ROOT, "src", "*.[ch]"))}
    text = "\n".join(src.values())
    fns = set(re.findall(r"\b([a-z_]\w*)\s*\(", text))
    vas = {int(x, 16) for x in re.findall(r"0x0*([0-9a-fA-F]{6,8})u?\b", text)} | {int(x, 16) for x in re.findall(r"FUN_([0-9a-f]{8})", text)}
    every = sorted(glob.glob(os.path.join(ROOT, "docs", "engine", "*.md")) + glob.glob(os.path.join(ROOT, "docs", "formats", "*.md")))
    bad = 0
    for p in [os.path.abspath(f) for f in a.files] or every:
        for n, line in enumerate(open(p), 1):
            for c in re.findall(r"`([^`]+)`", line):
                why = None
                if m := re.fullmatch(r"(?:src/)?(\w+\.[ch])", c):
                    why = None if m[1] in src else "no such file in src/"
                elif m := re.fullmatch(r"(\w+)\(\)", c):
                    why = None if m[1] in fns else "no such function in src/"
                elif (m := re.fullmatch(r"0x([0-9a-fA-F]{6,8})", c)) and not re.search(r"\((?:unported|library|file)\)|recet:", line):
                    why = None if int(m[1], 16) in vas else "address not in src/"
                if why:
                    bad += 1
                    print(f"{os.path.relpath(p, ROOT)}:{n}: `{c}`: {why}")
    if a.cover:
        said = "\n".join(open(p).read() for p in every)
        left = sorted(f for f in src if f.endswith(".c") and not re.search(rf"\b{re.escape(f)}", said))
        print(f"not mentioned: {len(left)} of {sum(f.endswith('.c') for f in src)}: {' '.join(left)}")
    print(f"check_docs: {bad} bad")
    return 1 if bad else 0


sys.exit(main())
