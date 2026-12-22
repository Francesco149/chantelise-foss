# Events and the story

Cutscenes and dialogue ("events"), the other ways the game talks to the player, and the story's ends. The script files and their commands are
[../formats/event-scripts.md](../formats/event-scripts.md). Places and their scripts are [maps.md](maps.md).

"Her" means the heroine. Times are in ticks, 60 a second. Slot offsets (`+0x3738`) are into the live save slot ([../formats/save-dat.md](../formats/save-dat.md)). A script is named by
its two numbers: (3, 8) is `iv/iv3_8.ivt`.

**A script decides nothing.** It shows pictures and words, plays sounds and ends; no command sets a flag or changes the game. What happens before and after is in the code that started
it.

## Starting one

`evt_start_447400()` (`0x447400`: a, b, how; `event.c`) is called by the game's own code, usually a map script at a given tick. It stores the two numbers (`0x52a290`, `0x52a294`), sets
the event flag `0x9b2728c` to 2 and starts a loader thread.

The thread (`loader_event()`, `0x4589b0`) resets the runner, reads and parses the whole script (`evt_parse_45c6e0()`, `0x45c6e0`), loads its pictures and models (`load_event_assets()`,
`0x45aa90`), and sets the flag to 1. After the scene that ends Elma's turn it also swaps the heroine's sprite sheet here (flag `0x9b2742c`).

`how` says what the picture does around it (`fade_open()` over 17 ticks, `fade_close()` over 3):

| how | when it begins | when it ends |
|---|---|---|
| 0 | nothing | nothing |
| 1 | `fade_open()` | `fade_open()` |
| 2 | nothing | `fade_open()` |
| 3 | nothing | `fade_close()` |
| 4 | `fade_open()` | `fade_close()` |

**Chaining.** `warp_arm()` (`0x447440`), called just after `evt_start_447400()`, leaves a second script and a place for her. When the event ends, `evt_447490()` (`0x447490`) starts that
script and puts her there. Only the town uses it.

## While it runs

The event flag is handled by scenes 0 (title), 1 (field) and 3 (staff roll): `scene_update()` runs `evt_tick()` in place of the scene's own handler.

In the field:

- Only the reduced field tick `field_tick()` runs: she still falls and lands, her sister still follows, the actors of a fixed list of kinds (story characters and some bosses) go on, and
  map objects and effects tick. Her own tick, the other actors, the shots and **the map script stand still**, so a script's clock does not count during an event: a script that starts
  an event at tick 60 goes on at 61 when it is over.
- A menu over the field would take precedence.
- Pause is refused (`pause_request()`); play time goes on counting.
- The speech bubble is hidden and its timers do not move.
- The HUD draws black bars at the top and bottom (they slide in over 10 frames, also while a script holds her pad).
- The music may change by the script's numbers ([system.md](system.md#sound-and-music)).

## Running

`evt_tick()` (`0x45ada0`), once a tick:

1. Speed: with button 2 held the timers below advance by 2 a tick, with button 3 by 8 (either player).
2. **The message log.** Up or down (player 1) while a message is up shows the messages before, in another colour; the script and the animation stand still until button 1 brings
   the present back.
3. Else advance: background scroll, shake, text reveal, the characters' moves and colour fades, the screen fade, the window panel; count down `wait:`.
4. When no wait is left, run commands from the parsed table (12 bytes each at `0x9dc7478`: handler, two numbers) until one says to stop: a wait, a message (goes on next tick), a
   confirm not yet given, or `end:`.

Every shipped script has an `end:`. One without it would run on into what an earlier, longer script left: the table is not cleared between scripts.

**Ending.** `end:` makes `evt_tick()` return nonzero. `scene_update()` then clears the flag, releases the event's textures, does the fade of `how`, and calls `evt_447490()`.

## Drawing

`event_draw()` (`0x45b270`, `eventdraw.c`), back to front:

1. A 3D model behind everything, if the script names one (`polybg:`; none of the shipped scripts has an active line), seen by its own camera.
2. The background picture, if the script has any: 640 × 480, or 1024 wide and scrolled round; over it the pulsing white veil of `lighton:`. A script with background pictures
   hides the field.
