---
name: leg-12-zephyr
start: leg-11-zephyr
steps:
  - Engine Room (map 26) cleared: map == 26 and clear != 0
  - The Tempest (map 27) entered: map == 27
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

## Result (driver, 2026-12-08) — split at The Tempest entry
Run `leg12` (from `leg-11-zephyr`, replay 54 s) → end f83420 (28,671 f this leg). Split at the map-27 entry: The Tempest = 41 actors,
all counted by the clear (13 skeletons = 13 magic killing blows, giant bomb type 84 1000 hp); the Engine Room alone took 28k f, so the
next clean entry (map 28) would land far past ~90k. Steps 3–4 (Tempest clear, map 28) move to leg 13. check PASS (2 steps), verify MATCH
(wine, f83420 rng 133877f5 sem 0fb14a7aa18b3d31). Steps: 1 f82751 (map 26 `clear` = 1, banner 120) · 2 f83380 (map 27 at (0, −1, −220);
crossed px 72.32 at (72.3, 83.57, −4.79) f83379).
- **Engine Room** (map 26, 0x453180): slimes type 27 ×12 (60; ~30 per sword hit, hit 2), eyeballs type 75 ×13 (210, fly ~6 above the floor
  under them and follow Elise down; **hit 30 at M-Def 10 = one-shot at hp 23**, 16 with the Hallowed Charm (M-Def 55)), type 76 ×5 (130,
  flying), bombs 43 ×2 (120; blast 17, kill blast 2), type 25 ×1 (120, pillar top). Spell damage (1 stone, locked on): blue on 75 = 76–78 /
  44, green on 75 = 49, yellow on 75 = 2×10 (weak), green on 76 = 43, blue on 25 = 79, blue on 43 = 74. No 0-damage cast seen.
- Heal: a food drop picked up during a 76 fight, hp 21 → 51 (f61786, +30). No heal item / charm was held at the start (inventory 16, 16,
  40 Strongarm Band, 53, 2).
- **Hallowed Charm** (hidden chest, `chest26` = prop 6 state): type 25 killed f73222 → reveal → chest at (11.78, 24.58, 27.89) opened by one
  hit f73583 → item (obj kind 34) taken f73703 (`inv_n` 6, id 27). **Equipped** in row 2 instead of the Strongarm Band (pause › Equipment ›
  D A (row 2) › D ×5 › A): `eq_s2` 40 → 27, M-Defense 10 → 55 (pause screen); halves the eyeball hit.
- Layout (heights): entrance walkway y 34.8 (−47, −115) → west walk x −66..−88 to z ~25; bottom floor y −2.6 (void pits below: fall = −3 hp,
  respawn at the entrance); south stairs from the bottom (−1, −39) up to (−7, 20, −58); cogwheel platform y ~26 around (2, 0) (falls easily);
  pillars (0, 26.2, 15) / (11.4, 25.9, 13.5) → narrow north walkway (11.6, 25.3, 26.6) (the chest); stairs → (−2, 42, 63) → top floor y 59.8
  (corridor x −72..12, z ~25 / −4); ramp at z ~−3 from (−48, 59.8) east up to (6, 83.57, −2); upper platform y 83.57 x 8..37 z −16..−7 → exit
  corridor east at z ~−5 to px 72. Bomb 31 hovers at y ~86–88 above the upper platform (activates within ~34): reached only from the ramp top.
  Climbs found by `rd search --score py` (nav --y failed: no height map).
- Named: `chest26` (`s32(0x9ce398c + 668*6)`, map 26 hidden chest prop state: 3 hidden → 0 revealed f73222 → 2 opened f73583).
- End (f83420): **hp 43 / 52**, money 6280 (+290), stones 0, `stone_cap` 3, inventory + Hallowed Charm (`inv_n` 6), equip 16 / 27 / 16 / 2
  (Attack 64, Def 43, M-Def 55); slot +14960+29 = +15060+29 = 1. Map 27 timer `0x9b272b4` = 40 at the end (Eskimo Shoes chest needs < 1800:
  not attempted; leg 13 starts with ~1760 ticks left).
- Map 27 on arrival (41 actors): skeletons 3 ×13 (160), eyeballs 75 ×10, type 76 ×9, bombs 43 ×5 (some at y 99–124), slimes 27 ×2, type 84
  ×1 (1000 hp at (−191, −19.7, 110): the giant bomb). The clear counts every live actor (no exclusions).
