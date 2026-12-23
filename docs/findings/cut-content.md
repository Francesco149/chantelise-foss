# Cut and unused content (2026-12-23)

What the retail game (Steam, exe 1.16) carries and never shows. Read from the exe, `src/`, the archive and the loose files; **nothing here was tried in a running game**.
Certainty: **proven** = every way in was followed in the code and is closed; **no reference** = no name, number or pattern in exe, `.idx`, `.ivt`, `.x` asks for it; **guess** = what it was for.
"Not found elsewhere" = no page on The Cutting Room Floor (title and search, 2026-12-23), nothing in the page list of the Fandom wiki (71 pages, not all read), TV Tropes, Hardcore Gaming 101 or a few web searches. It is not a claim that nobody knows.

## The items

### 1. A second story: "Forest of Recollection", a prequel
The title screen could once ask which story to play: `土の遺跡編` (the Terran Ruins chapter) or `追憶の森編` (the Forest of Recollection chapter). The second begins in the Familiar Forest with a text crawl of its own, under the banner
"The Story Of CHANTELISE chapter-XX", and goes on to the scene with the rice ball.
- **Ending text, still in the archive** (`bmp/exed_messe.tga`, Japanese, never translated). Our translation: "Our journey always went something like this. / And in the town we stopped at right after, we heard a rumour of a witch: / 'In a small town
  surrounded by ruins there lives a witch.' / In that town we would come to meet Aira and the others. / Nothing as grand as fate; I think it was just a natural meeting... / ...It continues to CHANTELISE". So it plays *before* the game.
- **Code still there:** the question (`question()`, `src/titledraw.c`; strings `0x5325d8`, `0x5325e4`), the start in map kind 42 (`leave()`, `src/titlemenu.c`), the crawl (`second_scenario()`, `src/crawl.c`: 5760 ticks, ten captions), the camera
  ride and event (7, 1) (`gate_shown()`, `src/lastmaps.c`), the banner (`bmp/ex_title.tga`, `src/mapload.c`).
- **Lost:** the crawl's four pictures `bmp/op/ex_op_lib.bmp`, `ex_op_book.bmp`, `ex_messe01.tga`, `ex_messe02.tga` are named in the exe and in no file.
- **Proven** unreachable: story kind 2 is written only at `0x47c995`, in the yes/no box on a menu item other than "Delete"; the box is opened only at `0x47cc39`, on "Delete"; the item cannot change while it is open. All six writers of `0x9b2741c` were read.
  `exed_messe.tga`: no reference at all.
- The forest itself is in the game, as the reward for all 35 hidden chests; there the rice ball is told as a memory ("It was just before we met Aira, remember?"). **Guess:** the chapter became that bonus area. Whether it was ever playable in some
  Japanese version or trial is not known.
- Not found elsewhere.

### 2. "Elma & Elise": a pause screen nobody sees
The pause menu has three pictures: Chante & Elise, Chante & Elma (chapter 3) and a third, `bmp/status_up3.tga`: **Elma as a purple-winged fairy beside Elise**, titled "Elma&Elise".
- `load_status_assets()` (`src/assets.c`, `0x45ff00`) takes it only if slot byte `+0x37ae` is set. **Proven** that no instruction sets it by name; the flag editor that could is off (6).
- Fairy Elma is not cut: she flies in the finale, from sheets 42 and 43, by another variable (`0x9b27350` = 1: `src/caverns.c`, `map_kind_38()` in practice, `map_kind_39()`). The pause art looks at the save byte instead, so there it should still say
  Chante & Elise (read, not tried). **Guess:** an oversight, or a longer part with her that was dropped.
- Not found elsewhere.

### 3. The epilogue's title card
Each chapter opens with a book and its title. The epilogue has a card too, in English: "Epilogue: A Tale Of Two Sisters" (`iv/iv6_0.ivt`, `bmp/ivent/title06_bg.bmp`). It never plays.
- **Proven:** none of the calls of `evt_start_447400()` / `warp_arm()` gives (6, 0); cards (1..5, 0) all have a caller; the Event Player's 65 rows (`0x531ab8`) leave all cards out.
- Also left over: the Japanese card of chapter 1, `第1章 剣士と妖精` ("The Swordswoman and the Fairy"), `bmp/ivent/1st_title.bmp`; no reference. Not found elsewhere.

