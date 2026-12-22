# Walkthrough — route spine (EN, Steam)

Spine = **[LYNX]** (EN, prologue..Zephyran) + **[DEV]** (JP v1 fan-translated, complete incl. Sealed Palace,
ending, extras); stage names per **[EXE]** (EN). Paraphrased. Every fact tagged; guide fact = lead until `[RD legNN]`.
🔑 = progress-required · 💎 = optional loot · ⚠ = danger / missable. Boss detail → `bosses.md`. Hidden-chest
recipes in full → side-content (other agent); here only the ones that gate movement / the route.
[DEV] names are from a JP-version translation (e.g. "The remains of Earth" = Terran Ruins, "Fuelmin" =
Ferromin, "Kane Lu Honua" = Terran Golem); EN names used below, JP-guide name in brackets where it helps.

## Sources

| tag | author / title | URL | good for | got |
|---|---|---|---|---|
| [EXE] | chantelise.exe strings (`$CHF_EPHE/decompiled-ida/steam/strings_ida.tsv`: stages 0x52dbf8..0x52de84, NPC lines 0x52fb03..0x530d00, event titles 0x531f28..0x5323ec, bgm 0x531740..) | local | EN stage names, NPC hints, Event Player titles | local |
| [MAN] | game HTML manual `$CHF_EPHE/game/chan_manual/manual/data/{story,rul,sinan,magic,cotrol}.htm` (ASCII / cp932) | local | premise, stage-clear rule, Practice Mode, treasure, save rule | local |
| [LYNX] | lynx10 (Kelvin Soh), *FAQ/Walkthrough* v0.7 (2011-08-12; covers Plains..Zephyran, Sealed Palace "coming soon") | https://gamefaqs.gamespot.com/pc/980250-chantelise-a-tale-of-two-sisters/faqs/62794 | best EN spine: chapter events, per-stage enemies, boss tactics | **Wayback** 20131128144654 (www.gamefaqs.com URL; the 2019 gamespot snapshot gave "not archived" during IA recovery); live not tried (Cloudflare per brief) |
| [DEV] | Devastator (Illusion.Subs), *Chantelise ~Chante & Elise's Story~* site (JP v1, 2010) | http://blackguard.darkstargamers.com/Chantelise/Walkthrough | only complete route: town events per chapter, shop lists, Sealed Palace, ending, Survival Dungeon, Familiar Forest, church hint costs | **Wayback** 20100806 / 20101002 (found via [LYNX] link); collapsed "Show" sections expanded by clicking in the laptop browser |
| [NEO] | NeoRash, *All Treasures* (Steam) | https://steamcommunity.com/sharedfiles/filedetails/?id=460357491 | full EN stage list of every area + extras | fetch cache (sibling agent's laptop fetch) |
| [WUR] | Wurugai, *Secret Treasure Guide* (Steam; Plains..Zephyran) | https://steamcommunity.com/sharedfiles/filedetails/?id=153767053 | EN priest riddles, stage layout notes | fetch cache (sibling) |
| [C71] | 博丽神社的巫女小姐, *(C71) Chantelise攻略档* (Steam, Chinese) | https://steamcommunity.com/sharedfiles/filedetails/?id=2809472019 | short boss tactics per ruin | fetch cache (sibling) |
| [FISH] | ArkTicP, *Fish! Fish everywhere!* (Steam) | https://steamcommunity.com/sharedfiles/filedetails/?id=231786423 | fishing-rod gate | fetch cache (sibling) |
| [FAN] | Chantelise Wiki (fandom): Bosses, Boss guides, Town, Tips & Tricks | https://chantelise.fandom.com/wiki/Bosses | EN boss names, short boss notes | live (laptop) |
| [JILL] | Jill of Trades, *Chantelise Final Battle Guide* (Steam) | https://steamcommunity.com/sharedfiles/filedetails/?id=117859714 | 3-wave final battle | live (laptop) |
| [CLAY] | Claytonic, *Chantelise: Easy Final Boss Guide* (Steam) | https://steamcommunity.com/sharedfiles/filedetails/?id=1112879490 | Darkness Crystal route for the final battle | live (laptop) |
| [STEAMD] | Steam discussion "Question regarding completing the game" | https://steamcommunity.com/app/70420/discussions/0/618453594750395344/ | Survival Dungeon open before Sealed Palace | live (laptop) |
| [STEAMD2] | Steam discussion "The game crashes when I beat the final boss" | https://steamcommunity.com/app/70420/discussions/0/358416600606377629/ | final-kill crash report | live (laptop) |
| — | GamerFuzion 9-part walkthrough | https://www.gamerfuzion.com/chantelise-a-tale-of-two-sisters-walkthrough-strategy-guide-pc/ | nothing: index page = embedded videos only, no text | live (laptop) |
| — | Hardcore Gaming 101 | https://www.hardcoregaming101.net/chantelise/ | nothing: "under maintenance" | live (laptop) |
| — | GOG forum thread | (brief) | not tried (time; [DEV]+[LYNX] covered the route) | — |

No source returned `BLOCKED:`.

## Game structure
- Premise: Elise (human, greatsword) + sister Chante (turned into a fairy on a red-moon night, casts magic)
  seek the witch to undo it [MAN].
- Hub = small town [EXE "Cozy Town"]: Aira's shop (only shop: gear + Ferromin = max HP), fortune-teller's purple
  house on the west side (Elma), church north side (priest, from Ch2), fountain [LYNX][DEV][FAN]. Town = respawn
  point after game over [FAN].
- Leaving town → world map: pick town / The Plains / an unlocked ruin [DEV]. Each ruin = 6 story stages (stage 6 =
  boss) + 1 hidden 7th stage [FAN][NEO][DEV].
- Stage rule: kill every red-dot enemy to unlock the exit; cleared exits stay open on later visits (enemies
  respawn but need not be killed) [MAN][LYNX].
- Death mid-ruin: re-enter via **Story Mode**, restart from stage 1 of that ruin; Practice Mode never advances the
  plot [LYNX][MAN].
- Save: pause-menu Save anywhere; a save inside a dungeon reloads at the world map [MAN].
- Practice Mode: world map → single stage (timer, best time, "Clear!" = hidden chest found); use it to rehearse
  bosses and farm [MAN][LYNX][EXE].
