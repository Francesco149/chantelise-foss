# System: window, input, sound, clock, settings, saves, threads, memory

The machinery under the game. The order of start-up and of a frame is in [README.md](README.md). Times are in ticks (60 a second).

## Window

`window_make()` (`0x464a40`, `window.c`): class `Azum Main Window`, title `Chantelise ver.1.16`, with a menu from the exe's resources. `winmode=1` gives an ordinary window of the chosen
screen size (640 × 480, 800 × 600, 1024 × 768 or 1280 × 960), placed where it was last closed if `windowpos` is set; else the window is made for full screen.

`window_proc()` (`0x4653c0`):

| message | what happens |
|---|---|
| create / destroy | `windows_note()` remembers where every window on the desktop is; `windows_back()` puts them back (presumably because a change of resolution moves them) |
| `WM_ACTIVATE` | minimised: the frames stop (`0x9e6f680`) until it is restored; losing focus alone does not stop them. The input devices are unacquired when `wParam` is 0, else acquired |
| close | asks `EXIT?` first, unless the title menu's Quit sent it |
| Escape | on the title: closes; elsewhere: `pause_request()`. Ignored while a loader runs |
| menu | close; back to the title (`restart()`, `0x465390`); keep 4 : 3 while resizing; size × 0.5, 1, 1.5, 2, 3; the about box (`about_box()`) |
| sizing | keeps 4 : 3 while that menu item is on |

## Device

`device_make()` (`0x464c90`) creates Direct3D 8 with a 16-bit depth buffer. It tries hardware vertex processing (with the multithreaded flag), then mixed, then software; without vertex
shader 1.1 it starts at mixed.

| | windowed | full screen |
|---|---|---|
| back buffer format | the desktop's | R5G6B5 |
| swap effect | discard | copy, not waiting for vertical retrace |

