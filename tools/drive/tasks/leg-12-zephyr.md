---
name: leg-12-zephyr
start: leg-11-zephyr
steps:
  - Engine Room (map 26) cleared: map == 26 and clear != 0
  - The Tempest (map 27) entered: map == 27
  - The Tempest cleared: map == 27 and clear != 0
  - Mountain Summit (map 28) entered: map == 28
forbid:
  - dies: scene == 1 and hp <= 0
---
**Campaign leg 12** (owner policy: agents play the game, route from the guides). Start = leg 11's filed scenario
(`rd new leg12 --from leg-11-zephyr`: 54,749 f from `save:da9f18de51aec3d2`, ~55 s replay; Engine Room `map` 26 (mapscript 29 = `0x453180`)
entered 40 ticks ago, Elise **hp 23 / 52**, 0 stones, `stone_cap` 3, money 5990, Attack 64, 33 actors). Route = `docs/game/walkthrough.md` §4
Zephyran Ruins items 4–5 (read every `[RD …]` note in `docs/game/*.md` — `[RD leg11]` is new —, `docs/game/side-content.md` Engine Room /
The Tempest rows, `docs/findings/field-state.md`, `docs/findings/map-exits.md`, `tools/drive/tasks/leg-11-zephyr.md` Result; `rd exits leg12`
per map: maps 26 / 27 exits were code-read by leg 11 (walk coordinates unknown: fill them in). Map 28 (Mountain Summit) = the Aeolian Wyvern
boss stage: code-read its forward exit / clear only, do NOT start the fight (leg 13).

**Hp:** 23 / 52. The world-map refill means Story Mode → map 23 and walking 23 → 24 → 25 → 26 again (whether 24 / 25 start with their exits
open is unchecked): only if hp gets below ~15 and fighting on is clearly worse — compute and say so. Prefer `fight --hp-floor N`, heal drops
(`rd pool obj`), and `--magic` with stones. Check the pause menu / inventory for a heal item or a charm you could equip (`docs/game/mechanics.md`
item table; guide: "wear charms" vs the strong eyeballs) and say what you found; equip only if it is clearly better.

1. **Engine Room (`map` 26, 33 actors):** type 27 slimes ×12 (60), type 75 ×13 (210; likely the strong eyeballs), 76 ×5 (130), bombs 43 ×2,
   type 25 ×1 (not counted by the clear). Exit on the top level (`px > 72` once cleared): entrance path down → south stairs → gear platform →
   stairs up [LYNX]. Optional (worth one try): the hidden enemy on top of a pillar by the cogwheel platform = the type 25; lock on + magic kills
   it → hidden chest → Hallowed Charm [WUR][NEO]. Name the enemy types you identify; measure an element if a cast does 0.
2. **The Tempest (`map` 27):** confusing loop; jump down to the lower level (left at fork 1, straight at fork 2, jump by the stairs on the
   left); giant green bomb east of the bottom (high hp, lightning columns); skeletons = endless (revive unless magic). Clear → forward exit
   `pz > 287` → `map` 28. Optional: Eskimo Shoes chest = reach within 8 of (−62, 257) at py > 87 before stage timer `0x9b272b4` hits 1800
   (30 s from entry; NEO says Speed + Winged Boots are needed, which we lack): one search attempt from the entry savestate at most, then move on.
3. Stop ~40 ticks after arrival at Mountain Summit (`map` 28).

Tools (new since leg 11): `fight --max-drop 6` (default: the chase stops and skips the slot on a fall below the start / target height — the
leg-11 void pits); progress lines print `damage N` ("found" = a death or ≥ `--chunk` damage, not a kill); `pool obj` / `chase --pool obj` /
the stone fetch ignore objects fallen into the void. `nav --leave-to EXPR`. Climbs between levels: `rd search --score py --goal "py > N"`
found them in ~20 s where `nav --y` timed out (leg 11). No height map: look at pictures early when the route is vertical.

Split: if this leg passes ~35k frames of its own (total ~90k), stop at the next clean stage entry and report.

Rules: `tools/drive/DRIVER.md`. Name every state a step uses (`rd ram leg12 define …`; report address, meaning, validation).

Finish: `rd check leg12 tools/drive/tasks/leg-12-zephyr.md` PASS → `rd verify leg12` MATCH → LOOK at the end frame (do not file: the orchestrator
files `rd file leg12 leg-12-zephyr`). Report: runs, frames, each step's frame, named state, enemy types (hp, element, damage), end stats (hp /
maxhp / money / items / equipment / stones), looks, guide corrections (`[RD leg12]` lines), exits added, what the tool lacked.
