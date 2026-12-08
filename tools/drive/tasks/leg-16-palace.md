---
name: leg-16-palace
start: save:17667fb639ba7290
steps:
  - Path to the Palace entered (map 31, mapscript 34): scene == 1 and map == 31 and mapscript == 34 and st_ch5 == 1
  - Path to the Palace clear (script 34 sets clear = 4 when no actor is live): map == 31 and clear == 4
  - Crystal Hall entered (map 32, mapscript 35): map == 32 and mapscript == 35
  - both floating crystals broken while the barrel stands (props 0 / 1 kind 21 gone, flag 0x9dbe6bc = 1, barrel prop 2 state 0): map == 32 and s32(0x9ce398c - 0x1dc) != 21 and s32(0x9ce398c + 668 - 0x1dc) != 21 and s32(0x9dbe6bc) == 1 and s32(0x9ce398c + 668*2) == 0
  - barrel broken -> hidden chest revealed (prop 3 kind 8 state 3 -> 0): map == 32 and s32(0x9ce398c + 668*2) == 1 and s32(0x9ce398c + 668*3) == 0
  - Darkness Crystal (item 71) in the inventory: sum(s8(sbase+44)==71, s8(sbase+45)==71, s8(sbase+46)==71, s8(sbase+47)==71, s8(sbase+48)==71, s8(sbase+49)==71, s8(sbase+50)==71, s8(sbase+51)==71, s8(sbase+52)==71, s8(sbase+53)==71) == 1
  - Crystal Hall clear: map == 32 and clear == 1
  - Sealed Door entered (map 33, mapscript 36), hp kept: map == 33 and mapscript == 36 and hp >= 90
forbid:
  - dies: scene == 1 and hp <= 0
---
**Campaign leg 16 — Sealed Palace** (owner policy: agents play the game, route from the guides). Start = the chain save
**`save:17667fb639ba7290`** (`rd new leg16 --from save:17667fb639ba7290`, 1 s; title `.*150 A .*80 A` → Cozy Town f277, control). Elise **hp 96 / 96**,
Attack 64, Defense 13, Magic 5, M-Def 90, money 1140, `stone_cap` 4; equipped Soul Pendant (one full revival per dungeon trip) / Hallowed Charm /
Popular Charm / Silver Gauntlet; held Wooden Shield ×2, Strongarm Band. Sealed Palace stage damage multiplier **2.5** (mechanics.md [RD leg15]).

Read first: `docs/game/walkthrough.md` §5 Sealed Palace + "Ch5 town" `[RD leg15]`; `docs/game/side-content.md` Sealed Palace rows (Miracle
Charm, Darkness Crystal, Rocket Gloves); `docs/game/bosses.md` rows 5–7 (for later: the final run is NOT this leg); `docs/game/mechanics.md`
(damage, casts, 4-stone spells now unlocked); `tools/drive/tasks/leg-13-tempest.md` / `leg-14-wyvern.md` Results (stones from sword hits,
skeleton / bomb lessons, look-ahead). Leaving the town south edge → world map (scene 8) → the Sealed Palace point → Story Mode. Find each stage's
map id + mapscript (key `s32(0x9c5b01c + 6968*map)`, switch `0x4406b0`) and code-read its clear, forward exit, hidden-chest rule; add them to
`tools/drive/exits.json`.

Route (stages [EXE]: Path to the Palace → Crystal Hall → Sealed Door → then the final 3 boss stages):
1. **Path to the Palace:** jellyfish, red bombs, grey shield mushrooms, Gold Knight on the north bridge [DEV]. Hidden (Miracle Charm) needs every
   floating platform incl. far ones (Winged Boots — we have none): confirm from code whether it is reachable without them; skip if not.
2. **Crystal Hall:** 💎 **Darkness Crystal** (charged hit steals hp — the finale's key item): break both floating crystals (air-dash or magic),
   THEN the barrel guarded by a green fish where the stairs meet [DEV][NEO][CLAY]. Code-read the rule first. Worth real effort.
3. **Sealed Door:** 💎 Rocket Gloves (room empty, Aira not in the middle: walk to the blue diamond near the door, run back to the entrance)
   [DEV][NEO][CLAY]; code-read it. Approaching the door → Aira opens it (story) — STOP before entering the first boss stage (The Silhouette).
   Then decide (and say why): leave to the world map (Soul Pendant flag reset, hp refill) → town → equip the Darkness Crystal / Rocket Gloves
   (4 rows: what to drop?) → save in town (`rd save leg16` → report the `save:DIGEST`). Whether Story Mode then restarts at Path to the Palace
   (it did for Zephyran) matters for leg 17: check what the world map offers after the Sealed Door is reached (a stage row = Practice Mode —
   does the final run accept a Practice start?).

Refine / add step predicates as you go (one per stage clear / chest / item, each with its named state).
Split: if this leg passes ~40k frames of its own, stop at the next clean point (a stage entry or the town save) and report.

Tools: mesh-guided `rd nav` (levels / drops / jumps; `--plan-only`), `rd floor`, `rd heightmap [--png]`, `fight` / `chase` plan on the mesh and
skip unreachable targets at once, look-ahead `--look 30` (hits in flight), `fight --spare EXPR`, `fight --magic KIND ..` (4-stone casts now).
Rules: `tools/drive/DRIVER.md`. Name every state a step uses (`rd ram leg16 define …`; report address, meaning, validation).

Finish: `rd check leg16 tools/drive/tasks/leg-16-palace.md` PASS → `rd verify leg16` MATCH → LOOK at the end frame (do not file: the
orchestrator files `rd file leg16 leg-16-palace`). Report: runs, frames, each step's frame, map ids + scripts, chest rules, enemy types (hp,
element, damage at mult 2.5), end stats (hp / maxhp / Atk / Def / Mag / M-Def / money / items / equipment / stones), the save digest, looks,
`[RD leg16]` guide corrections, exits added, what the tool lacked.

