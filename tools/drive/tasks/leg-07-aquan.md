---
name: leg-07-aquan
start: leg-06-town-aquan
steps:
  - Bridge to the Ruins (map 17) cleared (clear banner running): map == 17 and clear != 0 and banner > 0
  - Spiral Corridor (map 18) entered: map == 18
  - Spiral Corridor cleared (clear banner running): map == 18 and clear != 0 and banner > 0
  - Underwater City (map 19) entered: map == 19
forbid:
  - dies: scene == 1 and hp <= 0
---
**Campaign leg 07** (owner policy: agents play the game, route from the guides). Start = leg 06's filed scenario
(`rd new leg07 --from leg-06-town-aquan`: Bridge to the Ruins `map` 17 entered 40 ticks ago, f242028, Elma, **hp 33 / 40**, 2 stones
(blue newest, yellow), money 3230, equip Wooden Shield / Strongarm Band / Wooden Shield, `stone_cap` 3). Route = `docs/game/walkthrough.md`
§3 Aquan Ruins items 2–4 (read every `[RD …]` note in `docs/game/*.md` — the `[RD leg06]` lines are new —, `docs/findings/field-state.md`,
`docs/findings/map-exits.md`; `rd exits leg07` per map; code-read each forward exit from the map script `0x4406b0` and add it).

1. **Bridge to the Ruins (`map` 17):** 2 blue bombs (fire weakness; they explode — last hit by magic from range, locked on), 3 armored
   knights — lure one at a time (the Ignan knight's front was hittable after all, and lava / pits kill outright: look for a drop here).
   Clear → `map` 18.
2. **Spiral Corridor (`map` 18):** 💎 open chest to the left **before** climbing = **Music Box** (exercise: chest open). Chests (prop kind
   7 / 8) open, code-read lead (FUN_00438480 prop loop), only to a **magic object** of type 2 / 3 / 4 / 22 / 25 / 27 hitting above the
   prop base: find which cast makes one (try a 1-stone cast at it, locked on if possible), report what opens it and the item it gives
   (`rd pool R prop`, inventory before / after). Clear → `map` 19. Stop ~40 ticks after `map` 19 arrival.

Elements: same-element casts do 0 (blue on water enemies did 0 in leg 6): `rd pool` has no element column — note each enemy type's
element as you learn it. `rd fight --magic KIND ..` (new: fetch a castable stone, then lock-on + 1-stone cast searches) — pick kinds the
enemies are not.

Split: past ~50k frames at a clean stage entry.

Rules: `tools/drive/DRIVER.md`. Name every state a step uses (`rd ram leg07 define …`; report address, meaning, validation).

Finish: `rd check leg07 tools/drive/tasks/leg-07-aquan.md` PASS → `rd verify leg07` MATCH → LOOK at the chest opening and the end frame
(do not file: the orchestrator files `rd file leg07 leg-07-aquan`). Report: runs, frames, each step's frame, named state, enemy types
(hp, element, damage), the chest mechanics, end stats (hp / maxhp / money / items / equipment / stones), looks, guide corrections
(`[RD leg07]` lines), exits added, what the tool lacked.
