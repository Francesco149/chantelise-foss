# Places

What a place is in the running game: how it is loaded, what she stands on, what stands in it, and the scripts that decide when it is cleared and where it leads. The files of a
place are in [../formats/map-files.md](../formats/map-files.md) and [../formats/tables.md](../formats/tables.md). Actors are [actors.md](actors.md); events (cutscenes) are
[events.md](events.md); the town's shops are [ui.md](ui.md).

"Her" means the heroine. Times are in ticks, 60 a second. Positions are x, y (up), z in the world. Slot offsets (`+0x3738`) are into the live save slot
([../formats/save-dat.md](../formats/save-dat.md)).

## The two numbers of a place

| number | where | what it is | what it selects |
|---|---|---|---|
| **map number** | `g_map`, `0x9b272dc` | the position of its block in `idx/stage.idx`, 0..44 | the map record (files, light, start position, bottom); which actors stand where (100 rows of 40 bytes a map at `0x4dff50`); the lists of the killed and the found; whether its modelled chest is open (slot `+0x36d4`); its neighbours (usually the way on is number + 1, the way back number − 1) |
| **kind** | `0x9c5b01c` + 6968 × number (record `+0x104`) | made from the block's name `N-M` ([tables.md](../formats/tables.md)), 0..47; 5, 17 and 25 are not used | the start and tick scripts, the ending of a boss fight, extra models and the title banner, music, chest and barrel contents, the slot's flags by place (`+0x3738`, `+0x3a70`, `+0x3ad4`, `+0x3b38`) |

`map_by_kind()` (`0x468770`) turns a kind back into a number: the first map that has it.

| map numbers | names | kinds |
|---|---|---|
| 0, 1 | `0-1` the town, `0-2` the plains | 0, 1 |
| 2..8 | `1-1`..`1-8` (there is no `1-4`): Terran Ruins | 2, 3, 4, 6, 7, 8, 9 |
| 9..15 | `2-1`..`2-7`: Ignan Ruins | 10..16 |
| 16..22 | `3-1`..`3-7`: Aquan Ruins | 18..24 |
| 23..30 | `4-1`..`4-8`: Zephyran Ruins | 26..33 |
| 31..38 | `5-1`..`5-8`: Sealed Palace | 34..41 |
| 39..44 | `7-1`..`7-6`: Familiar Forest | 42..47 |

*(The area names are what the world map and guides call them.)*

## From the request to the first tick

There are two ways into a place.

