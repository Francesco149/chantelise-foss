# Mechanics: controls, the sisters, combat, magic stones, items, menus

Tags: see `README.md`. Sources used here: `[MAN]` = the game's own EN HTML manual
(`game/chan_manual/manual/`, text + screenshots); `[DATA]` = archive text files (`extract/item.txt`,
`fish.txt`, `config.idx`, `idx/`, `xfile/`, `bmp/`) and `game/chante.ini`; `[EXE]` = strings of
`chantelise.unpacked.exe` (+ `custom.exe` = the key-config tool); `[REPO <file>]` = already verified in rhost.
EN labels in `quotes` are verbatim. `[EXE infer]` = inferred from string-table order, not from code: a lead.
Nothing below is `[RD]` yet; everything is a lead until a driver confirms it.

## 1. Controls

### 1a. Actions (defaults)
| action | keyboard | pad | src |
|---|---|---|---|
| move Elise | arrows (lead: key list in `custom.exe` has `Left`/`Down`/`Right`/`Numpad 2/4/6/8`) | d-pad / left stick | [MAN sousa.gif][EXE custom.exe] |
| attack (sword swing); **pick up a magic stone** (get close + attack) | Z | Button 1 | [EXE "Press Button 1 to swing your sword (keyboard Z)!", "get close, then hit the attack button"] |
| jump | X | Button 2 | [EXE "Button 2 to jump (keyboard X)"] |
| magic: **hold, then release** to cast; holding very long **cancels** the spell | C | Button 3 | [EXE "Now press Button 3 (keyboard C)!", "hold the magic button down, and then release it!", "if you hold the button down a long time, the spell will cancel"] |
| camera / lock-on: tap = lock nearest foe; tap again = switch target; hold = break lock; keep holding = camera behind Elise | V | Button 4 | [MAN cotrol][EXE tutorial lines] |
| rotate camera | — | shoulder buttons, or right stick (XInput pads) | [MAN cotrol][MAN sousa.gif][EXE] |
| **jumpstep** (emergency dodge): while moving, attack + jump at the same time | Z+X | 1+2 | [EXE "While moving, hit attack and jump at the same time.", "great emergency dodge move"] |
| power attack: hold attack (only with an elemental Crystal equipped, §6c) | hold Z | hold 1 | [DATA item.txt "Hold button for power-attack"] |
| pause menu | Esc | Button 5 | [MAN rul "press ESC at any time", "Button 5 by default"] |

- Key-config tool `custom.exe` (separate exe, writes `chante.ini [option]`): actions `Up? Down? Right? Left?
  Attack? Jump? Magic? Camera? Pause? Left Camera Rotation? Right Camera Rotation?` = 11 actions; pad buttons
  `P1..P4 Button 1..16`, `Left/Right Trigger`; extra keys `L./R. Ctrl`, `L./R. Shift`, `Spacebar` [EXE custom.exe].
- `chante.ini [option] padNM` = 4 configs × 11 actions; default rows `pad0* = 1,2,3,4,39,37,16,35,36,14,32`,
  `pad1* = 40..49,51`, `pad2*/pad3* = 0` [DATA chante.ini]. Code/index meaning: lead (`pad10..13 = 40..43` = POV / stick
  dirs, [REPO docs/findings/title-flow.md]).
- Game window menu (Win32 menu bar): `File` → `Return to Title Screen` / `Exit` (neither saves); `Display` →
  `Fix window aspect ratio`, `Display scaling`; `Help` → `About` [MAN cotrol][EXE].

### 1b. Harness input bits (rd)
Held word `0x9e6d7f8`; game tests edge|autorepeat dword `0x9e6d7fc` [REPO docs/findings/title-flow.md, tools/drive/DRIVER.md]:

