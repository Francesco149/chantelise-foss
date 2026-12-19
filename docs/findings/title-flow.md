# Title → New Game flow, scene dword, input edges (2026-12-05)

Read from `$CHF_EPHE/decompiled-ida/steam/`, confirmed in rhost (`tests/scenarios/title-newgame`,
`--watch`, shots). Feeds the `rh_trace.c` anchors. Recettear names on these fns are crosswalk leads only.

## Scene dword `0x9b27284` (dispatcher `FUN_00459170`)

| value | handler | what (confirmed = seen in rhost) |
|---|---|---|
| 0 | `FUN_0047c650` | title (confirmed) |
| 1 | `0x440890` / `0x4076a0` (+ sub-flags `0x9b2728c..0x9b2729c`) | field / gameplay (confirmed: intro field + first dialogue) |
| 2 | `0x47dec0` | lead: entered when `0x9dc1014 == 3` and `0x9dc101c != 0` |
| 3 | `0x41b0c0` | lead: staff roll (title item id 3 starts it; crosswalk name) |
| 4, 7 | nullsub | — |
| 5 / 6 / 8 / 11 | `0x45ab90` / `0x479b50` / `0x477530` / `0x430e20` | leads (8: continuing a save whose slot byte `0x9c51770+slot·17068` ∉ {1,2}) |
| 9 | (pause, `0x4687a0` when `0x9dc1014 != 0`) | lead: entered when `0x9dc1014 == 3`, `0x9dc101c == 0` |
| 10 | `FUN_004678c0` | prologue text crawl (confirmed) |

A new game sets 1 at the start countdown's end, then 1 → 10 on the next tick (f85 → f86 in the
scenario); the prologue sets 1 again at its end. The first `rand()` draw is on that 0 → 1 → 10 step
(holdrand leaves the seed at f86).

## Title (`FUN_0047c650`)

- Menu items: id table `0x9e9f1d8[]`, count `0x9e9f1f4`, cursor `0x9e9f218`. Fresh install:
  `[0, 1, 2, 5]` = Start Game / Delete Saved Game / Options / Quit Game (screen-confirmed). Ids 3 / 4 / 6
  (staff roll, a gallery gated by `byte_9C5A95E` bits, a sound/event list) appear with clear data.
- Submode `0x9e9f208`: 0 main menu, 1 slot picker (3 slots, 58 px apart), 2 back from options, 3 options
  (leaving commits the save `0x464950`), 4 / 5 extras lists. Fade `0x9e9f204` ramps 0 → 10 into
  submodes 1/3/4/5 and back to 0; the main menu takes input at 0, a submenu at 10.
- Confirm on the main menu: `0x9e9f21c` counts 1 → 10, then the item acts (id 5 posts WM_CLOSE).
- Slot picker confirm: item ≠ 1 ⇒ `0x9b2741c = (slot empty)`, start countdown `0x9e9f200` 1 → 30
  (at 30: slot `0x9b272ac = 0x9e9f210`, fade out), then on fade end: `0x9b2741c == 1` ⇒ scene 1, map
  `0x9b272dc = 1` (new game); 2 ⇒ map `0x468770(42)`; 0 (existing save) ⇒ by the slot byte. Delete
  Saved Game (id 1) opens a yes/no box `0x9e9f220` (choice `0x9e9f228`, 0 = yes: clears + commits).
- **Opening movie** (answers the FRONT question): idle counter `0x9e9f1fc` +1 per tick on the main menu
  (reset by any cursor move); input is ignored from 3930, and at 3960 `chan_op.wmv` starts (`0x40b3b0`).
  So the movie plays after ~66 s of title idle, never on boot.

## Prologue (`FUN_004678c0`, scene 10)

