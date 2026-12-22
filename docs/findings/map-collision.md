# Map collision: geometry files, floor query (2026-12-08)

Code-read from the Steam exe, then checked against retail (`rd scan` of filed legs: see the end). Tool:
`tools/drive/mesh.py` (`rd floor`, `rd heightmap`).

## Files
- `stage.idx` (parser `FUN_004619a0`): record index = order of `stage:` lines (`/`-lines skipped); the `stage:X-Y` id
  goes to `dword_9C5B01C[1742*i]` (a separate table, 1-4 → 5 ..), the record index is `map` (`0x9b272dc`). Each `map:`
  line (up to N per record, count `+0x1a2c` of the 6968-byte record) = one text DirectX `.x` file, drawn (`FUN_0045efa0`)
  AND read for collision (`FUN_0045e6d0(path, part)`) by the map loader.
- `FUN_0045e6d0` is retail's own line-based reader (not D3DX): leading spaces trimmed (not tabs); the first `Frame ` line
  only arms it (`Frame_World`'s matrix is never read); each later `Frame ` line → its next 4 lines = FrameTransformMatrix
  rows (local only, no nesting composition); next `Mesh ` → vertex count, vertices transformed by that matrix
  (`FUN_00480049` = D3DXVec3TransformCoord, row vector), faces (first 3 indices only), MeshMaterialList, then the
  `{name}` references → face attribute by name prefix: `mizu` 5, `gake` 1, `toumei`/`kabe` 7, `yuki_` 6, `dame`/`Plane` 2,
  `hit` 3, `nohit` 4, `tree` 8, `crystal` 15, `kusa_02` 10, `taimatu` 11, `takara` 13, `taru` 12, `shokudai` 14,
  `kusa` 9, else 0. `xfile/BalenaS/balena.x` gets two extra rotations (no stage uses it).
- Audit (`mesh.py audit`): over all 119 stage files (maps 0–44) every outer frame is identity, every face a triangle, and
  each mesh's matrix is its own frame's: retail's reader = the D3D hierarchy for every shipped map.
- `FUN_0042e380` → triangle records (152 bytes, `FUN_0042e900`): vertices (a, c, b), plane n = e1 × e0, bbox x/z ±10,
  y −10 / +30; attr 4 dropped; split into ≤ 4 quadrant parts per file (culling only).

## Floor query `FUN_0042ebd0(x, y, z, out)`
- Q = (**−x**, y + 1.5, z): **world x = −mesh x** (y, z as in the file).
- A triangle counts when Q is in its bbox, attr ∉ 8..15 (props), attr 7 only while `0x9b27418` (script flag) is set,
  Q on the plane's positive side, Q inside in x/z (one-sided edge test: only up-facing surfaces); the highest wins.
  Attr 5 / 6 set water / snow flags (`out+24`), never the floor. Nothing within 5 below → retries at (x+e, z),
  (x+e, z+e), (x, z) [kept], else (x+e, z+e); e = 0.001. So reach = surfaces ≤ 1.5 above Q's y and ≤ ~28.5 below.
- Player (`FUN_00440890`): query at (new x, **previous y**, new z); then y += vy; y ≤ floor, or vy ≤ 0 and y < floor
  + 0.5 → y = floor (step-down snap 0.5). On the floor with |n_y| < 0.5 or attr 1 / 2 / 7 → slides along the normal.
  Actors (`FUN_0042c860`): query at (x + vx, y, z + vz).

## Retail check [RD 2026-12-08]
Every tick with `scene == 1 and vy == 0` on two consecutive ticks (one tick only = jump apex / landing), xz step ≤ 2
(else a script placed her: respawn), first tick on a map skipped (spawn: py = startpos before the snap); replays of
leg-08b (maps 0–7, 9–14, 16–21: 266,708 ticks) and leg-13 (0, 23–28: 90,146) + a map-28 walk (923):
`Mesh.floor(px, previous py, pz)` == `py` on all 357,777, max error 4.3e-5, 0 misses. Not visited: 8, 15, 22, 29–44.
Wall flag: map 17 (3-2, 10 `toumei`/`kabe` faces) had `0x9b27418` set on 637 samples, 184 of them standing on attr-7
faces (without the flag rule: 184 misses); maps 20 / 25 set it too.

## Player motion (measured) [RD 2026-12-08]
From the code, with all cases: `../engine/heroine.md`. On the ground the push is 0.1 a tick (full speed on the 4th tick); the slow start measured here is the row "air" (0.03 a tick,
friction 0.99): on that deck she counted as airborne.
`rd play t25 "B U*60" --watch px,py,pz,vy` on map 25's deck (y 29.13): walk 0.3 / tick, from standing +0.03 / tick (0.03 ..
0.3 at tick 10); jump: vy0 0.63, then per tick vy −= 0.03, y += vy, vy *= 0.95 (y steps 0.6, 0.54, 0.483 ..; apex +3.896 at tick
14, back at the take-off height tick ~31; terminal fall 0.6 / tick); landing by the rule above. Used by `mesh.py` `Walk` (drop
/ jump edges). Not read from code yet (lead: `FUN_00440890`).
Side collision exists and is not ported: a 1.56–1.66 curb beside a ramp stalls a walk (map 27, x 67–69 z 29–31; x −18..26 z 91–93)
even where the floor query alone would step onto it.

