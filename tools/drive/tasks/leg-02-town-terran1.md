---
name: leg-02-town-terran1
start: leg-01-plains
steps:
  - town free roam, villager talks done (type 10 then type 9 set their story bytes; speech bubbles, event stays 0): map == 0 and u8(sbase + 14253) == 1 and u8(sbase + 14252) == 1
  - Aira's door story event (morning after the bed): map == 0 and event == 1 and u8(sbase + 14268) == 1
  - Elma's door (44.2, -4.2) "CURRENTLY OUT" event: map == 0 and u8(sbase + 14269) == 1 and u8(sbase + 14260) == 1
  - world map, Terran Ruins point picked, Story Mode submenu open: scene == 8 and s32(0x9e88928) == 2 and s32(0x9e88930) == 1
  - Terran Ruins stage 1 (Path to the Ruins) entered: map == 2
  - first damage taken: map == 2 and hp < maxhp
  - stage 1 cleared (no live actor): map == 2 and clear != 0
  - stage-clear banner over, control back: map == 2 and clear != 0 and s32(0x9b27404) == 0 and s32(0x9b27408) == 120
  - stage 2 (Ruined Main Gate) entered through the forward exit: map == 3
forbid:
  - dies: scene == 1 and hp <= 0
---
**Campaign leg 02** (owner policy: agents play the game, route from the guides). Start = leg 01's filed scenario
(`rd new leg02 --from leg-01-plains`: Cozy Town, Elise under control, game saved, f18069). Route =
`docs/game/walkthrough.md` §Ch1 town + §1 Terran Ruins step 1 (read every `[RD …]` note in `docs/game/*.md`,
`docs/findings/field-state.md`, `docs/findings/map-exits.md` first).

1. **§Ch1 town:** talk to the villagers (all 5, each conversation to the end: the guides conflict on which are
   needed), back to Aira's (the shop door is a story door too), then the fortune-teller's house → the world map
   shows Terran Ruins. `rd exits` lists the town doors and which are open now (they open on story bytes
   `u8(sbase + 142xx)`); name the story bytes each step sets (`rd ram mark/diff` on the slot range
   `sbase + 14252 .. sbase + 14320`). Villagers = actors in the `actor` pool (find their types / positions).
2. **World map** (`scene` 8: town south edge `pz < −50`): pick Terran Ruins, Story Mode → `map` 2. Name the world-map
   cursor / menu state you use.
3. **Terran Ruins stage 1 (Path to the Ruins):** blue slimes, caterpillars. Let one enemy hit land (`hp < maxhp`:
   first damage ever observed: validates `hp`). Kill every enemy (`clear` turns 1, `count(actor) == 0`), take the
   forward exit (`rd exits`: `pz > 128`) → `map` 3. End the leg on arrival in stage 2 (save not possible mid-ruin as a
   reload point: a save in a dungeon reloads at the world map, so don't bother).

Optional when cheap: buy a Wooden Shield (500 pix of 570) at Aira's shop (scene 6): name the shop cursor / money
change. Exercise rows (`docs/game/exercise-checklist.md`): E-rows for town talks / shop, F7 (hp drop), F9 (stage clear
→ exit).

Rules: `tools/drive/DRIVER.md` (call budget, the loop, input bits). Name every state a step uses (`rd ram leg02
define NAME …` in the run's vars; report address, meaning, how validated). Steps are ordered predicates over named
state: replace / add step lines here as you learn the state (labels stay human-readable; keep the five given steps).
Split (`leg02b`) past ~50k frames at a natural boundary.

Finish: `rd check leg02 tools/drive/tasks/leg-02-town-terran1.md` PASS → `rd verify leg02` MATCH → LOOK at a picture of
the end (do not file: the orchestrator files `rd file leg02 leg-02-town-terran1`). Report: runs, frames, each step's
frame, named state (address, meaning, validation), end stats (hp / maxhp / money / items), looks, guide corrections
(`[RD leg02]` lines for `docs/game/`), exits / doors found that `rd exits` lacks or gets wrong, what the tool lacked.
