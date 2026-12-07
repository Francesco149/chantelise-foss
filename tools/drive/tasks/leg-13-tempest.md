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
