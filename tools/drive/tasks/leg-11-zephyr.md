---
name: leg-11-zephyr
start: leg-10-zephyr
steps:
  - The Windmill Bridge (map 25) cleared (clear = 2 here, banner 380 running, windmill door prop 7 opened): map == 25 and clear != 0 and banner > 0
  - Engine Room (map 26) entered (split here, past 50k frames; Engine Room + The Tempest move to leg 12): map == 26
forbid:
  - dies: scene == 1 and hp <= 0
---
**Campaign leg 11** (owner policy: agents play the game, route from the guides). Start = leg 10's filed scenario
(`rd new leg11 --from leg-10-zephyr`: ~33k frames from `save:da9f18de51aec3d2`, about a minute; The Windmill Bridge `map` 25 (mapscript 28)
entered 40 ticks ago, f32739, Elise **hp 46 / 52**, 0 stones, money 5790, Attack 64, 33 actors). Route = `docs/game/walkthrough.md` §4
Zephyran Ruins items 3–5 (read every `[RD …]` note in `docs/game/*.md` — `[RD leg09]` / `[RD leg10]` are new —, `docs/findings/field-state.md`,
`docs/findings/map-exits.md`, `tools/drive/tasks/leg-10-zephyr.md` Result; `rd exits leg11` per map, code-read each forward exit from the map
script `0x4406b0` (map 25 → case 28, 26 → 29, 27 → 30: check) and add it).

**Hp:** leaving to the world map refills hp to max (leg 10), but Story Mode then restarts at Forest of Miasma — a long way back. Prefer heal
drops / `fight --hp-floor`; if hp gets low, compute whether the world-map trip is cheaper than fighting on, and say so.

1. **The Windmill Bridge (`map` 25, 33 actors):** the north bridge is broken — Winged Boots (air-dash) would cross it, but we don't have them
   (the Ch2 Winged Boots chest was revealed, never opened); go east via the lower level. ⚠ [WUR]: wandering under the bridge can void the
   hidden trigger until reload (not ours to chase). Clear → forward exit → `map` 26.
2. **Engine Room (`map` 26):** strong eyeballs + green slimes on the bottom floor; exit on the top level: entrance path down → south stairs →
   gear platform → stairs up. Clear → `map` 27. Stop ~40 ticks after arrival at The Tempest (`map` 27).

Tools: `rd fight --hp-floor N --magic KIND ..`, `rd pool`, `rd nav --y Y --jump` (ledges; there is no height map: look at pictures early when
a route is vertical — leg 10 lost ~10 calls finding a fossil-top exit). Known: `nav --leave` takes ANY map change as arrival (it went forward
instead of back once): check `map` after it.

Split: past ~50k frames at a clean stage entry.

Rules: `tools/drive/DRIVER.md`. Name every state a step uses (`rd ram leg11 define …`; report address, meaning, validation).

Finish: `rd check leg11 tools/drive/tasks/leg-11-zephyr.md` PASS → `rd verify leg11` MATCH → LOOK at the end frame (do not file: the orchestrator
files `rd file leg11 leg-11-zephyr`). Report: runs, frames, each step's frame, named state, enemy types (hp, element, damage), end stats (hp /
maxhp / money / items / equipment / stones), looks, guide corrections (`[RD leg11]` lines), exits added, what the tool lacked.

## Result (driver, 2026-12-07) — split at the Engine Room entry
Run `leg11` (from `leg-10-zephyr`, replay 42 s) → end f54749 (22,010 f this leg; split past 50k at the map-26 entry, so the Engine Room
and The Tempest steps move to leg 12). check PASS (2 steps), verify MATCH (wine, f54749 rng ffc981d7 sem 53eb36ac6640e9cb). Steps: 1 f52272
(map 25 clear: `clear` = 2, `banner` 380) · 2 f54709 (map 26 at (−47, 35, −115); crossed z 139.44 at py 29.0, x −2.15, f54693).
- **The Windmill Bridge** (map 25, mapscript 28 = `0x452bb0`), 33 actors: green slimes type 27 ×9 (60 hp; 0 dmg taken), type 22 ×4 (120 hp,
  float ~3 above the deck), caterpillars type 2 ×4 (120), flame caterpillars type 14 ×6 (120), type 36 ×1 (400, on the deck at (0, 30.8, 2.8)),
  skeletons type 3 ×2 (160, lower level (1..6, −25.7, 102.5) on a ~3.5 step: revive unless magic), red mushroom clams type 23 ×11 (120; ~1–3 hp
  per approach: all the hp this leg went to them). Sword-only except the skeletons. Elements not measured.
- Layout: upper deck y 29 from the start (0, 29, −162) to ~z 70 (south half) and a north part (x −19..−22, z 85..99, y 29) that leads to the
  windmill door (0, 30, 122) and the exit (`pz > 139 and py > 28`); the deck between is broken. Lower level y −26..−30 (x −20..45, z −18..120,
  with void pits: falling = **−3 hp and respawn at the start** (0, 29, −147) — usable as a teleport back). East route: lower level north
  (−19, 130) → corridor east to (−81, −4.7, 167) → stairs up to (−27, 5, 141) (clam 31) → up again to the north deck (−19, 28.3, 99) (both
  found by `rd search --score py`, not by nav). West: from the south deck (−100, 29, −73) a staircase descends west/north to (−104, 10.6, −56)
  and on to (−61, −8, −37) (clams 18 / 19).
- Clear (f52272): `clear` = **2** (not 1), banner **380**, prop 7 (kind 12, the boulder in the windmill door (0, 30, 122)) state 0 → 1 = the
  door opens (looked: f52400 / f52560, windmill turning), prop 6 (kind 13, the blades at (0, 132, 161)). Elise frozen until banner 0 (f52652).
- Hidden chest (code): within 12 of (0, 84) only while `bridge_under` (0x9dbe6bc) == 0; it is set the tick after py < 25 (f40613, fell off
  the deck) — voided; prop 5 (kind 8, state 3 = hidden) sits at (5, 29, 84).
- Named: `bridge_under` (s32 0x9dbe6bc; validated 0 → 1 f40613 at py 24.09, after py 24.55 the tick before), `door25` (prop
  `0x9dbe718` state; validated 0 → 1 on the clear tick f52272). Existing: `map clear banner`.
- Map 26 on arrival: 33 actors = type 27 ×12 (60), 75 ×13 (210), 76 ×5 (130), 43 ×2 (120, bombs), 25 ×1 (120: not counted by the clear;
  all type 25 dead = hidden chest).
- End (f54749): **hp 23 / 52**, money 5990 (+200), stones 0, `stone_cap` 3, inventory unchanged (`inv_n` 5), equip 16 / 40 / 16 / 2; slot
  +14960+28 = +15060+28 = 1.
- Hp for leg 12: 23 / 52 at the Engine Room door with 33 fresh actors (13 × 210 hp). The world-map refill means Story Mode → map 23 again and
  walking 23 → 24 → 25 → 26 (exits recorded open; whether 24 / 25 open at arrival like 23 did is not checked) — leg 10 needed ~1.1k frames for
  23 → 24 with the exit open. Recommend: try heal drops / `--hp-floor` in map 26 first; refill only if it drops below ~15.
