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

Use: `python3 tools/drive/mesh.py MAP [X Z [Y]]`  |  `MAP path X Y Z TX TZ [TY]` (walk-graph plan)  |  `... audit` (every stage file: what retail's reader keeps vs the
D3D frame hierarchy). Library: load(m) → Mesh; Mesh.floors_at(x, z), Mesh.floor(x, y, z), Mesh.raster(..).
Parsed maps are cached under $CHF_EPHE/drive/mesh/ (derived from the user's files: never committed).
"""
import json
import math
import os
import re
import struct
import sys
import time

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
        self.tcs, self.tgrid = 2.0, {}                     # tight x/z bboxes: a point can only be inside a triangle whose
        for i, t in enumerate(tris):                         # bbox holds it, so this is an exact, ~4x smaller candidate list
            X, Z = t["x"], t["z"]
            for gx in range(math.floor(min(X) / self.tcs), math.floor(max(X) / self.tcs) + 1):
                for gz in range(math.floor(min(Z) / self.tcs), math.floor(max(Z) / self.tcs) + 1):
                    self.tgrid.setdefault((gx, gz), []).append(i)
        xs = [v for t in tris for v in t["x"]]
        zs = [v for t in tris for v in t["z"]]
        ys = [v for t in tris for v in t["y"]]
        self.bounds = (-max(xs), -min(xs), min(ys), max(ys), min(zs), max(zs)) if tris else (0, 0, 0, 0, 0, 0)  # world x0 x1 y0 y1 z0 z1

    def _cands(self, qx, qz):
        return self.tgrid.get((math.floor(qx / self.tcs), math.floor(qz / self.tcs)), ())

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


# ------------------------------------------------------------------ walk graph (mesh-guided nav) [owner 2026-12-08]
# Player motion constants, measured [RD 2026-12-08, map 25 south deck, `rd play t25 "B U*60" --watch px,py,pz,vy`]:
# walk 0.3 / tick, from standing +0.03 / tick (0.03, 0.06 .. 0.3 at tick 10); jump: vy0 0.63, then per tick vy -= 0.03, y += vy, vy *= 0.95
# (y steps 0.6, 0.54, 0.483 ..; apex +3.896 at tick 14, back to the take-off height at tick ~31; terminal fall 0.6 / tick).
# Landing (findings: FUN_00440890): floor = FUN_0042ebd0 at (new x, PREVIOUS y, new z); y <= floor, or vy <= 0 and
# y < floor + 0.5 → y = floor. So a walk step climbs <= 1.5 and snaps down <= 0.5; anything lower is a fall.
WALK_V, WALK_ACC, JUMP_V0, GRAV, DRAG = 0.3, 0.03, 0.63, 0.03, 0.95
STEP_UP, SNAP_DOWN, REACH_DOWN = 1.5, 0.5, 28.5
HEAD = 4.0          # a surface (h + 1.5, h + HEAD] over a step = a block / low ceiling: no walk (no side-collision port:
#                     retail's walls are not modelled; a raised block's top is the evidence). 4 ≈ the jump apex (3.9):
#                     a top above that is an overhang she walks under.
WALK_VERSION = 6
AIR_SPREAD = 12.0   # degrees: a drop / jump edge must land on the same level ±this off its line (walking speed)
WALK_COST, DROP_COST, JUMP_COST, EDGE_COST = 1.0, 15.0, 30.0, 0.6   # ticks: extra per drop / jump, per blocked side (keeps
#                                                                    routes off ledges: 8 blocked sides = +4.8 ticks / step)


def stage_deathh(m, path=STAGE_IDX):
    """stage.idx `deathheight:` of map m (None when the record has none)"""
    i = -1
    for ln in open(path, "rb").read().decode("latin1").replace("\r", "\n").split("\n"):
        if not ln or ln[0] == "/":
            continue
        if ln.startswith("stage:"):
            i += 1
        elif i == m and ln.startswith("deathheight:"):
            return float(c_atof(ln[12:]))
    return None


def _slides(t, attr):
    n = t["n"]
    return n[1] / math.sqrt(n[0] ** 2 + n[1] ** 2 + n[2] ** 2) < 0.5 or attr in (1, 2, 7)


class Walk:
    """level-aware walk graph over the mesh: node = (i, j, k) = cell (i, j) of `cell` units (centre ((i+.5)c, (j+.5)c))
    and its k-th standable level (non-slide floor above deathh that retail's query from its own height picks: nothing
    within 1.5 above). Edges are built lazily (A* only touches what it needs) and memoised to $CHF_EPHE/drive/mesh/:
      walk: to the 8 neighbours, checked at the half-way point and the centre (diagonals also at both side midpoints: no
            corner cutting) with retail's pick from the current height: up <= 1.5, down <= 0.5, not a slide face, not
            void, no block top in (h + 1.5, h + HEAD]
      drop: where a walk failed on a ledge / void: a tick simulation walking off (0.3 / tick, gravity above, retail's
            landing rule with exact FUN_0042ebd0) → the landing node; never into void / below deathh / a slide; <= max_drop
      jump: (jumps=True) where a walk failed: the same simulation with vy0 0.63 → landing node (climbs <= ~5.4, gaps)
    Cell 1.0: Elise walks 0.3 / tick (3.3 ticks per cell); Tempest walkways are ~4-10 wide and ramps rise <= ~1.7 / unit,
    so a 1-unit grid resolves a walkway's edge within 0.5 and keeps the half-cell samples under the 1.5 step."""

    def __init__(self, me, deathh=None, walls=False, cell=1.0, max_drop=60.0, use_cache=True):
        self.me, self.walls, self.c, self.max_drop = me, bool(walls), float(cell), float(max_drop)
        dh = stage_deathh(me.map) if deathh is None else deathh
        self.deathh = -1e9 if dh is None else float(dh)
        self.surf, self.lv, self.adj, self.jadj, self.fail = {}, {}, {}, {}, {}
        self.dirty = False
        self.cp = os.path.join(CACHE, f"walk{me.map}_c{self.c:g}_w{int(self.walls)}_d{self.deathh:g}_m{self.max_drop:g}.json")
        self.sig = [WALK_VERSION, _sig(me.files)]
        # walk edges play showed blocked (a steer stalled on a wall face: retail's side collision is not modelled);
        # learned per map, shared by all runs, kept apart from the geometry cache (a cache rebuild keeps them)
        self.bp = os.path.join(EPHE, "drive", "nav", f"map{me.map}.blocked.json")
        try:
            self.blocked = {tuple(e) for e in json.load(open(self.bp))}
        except (OSError, ValueError):
            self.blocked = set()
        if use_cache and os.path.exists(self.cp):
            try:
                d = json.load(open(self.cp))
                if d.get("sig") == self.sig:
                    self.surf = {tuple(map(int, k.split(","))): v for k, v in d["surf"].items()}
                    self.lv = {tuple(map(int, k.split(","))): v for k, v in d["lv"].items()}
                    self.adj = {tuple(map(int, k.split(","))): [tuple(e) for e in v] for k, v in d["adj"].items()}
                    self.jadj = {tuple(map(int, k.split(","))): [tuple(e) for e in v] for k, v in d["jadj"].items()}
                    self.fail = {tuple(map(int, k.split(","))): [tuple(e) for e in v] for k, v in d["fail"].items()}
            except (ValueError, KeyError):
                pass

    def save(self):
        if not self.dirty:
            return
        os.makedirs(CACHE, exist_ok=True)
        j = lambda d: {",".join(map(str, k)): v for k, v in d.items()}
        json.dump({"sig": self.sig, "surf": j(self.surf), "lv": j(self.lv), "adj": j(self.adj), "jadj": j(self.jadj),
                   "fail": j(self.fail)}, open(self.cp + ".tmp", "w"))
        os.replace(self.cp + ".tmp", self.cp)
        self.dirty = False

    # lattice point (a, b) = world (a * c / 2, b * c / 2): cell centres are odd / odd, midpoints between them on the lattice
    def surfs(self, a, b):
        k = (a, b)
        s = self.surf.get(k)
        if s is None:
            x, z = a * self.c / 2, b * self.c / 2
            s = [[round(h, 4), int(_slides(self.me.tris[ti], at)), ti] for h, at, ti in self.me.floors_at(x, z, self.walls, detail=True)]
            self.surf[k] = s
            self.dirty = True
        return s

    @staticmethod
    def pick(s, y):
        """retail's floor from height y over a surface list (highest below y + 1.5, not deeper than ~28.5)"""
        best = None
        for h, sl, ti in s:
            if y - REACH_DOWN <= h < y + STEP_UP:
                best = (h, sl, ti)
        return best

    def plane(self, ti, x, z):
        """height of triangle ti's plane at world (x, z): where her surface runs on to as she crosses into the next one"""
        return self.me._h(self.me.tris[ti], -x, z)

    def levels(self, i, j):
        k = (i, j)
        v = self.lv.get(k)
        if v is None:
            s = self.surfs(2 * i + 1, 2 * j + 1)
            v = [h for h, sl, _ in s if not sl and h > self.deathh and self.pick(s, h)[0] == h]
            self.lv[k] = v
            self.dirty = True
        return v

    def centre(self, i, j):
        return (i + 0.5) * self.c, (j + 0.5) * self.c

    def _walk(self, i, j, h, di, dj):
        """→ (end height, None) or (None, reason: ledge / void / wall / slide / nolevel)"""
        a, b = 2 * i + 1, 2 * j + 1
        pts = [(a + di, b + dj), (a + 2 * di, b + 2 * dj)]
        if di and dj:
            pts = [(a + di, b), (a, b + dj)] + pts
        hc = h
        p0 = self.pick(self.surfs(a, b), h)
        ti = p0[2] if p0 else None
        for n, (pa, pb) in enumerate(pts):
            s = self.surfs(pa, pb)
            # her height as she reaches the sample = her current surface's plane run on to it (at a boundary that is
            # the step retail's query sees: a 1.56 curb beside a ramp is not climbable even where the ramp's far end
            # is within 1.5 of the curb's top [RD 2026-12-08 map 27: diagonal steps onto curbs stalled])
            hc0 = self.plane(ti, pa * self.c / 2, pb * self.c / 2) if ti is not None else hc
            p = self.pick(s, hc0)
            if p is None or p[0] <= self.deathh:
                return None, "void"
            hq, sl, tq = p
            if hq < hc0 - SNAP_DOWN:
                return None, "ledge"
            if sl:
                return None, "slide"
            if any(hc0 + STEP_UP <= h2 <= hc0 + HEAD for h2, _, _ in s):
                return None, "wall"
            # surface changed: the step at the boundary lies between this sample and the last one, and with two planes
            # it is largest at one of them: check the last one too (a sloped curb is 1.47 above at the sample, 1.66
            # where she meets it)
            lx, lz = (a * self.c / 2, b * self.c / 2) if (di and dj and n < 3) or n == 0 else (pts[n - 1][0] * self.c / 2, pts[n - 1][1] * self.c / 2)
            if ti is not None and tq != ti and self.plane(tq, lx, lz) - self.plane(ti, lx, lz) >= STEP_UP:
                return None, "wall"
            if di and dj and n < 2:
                continue                                          # side midpoints: checks only, the path height runs on
            hc, ti = hq, tq
        return hc, None

    def _air(self, x, z, h, ux, uz, vy0, v0=WALK_V):
        """tick simulation from (x, h, z) holding direction (ux, uz) at 0.3 / tick → (x, y, z, ticks) on landing after
        being airborne, else None (void, wall, slide, too long a drop, or no fall at all within 8 ground ticks).
        Floors per tick come from the memoised half-cell lattice point nearest (x, z) (planning precision ±c/4; the
        exact FUN_0042ebd0 per tick cost ~3 ms per simulation, ~75% of a fresh plan)"""
        y, vy, air, ground = h, vy0, vy0 > 0, 0
        k2 = 2 / self.c
        v = v0
        for t in range(1, 400):
            x += ux * v
            z += uz * v
            v = min(WALK_V, v + WALK_ACC)
            s = self.surfs(round(x * k2), round(z * k2))
            p = self.pick(s, y)
            vy -= GRAV
            yn = y + vy
            vy *= DRAG
            if p is not None and (yn <= p[0] or (vy <= 0 and yn < p[0] + SNAP_DOWN)):
                hf = p[0]
                yn, vy = hf, 0.0
                if air:
                    if p[1] or hf <= self.deathh or h - hf > self.max_drop:
                        return None
                    return x, hf, z, t
                ground += 1
                if ground > 8:
                    return None
            else:
                air = True
            if yn <= self.deathh:
                return None
            if air and any(yn + STEP_UP <= h2 <= yn + HEAD for h2, _, _ in s):   # a block face ahead stops her (unmodelled)
                return None
            y = yn
        return None

    def _land(self, x, y, z):
        i, j = math.floor(x / self.c), math.floor(z / self.c)
        L = self.levels(i, j)
        k = min(range(len(L)), key=lambda k: abs(L[k] - y), default=None)
        if k is None or abs(L[k] - y) > 1.0:
            return None
        return i, j, k

    def edges(self, i, j, k):
        """[(i2, j2, k2, cost ticks, kind, extra)] kind 'w' walk / 'd' drop / 'j' jump; extra = landing (x, y, z) for d / j"""
        key = (i, j, k)
        e = self.adj.get(key)
        if e is not None:
            return e
        h = self.levels(i, j)[k]
        out, failed = [], []
        for di in (-1, 0, 1):
            for dj in (-1, 0, 1):
                if not di and not dj:
                    continue
                he, why = self._walk(i, j, h, di, dj)
                if he is not None:
                    L = self.levels(i + di, j + dj)
                    k2 = next((n for n, v in enumerate(L) if abs(v - he) < 1e-3), None)
                    if k2 is not None:
                        out.append([i + di, j + dj, k2, self.c * math.hypot(di, dj) / WALK_V * WALK_COST, "w", None])
                        continue
                    why = "nolevel"
                failed.append((di, dj, why))
        pen = EDGE_COST * len(failed)
        for o in out:
            o[3] += pen
        e = [tuple(o) for o in out] + self._airs(i, j, h, failed, "d", pen)
        self.adj[key] = e
        self.fail[key] = failed
        self.dirty = True
        return e

    def jumps(self, i, j, k):
        """jump edges of node (i, j, k): from the sides where a walk failed (computed only when a plan allows jumps)"""
        key = (i, j, k)
        e = self.jadj.get(key)
        if e is None:
            self.edges(i, j, k)
            e = self.jadj[key] = self._airs(i, j, self.levels(i, j)[k], self.fail[key], "j", EDGE_COST * len(self.fail[key]))
            self.dirty = True
        return e

    def _airs(self, i, j, h, failed, kind, pen):
        out = []
        x, z = self.centre(i, j)
        for di, dj, why in failed:
            n = math.hypot(di, dj)
            ux, uz = di / n, dj / n
            if kind == "d" and why not in ("ledge", "void"):
                continue
            # robust only. The edge = the jump / walk-off at walking speed (she reaches a take-off waypoint walking);
            # the same ±AIR_SPREAD degrees off the line must land on that level too ([RD 2026-12-08, map 25] 6 of 9 air
            # moves planned on the exact line alone missed in play: walk(x, z) is one of 8 camera-relative masks re-picked
            # per tick, a zig-zag; the take-off is reached within ~0.5), and from standing (speed 0.03 → 0.3: a nav that
            # starts there) she must land on some floor, not in the void (the level may differ: over a curb at J3 a
            # standing jump clears it, a walking one lands on it)
            vy0 = 0.0 if kind == "d" else JUMP_V0
            r = self._air(x, z, h, ux, uz, vy0, WALK_V)
            if not r:
                continue
            nd = self._land(r[0], r[1], r[2])
            if not nd or nd[:2] == (i, j):
                continue
            ok = True
            for ang, v0, same in ((AIR_SPREAD, WALK_V, True), (-AIR_SPREAD, WALK_V, True), (0.0, WALK_ACC, False)):
                ca, sa = math.cos(math.radians(ang)), math.sin(math.radians(ang))
                rv = self._air(x, z, h, ux * ca - uz * sa, ux * sa + uz * ca, vy0, v0)
                if not rv or (same and abs(rv[1] - r[1]) > 1.0) or not self._land(rv[0], rv[1], rv[2]):
                    ok = False
                    break
            if not ok:
                continue
            out.append((*nd, r[3] + (DROP_COST if kind == "d" else JUMP_COST) + pen, kind,
                        [round(r[0], 2), round(r[1], 3), round(r[2], 2)]))
        return out

    def block_edge(self, e):
        """play says this edge (i, j, k, i2, j2, k2) fails (a jump / drop that missed): never plan it again"""
        self.blocked.add(tuple(e))
        self._save_blocked()

    def _save_blocked(self):
        os.makedirs(os.path.dirname(self.bp), exist_ok=True)
        json.dump(sorted(self.blocked), open(self.bp + ".tmp", "w"))
        os.replace(self.bp + ".tmp", self.bp)

    def block_chain(self, nodes, c0, c1, at=None, r=3.0):
        """block the route's walk edges nodes[c] → nodes[c+1], c0 <= c < c1, that start within r of `at` (all of them
        when none does): a replan must not send her the same way → how many"""
        es = [(nodes[c], nodes[c + 1]) for c in range(c0, min(c1, len(nodes) - 1))]
        if at is not None:
            near = [e for e in es if math.hypot(self.centre(*e[0][:2])[0] - at[0], self.centre(*e[0][:2])[1] - at[2]) <= r]
            es = near or es
        n = 0
        for a, b in es:
            k = (*a, *b)
            if k not in self.blocked:
                self.blocked.add(k)
                n += 1
        self._save_blocked()
        return n

    def block_near(self, x, y, z, dx, dz, r=1.5):
        """play says walking from (x, y, z) toward direction (dx, dz) is blocked: drop the walk edges of the nodes within
        r (level within 2 of y) that head that way (cos > 0.5) → how many; saved at once"""
        L = math.hypot(dx, dz) or 1.0
        dx, dz = dx / L, dz / L
        n = 0
        i0, j0 = math.floor(x / self.c), math.floor(z / self.c)
        R = int(math.ceil(r / self.c))
        for i in range(i0 - R, i0 + R + 1):
            for j in range(j0 - R, j0 + R + 1):
                cx, cz = self.centre(i, j)
                if math.hypot(cx - x, cz - z) > r + 0.5 * self.c:
                    continue
                for k, v in enumerate(self.levels(i, j)):
                    if abs(v - y) > 2.0:
                        continue
                    for e in self.edges(i, j, k):
                        if e[4] != "w":
                            continue
                        di, dj = e[0] - i, e[1] - j
                        if (di * dx + dj * dz) / math.hypot(di, dj) > 0.5 and (i, j, k, e[0], e[1], e[2]) not in self.blocked:
                            self.blocked.add((i, j, k, e[0], e[1], e[2]))
                            n += 1
        self._save_blocked()
        return n

    def node_at(self, x, y, z, r=2):
        """the node Elise stands on at (x, y, z): her cell's level nearest y (<= 1.5), else the nearest cell within r"""
        i0, j0 = math.floor(x / self.c), math.floor(z / self.c)
        best = None
        for di in range(-r, r + 1):
            for dj in range(-r, r + 1):
                L = self.levels(i0 + di, j0 + dj)
                for k, v in enumerate(L):
                    cx, cz = self.centre(i0 + di, j0 + dj)
                    s = math.hypot(cx - x, cz - z) + 2 * abs(v - y)
                    if abs(v - y) <= STEP_UP and (best is None or s < best[0]):
                        best = (s, (i0 + di, j0 + dj, k))
        return best and best[1]

    def path(self, frm, to_xz, to_y=None, tol=1.5, ytol=2.0, jumps=True, drops=True, time_limit=20.0, weight=1.2,
             max_expand=400000):
        """A* from world (x, y, z) to within tol of to_xz (and |y - to_y| <= ytol when given) → dict: ok, waypoints
        [{x, y, z, kind: start / walk / drop / jump / goal, ...}], nodes, cost (ticks), expanded, secs, why. No route →
        ok False and the route to the reachable node nearest the goal (xz distance + height difference)."""
        import heapq
        t0 = time.time()
        s = self.node_at(*frm)
        if s is None:
            return {"ok": False, "why": f"no standable floor node within 2 cells of ({frm[0]:.1f}, {frm[1]:.1f}, {frm[2]:.1f})",
                    "waypoints": [], "nodes": [], "cost": 0, "expanded": 0, "secs": 0.0}
        X, Z = to_xz
        moved = None
        if not self._goal_nodes(X, Z, to_y, tol, ytol, tol):      # the goal point is off the floor (void / wall / prop):
            near = self._goal_nodes(X, Z, to_y, tol, ytol, 8.0)    # aim at the nearest standable cell within 8 instead
            if near:
                _, n = min(near)
                X, Z = self.centre(n[0], n[1])
                moved = (X, Z, self.levels(n[0], n[1])[n[2]], _)
                tol = 0.75

        def pos(n):
            x, z = self.centre(n[0], n[1])
            return x, self.levels(n[0], n[1])[n[2]], z

        def gd(n):
            x, y, z = pos(n)
            d = math.hypot(x - X, z - Z)
            return d, (0.0 if to_y is None else max(0.0, abs(y - to_y) - ytol))

        def hh(n):
            d, dy = gd(n)
            return max(0.0, d - tol) / WALK_V + dy / WALK_V
        g = {s: 0.0}
        prev = {s: None}
        pq = [(weight * hh(s), 0.0, s)]
        best = (sum(gd(s)), s)
        goal, expanded, why = None, 0, "no route (graph exhausted)"
        while pq:
            f, gs, n = heapq.heappop(pq)
            if gs > g.get(n, 1e18):
                continue
            d, dy = gd(n)
            if d <= tol and dy == 0.0:
                goal = n
                break
            if d + dy < best[0]:
                best = (d + dy, n)
            expanded += 1
            if expanded > max_expand or time.time() - t0 > time_limit:
                why = f"search budget ({expanded} nodes, {time.time() - t0:.0f}s)"
                break
            for i2, j2, k2, c, kind, ex in self.edges(*n) + (self.jumps(*n) if jumps else []):
                if kind == "d" and not drops:
                    continue
                m = (i2, j2, k2)
                if n + m in self.blocked:
                    continue
                gn = gs + c
                if gn < g.get(m, 1e18):
                    g[m] = gn
                    prev[m] = (n, kind, ex)
                    heapq.heappush(pq, (gn + weight * hh(m), gn, m))
        self.save()
        end = goal or best[1]
        chain = []
        n = end
        while n is not None:
            p = prev[n]
            chain.append((n, p[1] if p else "start", p[2] if p else None))
            n = p[0] if p else None
        chain.reverse()
        wps = self._pull(chain, frm)
        if goal is not None:
            wps[-1]["kind"] = "goal" if wps[-1]["kind"] == "walk" else wps[-1]["kind"]
        return {"ok": goal is not None, "why": "" if goal is not None else why, "waypoints": wps, "nodes": [c[0] for c in chain],
                "cost": g[end], "expanded": expanded, "secs": time.time() - t0, "moved": moved,
                "dist": math.hypot(pos(end)[0] - X, pos(end)[2] - Z)}

    def _goal_nodes(self, X, Z, Y, tol, ytol, rad):
        """[(distance, node)] standable nodes within rad of (X, Z) (and |y − Y| <= ytol when Y is given)"""
        out = []
        r = int(math.ceil(rad / self.c)) + 1
        i0, j0 = math.floor(X / self.c), math.floor(Z / self.c)
        for i in range(i0 - r, i0 + r + 1):
            for j in range(j0 - r, j0 + r + 1):
                cx, cz = self.centre(i, j)
                d = math.hypot(cx - X, cz - Z)
                if d > rad:
                    continue
                for k, v in enumerate(self.levels(i, j)):
                    if Y is None or abs(v - Y) <= ytol:
                        out.append((d, (i, j, k)))
        return out

    def los(self, p, q, side=0.5):
        """straight walk p → q (world x, y, z) by the walk rule, sampled every 0.25 with ±side sideways clearance"""
        x0, y0, z0, x1, z1 = p[0], p[1], p[2], q[0], q[2]
        L = math.hypot(x1 - x0, z1 - z0)
        if L < 1e-6:
            return True
        n = max(1, int(L / 0.25))
        ux, uz = (x1 - x0) / L, (z1 - z0) / L
        hc = y0
        cur = None
        for t in range(1, n + 1):
            x, z = x0 + (x1 - x0) * t / n, z0 + (z1 - z0) * t / n
            for sd in ((0.0, side, -side) if side else (0.0,)):
                sx, sz = x - uz * sd, z + ux * sd
                out = {}
                for qx, qz in ((-sx, sz), (-(sx + 0.001), sz)):
                    self.me._collect(qx, qz, self.walls, out)
                s = sorted((h, a, ti) for h, a, ti in out.values())
                hx = self.plane(cur, sx, sz) if cur is not None else hc
                p_ = None
                for h, a, ti in s:
                    if hx - REACH_DOWN <= h < hx + STEP_UP:
                        p_ = (h, a, ti)
                if p_ is None or p_[0] <= self.deathh or p_[0] < hx - SNAP_DOWN:
                    return False
                if _slides(self.me.tris[p_[2]], p_[1]) or any(hx + STEP_UP <= h <= hx + HEAD for h, _, _ in s):
                    return False
                if sd == 0.0:
                    hcen, tcen = p_[0], p_[2]
            hc, cur = hcen, tcen
        return True

    def _pull(self, chain, frm):
        """string-pull the node chain to few waypoints: a walk run collapses while the straight line holds; every drop /
        jump keeps its take-off and landing as waypoints (with their heights)"""
        pts = []                                                   # (x, y, z, kind, extra)
        for n, kind, ex in chain:
            x, z = self.centre(n[0], n[1])
            y = self.levels(n[0], n[1])[n[2]]
            pts.append((x, y, z, kind, ex))
        out = [{"x": frm[0], "y": frm[1], "z": frm[2], "kind": "start", "ci": 0}]
        i = 0
        cur = (frm[0], frm[1], frm[2])
        while i < len(pts) - 1:
            j = i + 1
            if pts[j][3] in ("d", "j"):
                x, y, z, kind, ex = pts[j]
                tk = pts[i]
                if math.hypot(tk[0] - cur[0], tk[2] - cur[2]) > 0.3:
                    out.append({"x": tk[0], "y": tk[1], "z": tk[2], "kind": "walk", "ci": i})
                out.append({"x": ex[0], "y": ex[1], "z": ex[2], "kind": "drop" if kind == "d" else "jump",
                            "edge": [*chain[i][0], *chain[j][0]], "ci": j,
                            "from_y": tk[1], "dy": round(ex[1] - tk[1], 2), "dir": [round(ex[0] - tk[0], 2), round(ex[2] - tk[2], 2)]})
                cur = (ex[0], ex[1], ex[2])
                i = j
                continue
            # extend the walk run as far as the straight line from `cur` holds (cap 40 units; stop before a drop / jump)
            last = j
            for side in (0.5, 0.0):                               # along a walkway's edge (a landing spot) the ±0.5
                k = j                                             # clearance never holds: then the centre line alone
                while k < len(pts) and pts[k][3] == "w" and math.hypot(pts[k][0] - cur[0], pts[k][2] - cur[2]) <= 40:
                    if self.los(cur, pts[k], side):
                        last = k
                    elif k - last > 6:
                        break
                    k += 1
                if last > j:
                    break
            x, y, z = pts[last][:3]
            out.append({"x": x, "y": y, "z": z, "kind": "walk", "ci": last})
            cur = (x, y, z)
            i = last
        return out


def walk_graph(m, deathh=None, walls=False, cell=1.0, max_drop=60.0):
    return Walk(load(m), deathh, walls, cell, max_drop)


def plan_lines(P):
    """the plan as text lines (rd nav prints them)"""
    w = P["waypoints"]
    nd = sum(1 for p in w if p["kind"] == "drop")
    nj = sum(1 for p in w if p["kind"] == "jump")
    L = [f"mesh plan: {len(w) - 1} waypoints, {len(P['nodes'])} cells, ~{P['cost']:.0f} ticks, {nd} drops, {nj} jumps "
         f"({P['expanded']} expanded, {P['secs']:.1f}s)" + ("" if P["ok"] else f"; NO ROUTE ({P['why']}): to the nearest "
                                                             f"reachable cell, {P.get('dist', 0):.1f} from the goal")]
    if P.get("moved"):
        mx, mz, my, md = P["moved"]
        L.append(f"  (goal point off the floor: aimed at the nearest standable cell ({mx:.1f}, {my:.2f}, {mz:.1f}), {md:.1f} away)")
    for n, p in enumerate(w):
        if p["kind"] == "start":
            L.append(f"  0 start  ({p['x']:8.2f}, {p['y']:7.2f}, {p['z']:8.2f})")
            continue
        dy = p["y"] - w[n - 1]["y"]
        extra = ""
        if p["kind"] in ("drop", "jump"):
            extra = f"  {p['kind'].upper()} from y {p['from_y']:.2f} ({p['dy']:+.2f})" + ("  needs B" if p["kind"] == "jump" else "")
        elif abs(dy) > 1.0:
            extra = f"  level {dy:+.1f}"
        L.append(f"  {n:<2d} {p['kind']:5s}  ({p['x']:8.2f}, {p['y']:7.2f}, {p['z']:8.2f}){extra}")
    return L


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
    if len(sys.argv) > 2 and sys.argv[2] == "path":                  # MAP path X Y Z TX TZ [TY]: plan only (no game)
        a = [float(v) for v in sys.argv[3:]]
        W = walk_graph(int(sys.argv[1]))
        P = W.path((a[0], a[1], a[2]), (a[3], a[4]), a[5] if len(a) > 5 else None)
        print("\n".join(plan_lines(P)))
        return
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
