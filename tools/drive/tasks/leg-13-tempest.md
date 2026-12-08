---
name: leg-13-tempest
start: leg-12-zephyr
steps:
  - The Tempest (map 27) cleared: map == 27 and clear != 0
  - Mountain Summit (map 28) entered: map == 28
forbid:
  - dies: scene == 1 and hp <= 0
---
**Campaign leg 13** (owner policy: agents play the game, route from the guides). Start = leg 12's filed scenario
(`rd new leg13 --from leg-12-zephyr`: 83,420 f from `save:da9f18de51aec3d2`, ~80 s replay; The Tempest `map` 27 (mapscript 30, inline case in
`0x4406b0`) entered 40 ticks ago at (0, −1, −220), stage timer `0x9b272b4` = 40, Elise **hp 43 / 52**, 0 stones, `stone_cap` 3, money 6280,
Attack 64, Defense 43, M-Def 55 (Hallowed Charm in row 2), 41 actors). Route = `docs/game/walkthrough.md` §4 Zephyran Ruins item 5 (read every
`[RD …]` note in `docs/game/*.md` — `[RD leg11]` / `[RD leg12]` are new —, `docs/game/side-content.md` The Tempest row, `docs/game/mechanics.md`
(stones, casts), `tools/drive/tasks/leg-12-zephyr.md` Result; `rd exits leg13`).

**The Tempest (`map` 27):** confusing loop; to progress jump down to the lower level (left at fork 1, straight at fork 2, jump by the stairs on
the left) [LYNX]. The clear counts **all 41 actors**: skeletons type 3 ×13 (160; revive unless the killing blow is magic — check how the
skeleton's revive / death works in its AI before planning: maybe a downed skeleton finished by a 1-stone cast is enough, and how long the
down lasts), eyeballs 75 ×10 (210, hit 16 with the charm), type 76 ×9 (130), bombs 43 ×5 (some at y 99–124: reachable from where?), slimes
27 ×2, **giant bomb type 84 (1000 hp) at (−191, −19.7, 110)** (lightning columns). Stones drop from kills: plan the order so a stone is on top
when a skeleton is down (`fight --magic`, `rd pool obj`). Forward exit `pz > 287` (clamped until the clear) → `map` 28.
Optional, one search attempt from the entry at most: Eskimo Shoes chest = within 8 of (−62, 257) at py > 87 before the stage timer hits 1800
(NEO: needs Speed + Winged Boots, which we lack). Map 28 (Mountain Summit) = the Aeolian Wyvern boss stage: code-read its clear / forward
exit / any riddle for `docs/game/bosses.md` #4, but do NOT start the fight. Stop ~40 ticks after arrival at `map` 28.

**Hp:** a world-map refill now costs Story Mode → maps 23 → 27 again: avoid; `fight --hp-floor N`, heal drops.

Tools (new since leg 12): `fight --max-drop 6` now also prunes falls inside its searches and stone fetches (not only the chase). Climbs
between levels: `rd search --score py --goal "py > N"` (nav has no height map). `undo` after `fight` walks its internal steps: savestate
(`rd ck R save NAME`) before each fight you might want to take back.

Split: if this leg passes ~35k frames of its own, stop at the next clean point (Tempest cleared, or a stage entry) and report.

Rules: `tools/drive/DRIVER.md`. Name every state a step uses (`rd ram leg13 define …`; report address, meaning, validation).

Finish: `rd check leg13 tools/drive/tasks/leg-13-tempest.md` PASS → `rd verify leg13` MATCH → LOOK at the end frame (do not file: the orchestrator
files `rd file leg13 leg-13-tempest`). Report: runs, frames, each step's frame, named state, enemy types (hp, element, damage), end stats (hp /
maxhp / money / items / equipment / stones), looks, guide corrections (`[RD leg13]` lines), exits added, map-28 code read, what the tool lacked.

## Result (driver, 2026-12-08) — complete
Run `leg13` (from `leg-12-zephyr`, replay 83 s) → end f119196 (35,776 f this leg; just past the ~35k split mark, finished at the
clean point = map 28 arrival + 40). check PASS (2 steps), verify MATCH (wine, rng 89c435c7, sem 9aed9c82fba2f902). Steps: 1 f118663
(`clear` = 1, last actor bomb 40 dead), 2 f119156 (map 28 at (−69.2, −20.55, −8.4); exit crossed at x −62.9, f119155). Pictures: f119196
(Mountain Summit snow slope, round arena minimap, hp 47/52), f118700 (exit corridor, glowing gate), f86569 / f90090 / f83460 (maze walkways).
- **Actors (41, all counted):** skeletons 3 ×**14** (160), eyeballs 75 ×10 (210), type 76 ×**8** (130; hit 18), bombs 43 ×**6** (120), slimes
  27 ×2 (60), giant bomb 84 ×1 (1000). (Task said 13 / 9 / 5.)
