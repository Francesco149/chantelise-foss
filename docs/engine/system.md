# System: window, input, sound, clock, settings, saves, threads, memory

The machinery under the game. The order of start-up and of a frame is in [README.md](README.md). Times are in ticks (60 a second).

## Window

`window_make()` (`0x464a40`, `window.c`): class `Azum Main Window`, title `Chantelise ver.1.16`, with a menu from the exe's resources. `winmode=1` gives an ordinary window whose
inside has the chosen screen size (640 × 480, 800 × 600, 1024 × 768 or 1280 × 960), placed where it was last closed if `windowpos` is set; any other value a bare popup window for
full screen.

`window_proc()` (`0x4653c0`):

| message | what happens |
|---|---|
| create / destroy | `windows_note()` remembers where every window on the desktop is; `windows_back()` puts them back (presumably because a change of resolution moves them). Destroy also keeps the window's own place for `chante.ini` and ends the message loop |
| `WM_ACTIVATE` | minimised: the pacer is no longer called (`0x9e6f680` = 0) until it is restored; losing focus alone does not stop the game. The input devices are unacquired when `wParam` is 0 (inactive, not minimised), else acquired |
| close | asks `EXIT?` first, unless the title menu's Quit sent it |
| Escape | on the title: closes; elsewhere: `pause_request()`. Ignored while a scene or map loader runs |
| menu | close; back to the title at once (`restart()`, `0x465390`); keep 4 : 3 while resizing (off at start); size × 0.5, 1, 1.5, 2, 3; the about box (`about_box()`) |
| sizing | keeps 4 : 3 while that menu item is on |

## Device

`device_make()` (`0x464c90`) creates Direct3D 8 and a device with a 16-bit depth buffer. It tries hardware vertex processing with the multithreaded flag, then mixed, then
software, both without that flag though the loader threads use the device all the same; without vertex shader 1.1 it starts at mixed. If all fail it still reports success, and
the start-up runs into the missing device (`screen_textures()` calls through a null pointer).

| | windowed | full screen |
|---|---|---|
| back buffer format | the desktop's | R5G6B5 |
| swap effect | discard | copy, presented at once (no wait for the vertical retrace) |