### 4. The Bassmaster Pole and its award scene
The prize for floor 60 of the Survival Dungeon is a fourth fishing rod, for the biggest fish. It has a shop text, working rules, and a scene: after "Congratulations" the voice stages a drum roll and presents "The BASSMASTER POLE!"; Chante is not impressed
("A fishing rod. Seriously?"), Elise is delighted, and the voice wishes Chante into an Archdevil's mouth. Players get the shorter scene (9, 6), which stops before the prize.
- **Proven** out of reach, scene and rod: [engine-quirks.md](engine-quirks.md) 39 (chest never shown; byte `+0x37f0`, tested at `0x44d81b`, is cleared at `0x44953c` as the first rod is handed over). A bug more than a cut. All ways to get an item were
  listed again (7): none gives 75. The Event Player does not list (9, 7) either.
- Not found elsewhere; `docs/game/side-content.md` had its source as unverified.

### 5. Hints for sale, for money, with a recorded line
Before the priest sold hints for maximum HP, **Aira** was to sell them for coins: eight for "Earth 1" to "Earth 7" and the prologue, 0 to 30000, all translated ("A hint? In Earth 2, isn't it odd to find the artificial among the natural?"). Four more for the
forest, 1000 to 20000, have no voice: the merchant's, by their place (guess).
- Table `0x52df70`, rows 59..66 (type 3) and 76..79 (type 8). **Proven** unread: `shop_stock()` (`src/menu.c`) takes types 0, 1, 2, 4 for Aira and 5, 6, 9 for the merchant, and nothing else reads types.
- The eight name sound 388, 1.3 s, asked for nowhere else: a voice line never heard.
- The church had another look: `bmp/ivent/kyoukai_bg2.bmp` has the world map hung in the nave, no reference (guess: the first hint screen). Four placeholders `森ヒント１`..`４` ("forest hint 1..4", `0x5102b8`..) stand in the priest's own table, whose forest
  page cannot be listed.
- Not found elsewhere.

