---
name: leg-06-town-aquan
start: leg-05c-crab
steps:
  - Aira's Ch3 event seen (iv3_4; st_aira3 = save slot +14280, town script gate +14277 == 1 and +14287 == 0): map == 0 and st_aira3 == 1
  - Ferromin bought at Aira's (1000; max HP +10 on purchase, hp refilled): map == 0 and maxhp == 40 and money == 1950
  - Elma's Ch3 church scene seen (door (23, 42); st_church = +14275 first visit, st_church3 = +14279 Ch3 scene): map == 0 and st_church == 1 and st_church3 == 1
  - Strongarm Band (item 40) + 2 Wooden Shields equipped (eq_s1..3 = save slot +13876 + 4i): map == 0 and eq_s1 == 16 and eq_s2 == 40 and eq_s3 == 16
  - Aquan Ruins stage 1 (Wetlands) entered (map index = stage.idx order: 16 = Aquan 3-1): map == 16
  - Wetlands cleared (clear banner running): map == 16 and clear != 0 and banner > 0
  - stage 2 (Bridge to the Ruins) entered: map == 17
forbid:
  - dies: scene == 1 and hp <= 0
---
**Campaign leg 06** (owner policy: agents play the game, route from the guides). Start = leg 05c's filed scenario
(`rd new leg06 --from leg-05c-crab`: town, **Ch3, playing as Elma** (pink hair), f215649, hp 30 / 30, money 2950, 0 stones,
Wooden Shield ×2 equipped, inventory + item 40 (unknown: name it if cheap)). Route = `docs/game/walkthrough.md` "Ch3 town" + §3 Aquan
Ruins item 1 (read every `[RD …]` note in `docs/game/*.md`, `docs/findings/field-state.md`, `docs/findings/map-exits.md`,
`tools/drive/tasks/leg-04-town-ignan.md` — the Ch2 town leg: story bytes, Aira's shop, world map, the same pattern).

1. **Ch3 town as Elma:** ⚠ visit **Aira** now (her Ch3 event must be seen to shop this chapter; missable) — name its story byte (ram
   mark / diff around it, like `st_aira2` = +14274). ⚠ **Church** visit as Elma = a scene only reachable now: find the church (town
   map, `rd exits`), see the scene, name its byte. Elma's differences from Elise (spells up to 3 stones, stats): record what you see.
   Shopping: only if cheap and useful for the Aquan bosses (`bosses.md` #3 Electrojelly is weak to fire; Aquan enemies) — say what
   you bought and why. Insert step lines for the town events you confirm (before the map-16 step), predicates on named bytes.
2. **World map → Aquan Ruins → Story Mode → Wetlands (`map` 16):** yellow fish (dash, paralysis), red fish (jump); hit from the side.
   Clear → forward exit (code-read it from the map script `0x4406b0` case for map 16, add to `exits.json`) → Bridge (`map` 17). Stop ~40
   ticks after arrival.

Split: past ~50k frames at a clean stage entry.

New since leg 05 (`tools/drive/DRIVER.md`): `rd pool R [actor|obj|prop|haz]`; savestates (undo, checkpoints) now **survive** a search's
re-anchor (no more replays from boot after a big search); `search` refuses at once if `--avoid` already holds, and a tick where the
goal and `--avoid` both hold no longer counts as a goal.

Rules: `tools/drive/DRIVER.md`. Name every state a step uses (`rd ram leg06 define …`; report address, meaning, validation).

Finish: `rd check leg06 tools/drive/tasks/leg-06-town-aquan.md` PASS → `rd verify leg06` MATCH → LOOK at the church scene and the end
frame (do not file: the orchestrator files `rd file leg06 leg-06-town-aquan`). Report: runs, frames, each step's frame, named state,
end stats (hp / maxhp / money / items / equipment / stones), Elma's stats, looks, guide corrections (`[RD leg06]` lines), exits added,
what the tool lacked.

## Result (2026-12-07, run `leg06`, f215649 -> f242028, 26,379 frames)
Steps: Aira Ch3 event f215859 (iv3_4 ends f216417) · Ferromin f216685 · church scene f217189 (ends f218007) · equip f218311 ·
Wetlands f218919 · clear f241273 · Bridge (`map` 17) f241988; end 40 ticks later.
- Town: Aira's door point is (−34, −14.2) r 4: the event leaves Elma at (−30, −14.2) = distance 4.0 (not < 4): step in before the
  next `A`. Ch3 stock: Leather Gloves 5000, Tough Gloves 10000, Focus Staff 3000, Magician's Staff 5000, Wooden Shield 2000 (doubled
  price carried over), Big Shield 8000, Popular Charm 6000, Water Crystal 20000, Ferromin 1000, Ferromin G 5000, Ferromin FX 10000.
  Ferromin: max HP +10 (30 -> 40) and hp refilled at once on purchase; next price 2000.
- Church = the (23, 42) door (the "map-info" door; scene 11 = the priest's chest-location info, paid with max HP): scene iv8_3.
- Item 40 = Strongarm Band (crit rate up; item.txt line 040, equip list name). Equip rows = save slot +13876 + 4i (row 1 was empty;
  leg04's `equip0..2` = +13880.. are rows 2..4). Elma stats = Elise's (Atk 24, Def 43 with 2 shields, Magic 5, M-Def 10): same save-slot
  fields. Stones per cast = int16 slot +38 (`stone_cap`, code 0x471280 cast loader) = 3; already 3 at f215000 (after the Crab, before
  Ch3 town), 2 at new game (+36 / +38 = 0x00020002): when it rose (Crab kill?) not pinned; not Elma-specific as far as shown.
- Wetlands (68 actors): sword 9 per hit on types 50 / 53, ~14 on type 1; a 1-stone red Fire Ball or green Thunder Ball killed any type
  (75 hp included) in one cast; blue Aqua Splash did 0 to a type 50 and yellow casts never killed. Hits 8–12 at Def 43. Sword hits
  drop stones, magic kills drop coins. Exit: a low ledge at z 306.8 (x ~36..48): jump it.
