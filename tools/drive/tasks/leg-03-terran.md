---
name: leg-03-terran
start: leg-03a-terran
steps:
  - stage 4 (Hall) cleared (2 skeletons finished by a locked-on 1-stone cast, clear banner running): map == 5 and clear != 0 and banner > 0
  - stage 5 (Cave) entered: map == 6
  - stage 5 cleared (clear banner running; clear resets to 0 on the Cave's entry tick): map == 6 and clear != 0 and banner > 0
  - boss stage (Deepest Caverns) entered: map == 7
  - boss intro done (bossclock 0x9b27398 passes 970), Terran Golem body spawned at the boss slot 0x9dbe618 (type 4, 1500 hp; arms types 5 / 6, 350): map == 7 and boss_type == 4 and boss_live == 1
  - Terran Golem defeated (body actor[0x9dbe618] +0x424 live 1 -> 2 = dying; clear is NOT reset on map 7, stays 1 from the Cave): map == 7 and boss_live == 2
  - post-boss story done, back in town (map 0, hp refilled): map == 0 and scene == 1 and hp >= maxhp
forbid:
  - dies: scene == 1 and hp <= 0
---
**Part b** (2026-12-06): part a = `tests/scenarios/leg-03a-terran` (maps 3–4 done, ends on Hall arrival f45447, task copy
`leg-03-terran-a.md`); play part b as run `leg03b` (`rd new leg03b --from leg-03a-terran`) from step 3 below; file name
`leg-03b-terran`. Skeletons revive unless the killing blow is magic: `rd fight` damages them but does not finish them.

**Campaign leg 03** (owner policy: agents play the game, route from the guides). Start = leg 02's filed scenario
(`rd new leg03 --from leg-02-town-terran1`: Terran Ruins stage 2 Ruined Main Gate (`map` 3) just entered, f26484).
Route = `docs/game/walkthrough.md` §1 Terran Ruins steps 2–6 + `docs/game/bosses.md` #1 (read every `[RD …]` note in
`docs/game/*.md`, `docs/findings/field-state.md`, `docs/findings/map-exits.md` first; `rd exits leg03` per map).

1. **Ruined Main Gate (`map` 3):** 41 actors (12 of type 11). Clear → the gate object opens (`rd exits`: open expression
   on `0x9ce398c`) → forward `pz > 85` → `map` 4. Optional when cheap: west-of-bridge chest (Souvenir Charm), pillar hit
   → Wooden Shield. **Stones:** name the stone inventory (magic stones held / colours: find with `rd ram mark/diff` around a
   pickup) — the Golem plan needs them.
2. **Grand Staircase (`map` 4):** eyeballs (magic hurts: jump-attack), flame caterpillars. Optional: 9 torches → Leather
   Gloves. Clear → `pz > 122` → `map` 5.
3. **Hall (`map` 5):** skeletons (finish with magic: first spell cast → name the cast input / state), yellow slimes,
   eyeballs first. Clear → `pz > 77` → `map` 6.
4. **Cave (`map` 6):** crowded. Optional (route-useful): Speedboots = run to the exit doing nothing, kill the skeleton that
   spawns there as the first kill. Clear → `pz > 115` → `map` 7.
5. **Deepest Caverns (`map` 7): Terran Golem.** High physical resist, weak to wind/green; break both arms first (hidden
   reward Ferromin) is optional. Name boss hp (actor pool record, or a boss bar global) and the defeat / post-boss state
   (what the script does after: event, chapter end, scene change). End the leg once the post-boss story hands control
   back or reaches the next save / town (whichever comes first; report which).

Hp: watch it; heal pickups / Ham Sandwich chest (west, boss room) as the walkthrough says. If the Golem is not beatable
at the current gear, say so with numbers (damage dealt per hit / taken per attack) instead of forcing it.

Exercise on the way when cheap (`docs/game/exercise-checklist.md`): magic cast, chest open, hidden-chest trigger,
boss fight rows.

Rules: `tools/drive/DRIVER.md` (call budget, the loop, input bits). Name every state a step uses (`rd ram leg03
define NAME …` in the run's vars; report address, meaning, how validated). Steps are ordered predicates over named
state: replace / add step lines here as you learn the state (labels stay human-readable; keep the given steps).
**Split** past ~50k frames at a natural boundary (a stage entry, e.g. `map` 5): stop, run `rd check` / `rd verify` on
the first part with a task copy `leg-03-terran.md` trimmed to the steps reached, report, and say where `leg03b` starts
(the orchestrator files the first part and briefs the next).

Finish: `rd check leg03 tools/drive/tasks/leg-03-terran.md` PASS → `rd verify leg03` MATCH → LOOK at a picture of the
end (do not file: the orchestrator files `rd file leg03 leg-03-terran`). Report: runs, frames, each step's frame, named
state (address, meaning, validation), end stats (hp / maxhp / money / items / stones), looks, guide corrections
(`[RD leg03]` lines for `docs/game/`), exits / chests `rd exits` lacks or gets wrong, what the tool lacked.