Two crawls, chosen by `0x9b2741c`: **1** = the main story's opening (every new game: the title sets it when the chosen slot is empty; clock to 8,360; scenario
`opening-crawl` at natural speed); **2** = the opening of a second scenario (clock to 5,760), which starts on map kind 42 (`0x44c000`) instead of 1 (`0x4494b0`). The
title asks which one (`0x5325e4` 土の遺跡編 / `0x5325d8` 追憶の森編, `0x9e9f228` + 1). **Open: what makes it ask** (a new game in an empty slot of the cleared save does not).

Counter `0x9e6f6e8` +1 per tick, **+10 while 0x20 is held, +40 while 0x40 is held** (held mask, not an
edge); voice/sfx cues at fixed counts; > 8360 and fade done ⇒ scene 1 (`0x45fae0`). New-game path only
(`0x9b2741c == 1`); the other branch ends at 5760. The scenario holds 0x40: 233 ticks instead of 8360.

## Input edges (`FUN_00459170` head)

Per slot (10-byte stride from `word_9E6D7F8`): held `+0`, previous `+2`, press edge `+4`
(`held & ~prev`), autorepeat `+6` (held on change, then 13 ticks later and every 5 after: counter `+8` reloads 12 on a
change, counts down, fires at 0 and reloads 4; corrected 2026-12-08 from the port, was "every 4 after 12"). Game code tests the dword `0x9e6d7fc` = edge (low word) | autorepeat (high word): `0x10` confirm,
`0x20` cancel, `0x100` pause (scene ≠ 0), `0x40000` / `0x80000` up / down, `0x10000` / `0x20000`
right / left (autorepeat bits 0x4 / 0x8 / 0x1 / 0x2). Corrected 2026-12-05 (was "left / right"): `rd` on the title
Options page, held `0x2` lowers MUSIC 9 → 7 (`FUN_0047c650`: `0x20000` decrements, `0x10000` increments), `0x1`
raises it to 8; the poll `0x465850`'s default joystick map (`chante.ini` `pad10..13` = 40..43) sends POV 90° / +X
to held bit `0x1`, 270° / −X to `0x2`. Same bits as Recettear (openrecet `rd`: R = 0x1, L = 0x2).

## Anchors (`tools/rhost/rh_trace.c`)

`BOOT`, `SCENE<n>` (every scene change), `GAME_START` (0 → ≠0), `TITLE_RETURN`, `PROLOGUE_START` /
`PROLOGUE_END`, `TITLE_MENU_READY` (scene 0, submode 0, fade 0, no confirm delay / box / countdown),
`TITLE_SLOTS_READY` (submode 1, fade 10). In `title-newgame`: BOOT / TITLE_MENU_READY @1,
TITLE_SLOTS_READY @30, GAME_START @85, PROLOGUE_START @86, PROLOGUE_END @319.

## Real devices vs `--headless` (rhost, same day)

- `title-newgame` (1719 frames, field + first dialogue): `det` PASS on Windows real, wine real, and
  `--headless` on both; headless `state_sem` equal across hosts **and equal to Windows real devices**
  (`headless-check` PASS) after two fake-device fixes measured on this scenario: vertex shader handles are
  `(index << 1) | 1` = 3, 5, 7… on Windows d3d8 (the fake said 0x10003…; wine says 0xf0000000 + n), and
  a D3DPOOL_DEFAULT render target's `GetDesc` reports `Size` 0 (the fake said 0x300000).
- Wine real devices differ from Windows real only in what wined3d answers (caps, shader handles): the
  reference stays the Windows box.
- wined3d maps its objects inside rhost's DEV quarter `0x40000000..0x50000000` when not headless; that
  range is ours only under `--headless` (`rh_is_det_addr`), else real-device pointers there read as
  deterministic and `det` failed on them.
- Windows: the real `IDirect3D8::CreateDevice` faults (eip 0, E_FAIL in ebx) before tick 1, so far always
  in r0 of the first batch after staging a new binary (4 times). `rhost.py` reruns such a run (logged
  `[infra: …]`); `rh_pin.c` also serializes CreateDevice across rhost processes (did not prevent it).
