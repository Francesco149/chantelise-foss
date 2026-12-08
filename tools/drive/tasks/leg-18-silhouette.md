---
name: leg-18-silhouette
start: save:f831ca37a6967151
steps:
  - final run started (through the Sealed Door: map 37 story or map 34 The Silhouette): map == 37 or map == 34
  - The Silhouette fight on (map 34 script phase 3 = Shadow Elise type 66 live, control): map == 34 and sil_phase == 3 and sh_live == 1
  - riddle met (hit once by her green 61 / blue 58 / red-trail 60 spells) and Ferromin R taken (max hp 96 -> 112): map == 34 and rid_green + rid_blue + rid_red == 3 and maxhp == 112
  - 2nd shadow joined (shared hp, spawned at < 50 %): map == 34 and sh2 == 1 and sh_live == 2
  - Shadow Elise defeated (phase 4, no shadow left), hp full: map == 34 and sil_phase == 4 and sh_live == 0 and hp >= 112
  - The Showdown reached (map 35, mapscript 38), Soul Pendant unspent: map == 35 and mapscript == 38 and eq_pendant_used == 0 and maxhp == 112
forbid:
  - dies: scene == 1 and hp <= 0 and eq_pendant_used > 0
---
**Campaign leg 18 — the final run, part 1: The Silhouette** (owner policy: agents play the game, route from the guides). Start = the chain
save **`save:f831ca37a6967151`** (`rd new leg18 --from save:f831ca37a6967151`, 1 s; title `.*150 A .*80 A` → Cozy Town, control). Elise
**hp 96 / 96**, Atk 124, Def 13, Mag 5, M-Def 55, money 1910, `stone_cap` 4; equipped Soul Pendant / Hallowed Charm / Rocket Glove / Silver
Gauntlet; held Wooden Shield ×2, Strongarm Band, Popular Charm, **Darkness Crystal** (equipment can be swapped from the pause menu in the field:
do it if a fight's numbers say so, and say why). Stage mult 2.5.

Read first: `docs/game/bosses.md` rows 5–7 + `[RD leg17]` (final-boss stats), `docs/game/walkthrough.md` §5 `[RD leg16]` / `[RD leg17]` (how the
final run starts: town south edge → world map point 6 (from town: U, L) → Story Mode → maps 31–33 empty, doors open → `pz > 85` on map 33
→ map 37 (story scenes) → The Silhouette), `docs/game/mechanics.md` (damage both ways, Soul Pendant, cast charge, Darkness Crystal),
`tools/drive/tasks/leg-17-door.md` Result.

**Read the code first** (as done for the crab / jelly / Wyvern): The Silhouette's stage script (map 34's mapscript via `s32(0x9c5b01c + 6968*34)`
and switch `0x4406b0`; map 37's too), Shadow Elise's AI (type 66; `rd typestat leg18 66` = hp 2000 × 2.5 = 5000, Atk 15, Def 10, Magic 30,
M-Def 600 → magic is useless, sword: Atk 124 → ~60 per normal hit, ~120 full), her stone pickups / casts (guides: red fire trail, green
lightning balls, blue ice block, yellow Super Armor), the 2nd shadow halfway (shared hp bar?), waves (guides: 3 waves = Silhouette, Showdown,
Last Battle with no save), the riddle (guides: get hit once by each elemental spell → Ferromin R; CONFLICT [C71]) and what the next stage
transition is. Write the plan into the Result before fighting. Savestate (`rd ck leg18 save NAME`) at the boss start and before each risky
phase; the Soul Pendant revival is ONE per trip — losing it here costs the later bosses, so treat `hp <= 0` as a failure to undo (the forbid
only fails a death after the revival is spent).

Stop ~40 ticks after arriving at the next boss stage (The Showdown); if the stage flow differs, stop at the first clean point after Shadow
Elise is defeated and report. Refine / add step predicates (boss defeated with its live flag, next map id).
Split: if this leg passes ~40k frames of its own, stop at a clean point and report.

Tools: `rd typestat R TYPE..` (new), `fight --spare`, `fight --magic KIND --stones N --keep-away R`, look-ahead `--look 30`, mesh nav / chase.
Rules: `tools/drive/DRIVER.md`. Name every state a step uses (`rd ram leg18 define …`; report address, meaning, validation).

Finish: `rd check leg18 tools/drive/tasks/leg-18-silhouette.md` PASS → `rd verify leg18` MATCH → LOOK at the end frame (do not file: the
orchestrator files `rd file leg18 leg-18-silhouette`). Report: runs, frames, each step's frame, the code read (stages, AI, hp, attacks, riddle),
plan vs what happened, end stats (hp / maxhp / Atk / Def / M-Def / stones / Soul Pendant used?), looks, `[RD leg18]` guide corrections, what
the tool lacked.

## Result (driver, 2026-12-08): PASS, 17,658 f (from save:f831ca37a6967151)
Run `leg18`. check PASS (6 steps: 1 f4332 · 2 f7645 · 3 f9548 · 4 f12449 · 5 f16398 · 6 f17618), verify MATCH (wine, f17658 rng 80c0ba5d
sem 6f211f3c36ab74ae). Run names: `sil_phase` (0x9b27394), `sh_hp sh_max sh_state sh_tick sh_cast sh_armor` (shadow slot `dword_9DBE744`
+0x428 / +0x42c / +2584 / +2588 / +2616 / +2788), `sh_live` (count type 66), `sh2` (0x9dbe768), `rid_green rid_blue rid_red` (0x9dbe6bc /
6c0 / 6c4).
- **Code read.** Map 34 = mapscript 37 = `sub_4558B0` (init `sub_455540`: Elise at pz −115, riddle flags 0, chest prop at (26, 0, −18)).
  Phase 0: pz > −42 for 30 ticks → (first visit) event 5-9 → 1: clock 10 spawns type 66 at (0, 0, 0) into `dword_9DBE744` (state 10 =
  dormant), event 5-10 → 2: 300-tick camera intro → 3 = fight. pz < −133 = back to map 33 (don't). Phase 3: every tick all live shadow
  slots (`dword_9DBE744..750`) get the MIN hp of them (shared bar); slot 0 below 50 % max with `sh2` 0 → 120-tick cutscene `sub_4556B0`
  spawns shadow 2 at (0, 0.75, 0) (`sh2` = 1; a 3rd/4th spawn branch for `sh2` 1 is never reached). Stones: while < 30 lie on the floor, 2
  random stones near Elise every 240 ticks (clock < 1800), 180 (< 2400), 120 (< 3000), then 60. No live actor → phase 4: no input
  (`0x9b273a4` = 0), events 5-11 / 5-12, clock 100 → stage `0x9b272dc + 1` = **map 35 = The Showdown (mapscript 38, `sub_455F70`)**.
  Riddle (`sub_4554F0`, called when Elise is hit, mapscript 37 only): attack kind 61 → 6bc, 58 → 6c0, 60 → 6c4; all three → hidden reveal
  `0x446dd0` (chest prop 0 state 3 → 0, 120-tick camera) → one sword hit opens it → obj kind 98 → A = **Ferromin R (+16 max hp)**.
  So the riddle = be hit once by her **green lightning balls (61), blue ice block (58) and red fire-trail flames (60)**; NEO's "every element"
  is right, C71's "slap right/left cheek" is not what the code checks; yellow (her Super Armor) is not part of it.
- **Shadow Elise AI** `sub_4278C0` (type 66, also 67 / 68 dispatch rows in hit code): stat row hp 5000, Atk 15, Def 10, Mag 30, M-Def 600.
  Stage (+2704): 0 above 66 %, 1 33–66 %, 2 below 33 %. State 0: wander to a random point radius 10 around (0, 0) (1/4: Elise's spot);
  Elise within 8 after 30 ticks → 1/4 single slash (state 1, kind 13 at t16), else 3/4·3/4 double slash (state 2, kinds 51 t8 / 52 t38),
  rest backstep (state 3). After reaching the point / 180 ticks → nearest stone within 40 of the centre and > 4 from her → state 4 (walk to it,
  eat it at t8) → state 5 cast: green (her kind 1) = 16 radial kind-61 balls ×1/2/3 bursts by stage; yellow = **Super Armor** +2788 =
  300/600/900 ticks (our damage to THAT shadow halved; per shadow); red = kind-59 homing trail ×1/2 (spawns kind-60 flames every tick, lives
  120 ticks, still runs after her death); blue = kind-58 ice ×1/3/5 every 20 ticks. Speed cap 0.18 (0.4 in actions).
- **Numbers measured:** her magic hits 23–26 (red trail twice in a row if you stand still: 96 → 73 → 49), physical 16. Our sword 59–69 normal,
  121–135 full / jump; halved on an armored shadow. **3 blue stones = Heal +50** (code `sub_46FBB0` case 11: 50, 80 with a modifier; measured
  41 → 91, 75 → 112). Held stones carry into map 35 (2 held there).
- **Plan vs what happened.** Plan: sword (`fight`, hp floor), deny / take stones, take the riddle with search-guarded single hits, heal with
  3 blues, full hp before the last hit. Happened: f7645–8303 fight 700 dmg, 0 hp lost; red hit f8403 (96 → 73; then a search dodged the 2nd
  trail hit), blue hit by search f8942 (→ 50), green hit by search f9219 (→ 25) → reveal f9263 → chest f9521 → Ferromin R f9548 (41/112);
  3 blues → Heal f10986 (91); fights (`--hp-floor 60`; `--chunk 50`: two shadows' hp is counted twice); 2nd shadow f12453; one 16 physical
  hit (f14758); Heal to 112 f15976; last hits by search. **Trap:** killing slot 0 leaves slot 1 alive at hp 0 (the min loop keeps a stale
  slot-0 pointer): it needs one more hit; if a red trail is live when the last one dies, phase 4 (no input) eats it (112 → 60 in the first
  try, undone): finish with `search … --hold 150 --avoid "hp < 112"`. Phase 4 f16485 → event 5-12 is picture dialogue (serif05..07), ends
  by itself f17582 → map 35 f17618.
- **End f17658:** map 35 (The Showdown intro camera), hp 112 / 112, Atk 124, Def 13, Mag 5, M-Def 55, stones 2 (red, yellow) / cap 4,
  money 1910, Soul Pendant revival NOT used (`eq_pendant_used` 0), Ferromin R gained.
- Looked (win): f17658 (Archdevil body + 2 hands + 4 floating blades, space arena, intro camera, no HUD), f9580 (open chest, 'Ferromin R',
  'MaxHP +16', HP 41/112), f16300 (hitting the shadow 134, HP 112/112, stones on the ring floor).