| rd letter | bit | verified meaning |
|---|---|---|
| R / L | 0x1 / 0x2 | right / left (autorepeat 0x10000 / 0x20000; Options page R raises, L lowers a value) |
| U / D | 0x4 / 0x8 | up / down (autorepeat 0x40000 / 0x80000: menu cursors; in a message window: browse history log) |
| A | 0x10 | confirm (edge); advances dialogue; full-reveals a line in progress; **field: attack** [REPO docs/findings/field-state.md] |
| B | 0x20 | cancel (edge); held: prologue ×10 speed, event sub-steps ×2; held also advances a ready message; **field: jump** (confirmed, height rises) [REPO field-state.md] |
| C | 0x40 | held: prologue ×40, event sub-steps ×8; held also advances a ready message |
| X | 0x80 | **field: camera** — tap = lock on / next target, hold = camera behind (confirmed in the meadow tutorial) [REPO field-state.md] |
| P | 0x100 | pause (edge, scene ≠ 0) |
| `~` | — | ESC keypress posted to the window (handling not RE'd) |

- 11 mask bits total (0x01..0x80, 0x100..0x400) built from the 11 actions [REPO docs/findings/rhost-boot.md].
  Lead (unverified): bit order = custom.exe action order ⇒ 0x10 Attack, 0x20 Jump, 0x40 Magic, 0x80 Camera,
  0x100 Pause, 0x200/0x400 camera rotation; i.e. confirm = attack (Z), cancel = jump (X). Verify (§11).
- Enter (DIK 28) additionally sets `0x9e6f6dc = 28` [REPO docs/findings/rhost-boot.md].
- Title: idle 3960 ticks on the main menu ⇒ opening movie `chan_op.wmv` [REPO docs/findings/title-flow.md].
- Message window: a confirm edge before input counter 15 only completes the reveal [REPO docs/findings/dialogue.md].

## 2. The two sisters
- **Elise** = the player character: human girl, greatsword. HP bar is hers; equipment is hers [MAN story, rul gamen.jpg "Elise (The Player)"].
- **Chante** = older sister, turned into a fairy on the night of the red moon; follows Elise as a satellite and
  **casts all attack magic** from the stones Elise collects [MAN story, rul, magic]. Not separately controlled
  (no switch command found) [MAN][EXE].
- Chante comments in combat (hints like `These guys have gotta have some kind of elemental weakness!`); option
  `Chante's Advice` = `Alter whether Chante gives you advice or not.` [EXE].
- Goal: find the witch and turn Chante back [MAN story].

## 3. Field structure & combat
- Dungeon = chain of **areas**; each area has monsters; **kill all to open the exit** to the next area. Once cleared,
  an area can be passed without killing again on later visits [MAN rul]. Area map (top-left) shows foes left as red dots [MAN rul].
- Exception hint: `A hint? Hmm. In the prologue, isn't it odd that you don't need to beat everything to move on?` [EXE].
- Melee: sword combo on attack ([RD leg03] 3 hits: 3 + 2 + 15 at Atk 24, §4b); hold-attack power attack needs a Crystal [DATA].
- Jump; jumpstep dodge (§1a). `config.idx`: `stepspeed:30`, `steptime:35` (step speed / step recovery frames, lead) [DATA].
- Lock-on (§1a). **Reticle colour = enemy element**; attacks/spells of the **same element are ineffective** on that foe [MAN magic, lock.jpg].
- Some foes: guard when you are close (mushroom: use magic from range), eat magic stones, resist sword
  (skeletons `won't stay down from just sword strikes`), thick shells [EXE Chante lines].
- Hazards: lava (`Don't make her jump in lava too often`) [MAN rul]; projectiles; paralysis (Antivenom cures) [DATA].
- Drops from killed enemies / broken objects: magic stones, coins, food [MAN magic][DATA item.txt emblem descriptions].
- HUD: area map TL, timer top (Practice Mode only), HP + bar TR, equipped item icons under HP (`equip`), Chante,
  Elise, stored stones bottom-left (fill left→right) [MAN rul gamen.jpg]. `Fps NN` bottom-right with `dispfps=1` [MAN screenshots][DATA chante.ini].

## 4. Magic stones & spells

### 4a. Stones
| colour | element | 1-stone spell | src |
|---|---|---|---|
| red | Fire | `Fire Ball` | [MAN magic_list.jpg] |
| blue | Water | `Aqua Splash` | [MAN magic_list.jpg] |
| green | Wind (= Air; Zephyran) | `Thunder Ball` | [MAN magic_list.jpg][EXE "Come forth, master of wind!"] |
| amber/orange | Earth (Terran) | `Hammerball` | [MAN magic_list.jpg, magic "basic Hammerball Earth spell"] |

- Pick up: walk close + attack button [EXE tutorial]; `Backscratcher` = auto-pickup [DATA].
- Stored stones show bottom-left; **casting draws from the leftmost** stone [MAN rul, magic.jpg]. Screenshots show 5
  stored [MAN gamen.jpg, magic.jpg] (storage cap: lead).
- Stones per cast: **2 at start → 3 → 4** via story objectives [MAN magic][EXE "I can use three magic stones at once now!",
  "I can use four magic stones at once now."]. Dev override `/magicstock:4` commented out in `config.idx` [DATA].
- **1st stone sets the element** (opens a magic circle on the ground); more of the same element ⇒ stronger spell of
  that element; other elements **modify** it [MAN magic]. Circle colours `mcolor1..4` = green, orange, red, blue [DATA config.idx]
  (same row order as the gem atlas `bmp/magicjem.tga`: green, amber, red, blue [DATA]).
- Some spells home / lock on [EXE "some spells can lock on to and chase enemies"].
- `Spell List` (pause) shows known combinations; list grows during the game [MAN rul][EXE "See possible magic combinations."].

### 4b. Spell table
Rows 1–2 from the manual image; rows 3–4 are `[EXE infer]` (16 names in 4 groups of 4, same F/W/Wind/E order as rows 1–2).

| stones (same colour) | Fire (red) | Water (blue) | Wind (green) | Earth (amber) |
|---|---|---|---|---|
| ×1 | `Fire Ball`: ball of fire at target | `Aqua Splash`: frigid bolt, homes in | `Thunder Ball`: ball of lightning | `Hammerball`: spins around Elise, several at once |
| ×2 | `Clusterbomb`: blows the target up | `Icicle Edge`: mass of ice slams target | `Blitz`: bolt hits multiple foes | `Super Armor`: no knockback + defense up |
| ×3 (infer) | `Fire Wall`: massive wall of flame | `Heal`: restores part of Elise's HP | `Tornado`: sucks foes in | `Meteor Impact`: meteor at target |
| ×4 (infer) | `Salamander` | `Aqua` | `Sylphie` | `Golem` |

- Rows 1–2: [MAN magic_list.jpg]; descriptions [EXE]. ×4 = spirit summons (`Summon the spirit of fire, Salamander!` …;
  `Spirits use magic randomly.`) [EXE].
- Modifiers (Hammerball examples) [MAN magic]: +Fire = bigger, harder ball; +Air = two balls; +Water = paralysis.
  Pattern: Fire ≈ power, Air ≈ range/area/count, Water ≈ status effect [MAN magic]. Effect of mixes on other spells: unknown.
- Casting lines (voice/text): `Fire!`, `Water!`, `Thunderball!`, `Hammerball! Go!`, `Meteor Impact!` … [EXE].
- [RD leg17] **Enemy stat table** `dword_524A00`, 25 dwords per actor type: [0] hp, [1] coins, [2] Atk, [3] Def, [4] Magic, [5] M-Def,
  [6] element (0 fire 1 water 2 wind 3 earth 4 none), [17] % stone chance per landed sword hit, [21] / [22] drop item / chance (× stage
  mult for hp). **Damage dealt**: sword Atk/2 − Def/4 (full-Atk kinds incl. the jump attack: Atk − Def/4; 55 per jump attack on a crown
  slime); magic base − (M-Def/4 − Magic/2) (Meteor Impact base 300 → 320 on a crown). **Darkness Crystal** (71): Def −10, M-Def −10; hold A
  ≥ 60 ticks and release = a charged hit for a flat 20 − target Def/4 (Atk unused); no hp write found for it ("steals hp" unconfirmed); on
  stage 38 a charged hit triggers the hidden-chest reveal. Rocket Glove (4): Atk +60.
- [RD leg16] **Cast charge** (code, player tick): holding C loads the top stone on the first tick, each next one after 35 / 40 / 45
  more held ticks (15 with the fast-charge flag dword_9C48F14), up to `stone_cap`; release casts: 1 = C*1..34, 2 = C*35..73, 3 = C*74..117,
  4 = C*118+ (matches the measured C*12 = 1, C*50 = 2). X locks the nearest actor; more taps cycle.
- [RD leg03] Measured damage (ungeared Elise, Atk 24, Terran 1-2 / 1-3; lock on `X`, hold `C`: `C*12` = 1 stone, `C*50` = 2):
  red+red 197 over 4 caterpillars (~50 each); red+blue 60; yellow+red 26 (earth caterpillars); green ×1 Thunderball 178 on
  an eyeball (f45046); yellow ×1 and red ×1: 0 in the measured casts (missed / target out of range: not separated).
  Melee: combo 3 + 2 + 15 (3rd hit needs `A` re-pressed every ~6–7 ticks; knocks back ~4 units); jump attack 22.
- [RD leg03b] **Element = the first stone loaded = the newest pickup** (leftmost): pick the modifier first, the element last
  (green then red on the Golem 475–508 vs red then green 82). Held stones cap at **6** (`A` on a 7th does nothing); a fresh
  drop may need a second `A`. Skeletons (type 3) revive from a sword kill; a magic killing blow is final (`field-state.md`).
- [RD leg04b] Stones are picked up only by `A` within ~2.5; walking over one does not (auto-pickup flag 0x9C48F0C: role open).

## 5. HP, stats, growth
- Stats (pause screen): `HP`, `Attack`, `Defense`, `Magic`, `M-Defense`, `Money` + `Play Time` [MAN gamemenu01.jpg][EXE].
- **No XP / levels** found (no level/EXP strings) [EXE]. Growth = **equipment** (stat items) + **Ferromin** (Max HP up) [MAN rul "Can be increased by using Ferromin items"][DATA].
- HP 0 ⇒ `lights out` [MAN rul]; `bmp/gameover.tga` exists [DATA]. Death consequence / continue flow: not documented (lead).
- `Soul Pendant` = auto-revival (`takes a while to remove afterwards`) [DATA].
- Equip slots grow: start lead 2 → `Sweet! You can equip three items now` → `Able to equip 4 items.` → `…five items now` [EXE].
  Dev override `/itemequip:2` commented [DATA config.idx].
- [RD leg15] **Max hp** (save slot +0xc) rises ONLY by Ferromin (`FUN_0046e5b0`): Ferromin +10, G +12, FX +14, R +16, S +18, L +20, Omega
  +25; cap 999; current hp gets the same bonus. Applied when bought (consumed, never held) or picked up (field obj kind = item id + 7).
  Equipment / held items add no max hp. **Soul Pendant** (50): hp ≤ 0 with it equipped and its row flag (slot +17048 + 4·row) 0 → hp = max
  hp, flag 1 (can't be unequipped while 1); the flag resets on the world map = one full revival per dungeon trip.
- [RD leg15] **Damage taken** (`0x438480` area): physical = stage mult × enemy atk × 0.5 − Def/4; magic-kind = mult × enemy magic × 0.5 −
  M-Def/4; /2 per matching element resist; + rand(0..dmg/5). Stage mult (`sub_41B7E0`): 2.0 Zephyran (stage idx 26..33), 2.5 Sealed Palace
  (**34–49**: [RD leg17] correction), Survival 1.3 + 0.0627·floor. Live stats Atk / Def / Magic / M-Def = 0x9c48f34 / 38 / 3c / 40 (`atk dfn mag mdef`; refresh on
  leaving the pause menu).
- [RD map-teller] Her screen: town (23, 42) + A; A opens a map's hints, A on one asks, Yes pays (a 3 HP hint: MAXHP 96 → 93) and shows it at once; a bought hint stays
  readable for free; the tutorial's costs 0; B leaves the hints, then the screen.
- Fortune teller: treasure hints per map for a **Max HP donation** (`You'll need to donate %d Max HP; is that okay?`,
  `Ah, you lack the vitality for this!`) [EXE].

## 6. Items (`item.txt`: name#price#amount#type#multi-equip#desc) [DATA]
Type legend (header): 0 treasure, 1 recovery/Ferromin (not equippable), 2 gauntlet, 3 shield, 4 staff, 5 charm,
6 shoes, 7 emblem, 10+ accessories, 20+ materials (not equippable), 30+ gramophone (not equippable), 80+ fishing, 100+ crystal.
**Multi-equip count is shared across the same type** (e.g. 2 gauntlets total) [DATA header].

### 6a. Stat gear (amount = stat bonus)
| type | stat | multi | items (price → bonus) |
|---|---|---|---|
| Gauntlet | Attack | 2 | Leather Gloves 5000→20 … White Gauntlet 30000→50; Rocket Glove / Star Glove / Dragon Buster 100000→60/70/70 |
| Staff | Magic | 2 | Focus Staff 3000→20 … Cane's Staff 18000→50; Spirit Staff 80000→60; Divine Staff 100000→70 |
| Shield | Defense | 2 | Wooden Shield 500→15 … Legendary Shield 20000→55; TH Shield 100000→65 |
| Shield (elem) | Def+element | 2 | Amber/Salamander/Pearl/Jade Shield 5000→15 (Earth/Fire/Water/Wind) |
| Charm | M-Defense | **3** | Souvenir Charm 1000→20 … Miracle Charm 30000→55; Omnicharm 100000→65 |
| Charm (elem) | M-Def+element | 3 | Sand/Blazing/Shell/Wing Charm 10000→15 (Earth/Fire/Water/Wind) |
[DATA]. Elemental gear likely gives that element's resistance (same-element rule §3): lead.

### 6b. Utility equipment
| item | price | effect | src |
|---|---|---|---|
| Speedboots | 1000 | move speed up | [DATA] |
| Winged Boots | 1200 | enables **Airdash** | [DATA] |
| Mermaid Shoes | 5000 | water move speed up | [DATA] |
| Eskimo Shoes | 5000 | no sliding (ice) | [DATA] |
| Strongarm / Superarm Band | 5000 | crit rate up | [DATA] |
| Magic Necklace | 10000 | cast speed up | [DATA] |
| Backscratcher | 2000 | gem auto-pickup | [DATA] |
| Cat Statue | 5000 | auto money pickup | [DATA] |
| Antivenom | 500 | cures (prevents?) paralysis | [DATA] |
| Soul Pendant | 100000 | auto-revival | [DATA] |
| Earth/Flame/Water/Wind/Food/Coin Emblem | 100000 | that drop type spawns more | [DATA] |
| Music Box / Old / Antique Gramophone | 100000 | sound-test options | [DATA] |
| fishing poles: Teacher's Pole 2000, BlamFisher RX 5000, Old Man Pole 8000, Bassmaster Pole 15000 | | enable fishing | [DATA] |
Shoes multi 2; all other rows multi 1 [DATA].

### 6c. Sword crystals (type 100, multi 1)
Poison 30000, Paralysis 30000, Fire / Water / Earth / Void (strips foe magic) 20000: element on the sword +
**hold attack = power attack**; Air 20000 = fast attack; Darkness 20000 (amount −10, "use at your own risk") [DATA].

### 6d. Consumables
- Food (heal HP; also a drop type): Walnut Bread 1000→10, Egg Toast 3000→30, Roast Chicken 5000→50, Ham Sandwich 10000→100 [DATA].
- Ferromin (Max HP up): Ferromin 1000, G 5000, FX 10000, R 20000, S 40000, L 60000, Omega Ferromin 100000 (`Max HP WAY up`);
  amount column 0 = bonus not in file [DATA].
- Treasures / materials (type 0 / 20, sell-only): 500 (Unthankful Statue) … 200000 (Gold Horn); Wyvern Horn 50000, Black Horn 100000 [DATA].
- Price = list price; sell rate unknown (lead).

## 7. Money, town, shops, world map
- Currency **`pix`** [DATA bmp/shopwin.tga, soubi_win.tga]. Coins drop in dungeons (`b_coin.tga`; Coin Emblem) [DATA].
- **World map** regions: `Terran Ruins`, `Town`, `The Plains` visible; other ruins `Ignan`, `Aquan`, `Zephyran` [MAN map.jpg][EXE].
  Dungeon list per region with `Story Mode` + per-area entries (`BestTime --:--:-- Treasure`, `Clear!`) [MAN map.jpg][EXE].
- [RD shop] Aira's prices: buying the same thing again costs **double** each time (Cat Statue 5,000 → 10,000). She pays **half** the base price, 3 % less for each one sold before, never
  under a twentieth; an item she does not take is red with dashes. Buy / Sell / Talk / EXIT: left / right; A asks first, then Yes / No.
- **Town**: item shop of **Aira** (`Aira's Shop` events), fortune-teller's mansion (hints for Max HP, §5), chapel/priest [EXE].
  Shop menu labels: `Talk`, `Sell`, `EXIT` (+ buy, label not a string) ; confirms `Buying %s. Are you sure?` / `Selling %s. Are you sure?` [EXE].
  Shop stock grows with story (`I have some new items in stock!`); dev `/shopall:1` lists all [EXE][DATA config.idx].
  [RD leg15] Stock = pages of the table 0x52e86c picked by story bytes (Ch5: White Gauntlet 30000, Big Shield 8000, Popular Charm 6000,
  Hallowed Charm 20000, Cat Statue 5000, Void Crystal 20000, Ferromin FX 10000, Ferromin R 20000). **Buy price doubles per purchase of
  that item** (slot +12844 + 4·id). Sell = list/2 × 0.97^(times sold) (slot +13356 + 4·id), floor list/20; equipped items can't be sold;
  only a 99-per-item cap in the inventory add. Leaving: EXIT + A takes ~145 ticks — a pause opened before that is in the shop scene and
  its save resumes on the world map.
- **Travelling merchant** in the forest near some ruins (`Just looking is free!`) [EXE].
- **Fishing**: famous fisherman on the plains; needs a pole equipped; 48 catch rows in `fish.txt` incl. trash (Can, Boot);
  size record `Record %3d.%dcm` [DATA][EXE]. Details → `side-content.md`.
- Day/night: no time-of-day system found; NPC lines mention dinner and `bgm/night.wav` exists [EXE] (lead: story-driven only).

## 8. Saving, practice, treasure
- 3 save slots; empty slot = `SLOTn NEW GAME` (full-width text) [MAN gametop.jpg][REPO docs/findings/screen-text.md]. File `save.dat` [EXE].
- Pause `Save`: anywhere allowed; **saving in a dungeon ⇒ reload resumes at the world map** (`Game will resume from the
  the world map.`) [MAN rul][EXE]. Some places: `Cannot save here.` [EXE]. Message `Game Saved` [EXE].
- `Cannot change equipment until the dungeon is cleared!` [EXE] (context: lead).
- Clear: `Save your victory data?` [EXE] (post-game save: lead).
- **Practice Mode**: after clearing an area, the world map lets you pick single areas; timer runs; best time + treasure
  tracked; items found are kept; **no plot progress / no unlocks** in practice [MAN sinan].
- **Treasure**: every area has one hidden chest with an area-specific reveal condition (+ open chests); found ⇒ `Clear!`
  on the world map [MAN sinan]. Hints: fortune teller (`Break the barrels!`, `Do one lap without stopping.` …) and
  shop (`A hint? In Earth 4, … you don't always need to lock on.`) [EXE]. Details → `side-content.md`.

## 9. Menus (verbatim)
- **Title**: `Start Game`, `Delete Saved Game`, `Options`, `Quit Game` (fresh) [REPO title-flow.md]; extras with clear data:
  `Credits`, `Jukebox Mode`, `Event Player` (+ `Load Game`, `Return to Town`, `Return to Title Screen` strings) [EXE].
  `Deleting Game. Are you sure?` [EXE].
- **Pause (story)**: `Return to Game`, `Equipment`, `Items`, `Spell List`, `Options`, `Save`, `Return to Title` [MAN gamemenu01.jpg].
  Left: stats + `Play Time` [MAN]. Help lines: `Return to the game.`, `Change equipment.`, `Check your inventory.`,
  `See possible magic combinations.`, `Change options.`, `Save your game data.`, `Return to the title screen.` [EXE].
- [RD pause-pages] Story menu: one B leaves a page, the next closes the menu. Items: A sorts by item number, R enters the fish grid (3 columns, 16 rows, the last row has one
  place), L in its first column leaves it.
- **Pause (practice)**: `Return to Game`, `Restart`, `World Map`, `Items`, `Spell List`, `Options`, `Save`, `Return to Title`
  [MAN gamemenu02.jpg]; confirms `Restarting practice. Are you sure?`, `Returning to world map. Are you sure?` [EXE].
  `Returning to title screen. Are you sure?` [EXE].
- **Equipment**: `Equippable Items`, `Equipped Items` boxes [DATA soubi_win.tga]; `Remove Equipment` (`Remove all equipment.`),
  `Cannot equip.` [EXE]. **Items**: `Arrange Items` (`Arrange your items.`), `%sx%d` counts [EXE].
- **Options**: `Chante's Advice`, `Message Speed` (`Fast`/`Normal`/`Slow`), `VOICE`, `MUSIC`, sound-effects volume [EXE];
  title Options: R/L change a value [REPO title-flow.md].

## 10. Modes / unlockables
- `Story Mode`, Practice (per area), `Full Tutorial`, `Tutorial 1–3` [EXE][MAN].
- **Survival Dungeon** with floors (`Floor # %d`; `There really is an end to the Survival Dungeon!`), `Domination` (label, lead) [EXE].
- Extra area names beyond the 4 ruins + final castle: `Forest, the First`, `Forest, the Second`, `Rat Hole`, `The Lonely Ship` [EXE] (route → `walkthrough.md`).
- No difficulty select found [EXE].
- Sound-test items (§6b), `Jukebox Mode`, `Event Player` [DATA][EXE].
- Enemy model names [DATA idx/, xfile/]: slime, kinoko / g_kinoko (mushroom), killer_bee, kurage (jellyfish), ghost, skelton,
  nomal_knight, book, bom, mouth, omu, otama, sakana (fish), hato; bosses golem_g, kani (crab), wyvern, boss_omu, maou;
  boss name plates `name_kani`, `name_kurage`, `name_waiban`, `name_shadou`, `name_lassboss`, `s-gorem` [DATA bmp/].

## 11. Facts to verify in rhost
1. Bit ↔ action: 0x20 = Jump and 0x80 = Camera confirmed, 0x10 = Attack consistent ([RD fld] field-state.md); still open: 0x40 = Magic, cam rotation 0x200/0x400.
2. Default keyboard keys for move (arrows?) and pause (Esc vs a mapped key); decode `pad0*/pad1*` codes.
3. Spell rows ×3 / ×4 (Fire Wall/Heal/Tornado/Meteor Impact; spirits) and mixed-element results; is element = first stone always?
4. Stone storage cap (5?); start count 2 per cast; when 3 / 4 unlock.
5. Equip slot count at start (2?) and the 3/4/5 unlock points; same-type multi-equip limit.
6. Death: game over → title? continue from save? money/items lost?
7. Ferromin Max HP amounts (file says 0); fortune-teller Max HP cost per hint.
8. Shop stock per story stage.
9. Combo length, jumpstep i-frames (`steptime:35`?), hold-to-cancel duration for magic.
10. Same-element immunity: zero damage or reduced? Elemental shields/charms = resistance?
11. `Cannot change equipment until the dungeon is cleared!`: where it fires.
