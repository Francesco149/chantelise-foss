---
name: leg-17-door
start: leg-16-palace
steps:
  - Sealed Door first story clear = every actor dead (the map script sets the all-killed byte slot +15060 + 36 = killed33; clear stays 0): map == 33 and count(actor) == 0 and killed33 == 1 and pz < 80
  - door event watched, turned back (pz > 80 → event 5-5, Aira; +14300 / +14301 = door33_ev / door33_done; the doors open): map == 33 and door33_done == 1 and door33_open == 1 and pz < 84
  - Sealed Door cleared on a revisit (back to map 32, forward again: the init sets clear = 1): map == 33 and clear != 0 and count(actor) == 0
  - chest armed (clear != 0 and pz > 68 → chest33_arm 0x9dbe6bc = 1): map == 33 and chest33_arm == 1 and pz < 80
  - Rocket Glove (item 4) taken (pz < −67 → reveal, chest prop 2 at (25, −1.5), A): map == 33 and has_rocket == 1
  - town, Rocket Glove equipped (row 3, for the Popular Charm; pause screen Attack 124 — the live atk refreshes only on leaving the pause): map == 0 and rocket_eq == 1 and eq_s4 == 2 and eq_s1 == 50
  - in-game save in town before the final run (pause scene 9 > Save): map == 0 and scene == 9 and saved_msg > 0 and save_step == 0 and has_dark == 1 and rocket_eq == 1
forbid:
  - dies: scene == 1 and hp <= 0
  - walked through the Sealed Door into the final run (map 37 story / map 34 The Silhouette): map == 37 or map == 34
---
**Campaign leg 17 — Sealed Door, Rocket Gloves, final prep** (owner policy: agents play the game, route from the guides). Start = leg 16's
filed scenario (`rd new leg17 --from leg-16-palace`: 40,275 f from `save:17667fb639ba7290`, ~40 s replay; Sealed Door `map` 33 (mapscript 36 =
`0x454DB0`, init `0x454BA0`) entered 40 ticks ago at (0, −9.4, −123), Elise **hp 92 / 96**, Atk 64, Def 13, Mag 5, M-Def 90, money 1730, 0
stones, `stone_cap` 4; equipped Soul Pendant / Hallowed Charm / Popular Charm / Silver Gauntlet; held Wooden Shield ×2, Strongarm Band,
**Darkness Crystal** (71, unequipped)). Stage damage mult 2.5.

Read first: `tools/drive/tasks/leg-16-palace.md` Result (map 33 code read: door event, map 37 vs 34, the Rocket Gloves rule), `docs/game/walkthrough.md`
§5 `[RD leg16]`, `docs/game/bosses.md` rows 5–7 (Shadow Elise, Archdevil, last form — what gear they want), `docs/game/mechanics.md` `[RD leg15]`
/ `[RD leg16]` (damage formula, Soul Pendant, cast charge), `tools/drive/exits.json` maps 31–33.

1. **Sealed Door (map 33, 13 actors):** type 19 ×3 at **2500 hp** (identify them in code: AI, attacks, element, weak point?), 43 ×2 (150;
   bombs? → `fight --magic --keep-away 20`), 45 ×6 (62.5), 77 ×2 (212.5). Guides: alternating red ahrimans (kill the solid one), crown slimes
   (knockdown landing; fire crystal), ghosts, green bombs [DEV]. Clear it. ⚠ The door event fires at `pz > 80` after the first clear and
   walking through (`pz > 85`) starts the final run (map 37 → The Silhouette, no save between): **never go past pz 80 in this leg** except
   for a reason you state (the door event itself is harmless if you then turn back; say whether it sets anything that matters).
2. **Rocket Gloves:** the chest needs the stage clear flag `0x9dbe614` set, which a first story clear does not do; on a re-entry of an
   all-killed stage the init sets it. Back exit → map 32 → forward again → map 33 (flag set?) → `pz > 68` then `pz < −67` (code-read rule;
   name the state) → chest → item. Confirm it works or say exactly why not.
