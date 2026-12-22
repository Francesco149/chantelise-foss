# Dialogue: addresses of the event runner, the message window and the bubble (2026-12-05, cut 2026-12-22)

How events run and are drawn: [../engine/events.md](../engine/events.md). The script language: [../formats/event-scripts.md](../formats/event-scripts.md). Here: what the tools need beside them (the state behind
the `rh_trace.c` anchors, the commands' handlers) and what was seen live (`title-newgame`, scenario `tests/scenarios/intro-event`).

## State of a running event

| address | what |
|---|---|
| `0x9b2728c` | event flag: 2 loading, 1 running |
| `0x52a184` | pointer to the table of 12-byte `{fn, a, b}` (IDA shows `off_52A184[3*i]`: it is `[ptr + 12·i]`); index `0x9e0c174`. `fn` returns 0 stay, 1 next entry in this tick, 2 next entry next tick, 3 event done |
| `0x9e0c310` | wait timer |
| `0x9e0bb4c` | ≠ 0: `FUN_0045ada0` returns 1 at once |
| `0x9e0bfd8`, `0x9e0c170` | first row shown (−1: no window), rows; the strings: `0x9dcd238` + 256 · row, drawn at (32, `0x52a1e8` + 24 + 30·i) through `FUN_0040a750` |
| `0x9e0bfd0` | messages so far; the log `0x9e0bfdc[]` / `0x9e0c178[]`, its cursor `0x9e0c16c` (−1 = live) |
| `0x9e0bb3c` | reveal counter: the **draw** sets it to 1 on the first frame after a post (`0x9e0c30c` = 1), then +1 per sub-step, 2048 on a confirm edge; letters shown = it · `0x52a190` / 32 |
| `0x9e0bb40` | input counter: +1 per sub-step from the start of the reveal; `0x45c1d0` returns 0 while it is < 15 |

- Live: a confirm before 15 only completes the reveal (f1424 BB40 = 11 → BB3C 2048, script stays). Why the guard counts from the reveal's start: [engine-quirks.md](engine-quirks.md) 5.
- Bubble: age `0x57cdd8`, rows `0x57c9a4[row][256]`, count `0x57cdc4`, position `0x57cda4` / `0x57cda8`, close countdown `0x57c9a0`, `0x57cdd4` = 1 closes it at age 180, own speed `0x57cde8`.

## The commands' handlers

Parser `FUN_0045c6e0`; the port: `src/event.c` (`s_cmds`). IDA made no functions of `0x45c300` `0x45c350` `0x45c560` and starts 9 others 4 bytes late (`0x45c174` = `0x45c170` …).

| line | entries (handler: what) |
|---|---|
| `bgset:NAME` | `0x45c190`: background picture = the nth `bgset`, scroll 0 |
| `polybg:NAME` | a name only: its entry is overwritten by the next line's |
| `bgscroll:F` | `0x45c160`: scroll speed F · 1000 |
| `rmb:A,B` | `0x45c1b0`: two countdowns, A + 1 and B + 1 ticks: a screen shake (`../formats/event-scripts.md`) |
| `windowset:` / `windowpos:Y` | `0x45c170` (no scenario has it) / `0x45c180`: the message window's y |
| `fadein:N:r,g,b,a` / `fadeout:N:r,g,b,a` | `0x45c610` / `0x45c640`: screen fade in N ticks, colour a r g b |
| `lighton:A:B` / `lightoff:` | `0x45c680` / `0x45c6b0`: A, B · 0.001 (the chapter card's sine pulse, `screen-text.md`) |
| `wait:N` / `se:N` / `end:` | `0x45c600` / `0x45c140` (SE id = table `0x52a1ec[N]`) / `0x45c670` |
| `msg:S:F:TEXT` | `0x45c2a0(S, F)` + `0x45c220(row, rows)`; `<BR>` new row, `<KEY>` adds `0x45c1d0`, `<C>` adds `0x45c280`, `<W>` adds a 10-tick wait |
| `chr:I:…` (I = one digit; 112-byte records at `0x9e0bb70`) | `disp` `0x45c2c0` (+0x2c = 1), `dir:left` `0x45c2e0` (+0x30), `move:X,Y` `0x45c300` `0x45c510`, `moveto:X,Y` `0x45c350` `0x45c540`, `center:N` `0x45c330` (+0x1c), `speed:F` `0x45c560` (+0x14 / +0x18), `anim:N` / `grp:NAME w,h` `0x45c5c0` (+0x38), `fadeframe:N` `0x45c5a0` (+0x24), `col:r,g,b,a` `0x45c370`, `colto:r,g,b,a` `0x45c420` (over fadeframe ticks), `normal_shade` `normal_add` `add_shade` `add_add` `0x45c5e0` (+0x6c = 0..3) |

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
