---
name: leg-08-aquan
start: leg-07-aquan
steps:
  - Underwater City (map 19) cleared (clear banner running): map == 19 and clear != 0 and banner > 0
  - Silent Church (map 20) entered: map == 20
  - Silent Church riddle, 6 lamp stands broken (props 0..5 kind 14; riddle20 = 0x9dbe6bc[0] set, type-54 fish spawned): map == 20 and torches_left == 0 and riddle20 == 1
  - Special fish (type 54) killed, hidden chest revealed (prop 6 state 3 -> 0, reveal countdown running): map == 20 and riddle20 == 1 and chest6 == 0 and chest_reveal > 0
  - Silent Church cleared (clear banner running): map == 20 and clear != 0 and banner > 0
  - Silver Gauntlet chest opened (prop 6 state 2) and Silver Gauntlet (item 2) in the inventory: map == 20 and chest6 == 2 and has_silver == 1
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

## Result (2026-12-07, run `leg08`, f273191 -> f295070, 21,879 frames)
Steps: Underwater City clear f287064 · Silent Church f287385 (at (0, 0, −55)) · 6 lamp stands broken f289016 (`riddle20` f289017, fish type 54
spawned at (0, 0, 0)) · fish 54 killed f289489, chest reveal f289490 · Church clear f294332 · Silver Gauntlet chest opened f294493, item 2 in the
inventory f294613 · Guardian of the Ruins (`map` 21) f295030 at (0, −2.4, −20); first-visit dialogue (`event` 1) from f295031; end f295070.
End: hp 32 / 40, money 4270, inventory Wooden Shield ×2, Strongarm Band, Music Box, **Silver Gauntlet (2, not equipped)**; equip 16 / 40 / 16;
0 stones; `stone_cap` 3.
- **Heal (3 blue, Elma):** 18 → 40 (f281091), 19 → 40, 16 → 40 (f293812): heals ≥ 24 in one tick ~27 ticks after release; always capped at max
  (exact amount not separable). Loads: stones at +4 / +38 / +77 ticks of held `C` (`C*100` = 3).
- **Underwater City (`map` 19, 29 actors):** fish type 51 ×13 (37.5), winged eyeballs 74 ×6 (142.5), type 55 ×2 (37.5), skeletons 38 ×5 (120, at
  the graveyard x −49..−77, z 131..154, h 4.7; sword kill revives, a 1-stone red / blue killing blow finishes; blue 1-stone did ≥ 29). Eyeball 74
  shot lines of hazard kind 14 (5 in a row): **Elma 18 → 0 in one tick twice** (f279168 in a manual 3-yellow cast under them, f279090 walking) —
  exact damage hidden by the clamp at 0. A high fish (h 6.7) killed by jump attack. Gravestone riddle (8 stones, type-81 skeleton) not tried.
- **Silent Church (`map` 20, 15 actors):** bombs 42 ×2 (120), jellyfish 55 ×6 (37.5; hits 11–12, chased Elma in a pack), eyeballs 74 ×6 (142.5;
  projectiles hazard kind 71), giant blue bomb **type 83, 750 hp** at (0, h4.6, 37) never moves: sprays ~100 ice shards (hazard kind 71) over the
  whole hall, **8 per hit** at Def 43, reaching z −41. **Meteor Impact (3 yellow), locked on:** an eyeball 142.5 → 0 and its 2 neighbours too
  (area), from ~49 away; 327 on the giant bomb. **Fire Wall (3 red) locked on:** 178 + 179 on the bomb (+ burn: 66 → 0 within 10 ticks); unlocked
  176. Clear excludes type 54.
- **Riddle (script 0x451970, code + live):** every kind-14 prop (6 lamp stands, 3 melee hits each) state != 0 → `0x9dbe6bc[0]` = 1 + actor
  type 54 (37.5 hp) at (0, 0, 0); once no type-54 actor is live → 0x446dd0 (reveal, Elise frozen 120 ticks). The other enemies need NOT die
  ([WUR] wrong). Chest = prop 6 kind 8 at (−15, 12), one melee hit; item via 0x437ef0 = **Silver Gauntlet** (item.txt 002, Atk 40).
- Exit: box |px| < 4, 58 < pz < 68 on a raised floor (h 4.09) after the clear (gate prop 7 slides to x −10): `rd walk 0 63` stalls at
  (1.3, 56.3); `rd nav` reached (3.47, 62.43) → warp f295014.
- Looked (win real-device replay): f289020 (last lamp post falling, 3 winged eyeballs overhead, spear swing), f294560 (chest open, silver
  gauntlet rising out of it), f295070 (boss-stage arrival dialogue: Elma + Chante portraits on the `mizuiseki_bg` backdrop).
- `rd check` PASS (7 steps), `rd verify` MATCH (f295070 rng 065ebfc4 sem d6572feac4e1894a).
- Tool: `rd fight --magic 2` (one kind) built `stone0 in (2)` (not a tuple) → fixed in drive.py (trailing comma). `rd fight` in the Church
  stalled (0 kills / 120 s: every approach cost hp) — searches per target with `--avoid "hp < N"` did the work; `rd fight` never finished the
  graveyard skeletons (sword-revive) — targeted "sword to < 30 hp, not downed" + "lock on, cast" searches did. `rd search --apply` printed
  `found: false` from a state where the same search without `--apply` found a path (wall-time randomness; not investigated).
