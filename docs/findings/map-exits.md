# Map exits, doors, map changes (2026-12-06)

Decompile + `rd` run `orx` (from `leg-01-plains`, wine headless). Data: `tools/drive/exits.json` (`rd exits R`).
Confirmed = seen live; code = read from the decompile only (lead).

## No exit table: per-map scripts

- Map index `map` (`0x9b272dc`) = order of the `stage:` blocks in `idx/stage.idx` (45: 0 town 0-1, 1 Plains 0-2,
  2..8 Terran 1-1, 1-2, 1-3, 1-5, 1-6, 1-7 (boss), 1-8 (EX), 9..15 Ignan 2-1..2-7, 16..22 Aquan 3-1..3-7, 23..30
  Zephyran 4-1..4-8, 31..38 Sealed Palace 5-1..5-8, 39..44 Familiar Forest 7-1..7-6). Each block: map / minimap /
  `startpos:x:y:z` / fog / lights.
- Map record `0x9c5b01c + 6968·map`, +0 = **script key** (`mapscript`): 0..4, 6..16, 18..24, 26..47 (gaps = cut
  stages; confirmed live). The field tick calls `0x4406b0`: `switch (mapscript)` → one script per stage, each a function reached by a
  tail jump (14 of them IDA did not see: `src/rooms.c`, `tools/ida/missed.tsv`; the whole table: `map_tick()` in `src/fieldsys.c`): 0 `0x447eb0` town, 1 `0x4494b0` Plains, 2 `0x449b80`, 3 `0x44a010`, 8 `0x447600` Terran boss, 9 `0x44ad80`.
- Exits are **hardcoded in the script**: a coordinate threshold (Terran: `pz > N` forward, `pz < −M` back) or a door
  point (within 4 of (x, z) + the attack bit `0x10` of the pad struct `*(0x9c48eb0)+4`).
- **Forward exit** opens on `clear` (`0x9dbe614`): set when no actor is live (loop over actor +0x424, = `count(actor) == 0`),
  with the stage-clear banner (`banner` `0x9b27404` = 120 → 0, Elise frozen). Terran 1-1's script then spawns a type-12
  actor at (4, −55) (`count(actor)` = 1 after the clear; [RD leg02]). Locked = the script clamps `pz` at the threshold. Ruined Main Gate:
  a gate object `0x9ce398c[167·0x9dbe63c]` (stride 668) == 1 instead.
- On leaving forward: save-slot byte `+14960 + mapscript` = 1 (exit cleared: stays open later); all-killed byte
  `+15060 + mapscript`. **Back exit** → `map − 1` with `0x9dbe610` = 1 (arrive at the far end); stage 1 of a ruin → world map.
- **Practice Mode** `0x9b272b0`: back exits clamp instead; forward → `0x477510()` (next practice stage), `0x9b272bc`++.

## Map change / world map

- `0x458c70(map, entry, flag)` requests a map change (only if `0x9dc0fdc` == 0): `warp` `0x9dc0fec` = 1, `warp_to`
  `0x9dc0ff0`, fade armed (`0x458680`). The scene-1 tick (`0x459170` path) sets `map = warp_to` once the fade is
  done (`0x458830`), then `0x458c40` loads.
- World map: `leaving` `0x9dbe638` = 1 + fade, then `scene` = 8 (`0x461640`). Confirmed: town south edge.
- Other scenes from town doors: 6 = shop (`0x479510(0)`; confirmed), 11 = `0x430df0` ("Which map do you want to know
  about?": fortune-teller, code).

## Town (`0x447eb0`)

| where | trigger | effect | |
|---|---|---|---|
| `pz < −50` | walk | world map (scene 8) | confirmed (z −50.8 from (0, −40)) |
| (−34, −14.2) r 4 | A | Aira's shop: story events first (slot bytes +14271 / +14276 / +14274 / +14277 / +14287 / +14280 / +14268), else shop (scene 6) | confirmed after leg 1: shop |
| (23, 42) r 4 | A, needs +14271 | events (+14275 / +14279 / +14283), then scene 11 (map info) | code; locked through leg 2 |
| (44.2, −4.2) r 4 | A, story-gated | **Elma's (fortune-teller's) house**: Ch1 first open (+14268 set, +14269 = 0) → "CURRENTLY OUT", sets +14269 / +14260; later (+14270, not +14271) → event, sets +14271 / +14261 / +14265 | leg02 confirmed the first open |

The leg-1 "shop-sign stand" stall near (−31, −12) = beside the shop door point. Villager talks: the same script's
actor loop (distance to actor +0x410 / +0x418; story stage 0..6 from bytes +14270 / +14271 / +14276 / +14287 /
+14293 / +14309). Story bytes = save slot (`sbase`) +14252..+14310: name them as legs set them.

## Terran Ruins (code; `rd exits` lists them with open / locked)

| map | stage | forward | back |
|---|---|---|---|
| 2 | 1-1 Path to the Ruins | `pz > 128`, clear ([RD leg02] f26453) | `pz < −112` → world map ([RD leg02] search branch) |
| 3 | 1-2 Ruined Main Gate | `pz > 85`, gate object ([RD leg03] opens the tick `clear` sets, f36415; map 4 f37954) | `pz < −140` → map 2 |
| 4 | 1-3 Grand Staircase | `pz > 122`, clear (torches: kind-3 objects all hit → hidden chest `0x446dd0(0, 3)`; [RD leg03] map 5 f45406) | `pz < −117` → map 3 |
| 5 | 1-5 Hall | `pz > 77`, clear ([RD leg03b] via the central stairs (0, 22) → (0, 50); map 6 f54775) | `pz < −25 and py < 10` → map 4 |
| 6 | 1-6 Cave | `pz > 115`, clear ([RD leg03b] route via the west column x ≈ −30; map 7 f69756; [RD nav] the top corridor is x −28..−22, walk point (−26, 119)) | `pz < −77` → map 5 |
| 7 | 1-7 boss | none (z ≥ −85; the boss script moves on: [RD leg03b] boss dies f73740 → Elma event f74440 → town f75044; `clear` not reset here) | — |
| 8 | 1-8 EX | none in story (z ≥ −83) | — |

Plains (`0x4494b0`): exit box `−74 < px < −46 and pz > 195`, clear; new game → town (+14960 set), else world map.