- Hidden chest per stage (riddle condition); priest sells riddle hints for max HP (−1..−5 per hint, paid once)
  [DEV][FAN]. Repeating a found secret only gives a token treasure [FAN].
- Hidden 7th stage of a ruin opens once all hidden chests of that ruin's stages 1–6 are taken [LYNX][DEV].
- Shop prices double per purchase of the same item [FAN] UNVERIFIED (single source). Money best spent on Ferromins
  (max HP) [LYNX][DEV].
- Growth by story (not by EXP): stones per spell 2 → 3 at Ch3 [LYNX][DEV] → 4 by the Sealed Palace [DEV]
  (exact unlock point: gap); equip slots 2 → 3 after the Terran boss [LYNX] → 4 at Ch4 [LYNX][DEV]
  (→ 5 via a post-game dungeon [CLAY]).
- Elements: Fire(red) ↔ Water(blue), Earth(yellow) ↔ Wind(green) are mutual weaknesses; reticle colour = enemy
  element [LYNX][MAN]. Skeletons revive unless the killing blow is magic (or an elemental crystal is equipped)
  [LYNX][FAN].

## Area order (story)
| ch | title (EN [LYNX] / JP-tr [DEV]) | town trigger → unlock | area |
|---|---|---|---|
| prologue | — | title → Start Game | The Plains: Tutorial 1–3 [EXE][LYNX] |
| 1 | The Fairy and the Swordsmaiden / Fencer and Fairy | talk to villagers → back to Aira → fortune-teller → **Terran Ruins** [LYNX][DEV] | Terran Ruins |
| 2 | Welcome to My Mansion of... Wait, What? | beat Terran boss → fortune-teller event → **Ignan Ruins** + **Familiar Forest** (merchant) + church [LYNX][DEV] | Ignan Ruins |
| 3 | The Blue Rose / The flower that lives in the water | beat Ignan boss → play as **Elma** (Elise look-alike) → **Aquan Ruins** [LYNX][DEV] | Aquan Ruins |
| 4 | On the Night of the Red Moon | beat Aquan boss → Elma's house → **Zephyran Ruins** [LYNX][DEV] | Zephyran Ruins |
| 5 | Fortuna Favors the Bold | beat Wyvern → 3 scenes at Aira's → save → **Sealed Palace** + **Survival Dungeon** [LYNX][DEV] | Sealed Palace → ending |
| post | — | all hidden chests (incl. Sealed Palace) → Familiar Forest stages fightable [DEV][C71] | Familiar Forest, Survival Dungeon |
Order earth→fire→water→wind also in NPC line "Earth, Fire, Water, Wind..." [EXE]. Ruins open one at a time (no
free order) [LYNX][DEV].

---
## 0. The Plains (prologue)
- Stages: Tutorial 1 (controls), Tutorial 2 (magic), Tutorial 3 (first free control; kill all green slimes, exit
  north) [EXE][LYNX][DEV]. Later selectable from the map, incl. "Full Tutorial" [DEV][EXE].
- Chante casts the **last-picked** stone first; stones can't be reordered [LYNX]. [RD leg01] confirmed: a kind-3
  stone picked last was cast before two kind-2 (Fire) stones.
- [RD leg01] Tutorials 1–3 are **one map** (`map` 1, no reload): the slime fight → Aira rescue event (right after it,
  on the meadow) → magic lesson → Tutorial 3 = the full HUD turning on (f8491); Tutorial 3 = 22 green slimes + 4
  purple (inactive at their spawn (-162, -92), not needed); exit north-west at ~(-58, 196) → town (`map` 0).
- [RD leg01] Plains slimes do no damage to a fresh Elise (HP 30, Def 13): a green slime sat on her ~600 ticks.
- 💎 Tutorial 3 east slope: 4 purple slimes, very high defence → Golden Pedestal (money item); come back with gloves
  [LYNX][WUR][NEO].
- Ch4+: fisherman by the west lake of Tutorial 3 → Fishing Rod after a few talks [LYNX][FISH].

## Ch1 town
1. 🔑 Scene at Aira's (meal) → free roam [DEV]. [RD leg01] meal event → post-meal talk at the shop door → free roam
   (control at f17877); arrival at (0, -40).
2. 🔑 Talk to villagers — CONFLICT: all 5, each conversation to the end [LYNX] vs only the old man + woman by the
   fountain [DEV] → talk to everyone to be safe. [RD leg02] DEV is right: only villager types 9 (near (7, −7), all 4
   bubbles) and 10 (near (−24, 10)) gate the next event (save-slot bytes +14252 / +14253); types 57 / 58 / 59 are
   flavour. Villagers talk in speech bubbles (`event` stays 0).
3. 🔑 Back to Aira's (event) → fortune-teller's purple house (west) → map shows Terran Ruins [LYNX][DEV].
   [RD leg02] Aira's door (−34, −14.2) + A = bed scene → next morning (+14268; Chante: "goin' t'talk t'the
   fortune-teller"). Elma's house = the door at (44.2, −4.2) (east of the arrival in world x; on screen it depends
   on the camera): its event reads "CURRENTLY OUT … at the Terran Ruins" (+14269, +14260); no visit inside. The
   world map (town south edge) then has 3 points: town, The Plains, Terran Ruins (L from town); Story Mode → `map` 2.
- [RD leg02] Town obstacles for `rd walk`: a planter x −19..−7, z −30..−16; south of (8, −14) blocked. Detours:
  (−19, −10) ↔ (2, −10), (2, −14) ↔ (2, −32).
- Shop: Leather Glove, a MATK stick, Wooden Shield, Ferromin (+10 max HP) [DEV]. Start HP 30 [LYNX].

## 1. Terran Ruins (earth) — Ch1
Stages [EXE]: Path to the Ruins → Ruined Main Gate → Grand Staircase → Hall → Cave → 🔑 Deepest Caverns (boss) →
Insect King's Lair (hidden).
1. Path to the Ruins: blue slimes, caterpillars (rolling) [LYNX]. [RD leg02] `map` 2: 25 enemies (actor types 1 / 2),
   60 HP each; one hit = 6 damage to a fresh Elise (HP 30, Def 13): the first damage observed (f22306). Coins 10 pix.
   The clear (`clear`, last kill f25976) starts a 120-tick banner that freezes Elise, and the script spawns a type-12
   actor at (4, −55) (so `count(actor)` = 1 after the clear). Forward exit `pz > 128` → `map` 3 (Ruined Main Gate:
   41 actors incl. 12 of type 11). [RD] The back exit goes to the world map; town from there respawns at (0, −40)
   with HP refilled (seen in a search branch).