## Result (driver, 2026-12-08): split at the Sealed Door entry (40,275 f)
Run `leg16` (from `save:17667fb639ba7290`) → end f40275 = Sealed Door arrival (map 33 at (0, −9.4, −123), hp 92 / 96). **Split rule hit:**
40k frames reached exactly at a stage entry, so I stopped there. Sealed Door, the town trip and the save are left for the next leg. No new
in-game save: `rd save` would return the start save. check PASS (8 steps), verify MATCH (wine, f40275 rng 4711c4ff sem 90eb9dbf3e4ec461).
Steps: 1 f519 · 2 f13483 · 3 f13962 · 4 f26987 · 5 f27238 · 6 f27552 · 7 f39289 · 8 f40235. Step 1 refined (map 31), steps 2–8 added.
World map: from town, `U` → point 5, `L` → **point 6 = Sealed Palace** (rows: Story Mode, Path to the Palace…), `R U` → point 7 (Survival?).
- **Path to the Palace** (map 31, mapscript 34 = 0x454480). Clear = 4 (banner 240). Exit `pz > 73`, back `pz < −422` → world map. 20
  actors (hp at ×2.5): type 55 ×6 (62.5, jellyfish, stone 100 %/hit, element 0), **41 ×5 red bombs** (200, el 0; **death blast 30 at the kill**,
  contact 1), 23 ×8 grey shield mushrooms (150; 2 on the floating platforms fell into the void), **78 Gold Knight** (500, el 4, Def 70). Bombs:
  a sword kill always costs the blast. 2 were killed with 1-stone lock-on casts, then 3 at once with **Meteor Impact** (3 yellow, f9278, no hp lost).
  Hidden chest (code): 7 platform points, each within 5 xz / 2 y. The 2 far ones (42, −113) / (−40, −94) are ~31 from the nearest reachable
  cell. Jump ~9, dash ~8, no air dash: **needs Winged Boots, skipped**. The other 5 flags were set (1 1 1 1 1 0 0).
- **Crystal Hall** (map 32, mapscript 35 = 0x454980). Clear = 1. Exit `pz > 161` (north upper ring), back `pz < −132`. 41 actors: 75
  eyeballs ×11 (262.5, el 2), 17 ×6 (200), 52 green fish ×5 (62.5, around the barrel), 23 ×4, 89 ×8 (150), 77 ×3 (212.5, el 3), **42 ×2
  water bombs** (200, el 1; **blast 41–45 at ~6 away**: killed by Fire Ball from ≥ 20 / Meteor), 78 ×1, 36 ×1 (500, el 4).
  💎 **Darkness Crystal (item 71) got.** Rule (code, confirmed): break both kind-21 crystals while the barrel (kind 4) stands → flag 0x9dbe6bc
  = 1, then break the barrel → chest prop 3 revealed at (−9.9, −24.3, 24) → one sword hit → A. The crystals are on islands
  (±79.5, −27.26, 0.14) that cannot be walked to. The prop hit window is 2.9 xz and from the crystal's y up to 29 above it, so a projectile at
  ledge height counts. **Unlocked Fire Ball** (flies straight, range > 90; lock-on only targets actors) from the inner ledges: east from
  (41.6, −9.3, 11.5), west from (−38.4, −13, 23.6) with `UL`. Facing snaps to 8 camera-relative directions, so the position does the aiming.
- **Sealed Door** (map 33, mapscript 36 = 0x454DB0; code only): 13 actors: type 19 ×3 (**2500**), 43 ×2 (150), 45 ×6 (62.5), 77 ×2.
  First story clear: no live actor and pz > 80 → door event (Aira), the doors open at script tick 510. The door clamps pz at 84 while shut.
  Through the door (`pz > 85`): slot +14302 == 0 → **map 37** (mapscript 40: 3 story scenes, then the first boss map, sets +14302 = 1); == 1 →
  map 34 directly. **Rocket Gloves chest:** clear flag 0x9dbe614 != 0 and pz > 68, then pz < −67. The story first clear never sets 0x9dbe614
  (only Practice sets it, = 2; the map init sets 1 when the stage's all-killed byte +15060+36 is already set). So the chest cannot appear on the
  first story visit: use a revisit (back to map 32, forward again) or Practice Mode.
- End f40275: hp 92 / 96, Atk 64, Def 13, Mag 5, M-Def 90, money 1730, stones 0, inventory 16 16 40 2 27 50 26 **71** (inv_n 8), equip
  Soul Pendant / Hallowed Charm / Popular Charm / Silver Gauntlet. Slot +14960/+15060 bytes for 34 and 35 = 1.
- Looked (win): f40275 (Sealed Door stairs, Chante, HP 92/96), f27560 (opened chest, 'Darkness Crystal' banner, 2 eyeballs), f27040.
- Tool lacks: (1) savestate pool exhausted mid-fight → `rd fight` looped 249–318 zero-second searches without saying why (a later
  `play` showed `err savestate pool exhausted`; `rd stop` + rebuild fixed it). (2) `rd nav` to the revealed chest on the flat lower floor
  of map 32 failed ("not controllable" during `chest_reveal`, then "open set empty"); a plain `rd walk --no-nav` went straight there.
  (3) `rd fight` can't kill death-blast enemies safely: it refuses or eats the blast, and `--magic` uses 1-stone casts only (6 dmg). A
  "kill from ≥ R away" option or 3-stone casts would help. (4) No aim helper for unlocked shots at props (I brute-forced 8 directions ×
  position).
