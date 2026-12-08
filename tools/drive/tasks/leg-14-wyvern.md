---
name: leg-14-wyvern
start: leg-13-tempest
steps:
  - Aeolian Wyvern spawned, intro done (map 28 script 0x453840: summit_phase 2 -> 3 at phase tick 892): map == 28 and summit_phase >= 3
  - horns riddle (both side parts types 48 / 49 dead while the body lives -> 0x446dd0: once-byte 0x9b272e8[stage idx 31] = 1, chest prop 0 state 3 -> 0): map == 28 and u8(0x9b272e8 + s32(0x9c5b01c + 6968 * s32(0x9b272dc))) == 1 and s32(0x9ce398c) != 3
  - Soul Pendant (item 50) from the revealed chest (prop 0 at (-23, 28.6): one sword hit, then A on the floating item): map == 28 and inv_n == 7 and s8(sbase + 50) == 50
  - Aeolian Wyvern defeated (body = actor[s32(0x9dbe72c)] (slot 2), +0x424 live 1 -> 2; boss_hp reads 0x9dbe618 = slot 0 here, not the Wyvern): map == 28 and s32(0x57fd30 + 2848 * s32(0x9dbe72c) + 0x424) == 2
  - post-boss story done, back in town as Ch5 starts (Ch5 byte sbase+14293 set f142070; the town scene clears the 'story map next' byte sbase+14292 at its start f146453 and ends f149677): map == 0 and scene == 1 and event == 0 and u8(sbase + 14293) == 1 and u8(sbase + 14292) == 0
  - in-game save in town (pause scene 9 > Save; 'Game Saved' countdown 0x9e7bf14): map == 0 and scene == 9 and saved_msg > 0
forbid:
  - dies: scene == 1 and hp <= 0
---
**Campaign leg 14 — boss** (owner policy: agents play the game, route from the guides). Start = leg 13's filed scenario
(`rd new leg14 --from leg-13-tempest`: 119,196 f from `save:da9f18de51aec3d2`, ~2 min replay; Mountain Summit `map` 28 (mapscript 31 =
`0x453840`) entered 40 ticks ago at (−69.2, −20.55, −8.4), Elise **hp 47 / 52**, 0 stones, `stone_cap` 3, money 7010, Attack 64, Defense 43,
M-Def 55 (Hallowed Charm)). Read first: `docs/game/bosses.md` row 4 + the `[RD leg13]` Aeolian Wyvern note (the script read: phases,
spawn types 47 / 48 / 49 at phase-2 tick 622, side parts 48 / 49 survive the body; hidden reveal `0x446dd0` once no 48 / 49 is live),
`docs/game/walkthrough.md` §4 item 6, `docs/game/mechanics.md` (casts, elements), `tools/drive/tasks/leg-13-tempest.md` Result (skeleton /
stone / bomb lessons), `tools/drive/tasks/leg-08b-jelly.md` (the last boss leg: how it was planned and named).

**Before fighting, read the code** (as done for the crab and the jelly): the Wyvern actor AIs (types 47 / 48 / 49; find them via the actor
type dispatch), its hp, its phases (airborne / grounded: what brings it down — guides: any magic hit on the body), attacks and their
hazards, what the side parts 48 / 49 are (the horns?) and how they break, the element (guides: weak earth / yellow), and where stones come
from in this arena (sword hits on the arrival actors types 7 / 8, 160 hp? adds during the fight?). Write the plan down in the Result before
executing it. Guides: lock on early and keep the camera; ground phase → Meteor Impact (3 yellow) 2–4× or sword from the side; stockpile
yellows before calling it down; retreating downhill toward the entrance makes grounded breaths pass over; ice floor slides (no Eskimo Shoes).
**Riddle (optional, worth real effort):** break both horns before the body → hidden reveal → Soul Pendant [NEO][DEV][WUR] — confirm in code.

After the kill: the story plays (Chapter 4 end) and returns to town; follow it until control (`event == 0` in town), then Pause › Save, wait
until `save_step` commits (the file writes 14 ticks after 'Game Saved'), then `rd save leg14` → report the `save:DIGEST` (new chain point).
Refine step predicates 2–3 to the exact flags you name (keep them true at the same frames; say what changed and why).

Tools new since leg 13: **mesh floors** (`rd floor`, `rd heightmap [--level Y±T] [--png]`, retail-exact floor query) and **mesh-guided
`rd nav`** (plans across levels with drops / jumps, prints the plan; `--plan-only`); `deathh` (map death height); `fight --max-drop`.
Fight / chase still steer straight before falling back to nav.

