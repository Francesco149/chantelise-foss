# The engine: a map

How Chantelise (`chantelise.exe`, v1.16) works, read from the C port in `src/`. Start here, then go to the document of the subsystem.

| document | subject |
|---|---|
| this file | boot, threads, the frame, scenes, memory, how to read the source, every source file |
| [system.md](system.md) | window, device, input, sound and music, clock, settings, saving, loader thread, memory |
| [actors.md](actors.md) | the actor record and its life: spawn, run, ground, AI, bosses, death and drops |
| [heroine.md](heroine.md) | the heroine and the fairy: movement, camera, weapon, magic, damage, growth |
| [combat.md](combat.md) | shots, hits, damage, effects as game objects |
| [maps.md](maps.md) | places: loading, collision, objects, map scripts, exits, chests, the world map |
| [events.md](events.md) | event scripts, dialogue, the crawl, the ending |
| [ui.md](ui.md) | title, pause, shops, HUD, text and glyphs |
| [rendering.md](rendering.md) | draw passes, models and skinning, shadows, effects, sun, blur, fade |

File formats are in [../formats/](../formats/).

**What is certain.** The order of calls, the addresses, sizes and numbers come from the ported code, which is compared with the original. What a thing *is* (a name) is often our
reading; where it matters it is marked *(name is a guess)*. "Her" means the heroine. Times are in **ticks**, one logic step, 60 a second.

## From the exe's entry to the first frame

The exe starts in the Microsoft C runtime's entry at 0x4c2ec9 (library). It sets up the heap, files, command line and environment (`crt_heap.c`, `crt_init.c`), runs the static
constructors, then calls WinMain. The constructors are `statics_init()` (`0x4c2ceb`): the empty texture records and model slots that exist as C++ objects, each registered with `atexit`.

WinMain is `win_main()` (`0x4662a0`, `window.c`). In order:

