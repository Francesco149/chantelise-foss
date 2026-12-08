---
name: leg-16-palace
start: save:17667fb639ba7290
steps:
  - Path to the Palace entered (first Sealed Palace stage; refine to its map id): scene == 1 and map != 0 and st_ch5 == 1
forbid:
  - dies: scene == 1 and hp <= 0
---
**Campaign leg 16 — Sealed Palace** (owner policy: agents play the game, route from the guides). Start = the chain save
**`save:17667fb639ba7290`** (`rd new leg16 --from save:17667fb639ba7290`, 1 s; title `.*150 A .*80 A` → Cozy Town f277, control). Elise **hp 96 / 96**,
Attack 64, Defense 13, Magic 5, M-Def 90, money 1140, `stone_cap` 4; equipped Soul Pendant (one full revival per dungeon trip) / Hallowed Charm /
Popular Charm / Silver Gauntlet; held Wooden Shield ×2, Strongarm Band. Sealed Palace stage damage multiplier **2.5** (mechanics.md [RD leg15]).

Read first: `docs/game/walkthrough.md` §5 Sealed Palace + "Ch5 town" `[RD leg15]`; `docs/game/side-content.md` Sealed Palace rows (Miracle
Charm, Darkness Crystal, Rocket Gloves); `docs/game/bosses.md` rows 5–7 (for later: the final run is NOT this leg); `docs/game/mechanics.md`
(damage, casts, 4-stone spells now unlocked); `tools/drive/tasks/leg-13-tempest.md` / `leg-14-wyvern.md` Results (stones from sword hits,
skeleton / bomb lessons, look-ahead). Leaving the town south edge → world map (scene 8) → the Sealed Palace point → Story Mode. Find each stage's
map id + mapscript (key `s32(0x9c5b01c + 6968*map)`, switch `0x4406b0`) and code-read its clear, forward exit, hidden-chest rule; add them to
`tools/drive/exits.json`.

Route (stages [EXE]: Path to the Palace → Crystal Hall → Sealed Door → then the final 3 boss stages):
1. **Path to the Palace:** jellyfish, red bombs, grey shield mushrooms, Gold Knight on the north bridge [DEV]. Hidden (Miracle Charm) needs every
   floating platform incl. far ones (Winged Boots — we have none): confirm from code whether it is reachable without them; skip if not.
2. **Crystal Hall:** 💎 **Darkness Crystal** (charged hit steals hp — the finale's key item): break both floating crystals (air-dash or magic),
   THEN the barrel guarded by a green fish where the stairs meet [DEV][NEO][CLAY]. Code-read the rule first. Worth real effort.
3. **Sealed Door:** 💎 Rocket Gloves (room empty, Aira not in the middle: walk to the blue diamond near the door, run back to the entrance)
   [DEV][NEO][CLAY]; code-read it. Approaching the door → Aira opens it (story) — STOP before entering the first boss stage (The Silhouette).
   Then decide (and say why): leave to the world map (Soul Pendant flag reset, hp refill) → town → equip the Darkness Crystal / Rocket Gloves
   (4 rows: what to drop?) → save in town (`rd save leg16` → report the `save:DIGEST`). Whether Story Mode then restarts at Path to the Palace
   (it did for Zephyran) matters for leg 17: check what the world map offers after the Sealed Door is reached (a stage row = Practice Mode —
   does the final run accept a Practice start?).

Refine / add step predicates as you go (one per stage clear / chest / item, each with its named state).
Split: if this leg passes ~40k frames of its own, stop at the next clean point (a stage entry or the town save) and report.

Tools: mesh-guided `rd nav` (levels / drops / jumps; `--plan-only`), `rd floor`, `rd heightmap [--png]`, `fight` / `chase` plan on the mesh and
skip unreachable targets at once, look-ahead `--look 30` (hits in flight), `fight --spare EXPR`, `fight --magic KIND ..` (4-stone casts now).
Rules: `tools/drive/DRIVER.md`. Name every state a step uses (`rd ram leg16 define …`; report address, meaning, validation).

Finish: `rd check leg16 tools/drive/tasks/leg-16-palace.md` PASS → `rd verify leg16` MATCH → LOOK at the end frame (do not file: the
orchestrator files `rd file leg16 leg-16-palace`). Report: runs, frames, each step's frame, map ids + scripts, chest rules, enemy types (hp,
element, damage at mult 2.5), end stats (hp / maxhp / Atk / Def / Mag / M-Def / money / items / equipment / stones), the save digest, looks,
`[RD leg16]` guide corrections, exits added, what the tool lacked.
