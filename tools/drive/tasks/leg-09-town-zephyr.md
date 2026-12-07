---
name: leg-09-town-zephyr
start: save:da9f18de51aec3d2
steps:
  - save loaded, in town (title > Start Game > slot 1 = the Ch4 save): map == 0 and scene == 1 and st_ch4 == 1
  - Elma's Ch4 door event (letter 'I'll be waiting at the Zephyran Ruins'; town script 0x447eb0 sets st_elma4 = slot +14288 and st_zephyr = +14263 = world-map point 5): map == 0 and event == 1 and st_elma4 == 1 and st_zephyr == 1
  - 4th equip slot = Silver Gauntlet (eq_s4 = slot +13888 = item 2; pause > Equipment shows Attack 24 -> 64): map == 0 and eq_slots == 4 and eq_s4 == 2
  - Zephyran Ruins stage 1 (Forest of Miasma) entered (map index = stage.idx order: 23 = Zephyran 4-1, mapscript 26 = 0x4522d0): map == 23
  - both hives destroyed (actor type 30, 400 hp; 0x4522d0 spawns bees, type 18, while one lives): map == 23 and count(actor) > 0 and count(actor, a_type == 30) == 0
  - Forest of Miasma cleared (clear banner running): map == 23 and clear != 0 and banner > 0
  - stage 2 (Emperor-Bug's Tomb) entered (forward edge px < -73 and pz > 0, open on clear): map == 24
forbid:
  - dies: scene == 1 and hp <= 0
---
**Campaign leg 09 — the first leg chained by a save** (owner policy: agents play the game, route from the guides). Start =
**`save:da9f18de51aec3d2`** (the in-game save leg 08b made in Ch4 town, f330901; not in git: `$CHF_EPHE/saves/`):
`rd new leg09 --from save:da9f18de51aec3d2`, then the title: `rd play leg09 ".*150 A .*80 A .*400"` (Start Game → slot 1 = the save) → town
~f278 (tested on the leg-1 save; confirm here). The run is then only ~1k frames long: replays / `rd check` / `search -j` are fast again.
State at the save: hp 52 / 52, money 4360, 0 stones, `stone_cap` 3, equip Wooden Shield / Strongarm Band / Wooden Shield / empty (`eq_slots` 4),
inventory + Music Box + Silver Gauntlet (item 2, Atk 40, not equipped). Who is playable in Ch4 (Elise again? the save screen showed Elise +
Chante): say what you see. Route = `docs/game/walkthrough.md` "Ch4 town" + §4 Zephyran Ruins item 1 (read every `[RD …]` note in
`docs/game/*.md`, `docs/findings/field-state.md`, `docs/findings/map-exits.md`, `tools/drive/tasks/leg-08b-jelly.md` Result).

1. **Ch4 town:** Chante flies to Aira's → Elma's house (across town from Aira's) → the Zephyran Ruins open on the world map (name the story
   bytes, like `st_ignan`). **Equip the 4th slot**: the Silver Gauntlet (Atk 40) — say what Attack becomes. Shopping only if cheap and useful
   (Aeolian Wyvern = weak earth / yellow; the Zephyran enemies). Insert step lines for the events you confirm (before the map-23 step).
2. **World map → Zephyran Ruins → Story Mode → Forest of Miasma (`map` 23):** green slimes with long poison mist (attack from behind); green fish
   in the west lake. Clear → forward exit (code-read it from the map script `0x4406b0` case for map 23 — mapping: map 16..22 → case 18..24, so
   map 23 → probably case 26: check) → Emperor-Bug's Tomb (`map` 24). Stop ~40 ticks after arrival.

Split: past ~50k frames at a clean stage entry.

Rules: `tools/drive/DRIVER.md` (incl. `rd save` / save starts). Name every state a step uses (`rd ram leg09 define …`; report address, meaning,
validation).

Finish: `rd check leg09 tools/drive/tasks/leg-09-town-zephyr.md` PASS → `rd verify leg09` MATCH → LOOK at the end frame (do not file: the
orchestrator files `rd file leg09 leg-09-town-zephyr`). Report: runs, frames (and how long the replays / check took now), each step's frame,
named state, end stats (hp / maxhp / money / items / equipment / stones / Attack), who is playable, looks, guide corrections (`[RD leg09]`
lines), exits added, what the tool lacked.

## Result (driver, 2026-12-07) — complete
Run `leg09` (from `save:da9f18de51aec3d2`) → end f14007 (14,007 f, no split). check PASS (7 steps), verify MATCH (wine, f14007 rng 64e282eb
sem f77d53ecb7bbd734). Save start: `rd new` 0.7 s, title → town 1.4 s (scene 1 f277, control at (0, −40)), `rd check` ~5 s, `rd verify` 17 s,
`rd look` (win) 10–25 s. Steps: 1 f277 · 2 f910 (Elma's door; event closes f1659) · 3 f2841 (Silver Gauntlet in row 4) · 4 f3250 (map 23)
· 5 f9610 (hives dead) · 6 f13476 (clear) · 7 f13967 (map 24 at (0, 2.4, −107)).
- **Ch4 town:** Aira's door → the shop directly (the Aira scene was leg 08b's 3rd town event). Elma's door (A at (40.87, −4.60)) → event
  `sub_447400(4, 4, 1)`: Chante + Elise find Elma out, her letter "I'll be waiting at the Zephyran Ruins. What you seek is there." Sets
  `st_elma4` (slot +14288) and `st_zephyr` (+14263 = world-map point 5) at f910 (watch; code 0x447eb0 gate +14287 != 0 and +14288 == 0).
  World map from town: one `U` → `wm_point` 5 → A → 'Story Mode' / 'Forest of Miasma' → A → map 23 (mapscript 26).
- **Playable:** Elise (sword; brown hair, portraits `elize_*`) + Chante. Elma is gone (the letter).
- **Shop (Ch4, 11 items):** Tough Gloves 10000, White Gauntlet 30000, Magician's Staff 5000, Big Shield 8000, Popular Charm 6000, Hallowed
  Charm 20000, Cat Statue 5000, Water Crystal 20000, Ferromin G 5000, Ferromin FX 10000, Ferromin R 20000. Cheapest 5000 > money 4360:
  **nothing bought**. Leave: B (to the top row), R ×3 → EXIT, A. `P` right after leaving was ignored; `.*30 P` worked.
- **Equip:** pause › Equipment › D ×3 (row 4, empty) › A › D ×4 (Silver Gauntlet) › A: `eq_s4` (slot +13888) −1 → 2, **Attack 24 → 64**
  (pause screen; Def 43, Mag 5, MDef 10 unchanged).
- **Forest of Miasma** (`map` 23, script 0x4522d0): 36 actors on arrival: type 2 ×9 (caterpillars, 120 hp; hit Elise 9), type 16 ×16
  (mushrooms, 80; hit 2), type 30 ×2 (hives, 400, at (28, 6.8, 53) / (29.2, 6.8, 77)), type 27 ×6 (60, move as a pack; hit 2 from ~9 away = the
  poison mist), type 52 ×6 (fish, 50, lake x 58..83 z 101..119 h −2; hit 1). Bees type 18 (30 hp, hit 2) respawn up to 4 while a hive lives.
  Sword at Atk 64: 62–68 per hit on caterpillars (160 once: crit?). Elements not measured. Clear (no live actor) f13476; the forward edge =
  `px < −73 and pz > 0` (clamped until clear), crossed at (−73.05, 0, 88.3) f13950 → map 24 f13967.
- Map 24 (mapscript 27, inline case): 41 actors: type 52 ×30 (50), type 2 ×6 (120), type 23 ×4 (120), type 43 ×1 (120).
- **End (f14007):** hp **4** / 52, money 4870 (+510 coins), stones 0, `stone_cap` 3, inventory Wooden Shield ×2, Strongarm Band (40), Music
  Box (53), Silver Gauntlet (2) (`inv_n` 5); equip 16 / 40 / 16 / 2; slot +14960+26 and +15060+26 = 1. hp went 52 → 4 by 48 one-at-a-time
  hits accepted by `rd fight --hp-budget 3..10` (caterpillars 9 ×3, the rest 1–3). ⚠ The next leg starts at hp 4 in a 41-actor stage: back
  exit (pz < −117 → map 23) / world map → town refills hp (leg02 note) — check before fighting.
- Looked (win real-device): f1222 (Elma's letter, Chante + Elise), f3702 (caterpillar crowd, 68 / 62 / 160), f13926 (exit wall corner,
  minimap red exit marker), f13500 (last kill), f14007 (Emperor-Bug's Tomb arrival, fossil skull, hp 4 / 52, 4 equipment icons).
