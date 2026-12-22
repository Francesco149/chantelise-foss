# Map collision: how the reader and the floor query were checked against retail (2026-12-08, cut 2026-12-22)

The rules themselves: the reader's layout in [../formats/models.md](../formats/models.md#the-collision-readers-assumptions), kinds and mesh in [../formats/map-files.md](../formats/map-files.md#the-collision-mesh), floor and
walls in [../engine/maps.md](../engine/maps.md#the-ground), how she stands, slides and falls in [../engine/heroine.md](../engine/heroine.md#moving). In one line: query point (−x, y + 1.5, z), the highest up-facing triangle
whose box (x/z ± 10, y − 10 / + 30) holds it; kinds 5, 6, 8..15 never floor, 7 only while `0x9b27418` is set (floors and walls by script). Tool: `tools/drive/mesh.py` (`rd floor`, `rd heightmap`).

## Files
- Audit (`mesh.py audit`): over all 119 stage files (maps 0–44) every outer frame is identity, every face a triangle, and
  each mesh's matrix is its own frame's: retail's reader = the D3D hierarchy for every shipped map.
- So reach = surfaces ≤ 1.5 above the asked y and ≤ ~28.5 below.
- The query her step makes (in `FUN_0046ce40`, the port's `her_walk()`): at (new x, **previous y**, new z). Actors (`FUN_0042c860`): at (x + vx, y, z + vz).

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
/ jump edges).
`mesh.py` knows no walls (her 24 feelers: `../engine/heroine.md`): a 1.56–1.66 curb beside a ramp stalls a walk (map 27, x 67–69 z 29–31; x −18..26 z 91–93)
even where the floor query alone would step onto it.