2. Ruined Main Gate: 💎 open chest in a small cave west of the bridge = Souvenir Charm (MDEF) [LYNX]; 💎 hidden:
   hit one of the 4 pillars → Wooden Shield [WUR][NEO]. Stock 6 attack stones before moving on [LYNX].
   [RD leg03] 41 actors = 12 blue slimes (type 1, 30 HP), 17 caterpillars (type 2, 60 HP), 12 green slimes (type 11,
   never hit). Caterpillar groups ≈ (−13, −65), (−96, −55), (−57, 30), (47, 53); greens ≈ (92, −46), (75, 36); north half over
   the central bridge (x ≈ 0, z −30 → 15). Clear f36415 opens the gate (same tick) + 120-tick banner. Ungeared, a caterpillar
   pile-up kills from 24 HP in 4 hits (2 deaths in throwaway branches). Drops: stones, coins (kind 6), heals (kind 87: `A`).
   Pillar trigger not found (script `0x44a010` has no pillar logic: lives elsewhere); Souvenir Charm chest not visited.
3. Grand Staircase: ⚠ floating eyeballs (magic hits hurt; jump-attack or 1-stone spell) + flame caterpillars;
   💎 hidden: break all torches (9) → Leather Gloves [LYNX][NEO].
   [RD leg03] 17 actors = 10 eyeballs (type 0, 25 HP, float 4–8 above Elise), 4 blue slimes, 3 flame caterpillars (type 14,
   60 HP). Eyeball magic = 9 dmg; jump attack (`B`, `A` 4 ticks later) = 22. One eyeball hangs over the stair edge out of sword
   reach: lock on + 1-stone green = **Thunderball, 178** (f45046, picture). Clear f45046 → Hall f45406. Torches not attempted.
4. Hall: skeletons (finish with magic), yellow slimes, eyeballs — kill eyeballs first [LYNX].
   [RD leg03b] 31 actors = 2 skeletons (type 3, 80 HP), 21 type 13 (40 HP, no revive), 6 eyeballs, 2 flame caterpillars. A sword
   "kill" on a skeleton refills its hp and it rises after 100 ticks; any magic killing blow finishes it (one red / one blue finished
   low-hp ones; one green killed a full one from ≤ 5 units, missed from 11; one yellow = 2 dmg). Clear f53370. Forward exit = up
   the central stairs (0, 22) → (0, 50) → `pz > 77`; off the stair line a pocket at x 8.8–12, z 41–47 traps Elise.
5. Cave: crowded; ⚠ for its hidden chest **do nothing first**: run to the exit, kill the skeleton that spawns there
   as the first kill → **Speedboots** 💎 (route-useful) [LYNX][WUR][NEO].
   [RD leg03b] winding: the straight walk north stalls at pz ≈ 62 on the east; route via the west column (x ≈ −30, z −10 → 46)
   then north. Entered f54775, cleared f67996 (Speedboots not taken).
6. 🔑 Deepest Caverns: **Terran Golem** (bosses.md #1). 💎 west chest Ham Sandwich (heal, one-time only) [LYNX][DEV].
   After: equip slot 3 [LYNX].
   [RD leg03b] Entered f69756; intro until `bossclock` 970 (f71976). Golem body 1500 HP, arms 350; hits 11–12; 5 green slimes
   spawn with it; a pot near (−31.5, −2) drops a coin. Killed f73740 with green+red casts (≈ 490 each) + one green; body tick 60
   kills every other actor; Elma's event f74440 → town f75044 (hp refilled, **3rd equipment slot shown**). `clear` stays 1 from the
   Cave on `map` 7. Ham Sandwich chest = likely prop kind 7 at (−54.2, −20.1), not opened. Ferromin (arms) not attempted.
7. Insect King's Lair (hidden): 3 giant bugs [LYNX].

## Ch2 town
- 🔑 Fortune-teller event (Elma) [LYNX][DEV]. Aira: new dialogue + stock (Solid Gauntlet, Wizard's Staff, Water
  Crystal 20,000 — strong vs Ignan boss, Ferromin G) [LYNX][DEV].
- Church (north, middle-left, not on minimap) now open: hints for max HP [LYNX][DEV].
- Map: Ignan Ruins + Familiar Forest (travelling merchant, slightly different stock) [LYNX][DEV].
- [RD leg04] Order: Elma's door (44.2, −4.2) → events `iv1_9` → `iv2_1` (sets +14271 `st_elma2`, +14261 `st_ignan`, +14265
  `st_forest`; world map then 5 points, Ignan = point 3) → Aira's door → `iv2_3` (+14274 `st_aira2`) → shop. Map-info door
  (23, 42) opens with +14271 (not visited). Shop stock (Ch2): Leather Gloves 5000, Tough Gloves 10000, Focus Staff 3000,
  Magician's Staff 5000, Wooden Shield 500, Water Crystal 20000 — no Ferromin listed. **Price doubles per purchase
  confirmed** (Wooden Shield 500 → 1000 → 2000). Wooden Shield "can multi-equip", +15 Def each (13 → 28 → 43).
  ⚠ rhost: `iv1_9` crashed retail once (event-file over-read, `docs/findings/engine-quirks.md`); a world-map round trip
  before the door avoided it.

## 2. Ignan Ruins (fire) — Ch2
Stages [EXE]: The Mountain Path → Volcano Path → Lava Pools → Entrance to the Ruins → Halls of Flame → 🔑 Mural
Room (boss) → Colliseum (hidden).
1. Mountain Path: mushrooms; ⚠ bees inflict paralysis (slow) and respawn until their 2 hives are destroyed [LYNX].
   [RD leg04] `map` 9, 33 actors: hives = type 30 (250 hp) at (13, 49) / (12, 55), 7.5 up — jump attack (B, A 4 ticks
   later) 24–26 per hit; bees type 18 (18.75 hp), mushrooms type 16 (50 hp); hits 1–2 at Def 43; heal pickup +10.
   8 enemies dormant on a raised east band (x 65–90, h 24; in from the SW: (−33, −38) → (−1, −55) h18 → (55, −68) h22;
   knock-back drops them). Exit = upper pad (−1.5, 100) h22 via the zigzag ramp (23, 72) → (33, 68) → (30, 59) →
   (20, 55) → (−7, 37) → crest (−30, 20) h33; forward edge `py > 20 and pz > (px+2)·0.43 + 100`.
