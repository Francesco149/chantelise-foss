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

## Faults found, all answered but the first as noted

| fault | in | orig | now |
|---|---|---|---|
| `winmode=0` crashes before the first picture | A | the same | gone from C on: the display's mode is never changed |
| a system thread's fault broke the main thread's lists ("gates: .. outside its function") | A | has none | fixed in B |
| Direct3D jumps to 0 on a thread of its own while it takes a 16-bit screen: silent death | A, B | **the same** | only with a compatibility layer; from C on nothing takes the screen |
| the borderless window read all black in about half the captures | C | cannot do the mode | fixed in D |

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

## Full screen as a window over the monitor (`winmode=0`)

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

## Starts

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

(C's two further starts did not run: the file had been removed.) With the old name, under Windows' own `DWM8And16BitMitigation`, neither a window nor our full screen showed anything.

### Time to the window and to the title (test 6)
Medians in seconds from the start of the process, 10 starts each; "new file" = its first start ever.

| | window | title |
|---|---|---|
| ours D, new file | 0.87 | 2.09 |
| orig, new file | 0.18 | 1.40 |
| ours D, again | 0.79 | 1.44 |
| orig, again | 0.11 | 0.62 |

Ours is 0.7 to 0.8 s later: before its window it reads and hashes the 35 MB `chantelise.exe` (not measured apart).

## 1. Saves, both ways (A)
Slot 1 of three saves: early (5 min, town), middle (2 h 14 min, world map), late (2 h 51 min, town). Per save: ours loads S, goes through the door or exit, saves from the pause menu (A); orig does
the same from S (C); orig loads A and saves (B); ours loads B. 12 runs, all ended with exit code 0 (`windows-saves.sh`, `savecmp.py`).

| save | the way | ours A against orig C | A against orig's re-save B |
|---|---|---|---|
| `aa25900bf456931e` | town: Aira's door and back, south exit, world map | play time only (18932 / 18914 ticks) | play time only |
| `d0d3c04fae1659b7` | world map: into the town, Aira's door and back | play time only | play time only |
| `f110433238e75ecb` | town: south exit, world map, a Practice Mode stage | **equal, 0 bytes** | play time only |

A against S differs in what the way changed (place saved at, the pendant's mark) and in the three volumes the test cleared. Pictures of each step: the same in both (the shopkeeper's greeting is drawn
at random; with "Coming, coming!" she walks in later).

## 2. Minimise, another window in front, windowed (A)
| when | ours | orig | seen |
|---|---|---|---|
| in the field, 3 s each | 1 run | 1 run | minimised: 0 frames in 3 s; restored: 60.3 a second; covered and uncovered: 60.0; she walks after; pictures equal |
| minimised while a map loads | 3 | 2 | all loaded (`loading=1` when minimised), then 60 fps and walking |
| another window in front while a map loads | 3 | 2 | the same |

## 4. The opening movie (A and orig, one run each)
| | ours | orig |
|---|---|---|
| starts after the title is ready | 65.6, 64.6, 65.7 s | 65.8, 64.6, 65.7 s |
| x (button 2) | plays on | plays on |
| Return, z (button 1) | ends it | ends it |
| Escape | EXIT? box; "no" plays on | the same |
| played to the end | over after 228.2 s (file: 228.1 s) | the same |
| mixer | 1 session, muted | the same |

The idle counter starts again after each. The pictures of ours show the movie in the window. The game sets the movie's loudness from the MUSIC option (0 here), so it is silent twice over.

## 5. Window sizes, the Display menu, `windowpos` (E and orig)
`screen` 0..3 give clients of 640×479, 800×599, 1024×767, 1280×959 in both. The menu is the same in both (File: title, exit; Display: fix aspect ratio, scaling 50/100/150/200/300 %; Help: about);
every scaling item gave the same client size in both (at `screen=2`, 200 % and 300 % are cut to the desktop: 1536×1041, 1924×1041). Maximise (1920×1037), restore, a free size of 700×900: the same.
`windowpos=1`: the window opens at `winx`, `winy`, a moved window is written back (300, 150) and opens there again: both. Pictures equal; where one has a black edge the other has too once it lies as far
outside the screen (the windows open at cascaded places).

## 8. What a player meets (E)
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

The three "does not start" / "ignored" rows are fixed after E (UTF-8 paths and wide calls, branch `soak`; the log goes to `%LOCALAPPDATA%` where no game is); their repeat is below.