3. The characters, slot 0 to 9, those told to `disp`: mirrored for `dir:right`, shaken by `rmb:`, with their blend mode.
4. The window panel of `windowset:`.
5. The speech bubble: a band across the screen at `windowpos:`'s height, a tail under the speaking character, and a name plate (0..7).
6. The words: letter by letter from the game's glyphs, or whole lines from a Windows font (value 2 in `0x9b277b0`, `fontmode1` in `chante.ini`).
7. The screen fade of `fadein:` / `fadeout:`.

## Which script the game picks

Every place in the exe that starts an event. "Flag +x" = the slot byte that keeps it from playing again or that the code sets then. "Story" = not in Practice Mode (`0x9b272b0` = 0).

### The town (`town_tick()`, `town.c`)

At most one of the first six rows acts on a tick, tried in this order.

| condition | scripts (how) | flags |
|---|---|---|
| new game (`0x9b2741c` = 1), ticks 1, 2, 3 | (1,0) (4), (1,3) (1), (1,4) (0); then `0x9b2741c` = 0 | |
| `+0x37ce` = 1 | (4,3) (0) | clears `+0x37ce`, sets `+0x37cf` |
| `+0x37cd` = 1 | (4,2) (1) | clears `+0x37cd`, sets `+0x37ce`, `+0x37ec` (the fisherman appears) |
| `+0x37d4` = 1 (after the Zephyran boss) | (5,4) (1) | clears `+0x37d4` |
| `+0x37cc` = 1 (after the Aquan boss): ends her turn as Elma | (3,8) (0) at tick 271; (4,0) (4) then (4,1) (4) at 442 | clears `+0x37cc`, `+0x37af`; sets `+0x37cd` |
| `+0x37c4` = 1 and `+0x37c5` = 0 (after the Ignan boss) | (3,0), (3,1) (1) at ticks 1, 179; (3,2), (3,3) (0) at 480, 740 | sets `+0x37c5` |
| **shop door**, when none of the above: `+0x37bf`, not `+0x37c4`, `+0x37c2` | (2,3) (1) | sets `+0x37c2` |
| the same, `+0x37c5`, not `+0x37cf`, `+0x37c8` | (3,4) (1) | sets `+0x37c8` |
| the same, not `+0x37bc`, two villagers heard (`+0x37ac`, `+0x37ad`) | (1,5) (1) | sets `+0x37bc` |
| **church door** (open once `+0x37bf`): `+0x37c5`, not `+0x37cb`, not `+0x37c7`, been before (`+0x37c3`) | (8,2) (1) | sets `+0x37c7` |
| the same, first time there | (8,3) (1) | sets `+0x37c3`, `+0x37c7` |
| church door otherwise, first time | (8,1) (1); later the priest's hints (below) | sets `+0x37c3` |
| **Elma's door**: `+0x37cf`, not `+0x37d0` | (4,4) (1) | sets `+0x37d0`, `+0x37b7` |
| the same, else `+0x37be` and not `+0x37bf` | (1,9) (3), then (2,0) (4); on return (2,1) (1), then (2,2) (0) | sets `+0x37bf`, `+0x37b5`, `+0x37b9` |
| the same, else `+0x37bc` and not `+0x37bd` | (1,6) (0) | sets `+0x37bd`, `+0x37b4` |

A door's row is taken when she presses button 1 within 4 of it, after the fade has closed (Elma's: except (1,9) and (1,6), which start at once). The shop opens when no shop row
applies.

### The plains and the forest

| where | condition | scripts (how) | flags |
|---|---|---|---|
| `plains_tick()` | new game, tick 900 (after the crawl) | (1,1) (0) | |
| `meadow_tick()` | new game, the first lessons done and no slime left | (1,2) (0) | |
| `plains_tick()`, talking to the fisherman | first, second, third time | (7,6), (7,7), (7,8) (0) | `+0x37ed`, `+0x37ee`, `+0x37ef` |
| `map_tick_42()`, the fisherman | first, second, from the third time | (7,6), (7,7), (7,8) (0) | `+0x3812` |
| `map_tick_42()` | the forest has just opened (`+0x37bb`), after tick 120 | (7,1) (0) | sets `+0x37f3` |
| `map_tick_42()` | a second scenario (`0x9b2741c` = 2), tick 900: no menu starts one | (7,1) (0) | |

