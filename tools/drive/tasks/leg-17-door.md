---
name: leg-17-door
start: leg-16-palace
steps:
  - Sealed Door (map 33) cleared: map == 33 and clear != 0
  - in-game save in town before the final run (pause scene 9 > Save): map == 0 and scene == 9 and saved_msg > 0 and has_dark == 1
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
