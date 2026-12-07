---
name: leg-11-zephyr
start: leg-10-zephyr
steps:
  - The Windmill Bridge (map 25) cleared (clear banner running): map == 25 and clear != 0 and banner > 0
  - Engine Room (map 26) entered: map == 26
  - Engine Room cleared (clear banner running): map == 26 and clear != 0 and banner > 0
  - The Tempest (map 27) entered: map == 27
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
