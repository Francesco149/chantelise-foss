# Dialogue: event message window, speech bubble, anchors (2026-12-05)

Read from `$CHF_EPHE/decompiled-ida/steam/`, confirmed in rhost (`--live` per-tick reads on `title-newgame`,
scenario `tests/scenarios/intro-event`, shots). Feeds the `rh_trace.c` anchors.

## Event script (cutscenes in the field)

- Runs while `0x9b2728c == 1`: the dispatcher `FUN_00459170` calls `FUN_0045ada0` (scenes 0 / 1 / 3) and
  clears the flag when it returns 1. `FUN_0045ac00` = event init (clears the state below, `0x9e0bfd0 = 0`,
  `0x9e0bfd8 = −1`).
- Script = table of 12-byte `{fn, a, b}`; **pointer** at `0x52a184` (IDA shows `off_52A184[3*i]`: it is
  `[ptr + 12·i]`), index `0x9e0c174`. Runs only when the wait timer `0x9e0c310 ≤ 0`; per entry `fn(a, b)`:
  0 = stay, 1 = next entry same tick, 2 = next entry next tick, 3 = event done.
- Sub-steps per tick: 1, 2 while 0x20 held, 8 while 0x40 held (fast-forward: timers, reveal, fades).
- Opcodes seen: `0x45c220(row, n)` post message (rows `n` from `row`, −1 = continue after the last;
  `0x9e0bb3c = 0`, `0x9e0bb40 = 0`, `0x9e0c30c = 1`, history push, `0x9e0bfd0++`); `0x45c1d0` **wait for
  confirm**; `0x45c280` hide the window (`0x9e0bfd8 = −1`); `0x45c2e0(n)` wait n ticks (`0x9e0c310`).
- `0x9e0bb4c ≠ 0`: `FUN_0045ada0` returns 1 at once (pause).

## Message window (`FUN_0045b270` draws)

- Rows: SJIS strings `byte_9DCD238[256·(0x9e0bfd8 + i)]`, `i < 0x9e0c170`; drawn at (32, `0x52a1e8` + 24 + 30·i)
  through the row sink `FUN_0040a750` with budget `0x9e0bb3c · 0x52a190 · 1/32` chars (`docs/findings/screen-text.md`).
- Reveal counter `0x9e0bb3c`: the **draw** sets it to 1 on the first frame after a post (`0x9e0c30c == 1`);
  `FUN_0045ada0` then +1 per sub-step, 2048 on a confirm edge (0x10 in edge | autorepeat) = full reveal.
- Input counter `0x9e0bb40`: +1 per sub-step once the reveal started. `0x45c1d0` returns 0 while
  `< 15`; then any of 0x20 / 0x40 **held** advances, or a confirm edge (sfx 324). A confirm before 15 only
  completes the reveal (live: f1424 BB40 = 11 → BB3C 2048, script stays).
- [chantelise] The "revealed?" sum `unk_9DC3E18[]` (chars drawn per row) is zeroed by the draw right after
  each row, so `FUN_0045ada0`'s `sum ≥ 0x52a190 · BB3C` test only holds at BB3C ≤ 0: the 15-tick guard counts
  from the reveal start, not its end. Same pattern in the bubble (`0x57cdac[]` only written on the fontmode path).
- Log: up / down while a message shows browses the history (`0x9e0c16c` cursor, −1 = live; entries
  `0x9e0bfdc[] / 0x9e0c178[]`); confirm returns to live. The script does not run while browsing.

## Speech bubble (`FUN_0040a800` draws, `FUN_004076a0` ticks)

- `FUN_00407070(x, y, ?, text)` opens a line: age `0x57cdd8 = 1`, rows split at `<` (+3 chars skipped) into
  `String` `0x57c9a4[row][256]`, count `0x57cdc4`, pos `0x57cda4 / 0x57cda8`; sfx 372 (first) / 370.
  `0x57cddc` = open-fade counter (kept across lines). `FUN_00407140` starts the close countdown `0x57c9a0`
  1 → 10, then age = 0. `0x57cdd4 == 1`: auto-close at age 180. Reveal speed `0x57cde8` if ≠ 0.0, else
  `{16, 32, 1024}[text speed 0x9c5a958]` / 32 chars per tick from age 10. Callers: 12 fns with fixed lines.

## Anchors (`rh_trace.c`)

`EVENT_START` / `EVENT_END` (`0x9b2728c == 1`), `DLG_SHOW` (history count `0x9e0bfd0` grows with a window
shown), `DLG_READY` (event on, window shown, timer done, log closed, not paused, `0x9e0bb40 ≥ 15`, opcode
`0x45c1d0`: a confirm edge now advances), `DLG_CLEAR` (`0x9e0bfd8` → −1 during the event), `BUBBLE_OPEN` /
`BUBBLE_CLOSE` (`0x57cdd8` ≠ 0). `intro-event`: EVENT_START @1219, 19 × (DLG_SHOW, DLG_READY 14 ticks later),
EVENT_END @1773, BUBBLE_OPEN @1823.

## volatile.txt: glyph textures

`dword_9E6D824[200]` (`0x9e6d824..0x9e6db40`, `memset 0x320` in `FUN_00466470`) = the glyph cache's
texture pointers (`FUN_00466ee0` creates / releases them on demand). Real devices: d3d8 objects (run-varying);
headless: fake-device pointers in the DEV quarter. Slots fill as new glyphs appear (the bubble's took
slots 38..64), so the whole table is masked, not just the slots one scenario touched.
