---
name: leg-06-town-aquan
start: leg-05c-crab
steps:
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