Rules: `tools/drive/DRIVER.md`. Name every state a step uses (`rd ram leg14 define …`; report address, meaning, validation). Savestate
(`rd ck leg14 save NAME`) before each attempt you may want to take back.

Finish: `rd check leg14 tools/drive/tasks/leg-14-wyvern.md` PASS → `rd verify leg14` MATCH → LOOK at the end frame (do not file: the
orchestrator files `rd file leg14 leg-14-wyvern`). Report: runs, frames, each step's frame, the code read (boss numbers), named state,
plan vs what happened, end stats (hp / maxhp / money / items / equipment / stones), the save digest, looks, guide corrections
(`[RD leg14]` lines), what the tool lacked.

## Result (driver, 2026-12-08) — complete
Run `leg14` (from `leg-13-tempest`, replay 121 s) → end f149900 (30,704 f this leg). check PASS (6 steps), verify MATCH (wine, rng a0fd795e,
sem b8142a76161005d3). **`rd save` → `save:2fd5b0f0cbd3f725`** (51,232 B; pause > Save f149860, slot committed f149874). Steps: 1 f122143
(phase 3), 2 f135699 (horns riddle reveal), 3 f136284 (Soul Pendant picked up), 4 f140918 (body live 2), 5 f149677 (town scene over), 6 f149860
('Game Saved'). Steps 2–3 added (riddle); step 4 refined: the task's `boss_hp` reads 0x9dbe618 = slot 0 (a type-7 intro prop / later a slime:
29 at the kill), so `boss_hp <= 0` never held; step 5 refined with the Ch5 byte + the cleared story-pending byte (event == 0 already held on the
town load tick f146452, before the town scene f146453..f149677). Pictures: f149900 (pause menu, 'Game Saved', 52/52, 7140 pix, 02:13:27),
f140920 (kill: Wyvern flashing, sword 66, slimes, 2 yellow stones), f135700 (camera behind a rock; damage numbers 496 / 481 on the horns,
438 on the body = one Meteor Impact), f127404 (airborne Wyvern with both horns, arena edge).
End: **hp 52 / 52**, money 7140, stones 0, **`stone_cap` 4** ('I can use four magic stones at once now.' f141340), inventory 16 16 40 53 2 27
**50 (Soul Pendant)**, equip 16 / 27 / 16 / 2 (unchanged, 4 slots).

**Code read (stage script 0x453840, AI `sub_4217E0` for types 47/90/93 via the actor dispatch `sub_42AF80`; hit code `sub_438480`):**
- Spawn at phase-2 tick 622: body type 47 (slot 2 = `s32(0x9dbe72c)`) + horns 48 / 49 (slots 3 / 4, parent slot +2508 = 2: they copy the body's
  bone positions every tick; no AI of their own). Base hp 1000 / 500 / 500 × stage multiplier 2.0 (`sub_41B7E0`, stage idx 31 = 26..33) =
  **2000 / 1000 / 1000** (live). Type table row [5] Def 20, [7] M-Def 350, [8] element 2 = wind (0 fire 1 water 2 wind 3 earth), [19] stone
  chance 30 % per damaging sword hit. Body intro state 10 (320 t, rises to y 25).
- Modes `+2600`: 0 airborne (y fixed 25): state 0 flies to a random point on the r-30 circle (accel 0.001·d, speed cap 2/tick → overshoots to
  r ~45–65, often outside the walkable arena), then state 1 = breath (shots tick 190–219, ends 320) or state 2 = 2 aimed thunderballs (ticks 110 /
  150, ends 240); then state 0 again. **Any hit on the body while airborne** (`sub_421740`: +1080 += 40 > 30, magic or not; a 1-damage
  Aqua Splash did it) → mode 1: drifts to the nearest of 4 landing points, lands, 110 t → mode 2 grounded: state 0 (60 t, turns to Elise) then
  1 roar/gust, 2 breath (90 shots), 3 three fireballs, 4 head swing (front, tick 50), 5 spin bursts; after 5 state-0 rounds → mode 3 (rise) → 0.
  Horn hits never ground it (the horn branch in `sub_421740` is dead code: only called for type 47).