### Ruins and palace (story only unless said)

| where | condition | scripts (how) | flags |
|---|---|---|---|
| `golem_tick()` | first time, tick 236 | (1,7) (0) | `+0x37c0` |
| `crab_tick()` | first time, ticks 210, 299, 380 | (2,4), (2,5), (2,6) (0) | `+0x37c6` |
| kind 20 (`0x450ec0`, porting; read from the original) | tick 1, first time | (3,5) (1) | `+0x37c9` |
| `stone_lord_tick()` | tick 1, first time | (3,6) (1) | `+0x37ca` |
| `tempest_tick()` | first time, when she nears the middle | (4,6) (0) | `+0x37d3` |
| `wyvern_tick()` (kind 33) | its five phases in turn | (5,0) (4), (5,1) (1), (5,2) (0), (9,2) (0), (5,3) (4) | `+0x37d8`: once set, she goes to the town |
| `palace_gate_tick()` | all gone, she past z 80, first time | (5,5) (0) | `+0x37dc` |
| the same, after it | tick 220 | (9,1) (0) | `+0x37dd` |
| `ascent_tick()` (kind 40) | ticks 240, 480, 540 | (5,6), (5,7), (5,8) (0) | sets `+0x37de` |
| `shades_tick()` | she past z −42 for 30 ticks, first time | (5,9) (0) | `+0x37df` |
| the same | tick 20 of the next phase | (5,10) (0) | |
| the same | when all have fallen, ticks 60 and 80 | (5,11), (5,12) (0); (5,12) not with `demoskip` | |
| `last_stair_tick()` | its opening phases | (5,13), (5,14), (5,15) (0); (5,15) not with `demoskip` | |
| `showdown_tick()` | ticks 30, 60 of the opening; tick 60 of the next phase | (5,16), (5,17), (5,18) (0) | |
| the same | after the last boss has fallen and burnt | (5,19) (0) | |
| the same, the parting | ticks 120, 230, 300 | (6,1), (6,2) (0), (6,3) (4) | |
| kind 45 (`0x44ceb0`, porting; read from the original) | tick 191 | (7,2) (0) | `+0x37fd` |
| `round_opens()` (Rat Hole) | first time, tick 230 | (7,3) (0) | `+0x37fe` |
| `lord_gone()` (survival dungeon, last floor) | tick 450 after the boss falls | (9,6), or (9,7) if `+0x37f0` and not `+0x37f5` (0) | sets `+0x37f4` |

### After a boss (`boss.c`)

Run by the kind's ending tick, not in Practice Mode. `t` counts ticks since the boss was down.

| kind | at | scripts (how) | condition | also |
|---|---|---|---|---|
| 8 (golem) | t = 520 | (1,8) (0) | not `+0x37be` | a third equipment place at t 359; `+0x37be` = 1 on leaving |
| 15 (crab) | t = 400 | (2,7) (0) | not `+0x37c5` | a third stone at t 359; `+0x37c4`, `+0x37af`, `+0x37b6` |
| 23 (jellyfish) | t = 400 | (3,7) (0) | not `+0x37cb` | a fourth equipment place; `+0x37cc` |
| 31 (wyvern) | t = 400 | (4,7) (2) | not `+0x37d4`, not `+0x37d5` | a fourth stone; `+0x37d4`, `+0x37d5`, `+0x37b8`, `+0x37ba` |
| 47 (rat) | t = 400 | (7,4) (0) | not `+0x37f2` | a fifth equipment place; sets `+0x37f2` |
| 38 | | none | | goes on to the next map |

### The end and the menu

| where | condition | scripts (how) |
|---|---|---|
| `staff_roll_tick()` | the roll came from the story | (6,4), then (6,5) (1) |
| the title menu, page 5 (`titlemenu.c`) | the player picks one of 65 entries (table at `0x531ab8`) | that one (1), over the title |

The menu's list is (1,1)..(9,2) in order, the chapter cards (n,0) left out. No story caller was found for (4,5): only the menu starts it. (6,0) and (9,5) are started by neither.

## Speech bubbles in the field

