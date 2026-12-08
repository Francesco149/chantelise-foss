---
name: leg-15-town-ch5
start: save:2fd5b0f0cbd3f725
steps:
  - in town with control (Ch5): map == 0 and scene == 1 and event == 0 and st_ch5 == 1
  - Aira's shop visited (scene 6): scene == 6
  - Ferromin FX + R + FX and Popular Charm bought (max hp 52 -> 96, money 7140 + 50000 Music Box sale -> 1140): maxhp == 96 and money == 1140 and scene == 6
  - back on the town field after the shop (a pause opened from the shop scene saves a world-map resume): scene == 1 and map == 0 and maxhp == 96
  - in-game save in town after the prep (pause scene 9 > Save; 'Game Saved' countdown 0x9e7bf14): map == 0 and scene == 9 and saved_msg > 0 and maxhp == 96 and eq_s1 == 50 and eq_s3 == 26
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

## Result (driver, 2026-12-08) — complete
Run `leg15` (from `save:2fd5b0f0cbd3f725`) → end f1562. check PASS (5 steps), verify MATCH (wine, rng 97cb3af9, sem 7300454196a2880c).
**`rd save` → `save:17667fb639ba7290`** (51,232 B; pause > Save f1517, slot committed f1531; reload check: title → Cozy Town f277 at (0, −40),
hp 96 / 96, money 1140, equip 50 / 27 / 26 / 2, Def 13, M-Def 90). Steps: 1 f277, 2 f463, 3 f930 (last buy), 4 f1154 (shop left), 5 f1517.
Steps 3–4 added. ⚠ A first attempt paused from INSIDE the shop scene (EXIT + A takes ~145 ticks to leave: `P` before that opens the pause
from scene 6) → that save (`save:d0d3c04fae1659b7`, discarded) reloads on the **world map** (scene 8), not town; step 4 guards it.
Pictures (win real device): f840 (shop, 'Buying Ferromin FX. Are you sure?', FX 40000 / R 40000 after the buys), f1440 (Equipment: Soul
Pendant / Hallowed Charm / Popular Charm / Silver Gauntlet icons), f1562 (pause, 'Game Saved', HP 96/96, Atk 64, Def 13, Mag 5, M-Def 90, 1140 pix).
End: **hp 96 / 96**, Attack 64, Defense 13, Magic 5, M-Defense 90, money 1140, `stone_cap` 4, inventory 16 16 40 50 2 27 26 (`inv_n` 7),
equip rows Soul Pendant (50) / Hallowed Charm (27) / Popular Charm (26) / Silver Gauntlet (2); Wooden Shield ×2 + Strongarm Band held.

**Code read:**
- **Max hp** = save slot +0xc, raised only by `FUN_0046e5b0(id)`: +10 Ferromin (88), +12 G, +14 FX, +16 R, +18 S, +20 L, +25 Omega (94),
  +10 default; cap 999; current hp gets the same bonus when > 0. Called on a Ferromin bought (consumed, never in the inventory: shop code
  0x479b50 ids 88..95) or picked up (field object kind = id + 7, `0x46e770`). Equipment / held items do NOT add max hp. The priest (scene 11)
  spends max hp for hints. Live: FX 52 → 66, R → 82, FX → 96.
- **Aira's stock** (`0x479550(0)`, list `0x9e89108`, count `0x9e9e670`): story bytes pick pages of the table `0x52e86c` (512 B / page, id + 7):
  Ch5 (+14293 set, +14309 not) = pages 2–4 = 8 items sorted by id: White Gauntlet 30000, Big Shield 8000, Popular Charm 6000, Hallowed Charm
  20000, Cat Statue 5000, Void Crystal 20000, Ferromin FX 10000, Ferromin R 20000 (screen = code). **Buy price = list × 2^(times bought)**
  (counter slot +12844 + 4·id): FX 10000 → 20000 → 40000, R 20000 → 40000 (live). Buy and sell confirms draw one `rand()`.
  **Sell** = list/2 × 0.97^(times sold, slot +13356 + 4·id), floor list/20; money cap 9,999,999; equipped items are not in the sell list.
  Inventory: `0x46e700` appends (slot +44 + inv_n) with only a 99-per-id cap, no total cap in that code.
- **Soul Pendant** (50): when hp ≤ 0 (`0x46f950`), each equipped row holding 50 with its flag (slot +17048 + 4·row) 0 → hp = max hp, flag 1
  (icon greyed; the equip menu refuses to remove it while 1). Flag reset on the world map (two sites). = one full revival per dungeon trip,
  i.e. once in the final 3-stage run.
- Incoming damage (`0x438480` area): physical = stage mult × enemy atk × 0.5 − Def/4, magic-kind shots = mult × enemy magic × 0.5 − M-Def/4
  (/2 per matching element resist), + rand(0..dmg/5); Sealed Palace mult 2.5 (`sub_41B7E0`, stage 42–49), Survival 1.3 + 0.0627·floor.
  Live stats: Atk 0x9c48f34, Def 0x9c48f38, Magic 0x9c48f3c, M-Def 0x9c48f40 (refreshed on leaving the pause menu); base slot +0x10..+0x1c.

**Plan / executed:** sold Music Box (+50000; sound test flag 0x9c5a95e already set on pickup), bought FX 10000 + R 20000 + FX 20000 (+44 max
hp) + Popular Charm 6000, equipped Soul Pendant (row 1, was Wooden Shield) + Popular Charm (row 3, was Wooden Shield): Def 43 → 13, M-Def
55 → 90 (per hit: magic −8.75, physical +7.5; guides favour charms for waves 1–2; the last form is CONFLICT physical: swap a charm for a
shield in town if leg 16 shows physical hits dominate). Kept the Strongarm Band (2500 sale buys nothing).
**Grind:** the guides' 300 max hp is not reachable by shop Ferromin: next FX 40000 (+14) / R 40000 (+16), each doubling; +204 more ≈ 7
FX + 7 R ≈ 1.27M + 2.54M pix. Not worth a grind; the Soul Pendant revival + Darkness Crystal (leg 16, Crystal Hall) are the levers.
