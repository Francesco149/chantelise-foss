# Event scripts: `iv/ivA_B.ivt`

Cutscenes and dialogue. Readers: `src/event.c` (`evt_parse_45c6e0()` `0x45c6e0` parses, `evt_tick()` `0x45ada0` runs), `src/eventdraw.c`
(`event_draw()` `0x45b270`). Which script runs is a pair of numbers A, B given to `evt_start_447400()` (`0x447400`) by the game's code.
76 scripts: A = 1..9. Three are replaced by the overlay (`archive.md`).

## How it is read
The whole file is parsed into a table of commands (12 bytes each at `0x9dc7478`: handler, two numbers), the message rows (256 bytes each) and lists of
picture names; then the table is run.

- A line is recognised by its start. **Lines that are not recognised are skipped silently**, so `//` comments work and so does any typo. Nothing may stand
  before a command (no indentation).
- Text after a command's last number is ignored (the files put tab-separated comments there). A message's text runs to the end of the line.
- Capacity (from the gaps between the tables; nothing checks it): 2000 commands, 1000 message rows, 100 messages (the log), 30 backgrounds, 30 portrait
  pictures, 10 character slots. The most in a shipped script: 484 commands, 119 rows, 73 messages, 3 backgrounds, 17 portraits.

## Commands
Counts are lines in the 76 scripts as the game reads them.

| line | effect | lines |
|---|---|---|
| `msg:S:F:TEXT` | show a message: S = the speaking character's slot (the bubble's tail points at it), F = the name plate (0..7; 8 or more: none). One digit each | 1016 |
| `chr:I:...` | a command for character slot I (one digit), below | 2549 |
| `wait:N` | N ticks before the next command | 299 |
| `end:` | the event is over. Lines behind it are never run (some files keep leftovers there) | 104 |
| `windowpos:Y` | the speech bubble's y | 99 |
| `bgset:PATH` | show a background picture (loaded as 1024×512), scrolled back to its start; the scrolling speed stays | 31 |
| `bgscroll:F` | scroll it sideways F pixels a tick (negative: the other way), wrapping at 1024 | 50 |
| `fadein:N:r,g,b,a` | over N ticks, from this colour to the scene | 27 |
| `fadeout:N:r,g,b,a` | over N ticks, from the scene to this colour, which stays | 38 |
| `se:N` | sound effect: N indexes a table of 40 sound numbers at `0x52a1ec` | 30 |
| `lighton:A:B` | pulse a white veil over the background: alpha (of 255) = (sin(t·A/1000) + 1)·B/1000, t in drawn frames | 11 |
| `lightoff:` | stop it | 4 |
| `rmb:A,B` | shake: the background (only while it scrolls) for A+1 ticks, the portraits for B+1 ticks, up to 16 pixels | 3 |
| `windowset:` | slide a window panel up from the bottom over 40 ticks | 0 |
| `polybg:PATH` | a `.x` model drawn behind the scene. The command it writes is overwritten by the next one; only the name counts | 0 |

### `chr:I:` commands
A slot has a picture, a position, a target position, a speed, a facing, a colour and a blend mode. At the start every slot is hidden, x = 800, speed 2,
colour 255.

| `chr:I:...` | effect | lines |
|---|---|---|
| `grp:PATH w,h` | the picture, drawn w×h. The same path again reuses it (a path that is the beginning of a known one counts as that one) | 630 |
| `anim:N` | the picture by its number in order of first use | 0 |
| `disp` | show the slot. There is no command to hide it: scripts move it out or fade it | 197 |
| `move:X,Y` | put it there (the target too) | 234 |
| `moveto:X,Y` | set the target; a shown slot moves there at `speed` | 312 |
| `speed:F` | pixels a tick (to a thousandth, below 65.536) | 337 |
| `dir:left` / `dir:right` | facing; `right` draws the picture mirrored (anything but `left` counts as `right`) | 200 |
| `center:N` | where the bubble's tail points, as an offset from the middle of the picture (counted the other way when it is mirrored) | 66 |
| `col:r,g,b,a` | colour and alpha now | 196 |
| `fadeframe:N` | length of every later `colto` of this slot; at 0, as at the start, `colto` does nothing | 204 |
| `colto:r,g,b,a` | change to this colour over that many ticks | 49 |
| `normal_shade` / `normal_add` / `add_shade` / `add_add` | 0..3: ordinary or additive blending (bit 1), shade or add in the texture stage (bit 0) | 124 / 0 / 0 / 0 |

In a portrait's `col` / `colto`, red and blue arrive swapped on screen. It cannot be seen in the shipped scripts, which all have r = b.

### Tags inside `msg:`
| tag | effect |
|---|---|
| `<BR>` | new row (rows are 30 pixels apart; the shipped messages have at most 3) |
| `<KEY>` | wait for the confirm button after the message |
| `<W>` | then wait 10 ticks |
| `<C>` | then hide the bubble |

Whatever the order in the text, the commands are added as: message, wait for confirm, hide, wait. Every shipped message has `<KEY>`. A row can hold 255
bytes; the longest shipped has 50. `<BR>` also copies the character right after it without looking at it.

## Running
- Each tick the runner does commands until one of them waits: `wait`, a message (goes on the next tick), or the wait for confirm.
- The confirm is accepted 15 ticks after the message started to appear; a press before that completes the text at once.
- Holding button 2 or 3 advances without pressing; it also runs the timers 2 or 8 times as fast.
- Up / down browses the messages already shown (in a different text colour, with name plate 7); the script stands still meanwhile.
- The text appears at half a letter, one letter or 32 letters a tick by the message-speed option (`save-dat.md`).

How the game runs and draws them, and which script it starts when: [../engine/events.md](../engine/events.md). The commands' functions by address: [../findings/dialogue.md](../findings/dialogue.md).
