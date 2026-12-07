---
name: leg-08b-jelly
start: leg-08-aquan
steps:
  - Electrojelly spawned and the intro done (mapscript 23 0x44e7c0: type 35 into actor slot 0 at tick 2; control from tick 290): map == 21 and bossclock > 290 and s32(0x57fd30 + 0x420) == 35 and s32(0x57fd30 + 0x424) == 1
  - Electrojelly defeated (slot 0 +0x424 live 1 -> 2): map == 21 and s32(0x57fd30 + 0x424) == 2
  - post-boss story done, back in town (map 0): map == 0 and scene == 1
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
