---
name: leg-05c-crab
start: leg-05b-ignan
steps:
  - crab intro done, Volcanic Crab spawned (mapscript 15 0x44e070 spawns type 34 at tick 300 into slot 0x9dbe694, 3750 hp): map == 14 and bossclock > 300 and s32(0x57fd30 + 2848 * s32(0x9dbe694) + 0x420) == 34 and s32(0x57fd30 + 2848 * s32(0x9dbe694) + 0x424) == 1
  - 4-pit riddle done (crab knocked into all 4 lava pits, flags 0x9dbe6bc[4] all set -> 0x446dd0 reveal, once-byte 0x9b272e8[15]): map == 14 and s32(0x9dbe6bc) + s32(0x9dbe6c0) + s32(0x9dbe6c4) + s32(0x9dbe6c8) == 4 and u8(0x9b272e8 + 15) == 1
  - Volcanic Crab defeated (crab slot +0x424 live 1 -> 2): map == 14 and s32(0x57fd30 + 2848 * s32(0x9dbe694) + 0x424) == 2
  - post-boss story done, back in town (map 0; story byte sbase+14277 set at the last town event close, f215552): map == 0 and scene == 1 and event == 0 and hp >= maxhp and u8(sbase + 14277) == 1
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

## Result (driver, 2026-12-07) — complete
Run `leg05c` (from `leg-05b-ignan` f181396) → end f215649 (34,253 f; control in town f215609 + 40). check PASS, verify MATCH (wine,
sem 3eb94ca7c5451bc9). Steps: 1 f182914 (crab spawned), 2 f192367 (4-pit riddle reveal), 3 f211965 (crab defeated, killing blow =
G,G Blitz), 4 f215552 (town story done). End: hp 30 / 30 (Elma in town, Ch3), money 2950, stones 0, inv_n 3 (16, 16, 40: item 40 gained during the fight, held by f211822, source not traced), equip
Wooden Shield ×2, eq_slots 3. Pictures f211966 (kill: crab whitened, 98), f215649 (town square, pink-haired Elma + Chante), f192380.
- Crab = actor type 34 in slot `s32(0x9dbe694)` (= 1), **3750 hp** (type table 0x525840: hp 3000 ×1.25, Def 80, M-Def 250, element 0).
  Spawned bossclock 300 (dropped from y 33), intro to 525 (A taps through 3 dialogues). No adds: `sub_44DE20` only spawns while a
  type-29 actor lives (none here).
- Weak spot (hit test FUN_00438480 code-read + live): a body hit counts only from the crab's front ±0.942 rad (54°) of its facing `+1052`;
  shell and the 6 part spheres (pincers, legs) take 0. [DEV] "face only" holds; "behind the pincers" = still the face cone.
  Sword = Atk·0.5 − Def·0.25 (most hits, < 1 → 1–2) or Atk − 20 (some attack types) → **1–5 per hit at Atk 24**.
- Stagger/push: each landed hit adds 40 to `+1080` (−1/tick); > 70 → state 9, `+1072` = 60, impulse 1.8/tick along **Elise's
  facing** `(sin face, cos face)` (confirms the `face` lead), decaying ×0.9 → ~18 units. Pit = crab y (`+1008`) < −10: state 6,
  snapped to the pit centre (table 0x4df8e4: (28, −27), (−28, −27), (28, 24), (−28, 24)), flag `0x9dbe6bc[i]` = 1; no pit damage.
  It rests at y −9.9 on a pit rim and drops in the next time it moves. Sub 0 (~45 t, leaps back toward the centre) → sub 1 =
  **upside-down 180 t: every hit counts from any side, sword ×2, magic ×2** → sub 2 righting 120 t → state 0.
- Magic vs crab (lock on, `C*12` = 1, `C*50` = 2; Elise loads max **2** stones in Ch2): blue 45 (flipped 80), blue+red 121
  (flipped 286; slow homing, ~120 t flight: cast at pit entry), blue+green 8 (green modifier = split 0.5× bolts), **blue+blue
  (Icicle Edge) ~310 (flipped 620, lands 34 t after release)**, green+green (Blitz) 91–104 upright / ~200 flipped (range < ~16),
  red+red 23. Spell power ×(1 + 0.5·reds) for water kinds 5 / 11; water ×2 vs this crab.
- Crab attacks on Elise (Def 43 with 2 shields): pincer strike (states 1 / 2, active ticks 25–40, chosen when Elise is in front
  < 15) 8; bubbles (state 4) 10; eruption (state 5) lava blobs 11; Super Armor (Y,Y; timer `0x9c48e1c` = 1800) halves hits (4).
- Stones: 30% drop per landed damaging sword hit (colour uniform, `sub_4383C0`) — the only stone source; drops and floor
  stones expire.
- Riddle: all 4 pits → `0x446dd0` reveal at f192367 (once-byte `0x9b272e8[15]` = 1, `chest_reveal` 120). Chest not located /
  opened (prop pool showed only kind 8 at (−13, 32.3, 129)); the once-byte reads 0 again after the map change.
