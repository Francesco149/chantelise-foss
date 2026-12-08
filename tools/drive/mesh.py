#!/usr/bin/env python3
"""Map collision mesh → floor heights, the way retail computes them (stdlib only).

Retail ground truth (read from chantelise.exe, 2026-12-08):
- stage.idx (parser FUN_004619a0): map index = order of `stage:` records (lines starting with '/' skipped); each `map:` line
  of a record is one collision + display file (`xfile/...x`, text DirectX).
- FUN_0045e6d0 = retail's OWN line-based .x reader for collision (not D3DX), one call per `map:` file:
  a state machine over lines (leading spaces trimmed, tabs not): the FIRST `Frame ` line only arms it (Frame_World's
  matrix is never read); each later `Frame ` line → the next 4 lines after it are its FrameTransformMatrix rows (local
  matrix only: nesting is NOT composed); then the next `Mesh ` → vertex count, vertices (`x;y;z;`) each transformed by
  that matrix (FUN_00480049 = D3DXVec3TransformCoord, row vector), face count, faces (first 3 indices of each: triangles
  only), MeshMaterialList (face → material), the `{name}` references → attribute by name prefix (MAT_ATTR below); then
  back to waiting for a `Frame ` line (a Mesh with no Frame line of its own before it is skipped).
- FUN_0042e380 builds triangle records (FUN_0042e900): vertices in the order (a, c, b), edges e0 = P1-P0, e1 = P2-P1,
  e2 = P0-P2, plane n = e1 x e0, d = -n.P0; attribute 4 (`nohit`) dropped.
- FUN_0042ebd0(x, y, z) = the floor query (player / actors): query point Q = (-x, y + 1.5, z) — **world x = -mesh x** —;
  a triangle counts when Q is inside its bbox (x/z +-10, y -10 .. +30), attr is not a prop (8..15), attr 7 (toumei / kabe)
  only while the script flag 0x9b27418 is set, Q on the plane's positive side, and Q inside the triangle in xz (one-sided
  edge test: winding decides, so only up-facing surfaces); height = plane height at Q; the highest wins. Attr 5 (mizu) /
  6 (yuki_) are not floors (water / snow flags only). Retry order when nothing lies within 5 below: (x+e, z), (x+e, z+e),
  (x, z) [this result is kept], else (x+e, z+e); e = 0.001.

Use: `python3 tools/drive/mesh.py MAP [X Z [Y]]`  |  `... audit` (every stage file: what retail's reader keeps vs the
D3D frame hierarchy). Library: load(m) → Mesh; Mesh.floors_at(x, z), Mesh.floor(x, y, z), Mesh.raster(..).
Parsed maps are cached under $CHF_EPHE/drive/mesh/ (derived from the user's files: never committed).
"""
import json
import math
import os
import re
import struct
import sys

EPHE = os.environ.get("CHF_EPHE", "/mnt/ephemeral/chantelise-foss")
GAME = os.environ.get("CHF_GAME", os.path.join(EPHE, "game"))
STAGE_IDX = os.path.join(EPHE, "extract", "idx", "stage.idx")
CACHE = os.path.join(EPHE, "drive", "mesh")
VERSION = 1

# FUN_0045e6d0 material name prefixes → face attribute (first match in this order; else 0)
MAT_ATTR = [("mizu", 5), ("gake", 1), ("toumei", 7), ("kabe", 7), ("yuki_", 6), ("dame", 2), ("Plane", 2), ("hit", 3),
            ("nohit", 4), ("tree", 8), ("crystal", 15), ("kusa_02", 10), ("taimatu", 11), ("takara", 13), ("taru", 12),
            ("shokudai", 14), ("kusa", 9)]
ATTR_NAME = {0: "", 1: "gake", 2: "dame", 3: "hit", 5: "mizu", 6: "yuki", 7: "wall", 8: "tree", 9: "kusa", 10: "kusa02",
             11: "taimatu", 12: "taru", 13: "takara", 14: "shokudai", 15: "crystal"}
PROPS = (8, 9, 10, 11, 12, 13, 14, 15)


def f32(v):
    return struct.unpack("<f", struct.pack("<f", v))[0]


def c_atof(s):
    m = re.match(r"\s*([+-]?(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?)", s)
    return float(m.group(1)) if m else 0.0


def c_atoi(s):
    m = re.match(r"\s*([+-]?\d+)", s)
    return int(m.group(1)) if m else 0


