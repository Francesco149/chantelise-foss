---
name: leg-08b-jelly
start: leg-08-aquan
steps:
  - Electrojelly spawned and the intro done (mapscript 23 0x44e7c0: type 35 into actor slot 0 at tick 2; control from tick 290): map == 21 and bossclock > 290 and s32(0x57fd30 + 0x420) == 35 and s32(0x57fd30 + 0x424) == 1
  - shock-beam riddle (kairou 0x9dbe6d4 >= 3 jumped-over beams -> 0x446dd0 chest reveal countdown): map == 21 and kairou >= 3 and chest_reveal > 0
  - hidden chest (prop 0 kind 8 at (20, -18.4)) opened by one melee hit (state 0 -> 2): map == 21 and chest0 == 2
  - Ferromin G (item 89) auto-collected and used (max hp 40 -> 52): map == 21 and maxhp == 52
  - Electrojelly defeated (slot 0 +0x424 live 1 -> 2): map == 21 and s32(0x57fd30 + 0x424) == 2
  - post-boss story done, back in town as Ch4 starts (map 0; story byte sbase+14287 set by the 3rd town event, closed f329681): map == 0 and scene == 1 and event == 0 and st_ch4 == 1
  - in-game save in town (pause scene 9 > Save; 'Game Saved' countdown 0x9e7bf14 = 59): map == 0 and scene == 9 and saved_msg > 0
forbid:
  - dies: scene == 1 and hp <= 0
---
**Campaign leg 08b** (owner policy: agents play the game, route from the guides). Start = leg 08's filed scenario
(`rd new leg08b --from leg-08-aquan`: Guardian of the Ruins `map` 21 (boss stage) entered 40 ticks ago, f295070, arrival dialogue running,
Elma, **hp 32 / 40, 0 stones**, money 4270, Silver Gauntlet held (not equipped), `stone_cap` 3). Boss = **Electrojelly**
(`docs/game/bosses.md` #3: read the whole row); leg 5c's crab fight for the pattern (`tools/drive/tasks/leg-05c-crab.md` Result).

**Orchestrator's code read of the stage script `sub_44E7C0`** (leads, confirm live):
- `bossclock` 0x9b27398 counts map ticks; Elma has no control until tick 290 (0x9b273a4 = 0 before). Save byte +14282 = intro seen.
- The boss = actor **type 35**, spawned at tick 2 by `sub_41DE00(0, 0, 0, 35)` into **actor slot 0** (+2584 = 10 = intro state). Slot 0
  +0x424 == 2 = defeated; +2720 = death timer (at 60: lock cleared, every other actor set dying).
- After tick 260, `sub_44DE20` spawns adds only while a live **type-29** actor exists (none in the crab room; check here — the guide's
  "respawning jellyfish = stones" may be them).
- **Riddle** (→ Ferromin G per guides: "dodge the electric attack 4× (jump)"): counter `0x9dbe6d4` ≥ 3 → `sub_446DD0` (chest reveal). A
  count = for i ∈ {2, 3}: flags `0x9dbe6bc[i]` == 1 and `[i+2]` == 1 and `[i−2]` == 0 (then all three reset). Lead: per arm, "shock fired /
  jumped over it / not hit". The game prints the flags as debug text `KAIROU:%d`. Exercise it if cheap (the chest then needs a melee hit).

Guides: the sword never damages the body; hit **both side arms** within a short window → the cap lifts → magic (Fire Wall = 3 red best);
an arm left active revives the other. Measure instead of trusting: damage by part and spell (`rd pool`, the type-35 AI near the crab's
0x423xxx code), name the state you use (arm parts / cap flag / attack state).

After the kill: story (Blue Lily) → town as Ch4 starts. Then **save the game in town** (pause › Save, as leg 1 did at f18028; slot 1) and run
`rd save leg08b`: it keeps the save as `save:DIGEST` — **the next leg starts from it** (`rd new leg09 --from save:DIGEST`, title `.*150 A .*80 A`
→ town in ~300 frames instead of replaying ~300k). Stop ~40 ticks after the save completes. Add a step for the save (name the state that
shows it, e.g. the save-slot playtime / a "saved" message / the save sub-screen) after the town step.

Split: past ~50k frames at the kill (a clean point).

Rules: `tools/drive/DRIVER.md`. Name every state a step uses (`rd ram leg08b define …`; report address, meaning, validation).

Finish: `rd check leg08b tools/drive/tasks/leg-08b-jelly.md` (through `tools/job`) PASS → `rd verify leg08b` MATCH → LOOK at the kill frame and
the end frame → `rd save leg08b` (report the `save:DIGEST`). Do not file (the orchestrator files `rd file leg08b leg-08b-jelly`). Report: runs,
frames, each step's frame, named state, boss numbers (hp, parts, what damages what, attacks and their damage), the riddle, end stats (hp /
maxhp / money / items / equipment / stones), looks, guide corrections (`[RD leg08b]` lines), the save digest, what the tool lacked.