The game paces itself with its own clock, not with `Present`. It also sets the camera's first values (`camera_reset()`), one light and one material. The device is at `0x9e6f69c`,
the present parameters at `0x9e6dc48`. Recovery of a lost device is part of `frame_draw()` ([README.md](README.md#one-frame-frame_draw)).

2D drawing is in a 640 × 480 space: `quad_add()` multiplies x and y by the back buffer's width / 640 (all sizes are 4 : 3; stretching the window changes nothing here).
`screen_textures()` makes the render targets the blur effects use.

## Input

`input_make()` (`0x464fd0`) makes the DirectInput 8 keyboard and up to 4 pads (foreground, non-exclusive; pad axes −1000 .. 1000), those plugged in at start only. `input_poll()`
(`0x465850`, `inputpoll.c`) turns them into one word of **held buttons** per player, once a tick (also while loading).

| bit | meaning | default key | in the field |
|---|---|---|---|
| `0x1` | right | Right | move |
| `0x2` | left | Left | move |
| `0x4` | up | Up | move |
| `0x8` | down | Down | move |
| `0x10` | button 1 | Z (and Enter, always) | attack, confirm; pick up, talk, open |
| `0x20` | button 2 | X (and Backspace, always) | jump, cancel |
| `0x40` | button 3 | C | magic |
| `0x80` | button 4 | V | lock on; held: lets go of the target, the camera turns behind her |
| `0x100` | button 5 | W (Escape, through the window, does the same) | pause |
| `0x200` | button 6 | A | turn the camera, −0.05 rad a tick |
| `0x400` | button 7 | S | turn the camera, +0.05 rad a tick |

**Bindings** are four rows of eleven numbers at `0x9b27630` (`[option]` in `chante.ini`), one number per action in the order up, right, down, left, buttons 1..7. A number 1..39
is a key (the DirectInput scan code at byte `0x52bdc7` + number); 0 is nothing. From 40 on it is a pad switch, 22 per pad: up, right, down, left (hat, or left stick past ±500),
16 buttons, 2 triggers (the Z axis under −900, over 900). Rows 0 and 1 are player 1, rows 2 and 3 player 2; keys are read from rows 0 and 1 only. The right stick (past ±900)
always presses `0x200` / `0x400`, whatever is bound; since every row reads every pad, it does so for both players. A quirk: buttons 6 and 7 work from a key only if button 5 is on
a key (or nothing) in the same row ([engine-quirks.md](../findings/engine-quirks.md) 32).

**Edges and autorepeat** are made by `scene_update()`, not by the poll. Each player has a record of 10 bytes at `0x9e6d7f8`:

| offset | type | meaning |
|---|---|---|
| +0 | u16 | held now (written by `input_poll()`) |
| +2 | u16 | held last tick |
| +4 | u16 | pressed this tick |
| +6 | u16 | autorepeat: the held bits on the tick any of them changes, again 13 ticks later, then every 5; else 0 |
| +8 | u16 | the repeat timer |

Game code mostly reads the dword at +4, `0x9e6d7fc`: low word = pressed, high word = autorepeat. So `0x10` is "confirm pressed" and `0x40000` "up, pressed or repeating".
Gameplay listens to player 1; player 2 is heard only in events (confirm and the fast-forward buttons).

## Sound and music

`sound_make()` (`0x47b2d0`, `soundstart.c`) sets up DirectMusic 8 with 64 channels and three audio paths: music, sound effects, voices. It sets `0x9e9f1a8` when all went well. A
failure is not noticed by the caller. A late one (the loader) leaves the game silent; an early one, before there are audio paths (no DirectMusic, no sound card), leaves the
music's path pointer 0, and `audio_set_volume()` calls through it unchecked: `save_load()` does so at start, a crash (read in the code, not tried).

- **Music:** 27 segments, `bgm/*.wav` under the current directory. All loop for ever except treasure (4) and staff (21).
- **Effects and voices:** 289 segments from the `WAVE` resources inside the exe, described by a table at `0x530da8` (id, voice group).

**Effects.** Game code calls `se_request()` (`0x47b6e0`, through `se_request_thunk()`), which only sets a flag. `audio_update()` (`0x47b790`, `audio.c`), the tick's last call,
starts every flagged sound (`se_play()`), so one sound starts at most once a tick and restarts if it was playing. A sound with a group number (1..4: the voices) first stops every
other of its group; the rest play over each other.

**Music** is chosen anew each tick from the state (`audio_update()`), and `bgm_play()` (`0x47b5e0`) only acts when the id changes. The pause menu leaves it as it is, and nothing
changes while a scene or map loads. In the field the first line that fits wins, but for the last, which goes over the two above it:

| state | id, file |
|---|---|
| title | 0 title; in the jukebox the chosen piece (`title_bgm_select()`) |
| text crawl | 24 night |
| the priest's screen | 22 church |
| world map | 3 map01 |
| shop | 2 shop |
| staff roll | 21 staff, then 20 ed01 when the roll is done |
| field: she has fallen | 9 over |
| field: a treasure being shown | 4 treasure |
| field: fishing | 8 turi |
| field otherwise | by the map's kind (6 iseki if none is named), on some by the script's phase; an event may override it |
| a boss's map (kinds 8, 15, 23, 31, 47) while the boss lives | 7 boss |

The full list: 0 title, 1 town, 2 shop, 3 map01, 4 treasure, 5 stage1, 6 iseki, 7 boss, 8 turi, 9 over, 10 op, 11 fire01, 12 fire02, 13 water01, 14 water02, 15 air01, 16 air02,
17 lastd01, 18 lastd02, 19 lastboss, 20 ed01, 21 staff, 22 church, 23 event, 24 night, 25 uranai, 26 ed02.

**Volume.** An option `v` of 0..9 gives `cos((9 − v) · 8°) · 9600 − 9600` hundredths of a decibel; 0 is silence (−10000). For music the cosine is also multiplied by a ramp of
0..1 (`audio_set_volume()`, `0x47b720`) that falls by 0.03 a tick to its target (0 in the first event file of a set, 0.75 in the crawl, 0 late in phase 9 of the last fight's
script; below 0.5 the music stops) and returns at once. On the title the ramp falls by 1/600 a tick from tick 3901 of idleness, the music stops at 3959 (some 9 dB down by then),
and the opening movie starts at 3960.

The code also has a timed fade-out (15 ticks, `0x9e9f1cc`) and a second way to play music, `.wma` files through DirectShow (`0x9b275fc`). Nothing in the exe switches either on;
the game ships `.wav`.

**Movies** (the opening, `chan_op.wmv`) are played by DirectShow into a child window: `movie_begin()` starts, `movie_poll()` (`0x40b5f0`) is asked every tick and frame; while it says
a movie plays the game neither updates nor draws. Button 1, or its end, stops it. Its loudness is a table of ten steps by the MUSIC option.

## Clock and pace

The clock is in milliseconds (`clock_ms()`, `0x465f30`: `QueryPerformanceCounter`, else `timeGetTime`). The pacer (`pacer.c`) is described in
[README.md](README.md#the-main-loop-and-the-pacer): 60 logic steps a second, `fps` = 0, 1, 2 for 1, 2 or 3 steps per drawn frame. Its debug numbers (load meter,
`load_meter_set()`) go to the hidden text grid. `frame_draw()` also measures the frame rate, shown by `counter_draw()` when `0x9b27628` (`dispfps`) is 0.

Things that look like timing but are not the pacer: the pause counter and the other scene timers (`scene_timers()`, `0x458e80`), and the slow-motion counter of the field.

Randomness: the C library's `rand()` (0..32767), seeded once from the time at start (`rng_seed()`) and shared by game, effects and some drawing; `rand01()` (`0x45d550`) gives 0
up to but not including 1, in steps of 1/32768.

## Settings

Two places:

- **`chante.ini`** beside the exe, read once by `settings_load()` (`0x4643f0`, `boot.c`): window, display and debug switches and the key bindings. On exit `settings_save()`
  (`0x464730`) writes `[config] se`, `mu` and, with `windowpos`, the window's position. The `se` and `mu` values are read and written back; nothing else uses them (the volumes
  are in `save.dat`). The keys: [../formats/chante-ini.md](../formats/chante-ini.md).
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

The options and unlock bits are used straight from the file block's tail; the live block's tail is only a copy nobody reads.

| step | function | what |
|---|---|---|
| read | `save_load()` (`0x4648b0`) | read `save.dat` if there is one, `save_validate()`, copy the file block over the live block |
| validate | `save_validate()` (`0x464830`) | no magic `0x341843a9` in the tail: blank file with default options; a slot without it: `save_slot_fresh()` |
| write | `save_commit()` (`0x464950`) | copy one live slot (−1: none) into the file block, write the whole file; that it could not be opened is not reported |

`save_load()` runs at start, **every time the title opens** (`title_menu_init()`) and from the leave menu's Load Game (which is never reached). So leaving to the title drops
everything not saved, options included.

`save_commit()` is called:

- **Save** in the pause menu: notes where to go on at slot +`0x3630` (1 when saved in the town, map 0: go on there; 2 on the hidden maps, kinds 42..48: go on at the first of
  them; 0 anywhere else: go on at the world map, not on the map she was on), then writes that slot. Refused at the opening of a new game (`0x9b2741c` = 1);
- deleting a slot, and leaving the title's options (these write no live slot);
- at once when an unlock kept outside the slots is earned (bits at `0x9c5a95e`: taken as items, at the exchange or in the shop);
- after the staff roll that follows the last fight: always the "cleared" unlock (`0x9c5a95c`), the slot only if the player says yes.

A slot whose play time (+8) is 0 counts as empty: choosing it starts a new game. An option changed in the pause menu reaches the disk with the next write, whatever causes it.
What a slot holds and what is lost when: [README.md](README.md#what-lives-how-long).

## The loader threads

Loading runs on a second thread so that the main loop goes on drawing the loading sign (`loading_draw()`). A starter sets its flags, calls `CreateThread`, and keeps the handle at
`0x9dc0f80`; the thread loads, closes the handle and clears the flags.

| flag | set by | cleared by | effect |
|---|---|---|---|
| `0x9dc0fdc` | scene and map starters | the thread, last | `scene_update()` runs only `scene_timers()`; no new music, no pause, no warp request (`scene_busy()`) |
| `0x9dc0fe0` | scene and map starters | the next tick after the thread ended | the scene is not drawn |
| `0x9dc0fe8` | event and menu starters | the thread | the loading sign (also shown by `0x9dc0fe0`). `0x9dc0fe4` goes with it, nothing reads it |
| the scene's flag (`0x9b2728c`, `0x9b27290` ...) | event and menu starters: 2 | the thread: 1; the scene handler: 0 when it is over | while 2 the field goes on in its reduced tick, the screen or event has not begun |

- `loader_scene()` picks the assets by the scene number; entering the field that is `field_load()` (`0x4612c0`, which calls `map_load()`, `0x460750`), then `map_start()`.
- `loader_map()` (a warp) releases the map's meshes, models and textures and calls `map_load()`; in a dungeon run (`0x9b272b8` set) it unloads and loads the whole field instead. Then
  `map_start()`.
- There is no lock (our own program gives the two threads turns: `tools/standalone/README.md` "The two threads"). The design rests on the main loop not touching what is being loaded, and on one loader at a time: all share the one handle at `0x9dc0f80`.
- The test harness runs each thread to its end at the next tick boundary, to be repeatable; retail's timing depends on the disk.

## Memory

**Static.** The exe's data section is 161 MB and holds nearly all state at fixed addresses (table in [README.md](README.md#the-big-blocks-of-memory)). Records are reused in
place: an actor, shot or effect is a slot in an array, not an allocation. `RETAIL_GLOBAL` / `RETAIL_STATIC` bind C variables to those addresses.

**Heap.** `crt_malloc()` / `crt_free()` are MSVC 6's own allocator (`crt_heap.c`: blocks up to 1016 bytes out of 1 MB regions, the rest to `HeapAlloc`), used for file images,
decompression buffers, models and the archive's index. The port must hand out the same addresses as the original, because the comparison runs check that.

**Video.** Textures are recorded in 16-byte records (texture, width, height, group); every live one is also listed at `0x9e0cf38` (160 places, `tex_link()`; a message box when
they are full). A loader tags its textures with a group number, and `tex_free_group()` (`0x45e2a0`) releases a group on leaving: 1 what every scene uses (letters, HUD, the
sisters, fish), 2 title, 3 field, 6 staff roll, 7 shop and church, 8 event, 10 world map and church, 11 the map (its actors too), 12 pause menu, 13 crawl. The textures of the `.x`
models are not in the list: the map's are at `0x9e4f1b8`.

**Files.** `read_asset()` (`0x45e2e0`) takes a loose file if there is one, else the packed archive (`data_stream_read()`, `0x430070`); the model textures (`texture_load()`), the
text tables (`tables.c`), the event scripts and the letters' files do the same. That order lets a mod replace a packed file with a loose one of the same name, under the current
directory; `read_asset()` reads it into a buffer of width × height × 8 bytes without looking at its size, and the picture is stretched to the size the code asks for. **Only** as
loose files are read: the `.x` models and maps (with their collision and camera paths), the music, `serif.txt`. The archive: `bmpdata.bin` (whole) and the index `lnkdatas.bin`
stay in memory (`storage_open()`), the rest lies in `bin/data000.bin` and on; entries are decompressed on each read (`archive.c`).