### 6. The developers' switches
- **`config.idx`**, a settings file left in the archive with its Japanese comments; no reference, the exe does not know its keys. Switched off in it: `/fishmap:1` ("set this to see the fish map"), `/magic:3` ("only one spell comes"), `/magicstock:4`, `/itemequip:2`,
  `/stage:1` ("force a stage"), `/wmamusic:1`, `/shopall:1` ("1 puts every item in the shop"). Variables for most of them live on in the exe, set to "off" by `tables_load()` ([../engine/ui.md](../engine/ui.md#debug-screens)).
- **Cheat bytes in each save**: fish map, full fish album, a million coins and every item on sale, every place open, enemies at a tenth of their HP (`+0x379c`..`+0x379f`, `+0x37ab`), 2..4 stones, 2..5 equipment places (`+0x37a0`..`+0x37a6`). The code obeys them; no instruction sets them by name. Editing `save.dat` should (not tried).
- **Debug screens**: text grid, font editor, save-flag editor; their switches `0x9dc0fc8`, `0x9dc0fcc` have no writer (**proven**; quirks 12, 31).
- `chante.ini`: `texmode`, `mapmode`, `demomode`, `camfree` are read and used by nothing. `demoskip=1` works: skips scenes (5, 12) and (5, 15).

### 7. Superarm Band
"Wearing this makes you CERTAIN you're stronger!" An accessory with name, price, text and a working effect (30 % critical blows, twice the Strongarm Band: `src/field.c`, case 41) that nothing gives.
- **Proven** against every source: chests of 45 places and 6 floors (`chest_opened()`), five built-in chests, shop pages 0..8, 17 exchanges, 5 recipes, 97 kinds' own drops, the six treasures, food, barrels, map rows, the direct gifts (72, 55). Of the 95 items only 41 and 75 are left over.
- Not found elsewhere; the treasure guides cited in `side-content.md` have no source for it.

### 8. Screens finished and never opened
| what | evidence |
|---|---|
| "Game Over" menu: Return to Town / Load Game / Return to Title Screen | scene 2; its flag `0x9dc101c` is set by `scene_left()`, whose one caller is the menu itself. **Proven** |
| a results screen | scene 4 loads `bmp/result_bg.bmp`, `result_messe.tga`, `result_messe2.tga`; files gone, scene never entered. Lead: Recettear's twin of the loader is its day-end screen |
| a picture `bmp/ghtry_end.bmp` | scene 7; file gone, never entered. **Guess:** the end of the trial version ("try end"); TV Tropes says the English demo ends with a warning from Chante |
| the merchant in the **town** | `to_keeper()` (`src/town.c`) turns the camera to him and opens shop kind 2; no map row puts him there |
| the church screen over the field; shop kind 1 | flag `0x9b27298` is only ever written 0; nobody asks for kind 1 |

### 9. A scene only the Event Player shows
(4, 5), "Aira's Shop 7": Chante repeats Elma's joke about Aira's cooking; Aira falls silent, since no one in town should know her cooking, then laughs it off. A clue to who she is, missing from the story: no caller but the Event Player's table (**proven**). Whoever finishes the game can watch it, so it is not
hidden; that the story skips it was not found stated elsewhere. (9, 5) has no words left but one commented out: `私はきっとあなた達がうらやましいのね` ("I suppose I envy you two").

### 10. Traces of moved and lost places
- **A missing Terran stage.** `idx/stage.idx` goes from 1-3 to 1-5; the code keeps kind 5 free for 1-4. The hall is "1-5" but its minimap is `minimap_1-4`: the gap is older than the minimaps. No model, name, enemy row or script is left (searched by all names).
- **The Lonely Ship was the Aquan Ruins'**: now 5-8, the palace's hidden stage, but its comment says `水の遺跡・船` ("water ruins, ship") and its model is `xfile/water_iseki/3-7fune`. The Waterways, now 3-7, are `3-4suiro`: once the fourth stage (guess from the names).
- **Test maps shipped with the game:** `xfile/map_town/test_town.x`, `test_heigen.x`, `xfile/sougen/test_heigen.x` ("plains"). No reference; the first two miss textures.
- `xfile/BalenaS/balena.x`: a map ("whale" by its name) that the collision loader still treats specially, as modelled lying down (`src/ground.c`); no such file. Perhaps from another EGS project (guess).

### 11. Small things
- **Voice lines asked for by nothing:** 403, 405, 406 (voice group 1, with Aira's lines), 455, 485, 487, 580 (group 2); 0.6 to 2.5 s. All 486 call sites push a constant or take it from three tables (events, lessons, shop), all searched. Not listened to. Entry 309 of the sound table has no sound.
- **The armoured knights** have four poses (pictures 30, 31, 38, 39 of sheets 29 and 51) in no clip; their list marks the three jump clips `未使用` ("unused").
- **`Thumbs.db`** in `bmp/ivent/`: Windows' thumbnails of five files, three of them not shipped: `fukidasi_layout.bmp` (a draft of the dialogue box), `fukidasi02.psd`, `ivent_sample.psd`. One shows a list of name plates. The draft's parts `fukidasi01.tga`, `fukidasi02.tga`, `fukidasi_name.tga` are in the archive,
  replaced by `ive_window.tga`.
- `bmp/map/minimap_nodata.bmp` ("UNKNOWN"), `bmp/map_window.tga` (a frame for the minimap), `bmp/ivent/hekiga_bg.bmp` (the mural room; its line in (2, 5) is commented out), `bmp/fps.tga`, sprite lists `idx/mint.idx`, `idx/otama.idx`: no reference.
- The wyvern's wing gust is written and never chosen (quirk 23).

## Followed up and refuted
| lead | what is so |
|---|---|
| sheets 42, 43 are never seen (`../formats/save-dat.md`, `+0x37ae`) | they are fairy Elma in the finale (2). Only the pause art is unseen |
| kinds 33, 67, 68 are unknown (`../engine/actors.md`, "People and props", "Not known") | 67 and 68 are in the map rows of maps 35 and 36 with wait -2: they load sheets 42 and 43. 33 has the sheet of villager 10 and no row |
| kinds 17, 25 are cut places (`../engine/maps.md`) | padding: each ruin has eight numbers (10..17, 18..25), these two have seven stages. Only kind 5 is a gap among stages |
| `idx/stage.idx`: 4-7 was a Terran map (`tuchi_iseki/meteo_stage.x`) | only the folder says so; its fish list calls it the Zephyran floating gardens |
| lines behind `end:` in the scripts | tails of the same file's older, longer text (`wait:60`, `...いよ<KEY>`): nothing readable |
| fish | all 48 have a picture and a place. All 97 enemy kinds but 33 and 37 (a row for ownerless shots) appear or serve |
| music | all 27 pieces are in the jukebox |
| `locdatas.bin` | an older index of the same files, nine textures fewer. The end of `data009.bin` is zeros |
| `minimap_3-7`, `minimap_5-1`..`5-6`, `fish/minimap_*` | copies of pictures in use |

## How the files were compared
949 archive names and 221 loose models against: strings of the exe; active lines of `idx/`, `iv/`, `fish.txt`; textures named inside the 213 `.x` files read as text; and the patterns with their real ranges (`chr%02d` 0..54, `staff%02d` 1..6, `kasi%02d` 1..13, `end_screen%02d` 1..11, `umi_000%02d` 0..29, `iv%d_%d` by all callers and
the table). Some 70 model textures and 20 or so models without a reference are earlier versions of maps in use (whole maps later cut into pieces, props moved to another folder); only the ones above looked worth naming.