def stage_maps(path=STAGE_IDX):
    """[[map file, ..] per map index] — FUN_004619a0's record order"""
    out = []
    for ln in open(path, "rb").read().decode("latin1").replace("\r", "\n").split("\n"):
        if not ln or ln[0] == "/":
            continue
        if ln.startswith("stage:"):
            out.append([])
        elif out and ln.startswith("map:"):
            out[-1].append(ln[4:].strip())   # retail copies to CR/LF; comments never follow a map: line
    return out


def parse_x(path, name=None):
    """FUN_0045e6d0 over one file → (verts [(x, y, z) mesh space, f32], faces [(a, b, c, attr)], meshes [info])"""
    name = name or path
    if name.lower().startswith("xfile/balenas/balena.x"):
        raise SystemExit("balena.x gets two extra rotations in retail's reader: not implemented (no stage uses it)")
    V, F, meshes = [], [], []
    st, M = -1, [0.0] * 16
    nv = nverts_seen = nf = fcount = 0
    vbase = 0
    mesh_f0 = 0
    mat_phase = mat_n = mat_seen = 0
    mat_max = 0
    mats = []
    frame_name = mesh_name = None
    fidx = []
    with open(path, "rb") as fh:
        lines = fh.read().decode("latin1").replace("\r\n", "\n").split("\n")
    for raw in lines:
        if not raw or raw[0] in "\r\n":
            continue
        s = raw.lstrip(" ")
        if st == -1:
            if s.startswith("Frame "):
                st = 0
            continue
        if st == 0:
            st = 1 if s.startswith("Frame ") else 0
            if st == 1:
                frame_name = s[6:].split("{")[0].strip()
            continue
        if st == 1:
            st = 2
            continue
        if 2 <= st <= 5:
            p = s
            row = []
            for k in range(4):
                row.append(f32(c_atof(p)))
                if k < 3:
                    i = p.find(",")
                    p = p[i + 1:] if i >= 0 else ""
            M[(st - 2) * 4:(st - 2) * 4 + 4] = row
            st += 1
            continue
        if st == 6:
            if s.startswith("Mesh "):
                st = 7
                mesh_name = s[5:].split("{")[0].strip()
            continue
        if st == 7:
            nv, nverts_seen, st = c_atoi(s), 0, 8
            continue
        if st == 8:
            p, v = s, []
            for k in range(3):
                v.append(f32(c_atof(p)))
                i = p.find(";")
                p = p[i + 1:] if i >= 0 else ""
            x, y, z = v
            w = x * M[3] + y * M[7] + z * M[11] + M[15]
            V.append(tuple(f32((x * M[c] + y * M[4 + c] + z * M[8 + c] + M[12 + c]) / w) for c in range(3)))
            nverts_seen += 1
            if nverts_seen == nv:
                st = 9
            continue
        if st == 9:
            n = c_atoi(s)
            if n > 0:
                nf, fcount, st, mesh_f0 = n, 0, 10, len(F)
                fidx = []
            continue
        if st == 10:
            i = s.find(";")
            p = s[i + 1:]
            idx = []
            for k in range(3):
                idx.append(vbase + c_atoi(p))
                j = p.find(",")
                p = p[j + 1:] if j >= 0 else ""
            fidx.append(c_atoi(s))
            F.append([idx[0], idx[1], idx[2], 0])
            fcount += 1
            if fcount >= nf:
                st, fcount = 11, 0
                vbase += nverts_seen
            continue
        if st == 11:
            st, mat_phase = 12, 0
            continue
        if st == 12:
            p = s + "\n"
            done = False
            while True:
                v = c_atoi(p)
                k = 0
                while p[k] != ";" and p[k] not in ",\r\n":
                    k += 1
                k += 1
                nxt = p[k] if k < len(p) else "\n"
                p = p[k:]
                end = nxt in "\r\n "
                if mat_phase == 0:
                    mat_phase = 1
                elif mat_phase == 1:
                    mat_phase, mat_n, mats, mat_max = 2, v, [], 0
                    for q in range(mesh_f0, mesh_f0 + nf):
                        F[q][3] = 0
                    mat_seen = 0
                else:
                    mat_max = max(mat_max, v)
                    F[mesh_f0 + mat_seen][3] = v
                    mat_seen += 1
                    if mat_seen >= mat_n:
                        st = 13
                        done = True
                if done or end or not p:
                    break
            continue
        if st == 13:
            i = s.find("{")
            nm = s[i + 1:] if i >= 0 else ""
            attr = next((a for k, a in MAT_ATTR if nm.startswith(k)), 0)
            mats.append((nm.split("}")[0].strip(), attr))
            if mat_max:
                mat_max -= 1
            else:
                for q in range(mesh_f0, mesh_f0 + nf):
                    mi = F[q][3]
                    F[q][3] = mats[mi][1] if mi < len(mats) else 0
                meshes.append({"frame": frame_name, "mesh": mesh_name, "verts": nverts_seen, "faces": nf,
                               "ngon": sum(1 for n in fidx if n != 3), "mats": mats,
                               "matrix": [round(t, 6) for t in M]})
                st = 0
            continue
    return V, F, meshes


