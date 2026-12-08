#!/usr/bin/env bash
# gen_import_pops.sh — $CHF_EPHE/decompiled-ida/steam/import_pops.tsv: every retail import's stdcall argument bytes, read from
# the mingw-w64 import libraries' decorated names (_Name@N); varargs wsprintfA = 0 (cdecl). Used by tools/ida/spdelta.py.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
EPHE=${CHF_EPHE:-/mnt/ephemeral/chantelise-foss}
IMP=$EPHE/decompiled-ida/steam/imports_ida.tsv
nix develop "$ROOT" --command bash -c '
  L=$(dirname "$(i686-w64-mingw32-gcc -print-file-name=libkernel32.a)")
  for l in kernel32 user32 gdi32 advapi32 winmm ole32 shell32 dinput8 d3d8 d3dxof; do i686-w64-mingw32-nm "$L/lib$l.a" 2>/dev/null; done' \
  | grep -o " T _[A-Za-z0-9_]*@[0-9]*$" | sed "s/^ T _//" | sort -u > "$EPHE/decompiled-ida/steam/.stdcall.txt"
python3 - "$IMP" "$EPHE/decompiled-ida/steam/.stdcall.txt" <<'PY'
import os, sys
imp, sc = sys.argv[1:3]
m = {"wsprintfA": 0}
for l in open(sc):
    n, _, b = l.strip().rpartition("@")
    if n and b.isdigit():
        m.setdefault(n, int(b))
out = os.path.join(os.path.dirname(imp), "import_pops.tsv")
miss = []
with open(out, "w") as f:
    f.write("iat_va\tname\tpops\n")
    for l in open(imp).readlines()[1:]:
        va, dll, name = l.rstrip("\n").split("\t")
        if name in m:
            f.write(f"{va}\t{name}\t{m[name]}\n")
        else:
            miss.append(f"{dll}!{name}")
print(f"{out}: {sum(1 for _ in open(out)) - 1} imports" + (f"; missing {miss}" if miss else ""))
PY
