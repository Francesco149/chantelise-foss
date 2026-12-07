---
name: leg-05b-ignan
start: leg-05-ignan
steps:
  - Halls of Flame (map 13) cleared (clear banner running): map == 13 and clear != 0 and banner > 0
  - Winged Boots hidden chest revealed (all 9 upper-corridor checkpoints, 0x446dd0 once-byte 0x9b272e8[mapscript 14]): map == 13 and u8(0x9b272e8 + 14) == 1 and s32(0x9ce398c + 668 * s32(0x9dbe608)) == 0
  - Mural Room entered: map == 14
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

## Result (driver, 2026-12-07) — complete
Run `leg05b` (from `leg-05-ignan` f155816) → end f181396 (25,580 f; map 14 arrival f181356 + 40). check PASS, verify MATCH (wine,
sem d66210cb505e1eea). Step 1 f177806 (clear), step 2 f180281 (Winged Boots chest revealed), step 3 f181356 (Mural Room = `map` 14,
mapscript 15). End: hp 17 / 30, money 2950, stones 2 (newest blue, then green), equip Wooden Shield ×2, inv_n 2. Pictures f181396
(Mural Room: mural, centre octagon + side lava pits, intro walk-in, no crab yet), f180330 (revealed chest), f177700 (type 44).
- Knight (type 36, slot 0, 250 hp; facing f32 actor +1052 = atan2(dx, dz)): front sword hits do land (5 / 4 / 16 combo) — no
  shield block seen; killed when knocked into the west lava pit (f156327, 221 → 0 at once, y sinking). Lava kills enemies outright.
- Arrival danger: two lava pits flank the entrance ramp (x ±10..25, z > 12.85, recessed): lava = 1 dmg + knock-out, repeatable;
  eyeball fire projectiles (haz kind 14) 1–2 each, but 4 converging killed Elise from 17 hp in 3 ticks (f173837, branch undone).
- Order used: knight → lower eyeballs (5) → lower type 44 (4) → lower skeletons (5) → climb east stairs ((8, 49) → (33, 55) →
  (42, 81), h 22.5) → upper east → upper west (west stairs mirrored). Skeleton finisher = locked-on 1-stone cast (green / red).
- Type 44 (93.75 hp) = translucent wall ghoul (picture f177700, lead); jump attacks / combos hit it.
- Winged Boots: lap = nav legs (-90,163) → (2,163) [gap at x -13..2 jumped] → (29,163) → (83,167) → (92,106) → (70,23) →
  (-13,86) → (-53,25) → (-90,83); a direction held every tick, py 22.5. 0x446dd0 = reveal only (once-byte 0x9b272e8[14] = 1,
  chest prop 0x9dbe608 = 0, kind 8, state 3 → 0, reveal 0x9b273f8 120). Chest at (-13, 32.3, 129), ~10 above the upper floor:
  not reached, not opened (opener code-read: magic object types 2/3/4/22/25/27 above the prop base, FUN_00438480).
- Exit: north corridor gap at (-10, 172) → y 9.2 corridor north → `pz > 248` (warp f181339).