def tri_record(P0, P1, P2, attr, part):
    """FUN_0042e900: floats as retail stores them (f32)"""
    x0, y0, z0 = P0
    x1, y1, z1 = P1
    x2, y2, z2 = P2
    e0 = (f32(x1 - x0), f32(y1 - y0), f32(z1 - z0))
    e1 = (f32(x2 - x1), f32(y2 - y1), f32(z2 - z1))
    e2 = (f32(x0 - x2), f32(y0 - y2), f32(z0 - z2))
    nx = f32(e1[1] * e0[2] - e1[2] * e0[1])
    ny = f32(e1[2] * e0[0] - e1[0] * e0[2])
    nz = f32(e1[0] * e0[1] - e1[1] * e0[0])
    d = f32(-(nz * z0 + nx * x0 + ny * y0))
    return {"x": (x0, x1, x2), "y": (y0, y1, y2), "z": (z0, z1, z2), "ex": (e0[0], e1[0], e2[0]), "ez": (e0[2], e1[2], e2[2]),
            "n": (nx, ny, nz), "d": d, "attr": attr, "part": part,
            "bb": (f32(min(x0, x1, x2) - 10), f32(min(y0, y1, y2) - 10), f32(min(z0, z1, z2) - 10),
                   f32(max(x0, x1, x2) + 10), f32(max(y0, y1, y2) + 30), f32(max(z0, z1, z2) + 10))}


class Mesh:
    """one map's collision triangles in retail's mesh space (world x = -mesh x); queries take WORLD x / z"""

    def __init__(self, m, tris, files, meta):
        self.map, self.tris, self.files, self.meta = m, tris, files, meta
        self.cs = 8.0
        self.grid = {}
        for i, t in enumerate(tris):
            bx0, _, bz0, bx1, _, bz1 = t["bb"]
            for gx in range(math.floor(bx0 / self.cs), math.floor(bx1 / self.cs) + 1):
                for gz in range(math.floor(bz0 / self.cs), math.floor(bz1 / self.cs) + 1):
                    self.grid.setdefault((gx, gz), []).append(i)
        xs = [v for t in tris for v in t["x"]]
        zs = [v for t in tris for v in t["z"]]
        ys = [v for t in tris for v in t["y"]]
        self.bounds = (-max(xs), -min(xs), min(ys), max(ys), min(zs), max(zs)) if tris else (0, 0, 0, 0, 0, 0)  # world x0 x1 y0 y1 z0 z1

    def _cands(self, qx, qz):
        return self.grid.get((math.floor(qx / self.cs), math.floor(qz / self.cs)), ())

    @staticmethod
    def _inside(t, qx, qz):
        X, Z, EX, EZ = t["x"], t["z"], t["ex"], t["ez"]
        for k in range(3):
            if (qz - Z[k]) * EX[k] - (qx - X[k]) * EZ[k] < 0.0:
                return False
        return True

    @staticmethod
    def _h(t, qx, qz):
        nx, ny, nz = t["n"]
        return -((qx * nx + t["d"] + qz * nz) / ny) if ny != 0.0 else None

    def floors_at(self, x, z, walls=False, detail=False):
        """every floor surface over world (x, z), any height, low → high: what FUN_0042ebd0 could land on from above
        (attrs: props / water / snow out; walls (attr 7) only with walls=True). detail → [(h, attr, tri index)]"""
        out = {}
        for qx, qz in ((-x, z), (-(x + 0.001), z), (-(x + 0.001), z + 0.001)):   # retail's retry points: edges count
            self._collect(qx, qz, walls, out)
        res = sorted(out.values())
        return res if detail else [h for h, _, _ in res]

    def _collect(self, qx, qz, walls, out):
        for i in self._cands(qx, qz):
            t = self.tris[i]
            a = t["attr"]
            if a in PROPS or a in (5, 6) or (a == 7 and not walls) or t["n"][1] <= 0.0:
                continue
            if not self._inside(t, qx, qz):
                continue
            h = self._h(t, qx, qz)
            if h is not None:
                k = round(h, 3)
                if k not in out or (out[k][1] == 7 and a != 7):
                    out[k] = (h, a, i)

    def _pass(self, qx, y, qz, walls):
        qy = y + 1.5
        best, bi = -10000.0, -1
        for i in self._cands(qx, qz):
            t = self.tris[i]
            b = t["bb"]
            if not (b[0] <= qx <= b[3] and b[1] <= qy <= b[4] and b[2] <= qz <= b[5]):
                continue
            a = t["attr"]
            if a in PROPS or a in (5, 6) or (a == 7 and not walls):
                continue
            nx, ny, nz = t["n"]
            if not qy * ny + t["d"] + qx * nx + qz * nz > 0.0:
                continue
            if not self._inside(t, qx, qz) or ny == 0.0:
                continue
            h = self._h(t, qx, qz)
            if best < h:
                best, bi = h, i
        return best, bi

    def floor(self, x, y, z, walls=False):
        """FUN_0042ebd0 for world (x, y, z) → (height, tri index) or (None, -1) when retail finds nothing"""
        e = 0.001
        h, i = self._pass(-x, y, z, walls)
        if not y - 5.0 >= h:
            return h, i
        for dx, dz in ((e, 0), (e, e)):
            self._pass(-(x + dx), y, z + dz, walls)          # retail computes and discards these two
        h, i = self._pass(-x, y, z, walls)
        if h != -10000.0:
            return h, i
        h, i = self._pass(-(x + e), y, z + e, walls)
        return (h, i) if h != -10000.0 else (None, -1)

    def raster(self, x0, x1, z0, z1, cell=1.0, walls=False):
        """{(ix, iz): [floor heights]} over world cell centres x0 + (ix + .5) * cell, z0 + (iz + .5) * cell"""
        nx, nz = max(1, int(math.ceil((x1 - x0) / cell))), max(1, int(math.ceil((z1 - z0) / cell)))
        return nx, nz, {(ix, iz): self.floors_at(x0 + (ix + 0.5) * cell, z0 + (iz + 0.5) * cell, walls)
                        for iz in range(nz) for ix in range(nx)}