2. Volcano Path: spiral climb, ⚠ rolling boulders (hug the side); 💎 small cave on the left near the top =
   Focus Staff; hermits near exit (magic from range) [LYNX].
   [RD leg04] `map` 10, 50 actors on arrival; boulders = actor type 38 spawned every 220 ticks; forward edge
   `py > 115 and pz < (px+146)·0.5 + 240` (code-read).
   [RD leg04b] types 11 ×8 (37.5 hp), 2 ×13 (75), 16 ×19 (50), 13 ×8 (50), 22 ×2 (hermits, 75, h 100). Boulders = hazard
   pool `haz` (0x9cb0008) kind 38, **not** actors; 1 dmg at Def 43. Two heal drops (kind 87, +10 each) took hp 8 → 28. Clear
   sets `clear` = 3 (f121302); edge crossed at (−143.3, h 118, 241). Cave (−90, h 19.7, 108): barrel (prop 4) + chest (prop 7)
   that did **not** open to sword / jump attack / cast (opener unknown; Focus Staff not taken).
3. Lava Pools: red slimes spawn endlessly (not required); floating fireballs explode on death — last hit by magic
   from range. Right path blocked by barrels: smash them unless doing the hidden chest [LYNX].
   [RD leg04b] `map` 11, 36 actors: types 17 ×26 (100 hp), 18 ×5, 41 ×5 (fireballs, 100: 4 contact / 5 death blast; a
   locked-on 1-stone cast killed 3 unhurt). Red slimes = type 40, every 180 ticks (≤ 2 per point); clear (`clear` = 1) counts
   live actors with type != 40 (`lava_left`, script 0x44f600). Lava pit: −3 hp, back to (0, −100). The barrels (3 at
   (−31..−36, −68..−71), 1 at (7, −91)) do **not** block the exit; forward edge `pz > 106` after the clear → `map` 12.
4. Entrance to the Ruins: skeleton piles on both landings (3 flights up); after all dead a **giant fireball** spawns
   mid-room [LYNX].
   [RD leg05] `map` 12, 37 actors: eyeballs type 39 ×9 (106 hp, fly at y 5–6), type 17 ×9 (100), fireballs 41 ×2,
   skeletons 38 ×16 (100: 7 per landing at h 18.8 + 1 on each upper ledge (±33, h 33.9, 107)), shell enemy 24 ×1 (75).
   The arrival 16-hp hit = eyeball fire projectile (hazard kind 14, ~0.3 u/tick); jump attack 21 per hit on eyeballs.
   Skeletons: sword to ≤ 45 hp, then any 1-stone cast finishes (magic kills drop stones); 1-stone red = short flame ~3.5
   ahead (face the target: lock-on does not turn Elise). Fireballs 41: green 1-stone cast 94–95, death blast hits at 8.9
   (−4), not at ~14. Stair rails x ±5.13: landings by jumping the rails; upper ledges by jumping E/W from the top (h 32.3).
   Giant fireball (type 46, 625 hp) spawns at (0, 10, 0) when only type-24 actors are left **and** Elise is within 30 of
   the centre (`fb_phase` 0 → 1 → 2 after 120 ticks; clear only in 2): red+green 2-stone cast 115, locked on from ~11.
   Shell enemy (type 24, (−11, 18.7, 123), not counted for the clear): its death reveals a hidden chest (prop kind 8 at
   (−35.8, −67.2), y −8.25 ⚠ old prop-pool offsets: suspect, re-read; not opened — Standard Charm per guides). 3 heal drops on the landings. Exit gate prop opens
   with the clear (`gate12`); forward edge `pz > 140`. `boss_live` here = an eyeball's slot (no boss).
