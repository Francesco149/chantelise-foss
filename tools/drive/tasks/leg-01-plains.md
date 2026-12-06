---
name: leg-01-plains
start: intro-event
steps:
  - a tutorial hit lands on Elise (validates hp): hp < maxhp
  - the meadow / Tutorial 1 map is left: map != 1
forbid:
  - never dies: hp > 0
---
**Campaign leg 01** — the prologue on The Plains, through to the first town. Start = filed scenario `intro-event`
(fresh boot → slot 1 new game → prologue skipped → Chante's intro event done, field @1973):
`rd new leg01 --from intro-event`. Route = `docs/game/walkthrough.md` §0 + §Ch1 town; also `mechanics.md`,
`docs/findings/field-state.md` (player state, overlays, meadow tutorial sequence), `docs/findings/dialogue.md`.

1. **Meadow tutorial (Tutorial 1):** Chante's bubbles teach jump (B), lock-on (X tap), target switch, X hold, dash
   (move + A + B), then a green-slime fight. Each bubble waits for its action. Kill the slimes; if a slime can hit
   Elise, let one hit land once (`hp < maxhp`: validates `hp`, never observed dropping yet). Exit → next stage.
2. **Tutorial 2 (magic):** stone pickup (attack near a stone), spells (C, Button 3). Name the stone bar / held
   stones state if you can (`rd ram mark / diff`).
3. **Tutorial 3:** free control; kill all green slimes, exit north (`walkthrough.md` §0). Skip the purple-slime
   side area (east slope) — needs gloves.
4. **First town (Ch1):** the meal scene at Aira's → free roam. End the leg once Elise is under control in town
   (do NOT do the Ch1 villager talks here: that is leg 2), unless it is cheap to also save the game (pause menu `P`
   → Save, `docs/game/mechanics.md`): if you save, say so and name the overlay flag that opened
   (`field-state.md` table).

Add steps to this file's header as you name the state (stage / map ids for Tutorial 2, Tutorial 3, the town;
stone count; a cast; "under control in town"). Keep the two given steps.

Exercise on the way when cheap (`docs/game/exercise-checklist.md`): F1, F2, F3 (combo, jump attack), F4, F5
(1- and 2-stone spells of whatever elements Tutorial 2 hands out), F7 (hp drop), F9 (stage clear → exit), E1
(town free roam start).

Finish: `rd check leg01 tools/drive/tasks/leg-01-plains.md` PASS → `rd verify leg01` MATCH → LOOK at a picture of
the town end (`rd look leg01 --at F`) (do not file: report the run; the orchestrator files it). Split (`leg01b`) past ~50k frames.
