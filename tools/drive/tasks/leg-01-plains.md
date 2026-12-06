---
name: leg-01-plains
start: intro-event
steps:
  - Tutorial 1 slimes dead, Aira rescue event on the meadow: map == 1 and event == 1
  - Tutorial 2 first magic stone picked up: stones >= 1
  - Tutorial 2 1-stone Fire cast (stone loaded into the cast slot): s32(0x9c48ddc) == 2
  - Tutorial 2 two stones held: stones == 2
  - Tutorial 2 2-stone cast (second stone loaded): s32(0x9c48de0) == 2
  - Tutorial 3 free control (HUD on): map == 1 and hud >= 2
  - Tutorial 3 cleared (all green slimes dead, 4 purple left): map == 1 and hud >= 2 and actors == 4 and greens == 0
  - the meadow / Tutorial 1 map is left: map != 1
  - town (map 0): meal event at Aira's: map == 0 and event == 1
  - town: post-meal talk at the shop door: map == 0 and event == 1 and px == -30
  - town: Elise under control (moved off the event spot): map == 0 and scene == 1 and event == 0 and pz < -15
forbid:
  - never dies (a forbid expr is the BAD condition; hp is 0 before the title loads the slot): scene == 1 and hp <= 0
---
**Campaign leg 01** — the prologue on The Plains, through to the first town. Start = filed scenario `intro-event`
(fresh boot → slot 1 new game → prologue skipped → Chante's intro event done, field @1973):
`rd new leg01 --from intro-event`. Route = `docs/game/walkthrough.md` §0 + §Ch1 town; also `mechanics.md`,
`docs/findings/field-state.md` (player state, overlays, meadow tutorial sequence), `docs/findings/dialogue.md`.

1. **Meadow tutorial (Tutorial 1):** Chante's bubbles teach jump (B), lock-on (X tap), target switch, X hold, dash
   (move + A + B), then a green-slime fight. Each bubble waits for its action. Kill the slimes; if a slime can hit
   Elise, let one hit land once (`hp < maxhp`: validates `hp`, never observed dropping yet). Exit → next stage.
   [RD leg01] No Plains slime damages a fresh Elise (HP 30, Def 13; green slime parked on her ~600 ticks): the hp
   step moved to leg 2 (first ruin).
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
