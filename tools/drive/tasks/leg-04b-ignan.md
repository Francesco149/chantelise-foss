---
name: leg-04b-ignan
start: leg-04-town-ignan
steps:
  - Volcano Path (map 10) cleared (clear banner running): map == 10 and clear != 0 and banner > 0
  - Lava Pools (map 11) entered: map == 11
  - Lava Pools cleared: map == 11 and clear != 0 and banner > 0
  - Entrance to the Ruins (map 12) entered: map == 12
forbid:
  - dies: scene == 1 and hp <= 0
---
**Campaign leg 04b** (owner policy: agents play the game, route from the guides). Start = leg 04a's filed scenario
(`rd new leg04b --from leg-04-town-ignan`: Volcano Path `map` 10 just entered, f101900, **hp 8 / 30**, 50 actors, 2 stones).
Route = `docs/game/walkthrough.md` §2 Ignan Ruins items 2–3 (read every `[RD …]` note in `docs/game/*.md`,
`docs/findings/field-state.md`, `docs/findings/map-exits.md` first; `rd exits leg04b` per map).

1. **Hp first:** 8 / 30. Look for heal pickups (field-object kind 87, pool `obj`) / coins before fights; `rd nav --hp-cost` high,
   `--avoid "hp < N"` on searches. If it cannot be done without dying: record what kills (actor type, damage per hit), then decide
   with numbers whether a death → Story Mode restart is the cheaper route (`mechanics.md` §6 death is an open question: if Elise
   dies, observe and name what the game does — title? retry? money / items lost? — that answers it; the `dies` forbid then has to
   move to after the restart: say so in the report, don't silently drop it).
2. **Volcano Path (`map` 10):** spiral climb; boulders = actor type 38 every 220 ticks (hug the side); hermits near the exit. The
   Focus Staff wall chest / cave near the top: open it if cheap (exercise: chest open). Clear → forward edge (code-read in
   `rd exits`) → `map` 11. New: `rd nav X Z --y Y [--grounded]` arrives at a height (ledges, the spiral).
3. **Lava Pools (`map` 11):** red slimes respawn endlessly (not required for the clear? find what the clear counts); floating
   fireballs explode on death — finish by magic from range. Right-path barrels: smash them (no hidden-chest detour). Clear →
   forward exit → `map` 12. Stop ~40 ticks after `map` 12 arrival.

Replace / refine step predicates as you learn the state (the clear predicate is leg 3's: check it holds on these maps). Split
(`leg04c`) past ~50k frames at a stage entry if needed.

Rules: `tools/drive/DRIVER.md`. Name every state a step uses (`rd ram leg04b define …`; report address, meaning, validation).

Finish: `rd check leg04b tools/drive/tasks/leg-04b-ignan.md` PASS → `rd verify leg04b` MATCH → LOOK at a picture of the end
(do not file: the orchestrator files `rd file leg04b leg-04b-ignan`). Report: runs, frames, each step's frame, named state,
end stats (hp / maxhp / money / items / equipment / stones), looks, guide corrections (`[RD leg04b]` lines), exits / chests
`rd exits` lacks or gets wrong, what the tool lacked.

**Result** (2026-12-07, run `leg04b`, f101900 -> f133180, one part): Volcano Path clear f121302 (`clear` = 3 on map 10), Lava Pools
entered f122060, clear f132885 (`clear` = 1; script `0x44f600` counts live actors with type != 40: red slimes excluded,
`lava_left`), Entrance to the Ruins f133140, end 40 ticks later, hp 25 / 30.
