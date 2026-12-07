---
name: leg-08-aquan
start: leg-07-aquan
steps:
  - Underwater City (map 19) cleared (clear banner running): map == 19 and clear != 0 and banner > 0
  - Silent Church (map 20) entered: map == 20
  - Silent Church cleared (clear banner running): map == 20 and clear != 0 and banner > 0
  - Guardian of the Ruins (map 21, boss stage) entered: map == 21
forbid:
  - dies: scene == 1 and hp <= 0
---
**Campaign leg 08** (owner policy: agents play the game, route from the guides). Start = leg 07's filed scenario
(`rd new leg08 --from leg-07-aquan`: Underwater City `map` 19 entered 40 ticks ago, f273191, Elma, **hp 18 / 40**, 1 stone (yellow),
money 3490, Music Box held, equip Wooden Shield / Strongarm Band / Wooden Shield, `stone_cap` 3). Route = `docs/game/walkthrough.md` §3
Aquan Ruins items 4–6 (read every `[RD …]` note in `docs/game/*.md` — `[RD leg06]` / `[RD leg07]` are the newest —,
`docs/findings/field-state.md`, `docs/findings/map-exits.md`; `rd exits leg08` per map: map 19's exits are code-read already (script
`0x4512f0`), add map 20's).

1. **Hp first:** 18 / 40. Heal drops (obj kind 87) before fights; Elma can cast **Heal = 3 blue stones** (`stone_cap` 3): measure what it
   heals if you use it (open question from leg 6).
2. **Underwater City (`map` 19, 29 actors on arrival):** bubble-shooting blue fish groups; jellyfish (touch = damage + paralysis). Clear →
   forward `pz > 201` → `map` 20.
3. **Silent Church (`map` 20):** many jellyfish; ⚠ giant blue bomb with long-range ice — strafe while locked on, fire (red) casts. 💎 Silver
   Gauntlet riddle (destroy the 6 unlit torches / lamp stands at the entrance → a special fish appears → kill it; [NEO] / [WUR] CONFLICT on
   whether the rest must die first): try it if cheap, report what the script checks (map-20 script in the `0x4406b0` switch). Clear →
   forward exit → `map` 21 (boss stage). Stop ~40 ticks after arrival. **Do not fight the Electrojelly** (next leg, after the orchestrator
   reads its script).

Elements: same-element casts do 0. Record each enemy type's element as you learn it (cast damage by colour), `rd pool` for types / hp.
Tools: `rd fight --magic KIND ..` (fetch a stone, lock-on + 1-stone cast; kills now counted over all actors), `rd pool R prop` (positions
fixed in leg 7: x/y/z = state −612/−608/−604), `rd rewind` from savestates.

Split: past ~50k frames at a clean stage entry (map 20 arrival).

Rules: `tools/drive/DRIVER.md`. Name every state a step uses (`rd ram leg08 define …`; report address, meaning, validation).

Finish: `rd check leg08 tools/drive/tasks/leg-08-aquan.md` (through `tools/job`: it replays ~300k frames) PASS → `rd verify leg08` MATCH →
LOOK at the end frame (do not file: the orchestrator files `rd file leg08 leg-08-aquan`). Report: runs, frames, each step's frame, named
state, enemy types (hp, element, damage), the riddle, Heal amount, end stats (hp / maxhp / money / items / equipment / stones), looks, guide
corrections (`[RD leg08]` lines), exits added, what the tool lacked.
