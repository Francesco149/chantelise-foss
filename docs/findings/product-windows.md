# The product on a real Windows desktop (2026-12-23)

`chantelise-standalone.exe` beside the original (`chantelise.unpacked.exe`) on cutestation: Windows 11 26100, GeForce RTX 5060, one monitor, 1920×1080 at 144 Hz. Driver:
`tools/standalone/play/windows.py` and `windows.ps1` (a copy of the game in `C:\chf-product\game`, silent: the save's three volumes at 0 and the process muted in the mixer). "Ours" / "orig" below.
Pictures are of the game's own window or back buffer and were looked at.

## Which exe

The product changed while it was tested. Every number below carries its letter.

| | sha256 | what it is |
|---|---|---|
| A | `8a7f692c..` | the gate's, `master` before the faults |
| B | `19a01235..` | the system's thread no longer enters the game's filter; 32-bit full screen |
| C | `f65cf5f3..` (`borderless.exe`) | full screen is a window over the monitor |
| D | `db136dff..` (`borderless2.exe`) | only the bars are painted; D3DX's SSE2 |
| E | `9e55fb7b..` (`candidate3.exe`) | the loader lends its turn while a model is read; less memory |
| F | `ea380a8f..` (`candidate5.exe`) | full screen enlarged with a linear filter; UTF-8 paths; faster start; `--fault reset` |
| G | `3b879a45..` (`candidate6.exe`) | the movie in full screen is 4:3 |
| **H** | `4201f163..` (`candidate7.exe`) | **the one gated**: the smooth picture's swap chain has the monitor's size, the bars are drawn with every frame |

## What ran on which build
| check | builds |
|---|---|
| saves both ways; minimise / cover in the field; the movie in a window; the original's full screen | A |
| reduced colour mode | A, B |
| borderless full screen: behaviour, captures, starts | C, D, F, G, H |
| window starts and their times | B, D, F |
| window sizes, the player's cases, the 15-minute session in a window | E (the player's three failures again in F) |
| lost device; the 15-minute session in full screen | G |
| full screen at `screen` 0 and 2, its movie, minimise / cover during a load | H |

On H the last row was run and, after the gate, saves both ways once more (`d0d3c04fae1659b7`, 4 runs, exit code 0 each): ours against the original's, and ours against the original's re-save: play time only.

## Faults found, all answered but the first as noted

| fault | in | orig | now |
|---|---|---|---|
| `winmode=0` crashes before the first picture | A | the same | gone from C on: the display's mode is never changed |
| a system thread's fault broke the main thread's lists ("gates: .. outside its function") | A | has none | fixed in B |
| Direct3D jumps to 0 on a thread of its own while it takes a 16-bit screen: silent death | A, B | **the same** | only with a compatibility layer; from C on nothing takes the screen |
| the borderless window read all black in about half the captures | C | cannot do the mode | fixed in D |
| a folder outside the system's code page: does not start; a UTF-8 `.ini`: not read | E | starts | fixed in F |
| full screen: the opening movie stretched to 16:9, the bars painted over its sides | F (C to E by the code) | cannot do the mode | fixed in G |

No fault: the blocky white patch behind a coin in one picture of the session is an actor just hit, drawn as a white silhouette (`docs/engine/rendering.md`, "hit").

### 1. The original's full screen does not start here
All four `screen` values, A and orig, one start each: c0000005 before the first picture (ours: a box naming `00234f9f` = `screen_textures+0x1f`; orig: ends silently, offset `0x64ee7`, the same
`FUN_00464ec0`). The game asks for an R5G6B5 full-screen device (`FUN_00464c90`); this card lists 140 modes, all X8R8G8B8. A probe with the game's parameters: `CreateDevice` in R5G6B5 `8876086c`
(four sizes, COPY and DISCARD), in X8R8G8B8 `00000000`. `CheckDeviceType` says yes to both. `device_make()` returns 1 without a device. The desktop was never switched.

### 2. Reduced colour mode (`__COMPAT_LAYER=16BITCOLOR`): the system's fault, the original's too
With the layer a 16-bit full screen exists and both start, but Direct3D then sometimes faults (c000041d, then c0000005 at offset 0 in no module).

