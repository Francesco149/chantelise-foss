---
name: leg-05b-ignan
start: leg-05-ignan
steps:
  - Halls of Flame (map 13) cleared (clear banner running): map == 13 and clear != 0 and banner > 0
forbid:
  - dies: scene == 1 and hp <= 0
---
**Campaign leg 05b** (owner policy: agents play the game, route from the guides). Start = leg 05's filed scenario
(`rd new leg05b --from leg-05-ignan`: Halls of Flame `map` 13 entered 40 ticks ago, f155816, **hp 30 / 30**, 6 stones, money 2280).
Route = `docs/game/walkthrough.md` §2 Ignan Ruins items 5–6 (read every `[RD …]` note in `docs/game/*.md` — the `[RD leg05]`
lines are new —, `docs/findings/field-state.md`, `docs/findings/map-exits.md`, `tools/drive/tasks/leg-05-ignan.md` Result;
`rd exits leg05b`).

1. **Halls of Flame (`map` 13):** the clear needs **every** actor dead (35: skeletons type 38 ×12 — sword to ≤ 45 hp then any 1-stone
   cast —, eyeballs 39 ×14 — their fire projectile did 16 per hit in map 12 —, type 44 ×8 (unknown: name it), armored knight type 36
   ×1, 250 hp, only its back is vulnerable). ⚠ The orchestrator's scratch run lost **hp 30 → 0 in ~250 ticks** near (24, 42) right
   after arrival (knocked up, py 1.95): find what hits that hard before committing to a route (`rd fight --hp-budget 0` first). Upper-floor
   ghouls are hittable only when opaque; 3 floor gaps on the north corridor. Magic kills drop stones: keep 2+ for finishers.
   💎 Winged Boots: one lap of the upper corridor through the 9 checkpoints (`exits.json` map 13 / the task file of leg 05:
   0x9dbe6bc[9], any tick with no button held or `py < 20` resets them all) — try it once the floor is safe; name the flags and
   what 9 set does (0x446dd0: item grant?). Clear → forward `pz > 248` (rightmost gap) → Mural Room.
2. **Mural Room** (Volcanic Crab stage, `bosses.md` #2): stop ~40 ticks after arrival. **Do not fight the crab.** Add the steps
   `Mural Room entered: map == N` (N = what you see) to this file.

Split: if the run passes ~50k frames before the clear, stop at a clean point (all hp, a quiet frame) and report.

New tool behaviour since leg 05 (`tools/drive/DRIVER.md`): `search --apply` undoes a path whose end has `--avoid` true; a path ending
with buttons held prints ⚠ (release on purpose); `fight --time` is a real cap now (margin = refine + measured overrun), `--hold` 50;
`chase --pool obj` steps onto the object before pressing `A`. Lead `face` (vars.json: facing angle) — confirm before relying on it.

Rules: `tools/drive/DRIVER.md`. Name every state a step uses (`rd ram leg05b define …`; report address, meaning, validation).

Finish: `rd check leg05b tools/drive/tasks/leg-05b-ignan.md` PASS → `rd verify leg05b` MATCH → LOOK at a picture of the end
(do not file: the orchestrator files `rd file leg05b leg-05b-ignan`). Report: runs, frames, each step's frame, named state,
end stats (hp / maxhp / money / items / equipment / stones), looks, guide corrections (`[RD leg05b]` lines), exits / chests
`rd exits` lacks or gets wrong, what the tool lacked.
