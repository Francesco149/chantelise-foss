# The product under wine: long play, loads, saves, movie, screen, closing (2026-12-23)

`chantelise-standalone.exe` against the original (`chantelise.unpacked.exe`), same wine 11.23 on maximus, same prefix, own X server (Xvfb + openbox), no sound, same keys.
Scripts: `tools/standalone/play/` (each has a usage line). A fault counts as ours only when the original does not have it.

**Exe under test:** A, B, E, F sha256 `8a7f692c..`; C and D `db5c467a..` (same game code, built with Nix's extra flags). **The fixed candidate** `9e55fb7b..` (`candidate3.exe`: the loader
lends its turn while the system reads an `.x` file, the empty image is not wiped again, full screen a window over the monitor, D3DX's SSE2 maths): [below](#the-fixed-candidate). **Later builds** `fa90be62..` (`candidate4.exe`, names of files), `ea380a8f..` (`candidate5.exe`, the full screen enlarged with a linear filter), `4201f163..`
(`candidate7.exe`, the bars): [below](#later-builds).

**How it was played:** `keys.py` presses real keys (XTEST) and reads what is on screen from the process' memory (both programs map the game's data at the same
addresses), so no run depends on guessed delays. "Longest frame" = longest time without the frame counter `0x9e6e024` moving, sampled every 3 ms, the same for both.

## Faults

Ranked by how much a player would mind. No crash, hang, box or lost save of ours was seen in anything below.

1. **Fixed in `9e55fb7b..`** (22 ms at most on the same loads). **The loading sign freezes on big maps (ours only).** While the system parses a large `.x` file the main thread draws nothing: up to **1.4 s** here; the original keeps drawing (its longest frame
   on the same loads: ~20 ms). The load takes as long in both. `heavy.py`, the last stage of each ruin, load average ~8, one run each:

   | map | ours: load / longest frame ms | original |
   |---|---|---|
   | 7 | 1667 / **562** | 1633 / 21 |
   | 14 | 1582 / **803** | 1815 / 21 |
   | 21 | 1684 / **866** | 1667 / 19 |
   | 28 | 2885 / **1412** | 2732 / 20 |
   | 36 | 2084 / **951** | 1982 / 19 |

   Every wait over 250 ms in A's logs (9 of 9) reads the same: `loader 00458880: .. the main thread waited .. at most (before xobj_parse@402bf0 model_open@402820 ..)`. Cause as `tools/standalone/README.md`
   "The two threads" has it (the loader gives its turn back only on entering a port function; it says ~0.1 s). Lead, not tried: give the turn away round the system's `.x` calls in `src/xfile.c`, as round `Sleep`.
2. **Fixed in `9e55fb7b..`** (671 MB after the title; original 662). **~155 MB more memory than the original (ours only), constant.** Resident after the title: ~880 MB against ~722. The whole difference is the game's image `0x400000..0xbee7000`: 187 MB resident in
   ours, 40 in the original (`/proc/PID/smaps`). Read from the code, not tried: `retail_map()` (`tools/rhost/retail_map.h`) finds the range taken by its own image and `memset`s all of it to 0.

3. **Fixed in `4201f163..`** **Full screen: what another window drew on the black bars stayed there** (ours only; found in `fa90be62..` and `ea380a8f..`). After Alt+Tab under openbox (no compositor) the switcher's white
   frame stayed at x = 0..5, 1914..1919 and along the top beside the picture, with the pause menu open too, until a minimise and back; all four `screen` sizes on 1920x1080. The fix's author measured
   6,184 such pixels before and 0 after (`screen.py`, full screen, `screen=0`); not run again here.

Faults the original has as well, so not counted as ours: resident memory grows by ~2 MB a minute of play and had not levelled off after 47 min (B); full screen in a mode the screen lacks crashed
both at start (E, the product fixed since); closing during a load can crash the original (F).

## A. Loads

`loads.sh`: 12 starts of each program; per round: title, slot, (every 2nd round) Aira's shop and out, the town's south edge, world map, a stage in Practice Mode (place and row go round),
run, swing, jump, cast, pause → World Map, town, pause → Return to Title. The save changes each round (all 8). Another job's corpus runs shared the machine (load 10..25 on 20 threads):
times of both programs carry that.

| program | loads | whole rounds | load ms: median / 95% / most | longest frame ms: median / 95% / most | crashes, hangs, boxes |
|---|---|---|---|---|---|
| ours | 407 | 47 | 51 / 1199 / 4347 | 20 / 104 / 1482 | 0 |
| original | 445 | 52 | 51 / 914 / 8507 | 19 / 37 / 173 | 0 |

| into | ours n, ms (median / most) | ours longest frame (median / 95% / most) | original n, ms | original longest frame |
|---|---|---|---|---|
| a map (field) | 140, 900 / 4347 | 87 / 554 / 1482 | 153, 749 / 8507 | 22 / 42 / 173 |
| pause menu | 97, 34 / 186 | 19 / 40 / 52 | 106, 50 / 298 | 19 / 54 / 124 |
| shop | 25, 53 / 179 | 21 / 31 / 41 | 27, 65 / 114 | 19 / 43 / 48 |
| title | 47, 49 / 184 | 19 / 22 / 32 | 52, 34 / 187 | 19 / 27 / 79 |
| world map | 98, 47 / 201 | 19 / 23 / 33 | 107, 34 / 173 | 19 / 20 / 45 |

The product's own log: 407 `loader` lines, waited at most: median 5, 95% 94, most 1472 ms.
5 of the 24 starts ended early on a mistake of the scripts (a world map route, a Practice row not listed): the same stop in both programs, fixed in the scripts, their loads counted.
The map pictures taken along the way (13 of ours) show the maps drawn.

## B. One long session

`tour.py`, save `f1104332..` (after the credits), one session each, 47 min, both started at the same time the first time: every stage the save lists in Practice Mode (31), the town and Aira's shop, the forest,
the pause menu's pages, the title and a load now and then; in each map 10..35 s of running, swinging, jumping, dodging, casting and locking on.

| | ours (second run) | original | ours (first run, 27 min) |
|---|---|---|---|
| stages entered / maps seen | 81 / 32 | 75 / 32 | 42 / - |
| loads; ms median / 95% / most | 355; 46 / 1067 / 2700 | 318; 52 / 1716 / 6665 | 183; 50 / 2331 / 14789 |
| frames a second, per minute: median / least | 59.4 / 57.0 | 60.0 / 38.4 | 58.9 / 38.2 |
| longest frame of a minute: median / most, ms | 90 / 1342 | 37 / 282 | 113 / 1410 |
| stalls over 250 ms outside a load (but the start's ~1 s) | 3 (0.32..0.45 s) | 2 (0.27, 0.28 s) | 3 (0.29..0.51 s) |
| handles (Windows), after the start → end | 105 → 105 (max 106) | 104 → 104 | 105 → 105 |
| threads / descriptors (Linux) | 51..52 / 111..115 | 51 / 110 | 51..52 / 111..115 |
| resident MB, minute 1 → last | 876 → 989 | 722 → 913 | 880 → 955 |

Resident MB every 5 min (minute 1, 6, 11, ..):

    ours      876 908 909 935 945 947 966 957 969 986  (989)
    original  722 753 757 778 798 799 814 870 869 883  (913)
    ours 1st  880 905 920 935 957 953

- **Memory:** both grow, the original faster; medians of each 10 min: ours 910, 928, 947, 959, 978; original 754, 776, 793, 864, 880. Not levelled off. Not looked into which part grows.
- **Stalls:** two of the original's and two of the first run's fell at the same instants (1471 s, 1530 s), so the machine's; the second run's three (at 280 s, map 6) had nothing beside them to compare.
- **Frame rate:** the same when run side by side (first run: 58.9 against 60.0, least 38 both, the machine's other jobs); the second run had a quieter machine.
- The first run of ours ended at 26.6 min: the kernel's OOM killer, `chf.slice` (9 GB, shared) full with another job's `rhost.exe`; ours held 950 MB under its own 2000 MB cap. Not a fault of the
  program; repeated in full. The 14.8 s load in it (6.7 s in the original at the same moment) is from that squeeze.
- Looked at: 40 pictures of maps along the way, nothing odd in either (not compared pixel for pixel).

## C. Saves, both ways

All eight saves of `$CHF_EPHE/saves`, 4 runs each (`saves.sh`), 32 runs: ours loads S and saves → A; the original loads S and saves → C; the original loads A and saves → B; ours loads B.

| compared | differs |
|---|---|
| S → A (ours saved) | play time only (`+0x8`, 8 of 8) |
| A vs C (the same act by each program) | play time only, 0..59 ticks (the two runs' timing); 2 pairs identical byte for byte |
| A → B (the original saved what ours wrote) | play time only |
| loading B in ours, no save | file unchanged (8 of 8) |

Seen (all 32 pause menus and 32 first pictures looked at): HP, attack, defence, magic, money, play time, equipment and the place loaded into (town 7, world map 1: `d0d3c04f..`) agree
across the four runs of each save. No fault.

## D. The opening movie

Idle at the title, save `aa25900b..`. Ours and the original, same in every line:

| way | runs (ours / orig) | seen |
|---|---|---|
| start | 6 / 6 | 65.8..66.1 s after the title was ready (3960 ticks); the game's frame counter stands while it plays |
| let it end | 1 / 1 | ran 228.4 / 228.5 s (file: 228.1 s), title and menu came back and answered. Pictures at 3, 10, 30, 60 s match |
| Return | 1 / 1 | ends it at once; `z` does too (4 / 4 in the runs below) |
| `x` (cancel) | 1 / 1 | does **not** end it |
| Escape | 1 / 1 | the "Do you really want to quit?" box, as at the title; No: the movie goes on |
| window's close button | 1 / 1 | the box; Yes: exit 0, no process left |

## E. Full screen, window sizes, away and back

16 runs: ours and the original × (window, full screen) × `screen` 0..3 (`screen.py`): title, load a town save, walk, minimise and back, Alt+Tab away and back, pause menu, minimise in it,
back to the title, load again. All 16: walks after each return, pictures right (all looked at), exit 0, `RESULT status=ok`.

- Full screen needs an X server whose mode is the game's (`PLAY_XSCREEN`): Xvfb offers one mode. There the Direct3D device **was** lost on leaving (`0x52a168` = 0) and came back, both programs, all
  four sizes. In a window it is never lost.
- Frames drawn while minimised (3 s): 1 or ~180, either way for both programs (timing of the window manager's messages): not a difference.
- **Not ours, both crash at start:** full screen where the screen does not offer the mode (tried: `screen=2` on a 1280×1024-only server). Original: page fault reading 0 at `0x464ee7`; ours:
  `c0000005` at `screen_textures@464ec0`+0x1f, the same place, with our message box. 1 run each. (The product no longer takes a display mode: see the repeat with the final exe.)

## F. Closing at awkward moments

`close.py`: the window's close button (or Escape at the title, or File → Exit) at a chosen moment, then Yes (or No, go on, quit later). Save `2fd5b0f0..`.

| moment | runs each | ours | original |
|---|---|---|---|
| start of the program (white window) | 11 | 11 clean | 11 clean |
| during the load of a saved game | 13 (incl. answer 4 s later; answer No) | 13 clean | 12 clean, **1 crash** (page fault writing at `0x4c62a8`, the heap's allocator) |
| during the load of a stage from the world map | 13 (incl. late, No) | 13 clean | 11 clean, **2 crashes** (`0x483bb2` reading 0, D3DX; one inside a wine DLL) |
| shop loading, title fade after the slot, fade-in, pause menu blurring in, pause menu, a menu page (also No), Return to Title under way, standing in the field, Escape at the title, File → Exit | 1 | all clean | all clean |

Clean = the box came up, exit code 0, no process of the game left, ours also `RESULT status=ok reason=game-exit`. The original's three crashes still ended with exit 0 (wine's fault report on
stderr): they are the loader thread dying while the main thread tears down, the race `tools/standalone/README.md` "The two threads" describes. Ours gives the threads turns and had none in
49 closes, 26 of them during a load.

## The fixed candidate

`9e55fb7b..`. **Heavy loads** (`heavy.py`, one game at a time, a gate beside it; load average 4.7..7.4 at the end of each run), longest frame ms (load ms):

| map | candidate, 2 runs | original | `8a7f692c..`, same quarter hour |
|---|---|---|---|
| 7 | **22** (1685), **22** (1635) | 22 (1448) | 554 (1586) |
| 14 | **22** (1499), **22** (1502) | 19 (1398) | 736 (1481) |
| 21 | **19** (1481), **19** (1501) | 19 (1367) | 776 (1451) |
| 28 | **22** (2499), **19** (2484) | 19 (2416) | 1244 (2418) |
| 36 | **19** (1881), **22** (1831) | 19 (1747) | 843 (1801) |

The product's log, the same runs: the longest wait of a load 58 ms, every other under 6.

**Memory** 5 s after the title menu is up, 3 starts each, resident MB (of which the game's image `0x400000..0xbee7000`): candidate 672, 671, 670 (39, 39, 38); original 658, 665, 662 (34, 38, 35);
`8a7f692c..` 820, 819, 820 (187).

## Later builds

Window unless said; full screen is `winmode=0` on a 1920x1080 X server. The original's figures are those of A..F.

| test | build | result |
|---|---|---|
| loads (`loads.sh`, 4 rounds) | `fa90be62..` | 33 loads, no crash, hang or box; ms median 48, most 950; longest frame median 19, 95% 24, most 71; the log's longest wait 59 ms |
| closing (`closes.sh`, ours) | `fa90be62..` | 48 of 48 clean (boot, saved game's load and stage's load 10 more times each) |
| screen modes (`screens.sh`, ours) | `ea380a8f..` | 9 of 9 clean: window and full screen × `screen` 0..3, and `screen=2` full screen on an 800x600 server; no device lost; all pictures looked at (also 9 of 9 clean with `fa90be62..`) |
| closing in full screen | `ea380a8f..` | 10 of 10 clean: load (4), field, pause, Escape at the title, and No during a load, in the field, in the pause menu. The quit box lies over the picture every time |
| 21 min of `tour.py`, window | `fa90be62..` | 35 stages, 32 maps, 153 loads, clean exit; fps median 60.0 |
| 21 min of `tour.py`, full screen, `screen=0` | `ea380a8f..` | 36 stages, 32 maps, 156 loads, clean exit; fps median 59.5 |

- **The enlarged picture** (`screen=0` on 1920x1080): 1440x1080 at x = 240, black on both sides; against the window's picture scaled up, the best match is at no shift (mean difference 7.1 of 255,
  8 would be 2 px off; a compare across two runs, so coarse).
- **One slow load** in the full-screen session: map 9 took 9.5 s (8.6 s of processor; the picture kept moving, longest frame 50 ms). The same load took 0.8..1.1 s in three other sessions and the
  original's; the machine was busy (load ~18). Not repeated, not explained.

**Memory over a session**, resident MB, the same measure as B (the original: its first 21 min there):

| | minute 1 | 6 | 11 | 16 | 21 | grown in 21 min | grown to the 31st stage |
|---|---|---|---|---|---|---|---|
| original | 722 | 753 | 757 | 778 | 798 | 76 | 60 |
| `8a7f692c..` (B) | 876 | 908 | 909 | 935 | 945 | 69 | 62 |
| `fa90be62..` window | 731 | 769 | 775 | 808 | 860 | 129 | 63 |
| `ea380a8f..` full screen | 773 | 888 | 897 | 910 | 915 | 142 | 143 |

Both new sessions ended with more growth than the original. In the window it kept pace to the 31st stage (63 against 60) and then added 68 MB in four stages (15 in the original). In full screen
+86 MB came at once with the 9th stage (map 7) and stayed; from minute 6 on it grew 27 MB (original 45). The same step at map 7 came and went again in a first, cut-off full-screen session
(819 → 788). One run each, and which part grows was not looked into. Handles 105..106 from the start to the end, threads and descriptors as before.

The first full-screen session stopped at 12 min on the script's fault: a swing at the forest's merchant opened his shop, which `events()` did not leave (fixed).

## Not tested
A pad (needs an input device the whole machine would see); Windows; sound (a null ALSA device: the game runs, nothing is heard); vertical sync and frame pacing as a player sees them
(Xvfb, software GL); a real monitor's mode changes.

## Folder names (2026-12-23)
Found on Windows (code page 1252): in a folder named `ゲーム` the original starts, loads and saves; ours said the game is not there. Our own paths went through the `*A` calls, which lose
letters the code page has not; the original names its files relative to its folder. Also: a path that is no folder was cut at its last part, so the log landed in the folder above. Fixed: our
paths are UTF-8 and go through the `*W` calls (`rh_product.c` "names of files"); the game is told its path as the system would (`?` for a lost letter); where no game is, the log goes to
`%LOCALAPPDATA%`. `tools/standalone/play/folders.sh` (wine): 10 of 10 cases with the fix (beside the exe, as an argument, in the ini as UTF-8 with and without a mark or in the code page,
no game, a wrong path); the build before it fails in every case with such a folder.
