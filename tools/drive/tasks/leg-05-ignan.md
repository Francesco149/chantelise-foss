---
name: leg-05-ignan
start: leg-04b-ignan
steps:
  - Entrance to the Ruins (map 12) cleared (clear banner running): map == 12 and clear != 0 and banner > 0
  - Halls of Flame (map 13) entered: map == 13
forbid:
  - dies: scene == 1 and hp <= 0
---
**Campaign leg 05** (owner policy: agents play the game, route from the guides). Start = leg 04b's filed scenario
(`rd new leg05 --from leg-04b-ignan`: Entrance to the Ruins `map` 12 entered 40 ticks ago, f133180, **hp 25 / 30**, stones 0,
money 1710). Route = `docs/game/walkthrough.md` §2 Ignan Ruins items 4–6 (read every `[RD …]` note in `docs/game/*.md`,
`docs/findings/field-state.md`, `docs/findings/map-exits.md` first; `rd exits leg05` per map — map 12 / 13 are not in
`exits.json` yet: code-read the forward edge from the map script (`0x4406b0` switch, `map-exits.md`) and add them).

1. **Entrance to the Ruins (`map` 12):** ⚠ [RD] on arrival 37 actors + `boss_live` 1; idle Elise took **16 in one hit** at f133314
   and died f133565 — move at once, find what hit her (actor type, damage) before committing to a route. Skeleton piles on both
   landings (3 flights up; skeletons revive: finish downed ones with a cast — pick up stones first, `chase --pool obj`); after
   all dead a **giant fireball** spawns mid-room (explodes on death: last hit by magic from range, locked on). What does
   `boss_live` mean here (the giant fireball pre-placed? name it). Clear → forward exit → `map` 13.
2. **Halls of Flame (`map` 13):** armored knight — only its back is vulnerable; upper-floor ghouls hittable only when opaque;
   3 floor gaps on the north corridor; exit = drop into the rightmost gap. 💎 Winged Boots: one non-stop lap of the upper
   corridor — try it if cheap (exercise: hidden reward), report what the game checks if you find it.
   → Mural Room (the Volcanic Crab boss stage, `bosses.md` #2): stop ~40 ticks after arrival. **Do not fight the crab in this
   leg** (next leg, briefed with your numbers).

Split: file nothing yourself, but if the run passes ~50k frames, stop at a clean stage entry (map 13 arrival) and report: the
orchestrator files it and briefs `leg05b`. Add the map 13 / Mural Room steps to this file as you reach them (`map == 13 and
clear != 0 …`, `map == N`), with the state they use named.

Open from leg 4b worth settling on the way when cheap: what opens a kind-7 chest (Volcano Path cave chest did not open to
sword / jump attack / cast).

Rules: `tools/drive/DRIVER.md`. Name every state a step uses (`rd ram leg05 define …`; report address, meaning, validation).

Finish: `rd check leg05 tools/drive/tasks/leg-05-ignan.md` PASS → `rd verify leg05` MATCH → LOOK at a picture of the end
(do not file: the orchestrator files `rd file leg05 leg-05-ignan`). Report: runs, frames, each step's frame, named state,
end stats (hp / maxhp / money / items / equipment / stones), looks, guide corrections (`[RD leg05]` lines), exits / chests
`rd exits` lacks or gets wrong, what the tool lacked.
