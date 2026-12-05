#!/usr/bin/env python3
"""no_proprietary_bytes.py — guard that built binaries ship ZERO embedded game data.

chantelise-foss redistributes no Chantelise bytes: the port and the tools read the user's own archives,
music and movies at runtime. This is the automated backstop — if game data ever gets linked in,
its signature shows up and CI fails before anything is published. Full signatures only (not bare
magic words), so format-parsing constants in the code never trip it:
  Ogg Vorbis page with BOS flag  b"OggS\\x00\\x02"
  RIFF WAVE                      b"RIFF" ???? b"WAVEfmt "
  RIFF AVI                       b"RIFF" ???? b"AVI LIST"
  DDS texture                    b"DDS |\\x00\\x00\\x00" (magic + dwSize 124)
  (the EGS archive's LZSS blobs have no magic: bin/data*.bin are 100 MB, the size warning covers them)

Usage: tools/ci/no_proprietary_bytes.py <file> [<file> ...]   exit 0 clean, 1 found, 2 usage/IO.
"""
import sys
from pathlib import Path

SIZE_WARN = 8_000_000


def count_riff(data, form):
    n, i = 0, data.find(b"RIFF")
    while i >= 0:
        if data[i + 8:i + 16] == form:
            n += 1
        i = data.find(b"RIFF", i + 1)
    return n


def scan(path):
    try:
        data = Path(path).read_bytes()
    except OSError as e:
        print(f"error: cannot read {path}: {e}", file=sys.stderr)
        return 2
    hits = {"ogg": data.count(b"OggS\x00\x02"), "wav": count_riff(data, b"WAVEfmt "),
            "avi": count_riff(data, b"AVI LIST"), "dds": data.count(b"DDS |\x00\x00\x00")}
    print(f"{path}: {len(data):,} bytes, " + ", ".join(f"{k}={v}" for k, v in hits.items()))
    if len(data) > SIZE_WARN:
        print(f"  warning: larger than {SIZE_WARN:,} bytes — check that no asset crept in", file=sys.stderr)
    if any(hits.values()):
        print("  FAIL: embedded game data detected — assets must be read from the user's files at runtime",
              file=sys.stderr)
        return 1
    print("  ok")
    return 0


def main(argv):
    if len(argv) < 2:
        print(__doc__, file=sys.stderr)
        return 2
    return max(scan(a) for a in argv[1:])


if __name__ == "__main__":
    sys.exit(main(sys.argv))
