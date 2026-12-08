---
name: leg-18-silhouette
start: save:f831ca37a6967151
steps:
  - final run started (through the Sealed Door: map 37 story or map 34 The Silhouette): map == 37 or map == 34
  - The Silhouette (map 34) reached (refine to the boss intro done / control): map == 34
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