3. **Back to town:** back exits 33 → 32 → 31 → world map (Soul Pendant flag + hp refill) → town. Equip for the final run: Darkness Crystal
   (charged hit steals hp; guides: key) and Rocket Gloves (Atk) vs Soul Pendant / Hallowed Charm / Popular Charm / Silver Gauntlet — 4 rows,
   decide with numbers (bosses.md: Shadow Elise resists magic, sword it; Archdevil hands → summon; last form physical vs magic CONFLICT; our
   Def 13 vs M-Def 90). Check the equipment screen (LOOK). Pause › Save (from the town FIELD, not inside the shop) → `rd save leg17` → report
   the `save:DIGEST`, then find out how a new trip starts: Story Mode from the world map → does it restart at Path to the Palace (as Zephyran
   did), and is the door already open on a revisit? (read map 31/33 init code; a Practice row can't be the final run — check.)

Tools new since leg 16: `fight --magic --keep-away R` (casts only, never nearer than R: death-blast bombs), `fight --stones N` (N-stone casts:
charge C*14 / 50 / 90 / 125 — `--stones 2..4` not yet played: watch the first one), cast searches cycle the lock-on to a COND target, `fight`
restarts a crippled session (savestate pool) once and then stops with the reason.
Split: if this leg passes ~40k frames of its own, stop at a clean point and report.
Rules: `tools/drive/DRIVER.md`. Name every state a step uses (`rd ram leg17 define …`; report address, meaning, validation). Refine / add steps.

Finish: `rd check leg17 tools/drive/tasks/leg-17-door.md` PASS → `rd verify leg17` MATCH → LOOK at the end frame (do not file: the
orchestrator files `rd file leg17 leg-17-door`). Report: runs, frames, each step's frame, code read (type 19 etc.), chest rule outcome, the gear
decision with numbers, end stats, the save digest, how the final run starts, looks, `[RD leg17]` guide corrections, exits added, what the tool lacked.

## Result (driver, 2026-12-08): PASS, 33,424 f of its own (f40275 → f73699)
Run `leg17` (from `leg-16-palace`). check PASS (7 steps: 1 f64908 · 2 f67169 · 3 f67778 · 4 f68891 · 5 f69923 · 6 f73596 · 7 f73699), verify
MATCH (wine, f73699 rng 9d9312a4 sem 3100e375ddc42e8f). **`rd save` → `save:f831ca37a6967151`** (pause › Save in the town field f73685,
committed f73699). Steps rewritten (1 → 7); names `killed33 door33_ev door33_done door33_open chest33_arm has_rocket rocket_eq` (run vars).
- **Code read, Sealed Door actors** (stat table `dword_524A00`, 25 dwords / type: [0] hp, [1] coins, [2] Atk, [3] Def, [4] Mag, [5] M-Def,
  [6] element 0 fire / 1 water / 2 wind / 3 earth / 4 none, [17] % stone per landed sword hit of attack kinds 2/3/4/22, [21] drop item,
  [22] its ‰; hp × stage mult). **Type 19 = crown slime** (AI `sub_41DF10`): 1000 → 2500 hp, Atk 15, **Def 50**, Mag 0, **M-Def 10**, water;
  hops 3×, then alternately (a) spawns 1–3 **type-20 slimes** (30 → 75 hp, Def 0) while < 10 type 20 live (5–7: 2, < 5: 3) or (b) leaps
  at Elise, landing attack at state tick 31 + screen shake. Never hit Elise in ~25k ticks. Type 43 (150, Atk 45, Def 10, M-Def 40, wind) =
  bomb AI `sub_41CC80` (lunge within 10) + the death blast of 41/42/43/96. Type 45 (62.5, fire, 30 % stone), 77 (212.5, Mag 40, earth, flier).
- **Damage dealt** (`0x438480`, v152 = table row − 8): sword = Atk/2 − Def/4, attack kinds 4 / 22 / 25 / 62 / 63 / 66 / 69 = Atk − Def/4
  (jump attack measured 55 / 56 on the crown at Atk 64); magic = base × mult − (M-Def/4 − Mag/2), half on a same-element target; spell
  bases: Fire Ball 100 (fire), 0x5 80 water, 0xB 200 water, 0xC 90 wind, 0x13 150 wind, **0x17 300 earth (Meteor Impact: 320 measured on the
  crown f60203)**, 1 yellow 10 (0 on the bomb). **Darkness Crystal (item 71)**: equip = Def −10, M-Def −10 (screen 13 → 3, 90 → 45 for the
  Popular Charm), sets `byte_9C48F20`; hold A ≥ 60 ticks → release = attack kind 27: **damage = 20 − target Def/4 flat (Atk not used)**; on
  stage 38 a kind-27 hit calls the hidden-chest reveal `0x446dd0`. **No hp write for kind 27 found** (every hp gain goes through
  `0x46e510`: items, regen, Ferromin): the "steals hp" claim is unconfirmed.
- Kill route: 6 × 45 by `fight` (17 s), crowns by `fight --magic 0 2 --chunk 100` loops (~500–700 dmg / 95 s), Meteor Impact via
  `--magic 1 --stones 3`, bombs at 16 / 18 hp by a locked-on Aqua Splash (homing, ~60 ticks to land) from a search, 77 by a cast. hp 92 kept.
- **Door event** (taken, reason: the natural story order; checked harmless): pz 80.2 → event 5-5 (Aira), Elise put at (−8.8, −0.6), doors
  open; save-slot diff over the whole event = only +14300 / +14301 (+ play time). Turned back; pz never > 84.
- **Rocket Glove** (item 4, Atk +60): revisit 33 → 32 → 33: init clear = 1, 0 actors, doors open at once → pz 70.5 → `0x9dbe6bc` = 1 → pz
  −68.6 → chest prop 2 state 0 → A presses → f69923. Rule confirmed.
- **Gear (numbers):** enemy rows (× 2.5; stage mult 2.5 covers stage idx 34–49, `sub_41B7E0`): Shadow Elise type 66 5000 hp, Atk 15, Def
  10, Mag 30, M-Def 600; Archdevil body 62 7500 (Atk 50, Def 20, Mag 30, M-Def 250), hands 63 / 64 750 (Atk 30, Mag 50), 65 750 (Atk 50,
  Mag 50); last form 69 5000 / 70–72 750 (Atk 10, Mag 20 / 0). Incoming: physical 1.25·Atk − Def/4, magic 1.25·Mag − M-Def/4.
  Options (Soul Pendant kept: one +96 hp revival for the whole 3-stage run ≈ 11 magic hits of the charm it would replace):
  | rows 2–4 | Atk | Def | M-Def | sword vs Shadow (normal / full) | Shadow spell | hand magic |
  |---|---|---|---|---|---|---|
  | Hallowed + Popular + Silver (old) | 64 | 13 | 90 | 29.5 / 61.5 | 15 | 40 |
  | **Hallowed + Rocket + Silver (taken)** | **124** | 13 | 55 | **59.5 / 121.5** | 23.75 | 48.75 |
  | Hallowed + Rocket + Popular | 84 | 13 | 90 | 39.5 / 81.5 | 15 | 40 |
  | Darkness + Rocket + Silver | 124 | 3 | 0 | 59.5 / 121.5 (charged 17.5) | 37.5 | 62.5 |
  Taken: Atk ×1.94 halves the Shadow (84 → 42 normal hits) and hand fights for +8.75 per magic hit. The crystal is held (inventory),
  swappable in the field pause (leg 12 equipped in a dungeon) if its heal shows up live.
- **How the final run starts (code):** world map point 6, Story Mode = stage `dword_52D4B4[34·6]` = **34 = Path to the Palace (map 31)**
  always, start (0, −15, −398). Maps 31 / 32 / 33 init: all-killed byte set → clear = 1 at once, 0 actors; 33's doors open at init. So: walk
  31 → 32 → 33 → pz > 85 → +14302 == 0 → map 37 (story scenes) → The Silhouette. Practice rows = `dword_52D4A4[34·6 + 4·row]` = stages 34,
  35, 36, 37, 38, 39, 41 with `0x9b272b0` = 1: the door exit then only ends practice (`0x9b273ec`), never map 37: not the final run.
- World map: from point 6 `D` → point 2, `R` → point 0 (town), A.
- End f73699 (pause, Game Saved): **hp 96 / 96, Attack 124, Defense 13, Magic 5, M-Defense 55, money 1910**, stones 0, `stone_cap` 4,
  inventory 16 16 40 2 27 50 26 71 4 (`inv_n` 9), equip Soul Pendant / Hallowed Charm / **Rocket Glove** / Silver Gauntlet; held Wooden
  Shield ×2, Strongarm Band, Popular Charm, **Darkness Crystal**. Pendant flag 0.
- Looked (win): f73699 (pause, 'Game Saved', stats above), f73597 (Equipment: Soul Pendant / Hallowed Charm / Rocket Glove, Attack 124),
  f69923 (opened chest, 'Rocket Glove' banner, HP 92/96), f67000 (door event: Aira's seal circle on the door).
