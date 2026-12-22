# Screens, menus and text

Everything the player reads and chooses in: how a string becomes pixels, the title, the pause menu, the HUD, the shops and the world map. Dialogue, speech bubbles, the crawl and the staff roll are
[events.md](events.md); places are [maps.md](maps.md); buttons are [system.md](system.md#input); font and picture files are [../formats/images-fonts.md](../formats/images-fonts.md).

**Units.** Positions are x, y on a screen of 640 × 480, from the top left. Times are in ticks, 60 a second. `+0x3634` is an offset into the live save slot ([../formats/save-dat.md](../formats/save-dat.md)).
"Confirm" is button 1 (`0x10`), "cancel" button 2 (`0x20`). Colours are ARGB.

**Names.** Labels in quotes are the game's. Names of variables are ours. What was only read in the code and never seen happen is marked *(read, not tried)*.

## The short answers

| question | answer |
|---|---|
| Is there a map page or a log page in the pause menu? | No. The map is part of the HUD; the message log belongs to events ([events.md](events.md#running)) |
| Is there a boss bar or a combo counter? | No. A boss gets the same small gauge as any other enemy, for 30 ticks after a hit. Nothing counts hits on the screen |
| Where is her money shown? | In the pause menu and in the shops, not in the HUD |
| Why does a price go up? | It doubles with each one of that item bought in this slot |
| Who is behind scene 11? | The priest at the church, not the fortune teller: [below](#the-church-scene-11) |
| Which screens are never reached? | The leave menu (scene 2), the church screen over the field (`0x9b27298`), the title's choice between two stories, shop kind 1, the debug screens |

## What the screens share

### Coordinates and quads (`quads.c`)

`quad_add()` (`0x405980`) takes a rectangle on the screen (x, y, width, height), one in the texture in texels (left, top, right, bottom), a texture record and a colour. It multiplies all four screen values by
the back buffer's width / 640 (`0x52bda0`), **in the caller's array**, cuts x and y to whole pixels, adds the shake (`0x9b27560`, `0x9b27564`, set by the camera) and appends 6 vertices of 32 bytes to the
batch at `0x539d88`. `quad_flush()` (`0x405e00`) draws the batch with the texture bound at that moment and empties it.

- The caller binds the texture and must flush before binding another. The batch is not checked for overflow; it has room for some 1400 quads.
- Because the array is scaled in place, it cannot be used for a second call.
- Variants: `quad_add_mirrored()` (`0x4058d0`), `quad_add_whole()` (`0x405bc0`: the whole texture rectangle shifted by half a texel, not only its left and top edge), `quad_add_pixels()` (`0x405910`: real pixels), and `quad_turned()` (`0x407160`:
  a square by its middle, half its side and an angle; drawn at once, so the batch must be empty).

`draw_states()` (`0x47d2e0`) is what nearly every screen calls first: fog off, alpha blending, texture × colour; point filter at 640 pixels, linear above.

**Layers.** There is no depth among 2D things: what is drawn later lies on top. The order of a frame is in [README.md](README.md#one-frame-frame_draw): the scene, its menu, the pause blur, the pause menu,
the fade, the loading sign, the frame rate.

### Hand, box, frame, fade

| part | state | how it works |
|---|---|---|
| **hand** | x, y `0x9ab1f0c`, `0x9ab1f10`; ticks left `0x9ab1f24` | `menu_hand_set()` (`0x430740`) puts it, `menu_hand_move()` (`0x4307b0`) sends it there in 6 ticks, `menu_hand_tick()` (`0x430770`) moves it, `arrow_draw()` (`0x4307f0`) draws it 40 × 40, 20 above its y, swinging up to 8 to the left. It only shows where the cursor is; the row is a variable of each screen |
| **hand of the pause menu** | x, y `0x9e6f6f0`, `0x9e6f6f4`; ticks left `0x9e7bf08` | its own copy, 8 ticks: `pause_hand_move()` (`0x468af0`) |
| **yes / no box** | open 0..8 `0x9e8bb68`; hand on no `0x9e88de4`; closing `0x9e88ddc`; text `0x9e8bb6c` | `ask_open()` (`0x4798f0`) opens it on "Yes"; `ask_tick()` (`0x479930`) returns 0 closed, −1 nothing yet, 1 yes, 2 no. Cancel is no. Drawn by `banner_draw()` (`0x479a40`), 512 × 128 round (320, 224). Used by the shops, the church and the end of the staff roll; the title and the pause menu have their own |
| **window frame** | | `window_frame()` (`0x46b690`): nine pieces of `bmp/window.tga`, 20 wide at the edge, given by its middle and inner size |
| **fade** | count `0x9b27430`, phase `0x9b27434` (1 closing or closed, −1 opening, 0 none), kind `0x9b27438`, length `0x52a148` | `fade_close()` (`0x458680`), `fade_open()` (`0x458790`), `fade_done()` (`0x458830`). `fade_over_draw()` (`0x459790`) covers the screen: black for kind 0, white for others. Screens use 17 ticks |

**Cursor keys** are read from the autorepeat half of the pad record: at once, after 13 ticks, then every 5. Confirm and cancel are read from the pressed half.

**Sounds:**

| id | when |
|---|---|
| 326 | the cursor moves |
| 323 | confirm |
| 317 | cancel; also "not enough money" |
| 362 | refused |
| 363 | the pause menu opens |
| 333 | bought, sold, exchanged |

## Text: from a string to pixels

Strings are Shift-JIS, ended by a 0 byte. There are two ways to draw them, chosen by `0x9b277b0` = `fontmode2` + 2 × `fontmode1` from `chante.ini`:

| value | all text | words of a dialogue message |
|---|---|---|
| 0 (default) | the game's glyphs | the game's glyphs, letter by letter |
| bit 0 (`fontmode2`) | a Windows font | the same glyph code, unless bit 1 is set too |
| bit 1 (`fontmode1`) | the game's glyphs | a Windows font, whole lines at once |

(The macro `JAPANESE` in several files is bit 0. It has nothing to do with the language.)

### The drawing functions

| function | what | letter height at scale 1 |
|---|---|---|
| `text_draw()` (`0x466d00`) | x, y, string, colour, scale; returns the width | 42 × 0.65 × 0.76 = 20.7 |
| `text_centred()` (`0x467550`) | the same round a middle x: measures, then calls `text_draw()` with very nearly the same scale | 20.7 |
| `text_shown()` (`0x4676e0`) | letter by letter: the last five of those shown fade in | 42 × 0.85 × 0.65 = 23.2 |
| `text_revealed()` (`0x40a750`) | the first n letters of a string through `text_shown()`; returns how many letters it went through beyond the first | 23.2 |
| `text_at()` (`0x4060d0`) | the Windows font; returns the width in real pixels | by the font |

`text_revealed()` copies into a buffer of 256 bytes without checking. `text_draw()` skips bytes below `0x20`; there is no line break in either, callers place each line.

### Glyphs

`glyph_get()` (`0x466ee0`, `glyph.c`) returns the cache record of the letter at an address. A byte from `0x80` up takes the next one with it, so half-width katakana cannot be written. How a letter finds its
place in the font file: [../formats/images-fonts.md](../formats/images-fonts.md).

A record is 28 bytes, 200 of them from `0x9e6e038`; the textures are at `0x9e6d824`:

| offset | meaning |
|---|---|
| +0 | width it is drawn with: 6/7 of its texture's (`~`: 16 less) |
| +4 | advance: the last column that is both coloured and opaque + 1. A space 24, the wide space 28; other two-byte letters over 24 lose 4, `~` another 12 |
| +0xc | number of its texture |
| +0x10 | the letter's one or two bytes |
| +0x14 | 1: in use |
| +0x18 | age in ticks |

A letter is drawn width × k wide and 42 × k high, and the pen moves by (advance − 3) × k, k being the scale with the factors above. Every letter is a batch of its own (its own texture).

**Colour and outline.** Each pixel of the file has 4 bits of grey and 4 of opacity. The texture gets the grey as colour, the opacity as alpha, and is multiplied by the text's colour. The outline is nearly
black in the file, so it stays dark whatever the colour. The title draws at double brightness, which is why its colours are half of the usual ones (`0xff7f7f7f` for white).

**Ageing.** `font_stats()` (`0x4664c0`) adds 1 to the age of every used record each tick; drawing a letter sets it to 0. When a new letter finds no free record, the first one with an age of 4 or more is
given up. If there is none, a message box "error1" appears and the letter is left out. So a picture can hold about 200 different letters.

**If a texture cannot be made or locked,** `glyph_tga()` (`0x467330`) builds a TGA in memory and lets D3DX read it, and from then on every new glyph goes that way (`0x9e6f6e4`). That way leaves out the special widths of the wide
space, of two-byte letters and of `~`.

**Traps:**

- `~` is replaced **in the caller's string** by the two bytes of the wide tilde: the byte behind it is lost ([engine-quirks.md](../findings/engine-quirks.md) 30). The game's texts have a space there.
- A two-byte code below `0x883f` that is not in the list takes a cache record before it is found to have no glyph. The first time nothing is drawn; the next time the stale record is found and drawn with
  whatever width it had ([engine-quirks.md](../findings/engine-quirks.md) 45; read, not tried).
- A code whose record in `fontidx.bin` is all zeros asks for a texture of no width; if Direct3D refuses it, all later glyphs take the slow way *(read, not tried)*.

### The Windows font (`font.c`)

`font_create()` (`0x405ef0`) makes a GDI font in the Shift-JIS character set and an `ID3DXFont` from it. The face is the first of six at `0x4df288`, MS Mincho. The size is set by whoever draws next:

| set by | for | `fontmode2` | else, `fontmode1` |
|---|---|---|---|
| `font_menu()` (`0x406310`) | menus | 22, weight 100 | 40, weight 200 |
| `font_name()` (`0x406230`) | the title | 22, 100 | 44, 200 |
| `font_size()` (`0x4063d0`) | speech bubble, item notice | 18, 100 | 44, 200 |
| `font_message()` (`0x406150`) | events | with `fontmode1`: 22, 100 | with `fontmode2` alone: 60, 200 |

The sizes 18 and 22 are multiplied by the real width / 640. `font_message()` tests the bits the other way round. The Windows font ignores the scale and the alpha of the text's colour. To measure a string `text_drawn()`
(`0x405fc0`) makes a GDI font and deletes it again, for each string drawn. `text_centred()` measures by drawing at y −60.

#### How the Windows font draws

`ID3DXFont` (`d3dx_font.c`, D3DX 8.1 inside the exe) has no letters of its own: each call lets Windows' `DrawText` write the whole string, white on black, into a 32-bit bitmap in memory (256 × 256 at first),
cuts that into tiles of 64 × 16 (or what the card gives for that size), copies each into a texture with the pixel's blue as opacity, and shows it with a sprite in the text's colour. So the letters, their
smoothing and the line breaking are Windows' own, and every string costs a measuring `DrawText`, a drawing one, and a lock and a draw call per tile. Fonts of one device share the bitmap, the sprite and the
textures (one dynamic texture if the card has them, else eight in turn).

The game's one call (`text_drawn()`, `0x405fc0`) is `DrawTextA` with `DT_EXPANDTABS` alone, into a rectangle 60 high and as wide as `GetTextExtentPoint32A` says the string is on one line (or the width the
caller gives).

| to know | |
|---|---|
| what limits a line | the rectangle: the text is cut to it, nothing shrinks. The bitmap grows by halves as a longer or taller text asks and never shrinks |
| line breaks | no `DT_SINGLELINE`: by Windows' rules a CR or LF in the string breaks it, inside a rectangle measured as one line and 60 high *(read, not tried)* |
| place | left of or above the screen a tile is not cut but lost ([engine-quirks.md](../findings/engine-quirks.md) 49) |
| `DT_CENTER`, `DT_RIGHT`, `DT_VCENTER`, `DT_BOTTOM` | D3DX places the measured box itself: right wins over centre, bottom over middle, and both vertical ones work without `DT_SINGLELINE` |
| `DT_CALCRECT` | draws nothing, and writes back the box **placed** by those flags, not only its size |
| `DT_NOCLIP` | the box is the text's size, whatever the rectangle's |
| `Begin` / `End` | only share one pair of state blocks between several strings; the game never calls them |
| cost | the game has one font at a time, so each font made builds the bitmap, the sprite and the textures anew: 557 fonts for 528 strings in the intro event with `fontmode1` |

### Adding letters or a language

1. **Letters the code can reach** are the single bytes `0x20`..`0x7f`, the 288 signs listed at `0x52be0c`, and two-byte codes from `0x883f`. A Latin letter with an accent has no code of its own; the records 128 to
   255 of the index exist but no string can name them.
2. So a mod either **redraws glyphs** that its texts do not use (any kanji code will do) in `fontdata.bin` and `fontidx.bin`, and writes that code in its texts, or changes `glyph_get()`. Both files are
   read loose before the archive. Changing the code means the two places that decide how many bytes a letter has: `glyph_get()` and the step in `text_draw()`, `text_shown()`, `text_centred()` and `text_revealed()`.
3. **Texts** are in three places: loose or packed files (`item.txt`, `fish.txt`, `serif.txt`, the event scripts), strings in the exe (menus, shop talk, place names, hints), and pictures. The pause menu's rows, the place
   plates of the world map, the names of places, "FINISH!" and "Game Over" are pictures.
4. **Room.** Nothing wraps or shrinks. A shop line is three rows, a help text two, a bubble four. In the item table a name has 64 bytes, a description line 256, the ending 0 included; a longer one runs into the next field.
5. Aira's lines are cut every **two bytes**, not by letters (`shopdraw.c`): with single-byte text two letters appear at a time, and a two-byte letter after an odd number of single ones shows broken while it is cut.
6. The file maker inside the exe (`glyph_files()`, `0x466670`) renders MS Mincho, or the face named at `0x9e6db48`, with the outline. It runs if `0x9e6f6e0` is set before the start reaches it; nothing sets it.

## The title (scene 0)

`title_menu_tick()` (`0x47c650`, `titlemenu.c`), `title_screen_draw()` (`0x47d3e0`, `titledraw.c`), set up by `title_menu_init()` (`0x47c4f0`, `title.c`), which also reads `save.dat` again.

| address | meaning |
|---|---|
| `0x9e9f208` | **page**: 0 main menu, 1 slots, 2 main menu again (back from 3, 4 or 5), 3 options, 4 jukebox, 5 event player |
| `0x9e9f204` | how far the page is in, 0..10. The main menu takes input at 0, a page at 10 |
| `0x9e9f218` | row of the main menu |
| `0x9e9f1d8`, `0x9e9f1f4` | the items of its rows, how many |
| `0x9e9f210`, `0x9e9f214` | row on the page, first entry shown |
| `0x9e9f21c` | 1..10 since an item was chosen; it acts at 10 |
| `0x9e9f200` | 1.. since the last choice: leaving |
| `0x9e9f220`, `0x9e9f224`, `0x9e9f228` | the yes / no box: open 0..8, closing, hand on no |
| `0x9e9f1fc` | idle ticks on the main menu |

**Rows** (32 apart, centred at x 320; up and down go round):

| item | label | shown | leads to |
|---|---|---|---|
| 0 | "Start Game" | always | page 1 |
| 1 | "Delete Saved Game" | always | page 1 |
| 2 | "Options" | always | page 3 |
| 3 | "Credits" | `0x9c5a95c` is not 0: the story was finished once | scene 3, and back to the title after the roll |
| 6 | "Event Player" | the same | page 5 |
| 4 | "Jukebox Mode" | `0x9c5a95e` is not 0: one of the three music boxes (items 53, 54, 55) was got | page 4 |
| 5 | "Quit Game" | always | closes the window |

Both unlocks lie outside the slots and hold for all three.

**Slots** (58 apart). An empty slot (play time 0) reads "NEW GAME", another its play time. For "Start Game" confirm starts at once: the story kind `0x9b2741c` becomes 1 for an empty slot, else 0. On tick 30 of leaving the fade closes (17 ticks), the slot
goes to `0x9b272ac` and the field's state is reset. Then a new game goes to scene 1, map 1; a saved one by `+0x3630`: 1 the town, 2 the forest's rest area, else the world map.

**Deleting.** An empty slot is refused (362). Otherwise the box opens with the hand on "No". Yes makes the slot fresh in both copies and writes `save.dat`.

The box also has a form with two stories to choose from (an "earth ruins" and a "forest" one, in Japanese; it would set `0x9b2741c` to 1 or 2). It needs the box open on another item than 1, and only item 1 opens it.

**Options:** MUSIC, SE, VOICE (0..9), Message Speed (Slow, Normal, Fast), Chante's Advice (ON, OFF); left and right change them. Confirm and cancel both write `save.dat` and go back. Moving MUSIC sets the volume at once,
VOICE plays sound 456. "Advice" off silences the fairy's remark about a spell just cast. Her other hints pass `notice()` (`0x46ec70`), which by a slip looks at the number of the hint *before*: the first hint numbered 200 or more on a map still comes, and after it none of any number until the next map ([engine-quirks.md](../findings/engine-quirks.md) 28).

**Jukebox:** 27 pieces, five rows shown, no going round. The table at `0x5319d8` gives each the music box it needs (1, 2 or 3) and its number; without the box: 362. Until one is chosen the title's music goes on.

**Event player:** 65 events (table `0x531ab8`), five shown; confirm plays one over the title ([events.md](events.md#the-end-and-the-menu)).

**Doing nothing.** On the main menu the idle counter runs; from 3930 the menu no longer listens, at 3960 (66 seconds) the opening movie starts. When it ends or is broken off the counter is 0 again. Only confirm, up and down reset it.

A quirk: back from the jukebox the hand stands some pixels off until the next move ([engine-quirks.md](../findings/engine-quirks.md) 42).

## The pause menu (scene 9)

Opened by `pause_request()` (`0x458f20`; when it is refused: [README.md](README.md#one-tick-scene_update)). The pause counter `0x9dc1014` runs to 12 while the picture blurs, at 3 the scene becomes 9, its pictures load and
`pause_menu_init()` (`0x468540`) sets it up. The scene it lies over is kept in `0x9dc1024`. Closing puts that back, works out the equipment's effects again and lets the counter run on to 20 while the blur goes.
Over a shop the lists and Aira's lines are made anew; over the church its screen starts from the beginning.

| address | meaning |
|---|---|
| `0x9e88740`.., `0x9e6f6f8` | the rows' items, how many |
| `0x9e88778` | row |
| `0x9e88770` | ticks since a row was chosen; it acts at 15 |
| `0x9e8877c`, `0x9e88780` | a page: how far in 0..10; 1 open, 0 closing |
| `0x9e88784` | which list of the page has the cursor; also the index into the next two |
| `0x9e88730`.., `0x9e8871c`.. | cursor and first row shown, four of each: 0 worn items, 1 a list of items, 2 spells, 3 options |
| `0x9e8872c`, `0x9e88718`, `0x9e7bf0c` | its yes / no box: open 0..8; hand on no; which question (0 title, 1 restart, 2 world map) |
| `0x9e6f700` | ticks since yes |
| `0x9e7bf14` | ticks "Game Saved" still shows, from 60 |

`pause_menu_tick()` (`0x4687a0`, `menu.c`) runs one of three: the box, the open page, or the rows (`pause_rows_tick()`, `0x469990`). `pause_menu_draw()` (`0x46ba50`, `pausedraw.c`) draws her picture, the help window at the
bottom, the page, the values, the rows, the help text, the box and the play time.

**Rows.** Up and down go round.

| item | label | what it does |
|---|---|---|
| 0 | "Return to Game" | closes, as cancel does |
| 1 | "Equipment" | page |
| 2 | "Restart" | asks; the map starts anew, with the killed forgotten and health full |
| 8 | "World Map" | asks; scene 8, or from kinds 42..48 the forest's rest area |
| 6 | "Items" | page |
| 7 | "Spell List" | page |
| 3 | "Options" | page |
| 4 | "Save" | saves at once, without a question |
| 5 | "Return to Title" | asks; what was not saved is lost |

Normally the rows are 0, 1, 6, 7, 3, 4, 5. In Practice Mode, in the field, they are 0, 2, 8, 6, 7, 3, 4, 5: **no equipment**. In a Survival Dungeon run "Equipment" stands in the place of "Restart".
Save is refused (362, "Cannot save here.") while `0x9b2741c` is 1, the opening of a new game.

**The values** at the left: HP, Attack, Defense, Magic, M-Defense with what is worn added, Money. They slide out when a page comes in.

### Equipment (`equip_page_tick()`, `0x469510`; `equip_page_draw()`, `0x469da0`)

Two lists, `0x9e88784` says which has the cursor: 0 the places at the right (`+0x24` of them, 2 to 5, three shown), 1 the items at the left (seven shown; row 0 "Remove Equipment").

- 0, confirm: to the list, after 7 ticks. A place with its `+0x4298` set is refused: a Soul Pendant that is spent, until the world map, the church or the forest's gate is opened.
- 1, confirm: puts the item on and goes back. Refused if this very piece is worn, or if as many of its *type* are worn as the item allows (field 5 of `item.txt`), not counting the one in this place.
- 1, cancel: back to 0. 0, cancel: closes the page.

The list `0x9e7bf18` holds every piece in the bag, one row each, but for the types 0 (treasure), 1 (food and such), 20 (materials) and 30 (music boxes). "Ｅ" marks what is worn; a chosen row that cannot be put on is red.
Bottom right, for each value either item touches: now → with the chosen one, reddish if higher, bluish if lower.

### Items (`menu_page_1()`, `0x468fd0`; `item_page_draw()`, `0x46b230`; `fish_page_draw()`, `0x46ae90`)

Left: the bag as stacks with their counts, seven rows. It is for looking; nothing can be used. Confirm sorts the bag by item number, on whatever row.
Right (press right; `0x9e88788` = 1): the fish album, 3 × 16 places of which 9 are shown, column `0x9e8878c`, row `0x9e88790`, scroll `0x9e88794`. 46 fish; numbers 4 (a can) and 10 of `fish.txt` are left out. A fish shows once it has
been caught, with how many she holds (`+0x3e58`); the help window gives its longest (`+0x3cc8`).

### Spell list (`menu_page_2()`, `0x468e10`; `magic_page_draw()`, `0x46a9b0`)

The stones and names of 8, 12 or 16 spells for 2, 3 or 4 loadable stones (`+0x26`), eight shown. Tables `0x52c27c` (four stones a spell, −1 none), `0x52c37c` (names).

### Options (`menu_page_3()`, `0x468b30`; `options_page_draw()`, `0x46ac10`)

The same five as on the title, not going round. Confirm and cancel both close the page. They hold at once, but reach `save.dat` only with the next write.

## The HUD

`hud_draw()` (`0x4079f0`, `huddraw.c`) runs once a frame over the field, also behind a menu or an event (not behind an event with full-screen pictures). Most of its pictures are pieces of `bmp/pc_gage.tga`. In this order:

| element | where | what, and when |
|---|---|---|
| opening title | 0, 160 | while `0x9b2741c` is not 0 and the map's clock under 800: from tick 240 a banner, **and nothing else** of this table |
| floor banner | middle | "Floor:" and its number, the first 160 ticks of a Survival Dungeon floor; nothing else then (`practice_round()`) |
| name banner | middle, 640 × 128 | the ruin's or the boss's, for `0x57cdf4` ticks; `0x57cdf8` = 1: it comes nearer from double size. Asked for with `name_show()` (`0x407670`); never in a dungeon run after the first floor |
| "FINISH!" | 320, 200 | a practice stage done (`0x9b273ec` counts), for 80 ticks; then "New Record Time!" if `0x9b273f0` |
| black bars | top and bottom, 32 high | `0x9b272a0` goes to 1 in 10 frames during an event, a menu over the field, or while a script holds her pad (`0x9b273a4`); back to 0 after |
| **lock-on mark** | on the target | two rings turning against each other, coloured by the target's element: red, blue, green, yellow, or white without |
| "!" | 4 above her | something the button does is near (the town's doors). Also over some enemies (`+0xa84` of the actor), with a spring over 8 ticks |
| **stones** | 40 + 40 × i, 448, 48 wide | the row of six, newest first; slides down out of the picture with the bars. The rest closes up when one is loaded |
| gauges | on each actor just hit | full HP is as many units wide, at most 300; 30 ticks from the last hit |
| fishing | 92..550, 384 | the line's gauge with its zone, IMPACT and POWER, the fish's strength at (320, 304), "Chances Remaining" 1..3; "HIT!" or "MISS" in the middle |
| numbers | where they arise | below |
| **health** | bar round 536, 20; figures at 456, 0 | 2 units a point up to 200 wide, then in proportion; now / most. At a fifth or less it flashes red |
| equipment | under it, y 32 | 2 to 5 places with icons (`equip_box_draw()`, `0x4072a0`); a spent pendant is dark |
| practice clock | 224, 4 | minutes : seconds : hundredths (really 99ths: [engine-quirks.md](../findings/engine-quirks.md) 43), while `0x9b272b0` is 1 |
| a catch | 270, 384 | its length in cm, from tick 60 of holding it up; "New Record!" |
| **map** | 8, 8, 144 × 144 | half a pixel a world unit, she in the middle as an arrow, up always the same way. Red points: living actors that fall inside it, but not kinds 12, 24, 25 (the purple slime, two hermits). Pale blue: hidden chests that have appeared, dimmer in state 2 |
| "Game Over" | 64, down to 96 | after her death (`0x9b273e8` counts) |

From the health on, all is left out while the tutorial's stage `0x9b272a8` is 0 or 1. Health, clock and map slide up out of the picture with the bars. If `0x52764c` is 0 there is no HUD at all; it is 1 in the exe and nothing writes it.

**Numbers.** 32 records of 28 bytes at `0x9c3be38` (place, ticks left, ticks in all, number, kind), three digits at most.

| kind | what | ticks |
|---|---|---|
| 0 | damage to an enemy or a hooked fish: white, digit after digit hops | 60 |
| 4 | poison on an enemy: purple | 60 |
| 5 | damage to her: red, from five times down to double size | 90 |
| 1 | "HP +" healing: blue | 90 |
| 3 | "MaxHP +" growth: pale blue | 90 |
| 2 | "+ .. p" money: yellow | 60 |

**Drawn beside the HUD** (`overlay.c`):

- `item_box_draw()` (`0x40b0d0`): name and icon of an item just got, sliding to x 496, y 92, for 120 ticks (`0x57ce0c`; item `0x57ce08`), also over a menu.
- `speech_draw()` (`0x40a800`): the speech bubble: [events.md](events.md#speech-bubbles-in-the-field).
- `loading_draw()` (`0x458cb0`): "now loading" at (512, 400) and a turning sign, while a loader runs.
- `counter_draw()` (`0x458320`): frames a second at the bottom right, if `dispfps` is 0.

## The shops

`shop_tick()` (`0x479b50`, `shoptick.c`), `shop_draw()` (`0x47a6d0`, `shopdraw.c`). One screen for all:

| kind `0x9e9e678` | who | where | how it opens |
|---|---|---|---|
| 0 | Aira | the town's first door | scene 6 |
| 1 | | | nobody opens it |
| 2 | the travelling merchant | the forest's rest area | over the field, `0x9b27290` |
| 3 | the same | Survival Dungeon, after the bosses of floors 10, 20, 30 | over the field |
| 4 | the same | floors 40, 50 | over the field |

(The town's script can open kind 2 as well, but the exe's lists put no merchant there.) `0x9e9e674` is 1 for the merchant: no room, no portrait, no voices.

| address | meaning |
|---|---|
| `0x9e9e680` | **tab**: 0 "Buy", 1 "Sell", 2 "Talk", 3 "EXIT"; left and right go round |
| `0x9e8bb10`, `0x9e8bb08` | row and first row shown, two of each (buy, sell); six shown |
| `0x9e89108`, `0x9e9e670` | the goods, how many |
| `0x9e889d8`, `0x9e88dd8` | her bag as stacks (item, count) without what she wears, how many |
| `0x9e9e688`, `0x9e9e684` | ticks since it opened; ticks since EXIT |
| `0x52e868`, `0x9e9e68c`, `0x9e9e690` | the line said, letters shown, ticks it stays (−1: until the tab changes to buy or sell) |

Cancel does nothing here but close the yes / no box; one leaves by EXIT. Aira says goodbye, the fade starts to close on tick 120, scene 1 comes back without a loader. The merchant's closes after 60 ticks.

**Buying.** The price is the item's from `item.txt`, **doubled for every one bought before** in this slot (`+0x322c`). 99 of one item is the most (362). Without the money: sound 317. Ferromin (items 88 to 95) raises the full health at once, food (80 to 87)
heals at once; neither goes into the bag. A music box also unlocks its part of the jukebox and is written to disk at once. The doubling of food is forgotten when the Survival Dungeon is entered from the world map.

**Selling.** Half the item's price, × 0.97 for every one sold before (`+0x342c`), never under a twentieth. An item of price −1 would be refused and shown red; the shipped table has none. Money stops at 9999999. What she wears is not listed.

**The goods** (`shop_restock()`, `0x479570`) are pages of item numbers + 7 at `0x52e86c`, 128 a page. Which pages Aira shows goes by the story:

| flag | pages | items |
|---|---|---|
| at first | 0 | 0, 8, 16, 88 |
| `+0x37bf` | 0, 1 | and 1, 9, 67, 89 |
| `+0x37c4` | 0, 1, 2 | and 18, 26, 90 |
| `+0x37cf` | 1, 2, 3 | pages 1 and 2, and 3, 27, 51, 91 |
| `+0x37d5` | 2, 3, 4 | pages 2 and 3, and 70 |
| `+0x37e5` | 4, 5, 6 | 70, 92, 123, 124, and page 6 |

The last flag that is set decides. The merchant has page 6 (0, 8, 16, 49, 67, 68, 88) in the forest, 7 (80 to 83) on the upper floors, 8 (the same and 13) on the lower. In the forest he also has

- **what was sold**, to whomever (`+0x3fe8`), but for types 0 and 20;
- **what can be made of the materials sold** (`0x52fa6c`): items 6, 55, 64, 120 and 125, each listed while the shop holds one of every material it needs. Buying one does not use the materials up.

Item 55 can stand in the list twice (it has two recipes). Buying from a merchant takes one from what was sold.

**Talk.** `shop_stock()` (`0x479100`) draws the lines at random when the shop opens and when the pause menu over it closes: for Aira a greeting, a goodbye, two general lines and four of the chapter; for the merchant four. "Talk" goes through all
but the first two. The table at `0x52df70` (28 bytes: type, voice, chapter, price, three rows) also holds hints with prices (types 3 and 8) that nothing in the code asks for.

## The exchange

`exchange_tick()` (`0x430900`, `lastmenus.c`), `exchange_draw()` (`0x430af0`, `shops.c`), over the field with `0x9b27294`. The fisherman on the plains opens it once he has told his three stories. Row `0x9ab1f40` (0..3), first offer shown `0x9ab1f44`.

17 offers at `0x50fd80` (52 bytes: the item, then up to six pairs of fish and number). Fish too few are grey. Confirm exchanges **without a question** if all are there and she has fewer than 99 of the item; else 362. Cancel closes. The items: 3, 27, 29, 50, 54, 56, 57, 65, 74, 97 to 100, 121, 122, 126, 127.

## The church (scene 11)

`map_teller_tick()` (`0x477800`, `teller.c`) and `map_teller_draw()` (`0x430e30`, `shops.c`): the **priest** sells hints on where the hidden chests are, for maximum HP.

**Why it is the priest,** though `src/` says "teller": the town's script opens it at the second door, (23, 42), behind which the events (8, 1), (8, 2), (8, 3) play, which the event player calls "Church #1" to "#3". The loader (`0x45fdf0`) loads
`kyoukai_bg.bmp` (*kyōkai*, church: a nave with stained glass) and `bouzu_01.tga` (*bōzu*, priest: a bald man with a beard), and those are what is drawn. The music is number 22, `church`; the fortune teller has her own, 25, `uranai`. Her house is the third door, with events only (background `uranai_bg.bmp`): she has no screen.
The flag `0x9b27298` would open the same screen over the field; nothing but `map_start()` and its own closing writes it, both 0.

| address | meaning |
|---|---|
| `0x9e88928`, `0x9e8892c` | place, hint |
| `0x9e88930`, `0x9e88934` | the list: 0 none, 1 opening or open, 2 closing; how far 0..8 |
| `0x9e88920` | 1: asking |
| `0x9e88924` | 1: leaving |
| `0x9ab1f14` | what he says: 0 greeting, 1 the price, 2 "you lack the vitality", 3 the hint |

It is the world map at 0.7 of its size, with the plains' entry leading to the third tutorial only, and without the town, the forest and the Survival Dungeon.

- On the map (from tick 11): confirm opens a list, cancel leaves for the town.
- In the list: a hint that was bought is read by just standing on it, and bears a red seal. On another, confirm: her maximum HP must be **above** the price, or he refuses; else the box shows before → after. Yes takes the price from `+0xc` and sets the byte `+0x41e8` + 8 × place + hint. Cancel closes the list.
- A stage is listed once the one before it was got through (`+0x3a70`).

| place | price of hints 1 to 7 |
|---|---|
| Tutorial 3 | 0 |
| Terran Ruins | 1, 1, 2, 2, 2, 3, 3 |
| Ignan Ruins | 2, 2, 3, 3, 3, 4, 4 |
| Aquan Ruins | 3, 3, 3, 4, 4, 5, 5 |
| Zephyran Ruins | 3, 3, 4, 4, 5, 5, 6 |
| Sealed Palace | 4, 5, 6, 7, 8, 9, 10 |

In all 141. Prices and hint lines for the forest (3, 4, 5, 6) are in the exe, but the place cannot be listed.
Entering fills her health up, as the world map does. On leaving, the screen's nine pictures are not released: that happens on leaving the next shop or the world map *(read, not tried: many visits in a row should fill the table of 160 textures: [engine-quirks.md](../findings/engine-quirks.md) 29)*.

## The world map (scene 8) and the forest's gate

`worldmap_tick()` (`0x477530`, `worldmap.c`), `scene_8_draw()` (`0x4788e0`), `worldmap_draw()` (`0x478690`, `screens.c`), `map_list_draw()` (`0x477b60`, `maplists.c`). Which places are shown and what a choice starts: [maps.md](maps.md#the-world-map). It shares its variables with the church:
place `0x9e88928`, row `0x9e8892c`, list `0x9e88930` / `0x9e88934`; `0x9e88920` = 1 chosen, waiting for the fade.

- **Moving** (`worldmap_place_input()`, `0x477260`) goes over a grid of 3 × 5 places at `0x52d434` (a second one for the church), over the edges, skipping those not open. Left or right that finds nothing tries the row below.
- **Confirm** (from tick 11) enters the town or the forest at once; elsewhere it opens the list: "Story Mode" ("Full Tutorial" for the plains), then the stages reached, each with its best time (`+0x3b38`; the first two tutorials have none) and "Clear!" when its hidden chest was taken (`+0x3738` = 2). Place 8 shows
  the ten best runs of the Survival Dungeon (`+0x4248`) in their stead, and only its first row can be chosen.
- **Cancel** closes the list. The map itself cannot be left without a choice; the pause menu opens over it.

**The forest's gate** (`dungeon_tick()`, `0x477180`; flag `0x9b2729c`) is the same list alone, for place 10, over the field: `0x9e8892c` is then 0 story, 1 to 4 a place for practice, −1 cancelled. The map's script reads it with `dungeon_choice()` (`0x476d60`).

## The leave menu (scene 2)

"Return to Town", "Load Game", "Return to Title Screen" under "Game Over": `over_tick()` (`0x47dec0`), row `0x9e9f240`, clock `0x9e9f244`, drawn by `leave_menu_draw()` (`0x47e040`). Finished but never opened: its flag `0x9dc101c` is only set by `scene_left()` (`0x459130`), which only this menu calls. The game itself sends her back to the town.

## Debug screens

| screen | switch | what |
|---|---|---|
| text grid, `dbg_draw()` (`0x457d60`, `dbgdraw.c`) | `0x9dc0fc8` | 80 × 60 letters of 8 × 8 from `0x9dbf1b0`, over everything, and a bar for the time the logic takes. Many functions write there every tick with `dbg_text_put()` (`0x457d20`): glyphs in use, textures free, her position, clocks of the scripts, the shop's cursor |
| font editor, `font_debug_menu()` (`0x4064a0`) | the same | face, size, weight and six colour values, rows 30 to 38 of the grid. It listens to the pad while the game does too. Only the Windows font changes; the colours are read by nothing else |
| flag editor (`scene_update()`, drawn by `dbg_draw()`) | `0x9dc0fcc`, and the one above to see it | the slot's bytes from `+0x379c`, 16 a row, 128 rows; the pad moves (`0x9dc0fd4`, `0x9dc0fd8`), confirm flips bit 0. The game gets no buttons meanwhile |

No instruction in the exe writes either switch. To reach them set the two words to 1 in the running game, with a debugger or a mod. The flag page is only right for its first 32 rows: on the pages after it shows the bytes 1, 2 or 3 further on instead of 512 a page, while confirm flips the right ones ([engine-quirks.md](../findings/engine-quirks.md) 31).

Further variables that only `tables_load()` sets, to "off", and that a mod can use: `0x9b275c0` (1: every item on sale, a million coins), `0x9b275bc` (1: the three fish lists shown on the map), `0x9b275c4` (2 to 5: so many equipment places, −1 off; it is written into the slot), `0x9b27608` (the map any choice on the world map leads to,
−1 off). The save bytes `+0x379c` to `+0x379f` do much the same for one slot.

## Not known

- Whether the seal on a bought hint, the wrong flag page and the stale glyph look in play as read here: none was tried.
- What the unused hints with prices in the shop's table were to look like: there is no code for them.
- Who would have opened shop kind 1, and why the merchant's branch is in the town's script.
