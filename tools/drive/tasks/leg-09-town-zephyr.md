---
name: leg-09-town-zephyr
start: save:da9f18de51aec3d2
steps:
  - save loaded, in town (title > Start Game > slot 1 = the Ch4 save): map == 0 and scene == 1 and st_ch4 == 1
  - Zephyran Ruins stage 1 (Forest of Miasma) entered (map index = stage.idx order: 23 = Zephyran 4-1): map == 23
  - Forest of Miasma cleared (clear banner running): map == 23 and clear != 0 and banner > 0
  - stage 2 (Emperor-Bug's Tomb) entered: map == 24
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
