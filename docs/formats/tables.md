# Text tables

Readers: `src/tables.c` (`tables_load()` `0x4619a0`, once at start-up). Every table is read loose if present, else from the archive (`archive.md`).

## Common rules
- Lines end at CR or LF. With CR LF files, the empty line between is skipped.
- A line starting with `/` is a comment in `stage.idx`, `item.txt` and `fish.txt`; the clip lists use it as a separator.
- Numbers are read with `atoi` / `atof`: leading blanks are skipped, anything after the number is ignored, and text where a number is expected gives 0.
- Keys and numbers must start at the line's first character. There is no trimming.

## `idx/stage.idx`: the places
One block per place, opened by `stage:N-M`. The blocks fill records of 6968 bytes starting at `0x9c5af18`, in file order; that position is the **map number**
(`0x9b272dc`), and the count is at `0x9b273b0`.

The text after `stage:` gives the place's **kind**, which is what the game's code switches on (map scripts, music, needed models, fish; [../engine/maps.md](../engine/maps.md#the-two-numbers-of-a-place)):

| names | kind |
|---|---|
| `0-1 0-2`, `1-1`..`1-8`, `2-1`..`2-7` (17 names) | 0 .. 16, in this order |
| `3-1`..`3-7` | 18 .. 24 |
| `4-1`..`4-8`, `5-1`..`5-8`, `7-1`..`7-6` | 26 .. 47 |
| anything else | 20 |

Kinds 17 and 25 are never produced by a name. The file has 45 blocks
(there is no `1-4`, so kind 5 is not used either), with no unknown keys.

### Keys
"Off." is the field's offset in the record. "Used" is the number of the 45 blocks that set it (`map:` counts lines). "Default" is what a block starts with.

| key | off. | value | meaning and reader | default | used |
|---|---|---|---|---|---|
| `map:` | `0x314` + 256·i | `.x` path | a model of the place (drawn and collided, up to 20; the count is at `0x1a2c`). `map_load()` | none | 119 (up to 17 a place) |
| `mapbg:` | `0x04` | `.x` path | the sky model (flag at `0x108`) | none | 25 |
| `minimap:` | `0x1714` | picture | loaded as a 512×512 texture | | 45 |
| `fishmap:` | `0x1814` | BMP | where which fish live (below). `floor_mask()` | | 45 |
| `waterfile:` | `0x1920` | name stem | water frames `<stem>00.bmp`, `<stem>01.bmp`, ... `field_load()` | none | 45 |
| `wateranimnum:` | `0x1a20` | int | number of water frames | 1 | 45 |
| `wateranimspeed:` | `0x1a24` | int | drawn frames of the game per water frame. `water_draw()` | 4 | 45 |
| `watersize:` | `0x1a28` | int | width and height of a water frame | 64 | 45 |
| `maptype:` | `0x00` | int | 2: one fixed map. Any other value makes the wall rays repeat the mesh every `mapz` along z (`wall_ray_tiled()`). Always 2 | 0 | 45 |
| `startpos:` | `0x1914` | `x:y:z` ints | where the heroine starts. `map_start()` | 0:0:0 | 45 |
| `deathheight:` | `0x1b18` | int | the bottom of the map. More than 2 below it she is hurt and put back (`fall_check()`), below it an actor drawn as a sprite dies (`actors_run()`); the camera does not follow her below it (`camera_tick()`). -1000: touching water counts as falling | -70 | 21 (one -1000) |
| `farclip:` | `0x1a60` | int | far plane of the projection the map and the actors are drawn with (`map_far`; the sky and some effects use a fixed one) | 500 | 1 |
| `mapviewarea:` | `0x1a78` | int | models of the map farther from the camera than this (in x/z) are not drawn; 0 = draw all | 0 | 45 |
| `drawcode:` | `0x1a40` | int | colour operation of the map's textures, `map_blend()`: value mod 7 picks SELECTARG1, MODULATE, MODULATE2X, ADD, ADDSIGNED, SUBTRACT, ADDSMOOTH | 0 | 45 |
| `fog:` | `0x1a38`, `0x1a3c` | `start:end` | linear fog; start 0 = no fog | 1:1 | 45 |
| `fogcolor:` | `0x1a90` | `r:g:b` | | 0 | 45 |
| `backcolor:` | `0x1aa8` | `r:g:b` | screen clear colour; kinds with a built-in sky colour override it (`src/framedraw.c`) | 0 | 0 |
| `smokecolor:` | `0x1a9c` | `r:g:b` | tint of one effect (kind 43) | 255:204:178 | 3 |
| `lightdir:` | `0x1ab4` | `x:y:z` | direction of the light on characters (`src/actorpass.c`) | 1:1:1 | 45 |
| `lightcolor:` | `0x1ac0` | `r:g:b` 0..1 | diffuse colour of that light | 0 | 45 |
| `lightamb:` | `0x1acc` | `r:g:b` | ambient colour of that light | 0 | 45 |
| `maplight:` | `0x1adc` | int | nonzero: the map has a pulsing light of its own (`light_set()`) | 0 | 20 |
| `maplightspeed:` | `0x1ae4` | float | radians per frame of the pulse | 0 | 19 |
| `maplight_dr:` `_dg:` `_db:` | `0x1ae8` + 8·c | `min max` | diffuse range of the pulse (**a space** between the two) | 1 1 | 16 |
| `maplight_ar:` `_ag:` `_ab:` | `0x1b00` + 8·c | `min max` | ambient range | 1 1 | 16 |
| `chrlight:` | `0x1ae0` | int | nonzero: the map's models load the second shader set and are blended differently; 2 also changes the characters' light | 0 | 2 |
| `sunpos:` | `0x1a7c` | `x:y:z`, or `off` | a sun there (flag `0x1a88` = 1): lens glare, and light or shadow decided by a ray to it | off | 25 (2 `off`) |
| `sunset:` | `0x1a7c` | `x:y:z` | the same with flag 2 (another glare picture) | | 1 |
| `moonpos:` | `0x1a7c` | `x:y:z` | the same position field, flag `0x1a8c`: drawn without glare | | 0 |
| `waterheight:` | `0x1a74` | int | stored; nothing in the exe reads it | -1000 | 5 |
| `waterdrawcode:` | `0x1a44` | int | `drawcode` of the water | 0 | 45 (31 blocks give it twice, the later wins) |
| `wateralpha:` | `0x1a48` | 0..255 | the water's alpha | 127 | 44 |
| `wateralpha_fish:` | `0x1a4c` | 0..255 | alpha while the heroine is fishing; -1 = same | -1 | 0 |
| `wateradd:` | `0x1a50` | 0/1 | additive water | 0 | 45 |
| `hikaridrawcode:` | `0x1a54` | int | `drawcode` of the light layer over the water (*hikari*, "light") | 0 | 17 |
| `hikarialpha:` | `0x1a58` | 0..255 | its alpha | 0 | 17 |
| `hikariadd:` | `0x1a5c` | 0/1 | additive | 0 | 17 |
| `gakecheck:` | `0x1ad8` | (no value) | actors do not walk onto `gake` (cliff) triangles | off | 1 |
| `windlerf:` | `0x1b20` | (no value) | effect 24 around the heroine every 100 ticks | off | 11 |
| `windsnow:` | `0x1b24` | (no value) | effect 79 every tick, slippery ground, and the weather is run 200 ticks ahead on entry | off | 1 |
| `houshi:` | `0x1b28` | (no value) | effect 88 every 2 ticks (*houshi*: spores) | off | 1 |
| `windbouble:` | `0x1b2c` | (no value) | effect 86 every 32 ticks | off | 3 |
| `windfire:` | `0x1b30` | (no value) | effect 63 every 15 ticks | off | 5 |
| `smallwater:` | `0x1b34` | (no value) | she and her fishing float make no splashes, ripples and drops in the water | off | 5 |
| `mapcamera:` | `0x10c` + 256·i | path | a camera track (`map-files.md`); at most 2, the count at `0x30c` | none | 0 |
| `loopcamera:` | `0x310` | (no value) | stored; nothing in the exe reads it | off | 0 |
| `mapx:` `mapz:` | `0x1a30`, `0x1a34` | int | `mapz` is the period of a repeating map and sets the default camera length; `mapx` has no reader | 0 | 0 |
| `mapnumx:` `mapnumz:` `scroll:` | `0x1a64`, `0x1a68`, `0x1a6c` | | stored; nothing in the exe reads them | 0 | 0 |
| `mapposy:` | `0x1a70` | float | height offset between repeats of a repeating map | 0 | 0 |

The effect numbers' looks are not named here; the names of the keys are the file's.

## `item.txt`: things
Lines `NNN:name#price#effect#kind#max#text1#text2`, NNN = 000..127. 596-byte records at `0x9e8bc70`. A number without a line, or with nothing after the
colon, stays empty. This release has 127 numbered lines, 95 with a body; every one has these seven fields.

| field | record off. | meaning | range in the file |
|---|---|---|---|
| (flag) | 0 | 1 = the item exists | |
| name | 20 | up to 64 bytes | ≤ 18 |
| price | 4 | shop price. -1 would mean "cannot be sold" | 500 .. 200000 |
| effect | 8 | the amount, by kind | -10 .. 100 |
| kind | 12 | see below | |
| max | 16 | how many of this *kind* can be worn at once | 1 .. 3 |
| text1, text2 | 84, 340 | two description lines; text2 also ends at `/` | ≤ 51 |

Read by the shops (`src/shoptick.c`, `src/shopdraw.c`), the pause pages (`src/pausepages.c`, `src/pausedraw.c`) and the equipment bonus
(`item_bonus_469c90()`, `0x469c90`). What each piece does when worn is decided by its number: [../engine/heroine.md](../engine/heroine.md#equipment).

| kind | what the code does | numbers in the file |
|---|---|---|
| 0 | treasure; not equippable | 96-101 |
| 1 | used when got: heals by `effect` (items 80-87); items 88-95 raise maximum HP instead, by a table in the code (`player_grow()`) | 80-83, 88-94 |
| 2 | equipment: attack + effect | 0-6 |
| 3 | equipment: defence + effect | 16-21, 120-123 |
| 4 | equipment: magic + effect | 8-13 |
| 5 | equipment: magic defence + effect | 24-29, 124-127 |
| 6, 7, 10, 14, 17, 18, 19 | accessories with special cases in the code | 32-35, 56-61, 40-41, 44, 50, 48 and 51, 49 |
| 20 | materials; not equippable | 104-116 |
| 30 | music boxes: getting one opens rows of the title's extra page | 53-55 |
| 80 | fishing rods *(name from the file)* | 72-75 |
| 100 | both defences + effect (crystals and the like) | 64-71 |

## `fish.txt`: fish, and where they bite
Two kinds of lines.

**A fish:** `NNN:name#picture#c1#c2#..#c10#text`. 48 fish, numbered 0..47, all with 13 fields; 820-byte records at `0x5109a8` (number at 0, name at 52,
picture's file name at 308, text at 564). The picture is `xfile/fish_model/<picture>`, 128×128; all 48 exist. `<BR>` in the text is a new line.

| col. | record off. | meaning | range |
|---|---|---|---|
| c1 | 4 | size of the shadow in the water: 0.8, 1.2, 1.6 or 2.0. The rods go by it ([../engine/heroine.md](../engine/heroine.md#fishing)) | 0..3 |
| c2 | 16 | shortest catch, in tenths of the unit shown | 100..3000 |
| c3 | 20 | longest catch; it is never reached, the most is one tenth less ([engine-quirks.md](../findings/engine-quirks.md) 41) | 200..5500 |
| c4 | 48 | ticks in which the bite can be answered | 10..40 |
| c5 | 24 | width of the good part of a pull: the fish loses the less the farther off the aim is; at half of this width or more it is gone | 4..20 |
| c6 c7 c8 | 28, 32, 36 (floats) | speed of the gauge in the 1st, 2nd and 3rd round, a tick | 0.5..3.0 |
| c9 | 40 | the picture's shift in the fish album, pixels | 0..25 |
| c10 | 44 | its turn there, degrees | 0..270 |

The columns' Japanese header comment in the file names them: shadow, size, hook timing, impact, gauge speed ×3, display position, angle.

**Where they bite:** after `stage:N-M`, lines `g:a,b,c,d,e`, `b:..`, `r:..` give up to five fish numbers for the green, blue and red areas of that place's
`fishmap` (-1 = none). A table of 100 kinds × 3 colours × 5 at `0x5dfccc`, all -1 where no line is given. The file has 28 `stage:` blocks of three lines
(values -1..47); the other 17 places of `stage.idx` have no fish.

**The fish maps** (`fish/*.bmp`, 32 files, all 512×512 24-bit): pure green, blue and red pixels mark the areas; every other colour is nothing. One pixel is 2
world units, the picture's middle is the world's origin, u = 256 − x/2, v = 256 − z/2. When the line is cast, the five fish of that colour are put there.
The same mask is drawn on the HUD if a save flag asks for it (`save-dat.md`).

## `idx/*.idx`: sprite clip lists
Characters drawn as flat sprites. `clips_load()` (`0x463f30`) loads one list for each of 55 character numbers (the names are a table in the exe at
`0x52a474`; 27 of the 29 files are used, `mint.idx` and `otama.idx` by none). Records of 20568 bytes at `0x9b27800`. The sheet itself is
`bmp/chr/chrNN.bmp`, NN = character number.

Header, one item per line (comment lines starting `/` or `[` are skipped before the first):

| line | record off. from `0x9b27800` | meaning |
|---|---|---|
| 1: a picture name | -32 | stored; the sheet is loaded by number instead |
| 2: `w,h` | 32, 36 | size of the sheet |
| 3: `w,h` | 40, 44 | size of one frame (64, 128 or 256 square) |
| 4: n | 52 | height of the frame's top above the character, pixels |
| 5: n | 48 | scale, in hundredths |
| 6: n | | number of directions (5 in all files); read and dropped |

Then the **clips**. Every line starting `/` begins the next clip (its text is a comment; the order is what counts). A step is a line of six numbers:
five picture numbers, one per direction, and a duration in ticks. A line `HALT` stores 1023 in all six. A step takes 24 bytes; a clip has room for 42.

- `anim_step()` (`0x46c800`): after the duration the next step is taken. A first picture of **1023** holds the step before it; **-1** restarts the clip.
- The -1 is written when the next `/` line is met. Every file therefore ends with a last `/` line and no steps, which closes the real last clip.
- The five columns are the front, back, front-side, back-side and side views (from the files' comments); eight facings map to them by a table with three of
  them mirrored (`sheet_draw()`, `0x4346d0`).

In the files: at most 18 clips (and the closing line) and 16 steps; 152 clips loop, 51 hold; picture numbers 0..234, durations 2..24.

## `config.idx`: not read
Key:value lines (message speed, magic-circle colours, step speed, developer switches). Neither the exe nor `src/` names the file. The defaults that
`tables_load()` builds in do agree with it for the four circle colours and the step numbers, so it looks like a developer file the retail code outgrew.

## `serif.txt`: not shipped
`tables_load()` also reads `serif.txt`, only as a loose file: each line starting `-` is stored (256 bytes each at `0x9e57130`, count at `0x9e6d7f4`).
No such file is in this release.