| `screen=0` under the layer | starts | died |
|---|---|---|
| orig | 20 | **4** |
| B | 28 | **9** (each: one `exception c0000005 at eip=00000000`, "the system asks .. left to it", no FATAL) |
| A | 12 | 5, all with "gates: .. outside its function" (ours on top of the system's fault) |

Closed: it is the system's and the original's, and with our own full screen nobody needs the layer. Two statements made on the way were wrong and are withdrawn: "the original swallows the fault"
(seen only with a logging `d3d8.dll` beside the game, which changes the outcome) and a death "in a normal mode" of B (below).

**Windows sets such a layer by itself.** After the failed 16-bit starts it had recorded `DWM8And16BitMitigation` for our two exe paths, without being asked; a later "no layer" run of B was
therefore under the layer (8 starts, 2 deaths: not a normal mode). All later counts use file names without a record. A player who once tried the original's full screen may have such a record.
`AppCompatFlags\Layers`, left as found (the owner decides):

    HKCU  C:\chf-product\game\chantelise-standalone.exe  = DWM8And16BitMitigation
    HKCU  C:\chf-product\game\chantelise.unpacked.exe    = DWM8And16BitMitigation
    HKLM  C:\chf-product\game\chantelise-standalone.exe  = $ DWM8And16BitMitigation
    HKLM  C:\chf-product\game\chantelise.unpacked.exe    = $ DWM8And16BitMitigation

### 3. Black captures of the borderless window
`blacks 40`: 40 `PrintWindow` pictures of the game's window, 90 ms apart, counted when all black.

| | title | field | normal window |
|---|---|---|---|
| C, four sizes | 16–22 of 40 | 23–29 of 40 | 0 of 80 (C), 0 of 80 (orig) |
| D, four sizes | 0 of 40 | 0 of 40 | |

Also 28 of 40 with another window overlapping (C), and 0 of 10 after minimise and overlapped (D). Cause: the class's black background brush painted over the picture at every erase, which a capture
asks for. What an eye saw with C was not observable from here.

## Saves, both ways (test 1, A)
Slot 1 of three saves: early (5 min, town), middle (2 h 14 min, world map), late (2 h 51 min, town). Per save: ours loads S, goes through the door or exit, saves from the pause menu (A); orig does
the same from S (C); orig loads A and saves (B); ours loads B. 12 runs, all ended with exit code 0 (`windows-saves.sh`, `savecmp.py`).

| save | the way | ours A against orig C | A against orig's re-save B |
|---|---|---|---|
| `aa25900bf456931e` | town: Aira's door and back, south exit, world map | play time only (18932 / 18914 ticks) | play time only |
| `d0d3c04fae1659b7` | world map: into the town, Aira's door and back | play time only | play time only |
| `f110433238e75ecb` | town: south exit, world map, a Practice Mode stage | **equal, 0 bytes** | play time only |

A against S differs in what the way changed (place saved at, the pendant's mark) and in the three volumes the test cleared. Pictures of each step: the same in both (the shopkeeper's greeting is drawn
at random; with "Coming, coming!" she walks in later).

## Minimise, another window in front, windowed (test 2, A)
| when | ours | orig | seen |
|---|---|---|---|
| in the field, 3 s each | 1 run | 1 run | minimised: 0 frames in 3 s; restored: 60.3 a second; covered and uncovered: 60.0; she walks after; pictures equal |
| minimised while a map loads | 3 | 2 | all loaded (`loading=1` when minimised), then 60 fps and walking |
| another window in front while a map loads | 3 | 2 | the same |

## Full screen as a window over the monitor (test 3, `winmode=0`)

| checked | C (`screen` 0..3) | D (`screen` 0..3) |
|---|---|---|
| window | 1920×1080 at 0,0, `WS_POPUP`, no menu | the same |
| display mode | unchanged before, during, after | the same |
| picture | 1440×1080 centred (columns 240..1679), black bars | the same |
| taskbar | never over it (15 points of the monitor) | the same |
| pointer over the picture and the bars | hidden | hidden |
| title, load, walk, minimise and back, another window and back | all, 60 fps | all, 60 fps |
| the EXIT? box | on top and in front; answered by the keys n and Return | the same |
| quit | exit code 0 | exit code 0 |

The one thing over it was the owner's Task Manager, which is always on top. The stretch is by **point sampling**: at `screen=0` (×2.25) 64 % of neighbouring pixels are equal, at `screen=3` (×1.125)
36 %: the small sizes look blocky, not blurred, with uneven pixel widths. With more monitors: not testable, this PC has one.

## Full screen with the linear filter (F, `screen` 0..3)
"drawn over 1440x1080 with a linear filter" in the log at all four. Picture at columns 240..1679; 0 of 40 captures black at title and field; 60 fps; longest wait of a frame during a load
10.3 to 12.5 ms; minimise and back; EXIT? box by n and Return; exit code 0; the desktop's mode unchanged. Equal neighbouring pixels in the same crop:

| `screen` | 0 | 1 | 2 | 3 |
|---|---|---|---|---|
| D, point sampling | 64 % | 56 % | 46 % | 36 % |
| F, linear | 25 % | 26 % | 26 % | 27 % |

The crops of F show no blocks at any size.

## H, the gated build
| | `screen=0` | `screen=2` |
|---|---|---|
| log | "640x480 drawn into 1920x1080 with a linear filter" | the same with 1024x768 |
| picture | columns 240..1679; beside it 0, also after being covered and uncovered, during the movie and after | the same |
| 20 captures at title and in the field | 0 black | 0 black |
| equal neighbouring pixels | 25.2 % | 26.4 % |
| frames a second; longest wait in the load | 60.3; 10.1 ms | 60.3; 10.5 ms |
| movie, 5 s | `VideoRenderer` at 240,0 1440×1080, muted, Return ends it, title after | the same |
| quit; desktop mode | exit code 0; unchanged | the same |

In a window: minimised during a load, and another window in front during a load (one run each): loaded, then walking.

## The opening movie (test 4, A and orig, one run each)
| | ours | orig |
|---|---|---|
| starts after the title is ready | 65.6, 64.6, 65.7 s | 65.8, 64.6, 65.7 s |
| x (button 2) | plays on | plays on |
| Return, z (button 1) | ends it | ends it |
| Escape | EXIT? box; "no" plays on | the same |
| played to the end | over after 228.2 s (file: 228.1 s) | the same |
| mixer | 1 session, muted | the same |

The idle counter starts again after each. The pictures of ours show the movie in the window. The game sets the movie's loudness from the MUSIC option (0 here), so it is silent twice over.

## The movie in full screen (F, G)
F, `screen` 0 and 3: starts, muted, Return ends it, title after. But 3 s in, a capture showed the video over all 1920 columns; its caption spans the same fraction of the width (106..558 of 640)
as in a 640×480 frame of `chan_op.wmv`, so it was stretched to 16:9. Other captures showed 4:3 with bars: the bars painted over the video's sides. G, `screen` 0 and 2: the `VideoRenderer` child is
at 240,0 1440×1080, the pixels beside it are 0, Return ends it, the title follows.

## Window sizes, the Display menu, `windowpos` (test 5, E and orig)
`screen` 0..3 give clients of 640×479, 800×599, 1024×767, 1280×959 in both. The menu is the same in both (File: title, exit; Display: fix aspect ratio, scaling 50/100/150/200/300 %; Help: about);
every scaling item gave the same client size in both (at `screen=2`, 200 % and 300 % are cut to the desktop: 1536×1041, 1924×1041). Maximise (1920×1037), restore, a free size of 700×900: the same.
`windowpos=1`: the window opens at `winx`, `winy`, a moved window is written back (300, 150) and opens there again: both. Pictures equal; where one has a black edge the other has too once it lies as far
outside the screen (the windows open at cascaded places).

## Starts (test 6)

"Died" = any end but exit code 0. Exceptions and "the system asks" lines are ours only (the original keeps no log).

| what | exe | starts | exceptions | asks | died |
|---|---|---|---|---|---|
| window, first start of a new file and after | B | 20 | 0 | 0 | 0 |
| window | orig | 20 | – | – | 0 |
| borderless `screen=2`, new names | C | 18 | 0 | 0 | 0 |
| borderless `screen=2`, new names | D | 20 | 0 | 0 | 0 |
| borderless, the old name with Windows' record | D | 5 | 0 | 0 | 0 |
| window, the old name with Windows' record | D | 5 | 0 | 0 | 0 |
| window, 10 new files then 10 of one | D | 20 | 0 | 0 | 0 |
| window, the same | orig | 20 | – | – | 0 |
| borderless `screen=2`, 5 new names and 5 starts of one | F | 10 | 0 | 0 | 0 |
| window, the same | F | 10 | 0 | 0 | 0 |
| window, the same | orig | 10 | – | – | 0 |

(C's two further starts did not run: the file had been removed.) With the old name, under Windows' own `DWM8And16BitMitigation`, neither a window nor our full screen showed anything.

### Time to the window and to the title
Medians in seconds from the start of the process, 10 starts each; "new file" = its first start ever.

| | window | title |
|---|---|---|
| ours D, new file | 0.87 | 2.09 |
| orig, new file | 0.18 | 1.40 |
| ours D, again | 0.79 | 1.44 |
| orig, again | 0.11 | 0.62 |

D was 0.7 to 0.8 s late. F (10 starts per row: 5 new files, 5 again):

| | window | title | "first instruction after" |
|---|---|---|---|
| ours F, full screen, new / again | 0.25 / 0.17 | 1.56 / 0.84 | 99 ms |
| ours F, window, new / again | 0.25 / 0.17 | 1.55 / 0.83 | 96 ms |
| orig, new / again | 0.17 / 0.10 | 1.40 / 0.63 | – |

## A long session that keeps changing maps (test 7)
`tour 15`: every Practice Mode stage the late save lists, the town and the shop, the pause menu's pages, the title and a load again; in each map running, swinging, jumping, dodging, casting. Sampled
every 5 s; the first 15 s left out; lowest / median / highest.

| | ours E, window | orig, window | ours G, full screen |
|---|---|---|---|
| stages / maps | 27 / 25 | 27 / 25 | 28 / 26 |
| private memory, MB | 375 / 405 / 451 | 320 / 346 / 391 | 389 / 416 / 478 |
| the same, median of the first and last 3 to 4 min | 386 → 412 | 327 → 350 | 398 → 421 |
| working set, MB | 56 / 83 / 194 | 58 / 79 / 177 | 130 / 227 / 347 |
| handles | 621 / 623 / 630 | 620 / 622 / 629 | 633 / 635 / 642 |
| GDI objects, threads (median) | 19, 13 | 19, 13 | 16, 13 |
| frames a second (5 s samples, lowest / median) | 57.1 / 60.0 | 59.6 / 60.0 | 58.2 / 60.0 |
| processor time over the session | 231 s | 179 s | 235 s |
| loads; longest wait of a frame in one, median / worst | 105; 0.8 / 123 ms | – | 112; 0.6 / 40 ms |
| end | exit code 0 | exit code 0 | exit code 0 |

No crash, hang, failed step or line about a fault. Memory grows by about 25 MB in all three: not ours alone, and no runaway. Ours takes about 70 MB and 30 % processor time more than the original.
The sessions draw different random numbers, so their pictures are not compared one to one. Longest load: 901 ms (E), 835 ms (G).

## What a player meets (test 8, E)
In copies of the game under `C:\chf-product\run\copies`, started without `--run`. "Plays" = title, load, pause menu, save, quit with exit code 0, `save.dat` written.

| case | ours | orig |
|---|---|---|
| folder with spaces | plays; log in `<game>\chantelise-foss` | plays |
| folder `Chantelisé` | plays; the same | plays |
| folder `ゲーム` (not in code page 1252) | **does not start**: "The game is not here: ..\???"; its log folder went into the folder above | plays |
| folder that refuses writing | runs, "Game Saved", `save.dat` unchanged; log in `%LOCALAPPDATA%\chantelise-foss` | the same, silently unchanged |
| `chantelise.exe` with one byte changed | box: not the version, with both sizes and sha256; exit 2 | – |
| no `chantelise.exe` | box: not here, what to do; exit 2 | – |
| elsewhere, `.ini` with `exe=` a `..é` folder, in the code page | plays | – |
| the same `.ini` in UTF-8 (today's Notepad) | **does not start** (`ChantelisÃ©`) | – |
| the same with a byte order mark | **the line is ignored**: looks in its own folder | – |
| elsewhere, the folder as an argument | plays | – |
| started twice at once | both run at 60 fps, both close with exit code 0 | the same |

The three "does not start" / "ignored" rows are fixed in F, repeated there: the `ゲーム` folder plays (log in `<game>\chantelise-foss`); the `.ini` with that folder in UTF-8, with and without the mark, starts,
loads and quits; a path that does not exist gives the box with the path spelt right, the log in `%LOCALAPPDATA%\chantelise-foss`, nothing made in the folder above.

## A lost device (G, `--fault reset`, every 600 frames)
Full screen and window, about 55 s each, about five resets: "the device was lost: Reset 1 = 00000000", title, field and pause menu afterwards as before, 0 of 10 captures black, exit code 0,
no exceptions. A reset costs one wait of about 0.5 s.
After a reset the frame lines show `cw=007f` (the x87 at 24 bits) instead of `027f`; the same after a real lost device under reduced colour mode (A, B). `win_main()` sets 53 bits once, after
`CreateDevice`, in the original as in ours, so this follows the original by its code; its control word was not read.

## Not tested
- The screen itself: every picture is the window's or the back buffer's. Flicker, tearing and how the filter looks to an eye need a person.
- More than one monitor (this PC has one), another card or driver, DPI scaling other than what this desktop has.
- No sound device; a gamepad; anything under `Program Files` (the UAC store).
- A real lost device (sleep, a driver restart, the UAC screen) in G; only the forced one.
- On H: saves, window sizes, the player's cases, a long session, `screen` 1 and 3, the forced lost device.
- Sound as heard: the runs are muted, the mixer's mute was checked.
- Moving or sizing the window with the mouse (the system's modal loop) and the menu opened by hand: sizes were set by messages.

## How to repeat
    python3 tools/standalone/play/windows.py setup
    CHF_PRODUCT_EXE=.. tools/standalone/play/windows.py run NAME --steps 'title; load 0; events; pause save; quit' --save DIGEST
    tools/standalone/play/windows-saves.sh NAME SAVE 'world 0; shop'
    CHF_PRODUCT_EXE=.. tools/standalone/play/windows-fs16.sh 20 0 [chantelise.unpacked.exe]

A run is refused (exit 3) while somebody is at the machine or a recorder runs. Under a debugger, or with a logging `d3d8.dll` beside the game, the system's fault of reduced colour mode does
not end the process: measure it with neither.

## What the tests left on the PC
`C:\chf-product`, 658 MB: `game\` (the copy, H as `chantelise-standalone.exe`, `chantelise.exe`, `chantelise.unpacked.exe`, a silent save, the default ini), `windows.ps1`, an empty `run\`.
No process of ours runs. The desktop is at 1920×1080 at 144 Hz.
**The owner's own copy: `C:\chf-play`** (2026-12-23, 622 MB), desktop shortcut "Chantelise FOSS (standalone)": Steam's files, the gated exe `4201f163..`, the shipped `chante.ini`, a save with slot 1 empty, slot 2 = Ch4 town (`save:da9f18de51aec3d2`),
slot 3 = Ch5 town before the last run (`save:f831ca37a6967151`), volumes 9. Tests stay out of it (`windows.py` uses `C:\chf-product`); a new build = that one exe replaced.

Exe names used, all under `C:\chf-product`: `game\chantelise-standalone.exe`, `game\chantelise.unpacked.exe`; copies `game\chantelise-standalone-{new,fs,bl,bm,bw,bs,cl,cm,cw,cs,ds,dw,fl,fr,ws,gm,gr,gs,hm,hr}N.exe`
and `game\chantelise.orig-{new,b,c,d,f}N.exe`; in `run\copies\{My Games\Chantelise test dir, Chantelisé, ゲーム, plain, somewhere else}\` the two programs; in `run\` the tools `d3dprobe.exe`, `chfdbg.exe`.
All copies are deleted.

What Windows wrote down about them (left as found; nothing outside our folders was removed but the `%LOCALAPPDATA%\chantelise-foss` our own program made):

| record | how much |
|---|---|
| `AppCompatFlags\Layers`, HKCU and HKLM | the 4 entries under "Faults", 2 |
| `HKCU\...\Internet Explorer\LowRegistry\Audio\PolicyConfig\PropertyStore`, the mixer mute we set, per exe path | 127 |
| `HKCU\Software\Classes\Local Settings\...\Shell\MuiCache` | 161 values |
| `C:\ProgramData\Microsoft\Windows\WER\ReportArchive`, crash reports of 2026-12-23 | 62 folders, 3 MB |
| `%LOCALAPPDATA%\CrashDumps`, full dumps of our crashed test processes, 04:13 to 04:19 | **10 files, about 1.8 GB** (safe to delete) |
| Application event log | the crashes' entries |

None: DirectInput keys, GameConfigStore entries, `Compatibility Assistant` values.

The exclusive full-screen runs under the compatibility layer, and the device probe, changed the display's mode well over a hundred times: open windows may have been moved or resized by Windows.
The runs were made between 03:20 and 06:20, with a check before each that nobody had used the machine and no recorder ran; none was refused.

## Does memory grow? (E and orig, the two 15-minute sessions)
Private memory at the same places, MB (`stats.tsv`, one sample every 5 s). Under wine ours had grown more than the original over 21 minutes, in jumps, one run each (`product-tests.md`); here the distance stays:

| | first second | first map | map 9 | map 11 | map 26 |
|---|---|---|---|---|---|
| ours | 220 | 391 | 401 | 394 | 398 |
| orig | 159 | 324 | 353 | 345 | 342 |
| more | 61 | 67 | 48 | 49 | 56 |

No leak: ours starts with about 60 MB more (its own stacks, tables, the port's code) and keeps that. It takes 29 % more of the processor (231 s against 179 s in 15 minutes); likely the port's x87 code with every float stored, not measured apart.
