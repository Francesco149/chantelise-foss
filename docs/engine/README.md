# The engine: a map

How Chantelise (`chantelise.exe`, v1.16) works, read from the C port in `src/`. Start here, then go to the document of the subsystem.

| document | subject |
|---|---|
| this file | boot, threads, the frame, scenes, memory, how to read the source, every source file |
| [system.md](system.md) | window, device, input, sound and music, clock, settings, saving, loader thread, memory |
| [actors.md](actors.md) | the actor record and its life: placing, the tick, ground, stagger, death and drops; the table of kinds |
| [minds.md](minds.md) | what every enemy and boss does when: states, distances, times, odds |
| [heroine.md](heroine.md) | the heroine and the fairy: movement, camera, weapon, magic, damage, growth |
| [combat.md](combat.md) | shots, hits, damage, effects as game objects |
| [maps.md](maps.md) | places: loading, collision, objects, map scripts, exits, chests, the world map |
| [events.md](events.md) | event scripts, dialogue, the crawl, the ending |
| [ui.md](ui.md) | title, pause, shops, HUD, text and glyphs |
| [rendering.md](rendering.md) | draw passes, models and skinning, shadows, effects, sun, blur, fade |

File formats are in [../formats/](../formats/).

**Subjects that several files share,** and where each is told:

