---
name: leg-15-town-ch5
start: save:2fd5b0f0cbd3f725
steps:
  - in town with control (Ch5): map == 0 and scene == 1 and event == 0 and st_ch5 == 1
  - Aira's shop visited (scene 6): scene == 6
  - in-game save in town after the prep (pause scene 9 > Save; 'Game Saved' countdown 0x9e7bf14): map == 0 and scene == 9 and saved_msg > 0
forbid:
  - dies: scene == 1 and hp <= 0
---
**Campaign leg 15 — Chapter 5 town prep** (owner policy: agents play the game, route from the guides). Start = the chain save
**`save:2fd5b0f0cbd3f725`** (`rd new leg15 --from save:2fd5b0f0cbd3f725`, 1 s; title `.*150 A .*80 A` loads it → Cozy Town (`map` 0) ~f278,
control; Ch5 town scenes already done (leg 14). Elise **hp 52 / 52**, Attack 64, Defense 43, Magic 5, M-Def 55, money **7140**, `stone_cap` 4,
inventory 16 16 40 53 2 27 50 (Wooden Shield ×2, Strongarm Band, Music Box, Silver Gauntlet, Hallowed Charm, **Soul Pendant** (unequipped)),
equipped Wooden Shield / Hallowed Charm / Wooden Shield / Silver Gauntlet.)

Read first: `docs/game/walkthrough.md` "Ch5 town" + §5 Sealed Palace + Ending; `docs/game/mechanics.md` (item table, stats, max hp rule);
`docs/game/side-content.md` (hidden chests: Winged Boots (Ch2, revealed never opened), Darkness Crystal (Crystal Hall), Rocket Gloves (Sealed
Door), Miracle Charm (Path to the Palace)); `docs/game/bosses.md` rows 5–6 + "Last form"; `tools/drive/tasks/leg-14-wyvern.md` Result.

**The problem:** guides advise **max hp ~300 (JILL 500)**, Darkness Crystal, 2 Attack gloves and 2 M-Def charms for the final 3-boss run (no save
between). We have 52 max hp. **Read the code first** and write the numbers into the Result:
- how max hp is computed (`maxhp` note: FUN_0046e5b0 adds max hp per item held / equipped? which items, how much, cap 999) and what raises it
  (Ferromin items? every inventory item? equipment only?);
- Aira's Ch5 stock and prices (the shop scene 6; read the stock table in code or read it off the shop screen), sell prices, inventory size
  limit (inv_n; how many items can be carried);
- what the Soul Pendant does (JP: revival ring) and whether to equip it (4 equipment rows; what would it replace?).
Then plan: the best max hp / gear reachable with 7140 money (and selling spares), vs what the guides want; whether a money / hp grind is
needed before the final run and where (e.g. Survival Dungeon, revisiting ruins, fishing) — estimate it from code numbers, don't guess.
Execute the clearly-good part of the plan (buy, sell, equip), check the stats on the pause screen (LOOK), then Pause › Save, wait for
`save_step` to commit, `rd save leg15` → report the `save:DIGEST`. Do NOT enter the Sealed Palace (leg 16).

Rules: `tools/drive/DRIVER.md`. Name every state you use (`rd ram leg15 define …`; report address, meaning, validation): at least the shop
cursor / stock, inventory count limit, the max-hp formula inputs.

Finish: `rd check leg15 tools/drive/tasks/leg-15-town-ch5.md` PASS → `rd verify leg15` MATCH → LOOK at the end frame (do not file: the
orchestrator files `rd file leg15 leg-15-town-ch5`). Report: runs, frames, each step's frame, code read (max hp formula, stock + prices,
Soul Pendant), the plan and what was executed, end stats (hp / maxhp / Attack / Defense / Magic / M-Def / money / items / equipment), the save
digest, looks, `[RD leg15]` guide corrections, what the tool lacked.