- **Skeletons** (`FUN_0042a210` + live): a sword killing blow refills hp to max and sets live 2 (down); gets up at a_tick 60, live 1 at 100;
  `a_down` (+2700) stays 1 after it rises (not a "down now" flag: use `a_live == 2 and a_hp > 0`). Recipe used 13×: sword to ≤ 45 with
  `--avoid "count(actor, a_live == 2 and a_type == 3 and a_hp > 0) > 0"`, then a locked-on 1-stone red / blue / green cast. Yellow 1-stone
  casts did nothing to a 29-hp skeleton (2 searches, 0 kills): skeleton = earth (lead: same element = 0).
- **Stones drop from sword hits, not kills** (code: attack-object hit path calls `0x4383c0` (random kind, crystal flags force every 2nd)
  with a per-hit chance; kills drop coins / items from the type table `0x5249f8 + 100*type`: [2] base hp, [3] coins, [23]/[24] item / ‰).
  On narrow walkways most fall into the void (obj y −157.7, still listed by `rd pool obj`; deathheight −50 in stage.idx 4-5).
- **Bomb death blast:** 39 hp at 1.4 units (bomb 7, f99199, branch undone), 1–2 at range; knockback pushed Elise off the y-97 platform
  (undone). Giant bomb 84: death blast 60–80 ticks after its hp 0 (f113757; hp 33 at f113817, 0 at f113837) took Elise 33 → 0 at close range (branch undone); killed with a locked-on
  red cast from > 25 away, hp 0 f113943, slot freed f114041, no hp lost. Its lightning columns = haz kind 70, 6 hp. Heal drops = obj kind 88
  (hp 37 → 52 by f98335; 33 → 52 f113751), kind 5 = coin.
- **Layout** (floors from the map mesh `xfile/wind_iseki/4-5maiz.x`, world = (−x, y, z) after its frame transform; floors = faces with
  n_y < −0.6): entry corridor x 0 y −1 → ramp up to the fork (0, −105) y 20–22. +x diagonal y 22 → ramp x 80–85 up to J1 (85, 40) y 40.
  J1 → bridge west z 35–45: 40→66 (x 50), 66 flat (x 50..−50), 66→99 → J2 (−105, 45) y 97–99 → ramp x −107..−119 south up to y 122–124
  (z −20..−38, dead end, bomb 17). J1 → NW diagonal y 38–40 → J3 (35, 105) → bridge east 40→19 → x −25 column y 17–19 (z 50..100) →
  ramp south down to y −26 (z −40) → east ramp −27→−1 → y 1 area (x −105..−120, z −65..−95) → ramp up west to the fork (the loop).
  Below: x 20..30 column (y 35 at z −30, −17 at z 50..90, −10 at z 110, up to 25 at z 185); z −30..−45 bridge (x 35 y 37 .. y 56 at x −5..−25
  .. y 33 at x −85) → room y 32 (x −90..−140, z −10..−60) → ramp north down along x −105..−115 to y −24 → column north → z 148 east →
  bottom room (x −150..−200, z 45..150, y −24: 5 skeletons, 3 type 76, giant bomb). Top: (25, 190) y 25 → x 10 → ramp south up to the
  y 57–59 platform (x −10..17, z 119..134) → ramp x −1..−10 north up to y 90 (z 194) → z 186–200 walkway west → x −62 north to pz 287.
  Drops used: J3 walkway (25, 104) north + B → x 30 column; 66 bridge (−25, 43) north + B → x −25 column; bridge east end → diagonal.
- Order: skel 3, skel 2 (entry), eyeballs 0/1/5/6/13, 66 bridge (bomb 14, skel 15), bombs 16/17, x −25 column (eyeballs 8/9/10, bomb 7), NW
  diagonal (skel 12/11), x 30 column (skel 35, type 76 34), bridge (eyeball 33, skel 32), room y 32 (76s 29/30/31), slimes 28/27, bottom
  room (skel 24/25/26/22/23, 76s 19/20/21, giant 18), top (eyeball 36, skel 37, 76 38, skel 39, bomb 40). Eskimo Shoes: not attempted
  (timer already 40 at start; NEO says Speed + Winged Boots).
- Named (run vars): `stage_t` = s32 0x9b272b4 (stage timer, Eskimo chest needs < 1800; 40 at start), `skel_left` = `count(actor, a_type == 3)`
  (14 → 0), `summit_phase` = s32 0x9b27394 (map 28 boss phase, 0 at the end).
- **Map 28 code read (0x453840):** phase 0 → 1 when Elise stands on ground above y −1 (`0x9c48c10 == py > −1`; arrival height −20.55 keeps
  it 0); 1 → 2 within 24 of (0, 0) (intro, control locked); boss actors at phase-2 tick 622 (types 47/48/49, 90–92 / 93–95 by difficulty
  0x9e6d7f0); phase 3 at 892 sets story byte slot +14291. Arrival spawns types 7 / 8 at (0, 0.65, 0) (hp 160). Boss slot 0x9dbe72c (2).
  Body down → at its +2720 counter 60 all other actors die except 48/49/91/92/94/95; `0x446dd0` (hidden reveal) once no 48/49/91/92/94/95
  is live (> 60 ticks after the spawn). No forward exit in the script.
- End (f119196): **hp 47 / 52**, money 7010 (+730), stones 0, `stone_cap` 3, `inv_n` 6, equip 16 / 27 / 16 / 2 (unchanged).