5. Halls of Flame: ⚠ armored knight — only its back is vulnerable (slip behind as it raises the sword); upper floor
   ghouls (hittable only when opaque); ⚠ 3 floor gaps on the north corridor; exit = drop into the rightmost gap
   [LYNX]. 💎 hidden: one non-stop lap of the upper corridor → **Winged Boots** (air-dash; many later chests need
   it) [LYNX][WUR][NEO].
   [RD leg05] `map` 13, 35 actors: skeletons 38 ×12, eyeballs 39 ×14, type 44 ×8 (?), knight 36 ×1 (250 hp). The clear
   needs every actor dead (no type excluded); forward `pz > 248` after it. Winged Boots (script 0x4501a0, code-read):
   9 checkpoint flags 0x9dbe6bc[9] (table 0x529fc4, all at y 22, each within 10 xz / 10 height); every flag resets on
   any tick with no button held or `py < 20` → "non-stop" = some button held every tick on the upper floor; 9 set →
   0x446dd0.
   [RD leg05b] Two sunken lava pits flank the arrival ramp (x ±10..25, z > 12.85): lava = 1 dmg + knock-out (repeatable);
   enemies knocked in die at once (knight 221 → 0, f156327 — the cheap knight kill). Knight (type 36, 250 hp; facing f32
   actor +1052 = atan2(dx, dz)): front sword hits **do** land (5 / 4 / 16 per combo; the back-only rule did not hold: by the code
   the *way of the blow*, so where Elise faces, is measured against the knight's facing, not where she stands; the same on every map, [combat.md](../engine/combat.md#her-sword)).
   Eyeball fire (hazard kind 14) 1–2 per hit at Def 43, but 4 converging killed Elise from 17 hp in 3 ticks. Type 44
   (93.75 hp) = translucent wall ghoul (picture f177700, lead). East stairs up: (8, 49) → (33, 55) → (42, 81), h 22.5
   (west mirrored). Winged Boots lap done (9 checkpoints, a direction held every tick, gap at x −13..2 jumped): 0x446dd0
   only **reveals** the chest (once-byte 0x9b272e8[14] = 1; chest prop kind 8 state 3 → 0; reveal countdown 120) at
   (−13, 32.3, 129) ⚠ position read with the old prop-pool offsets (next slot's: suspect, re-read), not reached / opened. Kind 7 / 8 chests open (code-read, FUN_00438480
   prop loop) — [RD leg07] **one melee hit** opened the kind-7 Music Box chest, so "magic object" was wrong; attack object of type 2 / 3 / 4 / 22 / 25 / 27 hitting it above its base, 1 hp, item via
   0x437ef0. Exit: drop through the north-corridor gap at (−10, 172) → corridor at h 9.2 → north, `pz > 248` → `map` 14.
6. 🔑 Mural Room: **Volcanic Crab** (bosses.md #2). Story: Elma appears at the mural; Elise collapses [EXE].
   [RD leg05c] `map` 14 (mapscript 15, `sub_44E070`): intro to bossclock 519, crab (type 34) spawned f182914 → 4 pits f192367 →
   killed f211965 (2-green Blitz) → town, Ch3 (Elma playable) f215552. Numbers: bosses.md Gaps. Item 40 appeared in the inventory
   during the fight (source not traced).
7. Colliseum (hidden): giant versions of known enemies [LYNX].

## Ch3 town — play as Elma
- 🔑 Elma takes Elise's place (pink hair) for the Aquan Ruins; spells up to **3 stones** (Heal = 3 blue) [LYNX][DEV].
- ⚠ Visit Aira now: her event must be seen to shop during Ch3; skippable/missable [DEV].
- ⚠ Church visit as Elma = a scene only reachable now [DEV].
- [RD leg06] Aira's Ch3 event (iv3_4) f215859 (`st_aira3` +14280; gate +14277 == 1, +14287 == 0). Ch3 stock: Leather Gloves 5000,
  Tough Gloves 10000, Focus Staff 3000, Magician's Staff 5000, Wooden Shield 2000, Big Shield 8000, Popular Charm 6000, Water Crystal
  20000, Ferromin 1000 (+10 max HP, refills; next 2000), Ferromin G 5000, Ferromin FX 10000. The town (23, 42) "map-info" door = the
  **church** (priest sells chest locations); Elma's Ch3 scene iv8_3 (`st_church3` +14279; first visit `st_church` +14275). Item 40 (from
  the crab's 4-pit riddle) = **Strongarm Band** (crit up). Elma's stats = the same save-slot fields as Elise's (Atk 24 / Def 43 with 2
  shields / Mag 5 / MDef 10); spear. Max stones per cast = save slot +38 (`stone_cap`): 3 already at f215000.

## 3. Aquan Ruins (water) — Ch3
Stages [EXE]: Wetlands → Bridge to the Ruins → Spiral Corridor → Underwater City → Silent Church → 🔑 Guardian of the
Ruins (boss) → Waterways (hidden).
1. Wetlands: yellow fish (dash, paralysis), red fish (jump); hit from the side [LYNX].
   [RD leg06] `map` 16, 68 actors, all must die: type 1 ×26 (45 hp, jumps out of the water), 50 ×24 (37.5), 53 ×18 (75). Sword ~9 per hit
   on 50 / 53, ~14 on 1; their hits 8–12 at Def 43. A 1-stone red Fire Ball or green Thunder Ball killed any of them in one cast; blue Aqua
   Splash did 0 to a type 50 (same element); yellow never killed. Sword hits drop stones, magic kills drop coins (obj kind 5 = money too).
   Exit: jump the low ledge at z 306.8 (from (41.3, 306.8)) → `pz > 310` → `map` 17 at (0, −239). Hidden chest (code-read): within 15 of
   (48, 287) with `0x9c48ec4` == 0 (lead: "never touched water"), not tried.
2. Bridge to the Ruins: 2 blue bombs (fire, last hit magic), 3 armored knights — lure one at a time [LYNX].
   [RD leg07] `map` 17, 20 actors: fish type 1 ×15 (45), blue bombs 42 ×2 (120: red cast 85, melee 21, death blast 1–3), armored knights
   36 ×3 (300: **any player attack moving into the knight's front half does 0** (FUN_00438480); side / back melee 17–56; hits 5). Walled:
   no drop. Clear → `clear` 2, banner 180, gate prop (0x9dbe718) 0 → 1; forward `pz > 160`. Hidden chest (code-read, not tried): reach
   (0, −147) and (0, 79) within 20 without dropping below h 6.5.
3. Spiral Corridor: 💎 open chest to the left before climbing = **Music Box** (unlocks title Sound Test/Jukebox;
   don't sell) [LYNX][C71].
   [RD leg07] `map` 18: chest = prop 0 kind 7 at (45.5, −1.1, 56) on the ground floor: **one spear swing (`A`) opened it** (f258359, hit
   counter state −4: 1 → 0, state 0 → 2); the box (obj kind 60 = item 53 + 7; scripts 18–24 give kind 60) rises and is auto-collected 121
   ticks later (inventory 3 → 4; `0x9c5a95e |= 1` = Sound Test unlock, saved). Winged blue eyeballs type 74 (142.5 hp; blue 1-stone 41, melee
   21–24, touch 3). Flyers over the open centre sink 0.1 / tick; any actor below y −9.5 dies (9 of 21 died that way); Elma falling = −3 hp, back
   to the ground floor. Ramp 56 h per turn: (−8, 85) → (41, 70, h10) → (31, 18, h21) → (−4, 6, h30) → (−40, 40, h44) → (−21, 84, h55) …;
   exit above h 150, `pz < −1.3 − (px + 26)·0.32` (crossed (−26, −1.6)) → `map` 19.
4. Underwater City: bubble-shooting blue fish groups; jellyfish (touch = damage + paralysis) [LYNX].
   [RD leg08] `map` 19, 29 actors (all counted for the clear): fish 51 ×13 (37.5), winged eyeballs 74 ×6 (142.5; rows of hazard kind 14:
   **killed Elma from 18 hp in one tick twice**, branches undone), type 55 ×2 (37.5), skeletons 38 ×5 (120, graveyard x −49..−77, z 131..154:
   a sword kill revives, a 1-stone red / blue killing blow finishes). Exit `pz > 201` (px clamped −66..−59 past z 174; walk point (−62, 205)).
   Gravestone riddle (code-read, not tried): stand on all 8 gravestones (x −79/−71/−55/−47, z 140/161, h 2.8–4.2) → skeleton type 81 at
   (−64, 2.7, 150) → kill → chest.
5. Silent Church: many jellyfish; ⚠ giant blue bomb with long-range ice — strafe while locked on, use fire [LYNX].
   [RD leg08] `map` 20, 15 actors: bombs 42 ×2 (120), jellyfish 55 ×6 (37.5; 11–12 per hit, pack), eyeballs 74 ×6, giant blue bomb **type 83,
   750 hp**, never moves (0, h4.6, 37), ~100 ice shards (hazard kind 71) over the whole hall, 8 per hit at Def 43. Meteor Impact (3 yellow)
   locked on: area — 3 eyeballs in 3 ticks from ~49 away, 327 on the giant bomb; Fire Wall (3 red) locked on 178 + 179 + burn. **Riddle**
   (script 0x451970, code + live): break the 6 lamp stands (props kind 14, 3 melee hits each) → fish type 54 at (0, 0, 0) → kill it → chest
   revealed (prop 6 kind 8 at (−15, 12), one melee hit) = **Silver Gauntlet** (item 2, Atk 40). The other enemies need NOT die ([WUR] wrong);
   type 54 is not counted for the clear. Exit: box |px| < 4, 58 < pz < 68 on a raised floor (h 4.09) after the clear (`rd nav`, not `walk`).
   Elma's **Heal (3 blue)**: 18 / 19 / 16 → 40 each time (≥ 24, capped at max).
6. 🔑 Guardian of the Ruins: **Electrojelly** (bosses.md #3). Story: Blue Lily found/obtained [EXE]
   (CONFLICT: "Blue Rose" in [LYNX] chapter title).
7. Waterways (hidden): endurance; kill the giant ghouls (red blips far from you); porcupines respawn [LYNX].

## Ch4 town
- [RD leg08b] Straight to town after the Electrojelly ('Able to equip 4 items.': `eq_slots` 4): chapter card, 3 events (Aira's shop scene;
  story byte +14287 `st_ch4` f329422). Pause › D×5 › Save → 'Game Saved' (`saved_msg` 0x9e7bf14) — the save chain point `save:da9f18de51aec3d2`.
- 🔑 Chante flies to Aira's → go to Elma's house (across town from Aira's) → Zephyran Ruins [DEV][LYNX].
- [RD leg09] Playable: **Elise + Chante** (Elma gone). Only Elma's door is needed: her letter ("I'll be waiting at the Zephyran Ruins") sets
  `st_elma4` (+14288) and `st_zephyr` (+14263 = world-map point 5); Aira's door = the plain shop. Ch4 stock: Tough Gloves 10000, White
  Gauntlet 30000, Magician's Staff 5000, Big Shield 8000, Popular Charm 6000, Hallowed Charm 20000, Cat Statue 5000, Water Crystal 20000,
  Ferromin G 5000, Ferromin FX 10000, Ferromin R 20000. Silver Gauntlet in slot 4 (`eq_s4` +13888): Attack 24 → 64.
- Equip slot 4 [LYNX][DEV]. Aira's stock changes; plain Ferromin leaves her list (still at the forest merchant) [DEV].
- Fishing unlocked (rod: Plains fisherman) [LYNX][FISH].

## 4. Zephyran Ruins (wind; high and cold [EXE]) — Ch4
Stages [EXE]: Forest of Miasma → Emperor-Bug's Tomb → The Windmill Bridge → Engine Room → The Tempest → 🔑 Mountain
Summit (boss) → Floating Gardens (hidden).
1. Forest of Miasma: green slimes with long poison mist (attack from behind); green fish in the west lake [LYNX].
   [RD leg09] `map` 23 (mapscript 26 = 0x4522d0), 36 actors, all must die: caterpillars type 2 ×9 (120; hit 9), mushrooms 16 ×16 (80; 2),
   hives 30 ×2 (400, at (28, 6.8, 53) / (29.2, 6.8, 77); bees 18 (30 hp, 2) respawn ≤ 4 while one lives), type 27 ×6 (60, a pack, hits 2 from
   ~9 away = the poison mist), lake fish 52 ×6 (50; 1). Sword at Atk 64: 62–68 per hit (160 once). Exit `px < −73 and pz > 0` after the clear
   (`rd nav --leave`, not `walk`). Map 24: 41 actors (type 52 ×30, 2 ×6, 23 ×4, 43 ×1).
2. Emperor-Bug's Tomb: masses of green fish (side/back attacks, or shield + Super Armor 2Y); final enemy = giant
   green bomb atop the fossil — jump between fossil segments (gaps) [LYNX].
   [RD leg10] `map` 24: water floor (py −12.8, fish 52 ×30, 50 hp, ~1 dmg); clams type 23 ×4 (120, 1) on a ramp along the east wall from
   (−50.7, −6.9, 85.4) up to the east ledge (caterpillars 2 ×6); ribs up to the fossil ridge (y 23–30); giant bomb 43 (120) moves on the ridge:
   sword to 60 then a locked-on 2-red cast (a sword kill's blast knocks Elise off). **Exit = the fossil's north tip** at h 27.5: ridge →
   (10.9, 28.5, 50.8) → (5.5, 27.5, 106) → z 116.4. Hidden chest (code): within 5 of (0, 106), py > 25, and Elise never in the water this visit
   (`inwater` 0x9c48ec4 == 0) — needs a water-free route.
   [RD leg10] **Leaving to the world map refills hp to max** (scene 1 → 8; town not needed). Zephyran **Story Mode restarts at Forest of
   Miasma** (actors respawn, but its exit is open at once); a stage row = Practice Mode. Pause › Save writes the file 14 ticks after
   'Game Saved' (`save_step` 0x9e88770 → 15).
3. Windmill Bridge: north bridge broken → air-dash across with Winged Boots (also the hidden chest), else go east
   via the lower level [LYNX]. ⚠ wandering under the bridge can void the hidden trigger until reload [WUR].
   [RD leg11] `map` 25 (mapscript 28 = 0x452bb0), 33 actors: slimes 27 ×9 (60), type 22 ×4 (120, float ~3 above the deck), caterpillars
   2 ×4 / flame caterpillars 14 ×6 (120), type 36 ×1 (400, deck (0, 30.8, 2.8)), skeletons 3 ×2 (160, lower level; revive unless a locked-on
   1-stone cast), red clams 23 ×11 (120; 1–3 hp per approach: the leg's whole hp loss). "East via the lower level" = drop off the south deck
   (y 29, to z ~70) to the lower level (y −26..−30) → north to (−19, 130) → east corridor (−81, −4.7, 167) → stairs (−27, 5, 141) → north deck
   (−19, 28.3, 99) (found with `rd search --score py`, not `nav`). Lower-level pits: **−3 hp, respawn at the start** (a teleport south).
   Clear: `clear` = **2**, banner 380; the windmill-door boulder (`door25`) opens, exit `pz > 139 and py > 28`. Hidden chest (code): within
   12 of (0, 84) only while `bridge_under` (0x9dbe6bc, set the tick after py < 25) == 0 — [WUR] confirmed.
4. Engine Room: wear charms (strong eyeballs) + green slimes on the bottom floor; exit on the top level: entrance
   path down → south stairs → gear platform → stairs up [LYNX].
   [RD leg12] `map` 26 (mapscript 29 = 0x453180), 33 actors: slimes 27 ×12 (60; hit 2), **eyeballs 75 ×13** (210, fly ~6 up and follow;
   hit **30 at M-Def 10, 16 with the Hallowed Charm** (M-Def 55) — "wear charms" confirmed), type 76 ×5 (130, flying), bombs 43 ×2 (120; blast
   17; one hovers at y 86–88, reachable from the ramp top), type 25 ×1 (120, pillar top). Locked-on 1-stone casts: blue 74–79 (eyeball, bomb,
   25), green 43–49, yellow 2×10 on an eyeball; no 0. Type 25 dead (sword finish is fine) → hidden chest (11.78, 24.58, 27.89) on the north
   walkway (`chest26`) → **Hallowed Charm**. A food drop healed 21 → 51. **Exit = the highest level** (y 83.57, not the y 59.8 floor): top
   corridor west end → ramp at z ≈ −3 rising east (−48, 59.8) → (6, 83.57) → upper platform (x 8..37) → east at z ≈ −5 to px > 72.
5. The Tempest: confusing loop; to progress jump down to the lower level (left at fork 1, straight at fork 2, jump
   by the stairs on the left); giant green bomb on the east of the bottom (high HP, lightning columns); skeletons = endless
   stones if killed by sword [LYNX]. 💎 hidden: exit within 30 s → Eskimo Shoes (anti-slip on summit ice) [NEO][WUR].
   [RD leg13] `map` 27 (mapscript 30), 41 actors, all counted: skeletons 3 ×**14** (160), eyeballs 75 ×10 (210), type 76 ×8 (130; hit 18),
   bombs 43 ×6 (120; **death blast 39 hp at 1.4**, 1–2 at range, knockback off ledges), slimes 27 ×2, giant bomb 84 (1000; lightning columns =
   haz 70, 6 hp; death blast 60–80 ticks after hp 0 killed Elise from 33 up close: kill it with a locked-on red cast from > 25). Skeletons:
   sword to ≤ 45 without downing it (a sword kill = full hp + down), then a locked-on 1-stone red / blue / green cast (yellow did 0: earth?).
   **Stones drop from sword hits, not kills** (per-hit chance; kills drop coins / the type's item) — on walkways most fall into the void. Heal
   drop = obj kind 88. "Jump by the stairs on the left" = north + B off the J3 walkway (25, 104) y 38 onto the x 20..30 column (y ~0). Exit
   is high: (25, 185) y 25 → ramp south up to y 57–59 → ramp x −1..−10 north up to y 90 → walkway west to x −62 → north past pz 287.
6. 🔑 Mountain Summit: **Aeolian Wyvern** (bosses.md #4).
   [RD leg13] arrival (−69.2, −20.55, −8.4), snow slope, round arena. Script 0x453840: `summit_phase` 0 → 1 on ground above y −1, → 2
   within 24 of (0, 0) (intro); boss at phase-2 tick 622. No forward exit in the stage script.
   [RD leg14] beaten (bosses.md); horns riddle → Soul Pendant; 4-stone casts unlock after it ('I can use four magic stones at once now.').
   Story: map 30 (mapscript 33: seal scenes, chapter card) → town, one long town event (`st_ch5` sbase+14293 set, `st_ch5_go` 14292 cleared),
   then control; save there = **`save:2fd5b0f0cbd3f725`** (Ch5 town, hp 52 / 52, money 7140).
7. Floating Gardens (hidden): kill all floating eyeballs [LYNX].

## Ch5 town
- 🔑 Three long scenes (Aira, night talks) → save allowed again → Aira's new stock [DEV]. Map: Sealed Palace +
  Survival Dungeon [DEV][STEAMD].
- Prep for the end [JILL][CLAY][DEV]: HP ~300 (JILL says 500), Darkness Crystal (Crystal Hall hidden chest),
  2 ATK gloves (White Gauntlet from shop, Rocket Gloves = Sealed Door hidden), 2 MDEF charms (Hallowed Charm =
  Engine Room hidden, Miracle Charm = Path to the Palace hidden), Winged Boots to skip enemies.
- [RD leg15] ~300 max hp is NOT reachable from the shop (prices double per purchase: +204 hp ≈ 3.8M pix). Done: sold the Music Box
  (50000), bought FX + R + FX (52 → 96 max hp) + Popular Charm, equipped Soul Pendant / Hallowed Charm / Popular Charm / Silver Gauntlet
  (Def 13, M-Def 90); saved in town = **`save:17667fb639ba7290`** (hp 96 / 96, money 1140). Equipment can't change inside a dungeon run.

## 5. Sealed Palace (floating castle island [FAN]) — Ch5, final
Stages [EXE]: Path to the Palace → Crystal Hall → Sealed Door → 🔑 The Silhouette → 🔑 The Showdown → 🔑 The Last
Battle → The Lonely Ship (hidden).
1. Path to the Palace: jellyfish, red bombs, grey shield mushrooms, Gold Knight on the north bridge [DEV]. 💎 hidden:
   step on every floating platform incl. far left/right (Winged Boots) → Miracle Charm [DEV][NEO].
2. Crystal Hall: mixed enemies [DEV]. 💎 hidden (get it): break both floating crystals (air-dash or magic), THEN the
   barrel guarded by a green fish where the stairs meet → **Darkness Crystal** (charged hit steals HP; key item for
   the finale) [DEV][NEO][CLAY].
3. Sealed Door: alternating red ahrimans (kill the solid one), crown slimes (knockdown landing; fire crystal),
   ghosts, green bombs [DEV]. 💎 hidden (room empty, Aira not in the middle): walk to the blue diamond near the
   door, run back to the entrance → Rocket Gloves (JP: Destruction Gauntlet ATK+60) [DEV][NEO][CLAY].
   🔑 Approach the door → Aira opens it with a spell [DEV].
4. 🔑 **Final battle = 3 boss stages in ONE run**: The Silhouette (Shadow Elise) → The Showdown (Archdevil) → The
   Last Battle (Archdevil, last form) [JILL][CLAY][FAN][DEV]. Between 2 and 3 Elma returns in true form [DEV].
   ⚠ End of 3: scripted prompt — press **Attack** (default Z) when Chante decides to push him through [DEV].
   After reaching them once, stages 2/3 can be retried from the map in Practice/time trial [CLAY].
5. The Lonely Ship (hidden): fishing at the bow [NEO][C71].
   [RD leg16] World map: from town `U` → point 5, `L` → **point 6 = Sealed Palace**. Maps: Path to the Palace 31 (mapscript 34, clear = 4,
   exit `pz > 73`), Crystal Hall 32 (35, exit `pz > 161` north upper ring), Sealed Door 33 (36). Enemy hp ×2.5 here. **Bombs (red 41 / water
   42): death blast 30–45 even on a sword kill** — kill from ≥ 20 (locked-on cast) or Meteor Impact (3 yellow hit 3 bombs at once). Miracle
   Charm: 7 platform points, 2 are ~31 from anything reachable → needs Winged Boots (code). **Darkness Crystal**: break both crystals while
   the barrel stands (the crystals sit on unreachable islands (±79.5, −27.3, 0.1): unlocked Fire Ball, flies straight > 90 — east from (41.6,
   −9.3, 11.5), west from (−38.4, −13, 23.6) with UL), then the barrel → chest (−9.9, −24.3, 24). Sealed Door (code): door event on the first
   clear at pz > 80; through it → map 37 (3 story scenes, then The Silhouette) while save byte +14302 == 0, else map 34 directly. **Rocket
   Gloves need the stage clear flag 0x9dbe614, which a first story clear never sets** (Practice sets 2; a re-entry of an all-killed stage
   sets 1): revisit (back to 32, forward again) or Practice; then pz > 68 → pz < −67.
   [RD leg17] Sealed Door: type 19 crown slimes ×3 (2500 hp, water, M-Def 10, spawn type-20 slimes, leap; never hurt Elise) — `fight --magic
   0 2 --chunk 100` + one Meteor Impact; bombs 43 by locked-on casts. Door event at pz 80.2 is harmless (only +14300 / +14301). **Rocket Glove
   confirmed by revisit** (32 → 33: init sets clear 1, then pz > 68 → pz < −67 → chest (25, −1.5)). Town: equipped Soul Pendant / Hallowed
   Charm / Rocket Glove / Silver Gauntlet (Atk 124, Def 13, M-Def 55); Darkness Crystal + Popular Charm held (equipment can be swapped from
   the pause menu in the field); saved = **`save:f831ca37a6967151`**. **Final run** (code): Story Mode at point 6 always starts at Path to the
   Palace (map 31); 31–33 all-killed → empty on re-entry, doors open → pz > 85 → map 37 (story) → The Silhouette. Practice rows can't be the
   final run. World map point 6 → town: D, R, A.
   [RD leg18] Final run part 1: map 37 story (570 t, sets +14302) → **The Silhouette** (map 34) beaten (bosses.md) → map 35 **The Showdown**
   (mapscript 38 = `sub_455F70`); hp carries over (112 / 112 after Ferromin R), held stones carry over, Soul Pendant revival still unused.

## Ending
- [RD leg19] Ending flow: phase 9 (660 t) → events 6-1..6-3 → credits (~6,000 t; ends on 'Thank you for playing!', waits for A) →
  epilogue picture events → 'Save your victory data?' Yes → title with **Credits / Event Player / Jukebox Mode** unlocked. Cleared save =
  `save:f110433238e75ecb`.
- Epilogue "several years later"; then you may keep playing the cleared save: Aira's stock resets (no more Ferromin
  G/FX/R; S available), revisit ruins for hidden chests / hidden stages, replay the Sealed Palace to rewatch the
  ending [DEV]. Single ending per [DEV]; exe has `ed01`/`ed02` bgm [EXE] (two tracks, not proven two endings).
- ⚠ A Steam user reports a crash on the final-boss kill (another saw the ending fine) [STEAMD2] UNVERIFIED.

## Post-game / extras
- **Survival Dungeon** (opens with Sealed Palace, Ch5 [DEV][STEAMD]): 60 floors of random stages from the 4 ruins incl.
  hidden ones; boss every 10th floor; picnic merchant + chest after each boss (chest = next floor) [DEV][NEO].
  Floors: 10/30 random ruin boss, 40 dark random ruin boss, 20/50 Rat Hole boss variants, 60 Gold Wyvern [DEV];
  rewards (EN) F10 Wind Emblem, F20 Omega Ferromin, F30 Food Emblem, F40 TH Shield, F50 Star Glove [NEO]; Divine
  Staff buyable from F40 [NEO]. Advised HP 300–400 and Darkness Crystal; 2–4 h; completable [DEV][STEAMD].
  Finish → short Chante/Elise scene [DEV].
- **Familiar Forest** (node opens Ch2 with merchant; fight stages need ALL hidden chests incl. Sealed Palace)
  [LYNX][DEV][C71]: Forest, the First → Forest, the Second → Cave → Rat Hole (boss) [EXE]. Priest gives no hints for
  it [DEV]; in-game "Forest 1–4 Hint" lines exist [EXE].
- Fishing → trade fish for gear with the master fisherman [LYNX][FAN] (side-content).

## Open gaps
- When Chante gets 4-stone spells (Ch5 start? after Wyvern?) — rhost check.
- Exact Ch1 villager requirement (CONFLICT above).
- Per-stage puzzles: Chantelise stages are arenas, not switch puzzles; only movement gaps (Winged Boots) per
  sources [LYNX][DEV] — confirm in legs.
- Return-to-town / game-over money penalty: not sourced.
- [DEV] = JP v1; EN v1.x content/rewards may differ (e.g. hidden-chest rewards renamed / rebalanced).