- Damage (code + live): sword normal = Atk·0.5 − Def/4 (+rand) ≈ 27–33, finisher / jump kinds 4 / 22 = Atk − Def/4 ≈ 59–70; ×2 per equipped
  **Dragon Buster** (item 6) vs types 47–49 (5 equip rows checked). Magic = power·base − (M-Def/4 − Magic/2), same element /2, earth vs wind ×2:
  Fire Ball 15–17, Aqua Splash 1, **Meteor Impact (3 yellow) 438–496 per target and it hits body + both horns**.
- Riddle (code + live): `0x446dd0` once no actor of type 48/49/91/92/94/95 has live 1 (bossclock > spawn + 60), body alive or not (the body's
  death at +2720 = 60 spares the horns). Reveal = once-byte 0x9b272e8[31] 0 → 1, chest prop 0 (−23, 28.6) state 3 → 0, `chest_reveal` 120
  (everything frozen). Chest: one sword hit (state 2) → floating obj kind 57 → A = **Soul Pendant** (item 50).
- Adds: `sub_453E30` keeps ~7 extra actors (green slimes type 11 60 hp, type 44 150 hp flier) while the body lives; slimes = 20 % stone per hit.
  Types 7 / 8 (160 hp) are intro cutscene props (hidden under the snow, freed by phase-2 tick 650), not a stone source.

**Plan (written after the code read) vs what happened:** plan = farm 3 yellows + a red / blue from slimes, ground it with a 1-stone cast from
under its hover spot, Meteor Impact the horns, sword the horns with searches that forbid body damage, keep the body alive until both horns die,
then kill it. Happened: farmed (search goal = a non-green stone on the floor, then `chase --pool obj`), grounded 4× (Fire Ball ×3, Aqua
Splash ×1; casts from 2–24 xz under the hover), sword on horns 2000 → 1552 (rd fight on horns also hit the body: 1983 → 1472), first Meteor
1552 → 589 (body 1456 → 970), sword 589 → 462, second Meteor killed both horns (f135690; body 969 → 531), then the body by sword (f140918).
hp in the kept movie: 47 → 46 f125559 → 45 f127966 (small hits) → 52 f137170 (kind-88 heal drop); no big hit kept.
- Named (run vars): `wy_slot` s32 0x9dbe72c (2); `wy_hp` / `wy_live` / `wy_mode` / `wy_st` / `wy_t` / `wy_y` / `wy_tx` / `wy_tz` = body
  +0x428 / +0x424 / +2600 / +2584 / +2596 / +1008 / +2668 / +2676 (flight target); `horns` / `horn_hp` (count / total hp of types 48/49);
  `wy_spawn` s32 0x9dbe730 (622); `once31` (the reveal once-byte); `chest28` s32 0x9ce398c; `st_ch5` u8(sbase+14293) (Ch5, 0 → 1 f142070,
  read by 0x447eb0 as story level 5); `st_ch5_go` u8(sbase+14292) (1 f142070 → 0 f146453: next leave goes to story map 30 / mapscript 33);
  `stone1..5`, `nyel`. All validated by the transitions quoted above.
- Story after the kill: dialogue (stone_cap 4), map 30 (mapscript 33, seal scenes, chapter card `title05_bg`, f142159..f146451), town
  f146452, one town scene f146453..f149677 (no save byte changes in it besides 14292 cleared), then control; Save allowed.
- [RD leg14] Horns: break = kill (1000 hp each here, 2.0× stage multiplier); Meteor Impact hits both horns and the body at once (~480 each).
  Horn hits never ground the Wyvern; any body hit does (1 damage is enough). The 4-stone casts unlock right after this boss.
- [RD leg14] Hazards at hp 52: thunderball 21–23, breath 21, head swing 31–33; Def 43 / M-Def 55 do not make them small.

**Tool lacks:** (1) `rd fight` / `chase` / `walk --avoid` leave the session in states where a hit is already unavoidable (head swing at
state-4 tick 50, a thunderball in flight); `chase` even keeps the hit (hp 45 → 14) when it stops on --avoid — needed many manual rewinds.
(2) No way to forbid collateral damage in `rd fight` except `--avoid "wy_hp < N"` (it then mostly fails). (3) The hover spot is predictable
from state-0 tick 1 but only by idling forward (peek → load → walk); a "predict actor position at tick T" helper would save it. (4) `boss_hp`
is wired to 0x9dbe618; this stage uses 0x9dbe72c. (5) `rd walk X Z` with a negative X needs `--` (it parsed -51.3 as an option and a later
eval error message appeared).
