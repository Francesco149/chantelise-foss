---
name: leg-14-wyvern
start: leg-13-tempest
steps:
  - Aeolian Wyvern spawned, intro done (map 28 script 0x453840: summit_phase 2 -> 3 at phase tick 892): map == 28 and summit_phase >= 3
  - Aeolian Wyvern defeated (refine to the body's live flag from the code: actor[boss slot] +0x424 1 -> 2): map == 28 and summit_phase >= 3 and boss_hp <= 0
  - post-boss story done, back in town as Ch5 starts (name the story byte the last town event sets): map == 0 and scene == 1 and event == 0
  - in-game save in town (pause scene 9 > Save; 'Game Saved' countdown 0x9e7bf14): map == 0 and scene == 9 and saved_msg > 0
forbid:
  - dies: scene == 1 and hp <= 0
---
**Campaign leg 14 — boss** (owner policy: agents play the game, route from the guides). Start = leg 13's filed scenario
(`rd new leg14 --from leg-13-tempest`: 119,196 f from `save:da9f18de51aec3d2`, ~2 min replay; Mountain Summit `map` 28 (mapscript 31 =
`0x453840`) entered 40 ticks ago at (−69.2, −20.55, −8.4), Elise **hp 47 / 52**, 0 stones, `stone_cap` 3, money 7010, Attack 64, Defense 43,
M-Def 55 (Hallowed Charm)). Read first: `docs/game/bosses.md` row 4 + the `[RD leg13]` Aeolian Wyvern note (the script read: phases,
spawn types 47 / 48 / 49 at phase-2 tick 622, side parts 48 / 49 survive the body; hidden reveal `0x446dd0` once no 48 / 49 is live),
`docs/game/walkthrough.md` §4 item 6, `docs/game/mechanics.md` (casts, elements), `tools/drive/tasks/leg-13-tempest.md` Result (skeleton /
stone / bomb lessons), `tools/drive/tasks/leg-08b-jelly.md` (the last boss leg: how it was planned and named).

**Before fighting, read the code** (as done for the crab and the jelly): the Wyvern actor AIs (types 47 / 48 / 49; find them via the actor
type dispatch), its hp, its phases (airborne / grounded: what brings it down — guides: any magic hit on the body), attacks and their
hazards, what the side parts 48 / 49 are (the horns?) and how they break, the element (guides: weak earth / yellow), and where stones come
from in this arena (sword hits on the arrival actors types 7 / 8, 160 hp? adds during the fight?). Write the plan down in the Result before
executing it. Guides: lock on early and keep the camera; ground phase → Meteor Impact (3 yellow) 2–4× or sword from the side; stockpile
yellows before calling it down; retreating downhill toward the entrance makes grounded breaths pass over; ice floor slides (no Eskimo Shoes).
**Riddle (optional, worth real effort):** break both horns before the body → hidden reveal → Soul Pendant [NEO][DEV][WUR] — confirm in code.

After the kill: the story plays (Chapter 4 end) and returns to town; follow it until control (`event == 0` in town), then Pause › Save, wait
until `save_step` commits (the file writes 14 ticks after 'Game Saved'), then `rd save leg14` → report the `save:DIGEST` (new chain point).
Refine step predicates 2–3 to the exact flags you name (keep them true at the same frames; say what changed and why).

Tools new since leg 13: **mesh floors** (`rd floor`, `rd heightmap [--level Y±T] [--png]`, retail-exact floor query) and **mesh-guided
`rd nav`** (plans across levels with drops / jumps, prints the plan; `--plan-only`); `deathh` (map death height); `fight --max-drop`.
Fight / chase still steer straight before falling back to nav.

Rules: `tools/drive/DRIVER.md`. Name every state a step uses (`rd ram leg14 define …`; report address, meaning, validation). Savestate
(`rd ck leg14 save NAME`) before each attempt you may want to take back.

Finish: `rd check leg14 tools/drive/tasks/leg-14-wyvern.md` PASS → `rd verify leg14` MATCH → LOOK at the end frame (do not file: the
orchestrator files `rd file leg14 leg-14-wyvern`). Report: runs, frames, each step's frame, the code read (boss numbers), named state,
plan vs what happened, end stats (hp / maxhp / money / items / equipment / stones), the save digest, looks, guide corrections
(`[RD leg14]` lines), what the tool lacked.