| # | call | what it does |
|---|---|---|
| 1 | Windows `timeGetDevCaps`, `timeBeginPeriod` | finer timer |
| 2 | `world_reset()` (`0x457c40`) | first globals, the queued quads, the title's camera |
| 3 | `rng_seed()` (`0x45d530`) | seeds `rand()` with `time()` |
| 4 | (path) | builds the path of `chante.ini` beside the exe |
| 5 | `settings_load()` (`0x4643f0`) | reads `chante.ini` |
| 6 | `window_make()` (`0x464a40`) | registers the class, creates the window |
| 7 | `device_make()` (`0x464c90`) | Direct3D 8 and its device; on failure a message box and exit |
| 8 | (inline) | sets the x87 precision to 53 bits (the device left it at 24) |
| 9 | `samples_reset()` (`0x457d00`) | clears the debug text grid (the function's name is wrong) |
| 10 | `input_make()` (`0x464fd0`) | DirectInput keyboard and up to 4 pads |
| 11 | `slots_reset()` (`0x466470`), `model_slots_init()` (`0x431280`) | glyph cache; the 3D model slots |
| 12 | `storage_open()` (`0x42fd70`) | the archive's indices |
| 13 | `glyph_files()` (`0x466670`) | only if `0x9e6f6e0` is set; no writer of it is known (a font-making tool) |
| 14 | `font_files_load()` (`0x466590`) | `fontdata.bin`, `fontidx.bin` |
| 15 | `tables_load()` (`0x4619a0`) | the text tables: maps, items, fish, clips, lines |
| 16 | `sound_make()` (`0x47b2d0`) | DirectMusic, the music and every sound effect |
| 17 | `shared_textures_load()` (`0x45f650`) | textures every scene uses |
| 18 | `save_load()` (`0x4648b0`) | `save.dat`, or a blank one |
| 19 | `load_title_assets()` (`0x45f950`), `title_menu_init()` (`0x47c4f0`) | the title scene |

Then the message loop. On the way out: `settings_save()`, `all_drop()` (`0x465330`: textures, device, input, sound). `save.dat` is not written at exit.

## Threads

The game logic and all drawing run on the main thread. Other threads only load files, so that the screen keeps moving: each is started with `CreateThread`, loads one set of assets,
closes its own handle and clears a flag (`loader.c`, `inputpoll.c`). The device is created multithreaded for this.

| started by | thread body | loads | the game meanwhile |
|---|---|---|---|
| `loader_start_scene()` | `loader_scene()` (`0x458880`) | the assets of the scene in `0x9b27284` | only `scene_timers()` |
| `loader_start_map()` | `loader_map()` (`0x458960`) | a map | only `scene_timers()` |
| `loader_start_event()` | `loader_event()` (`0x4589b0`) | an event script and its pictures | the field goes on in its reduced tick |
| `loader_start_shop()`, `loader_start_exchange()`, `loader_start_dungeon()` | `loader_shop()`, `loader_exchange()`, `loader_dungeon()` | those menus | the field goes on in its reduced tick |

Flags and details: [system.md](system.md#the-loader-threads).

## The main loop and the pacer

```
for (;;) {
    if (a window message waits)   PeekMessage, GetMessage, Translate, Dispatch    (WM_QUIT leaves)
    else if (window not an icon)  pacer_tick()
    else                          WaitMessage()
}
```

`pacer_tick()` (`0x4661a0`, `pacer.c`) is called as often as the loop turns:

1. Takes the `fps` setting (`g_pace_mode`, 0..2) and reads the clock in ms (`0x465f30` (unported): `QueryPerformanceCounter`, else `timeGetTime`).
2. Adds three times the elapsed ms to an accumulator. The period is 50, 100 or 150 of these units (16.7, 33.3 or 50 ms).
3. Not due yet: sleeps 5 ms if more than about 7 ms are left, less near the end, not at all in the last 3.3 ms, and returns.
4. Due: keeps only the remainder `acc % period` (a late frame is **not** caught up), runs `app_step()` **mode + 1 times**, then `app_render()` once.

So the logic always runs 60 steps a second (when the machine keeps up), drawn at 60, 30 or 20 frames. `app_step()` (`0x466030`, `app.c`) is one tick:

1. `input_poll()` (`0x465850`): pads and keyboard into the buttons.
2. `scene_update()` (`0x459170`): the game.
3. `audio_update()` (`0x47b790`): sound requests and music.

`app_render()` (`0x466040`) is `frame_draw()`. The word at `0x9e6f684` can stop the steps while drawing goes on; no code is known to set it.

## One tick: `scene_update()`

`scene.c`, in this order:

| # | what | note |
|---|---|---|
| 1 | play time of the save slot + 1 | every scene but the title |
| 2 | `font_stats()` (`0x4664c0`) | ages the glyph cache |
| 3 | **if a scene or map loader runs** (`0x9dc0fdc`): `scene_timers()`, return | nothing else happens |
| 4 | button edges and autorepeat from the held bits | [system.md](system.md#input) |
| 5 | debug flag editor | its switch `0x9dc0fcc` has no writer |
| 6 | `movie_poll()`: a movie plays: button `0x10` ends it; return | |
| 7 | button `0x100` (not on the title): `pause_request()` | opens or closes the pause menu; refused in the crawl, staff roll, events, fades and some states of hers |
| 8 | a pending map restart (`0x9dc102c`) | |
| 9 | pause counter reached 3: scene becomes 9 (pause) or 2, its loader starts | |
| 10 | `font_debug_menu()` | |
| 11 | back-to-title request (`0x9dc1028`): waits for the fade, return | no writer known besides the clear |
| 12 | **warp request** (`0x9dc0fec`): waits for the fade to close, then `loader_start_map()` and (unless told not to) `fade_open()`; return | the game stands still |
| 13 | the **scene handler** (below); while the pause counter runs, only the pause menu instead | |
| 14 | `fade_tick()`, `scene_timers()`, the tick counter `0x9b273ac` + 1 | |

### Scenes

The scene number is `g_scene` (`0x9b27284`). Each has a logic handler here, a draw call in `frame_draw()` and a loader in `loader_scene()`.

| scene | what | tick | draw | entered from |
|---|---|---|---|---|
| 0 | title (and events over it) | `title_menu_tick()` | `title_screen_draw()` | boot, pause menu, ending |
| 1 | the field: every playable map | `field_step()`, `bubble_tick()`, or a menu (below) | the field | title, world map, shop, ... |
| 2 | "Return to Town / Load Game / Title" menu | `over_tick()` | the pause path (`leave_menu_draw()`) | only through `scene_left()`, whose one caller is `over_tick()` itself: probably unreachable |
| 3 | staff roll | `staff_roll_tick()` | `staff_draw()` | the last map's script, the title menu |
| 4, 7 | nothing | | | no writer known |
| 5 | an event script, then the title | `ending_tick()` | `event_draw()` | no writer known |
| 6 | the shop | `shop_tick()` | `shop_draw()` | the town's script |
| 8 | world map | `worldmap_tick()` | `scene_8_draw()` | map scripts, pause menu, a continued save |
| 9 | pause menu | `pause_menu_tick()` | `pause_menu_draw()` | the pause button, where `pause_request()` allows it |
| 10 | the text crawl (prologue) | `prologue_tick()` | `prologue_draw()` | the first map's script, a second scenario's |
| 11 | fortune teller's screen | `map_teller_tick()` | `map_teller_draw()` | the town's script |

While an event is running (`0x9b2728c`), scenes 0, 1 and 3 run `evt_tick()` in place of their own handler. The flag is 2 while the event loads and 1 when it runs; `evt_tick()` returning nonzero ends it.

**What switches scenes:** a handler writes `g_scene`, calls `fade_close()` or `fade_open()` (the fade is a state machine of its own, `fade.c`) and starts `loader_start_scene()`. The usual shape is: close the
fade, wait for `fade_done()`, change, load, open.

**The field's sub-states**, tested in this order; the first one set runs in place of the field. Each first runs the reduced field tick `field_tick()` (`0x440690`: `player_tail()`,
`actors_tick()`, `objects_tick()`, `effects_tick()`, `field_kind_tick()`), so the world stays alive behind it:

| flag | handler | what |
|---|---|---|
| `0x9b27290` | `shop_tick()` | shop opened over the field |
| `0x9b27294` | `exchange_tick()` | exchange list |
| `0x9b27298` | `shop_started()` → `map_teller_tick()` | max-HP grid; no code is known to set this flag |
| `0x9b2729c` | `dungeon_tick()` | the dungeon gate's menu |
| `0x9b2728c` | `evt_tick()` | event |

The free field is `field_step()` (`0x440890`, `fieldstep.c`), then `bubble_tick()` (`0x4076a0`):

1. Four hold counters: while one runs, only its own small job (`scene_lift()`, `scene_arrival()`, `scene_map()`, `actors_animate()`), then step 6.
2. The "map cleared" and "she fell" sequences; the map's clock.
3. Slow motion (`0x9b27414`): two ticks of three are dropped entirely.
4. `map_tick()` (the map kind's script, a table by kind; only while her HP is above 0), `fall_check()`, `her_tick()`, `actors_run()` (not once the map is cleared), `shots_tick()`, `actors_clips()`,
   `objects_tick()`. In a dungeon run (`0x9b272b8`) this step is left out for the first 120 ticks.
5. The pickups, the number popups' timers.
6. `effects_tick()`, `field_kind_tick()` (boss endings), and debug rows that draw one `rand()` each tick.

## One frame: `frame_draw()`

`frame_draw()` (`0x45a180`, `framedraw.c`). If a movie plays, it returns at once. If the device was lost, it only tries to recover (below). Otherwise, in the order of the calls:

| # | call | when |
|---|---|---|
| 1 | render target / clear (see below) | |
| 2 | cull mode off; `BeginScene` | |
| 3 | **the scene** (table above); not drawn while a scene or map loader runs or the pause menu is up | |
| 4 | `pause_wash()` (`0x459960`): `pause_blur()`, then the after-image effect | after any scene; the field calls it itself |
| 5 | `pause_menu_draw()` or `leave_menu_draw()` | pause counter 4..12 |
| 6 | `fade_over_draw()` (`0x459790`) | while a fade runs |
| 7 | `loading_draw()` (`0x458cb0`) | while a loader runs |
| 8 | `player_rings_draw()` (`0x40ade0`) | scene 1 |
| 9 | cull mode on; `dbg_draw()` (its switch `0x9dc0fc8` has no writer); `counter_draw()` (frame rate, when `0x9b27628` is 0) | |
| 10 | unbind the texture; `EndScene`; **`Present`** | |

**The field** (scene 1, step 3) is:

1. `camera_set()` (`0x4413c0`): `camera_tick()` (unless paused), view and projection, then `field_draw()`.
2. `hud_draw()` (`0x4079f0`).
3. `pause_wash()`.
4. Then, by sub-state:
   - a menu over the field: `item_box_draw()`, then `shop_draw()` / `exchange_draw()` / `map_teller_draw()` / `dungeon_drawn()`;
   - the free field: `speech_draw()`, `item_box_draw()`;
   - a running event: `event_draw()`. If its script has full-screen pictures, steps 1 to 3 are left out (and `pause_wash()` comes after `event_draw()`, as for other scenes).

**`field_draw()`** (`0x434000`, `fielddraw.c`): sky model, `sun_draw()`, fog and lights, `map_draw()`, `walkers_draw_0()` (map objects, first pass), `shadows_draw()`, `walkers_draw_1()`,
`actors_draw()`, `drops_draw()`, `map_draw_clear()` (see-through map parts), `flat_actors_draw()`, `water_draw()`, `party_draw()`, `effects_draw()`, `flare_draw()`.
More in [rendering.md](rendering.md).

**Drawing also advances things.** The camera (`camera_tick()`), the light's pulse, the water's picture frame and some HUD and effect counters step in the draw path: once a *frame*, not once a tick.

**Step 1, the target.** Three counters send the frame into a texture instead of the back buffer: the after-image `0x9dc1010`, the cross-fade `0x9dc100c` at 2, and the pause counter at 2
(the picture the pause menu blurs; off if `0x9b277b4` is set). While the pause counter is 3..12 nothing is cleared. Otherwise the back buffer is cleared outside the field (and behind a loader);
inside the field, the scene step clears it with the map's sky colour.

**Lost device.** `Present` returning `D3DERR_DEVICELOST` sets `0x52a168` to 0. Later frames call `TestCooperativeLevel`; on "not reset" the game releases its default-pool objects (`screen_release()`),
calls `Reset` with the saved present parameters, remakes the fonts and shared textures and reloads the scene's textures.

After drawing, `frame_draw()` counts frames and computes the frame rate.

## The big blocks of memory

The game allocates little. Almost all state is static arrays in the exe's data section (about 161 MB, mostly the collision meshes), at fixed addresses.

| address | stride × count | what | owner |
|---|---|---|---|
| `0x9c4e140` | `0xc820` bytes | `save.dat` in memory: 3 slots of 17068 bytes, then the options | `save.c` |
| `0x9c3c368` | 17068 × 3, `0xc820` bytes | the **live** slots the game plays on | `save.c`; every subsystem |
| `0x9c48b88` | 988 bytes | **the heroine** and the fairy: position `0x9c48d90`, HP `0x9c48f44`, held stones `0x9c48dc4`; starts where the live slots end | `hertick.c` |
| `0x9c48f64` | 988 × 10 | her helpers: spells that fly on their own (name is a guess) | `hertick.c`, `helperfly.c` |
| `0x57fd30` | `0xb20` × 128 | **actors**: enemies and characters | `actor.c`, `actorrun.c`, `ai.c` |
| `0x9cb0008` | 276 × 512 | **shots** | `shots.c`, `shottick.c` |
| `0x9d2e5c8` | 144 × 4096 | **effects** | `effects.c`, `effecttick.c` |
| `0x9cd2808` | 128 × 512 | pickups: stones, coins | `fieldstep.c` |
| `0x9ce2808` | 484 × 8 | the fish in the water (name is a guess; `effecttick.c` calls them lying stones) | `effecttick.c`, `hertick.c` |
| `0x9ce3728` | 668 × 100 | **map objects**: doors, lifts, gates | `mapobj.c` |
| `0x9c3be38` | 28 × 32 | number popups | `smallbits.c`, `huddraw.c` |
| `0x9c5af18` | 6968 × 50 (what fits before the next block) | **map records**, from `idx/stage.idx`; kind at +0x104; `0x9c5af10` points at the current one; map number `g_map` (`0x9b272dc`) | `tables.c` |
| `0x5e1490` | `0x2f8020` × 50 | **collision meshes** (up to 20480 triangles of 152 bytes each) | `ground.c` |
| `0x9b27800` | 20568 × 55 | animation clips of the 2D characters | `tables.c`, `actor.c` |
| `0x5249f8` | 100 a kind | actor kind table (in the exe) | actors |
| `0x9e8bc78` | 596 × 128 | items, from `item.txt` | `tables.c` |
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
| `0x9dbf1b0` | 80 × 60 | debug text grid (written every tick, normally never drawn) | `pacer.c` |

## How to read the source

- **One module** is a `.c` file in `src/` with a `.h` of the same name. Every function has a comment with the original's address, `FUN_00xxxxxx`. A bare `0x4xxxxx` is a callee by address.
- **Gates.** `gc0(site, callee)`, `gc1(site, callee, a0)` ... `gct3`, `gcf1` (`gate.h`) mean "call the function at `callee`"; `site` is the address of the call instruction in the
  original. `gct*` passes `this` (thiscall), `gcf1` returns a float. The test harness binds each site to the port's function, so most callees are ported C: search `src/` for the callee's
  address to find it. Older modules have their own table of calls (`g_scene_calls`, `g_loader_calls`, `g_audio_calls`, `g_pacer_calls`, `g_app_calls`): same idea. Host builds bind them to nothing.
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
- **`RETAIL_GLOBAL`, `RETAIL_STATIC`** (`retail_data.h`): `RETAIL_STATIC(0x9b27398, int32_t, s_stage_t, );` declares a variable that *is* the memory at that address. In a host build it is
  an ordinary variable with the initialiser. The same address may have a different name in another file.
- **Floating point** (`x87.h`): the original is MSVC 6 x87 code. `long double` marks a value the original keeps in a register; a store to `float` rounds; `x87_fsin()`, `x87_fcos()`,
  `x87_fsqrt()` are the instructions, not the C library. Keep the types when you change code.
- **COM** (`com.h`): Direct3D, DirectInput and DirectMusic are called by vtable byte offset: `COM_FN(com_fn3, dev, 0xc8)(dev, state, value)` is `SetRenderState`. On the device:
  `0x3c` Present, `0x88` BeginScene, `0x8c` EndScene, `0x90` Clear, `0x94` SetTransform, `0xc8` SetRenderState, `0xf4` SetTexture, `0xfc` SetTextureStageState, `0x120` DrawPrimitiveUP,
  `0x130` SetVertexShader. The device pointer is at `0x9e6f69c`.
- **`sysapi.h`**: OS calls (time, sleep, threads, message boxes, fonts, reading the ini) go through `g_sys`, so a test harness can replace them.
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
| `loader.c` | scene, map and event loader threads |
| `save.c` | `save.dat` |
| `archive.c` | the packed archive, its two decompressors |
| `assets.c` | texture records and each scene's asset lists |
| `tables.c` | the text tables read at start |
| `rng.c` | random floats |
| `gate.c` | host-build stub of the call gate |
| `sysapi.c` | OS calls bound to Windows |
| `dbgdraw.c` | the debug text overlay |
| `crt.c` | small C library functions |
| `crt_init.c` | C runtime start-up |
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
| `boss.c` | what happens when a boss is beaten |

[heroine.md](heroine.md)

| file | subject |
|---|---|
| `hertick.c` | her tick: input, actions, stones, the fairy |
| `herwalk.c` | carrying out her step: bodies, ledges, walls |
| `herstep.c` | where she may go, what she aims at |
| `helperfly.c` | how the four helpers fly and strike |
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
| `effecttick.c` | the tick of effects and lying stones |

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
| `caverns.c` | rooms of the later ruins and their bosses' stages |
| `lastmaps.c` | the remaining map scripts |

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
| `lastmenus.c` | exchange, dungeon gate, the leave menu, the fishing line's throw |
| `shoptick.c` | the shop's logic |
| `shopdraw.c` | the shop's drawing |
| `shops.c` | window frame, exchange and fortune teller screens |
| `teller.c` | equipment box, fortune teller's tick |
| `screens.c` | fade, frame counter, world map picture, two pause pages, texture release |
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
| `skinforms.c` | the skinned mesh without the vertex shader |
| `xfile.c` | loading `.x` models |
| `d3dxmath.c` | D3DX8's matrix and vector functions |
| `smallbits.c` | quad flush, render states, render target, popups and other small shared parts |

## Not in `src/`

The game's own code is ported but for 14 map scripts (`map_tick()`; in work). Most of the libraries linked into the exe are not: D3DX8's textures, fonts, models and shaders, libpng, zlib and others (see the project's README). The port runs inside the test harness;
there is no stand-alone game yet. Findings from the reverse engineering, older than the port: [../findings/](../findings/).
