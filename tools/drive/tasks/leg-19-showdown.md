---
name: leg-19-showdown
start: leg-18-silhouette
steps:
  - The Showdown fight on (map 35 script phase 6 = Archdevil AIs leave state 10): map == 35 and sd_phase == 6
  - 1st 4-stone summon opened the body (slot 0 +2600 = 1, 600-tick window): map == 35 and ad_vuln == 1
  - Archdevil (body type 62) defeated, stage script phase 7: map == 35 and ad_live == 2 and sd_phase == 7
  - The Last Battle reached (map 36, mapscript 39): map == 36 and mapscript == 39
  - Elma's light ball hit 3x (3 Chante shots, script phase 0 -> 1): map == 36 and lb_shots >= 3 and sd_phase >= 1
  - last form (type 69) defeated: map == 36 and ad_live == 2 and sd_phase >= 5
  - scripted final throw (phase 27, 'Now!'): map == 36 and sd_phase == 27
  - ending / credits scene: scene == 3
  - back on the title after 'Save your victory data?' Yes: map == 36 and scene == 0 and tsub == 0
forbid:
  - dies: scene == 1 and hp <= 0 and eq_pendant_used > 0
---
**Campaign leg 19 — the final run, part 2: The Showdown, The Last Battle, the ending** (owner policy: agents play the game, route from the
guides). Start = leg 18's filed scenario (`rd new leg19 --from leg-18-silhouette`: 17,658 f from `save:f831ca37a6967151`, ~15 s replay; map 35
The Showdown (mapscript 38 = `sub_455F70`) entered 40 ticks ago, intro camera, Elise **hp 112 / 112**, Atk 124, Def 13, Mag 5, M-Def 55, stones
red + yellow held (cap 4), **Soul Pendant revival unspent**; held Darkness Crystal, Popular Charm, Wooden Shield ×2, Strongarm Band; equipment
can be swapped from the pause menu if the numbers say so).

Read first: `docs/game/bosses.md` rows 6–7 + `[RD leg17]` / `[RD leg18]` (Archdevil body type 62: hp 3000 × 2.5 = 7500, Atk 50, Def 20, M-Def 250;
hands 63 / 64: hp 750, Atk 30, Mag 50; last form 69–72; `rd typestat` them), `docs/game/walkthrough.md` §5 item 4 (⚠ **End of The Last Battle:
a scripted prompt — press Attack when Chante decides to push him through**) + Ending, `docs/game/mechanics.md` (damage both ways, casts:
4 identical stones = a summon; 3 blue = Heal +50; Soul Pendant), `tools/drive/tasks/leg-18-silhouette.md` Result (how that boss went; tool notes).

**Read the code first:** `sub_455F70` (phases 0–7, events 5-13/14/15, the type-60 actor of phase 1), the Archdevil AIs (body 62, hands 63 / 64:
attacks, hand destroy → stone spill → respawn, the 4-stone summon that drops the barrier and sets the body's element, enrage at half hp), the
hidden chest (code: a Darkness Crystal charged hit reveals stage 38's chest — guides: fishing rod → Legendary Shield; check which stage 38 is and
whether we can do it: Darkness Crystal must be equipped for its charged hit), Elma's return, the next map and The Last Battle's script + AI,
the final prompt (which input, window), and what marks the ending (scene / map after the last kill). Write the plan into the Result first.
Savestate (`rd ck leg19 save NAME`) at each boss start and before each risky phase; treat a death that spends the Soul Pendant as a failure to
undo unless nothing else works (then say so).

End: follow the ending (credits / epilogue) until the game returns control or the title / a save prompt appears; if the game offers a save
after the ending, save and `rd save leg19` → report the `save:DIGEST`. Refine / add step predicates (each boss defeated by its live flag,
the prompt answered, the ending scene). Split: if this leg passes ~40k frames of its own, stop at a clean point (a boss stage entry) and report.

Tools: `rd typestat`, `fight --magic KIND --stones N --keep-away R`, `fight --spare EXPR`, look-ahead `--look 30`, `search --hold N`
(finishing kills through input-locked phases), mesh nav / chase.
Rules: `tools/drive/DRIVER.md`. Name every state a step uses (`rd ram leg19 define …`; report address, meaning, validation).

Finish: `rd check leg19 tools/drive/tasks/leg-19-showdown.md` PASS → `rd verify leg19` MATCH → LOOK at the end frame and the ending (do not
file: the orchestrator files `rd file leg19 leg-19-showdown`). Report: runs, frames, each step's frame, the code read (both stages, AIs, hp,
attacks, summon, prompt, riddle), plan vs what happened, end stats, the save digest if any, looks, `[RD leg19]` guide corrections, what the
tool lacked.

