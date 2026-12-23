# `save.dat`

One file beside the exe, 51232 (`0xc820`) bytes, little-endian: three slots and the settings, **no checksum, no encryption**. Code: `src/save.c`
(`save_load()` `0x4648b0`, `save_validate()` `0x464830`, `save_commit()` `0x464950`), `src/titlemenu.c`. When the game reads and writes it: [../engine/system.md](../engine/system.md#saving-and-loading).

| offset (file) | size | what |
|---|---|---|
| 0 | 17068 (`0x42ac`) | slot 1 |
| `0x42ac` | 17068 | slot 2 |
| `0x8558` | 17068 | slot 3 |
| `0xc804` | 28 | settings and what is unlocked for all slots |

In memory there are two copies: the file's image at `0x9c4e140` and the slots the game plays in, at `0x9c3c368`. Saving copies one slot from the second to
the first and writes the whole image. The slot in use is `0x9b272ac`.

**Validation on load.** If the settings' magic (`0x341843a9`) is missing, the whole image is replaced by a blank one with default settings. A slot whose
magic is missing is made fresh. There is no other check. A missing file gives a blank image (it is written at the first save).

## Settings (the last 28 bytes)
| off. | size | meaning | default |
|---|---|---|---|
| 0 | 4 | magic `0x341843a9` | |
| 4 | 4 | sound effect volume 0..9 | 9 |
| 8 | 4 | music volume 0..9 | 9 |
| 12 | 4 | voice volume 0..9 | 9 |
| 16 | 4 | "Chante's Advice": 0 = on, 1 = off. What that silences: [../engine/ui.md](../engine/ui.md#the-title-scene-0) | 0 |
| 20 | 4 | message speed: 0 slow, 1 normal, 2 fast | 1 |
| 24 | 2 | 1 once the story has been finished: two more entries in the title menu | 0 |
| 26 | 1 | bits 0, 1, 2: the music boxes (items 53, 54, 55) have been got; another title entry (the jukebox), and its pieces | 0 |
| 27 | 1 | not used | 0 |

## A slot
"New" is what `save_slot_fresh()` (`0x4647b0`) writes; all else is 0. A slot with play time 0 counts as empty on the title screen. Erasing a slot makes it
fresh in both copies and saves.

### The heroine and the bag
| off. | type | meaning | new |
|---|---|---|---|
| `0x0000` | u32 | 0; nothing seen to use it | 0 |
| `0x0004` | u32 | magic `0x341843a9` | magic |
| `0x0008` | u32 | play time in ticks (60 a second) | 0 |
| `0x000c` | int | maximum HP (up to 999) | 30 |
| `0x0010` | int ×4 | attack, defence, magic, magic defence. Set to 24, 13, 5, 10 by `slot_reset_437690()` (`0x437690`) before play, so there is no progress in them | 0 |
| `0x0020` | int | money (up to 9999999) | 500 |
| `0x0024` | u16 | equipment places open (2..5) | 2 |
| `0x0026` | u16 | magic stones that can be held (2..4) | 2 |
| `0x0028` | int | money spent in shops | 0 |
| `0x002c` | u8 ×12800 | the bag: one item number each, in order; `0xff` behind the last | all `0xff` |
| `0x362c` | int | items in the bag | 0 |
| `0x3630` | u8 | where it was saved: 0 = continue at the world map, 1 = in the town (map 0), 2 = in the Familiar Forest (kinds 42..48; continue at its rest area) | 0 |
| `0x3634` | int ×5 | item worn in each equipment place, -1 = none | -1 |
| `0x3648` | int ×5 | its row in the equipment list | -1 |
| `0x365c` | int ×5 | its position in the bag | 0 |
| `0x3670` | 100 bytes | no use found | 0 |

### Places
| off. | type | meaning |
|---|---|---|
| `0x36d4` | u8 ×100 | by **map number**: 2 = the chest *built into the map* has been opened (five places have one) |
| `0x3738` | u8 ×100 | by **kind**: 2 = the item of the place's *hidden* chest has been taken ("Clear!" in the lists; all of a set opens a later way). [Both chests](../engine/maps.md#chests) |
| `0x3a70` | u8 ×100 | by kind: 1 = got through: the world map, the forest's gate and the priest list the stage after it |
| `0x3ad4` | u8 ×100 | by kind: 1 = its boss or last fight is won |
| `0x3b38` | u32 ×100 | by kind: best clear time in ticks, 0 = none |

### Story flags, one byte each
| off. | meaning |
|---|---|
| `0x379c` | the fish map is shown on the HUD *(looks like a cheat; normal play was not seen to set it)* |
| `0x379d` | the fish album shows every fish *(same)* |
| `0x379e` | money raised to 1000000 on entering a shop, and everything on sale *(same)* |
| `0x379f` | every place is listed and open on the world map *(same)* |
| `0x37a0`..`0x37a2` | a set one gives 2, 3, 4 stones (applied to `0x26` when the field loads). Nothing sets them |
| `0x37a3`..`0x37a6` | the same for 2..5 equipment places (`0x24`). Nothing sets them |
| `0x37ab` | enemies start with a tenth of their HP *(looks like a cheat)* |
| `0x37ae` | the status window's third art, Elma as a fairy, and her sprite sheets (42, 43). Nothing sets it; the sheets are seen in the finale all the same, through `0x9b27350` ([cut-content.md](../findings/cut-content.md) 2) |
| `0x37af` | she is played by Elma, between the Ignan and the Aquan boss: the heroine's other sprite sheet (41) and the status window's second art |
| `0x37b4`..`0x37ba` | 1 = the world map shows further places (entries 2..8) |
| `0x37bb` | the forest is open beyond its rest area: all 35 hidden chests of the ruins and the palace are taken |
| `0x37be` | the Terran Golem is beaten and the scene after it over |
| `0x37bf`, `0x37c4`, `0x37cf`, `0x37d5`, `0x37e5` | the shop's stock stage 1..5: each later one opens better goods |
| `0x37ac`..`0x37ec` | the town's story flags (`src/town.c` addresses them from `0x3700`); several of the above fall in this range |
| `0x37c0`..`0x37f5` | one-off scenes of dungeons, bosses and the plains (`src/caverns.c`, `src/boss.c`, `src/plains.c`, `src/lastmaps.c`); the scenes and their bytes: [../engine/events.md](../engine/events.md#which-script-the-game-picks) |
| `0x37fc`, `0x381d`, `0x381e`, `0x37ff`, `0x3800`, `0x3801` | the first-time prize of the Survival Dungeon's floor 10, 20, 30, 40, 50, 60 has been given (60: [never](../findings/engine-quirks.md), 39) |
| `0x37fd`, `0x37fe` | the scenes of the forest's kind 45 and of the Rat Hole's opening have been seen. The prizes of floors 20 and 30 set them too ([engine-quirks.md](../findings/engine-quirks.md) 38) |
| `0x3812` | how many of his three stories the fisherman in the forest has told |

A debug screen in the exe shows these bytes from `0x379c` on, in rows of 16 ([../engine/ui.md](../engine/ui.md#debug-screens)).

### Fish, shops, records
| off. | type | meaning |
|---|---|---|
| `0x322c` | int ×128 | times each item was bought: its price doubles each time ([../engine/ui.md](../engine/ui.md#the-shops)). Entries 80..87 are cleared when the Survival Dungeon is entered (`slot_336c_clear()`) |
| `0x342c` | int ×128 | times each item was sold: the shop pays less each time |
| `0x3cc8` | int ×48 | by fish: longest catch, in tenths |
| `0x3e58` | int ×48 | by fish: how many are held (up to 99); the exchange takes them |
| `0x3fe8` | int ×128 | by item: how many she has sold to the shop and it still holds (what it can make things of) |
| `0x41e8` | u8 × 8 a world-map place | hints bought from the priest ([../engine/ui.md](../engine/ui.md#the-church-scene-11)) |
| `0x4248` | 10 × (int floor, int ticks) | the Survival Dungeon's ten best runs, best first. A run that ended on floor n is stored as n − 1; 60 = finished |
| `0x4298` | int ×5 | by equipment place: 1 = the Soul Pendant (item 50) worn there is spent; such a place cannot be changed until the world map, the church or the forest's gate is opened |

The record ends at `0x42ac`. Where an array is longer in the table than the number of things that exist (places, items, fish), the rest is unused.

## What was checked
Nine different `save.dat` files made by the game itself in test runs (8 distinct slots): size and magics hold, and every nonzero byte lies in a field
above. None of them holds a best clear time, and they reach only part of the story, so many flags have only been read in the code.
