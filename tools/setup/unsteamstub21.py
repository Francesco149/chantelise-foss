#!/usr/bin/env python3
"""unsteamstub21.py — strip the SteamStub 2.1 wrapper from the user's own chantelise.exe.

Steamless v3.1.0.5 (Variant21.x86) crashes on this exe in Step5 (ArgumentOutOfRange after
"section is not encrypted"; 2026-12-05). In this variant the code section is NOT encrypted:
the stub only runs its DRM check, then jumps to the original entry point. So the unpack is:
  1. AddressOfEntryPoint := the MSVC6 WinMainCRTStartup (found by its unique prologue,
     the same CRT entry as Recettear's 0x5046c7: SEH frame, sub esp,58h, call [GetVersion]);
  2. drop the trailing .bind section (header + raw bytes; no overlay follows it);
  3. SizeOfImage := end of the last remaining section; CheckSum := 0.
Imports are the original table (.rdata 0x4dc850), untouched by the stub.

Usage: unsteamstub21.py <chantelise.exe> <out.exe>
Refuses an input whose sha256 is not a known build (docs/reference/vendor-exe.md).
"""
import hashlib
import re
import struct
import sys

KNOWN = {
    # Steam build, "Chantelise ver.1.16", link stamp 2011-08-07 13:15:44 UTC
    "25df5de0927667eaebd6e6ce6d28fadddd8207e42eed11ca08f08cec3c7ca202": 0x4C2EC9,
}
CRT_ENTRY = re.compile(
    rb"\x55\x8b\xec\x6a\xff\x68....\x68....\x64\xa1\x00\x00\x00\x00\x50\x64\x89\x25"
    rb"\x00\x00\x00\x00\x83\xec\x58\x53\x56\x57\x89\x65\xe8\xff\x15", re.S)


def main(src, dst):
    d = bytearray(open(src, "rb").read())
    h = hashlib.sha256(d).hexdigest()
    if h not in KNOWN:
        sys.exit("unknown chantelise.exe sha256 %s (add it to KNOWN after checking)" % h)
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    nsec = struct.unpack_from("<H", d, pe + 6)[0]
    opt = pe + 24
    base = struct.unpack_from("<I", d, opt + 28)[0]
    sec_align = struct.unpack_from("<I", d, opt + 32)[0]
    sh = opt + struct.unpack_from("<H", d, pe + 20)[0]
    secs = [struct.unpack_from("<8sIIII", d, sh + 40 * i) for i in range(nsec)]
    names = [s[0].rstrip(b"\0") for s in secs]
    if names[-1] != b".bind":
        sys.exit("last section is %r, expected .bind" % names[-1])
    name, vs, va, rs, ro = secs[-1]
    if ro + rs != len(d):
        sys.exit("data after .bind (overlay) — layout changed, refusing")
    # OEP: the unique MSVC6 CRT entry inside .text must equal the table's value
    tn, tvs, tva, trs, tro = secs[0]
    hits = [base + tva + m.start() for m in CRT_ENTRY.finditer(bytes(d[tro:tro + trs]))]
    if hits != [KNOWN[h]]:
        sys.exit("CRT entry scan %s != expected %#x" % ([hex(x) for x in hits], KNOWN[h]))
    oep = hits[0]
    struct.pack_into("<I", d, opt + 16, oep - base)
    struct.pack_into("<H", d, pe + 6, nsec - 1)
    d[sh + 40 * (nsec - 1): sh + 40 * nsec] = b"\0" * 40
    ln, lvs, lva, lrs, lro = secs[-2]
    size_img = (lva + lvs + sec_align - 1) // sec_align * sec_align
    struct.pack_into("<I", d, opt + 56, size_img)
    struct.pack_into("<I", d, opt + 64, 0)  # CheckSum
    out = bytes(d[:ro])
    open(dst, "wb").write(out)
    print("OEP %#x, %d sections, SizeOfImage %#x, %d bytes, sha256 %s"
          % (oep, nsec - 1, size_img, len(out), hashlib.sha256(out).hexdigest()))


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
