# Map exits: what was seen live, the first ruin's lines (2026-12-06, cut 2026-12-22)

Maps, kinds, scripts, ways on and back, doors, chests, the world map: [../engine/maps.md](../engine/maps.md) (all kinds: [the table](../engine/maps.md#all-kinds)); the town's doors and their scenes:
[../engine/events.md](../engine/events.md#the-town-town_tick-townc). Data for the driver: `tools/drive/exits.json` (`rd exits R`). There is no exit table in the exe: every exit is a line or a point in the map's script (`0x4406b0`,
a switch on the kind).

- Names in `rd`: `mapscript` = the kind, `clear` `0x9dbe614`, `banner` `0x9b27404` (120 → 0, she stands still), `warp` `0x9dc0fec`, `warp_to` `0x9dc0ff0`, `leaving` `0x9dbe638` (town).
- Slot bytes in the driver's decimal: +14960 + kind = got through (+0x3a70), +15060 + kind = all beaten (+0x3ad4), +14252..+14310 the story bytes (+0x37ac..+0x37e6).
- Seen live: the town's south edge → world map (z −50.8 from (0, −40)); the shop's door (−34, −14.2) → scene 6 after leg 1 (the stall near (−31, −12) is beside the door's point); Elma's door (44.2, −4.2) closed on the
  first call (leg 2). After Path to the Ruins is cleared one more purple slime appears at (4, −55) ([RD leg02]). Ruined Main Gate: the way is a gate object, `0x9ce398c[167·0x9dbe63c]` (stride 668) == 1.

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
