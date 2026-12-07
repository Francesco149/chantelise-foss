---
name: leg-07-aquan
start: leg-06-town-aquan
steps:
  - Bridge to the Ruins (map 17) cleared (clear banner running): map == 17 and clear != 0 and banner > 0
  - Spiral Corridor (map 18) entered: map == 18
  - Music Box chest opened (map 18 prop 0, kind 7; chest0 = its state 0x9ce398c, 0 -> 2) and Music Box (item 53) in the inventory: map == 18 and chest0 == 2 and has_musicbox == 1
  - Spiral Corridor cleared (clear banner running): map == 18 and clear != 0 and banner > 0
  - Underwater City (map 19) entered: map == 19
forbid:
  - dies: scene == 1 and hp <= 0
---
**Campaign leg 07** (owner policy: agents play the game, route from the guides). Start = leg 06's filed scenario
(`rd new leg07 --from leg-06-town-aquan`: Bridge to the Ruins `map` 17 entered 40 ticks ago, f242028, Elma, **hp 33 / 40**, 2 stones
(blue newest, yellow), money 3230, equip Wooden Shield / Strongarm Band / Wooden Shield, `stone_cap` 3). Route = `docs/game/walkthrough.md`
§3 Aquan Ruins items 2–4 (read every `[RD …]` note in `docs/game/*.md` — the `[RD leg06]` lines are new —, `docs/findings/field-state.md`,
`docs/findings/map-exits.md`; `rd exits leg07` per map; code-read each forward exit from the map script `0x4406b0` and add it).

1. **Bridge to the Ruins (`map` 17):** 2 blue bombs (fire weakness; they explode — last hit by magic from range, locked on), 3 armored
   knights — lure one at a time (the Ignan knight's front was hittable after all, and lava / pits kill outright: look for a drop here).
   Clear → `map` 18.
2. **Spiral Corridor (`map` 18):** 💎 open chest to the left **before** climbing = **Music Box** (exercise: chest open). Chests (prop kind
   7 / 8) open, code-read lead (FUN_00438480 prop loop), only to a **magic object** of type 2 / 3 / 4 / 22 / 25 / 27 hitting above the
   prop base: find which cast makes one (try a 1-stone cast at it, locked on if possible), report what opens it and the item it gives
   (`rd pool R prop`, inventory before / after). Clear → `map` 19. Stop ~40 ticks after `map` 19 arrival.

Elements: same-element casts do 0 (blue on water enemies did 0 in leg 6): `rd pool` has no element column — note each enemy type's
element as you learn it. `rd fight --magic KIND ..` (new: fetch a castable stone, then lock-on + 1-stone cast searches) — pick kinds the
enemies are not.

Split: past ~50k frames at a clean stage entry.

Rules: `tools/drive/DRIVER.md`. Name every state a step uses (`rd ram leg07 define …`; report address, meaning, validation).

Finish: `rd check leg07 tools/drive/tasks/leg-07-aquan.md` PASS → `rd verify leg07` MATCH → LOOK at the chest opening and the end frame
(do not file: the orchestrator files `rd file leg07 leg-07-aquan`). Report: runs, frames, each step's frame, named state, enemy types
(hp, element, damage), the chest mechanics, end stats (hp / maxhp / money / items / equipment / stones), looks, guide corrections
(`[RD leg07]` lines), exits added, what the tool lacked.

## Result (2026-12-07, run `leg07`, f242028 -> f273191, 31,163 frames)
Steps: Bridge clear f256326 · Spiral Corridor f256999 (first-visit dialogue to f257729) · Music Box chest opened f258359, Music Box in the
inventory f258480 · Spiral Corridor clear f272342 · Underwater City (`map` 19) f273151 at (58, 0, −96), 29 actors; end 40 ticks later.
End: hp 18 / 40, money 3490, inventory Wooden Shield ×2, Strongarm Band, Music Box (53); equip 16 / 40 / 16; 1 stone (yellow).
- Bridge (`map` 17, 20 actors): fish type 1 ×15 (45 hp; a 1-stone red / green cast kills), blue bombs type 42 ×2 (120 hp; red cast 85,
  sword 21; death blast 1–3), armored knights type 36 ×3 (300 hp). Walled bridge (no drop). Knight: code (`FUN_00438480`) zeroes any
  player attack object travelling into its front half (|angle| < 90° vs facing +1052) — a locked-on green cast from the front did 0;
  sword 4–16 from the front, 17–56 from the side / behind (rd fight jump attacks); ~2,900 frames for 3 knights. Clear = `clear` 2, banner
  180, gate prop `s32(0x9dbe718)` (29) 0 → 1. Bridge deck walkable to z ~80; `rd nav 0 165 --jump` reached z 160.5 (route not inspected).
- Spiral Corridor (`map` 18, 21 actors): fish 1 ×10, winged blue eyeballs type 74 ×8 (142.5 hp; picture f270666; blue 1-stone 41, sword /
  jump 21–24, touch 3), bombs 42 ×3. Flyers chasing Elma over the central void sink 0.1 / tick to whatever is below; below y −9.5 (pit at the
  bottom, e.g. ~(30, 54)) any actor dies — 9 of 21 died that way (fish jump in on their own). Elma falling in: −3 hp, back on the ground floor.
  Ramp: ground (−8, 85) → east (9, 85) → (41, 70, h10) → (31, 18, h21) → (−4, 6, h30) → (−40, 40, h44) → (−21, 84, h55); +56 h per turn;
  exit at h > 150 south of the line (−26, −1.3)..: crossed at (−26.2, h150.8, −1.6).
- Chest: prop 0 kind 7 at (45.48, −1.09, 56.06), hit counter (state − 4) = 1: one melee swing (`A`, Elma's spear; picture f258360) opened it (state 0 → 2, f258359; open + music box rising: f258420): kind
  7 / 8 props are hit by attack objects of type 2 / 3 / 4 / 22 / 25 / 27 (code; the same set that breaks kind-1 props: the sword path, lead), not only magic. Item
  (`0x437ef0`, kind 7: by mapscript, 18..24 → 60) = field object kind 60 = item 53 + 7 (Music Box), rises ~100 ticks and is collected
  automatically (no input; f258480); pickup of 53 sets `0x9c5a95e` |= 1 (Sound Test unlock) and commits the save.
- Tool: `prop` pool p_x / p_z (+56 / +64) read the NEXT slot's position: the prop struct holds x y z at state − 612 / −608 / −604.
