# `chante.ini`

Windows INI file beside the exe, read once at start-up with `GetPrivateProfileIntA` (`settings_load()` `0x4643f0`, `src/boot.c`), so every value is an
integer and a missing key takes the default. The shipped `custom.exe` is evidently the program that sets it up. The default below is the code's, "shipped"
the value in this release's file where it differs.

## `[setup]`
| key | default (shipped) | effect |
|---|---|---|
| `winmode` | 1 | 1: in a window; else full screen |
| `screen` | 2 | 0: 640×480, 1: 800×600, 2: 1024×768, anything else: 1280×960 |
| `fps` | 0 | 0: 60 pictures a second; 1: 30; 2: 20. The game runs 60 ticks a second in each (1, 2 or 3 per picture). Do not use other values |
| `dispfps` | 1 | **0** shows the frame-rate counter at the bottom right |
| `windowpos` | 0 | nonzero: the window (not full screen) opens at `winx`, `winy`, and where it was closed is written back there |
| `winx`, `winy` | 0 | the window's position |
| `usefog` | 0 | **1 turns fog off** (the maps' fog is on otherwise) |
| `usemipmap` | 0 | handed to D3DX as the number of mip levels of model textures: 0 = all; **1 = none** (and the mip filter is off) |
| `texlevel` | 0 | 1 or 2: loose model textures at half or quarter size. Higher values read past the table |
| `texmode` | 0 | stored; no instruction of the exe reads it |
| `mapmode` | 0 | the same |
| `demomode` | 0 | the same |
| `easydisp` | 0 | nonzero: barrels, torches and candlesticks use models without animation and vanish at once when struck down; the torch's two glows are left out |
| `bgnodisp` | 0 | nonzero: no sky model, sky effect or sun flare (the place of kind 40 keeps the effects) |
| `pfnouse` | 0 | 1: no render-to-texture screen effects (the pause blur becomes a plain veil) |
| `sfnouse` | 0 | 1: no after-image and no cross-fade ([../engine/rendering.md](../engine/rendering.md#special-things)); the hit stop stays |
| `demoskip` | 0 | nonzero: two of the story's scenes, (5, 12) and (5, 15), are skipped |
| `fontmode1` | 0 | 1: message words in a Windows font |
| `fontmode2` | 0 | 1: all text through a Windows font (the name in the code, `JAPANESE`, is a guess at its purpose) |

## `[config]`
| key | default | effect |
|---|---|---|
| `se`, `mu` | 9 | 0..9. Read, and written back on exit; the volumes that are heard come from `save.dat` |

## `[debug]`
| key | default | effect |
|---|---|---|
| `camfree` | 0 | stored; no instruction of the exe reads it |

## `[option]`: the controls
44 keys `pad` + row + column: `pad00`..`pad09`, `pad010`, then the same for rows 1, 2, 3. How they become buttons: [../engine/system.md](../engine/system.md#input).

- **Row:** 0 and 1 are two sets of bindings for player one, 2 and 3 for a second input player. The keyboard is read for rows 0 and 1 only; game
  controllers for all four.
- **Column:** 0 up, 1 right, 2 down, 3 left, 4 button 1 (attack, confirm), 5 button 2 (jump, cancel), 6 button 3 (magic), 7 button 4 (camera),
  8 button 5 (pause), 9 and 10 buttons 6 and 7 (turn the camera).

| value | input |
|---|---|
| 0 | nothing |
| 1..4 | arrows up, right, down, left |
| 5..9 | right Shift, right Ctrl, Space, left Shift, left Ctrl |
| 10..13 | numeric pad 8, 6, 2, 4 |
| 14..39 | the letters A to Z |
| 40 + 22·n + s | switch s of controller n: 0..3 hat or stick up, right, down, left; 4..19 buttons 1..16; 20, 21 the third axis to either side |

Built-in defaults: row 0 = `1 2 3 4 39 37 16 35 36 14 32` (the shipped file has the same), row 1 = `40`..`50` (the shipped file differs in columns 8 to
10), row 2 = all 0, row 3 = `60`..`70` (the shipped file sets it to 0; the numbers look like a second controller from a time when one had 20 switches: with 22 they start at
the first one's triggers). Enter always counts as button 1 and Backspace as button 2. Quirk: for the keyboard, columns 9 and 10 are only honoured if column 8 of the same row holds
a keyboard value or 0 ([engine-quirks.md](../findings/engine-quirks.md) 32).
