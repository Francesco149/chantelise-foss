---
name: leg-10-zephyr
start: leg-09-town-zephyr
steps:
  - back via map 24 back edge -> map 23 (cleared, 0 actors) -> map 23 back edge -> world map; hp refilled to maxhp the tick scene 1 -> 8: scene == 8 and hp >= maxhp
  - town (world map point 0) with full hp: map == 0 and scene == 1 and hp >= maxhp
  - in-game save in town committed (pause > D x5 > Save: 'Game Saved' saved_msg 60 sets save_step 1; at 15 save.dat is written, save_step 0): map == 0 and scene == 9 and saved_msg > 0 and save_step == 0
  - Zephyran Ruins > Story Mode starts stage 1 again (Forest of Miasma, 36 actors respawned, clear preset = forward exit open; picking a stage row = Practice Mode): map == 23 and practice == 0 and clear != 0 and actors > 0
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

## Result (driver, 2026-12-07) — complete
Run `leg10` (from `leg-09-town-zephyr`, replay 21 s) → end f32739 (18,732 f this leg, no split). check PASS (7 steps), verify MATCH (wine,
f32739 rng d3caf102 sem 2cb1d8e8625f117b). Steps: 1 f15052 (world map, hp 4 → 52) · 2 f15121 (town) · 3 f15248 (save committed) · 4 f15447
(Story Mode → map 23) · 5 f16589 (map 24, hp 52 / 52) · 6 f32127 (clear) · 7 f32699 (map 25 at (0, 29, −162)).
- **Hp refill = the world map:** hp 4 → 52 (= maxhp) on the tick scene 1 → 8 (f15052, map 23's back edge); town itself not needed. Writer not
  pinned: `sub_437690` (hp = maxhp, stones cleared, once-bytes 0x9b272e8 zeroed) is the only maxhp→hp writer by name; its field-tick
  callers (0x440890) are on the practice / mapscript 42..48 paths — lead.
- **Save:** pause › D×5 › Save → 'Game Saved' f15234 (`saved_msg` 59); the file is written 14 ticks later: `save_step` (0x9e88770) 1..14, at
  15 `r_save_io_commit_slot_464950` → save.dat, back to 0 (f15248). `rd save` right after 'Game Saved' returned the START save's digest
  (fixed: it now refuses). **`save:eda1a47743de6867`** (51,232 B, Ch4 town, hp 52 / 52, money 4870, f15248).
- **Zephyran menu (wm_point 5, A):** rows `Story Mode` / `Forest of Miasma` / `Emperor-Bug's Tomb` (each stage row with
  `BestTime --:--:-- Treasure`). Story Mode → map 23 (stage 1 again: 36 actors respawned, but `clear` = 1 from arrival = forward exit open).
  A stage row → that stage in **Practice Mode** (`practice` 1; tried on Emperor-Bug's Tomb → map 24, rewound).
- **Emperor-Bug's Tomb** (map 24): water floor (py −12.8; fish type 52 ×30, 50 hp, ~1 dmg); the entry platform slopes one way into the
  water. East ledge (y 0.2..2.2, x −42..−61, z −46..−17: caterpillars type 2 ×6, 120 hp, 0 hits taken) reached by a ramp along the east
  wall from (−50.7, −6.9, 85.4) (red mushroom-cap clams type 23 ×4, 120 hp, 1 dmg per hit; a red stone from the water hit the ramp's
  underside). The fossil: ribs / jumps from the east ledge up to the ridge (y 23–30); the giant bomb type 43 (120 hp, moves on the ridge)
  died to sword 60 + a 2-red-stone cast (lock on X, `C*50`: "Kabooooom!", 93 shown) f32117 with no hp lost (a sword kill knocked Elise off
  the ridge, 2 dmg, rewound). Exit tunnel = the fossil's north tip at height 27.5: ridge → (10.9, 28.5, 50.8) → (5.5, 27.5, 106) → z 116.4.
- **Hidden chest** (code: within 5 of (0, 106), py > 25, `inwater` == 0, not arrived from map 25): the exit route passes inside its radius
  at py 27.5; `inwater` (0x9c48ec4) counts ticks in the water (from f16709 here) → not revealed. Needs a water-free route entry → fossil.
- **End (f32739):** hp 46 / 52, money 5790 (+920 coins), stones 0, `stone_cap` 3, inventory Wooden Shield ×2, Strongarm Band (40), Music
  Box (53), Silver Gauntlet (2) (`inv_n` 5); equip 16 / 40 / 16 / 2; slot +14960+27 and +15060+27 = 1. Map 25 (mapscript 28): 33 actors.
- Looked (win): f16629 (tomb arrival, fossil skull), f26102 (water floor), f27866 / f28420 (clam on the east-wall ramp, red stone "FWAC"
  into the ramp), f31517, f32118 (bomb kill), f32680 (Elise on the north-tip ledge before the tunnel), f32739 (Windmill Bridge start: 3 green
  slimes, colonnade, hp 46 / 52).