## Result (driver, 2026-12-08): PASS, 62,941 f (17,658 prefix + 45,283 own), save:f110433238e75ecb
Run `leg19`. check PASS (9 steps: 1 f22795 · 2 f23897 · 3 f31617 · 4 f32033 · 5 f33512 · 6 f46413 · 7 f47288 · 8 f50331 · 9 f62430),
verify MATCH (wine, f62941 rng d2d11afb sem 473f5da108b211fa). Own frames 45k > the 40k split mark: the boss fights could not be split
cleanly (no checkpoint between the two stages survives a save). Run names: `sd_phase` (0x9b27394), `ad_hp ad_live ad_vuln ad_win ad_st
ad_elem ad_rage` (actor slot 0 +0x428 / +0x424 / +2600 / +2592 / +2584 / +2696 / +2704), `hands_hp` (total hp of live 63 / 64),
`lb_shots` (0x9dbe76c), `cmode` (0x9b27358), `ccool` (0x9b27364), `ccharge` (0x9b27360).
- **Plan (from the code).** Map 35 = mapscript 38 `sub_455F70`, init `sub_455D40` spawns 62 / 63 / 64 / 65 dormant (state 10) + hidden
  chest prop at (37, −5, 29). Story intro: phase 0 camera 120 → event 5-13 (pictures, ends itself) → 1 (60) → event 5-14 (dialogue, A)
  → 2: type-60 actor (Aira) appears, 'Hold it!' → 3 → event 5-15 → 4 → 5 (300) → 6 = fight (AIs leave state 10). Practice starts at
  phase 5. Body slot 0 dead (+0x424 = 2) → at its counter 60 phase 7, every other actor dies, stage-clear byte; `0x43FC60` 400-tick
  camera, then warp to stage + 1 = map 36. Body AI `sub_423FF0`: every 100 idle ticks the next attack of a 6-cycle (far ≥ 15 / near):
  ring shot (kind 54), back laser (55), 10 bombs type 96 (fire, 200 hp, contact blast ~32), 8 radial shots 73 (74 when enraged), joined
  hands (hands +2604 → giant laser kind 49 ×20, ~80+ dmg = lethal), near: quake 66/67 (enraged + Elise in Super Armor: 3 hits and her
  armor removed). Enrage below 50 % (Elise takes ×1.5). **Body takes 0 damage unless +2600 == 1** (damage code `0x438480`); a 4-stone
  summon on mapscript 38 never acts: at its tick 120 it calls `sub_471060` = +2600 = 1 for **600 ticks** (body attacks nothing in it),
  element +2696 = summon's (green 2, yellow 3, red 0, blue 1; ×3 only for elemental-crystal sword hits). Hands `sub_422DB0` hover at y 6,
  ~20 from the centre: rocket punch (17), fire shots 56 / 57 ×3 or big 35; sword reaches them; 50 % stone per hit; dead hand → **20 random
  stones** + respawn at full hp 1200 ticks later (while phase < 7). Sword on body/hands Atk 124: 57–63 normal, ~120 jump attack.
- **Hidden chest (code):** any attack kind 27 (the Darkness Crystal charged hit: flat 20 − Def/4) on any actor while mapscript == 38 →
  `sub_446BA0` reveal; stage 38 = The Showdown confirmed. **Not done** (would need a pause-menu equip swap Rocket Glove → Darkness Crystal
  and back, unmapped menu flow; the stage clears on the body kill). Guides' reward Legendary Shield (Def 55) unverified.
- **Happened (Showdown).** Intro tapped (A) f17658→22795. Hand 63 killed by sword searches (0 hp lost) → 20 stones. 6 summons
  (red ×3, green, red, blue), each window: walk in, jump attacks by search: 1275 / 1305 / 1514 / ~650 (bombs) / 1438 / 1197 → body dead
  f31617. Hits taken: bomb blast 32 (f27568 → 80), Heal (3 blue) 80 → 112 f30158, bomb 29 (→ 83). Traps: the joined-hands laser killed
  in a look-ahead (80 → 0) — dodge searches with `--look 0` + goal "frame ≥ N"; red under the body (1.4, −4) unreachable.
- **Last Battle (map 36, mapscript 39 `sub_4567E0`, init `sub_4566D0`):** last form type 69 (5000) + 70 / 71 arms + 72 (Elma's light,
  no hp role); riddle = stand on 3 magic circles (table 0x52A108, within 2, py > 0) → chest (8.5, −1.3, −75) (not done). Phase 0: events
  5-16 (pictures) / 5-17 (A); `cmode` 1 = Chante mode: `ccharge` +1/tick, A with ccharge ≥ 60 → shot 10 ticks later, `lb_shots` +1;
  3 shots → phase 1 → event 5-18 → phase 3 fight. Chante's ball = a normal sword hit: **57–66 per shot** (Atk/2 − Def/4) → 84 shots,
  ~133 ticks each. Last form AI `sub_423800`: every 100 ticks rand&3: laser net (49 ×20), aimed bursts, spread (50), arm sweeps (state 4,
  530 ticks; two trap states where no shot path survived → rewind + dodge). Its hits 27–29 at Def 13 / M-Def 55 (not 9–12). hp 83 held
  the whole stage. Last form dead f46413.
- **Final prompt (code):** phase 27 (after event 5-19, A): tick 80 the SCRIPT sets the shot cooldown and fires (no input read), 'Now!'
  bubble 200–260, phase 7 at 280. Pressing Attack is not required in this build (we pressed A at tick 201 / 223; nothing reads it).
  Phase 7 → 9 (660) → 10: events 6-1 / 6-2 / 6-3 → `scene` 3 f50331 (credits, ~6,000 ticks to 'Thank you for playing!', waits for A) →
  epilogue picture events → 'Save your victory data?' Yes (A) → title f62430 with Credits / Event Player / Jukebox Mode.
- **End:** title, save written; `rd save` = **save:f110433238e75ecb**. Elise at the end of the fight: hp 83 / 112, Atk 124, Def 13, Mag 5,
  M-Def 55, 1 yellow stone, **Soul Pendant never spent**.
- Looked (win): f47495 (final throw, Chante fairy + exploding Archdevil), f51331 / f56331 (credits, 'Thank you for playing!'),
  f59691 (epilogue book), f31640 (body dying), f40000 (Chante shot 58, HP 83/112), f62310 (save prompt), f62941 (title, extras unlocked).