**A scene change into the field** (from the title, the world map, a death, a boss's end): the caller sets `g_map`, writes scene 1 and calls `loader_start_scene()`. The loader thread
(`loader_scene()`, `0x458880`) runs `field_load()` (`0x4612c0`, `assets.c`) and then `map_start()` (`0x437740`).

**A warp inside the field** (a way on or back): `map_warp_458c70()` (`0x458c70`: map number, fade kind, "do not reopen"):

1. It does nothing while a scene or map loader runs. Else it starts `fade_close()` (17 ticks) and leaves a request at `0x9dc0fec`.
2. `scene_update()` runs only the fade until `fade_done()`; then it sets `g_map`, calls `loader_start_map()` and, unless told not to, `fade_open()`.
3. The thread (`loader_map()`, `0x458960`) releases the old textures and models and calls `map_load()`. In a dungeon run (`0x9b272b8`) it does `field_unload()` and `field_load()`
   instead and empties the lists of the killed and found. Then `map_start()`.

While either loader runs (`0x9dc0fdc`), a tick runs the scene timers and nothing else of the game.

### What is loaded
`field_load()` calls `map_load()` and then loads what the field shares (the models of barrel, torch, candlestick, chest, tree and grass; the water frames; the magic circle and more), and sets
the numbers of stones and equipment places from the story flags.

`map_load()` (`0x460750`, `mapload.c`), in order: the minimap; empty the meshes; each `map:` model, once for drawing and once for collision (`collision_load()`); the sky model
(not with `bgnodisp`); camera tracks; the fish mask (`floor_mask()`); the sisters' pictures if a costume changed; the sprite sheets of the actors placed here; the extra models of
the kind (table `s_needs`: doors and bosses among them, some different in the dungeon or for the wyvern's three looks); the title banner.

### What `map_start()` does
`mapstart.c`, in order:

1. Ends a camera shake and writes a fixed list of field globals: running event and menus, hold counters, slow motion, light levels, the switch for invisible walls, her motion and state
   (list `s_reset`). The map's clock `0x9b272b4` is zeroed unless this is a dungeon run.
2. Puts her at `startpos:`; drops the called-up spirits; marks every map object free.
3. Empties the boss-end counter, the counters behind some of her sister's hints, effects, pickups, shots, number popups and the actors (which draws 8
   random numbers).
4. `map_markers()`: the objects that the map models mark. Then empties the speech bubble.
5. Zeroes the script's clock `0x9b27398` and phase `0x9b27394`.
6. Calls the kind's **start script** (below).
7. Remembers where she stands and faces (`0x9b272c8`, `0x9b272d4`): the place she is put back to after falling off.
8. In a place with `windsnow:`, runs the snow 200 ticks ahead.

**Her HP and held stones are not touched**: they go from map to map. What lasts how long is in [README.md](README.md#what-lives-how-long).

The **first tick** then runs the map script before the actors: the listed actors are made by `actors_run()` (`0x42d220`, `map_actors()`), so the script's first look finds none.
The scripts wait (mostly 30 or 60 ticks) before they take "no actors" to mean "cleared".

## The ground

`ground.c`. The mesh is described in [map-files.md](../formats/map-files.md#the-collision-mesh): up to 50 meshes of triangles, each triangle with a **kind** given by its material's
name, stored mirrored in x. All queries go through every mesh whose box fits; there is no finer index.

| kind | name in the file | what the game does with it |
|---|---|---|
| 0 | anything else | floor and wall; steep parts do not hold her |
| 1 | `gake` (cliff) | she does not stand on it: pushed off, slides down |
| 2 | `dame`, `Plane` | the same |
| 3, 4 | `hit`, `nohit` | no shipped face is 3; 4 is left out of the mesh |
| 5, 6 | `mizu` (water), `yuki_` | never floor or wall; tells the floor query there is water |
| 7 | `toumei`, `kabe` | exists only while `0x9b27418` is not 0: an invisible wall or floor that a script switches |
| 8..15 | markers | never floor or wall |

### The floor query
`ground_at()` (`0x42ebd0`: x, y, z, result) finds the highest up-facing triangle under the point (x, y + 1.5, z). Only triangles whose box holds that point count; the box reaches 10
below and 30 above the triangle, so ground more than 28.5 under her feet is not found. The result: height, the triangle's normal and plane, mesh and triangle numbers, and for water the
height of the surface and 1 (under a `mizu` surface) or 2 (over `yuki_`, at any height).

If nothing is found within 5 below the given y, it tries again a thousandth to the side, to get through seams, and in the end may return 0: no ground.

### Walls
`wall_ray()` (`0x42f110`) gives the nearest front face crossed by a segment, as a fraction of it: any triangle but water, markers and a switched-off kind 7. What is a "wall" is for the
caller to decide from the kind and the normal. `wall_ray_tiled()` (`0x42f5d0`) is the same for a map that repeats along z (none shipped does); it serves the markers, the sun and the
camera.

For her (`herwalk.c`):

- **Walls:** 24 rays 1.5 long (8 ways at 0.7, 1 and 2 above her feet) push her out of kinds 1, 2, 7 and of kind 0 whose normal has |y| < 0.75.
- **Floor:** she cannot step up onto kinds 1 and 2; the step is turned along the edge of the triangle. Standing on a triangle whose normal has |y| < 0.5, or of kind 1, 2 or 7, she
  slides down.
- **Ceiling:** `ground.c` has no ceiling query. While she rises, one ray straight up from 3.2 above her feet (0.5 long) stops the rise.

Actors have their own wall test ([actors.md](actors.md)).

### Falling out
The record's `deathheight:` (`+0x1b18`, default −70) is the bottom of the map. `fall_check()` (`0x447bd0`): if she is more than 2 below it, or it is −1000 and she stands in water, she
loses 3 HP (none once the place is cleared or while she is safe, `0x9c48f4c`), and after 60 ticks is put back where the map started her. A 2D actor below the same line dies (`actors_run()`).

## Map objects

100 records of 668 bytes at `0x9ce3728` (`mapobj.c`): chests, doors, barrels, plants.

| offset | type | meaning | written by |
|---|---|---|---|
| +0x00 | float ×3 | position | `object_place()`, the sliding and rolling kinds, `scene_lift()` |
| +0x0c | float ×3 | position when placed | `object_place()` |
| +0x18, +0x20 | float | trembling in x and z | `objects_tick()` |
| +0x24 | int | ticks of trembling left | a hit |
| +0x28 | 64 bytes | the floor under it (a `ground_at()` result) | `object_place()` |
| +0x68 | int | age | `objects_tick()` |
| +0x6c..+0x78 | float ×4 | turn and speeds, by kind | scripts, `objects_tick()` |
| +0x7c | float ×3 | size | `object_place()` |
| +0x88 | int | kind, −1 free | |
| +0x8c | int | it has given what it gives | a hit |
| +0xd0 | int ×100 | animation clocks of the model's parts | `objects_tick()` |
| +0x260 | int | hit points, −1 cannot be broken | a hit |
| +0x264 | int | state: 0 as placed, 1 opened or struck, 2 chest opening, 3 hidden | scripts, a hit, `objects_tick()` |
| +0x268 | int | the clock that fills +0xd0 | `object_place()`, `objects_tick()` |
| +0x26c | int ×10, then an index | the shots that have met it | a hit |

**Placing.** `object_place()` (`0x4465a0`: position, size, turn, kind) takes the first free record and puts it on the floor below; sliding doors, gears and the like keep their own
height. It is called by the scripts and by `map_markers()` (`0x42e060`), which makes one object of each marker triangle: at its lowest corner, turned and sized by its other two.

### Kinds
HP and "solid" (she cannot walk into it) are from the exe's table (36 bytes a kind at `0x527108`). "What it is" is a name: from the material or model where there is one, else a guess
from how it moves.

| kind | placed by | what it is | HP | solid | behaviour |
|---|---|---|---|---|---|
| 0 | marker `tree` | tree | − | yes | gives an earth stone once |
| 1 | marker `kusa` | grass | − | no | only strong attacks; by its object number: every third a wind stone, every third 10 coins, else nothing |
| 2 | marker `kusa_02` | another plant | − | yes | gives an earth stone once |
| 3 | marker `taimatu` | torch | 5 | yes | burns (effects 18..20); struck down it gives a fire stone and the flame dies |
| 4 | marker `taru` | barrel | 3 | yes | broken, it gives a water stone, or the item listed for it |
| 5, 6 | the town's start script | the doors of the shop and of Elma's house | − | yes | state 1 swings open (to 1.88 rad), 0 shuts |
| 7 | marker `takara` | chest built into the map | 1 | yes | see [chests](#chests) |
| 8 | the start scripts | the place's hidden chest | 1 | yes | starts in state 3 |
| 9, 10 | kinds 3, 13 | a pair of sliding doors | − | yes | state 1 slides to x = 13 and −13 |
| 11 | kind 19 | drawbridge *(guess)* | − | yes | state 1 turns down (to −1.13 rad) |
| 12 | kind 28 | a thing that rolls away *(guess)* | − | yes | state 1: rolls from tick 192, falls from 225, gone at 325 |
| 13 | kind 28 | a turning thing | − | yes | state 1 turns ever faster |
| 14 | marker `shokudai` | candlestick | 3 | yes | broken; gives nothing |
| 15 | kind 22 | a single sliding door | − | yes | state 1 slides to x = −10 |
| 16, 17 | kind 38 | two things that turn for ever, against each other | − | no | |
| 18, 19 | kind 36 | another pair of sliding doors | − | yes | like 9 and 10 |
| 20 | kind 29 | six turning things *(gears: a guess)* | − | no | |
| 21 | marker `crystal` | crystal | 1 | yes | turns; struck, it bursts and is gone |

A sliding door or other thing in state 1 or a hidden one (3) is not solid; an open chest (2) still is.

### Hitting them
`things()` in `hits.c`: only objects in state 0; the doors and moving scenery (kinds 5, 6, 9..13, 18, 19) are left out. The sword (shot kinds 2, 3, 4, 22) and shot kind 25 count as
strong: grass and chests answer only to them (chests also to her fishing float, 27; the charged blows open none). Shot kinds 2 and 3 take 1 HP, 4 and 22 take 2, anything else 5. At 0 a chest goes to state 2, a
crystal is removed, the rest go to state 1.

The stones are the magic stones of [heroine.md](heroine.md#magic). Plants, trees, torches and barrels give something once, and not in the town, at kind 42, or early in the tutorial (`drops_allowed()`). A **barrel** with a row in
the list at `0x5274a4` (kind, object number, item) drops that item, once until the lists of the found are emptied: five barrels, with Egg Toast or Roast Chicken.

## Map scripts

Each kind has a **start script** (called once by `map_start()`; `mapscripts.c`, named after the kind, `map_kind_0()` and on) and a **tick script** (`map_tick()`, `0x4406b0`, a table by kind in
`fieldsys.c`). The tick script runs in the free field while her HP is above 0, before her own tick; it does not run during an event, a menu over the field or a hold, so its clock
stands still then ([README.md](README.md#one-tick-scene_update)). In a dungeon run it starts after 120 ticks.

### What start scripts do
Most of them:

- Move her from `startpos:`: to their own spot, and to the far end with the camera turned if she came back from the next map (`0x9dbe610` = 1).
- Place the **hidden chest** (`hidden_place()`, `0x446bd0`) in state 3 and keep its number at `0x9dbe608`. All do but kinds 33, 40 and 42.
- Place doors.
- Decide whether the place is **already cleared** (`0x9dbe614`): in story mode, when its slot byte `+0x3ad4` is set, its doors stand open or no "way out" is set, and the way on is
  open from the start. In Practice Mode (`0x9b272b0`) it never is.
- Set the way-out point (`0x9dbe5f4`, the camera goes there when the place is cleared) and light it (effect 47); in Practice Mode light where she came in (effect 48).
- A few set the script's clock ahead to skip an opening seen before (kinds 8, 15, 47).

### What tick scripts do
- **Hold her pad.** `0x9b273a4` = −1 leaves it to the player; any other value replaces the first player's held buttons with it, and there are no presses (0 = stand still,
  4 = walk "up").
- **Own the camera.** `0x9b272e4` = 1 takes the camera points at `0x9b27580` (eye) and `0x9b27598` (looked at).
- **Cleared.** Most arenas: when no actor is left (some leave one kind out of the count), set `0x9dbe614`, hold the field `0x9b27404` ticks while the camera shows the way out
  (`scene_map()`), and mark slot `+0x3ad4` unless practising.
- **Way on.** Usually a line in x or z. While not cleared she is held at it. Crossing it: warp to map number + 1 and set slot `+0x3a70` of this kind ("got through"); in Practice Mode
  start the "cleared" sequence; in a dungeon run warp to the next drawn map.
- **Way back.** Warp to number − 1 with `0x9dbe610` = 1. From a first stage it goes to the world map (fade, then scene 8). In Practice Mode she is mostly held at the line.
- **The hidden chest.** When the kind's condition is met they call `hidden_appears()` (`0x446dd0`): the chest of state 3 rises into view (`scene_lift()`, a 120-tick
  hold). It does so once for a kind until `slot_reset_437690()` (back at the world map or the town, a restart); in a dungeon run, once a map.
- Some keep the place stocked: a living nest or a "caller" actor makes new ones (`hatching()`, `foes_kept()`).

**Boss fights.** When the boss has lain 60 ticks its script sets `0x9dbe5b0` (`boss_down()`), and for kinds 8, 15, 23, 31, 38 and 47 a second tick (`boss.c`, run by
`field_kind_tick()`) orbits the camera, gives the story's reward, starts its event and leaves ([events.md](events.md#which-script-the-game-picks)). In Practice Mode it gives no
reward and only ends the fight. In a dungeon run a boss's stage ends when the chest that appears has been opened.

**Cleared, she fell** (`field_step()`, `fieldstep.c`): the "cleared" sequence (practice, and kind 32) stores the best time (slot `+0x3b38`, by kind), stops at tick 118 until button 1
is pressed, and goes to the world map. After a fall it waits 120 ticks and then for button 1: in the story she goes to the town, in Practice Mode to the world map. From a Familiar
Forest place both lead to its rest area (kind 42) instead.

### All kinds
"All gone" = no actor left. *Chest* = the condition for the hidden chest. Exits are given as her position.

| kind | place (map) | start | tick | cleared when | ways, chest and particulars |
|---|---|---|---|---|---|
| 0 | the town (0) | `0x447db0` | `0x447eb0` `town_tick()` | never | three doors, button 1 within 4: shop (−34, −14.2), church (23, 42), Elma's house (44.2, −4.2); story scenes; z < −50: world map |
| 1 | the plains, Tutorial 1..3 (1) | `0x449340` | `0x4494b0` `plains_tick()` | nobody left but the purple slimes and the fisherman, from tick 960 | lessons (`meadow.c`), fisherman; on: −74 < x < −46, z > 195 (new game: to the town; else world map); back: 0 < x < 26, z < −195: world map. *Chest:* no purple slime left |
| 2 | Path to the Ruins (2) | `0x449a00` | `0x449b80` `ruin_hall_tick()` | all gone | then one more purple slime appears at (4, 0, −55). on: z > 128; back: z < −112: world map. *Chest:* all gone again |
| 3 | Ruined Main Gate (3) | `0x449e10` | `0x44a010` `ruin_gate_tick()` | all gone, from tick 30 | doors open; on: z > 85; back: z < −140. *Chest:* her sword strikes a wall while she is at −30 < x < 30, 3 < z < 34 |
| 4 | Grand Staircase (4) | `0x44a2c0` | `0x44a440` `grand_stair_tick()` | all gone | on: z > 122; back: z < −117. *Chest:* every torch (object kind 3) put out |
| 5 | unused: the missing Terran stage 1-4 ([cut-content.md](../findings/cut-content.md) 10) | | | | |
| 6 | Hall (5) | `0x44a630` | `0x44a7a0` `hall_tick()` | all gone | on: z > 77; back: below y 10, z < −25. *Chest:* every crate (object kind 4) broken |
| 7 | Cave (6) | `0x44a9a0` | `0x44ab20` `cave_tick()` | all gone | on: z > 115; back: z < −77. *Chest:* exactly one beaten here so far, and it is of kind 3 |
| 8 | Deepest Caverns (7) | `0x4474d0` | `0x447600` `golem_tick()` | boss (Terran Golem) | the golem rises at tick 970 (on a first visit after a scene; later the clock starts at 930); z held ≥ −85. *Chest:* both arms' counters (+0x5fc) reach 160 |
| 9 | Insect King's Lair (8) | `0x44ad00` | `0x44ad80` `map_tick_9()` | not in the story | up to 30 more enemies come; z held ≥ −83. *Chest:* 600 ticks of wading |
| 10 | The Mountain Path (9) | `0x44eb60` | `0x44ed30` `nest_hall_tick()` | all gone | a nest keeps 3 bees about; on: above y 20, z > (x + 2) × 0.43 + 100; back: z < −91: world map. *Chest:* her sword strikes a wall near each of five places |
| 11 | Volcano Path (10) | `0x44f020` | `0x44f1b0` `volcano_path_tick()` | all gone | every 220 ticks one of six vents breathes fire (the first that lies 8 to 30 above her); on: above y 115, z < (x + 146) / 2 + 240; back: below y 2, z < −16. *Chest:* every crate broken |
| 12 | Lava Pools (11) | `0x44f460` | `0x44f600` `red_slime_hall_tick()` | all gone but the red slimes | red slimes come up from nine holes, two from each at most (every 180 ticks, under 6 about); on: z > 106; back: z < −112. *Chest:* cleared with the four barrels whole, then break one |
| 13 | Entrance to the Ruins (12) | `0x44f9c0` | `0x44fbe0` `ambush_tick()` | all gone but the hermits (kind 24), after the ambush | when the rest are dead and she nears the middle, one more enemy drops in; doors; on: z > 140; back: z < −100. *Chest:* the kind-24 hermits all dead |
| 14 | Halls of Flame (13) | `0x450020` | `0x4501a0` `nine_marks_tick()` | all gone | on: z > 248; back: z < −15. *Chest:* pass nine places without ever letting go of the pad or dropping below y 20 |
| 15 | Mural Room (14) | `0x44df40` | `0x44e070` `crab_tick()` | boss (Volcanic Crab) | first visit: a scene. *Chest:* all four of the crab's holes used |
| 16 | Colliseum (15) | `0x44afc0` | `0x44b020` `colliseum_tick()` | all gone after tick 60: the round is over | enemies keep coming (`foes_kept()`); no way out. *Chest:* 10 seconds (600 ticks) without going below y −0.2 |
| 17 | padding: eight numbers a ruin, seven stages here | | | | |
| 18 | Wetlands (16) | `0x450460` | `0x4505f0` `far_shore_tick()` | all gone | on: z > 310; back: 47 < x < 70, z < −108: world map. *Chest:* come within 15 of (48, 287) without having waded, not from the far end |
| 19 | Bridge to the Ruins (17) | `0x450870` | `0x450a50` `ruins_bridge_tick()` | all gone | a door opens with it; the start script places the drawbridge, its invisible floor is kind 7; on: z > 160; back: z < −251. *Chest:* near both ends of the railing (within 20) without going below y 6.5 in between |
| 20 | Spiral Corridor (18) | `0x450d20` | `0x450ec0` `spiral_corridor_tick()` | all gone | first visit: scene (3, 5); on: above y 150, z < −1.3 − 0.32 (x + 26); back: below y 5, x < −50 − 0.58 (z − 29). *Chest:* within 3 of (−0.87, 89.72, 46.72) |
| 21 | Underwater City (19) | `0x451160` | `0x4512f0` `ledge_path_tick()` | all gone | she is kept on the ledges on the west side; on: z > 201; back: z < −108. *Chest:* visit eight places, then kill what appears |
| 22 | Silent Church (20) | `0x451780` | `0x451970` `spirit_room_tick()` | all gone but the spirits | door opens, its invisible floor with it; on: −4 < x < 4, 58 < z < 68; back: z < −68. *Chest:* break all candlesticks, then kill the spirit that comes |
| 23 | Guardian of the Ruins (21) | `0x44e700` | `0x44e7c0` `jelly_tick()` | boss (Electrojelly) | first visit: a scene. *Chest:* three times get over the beam of one of its arms without being hit |
| 24 | Waterways (22) | `0x451c50` | `0x451d90` `waterways_tick()` | all gone but the wraiths (actor kind 88) | wraiths are kept up from tick 120 on (`wraiths_kept()`); the camera does not lift itself (`0x9b275f8` = 0); on: below y −22, x > 112; no way back. *Chest:* nobody beaten yet, standing within 10 of (100, −302) below y −23 |
| 25 | padding, as 17 | | | | |
| 26 | Forest of Miasma (23) | `0x452150` | `0x4522d0` `nest_bridge_tick()` | all gone | a nest keeps 4 bees about; on: x < −73, z > 0; back: z < −73: world map. *Chest:* 120 ticks in her state 16 (holding up a catch) |
| 27 | Emperor-Bug's Tomb (24) | `0x4525b0` | `0x452740` `bug_tomb_tick()` | all gone | on: z > 116 above y 0; back: z < −117. *Chest:* come in by the front, not hit once, within 5 of (0, 106) above y 25 |
| 28 | The Windmill Bridge (25) | `0x452980` | `0x452bb0` `terraces_tick()` | all gone | doors open; on: z > 139 above y 28; back: z < −170. *Chest:* reach within 12 of (0, 84) without having been below y 25 (not from the far end) |
| 29 | Engine Room (26) | `0x452e60` | `0x453180` `garden_tick()` | all gone but the hermit (kind 25) | on: x > 72; back: z < −125. *Chest:* the kind-25 hermit dead |
| 30 | The Tempest (27) | `0x453350` | `0x4534e0` `tempest_path_tick()` | all gone | on: z > 287; back: z < −230. *Chest:* come in by the front, within 30 seconds (1800 ticks) to within 8 of (−62, 257) above y 87 |
| 31 | Mountain Summit (28) | `0x453710` | `0x453840` `wyvern_tick()` | boss (Aeolian Wyvern) | first visit: a long opening. *Chest:* both of its two other actors destroyed |
| 32 | Floating Gardens (29) | `0x44b0f0` | `0x44b150` `map_tick_32()` | ends itself when all gone | enemies keep coming while their callers live; then the "cleared" sequence, in the story too. *Chest:* visit 13 places |
| 33 | (30, no name in the lists) | `0x453f10` | `0x453f50` `red_moon_tick()` | | no fight: a chain of story scenes under the red moon, then the town |
| 34 | Path to the Palace (31) | `0x4542d0` | `0x454480` `cloister_tick()` | all gone; the invisible walls go | on: z > 73; back: z < −422: world map. *Chest:* pass seven places |
| 35 | Crystal Hall (32) | `0x4547f0` | `0x454980` `crates_tick()` | all gone | on: z > 161; back: z < −132. *Chest:* every crystal broken while one barrel stands, then break it |
| 36 | Sealed Door (33) | `0x454ba0` | `0x454db0` `palace_gate_tick()` | all gone; in the story a scene then opens the doors and `0x9dbe614` stays 0 | on: z > 85, to kind 40 first and to kind 37 once its scenes are seen; back: z < −133. *Chest:* once cleared, go past z 68 and back past z −67 (not on a first story pass) |
| 37 | The Silhouette (34) | `0x455540` | `0x4558b0` `shades_tick()` | all gone | a fight in phases, then on by itself. *Chest:* the three townspeople among them die (actor kinds 58, 60, 61) |
| 38 | The Showdown (35) | `0x455d40` | `0x455f70` `showdown_tick()` | boss (Archdevil) | scenes before it; on by itself. *Chest:* her fishing float hits the Archdevil, a hand or anything else alive |
| 39 | The Last Battle (36) | `0x4566d0` | `0x4567e0` `last_battle_tick()` | the last fight | three phases, then the staff roll. *Chest:* stand on three places |
| 40 | (37, no name in the lists) | `0x457940` | `0x457990` `ascent_tick()` | | no fight: scenes, then kind 37 |
| 41 | The Lonely Ship (38) | `0x44b2b0` | `0x44b350` `lonely_ship_tick()` | the three are gone: the round is over | once she is past z = −45 (after tick 60) three come in: kinds 46, 83 and 84, 20 ticks apart. *Chest:* stand still two seconds at z < −166 |
| 42 | Familiar Forest: rest area (39) | `0x44bf60` | `0x44c000` `map_tick_42()` | 1 when the forest is open | merchant, fisherman; gate at −38 < x < −26, z > 34 opens a list of the forest's places; z < −50: world map |
| 43 | Forest, the First (40) | `0x44c5d0` | `0x44c750` `map_tick_43()` | all gone | a nest keeps 3 bees about; on: z > 149; back: z < −110. *Chest:* all barrels broken |
| 44 | Forest, the Second (41) | `0x44c9f0` | `0x44cb70` `forest_second_tick()` | all gone | then one last comes (kind 24, at (47, −5, 34)); on: z > 107; back: z < −112. *Chest:* that one beaten too |
| 45 | (42, no name in the lists) | `0x44cd60` | `0x44ceb0` `forest_pit_tick()` | nobody to beat | her sister flies beside her and talks at tick 191 (scene (7, 2), once); on: down the pit, below y −8; back: z < −76 |
| 46 | Cave (43) | `0x44d100` | `0x44d280` `forest_cave_tick()` | all gone | on: z > 256; back: z < −90, two maps at once, past the pit. *Chest:* stand still two seconds |
| 47 | Rat Hole (44) | `0x44d450` | `0x44d990` `map_tick_47()` | boss (Reginald Drisby) | then to kind 42. *Chest:* be caught and held fast three times (`0x9c48f58` = 500) |

The names of the places are the game's (the world map's lists). What the bosses do: [minds.md](minds.md#bosses).

## Chests

- **The hidden chest** (object kind 8), one in most places: invisible until the kind's condition. Opened, it gives the item listed for the kind in the code (a Thankful Statue if it was had before,
  slot `+0x3738` = 2). The item rises out of it and is hers 120 ticks later without her doing anything; then `hidden_taken()` (`0x446c10`) sets slot `+0x3738` of the kind to 2: the
  world map shows the place as cleared ("Clear!").
- **A chest built into a map** (kind 7, marker `takara`): five in the game, in the places of kinds 3, 8, 11, 20 and 27. Opened, it stays open: slot `+0x36d4` by map number
  (`built_chest_opened()`).
- In a dungeon run a chest of either kind gives [that floor's prize](#the-survival-dungeon) instead (`chest_opened()`, `0x437ef0`).

When all six hidden chests of a ruin's first six stages are taken (the palace: kinds 34..39), `hidden_taken()` sets the "got through" byte of the sixth, which lists the seventh stage (kind
9, 16, 24, 32 or 41).

## The world map

Scene 8 (`worldmap.c`; the lists drawn by `map_list_draw()`, `maplists.c`). `worldmap_init()` (`0x476da0`) builds the places shown:

| place | what | listed when | set by |
|---|---|---|---|
| 0 | the town | always | |
| 1 | the plains | always | |
| 2 | Terran Ruins | `+0x37b4` | first call at Elma's house |
| 3 | Ignan Ruins | `+0x37b5` | a later call there |
| 4 | Aquan Ruins | `+0x37b6` | the Ignan boss beaten |
| 5 | Zephyran Ruins | `+0x37b7` | a still later call at Elma's |
| 6 | Sealed Palace | `+0x37b8` | the Zephyran boss beaten |
| 7 | Familiar Forest | `+0x37b9` | with place 3 |
| 8 | Survival Dungeon | `+0x37ba` | with place 6 |

(`+0x379f`, apparently a cheat, shows places and stages.)

**Choosing.** The town and the forest are entered at once. A ruin or the plains opens a list: the story (from its first stage) or one stage for practice. The first stage is always
listed, a later one once the one before it has its `+0x3a70` byte. Choosing a stage sets Practice Mode (`0x9b272b0`); the plains' three entries are the three parts of the tutorial on map 1. While `+0x37af` is set (she
is played by Elma) only the third can be chosen there. The Survival Dungeon is one entry: [below](#the-survival-dungeon).

Then `chosen()` empties the lists of the killed and found, sets `g_map`, opens the fade and starts the scene loader.

**The forest's own list** is at its gate in kind 42: the story (on to kind 43) or one of its places for practice (43, 44, 46, 47). The forest is open there (slot `+0x37bb`) once the
hidden chests of all the 35 places in the list at `0x529e28` (the ruins and the palace) are taken.

**Coming back.** A continued game starts by slot `+0x3630`: 1 the town, 2 the forest's rest area, else the world map.

## The Survival Dungeon

Sixty floors, each one of the other places' maps with its enemies, in one go. It is open once the Zephyran boss is beaten (slot `+0x37ba`). The run is Practice Mode (`0x9b272b0` = 1) with `0x9b272b8` = 1;
`0x9b272bc` is the floor, counted from 0.

**Which maps.** `worldmap_shuffle()` (`0x477430`) mixes a list of 72, three of each of 24 kinds (2 to 4, 6, 7, 9 to 14, 16, 18 to 22, 24, 26 to 30, 32), of which 60 are used, and writes the bosses over six of them:

| floor | place | first time its chest gives |
|---|---|---|
| 10, 30 | one of the four ruins' bosses, drawn; never the same twice | Wind Emblem; Food Emblem |
| 20 | the Rat Hole (Drisby in one of three other looks) | Omega Ferromin |
| 40 | another of the four, in its dark look | TH Shield |
| 50 | the Rat Hole (a fourth look) | Star Glove |
| 60 | the wyvern's place, with the Gold Wyvern | (no chest appears: [engine-quirks.md](../findings/engine-quirks.md) 39) |

Every other chest, and these from the second time on, gives a Thankful Statue.

**What is different.** All enemies have 1.3 + 0.0627 × `0x9b272bc` times their table's health, and their blows the same factor (`actor_hp_scale()`, 5.0 on the last floor). A floor's rules stand still for its first 120 ticks, the
way on leads to the next floor drawn, there is no way back. Her health and stones go from floor to floor, the clock `0x9b272b4` runs through. Equipment can be changed in the pause menu.

**After a boss** (`lord_gone()`, `0x44d7d0`): some 450 to 610 ticks after its death the chest appears, and the merchant at x 28, z −8 ([ui.md](ui.md#the-shops)). 240 ticks after the chest is opened the next floor begins. After the last floor an event is played, and the world map follows.

**The record.** When she falls, or after floor 60, the run goes into the ten best (slot `+0x4248`): by floor, then by time. Food bought from the merchant doubles in price as everywhere, but that count is cleared when a run begins.
