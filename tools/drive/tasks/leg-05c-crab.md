---
name: leg-05c-crab
start: leg-05b-ignan
steps:
  - crab intro done, Volcanic Crab spawned (mapscript 15 0x44e070 spawns type 34 at tick 300; refine the predicate with the slot you confirm): map == 14 and bossclock > 300 and count(actor, a_type == 34) == 1
  - Volcanic Crab defeated (boss slot +0x424 live 1 -> 2): map == 14 and count(actor, a_type == 34 and a_live == 2) == 1
  - post-boss story done, back in town (map 0): map == 0 and scene == 1
forbid:
  - dies: scene == 1 and hp <= 0
---
**Campaign leg 05c** (owner policy: agents play the game, route from the guides). Start = leg 05b's filed scenario
(`rd new leg05c --from leg-05b-ignan`: Mural Room `map` 14 (mapscript 15) entered 40 ticks ago, f181396, **hp 17 / 30, 2 stones**
(blue newest, green), money 2950, Wooden Shield ×2). Boss = **Volcanic Crab** (`docs/game/bosses.md` #2: read the whole row, incl. the
CONFLICT on the weak spot); `walkthrough.md` §2 item 6; leg 3b's Golem fight for the pattern (`tools/drive/tasks/leg-03-terran.md`).

**Orchestrator's code read of the Mural Room script `sub_44E070`** (leads, confirm live):
- `bossclock` 0x9b27398 counts map ticks. Intro (Elise scripted, camera moves) runs to tick 519. Save byte +14278 is set at 519
  (intro seen: a revisit spawns at 381).
- Crab = actor **type 34**, spawned at tick **300** by `sub_41DE00(0, 30.0, -21.875, 34)` (x 0, drops from y 30, z −21.875). Fields
  set: +0x404..+0x410 = 0, +2584 = 10.
- Boss slot: this script reads `0x9dbe694` (the Golem's `boss_live` used `0x9dbe618`: check which one holds the crab's slot and name it).
  Slot +0x424 == 2 = defeated; +2720 = the death timer (at 60: lock cleared, other actors set dying).
- After tick 490, `sub_44DE20` respawns adds: while a live **type 29** actor exists, it keeps ≤ 5 other actors alive, random types
  from table 0x529ec4, at radius 20 from the centre, ≤ 50 in total (0x9dbe68c). What is type 29? These adds are the stone source.
- **4 flags at 0x9dbe6bc[4]**: when all 4 are set (tick > 60) → `sub_446DD0` = hidden chest reveal. Likely the "push the crab into all 4
  lava pits → Strongarm Band" riddle (`bosses.md`). Exercise it **only if cheap**. Do not let the crab die before it if you try.

Plan: hp 17 / 30 at the start. Look for heal drops from the adds before engaging. Measure the weak spot (damage per hit by position:
face / behind the pincers / shell) with `search` + `rd pool` rather than trusting the guides. Knocking it into a pit (a full 3-hit
combo pushes it back) flips it upside down = free hits. Finish with magic if a magic hit is what ends it. Name the crab's state (hp,
upside-down flag, attack phase) as you learn it.

After the kill: story (Elma at the mural, Elise collapses) → town as Ch3 starts (Elma playable). Stop ~40 ticks after control in
town. Refine the step predicates (slot expression, `map` of town) as you confirm them.

Split: past ~50k frames at a clean point (crab defeated is a good split).

Rules: `tools/drive/DRIVER.md` (new: `rd pool R [actor|obj|prop|haz]` lists every live slot; `search` explains a 1-cell found:false).
Name every state a step uses (`rd ram leg05c define …`; report address, meaning, validation).

Finish: `rd check leg05c tools/drive/tasks/leg-05c-crab.md` PASS → `rd verify leg05c` MATCH → LOOK at the kill frame and the end frame
(do not file: the orchestrator files `rd file leg05c leg-05c-crab`). Report: runs, frames, each step's frame, named state, crab
numbers (hp, damage per hit by where, attacks and their damage), end stats (hp / maxhp / money / items / equipment / stones), looks,
guide corrections (`[RD leg05c]` lines, which side of the weak-spot CONFLICT is true), what the tool lacked.
