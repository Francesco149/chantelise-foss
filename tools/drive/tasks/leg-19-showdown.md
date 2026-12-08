---
name: leg-19-showdown
start: leg-18-silhouette
steps:
  - The Showdown (map 35) fight on (refine to the script phase / control): map == 35
  - The Last Battle reached (refine: map id after The Showdown): map != 35 and scene == 1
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
