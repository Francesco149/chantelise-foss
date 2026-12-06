---
name: leg-04-town-ignan
start: leg-03b-terran
steps:
  - Ch2 town: Elma's door event (iv1_9 -> iv2_1) done, world-map point 3 Ignan Ruins open (st_ignan = save slot +14261; also +14265 Familiar Forest, +14271 Elma Ch2 done): map == 0 and scene == 1 and st_ignan == 1 and st_elma2 == 1
  - Aira's Ch2 event (st_aira2 = +14274), 2 Wooden Shields bought (500 + 1000; 3rd = 2000 > money 730) and equipped in 2 of the 3 slots (eq_slots = int16 slot +36; equip0..2 = slot +13880 + 4i): map == 0 and st_aira2 == 1 and eq_slots == 3 and equip0 == 16 and equip1 == 16
  - Ignan Ruins stage 1 (The Mountain Path) entered (world map point 3 > Story Mode): map == 9
  - both bee hives destroyed (actor type 30, 250 hp; script 0x44ed30 spawns bees, type 18, while a type-30 actor lives): map == 9 and count(actor) > 20 and count(actor, a_type == 30) == 0
  - stage 1 cleared (clear banner running): map == 9 and clear != 0 and banner > 0
  - stage 2 (Volcano Path) entered (forward exit: py > 20 and pz > (px + 2) * 0.43 + 100, on the upper exit pad): map == 10
forbid:
  - dies: scene == 1 and hp <= 0
---
**Part a** (2026-12-06, run `leg04`, f75104 -> f101900): Ch2 town + Ignan 2-1 cleared, ends 40 ticks after the Volcano Path (`map` 10) arrival, hp 8 / 30. leg04b starts there (`rd new leg04b --from leg-04-town-ignan`): Volcano Path, 50 actors, low hp.
**Event-buffer hazard** (rhost): the `.ivt` loader `0x45c6e0` reads one byte past the file in a reused malloc(0x10000) block; a stale 0x0d / 0x0a there overruns its 1 KB line buffer (crash at `0x45c7b5`). Hit at Elma's Ch2 door straight from `leg-03b-terran` (stale iv1_8, byte 1713); a world-map round trip first reuses the block for world-map pixels and avoids it.

**Campaign leg 04** (owner policy: agents play the game, route from the guides). Start = leg 03b's filed scenario
(`rd new leg04 --from leg-03b-terran`: Ch1 done, back in town `map` 0, f75104, 3rd equip slot shown). Route =
`docs/game/walkthrough.md` §Ch2 town + §2 Ignan Ruins (read every `[RD …]` note in `docs/game/*.md`,
`docs/findings/field-state.md`, `docs/findings/map-exits.md` first; `rd exits leg04` per map). Map indices: Ignan 2-1..2-7
= `map` 9..15 (`map-exits.md`).

1. **Ch2 town:** fortune-teller (Elma) event, Aira's new dialogue / stock, church (north, middle-left, not on the minimap)
   open. Find what gates the world map's new points (Ignan Ruins + Familiar Forest): story bytes in the save-slot struct
   (`0x9c3c368 + 17068·slot`, legs 1–2 named +14252.. the same way) → `vars.json` names (`st_…`). Replace step 1's
   predicate with the real gate.
2. **Equipment:** open pause (scene 9) › Equipment; name the equip slots (3 now) and the item inventory (ids / counts;
   `rd ram mark/diff` around an equip change or a purchase). Equip a 3rd item (whatever is held; buy one at Aira's if
   money allows: Wooden Shield / Leather Glove / staff; Water Crystal 20,000 is for the Crab later, note its price and
   money). Replace step 2's predicate with the named slots (e.g. `equip2 != EMPTY`).
3. **World map → Ignan Ruins Story Mode → `map` 9 (The Mountain Path):** mushrooms; bees paralyse and respawn until their
   2 hives are destroyed (hives: name them if they are actors / props). Clear → forward exit (`rd exits`) → `map` 10.
4. **Continue while frames allow:** Volcano Path (`map` 10, rolling boulders), Lava Pools (`map` 11). Add step lines per stage
   (entered / cleared) as you go.

**Split** past ~50k frames from the start (~f125k) at a natural boundary (a stage entry): stop there, check / verify that
part with the steps reached (trim the task file), report, and say where `leg04b` starts. Do not go past `map` 12
(Entrance to the Ruins) in this leg.

Hp: watch it; paralysis / boulders are new. If something keeps killing Elise, report numbers (damage per hit, source actor
type) instead of forcing it.

Exercise on the way when cheap (`docs/game/exercise-checklist.md`): E4 church hint (cost), shop purchase, equip change,
chest open.

Rules: `tools/drive/DRIVER.md` (call budget, the loop, input bits; `rd nav` / `walk` / `chase` / `fight`). Name every state a
step uses (`rd ram leg04 define NAME …` in the run's vars; report address, meaning, how validated). Steps are ordered
predicates over named state: replace / add step lines here as you learn the state (labels stay human-readable; keep the
given steps' intent).

Finish: `rd check leg04 tools/drive/tasks/leg-04-town-ignan.md` PASS → `rd verify leg04` MATCH → LOOK at a picture of the
end (do not file: the orchestrator files `rd file leg04 leg-04-town-ignan`). Report: runs, frames, each step's frame, named
state (address, meaning, validation), end stats (hp / maxhp / money / items / equipment / stones), looks, guide corrections
(`[RD leg04]` lines for `docs/game/`), exits / chests `rd exits` lacks or gets wrong, what the tool lacked.