The game paces itself with its own clock, not with `Present`. It also sets up the camera, one light and one material here (`camera_reset()`). The device is at `0x9e6f69c`, the present
parameters at `0x9e6dc48`. Recovery of a lost device is part of `frame_draw()` ([README.md](README.md#one-frame-frame_draw)).

All 2D drawing is in a 640 × 480 space: `quad_add()` multiplies by the window's width / 640. `screen_textures()` makes the render targets the blur effects use.

## Input

`input_make()` (`0x464fd0`) makes the DirectInput 8 keyboard and up to 4 pads (foreground, non-exclusive; pad axes −1000 .. 1000). `input_poll()` (`0x465850`, `inputpoll.c`) turns them
into one word of **held buttons** per player, once a tick.

| bit | meaning | default key | in the field |
|---|---|---|---|
| `0x1` | right | Right | move |
| `0x2` | left | Left | move |
| `0x4` | up | Up | move |
| `0x8` | down | Down | move |
| `0x10` | button 1 | Z (and Enter, always) | attack, confirm |
| `0x20` | button 2 | X (and Backspace, always) | jump, cancel |
| `0x40` | button 3 | C | magic |
| `0x80` | button 4 | V | camera, lock on |
| `0x100` | button 5 | W (Escape, through the window, does the same) | pause |
| `0x200` | button 6 | A | turn the camera (name from the game's guides) |
| `0x400` | button 7 | S | turn the camera (name from the game's guides) |

**Bindings** are four rows of eleven numbers at `0x9b27630` (`[option]` in `chante.ini`), one number per action in the order up, right, down, left, buttons 1..7. A number 1..40 is a key
(the DirectInput scan code at byte `0x52bdc7` + number). From 40 on it is a pad switch, 22 per pad: 4 directions (hat or left stick past ±500), 16 buttons, 2 triggers (the Z axis
past ±900). Rows 0 and 1 are player 1, rows 2 and 3 player 2; keys are read from rows 0 and 1 only. The right stick (past ±900) always presses `0x200` / `0x400`, whatever is bound.
A quirk: whether a key binding of buttons 6 and 7 counts is judged by the number bound to button 5.

**Edges and autorepeat** are made by `scene_update()`, not by the poll. Each player has a record of 10 bytes at `0x9e6d7f8`:

| offset | type | meaning |
|---|---|---|
| +0 | u16 | held now (written by `input_poll()`) |
| +2 | u16 | held last tick |
| +4 | u16 | pressed this tick |
| +6 | u16 | autorepeat: on a change, again 13 ticks later, then every 5 |
| +8 | u16 | the repeat timer |

Game code mostly reads the dword at +4, `0x9e6d7fc`: low word = pressed, high word = autorepeat. So `0x10` is "confirm pressed" and `0x40000` "up, pressed or repeating".
Gameplay listens to player 1; player 2's held bits are only looked at to speed up events.

## Sound and music

`sound_make()` (`0x47b2d0`, `soundstart.c`) sets up DirectMusic 8 with 64 channels and three audio paths: music, sound effects, voices. A failure leaves the game silent (name of the
"up" flag: `0x9e9f1a8`).

- **Music:** 27 segments, `bgm/*.wav` under the current directory. All loop except treasure (4) and staff (21).
- **Effects and voices:** 289 segments from the `WAVE` resources inside the exe, described by a table at `0x530da8` (id, voice group).

**Effects.** Game code calls `se_request()` (`0x47b6e0`, usually through `se_request_thunk()`), which only sets a flag. `audio_update()` (`0x47b790`, `audio.c`) starts every flagged sound at
the end of the tick (`se_play()`), so one sound starts at most once a tick and restarts if it was playing. A voice first stops every other sound of its group.

**Music** is chosen anew each tick from the state (`audio_update()`), and `bgm_play()` (`0x47b5e0`) only acts when the id changes:

| state | id, file |
|---|---|
| title | 0 title (`title_bgm_select()`) |
| text crawl | 24 night |
| fortune teller | 22 church |
| world map | 3 map01 |
| shop | 2 shop |
| staff roll | 21 staff, then 20 ed01 when the roll is done |
| field: she has fallen | 9 over |
| field: a treasure being shown | 4 treasure |
| field: fishing | 8 turi |
| field otherwise | by the map's kind (6 iseki if none is named); an event may override it |
| a boss map while the boss lives | 7 boss |

The full list: 0 title, 1 town, 2 shop, 3 map01, 4 treasure, 5 stage1, 6 iseki, 7 boss, 8 turi, 9 over, 10 op, 11 fire01, 12 fire02, 13 water01, 14 water02, 15 air01, 16 air02,
17 lastd01, 18 lastd02, 19 lastboss, 20 ed01, 21 staff, 22 church, 23 event, 24 night, 25 uranai, 26 ed02.

**Volume.** An option `v` of 0..9 gives `cos((9 − v) · 8°) · 9600 − 9600` hundredths of a decibel; 0 is silence (−10000). Music is also multiplied by a ramp (`audio_set_volume()`,
`0x47b720`) that falls by 0.03 a tick when an event or the crawl wants it quieter (below 0.5 the music stops) and returns at once. On the title, the music fades from tick 3900 of
idleness, stops at 3959, and the opening movie starts at 3960.

The code also has a timed fade-out (15 ticks) and a second way to play music, `.wma` files through DirectShow (`0x9b275fc`). No code is known to switch either on; the game ships `.wav`.

**Movies** (the opening, `chan_op.wmv`) are played by DirectShow into a child window: `movie_begin()` starts, `movie_poll()` (`0x40b5f0`) is asked every tick and frame; while it says
a movie plays the game neither updates nor draws.

## Clock and pace

The clock is in milliseconds (`0x465f30` (unported): `QueryPerformanceCounter`, else `timeGetTime`). The pacer (`pacer.c`) is described in
[README.md](README.md#the-main-loop-and-the-pacer): 60 logic steps a second, `fps` = 0, 1, 2 for 1, 2 or 3 steps per drawn frame. Its debug numbers (load meter, `load_meter_set()`) go to
the hidden text grid. `frame_draw()` also measures the frame rate, shown by `counter_draw()` when `0x9b27628` (`dispfps`) is 0.

Things that look like timing but are not the pacer: the pause counter and the other scene timers (`scene_timers()`, `0x458e80`), and the slow-motion counter of the field.

Randomness: the C library's `rand()`, seeded from the time at start (`rng_seed()`); `rand01()` (`0x45d550`) gives 0 .. 1.

## Settings

Two places:

- **`chante.ini`** beside the exe, read once by `settings_load()` (`0x4643f0`, `boot.c`): window, display and debug switches and the key bindings. On exit `settings_save()`
  (`0x464730`) writes `[config] se`, `mu` and, with `windowpos`, the window's position. The `se` and `mu` values are read and written back but nothing else is known to use them. The keys:
  [../formats/chante-ini.md](../formats/chante-ini.md).
- **`save.dat`**, after the three slots: the options of the game's own menus.

| address | option | values |
|---|---|---|
| `0x9c5a94c` | MUSIC | 0..9 (new file: 9) |
| `0x9c5a948` | sound effects | 0..9 (9) |
| `0x9c5a950` | VOICE | 0..9 (9) |
| `0x9c5a958` | message speed | 0 Slow, 1 Normal, 2 Fast (1) |
| `0x9c5a954` | the fairy's advice | 0 on, 1 off (0) |

## Saving and loading

The file format is in [../formats/save-dat.md](../formats/save-dat.md). In memory there are two copies (`save.c`):

- the **file block** at `0x9c4e140` (`0xc820` bytes): what was read or will be written;
- the **live block** at `0x9c3c368`, same size: the slots the game plays on. Slot `g_slot` (`0x9b272ac`) starts at 17068 × `g_slot`.

The options and unlock bits are used straight from the file block's tail.

| step | function | what |
|---|---|---|
| read | `save_load()` (`0x4648b0`) | read `save.dat` if there is one, `save_validate()`, copy the file block over the live block |
| validate | `save_validate()` (`0x464830`) | no magic `0x341843a9`: blank file with default options; a slot without it: `save_slot_fresh()` |
| write | `save_commit()` (`0x464950`) | copy one live slot (−1: none) into the file block, write the whole file |

`save_load()` runs at start, **every time the title opens** (`title_menu_init()`) and from the leave menu's Load Game. So leaving to the title drops everything not saved.

`save_commit()` is called:

- **Save** in the pause menu: notes where she is at slot +`0x3630` (0 a town or map, to continue on the world map; 1 the first town; 2 the hidden maps), then writes that slot;
- deleting a slot, and leaving the title's options;
- at once when an unlock kept outside the slots is earned (bits at `0x9c5a95e`: taken as items, at the exchange or in the shop);
- after the staff roll.

A slot whose play time (+8) is 0 counts as empty: choosing it starts a new game. An option changed in the pause menu reaches the disk with the next write.

## The loader threads

Loading runs on a second thread so that the main loop goes on drawing the loading sign (`loading_draw()`). A starter sets its flags, calls `CreateThread`, and keeps the handle at
`0x9dc0f80`; the thread loads, closes the handle and clears the flags.

| flag | set by | cleared by | effect |
|---|---|---|---|
| `0x9dc0fdc` | scene and map starters | the thread | `scene_update()` runs only `scene_timers()` (`scene_busy()`) |
| `0x9dc0fe0` | scene and map starters | the next tick after the thread ended | the scene is not drawn |
| `0x9dc0fe4`, `0x9dc0fe8` | event and menu starters | the thread | `0x9dc0fe8` or `0x9dc0fe0`: the loading sign |
| the scene's flag (`0x9b2728c`, `0x9b27290` ...) | event and menu starters: 2 | the thread: 1 | while 2 the field goes on, the screen or event has not begun |

- `loader_scene()` picks the assets by the scene number; entering the field that is `field_load()` (`0x4612c0`, which calls `map_load()`, `0x460750`).
- `loader_map()` (a warp) releases the map's textures and calls `map_load()`; in a dungeon run (`0x9b272b8` set) it unloads and loads the whole field instead.
- There is no lock. The design rests on the main loop not touching what is being loaded.
- The test harness runs each thread to its end at the next tick boundary, to be repeatable; retail's timing depends on the disk.

## Memory

**Static.** The exe's data section is about 161 MB and holds nearly all state at fixed addresses (table in [README.md](README.md#the-big-blocks-of-memory)). Records are reused in
place: an actor, shot or effect is a slot in an array, not an allocation. `RETAIL_GLOBAL` / `RETAIL_STATIC` bind C variables to those addresses.

**Heap.** `crt_malloc()` / `crt_free()` are MSVC 6's own allocator (`crt_heap.c`: small blocks out of 1 MB regions, the rest to `HeapAlloc`), used for file images, decompression
buffers and tables. The port must hand out the same addresses as the original, because the comparison runs check that.

**Video.** Textures are recorded in 16-byte records (texture, width, height, group); every live one is also listed at `0x9e0cf38` (160 places, `tex_link()`). A scene's loader tags its
textures with a group number, and `tex_free_group()` (`0x45e2a0`) releases a group on leaving. Among the groups: 1 the heroine's picture, 2 title, 3 field, 6 ending, 8 event,
10 world map, 11 the map, 12 status window, 13 crawl.

**Files.** `read_asset()` (`0x45e2e0`) takes a loose file if there is one, else the packed archive (`data_stream_read()`, `0x430070`); the text tables (`tables.c`) do the same. That
order lets a mod replace a packed texture or table with a file of the same name. The archive: its indices stay in memory (`storage_open()`), entries are decompressed on each read
(`archive.c`).
