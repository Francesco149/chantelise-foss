---
name: leg-10-zephyr
start: leg-09-town-zephyr
steps:
  - Emperor-Bug's Tomb (map 24) entered with hp refilled: map == 24 and hp >= maxhp
  - Emperor-Bug's Tomb cleared (clear banner running): map == 24 and clear != 0 and banner > 0
  - stage 3 (The Windmill Bridge) entered: map == 25
forbid:
  - dies: scene == 1 and hp <= 0
---
**Campaign leg 10** (owner policy: agents play the game, route from the guides). Start = leg 09's filed scenario
(`rd new leg10 --from leg-09-town-zephyr`: replays only ~14k frames from `save:da9f18de51aec3d2`; Emperor-Bug's Tomb `map` 24 entered 40 ticks
ago, f14007, **Elise hp 4 / 52**, 0 stones, money 4870, Attack 64 (Silver Gauntlet in slot 4), 41 actors). Route = `docs/game/walkthrough.md`
§4 Zephyran Ruins item 2 (read every `[RD …]` note in `docs/game/*.md` — `[RD leg09]` is new —, `docs/findings/field-state.md`,
`docs/findings/map-exits.md`, `tools/drive/tasks/leg-09-town-zephyr.md` Result).

1. **Hp first (4 / 52):** leave by the back exit (`pz < −117` → map 23, already cleared) → map 23's back edge → world map → town: does town
   (or the world map) refill hp? (leg 2 note: a town visit refilled hp in a search branch — confirm and name what does it.) Then world map →
   Zephyran Ruins → Story Mode: **which stage does Story Mode start now** (map 23's exit byte is set: can you pick stage 2 directly, or walk
   map 23 again)? Report the menu. While in town with full hp: **save** (pause › D×5 › Save, as leg 08b) and run `rd save leg10` — a fresher
   chain point (report the digest). Insert step lines for what you confirm (town, save) before the map-24 step.
2. **Emperor-Bug's Tomb (`map` 24, mapscript 27, 41 actors: type 52 ×30 (50 hp), 2 ×6 (120), 23 ×4 (120), 43 ×1 (120)):** masses of green fish —
   side / back attacks (or Super Armor 2 yellow); the final enemy = giant green bomb atop the fossil — jump between fossil segments (gaps).
   Clear → forward `pz > 116 and py > 0` → The Windmill Bridge (`map` 25). Stop ~40 ticks after arrival. Hidden chest (code-read in leg 9:
   (0, 106) with height > 25): try only if cheap.

New: `rd fight --hp-floor N` (a floor for the whole call — `--hp-budget` alone is per search and added up 52 → 4 in leg 9). Use it.

Split: past ~50k frames at a clean stage entry.

Rules: `tools/drive/DRIVER.md`. Name every state a step uses (`rd ram leg10 define …`; report address, meaning, validation).

Finish: `rd check leg10 tools/drive/tasks/leg-10-zephyr.md` PASS → `rd verify leg10` MATCH → LOOK at the end frame (do not file: the orchestrator
files `rd file leg10 leg-10-zephyr`). Report: runs, frames, each step's frame, named state, what refills hp, the Story Mode menu, the save digest,
enemy types (hp, element, damage), end stats (hp / maxhp / money / items / equipment / stones), looks, guide corrections (`[RD leg10]` lines),
exits added, what the tool lacked.
