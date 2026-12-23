# The product on a real Windows desktop (2026-12-23)

`chantelise-standalone.exe` beside the original (`chantelise.unpacked.exe`) on cutestation: Windows 11 26100, GeForce RTX 5060, 1920×1080 at 144 Hz. Driver: `tools/standalone/play/windows.py`
and `windows.ps1` (a copy of the game in `C:\chf-product\game`, silent: the save's three volumes at 0 and the process muted in the mixer). "Ours" / "orig" below. Pictures were looked at.

**Two builds were tested.** `8a7f692c..` (the gate's, on `master`): tests 1 to 4 and the two faults. `19a01235..` (branch `fix`, `3a4f808`): the faults' re-test and tests 5 to 8.

## Faults

### 1. `winmode=0` does not start, in the original either
All four `screen` values, both builds, one start each: c0000005 before the first picture (ours: a box naming `00234f9f` = `screen_textures+0x1f`; orig: ends silently, offset `0x64ee7`, the same
`FUN_00464ec0`). The game asks for an R5G6B5 full-screen device (`FUN_00464c90`); this card lists 140 modes, all X8R8G8B8, none R5G6B5. A probe with the game's parameters: `CreateDevice` in R5G6B5
`8876086c` (four sizes, COPY and DISCARD), in X8R8G8B8 `00000000`. `CheckDeviceType` says yes to both, so it does not tell. `device_make()` returns 1 without a device.
The desktop was never switched; it stayed at 1920×1080.

With Windows' own "reduced colour mode" for the process (`__COMPAT_LAYER=16BITCOLOR`, nothing written to the system) the original runs full screen.

### 2. Under "reduced colour mode", ours stopped at start: "gates: 0x47b35c outside its function"
Build `8a7f692c..`, `screen=0`: 5 of 12 starts fatal (the box names `0x47b337`, `0x47b35c` or `0x430367`); `screen=2`: 0 of 4. Orig: 0 of 3. In the fatal starts the log had three lines
`exception c0000005 at eip=00000000` and `crt_unhandled@4ceba6` among the port functions being run.
- The first of them happens in the original too: `d3d8.dll+0x128fb` calls 0, and Direct3D catches it (orig 3 of 8 starts, ours 5 of 18, with a pass-through `d3d8.dll` that logs; removed after).
- A debugger hides all of it (0 in 22 starts); with the pass-through `d3d8.dll` no start was fatal.
- Cause (found from these logs, reproduced under wine): on a thread of the system's own, Windows asks the game's filter `0x4ceba6` about the fault; our trampoline has one state per process.
  Fixed in `3a4f808`.
Repeat: `CHF_PRODUCT_EXE=.. tools/standalone/play/windows-fs16.sh 20 0`.

## 1. Saves, both ways
Slot 1 of three saves: early (5 min, town), middle (2 h 14 min, world map), late (2 h 51 min, town). Per save: ours loads S, goes through the door or exit, saves from the pause menu (A); orig does
the same from S (C); orig loads A and saves (B); ours loads B. 12 runs, all ended with exit code 0 (`windows-saves.sh`, `savecmp.py`).

| save | the way | ours A against orig C | A against orig's re-save B |
|---|---|---|---|
| `aa25900bf456931e` | town: Aira's door and back, south exit, world map | play time only (18932 / 18914 ticks) | play time only |
| `d0d3c04fae1659b7` | world map: into the town, Aira's door and back | play time only | play time only |
| `f110433238e75ecb` | town: south exit, world map, a Practice Mode stage | **equal, 0 bytes** | play time only |

A against S differs in what the way changed (place saved at, the pendant's mark) and in the three volumes the test cleared. Pictures of each step: the same in both (the shopkeeper's greeting is drawn
at random; with "Coming, coming!" she walks in later).

## 2. Minimise, another window in front (windowed)
| when | ours | orig | seen |
|---|---|---|---|
| in the field, 3 s each | 1 run | 1 run | minimised: 0 frames in 3 s; restored: 60.3 a second; covered and uncovered: 60.0; she walks after; pictures equal |
| minimised while a map loads | 3 | 2 | all loaded (`loading=1` when minimised), then 60 fps and walking |
| another window in front while a map loads | 3 | 2 | the same |

## 3. Full screen
Impossible on this card without the compatibility layer in `8a7f692c..` and in the original (fault 1). With `16BITCOLOR`, `screen=2` (ours and orig) and `screen=0` (orig): title, load, walk, minimise
(desktop back at 1920×1080), back (the game's mode again, 60 fps), another window in front and back, quit; afterwards 1920×1080×32 at 144 Hz.