| subject | where |
|---|---|
| fishing | how it goes and what the rods do: [heroine.md](heroine.md#fishing). The fish and where they bite: [../formats/tables.md](../formats/tables.md#fishtxt-fish-and-where-they-bite). Its gauge and the album: [ui.md](ui.md#the-hud). What the catch buys: [ui.md](ui.md#the-exchange) |
| the Survival Dungeon | [maps.md](maps.md#the-survival-dungeon) |
| Practice Mode (`0x9b272b0`) | what scripts do in it: [maps.md](maps.md#map-scripts); its pause menu: [ui.md](ui.md#the-pause-menu-scene-9) |
| saving | from the pause menu, on any map (not in the opening of a new game); there are no saving places. When and what: [system.md](system.md#saving-and-loading), the file: [../formats/save-dat.md](../formats/save-dat.md) |
| hidden chests | their conditions: [maps.md](maps.md#all-kinds), the chests: [maps.md](maps.md#chests), the priest who sells hints: [ui.md](ui.md#the-church-scene-11) |
| money, prices, drops | drops: [combat.md](combat.md#what-a-hit-and-a-kill-give), prices: [ui.md](ui.md#the-shops) |
| damage | in both directions: [combat.md](combat.md) |
| spirits (four stones of a colour) | [heroine.md](heroine.md#the-spirits) |
| the original's oddities | [../findings/engine-quirks.md](../findings/engine-quirks.md) |

**What is certain.** The order of calls, the addresses, sizes and numbers come from the ported code, which is compared with the original (the few parts no recorded run reaches:
the list in [../FRONT.md](../FRONT.md)). What a thing *is* (a name) is often our reading; where it matters it is marked *(name is a guess)*. "Her" means the heroine. Times are in
**ticks**, one logic step, 60 a second.

## From the exe's entry to the first frame

The exe starts in the Microsoft C runtime's entry at 0x4c2ec9 (library). It sets up the heap, files, command line and environment (`crt_heap.c`, `crt_init.c`), runs the static
constructors, then calls WinMain. The constructors are `statics_init()` (`0x4c2ceb`): the arrays of empty texture records and model slots that exist as C++ objects (each array's
destructor goes to `atexit`), the font object and a few constants.

WinMain is `win_main()` (`0x4662a0`, `window.c`). In order:

| # | call | what it does |
|---|---|---|
| 1 | Windows `timeGetDevCaps`, `timeBeginPeriod` | the finest timer the machine has |
| 2 | `world_reset()` (`0x457c40`) | first globals, the 2D quad batch, the title's flying bits and its camera |
| 3 | `rng_seed()` (`0x45d530`) | seeds `rand()` with `time()` |
| 4 | (path) | builds the path of `chante.ini` beside the exe |
| 5 | `settings_load()` (`0x4643f0`) | reads `chante.ini` |
| 6 | `window_make()` (`0x464a40`) | registers the class, creates the window; on failure the program ends without a word |
| 7 | `device_make()` (`0x464c90`) | Direct3D 8 and its device; a message box and exit if Direct3D or the desktop's mode cannot be had (that no *device* could be made is not noticed here) |
| 8 | (inline) | sets the x87 precision to 53 bits (the device left it at 24) |
| 9 | `samples_reset()` (`0x457d00`) | clears the debug text grid (the name is wrong) |
| 10 | `input_make()` (`0x464fd0`) | DirectInput keyboard and up to 4 pads |
| 11 | `slots_reset()` (`0x466470`), `model_slots_init()` (`0x431280`) | glyph cache; the 3D model slots |
| 12 | `storage_open()` (`0x42fd70`) | the archive's indices |
| 13 | `glyph_files()` (`0x466670`) | a font-making tool; only if `0x9e6f6e0` is set, and nothing in the exe sets it |
| 14 | `font_files_load()` (`0x466590`) | `fontdata.bin`, `fontidx.bin` |
| 15 | `tables_load()` (`0x4619a0`) | the text tables: maps, items, fish, clips, lines |
| 16 | `sound_make()` (`0x47b2d0`) | DirectMusic, the music and every sound effect |
| 17 | `shared_textures_load()` (`0x45f650`) | textures every scene uses |
| 18 | `save_load()` (`0x4648b0`) | `save.dat`, or a blank one |
| 19 | `load_title_assets()` (`0x45f950`), `title_menu_init()` (`0x47c4f0`) | the title scene |

Then the message loop. On the way out (also after row 7's message box): `settings_save()`, `all_drop()` (`0x465330`: textures, device, input, sound). `save.dat` is not written at
exit.

## Threads

The game logic and all drawing run on the main thread. The threads the game itself starts only load, so that the screen keeps moving: each is started with `CreateThread`, loads
one set of assets, closes its own handle and clears a flag (`loader.c`, `inputpoll.c`). They create textures and meshes on the same device, which is asked for with the
multithreaded flag (only in its first form, hardware vertices: [system.md](system.md#device)).

| started by | thread body | loads | the game meanwhile |
|---|---|---|---|
| `loader_start_scene()` | `loader_scene()` (`0x458880`) | the assets of the scene in `0x9b27284`; for the field also `map_start()` | only `scene_timers()` |
| `loader_start_map()` | `loader_map()` (`0x458960`) | a map, then resets the field (`map_start()`) | only `scene_timers()` |
| `loader_start_event()` | `loader_event()` (`0x4589b0`) | an event script and its pictures | the field goes on in its reduced tick; the title and the staff roll stand still |
| `loader_start_shop()`, `loader_start_exchange()`, `loader_start_dungeon()` | `loader_shop()`, `loader_exchange()`, `loader_dungeon()` | those menus | the field goes on in its reduced tick |

Flags and details: [system.md](system.md#the-loader-threads).

## The main loop and the pacer

```
for (;;) {
    if (a window message waits)   PeekMessage, GetMessage, Translate, Dispatch    (WM_QUIT leaves)
    else if (window not minimised) pacer_tick()
    else                          WaitMessage()
}
```

`pacer_tick()` (`0x4661a0`, `pacer.c`) is called as often as the loop turns:

1. Takes the `fps` setting (`g_pace_mode`, meant to be 0..2; not checked) and reads the clock in ms (`0x465f30` (unported): `QueryPerformanceCounter`, else `timeGetTime`).
2. Adds three times the elapsed ms to an accumulator. The period is 50, 100 or 150 of these units (16.7, 33.3 or 50 ms).
3. Not due yet: sleeps 5 ms if more than 6.7 ms are left, 1 to 4 ms nearer the end, not at all in the last 3.3 ms, and returns.
4. Due: keeps only the remainder `acc % period` (whole periods that were missed are **not** caught up), runs `app_step()` **mode + 1 times**, then `app_render()` once.

So the logic runs 60 steps a second at every setting, drawn at 60, 30 or 20 frames; a machine that cannot keep up plays slower. `app_step()` (`0x466030`, `app.c`) is one tick:

1. `input_poll()` (`0x465850`): pads and keyboard into the buttons.
2. `scene_update()` (`0x459170`): the game.
3. `audio_update()` (`0x47b790`): sound requests and music.

`app_render()` (`0x466040`) is `frame_draw()`, if there is a device. The word at `0x9e6f684` is a stop switch for steps *and* drawing (0 run, 1 stopped, 2 one more round, then
1); nothing in the exe sets it.

## One tick: `scene_update()`

`scene.c`, in this order:

| # | what | note |
|---|---|---|
| 1 | play time of the save slot + 1 | every scene but the title; also while loading and in the pause menu |
| 2 | `font_stats()` (`0x4664c0`) | ages the glyph cache by a tick |
| 3 | **if a scene or map loader runs** (`0x9dc0fdc`): `scene_timers()`, return | nothing else happens; the input edges are not made either |
| 4 | button edges and autorepeat from the held bits | [system.md](system.md#input) |
| 5 | an editor for the save's flags | debugging; nothing sets its switch `0x9dc0fcc` |
| 6 | `movie_poll()`: a movie plays: button `0x10` ends it; return | |
| 7 | button `0x100` (not on the title): `pause_request()` | opens or closes the pause menu; refused in the crawl, the staff roll, events, fades and cross-fades, while she fishes (her states 12..18) or has fallen, and in a new game's first 800 ticks on a map |
| 8 | a map restart the pause menu asked for (`0x9dc102c`) | on the second tick: a warp to the same map |
| 9 | pause counter at 3: scene becomes 9 (pause) or 2, its loader starts | the tick goes on |
| 10 | `font_debug_menu()` | debugging; does nothing (switch `0x9dc0fc8`) |
| 11 | back-to-title request (`0x9dc1028`): waits for the fade, return | nothing sets it |
| 12 | **warp request** (`0x9dc0fec`): until the fade has closed only `fade_tick()`; then `g_map` changes, `loader_start_map()` and (unless told not to) `fade_open()`; return | the game stands still |
| 13 | the **scene handler** (below); while the pause counter is not 0 only `pause_menu_tick()`, and that only in scene 9 | so the game also stands still while the menu blurs in and out |
| 14 | `fade_tick()`, `scene_timers()`, the tick counter `0x9b273ac` + 1 | not reached by a tick that returned above |

### Scenes

The scene number is `g_scene` (`0x9b27284`). Most have a logic handler here, a draw call in `frame_draw()` and a loader in `loader_scene()`.

| scene | what | tick | draw | entered from |
|---|---|---|---|---|
| 0 | title (and events over it) | `title_menu_tick()` | `title_screen_draw()` | boot, pause menu, the end of the staff roll, the window's menu |
| 1 | the field: every playable map | `field_step()`, `bubble_tick()`, or a menu (below) | the field | title, world map, shop, ... |
| 2 | "Return to Town / Load Game / Title" menu | `over_tick()` | the pause path (`leave_menu_draw()`) | never: its flag `0x9dc101c` is set in `scene_left()`, whose one caller is `over_tick()` itself |
| 3 | staff roll | `staff_roll_tick()` | `staff_draw()` | the last fight's script (`showdown_tick()`), the title menu |
| 4, 7 | nothing (their loaders still load pictures) | | | never |
| 5 | an event script, then the title | `ending_tick()` | `event_draw()` | never |
| 6 | the shop | `shop_tick()` | `shop_draw()` | the town's script |
| 8 | world map | `worldmap_tick()` | `scene_8_draw()` | map scripts, pause menu, a continued save, a practice map done or lost |
| 9 | pause menu | `pause_menu_tick()` | `pause_menu_draw()` | the pause button, where `pause_request()` allows it |
| 10 | the text crawl (prologue) | `prologue_tick()` | `prologue_draw()` | the plains' script in a new game (map 1, tick 1); a second scenario's, which no menu starts |
| 11 | the priest's hints, at the church | `map_teller_tick()` | `map_teller_draw()` | the town's script |

While an event is running (`0x9b2728c`), scenes 0, 1 and 3 run `evt_tick()` in place of their own handler. The flag is 2 while the event loads (then `evt_tick()` does not run
yet) and 1 when it runs; `evt_tick()` returning nonzero ends it. In scenes 0 and 3 it is drawn as `event_draw()` over `staff_draw()`, or alone if its script has full-screen
pictures.

**What switches scenes:** the handler itself. The usual shape: `fade_close()`, wait for `fade_done()`, free the old scene's textures, write `g_scene` (and `g_map`),
`loader_start_scene()`, `fade_open()`. The fade is a state machine of its own (`fade.c`) that does not move while the loader runs, so the picture opens after the load. The crawl
hands back to the field without a loader: the map stayed in memory.

**The field's sub-states**, tested in this order; the first one that is not 0 runs in place of the field (2 = loading, 1 = running). Each first runs the reduced field tick
`field_tick()` (`0x440690`: `player_tail()`, `actors_tick()`, `objects_tick()`, `effects_tick()`, `field_kind_tick()`), so the world stays alive behind it; her own tick, the AI,
the shots and the map script stand still:

| flag | handler | what |
|---|---|---|
| `0x9b27290` | `shop_tick()` | shop opened over the field |
| `0x9b27294` | `exchange_tick()` | exchange list |
| `0x9b27298` | `shop_started()` → `map_teller_tick()` | the priest's screen over the field; nothing sets this flag |
| `0x9b2729c` | `dungeon_tick()` | the list at the forest's gate |
| `0x9b2728c` | `evt_tick()` | event |

The free field is `field_step()` (`0x440890`, `fieldstep.c`), then `bubble_tick()` (`0x4076a0`):

1. Four hold counters: while one runs, only its own small job (`scene_lift()`, `scene_arrival()`, `scene_map()`, `actors_animate()`), then step 6.
2. The "map cleared" and "she fell" sequences (either can change the scene); the map's clock `0x9b272b4`, unless one of them runs.
3. Slow motion (`0x9b27414`, ticks left): two ticks of three end here, effects included.
4. `map_tick()` (the map kind's script, a table by kind; only while her HP is above 0), `fall_check()`, `her_tick()`, `actors_run()` (not once the map is cleared),
   `shots_tick()`, `actors_clips()`, `objects_tick()`. In a dungeon run (`0x9b272b8`) this step is left out for a map's first 120 ticks.
5. The pickups, the number popups' timers.
6. `effects_tick()`, `field_kind_tick()` (boss endings), and debug rows, one of which draws a `rand()`: changing them changes every random number after.

## One frame: `frame_draw()`

`frame_draw()` (`0x45a180`, `framedraw.c`). If a movie plays, it returns at once. If the device is lost, it only tries to recover (below). Otherwise, in the order of the calls:

| # | call | when |
|---|---|---|
| 1 | render target / clear (see below) | |
| 2 | cull mode off; `BeginScene` | |
| 3 | **the scene** (table above); not drawn while a scene or map loader runs or the pause counter is 4..12 | |
| 4 | `pause_wash()` (`0x459960`): `pause_blur()` (the pause menu's background and the cross-fade), then the after-image | always; the field has already called it itself, so not twice |
| 5 | `pause_menu_draw()` or `leave_menu_draw()` | pause counter 4..12 and no scene loader running |
| 6 | `fade_over_draw()` (`0x459790`) | shows while a fade runs or stands closed |
| 7 | `loading_draw()` (`0x458cb0`) | shows while any loader runs |
| 8 | `player_rings_draw()` (`0x40ade0`): the magic circle, into a small texture | scene 1, while one is asked for |
| 9 | cull mode on; `dbg_draw()` (nothing sets its switch `0x9dc0fc8`); `counter_draw()` (frame rate, when `0x9b27628`, `dispfps`, is 0) | |
| 10 | unbind the texture; `EndScene`; **`Present`** | |

**The field** (scene 1, step 3) clears the target with the map's sky colour, then:

1. `camera_set()` (`0x4413c0`): `camera_tick()` (not while the pause counter or the fourth hold counter runs), view and projection, then `field_draw()`.
2. `hud_draw()` (`0x4079f0`).
3. `pause_wash()`.
4. Then, by sub-state:
   - a menu over the field: `item_box_draw()`, then `shop_draw()` / `exchange_draw()` / `map_teller_draw()` / `dungeon_drawn()`;
   - the free field: `speech_draw()`, `item_box_draw()` (neither while an event loads);
   - a running event: `event_draw()`. If its script has full-screen pictures, steps 1 to 3 are left out (and `pause_wash()` comes after `event_draw()`, as for other scenes).

**`field_draw()`** (`0x434000`, `fielddraw.c`): sky model, `sun_draw()`, fog and lights, `map_draw()`, `walkers_draw_0()` (map objects, first pass), `shadows_draw()`,
`walkers_draw_1()`, `actors_draw()` (the solid actors, 3D and 2D, the sisters, spirits, fish), `drops_draw()`, `map_draw_clear()` (see-through map parts), `flat_actors_draw()`
(see-through 2D actors), `water_draw()` (and the map objects' last two passes), `party_draw()` (the fairy's shine, see-through 3D actors), `effects_draw()` (shots too),
`flare_draw()`. More in [rendering.md](rendering.md).

**Drawing also advances things.** The camera (`camera_tick()`), the light's pulse, the water's picture frame and some HUD and effect counters step in the draw path: once a
*frame*, not once a tick, so with `fps` 1 or 2 they run at half or a third of the speed. A few places there also call `rand()` (the shaking camera, for one), so the random
numbers of the game depend on the frames drawn.

**Step 1, the target.** Three counters send the frame into a texture instead of the back buffer: the after-image `0x9dc1010` while it runs, the cross-fade `0x9dc100c` at 2, and
the pause counter `0x9dc1014` at 2 (the picture the pause menu blurs; off if `0x9b277b4`, `pfnouse`, is set). The texture is cleared to black. Else, while the pause counter is
3..12 nothing is cleared; otherwise the back buffer is, except in the field, which clears it itself in step 3 (or here to black while it loads). The counters step in ticks: with
`fps` 1 or 2 a frame can miss the 2.

**Lost device.** `Present` returning `D3DERR_DEVICELOST` sets `0x52a168` to 0. That frame and the later ones call `TestCooperativeLevel`; on "not reset" the game releases its
font, render targets, the field and every texture (`screen_release()`), calls `Reset` with the saved present parameters, remakes the fonts and shared textures and reloads the
scene's assets, on the main thread. The logic keeps running meanwhile.

After drawing (or trying to recover), `frame_draw()` counts frames and computes the frame rate.

## What lives how long

| reset | by | what |
|---|---|---|
| never by the game | `save_load()` reads it, the options write it | options and unlocks: the tail of the file block ([system.md](system.md#saving-and-loading)) |
| with its slot | `save_slot_fresh()` (`0x4647b0`): a slot deleted or never used | the live slot: play time, highest HP, money, items, story flags, best times. A fresh one has 30 HP and 500 coins |
| at a new game or a continue (tick 30 of leaving the title), when the world map or a menu made from it (the priest's, the forest's gate) opens, on being sent back to the town, on a restart from the pause menu | `slot_reset_437690()` (`0x437690`) | HP back to the highest, the held stones gone, equipment effects worked out again |
| when a place is chosen on the world map, at a new game or a continue | `map_state_reset()` (`0x437710`) | who was killed and what was found on which map (lists of pairs at `0x5dbc24` and `0x5ddc98`): until then a killed actor stays away when she walks back into a map. Also emptied by a restart and at each map of a dungeon run |
| at every map start | `map_start()` (`0x437740`, `mapstart.c`) | nearly all else of the field: her place and state, actors, shots, effects, pickups, map objects, the script's phase `0x9b27394` and clock `0x9b27398`. **Not** her HP and stones: they go from map to map |

`map_start()` runs on the loader thread after the files are loaded; it ends with the map kind's own set-up (`mapscripts.c`). Of a map only what goes into the slot's flags is
saved (chests, open ways, best times). A new game is just an empty slot chosen: map 1 (the plains), scene 1, and `0x9b2741c` = 1 until the town's first scenes are over.

## The big blocks of memory

The game allocates little. Almost all state is static arrays in the exe's data section (161 MB, 156 of them the collision meshes), at fixed addresses.

| address | stride × count | what | owner |
|---|---|---|---|
| `0x9c4e140` | `0xc820` bytes | `save.dat` in memory: 3 slots of 17068 bytes, then the options | `save.c` |
| `0x9c3c368` | 17068 × 3, `0xc820` bytes | the **live** slots the game plays on | `save.c`; every subsystem |
| `0x9c48b88` | 988 bytes | **the heroine** and her sister the fairy: position `0x9c48d90`, HP `0x9c48f44`, held stones `0x9c48dc4`; starts where the live slots end | `hertick.c` |
| `0x9c48f64` | 988 × 10 | the spirits her spells call up (models `xfile/syoukan/`: wind, stone, fire, aqua) | `hertick.c`, `helperfly.c` |
| `0x57fd30` | `0xb20` × 128 | **actors**: enemies and characters; kind +0x420, state +0x424 (0 free) | `actor.c`, `actorrun.c`, `ai.c` |
| `0x9cb0008` | 276 × 512 | **shots** | `shots.c`, `shottick.c` |
| `0x9d2e598` | 144 × 4096 | **effects**; kind +0x30 (0 free) | `effects.c`, `effecttick.c` |
| `0x9cd2808` | 128 × 512 | pickups: stones, coins, items | `fieldstep.c` |
| `0x9ce2808` | 484 × 8 | the fish in the water: a record holds a row number of `fish.txt` (`effecttick.c` calls them stones) | `effecttick.c`, `hertick.c` |
| `0x9ce3728` | 668 × 100 | **map objects**: chests, doors, barrels, plants | `mapobj.c` |
| `0x9c3be38` | 28 × 32 | number popups | `smallbits.c`, `huddraw.c` |
| `0x9c5af18` | 6968 × 50 (what fits before the next block; the game has 45, count at `0x9b273b0`) | **map records**, from `idx/stage.idx`; `0x9c5af10` points at the current one. The map *number* `g_map` (`0x9b272dc`) is the place in that file, the *kind* (+0x104) names the script | `tables.c` |
| `0x5e1490` | `0x2f8020` × 50 | **collision meshes** of the current map (count at `0x9aa1b70`; up to 10240 triangles of 152 bytes each, and a second copy) | `ground.c` |
| `0x9b27800` | 20568 × 55 | animation clips of the 2D characters (from each one's file name on; its picture's name lies 32 bytes before) | `tables.c`, `actor.c` |
| `0x5249f8` | 100 a kind | actor kind table (in the exe) | actors |
| `0x9e8bc70` | 596 × 128 | items, from `item.txt` | `tables.c` |
| `0x5109a8` | 820 × 100 | fish, from `fish.txt` | `tables.c` |
| `0x9e57130` | 256 × 300 | lines of `serif.txt` | `tables.c` |
| `0x9dc7478` | 12 a command | the parsed event script: handler, a, b | `event.c` |
| `0x9e69d30`, `0x9e0de98`, `0x9e55a48` | 752 × 20, × 6, × 4 | **3D model slots** | `xfile.c` |
| `0x9e0cf38` | pointers × 160 | every live texture record (16 bytes: texture, width, height, group) | `assets.c` |
| `0x9e4f1b8` | pointers × 100 | textures of the map's models | `assets.c` |
| `0x9e6e038`, `0x9e6d824` | 28 × 200, pointers × 200 | glyph cache and its textures | `glyph.c` |
| `0x539d88` | 32-byte vertices, count at `0x57c98c` | the 2D quad batch | `quads.c` |
| `0x9e6d7f8` | 10 × 2 | button records of two players | `inputpoll.c`, `scene.c` |
| `0x9e9f018`, `0x9e9eb94` | 27, 289 pointers | music and sound-effect segments | `soundstart.c`, `audio.c` |
| `0x9dbf1b0` | 80 × 60 | debug text grid (written every tick, never drawn) | `pacer.c` |

## How to read the source

- **One module** is a `.c` file in `src/` with a `.h` of the same name. A function of the original has a comment with its address, `FUN_00xxxxxx`; a
  `static` one without is, as a rule, a piece of the next such function, split off for reading. A bare `0x4xxxxx` is a callee by address.
- **Gates.** `gc0(site, callee)`, `gc1(site, callee, a0)` ... `gct3`, `gcf1` (`gate.h`) mean "call the function at `callee`"; `site` is the address of the call instruction in the
  original. `gct*` passes `this` (thiscall), `gcf1` returns a float, `gcn` takes an array. The test harness binds each site to the port's function, so most callees are ported C:
  search `src/` for the callee's address to find it. Older modules have their own table of calls (`g_scene_calls`, `g_loader_calls`, `g_audio_calls`, `g_pacer_calls`,
  `g_app_calls`): same idea. Host builds bind them to nothing.
- **Callees you will meet everywhere:**

| address | function | address | function |
|---|---|---|---|
| `0x47b710` | `se_request_thunk()` play a sound | `0x405980` | `quad_add()` |
| `0x405e00` | `quad_flush()` | `0x466d00` | `text_draw()` |
| `0x457d20` | `dbg_text_put()` | `0x458680` / `0x458790` | `fade_close()` / `fade_open()` |
| `0x458830` | `fade_done()` | `0x458b10` | `loader_start_scene()` |
| `0x458c70` | `map_warp_458c70()` change map | `0x447400` | `evt_start_447400()` start an event |
| `0x443b50` | `effect_spawn()` | `0x45e2e0` | `read_asset()` load a texture |
| `0x42ebd0` | `ground_at()` | `0x42f110` | `wall_ray()` |
| `0x4c238f` | `sprintf` | `0x4c2341`, `0x4c21c5`, `0x4c216f` | `fopen`, `fread`, `fclose` |
| `0x4c22ad` | `crt_malloc()` | `0x4c2140` | `crt_free()` |
| `0x4806e0` | `mat_mul()` | `0x481733` | `mat_perspective()` |

- **Raw memory.** `I(a)`, `W(a)`, `F(a)`, `B(a)` are "the int / dword / float / byte at address `a`". Each file `#define`s names over them. The layouts are the original's.
- **`RETAIL_GLOBAL`, `RETAIL_STATIC`** (`retail_data.h`): `RETAIL_STATIC(0x9b27398, int32_t, s_stage_t, );` declares a variable that *is* the memory at that address. In a host
  build it is an ordinary variable with the initialiser. The same address may have a different name in another file.
- **Floating point** (`x87.h`): the original is MSVC 6 x87 code. `long double` marks a value the original keeps in a register; a store to `float` rounds; `x87_fsin()`, `x87_fcos()`,
  `x87_fsqrt()` are the instructions, not the C library. Keep the types when you change code.
- **COM** (`com.h`): Direct3D, DirectInput and DirectMusic are called by vtable byte offset: `COM_FN(com_fn3, dev, 0xc8)(dev, state, value)` is `SetRenderState`. On the device:
  `0x3c` Present, `0x88` BeginScene, `0x8c` EndScene, `0x90` Clear, `0x94` SetTransform, `0xc8` SetRenderState, `0xf4` SetTexture, `0xfc` SetTextureStageState, `0x120`
  DrawPrimitiveUP, `0x130` SetVertexShader. The device pointer is at `0x9e6f69c`.
- **OS calls** go through `g_sys` (`sysapi.h`: time, sleep, threads, message boxes, fonts, reading the ini) so that a test harness can replace them, or, where the system may call
  the game back (`window.c`, `soundstart.c`, `hostbits.c`), through a gate on the exe's import table: `SYS(site, 0x4d11c4, ..)`.
- **The 2D screen is 640 × 480.** `quad_add()` scales by the real width / 640.

## Every source file

`boot and loop` (this file and [system.md](system.md))

| file | subject |
|---|---|
| `boot.c` | what WinMain calls once before the first frame |
| `window.c` | WinMain, window and menu, device, input devices, shutdown |
| `statics.c` | C++ static objects built before WinMain |
| `app.c` | one logic step |
| `pacer.c` | the frame pacer |
| `scene.c` | the per-tick scene update, pause counter |
| `framedraw.c` | one frame's drawing, lost device |

[system.md](system.md)

| file | subject |
|---|---|
| `inputpoll.c` | pads and keyboard to buttons; more loader threads; fonts, camera-path files |
| `audio.c` | music choice, fades, sound effects |
| `soundstart.c` | DirectMusic setup and teardown |
| `movie.c` | polling the DirectShow player |
| `hostbits.c` | movie start, D3DX text, about box, glyph-file maker |
| `loader.c` | scene, map and event loader threads; the lists of killed and found |
| `save.c` | `save.dat` |
| `archive.c` | the packed archive, its two decompressors |
| `assets.c` | texture records and each scene's asset lists |
| `tables.c` | the text tables read at start |
| `rng.c` | random floats |
| `gate.c` | host-build stub of the call gate |
| `sysapi.c` | OS calls bound to Windows |
| `dbgdraw.c` | the debug text overlay |
| `crt.c` | `rand()` |
| `crt_init.c` | C runtime start-up |
| `crt_start.c` | the exe's entry, `exit` and what runs at it, the runtime's error box, the exception filter |
| `crt_end.c` | what `exit` does to the files still open; printf into a text of limited size; scanf's float and double |
| `imports.c` | the linker's jumps to the three system functions that make Direct3D, DirectInput and the X file reader |
| `crt_text.c`, `crt_locale.c` | character types, case and wide characters through Windows; `setlocale` and the names of locales |
| `crt_heap.c` | MSVC 6's small-block heap |
| `crt_stdio.c` | C files |
| `crt_fmt.c` | printf and scanf |
| `crt_num.c` | number conversion and rounding |
| `crt_pure.c` | strings, characters, sorting, time arithmetic |

[actors.md](actors.md)

| file | subject |
|---|---|
| `actor.c` | animation, spawning, movement, death, drops |
| `actorrun.c` | the tick of the 128 actors |
| `actorspawn.c` | a map's actor list, followers' paths |
| `ai.c` | the AI of each actor kind |
| `ailord.c` | the AI of the first round's lord |
| `airare.c` | five rarely met AIs |
| `boss.c` | what happens when a boss is beaten; shake and cross-fade requests |

[heroine.md](heroine.md)

| file | subject |
|---|---|
| `hertick.c` | her tick: input, actions, stones, the fairy |
| `herwalk.c` | carrying out her step: bodies, ledges, walls |
| `herstep.c` | where she may go, what she aims at |
| `helperfly.c` | how the four kinds of spirit fly and strike; a fish put into the water |
| `spellcast.c` | setting off a spell |
| `fieldcam.c` | the camera |

[combat.md](combat.md)

| file | subject |
|---|---|
| `shots.c` | the shot records, spawning enemy shots |
| `shotspawn.c` | spells leaving her hand |
| `shottick.c` | the tick of shots and blows |
| `hits.c` | what a shot or blow meets |
| `fieldhp.c` | damage, healing, growth, numbers, the item bag |
| `effects.c` | the effect records, spawning |
| `effecttick.c` | the tick of the effects and of the fish |

[maps.md](maps.md)

| file | subject |
|---|---|
| `mapload.c` | a map's meshes, pictures, characters |
| `mapstart.c` | resetting the field and starting a map |
| `mapscripts.c` | set-up of each map kind |
| `ground.c` | collision meshes: floor and wall queries |
| `mapobj.c` | doors, lifts, gates |
| `maplists.c` | the list over the world map: stages, times, hints |
| `worldmap.c` | the world map |
| `field.c` | small pieces of the field tick, warps, equipment effects |
| `fieldstep.c` | the field's tick, pickups |
| `fieldsys.c` | small parts of that tick, the map script table |
| `fieldbits.c` | one-line setters |
| `fieldparts.c` | lessons, chests, hidden notices, struck actors |
| `fieldsmall.c` | small field things |
| `town.c` | the town's script |
| `plains.c` | the plains' script |
| `meadow.c` | the first map's lessons |
| `ruins.c` | the first ruin's rooms |
| `caverns.c` | rooms of the later ruins and the palace, the bosses' stages, the last fight |
| `rooms.c` | tick scripts of fourteen more maps (kinds 4 to 46) |
| `lastmaps.c` | the Familiar Forest's scripts, the Survival Dungeon's merchant and end |

[events.md](events.md)

| file | subject |
|---|---|
| `event.c` | the event script parser and interpreter |
| `eventdraw.c` | an event's pictures and words |
| `crawl.c` | drawing the text crawl |
| `ending.c` | the staff roll |

[ui.md](ui.md)

| file | subject |
|---|---|
| `title.c` | title helpers, prologue tick, menu hand, yes/no box |
| `titlemenu.c` | the title menu |
| `titledraw.c` | the title screen's drawing |
| `menu.c` | pause menu logic, item lists, shop stock |
| `pausedraw.c` | pause menu drawing |
| `pausepages.c` | pause menu pages |
| `lastmenus.c` | exchange, the forest gate's list, the leave menu, the fishing line's throw |
| `shoptick.c` | the shop's logic |
| `shopdraw.c` | the shop's drawing |
| `shops.c` | window frame, the exchange's and the priest's screens |
| `teller.c` | equipment box, the priest's tick |
| `screens.c` | fade over the frame, frame counter, world map picture, three pause pages' input, release of all textures |
| `huddraw.c` | the HUD |
| `overlay.c` | loading sign, item notice, speech bubble, staff roll picture, shared textures |
| `font.c` | the Windows fonts |
| `glyph.c` | the glyph cache |
| `text.c` | drawing strings from glyphs |
| `quads.c` | the 2D quad batch |

[rendering.md](rendering.md)

| file | subject |
|---|---|
| `fielddraw.c` | the field frame: states, lights, map meshes, pass order |
| `fieldpass.c` | party, actors, objects passes |
| `actorpass.c` | the lit actor pass |
| `actordraw.c` | one actor's model; what the camera sees |
| `effectdraw.c` | effects and shots drawn from quads |
| `effectpass.c` | one-quad drops, shots, effects |
| `effectquads.c` | the effects' shapes |
| `shadows.c` | round shadows |
| `sundraw.c` | sun, flare, screen projection |
| `pauseblur.c` | pause blur and cross-fade |
| `fade.c` | the screen fade's state |
| `posing.c` | posing an animated model |
| `skinning.c` | keyframes, skinned meshes |
| `skinforms.c` | making a skinned mesh in each of its forms; drawing it without the vertex shader; a movie's end |
| `xfile.c` | loading `.x` models |
| `d3dxmath.c` | D3DX8's matrix and vector functions |
| `d3dx_core.c` | D3DX8's base: vertex formats and their conversion, buffers, bounding sphere, the questions to the processor |
| `d3dx_asmin.c` | D3DX8's shader assembler, the half that reads: D3DXAssembleShader, the lexer, the opcode words, the parser, the errors ([rendering.md](rendering.md#writing-a-shader-text)) |
| `d3dx_asmout.c` | D3DX8's shader assembler, the half that writes: what each rule of its grammar puts into the shader |
| `d3dx_mesh.c` | D3DX8's mesh object: its buffers, locks, drawing a subset, copies in another vertex format |
| `d3dx_texture.c` | D3DX8's textures: from a picture file in memory to a texture with its smaller copies, one surface filled from memory or from another, the choice of a format the card has ([images-fonts.md](../formats/images-fonts.md#what-d3dx-makes-of-a-picture)) |
| `d3dx_adjacency.c` | D3DX8's finding which faces of a mesh are neighbours: vertices at one position made one, and each edge matched with the one running the other way, of several the one whose face lies flattest to it |
| `d3dx_vcache.c` | D3DX8's reordering of a mesh's faces for the graphics card's vertex cache |
| `d3dx_blt.c` | D3DX8's copying of one picture into another: plain copy, format change, nearest pixel, halving (with its MMX filter), and the choice between these and the scalings |
| `d3dx_optimize.c` | D3DX8's mesh optimisation: unused faces out, faces grouped by material with their table, shared vertices split, vertices renumbered, into a new mesh or in place |
| `d3dx_codec.c` | D3DX8's pixel formats: a row of pixels to floats and back, the transparent colour, dithering |
| `d3dx_filter.c` | D3DX8's scaling of pictures: box with depth, linear, triangle (the one that resamples a picture to another size) |
| `d3dx_image.c` | D3DX8's picture file readers (BMP, TGA, PPM, DDS, DIB, the start of PNG) and the loader that tries them in turn |
| `d3dx_jpeg.c` | D3DX8's JPEG reader as far as a picture that is none takes it: the game's BMP and TGA files are offered to it and refused |
| `d3dx_xtop.c` | D3DX8's loading of a model: the whole X file through the system's `d3dxof.dll`, the walk over its frames (matrices, several meshes joined into one), materials and names into one buffer, the skin mesh of one mesh object ([models.md](../formats/models.md#what-d3dxloadmeshfromx-makes-of-a-file-srcd3dx_xtopc)) |
| `d3dx_xbuild.c` | D3DX8's last step of loading a model: faces, vertices and corners as read from an X file into a mesh (vertices copied where corners disagree, face normals, the buffers, which faces touch) |
| `d3dx_skin.c` | D3DX8's skin mesh: the bones' vertices and weights into a table per vertex, and the mesh the game draws its animated models from: faces dealt into groups of bones that fit the shader's palette, four weights and bone numbers a vertex ([rendering.md](rendering.md#what-d3dx-makes-of-a-models-weights)) |
| `d3dx_sprite.c` | D3DX8's sprite object, what the game's text is drawn with: its two state blocks, textured quads through a matrix |
| `d3dx_font.c` | D3DX8's font object, the second text mode's: Windows draws a line into a bitmap, small textures carry it to the screen ([ui.md](ui.md#how-the-windows-font-draws)) |
| `d3dx_xread.c` | D3DX8's reading of one mesh of an X file: its templates into the vertex, face and corner lists, materials, bone names and matrices ([models.md](../formats/models.md#what-d3dx-reads-of-a-mesh)) |
| `smallbits.c` | quad flush, render states, render target, popups and other small shared parts |

## Not in `src/`

The game's own code is ported but for the clock `0x465f30` (unported) and compiler leftovers. Most of the libraries linked into the exe are not: D3DX8's
textures, fonts, models and shaders, libpng, zlib and others (see the project's README). The port runs inside the test harness; there is no stand-alone game yet. Findings from
the reverse engineering, older than the port: [../findings/](../findings/).