## Result (driver, 2026-12-07) — complete
Run `leg08b` (from `leg-08-aquan` f295070) → end f330941 (35,871 f; no split: kill at +29,778). check PASS (7 steps), verify MATCH
(wine, f330941 rng 98eac6d2 sem ef348ad4520e6fb1). **`rd save` → `save:da9f18de51aec3d2`** (51,232 B, the pause > Save at f330901).
Steps: 1 f296044 (intro done; jelly spawned f295755 = bossclock 2) · 2 f298527 (riddle reveal) · 3 f299101 (chest opened) · 4 f299222
(Ferromin G used) · 5 f324848 (Electrojelly defeated, killing blow 1-red Fire Ball, number shown 204) · 6 f329681 (Ch4 town story done) ·
7 f330901 ('Game Saved'). End: hp 52 / 52, Atk 24 Def 43 Mag 5 MDef 10, money 4360, 0 stones, `stone_cap` 3, inventory Wooden Shield ×2,
item 40, Music Box, Silver Gauntlet (not equipped); equip 16 / 40 / 16 / −1, **`eq_slots` 4**; play time 01:31:54.
- **Electrojelly** = actor type 35 in slot 0, **3000 hp**. AI `sub_421040` (code + live): `jelly_st` (+2584) 10 intro → 0 closed → 1 **cap
  open**. Arms: `arm0` / `arm1` (+2636 / +2640; parts at +1732 / +1744, radius ~14.3, h 2.2): any melee hit → 1 → 2 (broken) after 30 t;
  both 2 → `jelly_st` 1 for 510 t of `jelly_t`, arms reset. A broken arm reverts to 0 when its timer (+2644 / +2648) ≥ 600 **and** `jelly_cyc`
  < 500. Arm hits do no damage and drop nothing. Closed body: 2 casts that landed just after the cap closed did 0 (1 red f317392 area, 1 blue);
  no cast was aimed at the closed body on purpose (code: a closed-body hit needs the matching arm == 2 — lead).
- Cycles: `jelly_t` (+2588, state 0, %400): bubbles (hazard kind 42, 8 per wave at 170..226, slow homing, live ~250 t) and adds at 190 (jellyfish
  type 55, 37.5 hp, until 4 live actors incl. the boss). `jelly_cyc` (+2592, wraps at exactly 900 + flips `jelly_side`): cyc 100 = the side arm
  goes to state 3 (whirl, 340 t; a 400-t current pushes Elma round) unless the other arm is in state 3; 500–849 spin; **650 = shock beams**
  (hazard kind 43, 3 per arm whose state is 0, sweep with the body's rotation (≤ 0.03 rad/t), hit test ages 5..180, removed at 205).
  A body hit while model +2612 == 8 resets `jelly_cyc` to 0; in state 1 `jelly_cyc` counts past 900 and then never wraps → no beams / whirl
  until the next reset (seen several times).
- Damage on the open body (Elma Mag 5): **1 red (Fire Ball) 204–239** (8 casts), red then blue 240, **1 green 95–109** (5 hits; 3 green casts
  read 0 — missed or landed after the cap closed, not resolved), 1 yellow 0 (×2), 1 blue 0 (×1, landed ~31 t after release when the cap closed:
  inconclusive), **3 yellow (Meteor Impact) 337**, sword (jump attack, Atk 24) 9. Fire Wall (3 red) never held: not measured.
- Its attacks on Elma (Def 43): bubble **16–18** (4 hits), beam not isolated (11 → 0 f297337 was a bubble). Falling into the centre pit −3.
- Stones: sword hits on jellyfish and on the open body drop stones (rate not counted); they stay on the floor (30 objects at f313540);
  stones that land on the body top (h ~10) are unreachable.
- **Riddle** (code + live): `kairou` 0x9dbe6d4 counts a beam i (= arm i) when Elma was within 2 of it and above it (0x9dbe6c4[i]), it ran
  to age 205 (0x9dbe6cc[i]) and never hit her (0x9dbe6bc[i] == 0); ≥ 3 → 0x446dd0. Up to 2 per shock. 1 at f297627, 3 at f298527 (jumped
  both beams of one shock while surviving it) → chest prop 0 kind 8 at (20, −2.4, −18.4), one melee hit (f299101) → obj kind 96 rises →
  auto-collected f299222: **Ferromin G (item 89, max hp 40 → 52, hp +12)**. Counter reached 6 later (no second reward).
- After the kill: 'Able to equip 4 items.' → A → town f325876 → 3 town events (title04_bg chapter card; Aira's shop `shop_bg` 'I was in some
  place I'd never been before,'; story bytes +14316 set f327932, **+14287 (`st_ch4`) f329422**, +14255 / +14284 cleared f326671), last
  closes f329681. Pause (P) → D×5 'Save your game data.' → A → 'Game Saved' f330901 (`saved_msg` 0x9e7bf14 = 59, counts down).
- Looked (win real-device replay): f324849 (Fire Ball burst on the open jelly, '204', Elma hp 17 / 52, 3 equipment icons), f330941 (pause
  menu, Save highlighted, 'Game Saved', Elise + Chante portrait, play time 01:31:54), f299160 (jelly closed, 2 adds, bubble wave behind Elma).
- Method: hp 32 → 41 (Ferromin G) → 35 (two pit falls); one bubble hit accepted late (35 → 17) to break a loop of failed arm searches; every other hit undone.