def _sig(files):
    out = []
    for f in files:
        p = os.path.join(GAME, f)
        st = os.stat(p)
        out.append([f, st.st_size, int(st.st_mtime)])
    return out


def load(m, use_cache=True):
    """map index → Mesh (all its stage.idx map: files; retail's parts / quadrants only cull, never change a result)"""
    maps = stage_maps()
    if not 0 <= m < len(maps):
        raise SystemExit(f"map {m}: stage.idx has {len(maps)} records")
    files = maps[m]
    sig = _sig(files)
    cp = os.path.join(CACHE, f"map{m}.json")
    if use_cache and os.path.exists(cp):
        try:
            c = json.load(open(cp))
            if c.get("v") == VERSION and c.get("sig") == sig:
                return Mesh(m, [dict(t, x=tuple(t["x"]), y=tuple(t["y"]), z=tuple(t["z"]), ex=tuple(t["ex"]), ez=tuple(t["ez"]),
                                     n=tuple(t["n"]), bb=tuple(t["bb"])) for t in c["tris"]], files, c["meta"])
        except (ValueError, KeyError):
            pass
    tris, meta = [], []
    for part, f in enumerate(files):
        V, F, meshes = parse_x(os.path.join(GAME, f), f)
        for a, b, c, attr in F:
            if attr == 4:
                continue
            tris.append(tri_record(V[a], V[c], V[b], attr, part))
        meta.append({"file": f, "verts": len(V), "faces": len(F), "meshes": meshes})
    os.makedirs(CACHE, exist_ok=True)
    json.dump({"v": VERSION, "sig": sig, "meta": meta, "tris": tris}, open(cp + ".tmp", "w"))
    os.replace(cp + ".tmp", cp)
    return Mesh(m, tris, files, meta)