Short talk that does not stop the game: villagers, the tutorial's lessons, her sister's hints, a few lines in stages and after bosses. State at `0x57c9a0`..`0x57cdf0`.

- `bubble_open()` (`0x407070`: x, y, unused, text) copies up to 256 bytes into at most four rows (`<BR>` starts a row) and plays a sound. Its opener may then set the speed
  (`0x407760`), the letter size (`0x407750`) and the side of the tail (`0x407730`).
- `bubble_tick()` (`0x4076a0`) counts its age, in the free field only. `bubble_close()` (`0x407140`) closes it, 9 ticks later.
- `speech_draw()` (`0x40a800`, `overlay.c`) starts the words 10 ticks after opening, at 0.5, 1 or 32 letters a tick by the message-speed option, or the bubble's own. It hides the
  bubble while a menu, an event, a chest or clear sequence or a fall is on.
- `bubble_read()` (`0x407790`) tells the caller whether it may take the next press. It reads letter counts that only the Japanese text path writes, so otherwise it says yes from
  tick 11, long before the words are all there.

Where the speaker moves, the code that opened it places it over them every tick (`0x407770`).

**The town's people** (`people()` in `town.c`): button 1 within 5 of one gives the next line, away from them the bubble closes. Their lines depend on the **chapter**, the highest of:
`+0x37be` → 1, `+0x37bf` → 2, `+0x37c4` → 3, `+0x37cf` → 4, `+0x37d5` → 5, `+0x37e5` → 6, else 0 (table at `0x5277e8`: 8 line numbers a person and chapter, gone round).

**The tutorial** (`meadow.c`): a table of lines at `0x5291c8` (12 bytes: what it waits for, a sound, the text). A line waits for 50 ticks, for a button after 30, or for her to do what
it asked (`lesson_next()` and the `lesson_*` functions in `fieldparts.c`). The script keeps her within 28 of (40, −95) until the lessons are over.

Her sister's hints are asked for with `notice()` (`0x46ec70`) and put in the same bubble by her tick: [heroine.md](heroine.md).

## The text crawl

Scene 10. The plains' script starts it on tick 1 of a new game; the map stays loaded and the crawl hands back to it without a loader. `prologue_tick()` (`0x4678c0`, `title.c`) runs a
clock at `0x9e6f6e8`: voice lines at fixed times, fades at 4680, 4800 and 8360, then scene 1. Button 2 held runs it 10 times as fast, button 3 40 times. Pause is refused.
`prologue_draw()` (`0x467be0`, `crawl.c`) draws backgrounds and two sheets of lines, one line after another.

The other branch (the second scenario's crawl, 5760 ticks) is ported but nothing reaches it.

## The staff roll and the end

Scene 3, entered by the last fight's script or from the title menu. `staff_roll_tick()` (`0x41b0c0`, `ending.c`):

1. Ticks 0..6239: the roll. `staff_draw()` (`0x41b280`): a background, eleven pictures 545 ticks apart, the names scrolling up, lyric lines at the bottom. Buttons 2 and 3 run it 10
   and 40 times as fast. The fade closes from 6120.
2. After it, when it was started from the title menu (`0x9e9f234` set): straight back to the title.
3. After it, in the story: events (6,4) and (6,5), then "Save your victory data?". Yes sets `+0x37e5` (the last stage of the shop's stock and of the villagers' talk) and saves the slot;
   either answer sets an unlock kept outside the slots (`0x9c5a95c`) and saves it. Then the title.

## The priest's hints

Scene 11, opened at the church door (`map_teller_tick()`, `0x477800`, `teller.c`; the port calls him a fortune teller). It is the world map's list of places with a price in **maximum
HP** for each stage's hint on where its hidden chest is.

- Button 1 on the map opens the place's list; button 2 closes it, or leaves for the town.
- On a hint not yet bought: if her maximum HP (slot `+0x0c`) is not above the price, he refuses; else a yes / no box. Yes takes the price from the maximum and sets the byte at
  `+0x41e8` + 8 × place + (stage − 1), and the hint stays readable.

The places listed are the third tutorial on the plains and the ruins and palace reached so far (`worldmap_init()` with 1): never the Familiar Forest.