# ------------------------------------------------------------------ audit: retail's reader vs the D3D frame hierarchy
def d3d_meshes(path):
    """structural parse: [(frame path, composed 4x4 is identity-composable?, mesh name, nfaces, n-gon count)]"""
    src = re.sub(r"//[^\n]*", "", open(path, "rb").read().decode("latin1"))
    toks = re.findall(r"[A-Za-z_][\w\-]*|\{|\}|[-+]?\d*\.?\d+(?:[eE][-+]?\d+)?|[;,]", src)
    out, stack, i = [], [], 0
    while i < len(toks):
        t = toks[i]
        if t == "template":
            d = 0
            while toks[i] != "{":
                i += 1
            while True:
                d += toks[i] == "{"
                d -= toks[i] == "}"
                i += 1
                if d == 0:
                    break
            continue
        if t == "Frame":
            nm = toks[i + 1] if toks[i + 1] != "{" else "?"
            stack.append([nm, None])
            i += 2 if nm != "?" else 1
            while toks[i] != "{":
                i += 1
            i += 1
            continue
        if t == "FrameTransformMatrix" and stack:
            j = i + 2
            vals = []
            while len(vals) < 16:
                if toks[j] not in ";,{":
                    vals.append(float(toks[j]))
                j += 1
            stack[-1][1] = vals
            while toks[j] != "}":
                j += 1
            i = j + 1
            continue
        if t == "Mesh":
            nm = toks[i + 1] if toks[i + 1] != "{" else "?"
            out.append(([f[0] for f in stack], [f[1] for f in stack], nm))
            # skip the mesh body
            while toks[i] != "{":
                i += 1
            d = 0
            while True:
                d += toks[i] == "{"
                d -= toks[i] == "}"
                i += 1
                if d == 0:
                    break
            continue
        if t == "}" and stack:
            stack.pop()
        i += 1
    return out


def audit():
    ident = [1.0, 0, 0, 0, 0, 1.0, 0, 0, 0, 0, 1.0, 0, 0, 0, 0, 1.0]
    maps = stage_maps()
    issues = 0
    for m, files in enumerate(maps):
        for f in files:
            p = os.path.join(GAME, f)
            V, F, meshes = parse_x(p, f)
            dm = d3d_meshes(p)
            notes = []
            if len(meshes) != len(dm):
                notes.append(f"retail keeps {len(meshes)} of {len(dm)} meshes")
            for (fr, mats, nm) in dm:
                outer = [mm for mm in mats[:-1] if mm and any(abs(a - b) > 1e-6 for a, b in zip(mm, ident))]
                if outer:
                    notes.append(f"{nm}: an outer frame matrix is not identity (retail ignores it)")
            for mi, (fr, mats, nm) in zip(meshes, dm):
                inner = (mats[-1] if mats else None) or ident
                if mi["mesh"] != nm or not fr or fr[-1] != mi["frame"] or any(
                        abs(a - b) > 1e-5 * max(1.0, abs(b)) for a, b in zip(mi["matrix"], inner)):
                    notes.append(f"{nm}: retail transforms it by frame {mi['frame']}'s matrix, D3D by {'/'.join(fr) or 'none'}")
            ng = sum(mi["ngon"] for mi in meshes)
            if ng:
                notes.append(f"{ng} non-triangle faces (retail keeps the first 3 indices)")
            attrs = {}
            for *_, a in F:
                attrs[a] = attrs.get(a, 0) + 1
            print(f"map {m:2d} {f}: {len(meshes)} meshes, {len(F)} faces, attrs {dict(sorted(attrs.items()))}"
                  + ("  ! " + "; ".join(notes) if notes else ""))
            issues += bool(notes)
    print(f"{issues} files where retail's reader differs from the D3D hierarchy")


def main():
    if len(sys.argv) > 1 and sys.argv[1] == "audit":
        return audit()
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    m = int(sys.argv[1])
    me = load(m)
    x0, x1, y0, y1, z0, z1 = me.bounds
    print(f"map {m}: {len(me.tris)} triangles from {', '.join(me.files)}; world x {x0:.1f}..{x1:.1f} y {y0:.1f}..{y1:.1f} "
          f"z {z0:.1f}..{z1:.1f}")
    if len(sys.argv) >= 4:
        x, z = float(sys.argv[2]), float(sys.argv[3])
        print("floors:", ", ".join(f"{h:.3f}{'/' + ATTR_NAME[a] if ATTR_NAME.get(a) else ''}" for h, a, _ in me.floors_at(x, z, detail=True)))
        if len(sys.argv) >= 5:
            h, i = me.floor(x, float(sys.argv[4]), z)
            print(f"retail floor query at y {sys.argv[4]}: {h if h is None else round(h, 4)} (tri {i})")


if __name__ == "__main__":
    main()
