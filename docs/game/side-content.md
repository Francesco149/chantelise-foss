# Side content & completionism

Leads for drivers going for 100%. Guide facts = leads until `[RD legNN]`. `[DATA]` = user's own
`extract/fish.txt` / `extract/item.txt` (read at runtime, never committed).

## 0. Sources
| tag | author | URL | got | good for |
|---|---|---|---|---|
| `[GUIDE:WUR]` | Wurugai, "Secret Treasure Guide" (2013, self-declared incomplete; actually covers Plains..Zephyran, 34 riddles) | https://steamcommunity.com/sharedfiles/filedetails/?id=153767053 | live (laptop) | in-game riddle text per stage, long how-to per treasure; comments: Windmill Bridge + dupe glitch |
| `[GUIDE:NEO]` | NeoRash, "All Treasures" (2015, image guide + captions) | https://steamcommunity.com/sharedfiles/filedetails/?id=460357491 | live (captions only; images: open when lost) | **only list incl. Sealed Palace, Familiar Forest, Survival Dungeon**; also non-secret wall chests |
| `[GUIDE:FISH]` | ArkTicP, "Fish! Fish everywhere!" (2014/2021) | https://steamcommunity.com/sharedfiles/filedetails/?id=231786423 | live; fish-per-level table is an IMAGE (not read) | fishing rules, teacher trade list, per-pond fish; comments add town fountain, ZR2, AR3, Floating Gardens |
| `[GUIDE:ZHID]` | vern.zimm, "Zephyran Ruins Hidden Area" | https://steamcommunity.com/sharedfiles/filedetails/?id=653420249 | **FAILED**: fetch hung ×2 (exit 124, 0 bytes; page-specific?) + laptop busy; Wayback snapshot exists `web.archive.org/web/20251127214447/...?id=653420249` (not fetched) | — |
| `[GUIDE:C71]` | 博丽神社的巫女小姐, （C71）Chantelise攻略档 (zh) | https://steamcommunity.com/sharedfiles/filedetails/?id=2809472019 | live on 4th try (laptop; text, 5.6k chars) | per-stage secret conditions incl. Sealed + Familiar Forest, hidden-stage/Speed-mode rule, boss tips (translated/paraphrased here) |
| `[GUIDE:LUCY]` | Lucy_Caboosey, Hidden Treasure Guide v2.0 (2011-08-04), GameFAQs #62755 | Wayback `web.archive.org/web/20131010022329/http://www.gamefaqs.com:80/pc/980250-chantelise-a-tale-of-two-sisters/faqs/62755` (laptop, 2026-12-06; GameFAQs index of 2018-12 still lists v2.0 = newest) | got: full text | every stage incl. Sealed Palace + Familiar Forest; cross-check §1.9 |
| `[DATA]` | `fish.txt` (48 fish + per-stage pools), `item.txt` (item table) | `$CHF_EPHE/extract/` | local | names, prices, effects, exact fish pools per stage |

TODO next session: re-fetch ZHID, LUCY (Wayback) when the laptop queue is free; reconcile.

## 1. Secret treasure ("riddle" chests)
Mechanic: each stage has a riddle (hint text) [WUR]; meet the hidden condition in that stage visit →
chest spawns [WUR][NEO]. Some conditions break if you wander (Windmill Bridge: re-enter stage) [WUR comment].
Many later ones assume **Speedboots** (Terran Cave) + **Winged Boots** (Ignan Halls of Flame,
enables airdash) [WUR] → get those two first.
Dupe glitch (comment on WUR, UNVERIFIED): open a secret chest while touching it + Backscratcher equipped,
jump at the dropped item → item collected but secret not marked done → repeat (claimed for Ferromins too).
Ferromin = Max HP up [DATA]; secret Ferromins are the main HP progression.

**Structure [C71]:** each ruin's 7th stage is a **hidden stage**: appears once the earlier treasures of
that ruin are taken; entered via **Speed mode** (pick stage on world map; `CLEAR` mark = its secret
treasure taken; best time recorded). FISH comment calls Floating Gardens the "Zephyran Bonus Stage" (agrees).
Bosses' secrets can be retried in Speed mode / Survival mode [C71]. A secret chest re-opened after the first
time gives a trade good instead [C71] (CONFLICT w/ dupe-glitch claim below; both UNVERIFIED).
Riddle giver: a priest (神甫) gives the hints; not for Familiar Forest [C71] (UNVERIFIED who/where).
Stage numbering: `[DATA]` stage IDs from fish.txt (`area-stage`), mapping to names = mine, UNVERIFIED.
Area IDs: 0 town/Plains, 1 Terran, 2 Ignan, 3 Aquan, 4 Zephyran, 5 Sealed Palace, 7 "EX map" = Familiar Forest [DATA comments].

### 1.1 The Plains
| stage | riddle (gist) [WUR] | condition | reward |
|---|---|---|---|
| Tutorial 3 | face the strong enemy | kill the special purple/"metal" slimes in the rock-wall opening E (beyond ledge) with a 2-gem charged magic (hold magic) [WUR][NEO] | Golden Pedestal (treasure, 10000) [WUR][NEO][DATA] |

C71: lower-right highland, 4 grey non-elemental slimes; kill with any EX (charged) skill.

### 1.2 Terran Ruins (7)
| stage | riddle gist [WUR] | condition | reward |
|---|---|---|---|
| Path to the Ruins | wait → strong thing appears | kill enemies (~1 min) then go back to start; purple slime spawned there → kill with electric charged magic [WUR]; NEO: kill all, then the special enemy | Ferromin [WUR][NEO] |
| Ruined Main Gate | hit suspicious thing | hit a pillar of the 4 past the bridge (NEO: **NE** pillar) | Wooden Shield [WUR][NEO] |
| Grand Staircase | treasure loves dark | destroy all torches (9 [NEO]) | Leather Gloves [WUR][NEO] |
| Hall | destroy out-of-place thing | up stairs → right, along broken ledge to end; break the barrel with magic (or Winged Boots reach) [WUR][NEO] | Focus Staff |
| Cave | slay strongest first | first kill = the (jumping) skeleton that spawns at exit; attack nothing else on the way [WUR][NEO] | **Speedboots** (move speed up) |
| Deepest Caverns (boss) | torment before kill | lock-on, switch target to shoulder crystals; break both arms with magic gems before killing boss [WUR][NEO] | Ferromin |
| Insect King's Lair | keep head cool | stand in the wall-side pool ~10 s [WUR][NEO] | Backscratcher (gem auto-pickup) [DATA] |
Non-secret chests [NEO]: Main Gate wall → Souvenir Charm; Deepest Caverns behind stone pillar → Ham Sandwich.

C71 notes: Path = kill all, turn back → 1 non-elemental slime. Main Gate = any pillar; extra chest in map.
Hall = barrel on 2F, magic. Deepest Caverns: lock on shoulder; boss dying before both arms break = chest lost;
wind magic + dash recommended; chest by the water pool = Ham Sandwich (100 HP). **Insect King's Lair (hidden
stage): CONFLICT** — C71: lure the big Ohmu-like insects into the water and let them roll a few times; WUR/NEO:
stand in the pool ~10 s. Try both.

### 1.3 Ignan Ruins (7)
| stage | riddle gist [WUR] | condition | reward |
|---|---|---|---|
| Mountain Path | you provide the beat | hit all 5 rocks (3 ground, 2 via logs); chest at exit [WUR][NEO] | Common Shield |
| Volcano Path | break barrels | near-entrance jump-down onto hidden ledge w/ barrel (aim left of the bright strip on ledge), break barrel [WUR][NEO]; hard, NEO images help | Tough Gloves |
| Lava Pools | don't destroy what blocks you | do NOT break right-side barrels; go left, kill **all** enemies, jump off broken bridge to reach behind barrels; once door opens break ONLY the back barrel [WUR][NEO] | Ferromin |
| Entrance to the Ruins | tight enclosed spaces | top of stairs → drop into right crevice, kill the shell enemy (NEO: metal shield mushroom) with magic [WUR][NEO] | Standard Charm |
| Halls of Flame | one lap w/o stopping | run one full lap of the connected corridors without stopping (jump holes) [WUR][NEO] | **Winged Boots** (airdash) |
| Mural Room (boss) | don't drop it anywhere | knock boss into all 4 holes [WUR][NEO] | Strongarm Band (crit up) [DATA] (WUR: "Strong Armband") |
| Colliseum | dangerous places | stand on arena edge ~10 s [WUR][NEO] | Cat Statue (auto money pickup) [DATA] |
Non-secret [NEO]: Volcano Path wall chest → Focus Staff.

C71 notes: Volcano Path barrel = on cliff opposite the 1st tree, jump from near summit; extra chest in map.
[RD leg04b] code-read hidden chests: Volcano Path prop 8 at (44.7, 88.4) unlocks when every kind-4 prop is broken (sub_446DD0);
Lava Pools prop 8 at (−68, 58, 207): clear with all 4 barrels intact, then break one. Lava Pools = open the blocking barrels only after the stage is cleared. Entrance = crevice right of 2F stairs,
non-elemental ball enemy, magic. Halls of Flame = 2F loop, 3 floorless gaps; Winged Boots "very important".
Mural Room boss: hit face / behind claws; 3-hit combo knocks back → aim at pit; flipped after lava → pound.
Colliseum (hidden): walk a stretch along the lava edge without falling (not just stand).

### 1.4 Aquan Ruins (7)
| stage | riddle gist [WUR] | condition | reward |
|---|---|---|---|
| Wetlands | hate the water | reach exit without touching water (Speed+Winged Boots) [WUR][NEO] | Mermaid Shoes (water move up) |
| Bridge to the Ruins | cross that bridge | run along bridge railing to end without touching ground, airdashing [WUR][NEO] | Fire Crystal |
| Spiral Corridor | immerse in the lake | up spiral → past wooden board, look left: floating pool; get into it (2 airdashes or drop from above) [WUR][NEO] | Pretty Wand |
| Underwater City | punish trickster | graveyard at end: stand on every gravestone → big skeleton mid-boss; kill [WUR][NEO] | Magic Necklace (cast speed) |
| Silent Church | punish trickster again | destroy all unlit torches (6 [NEO]) at entrance → special fish appears; kill. WUR also kills all enemies first (CONFLICT: may not be required) | Silver Gauntlet |
| Guardian of the Ruins (boss) | go inside, little lady | lock-on + circle; jump over the lightning beams, 4× [NEO] | Ferromin G |
| Waterways | be merciful | reach exit killing no enemy (Speedboots, hug right wall 3 corners, stairs left, jump to exit light) [WUR][NEO] | Coin Emblem (coin drop up) |
Non-secret [NEO]: Spiral Corridor under stairs → **Music Box** (sound test).

C71 notes: Wetlands = reach near exit w/o touching water (no need to kill all). Bridge = walk the bridge
railing/parapet, Winged Boots. Spiral = half-sphere of water near top middle; Music Box chest behind the
bottom staircase ("don't sell"). Church = break all lamp stands → big fish. Guardian = jump the tentacles'
electric beams like a jump rope, over both tentacles (CONFLICT count: NEO 4×, C71 2 jumps); boss tip: hit the
2 support tentacles → weak point, 3-stone wind/fire magic. **Waterways (hidden) = escort the 2 rats to the
end: don't kill them, don't let them fall in water; jump onto raft fast** (sharper than WUR/NEO "kill nothing").

### 1.5 Zephyran Ruins (7)
| stage | riddle gist [WUR] | condition | reward |
|---|---|---|---|
| Forest of Miasma | take a break | kill all enemies, then catch a fish in the pool (needs rod) [WUR][NEO] | Popular Charm |
| Emperor-Bug's Tomb | no bug guts | reach exit without touching water: pillar → airdash → giant larva → exit [WUR][NEO] | Ferromin FX |
| The Windmill Bridge | nowhere TOO difficult | airdash across the broken bridge (Speed+Winged) [WUR][NEO]; ramp under bridge likely voids it → re-enter [WUR comment] | Earth Crystal |
| Engine Room | slay all monsters | near the end, cogwheel platform: hidden enemy on top of pillar (WUR clam / NEO metal shield mushroom); step back, lock on, kill with magic | Hallowed Charm |
| The Tempest | aim for the goal | reach exit within 30 s; left at start, drop at 2nd skeleton [WUR]; NEO: Speed+Winged needed | Eskimo Shoes (no sliding) |
| Mountain Summit (Wyvern) | claim Dragonslayer's Proof | break both horns (body-target, hit face as it lowers head) [WUR][NEO]; long fight | Soul Pendant (auto-revive) |
| Floating Gardens | no tricks | left of single pillar → drop to lower platform → wooden boards round the island edge to a hole in the wall [WUR][NEO] | Cane's Staff |
Non-secret [NEO]: Emperor-Bug's Tomb on top of cobwebs → Knight's Shield.

C71 notes: Miasma = just fish once (no kill-all mentioned; WUR says clear all first). Tomb: shield chest
on the web left of the giant Ohmu. Engine = non-elemental ball on the central cog's axle. Tempest = 30 s
entrance→exit; Speedboots alone ≈1 min → also Winged Boots, airdash from start to the big rollercoaster-like
slide. Summit: Eskimo Shoes (anti-slip) recommended; ranged ice (2 water stones) when it stops. Floating
Gardens (hidden) = cross the chain of floating steps by plain jumps, NO airdash ("no tricks").

### 1.6 Sealed Palace (7) [NEO only; no riddle text]
| stage | condition | reward |
|---|---|---|
| Path to the Palace | land on every floating platform | Miracle Charm |
| Crystal Hall | destroy both crystals first, THEN the barrel | Darkness Crystal (risky effect, -10) [DATA] |
| Sealed Door | after the stage opens, walk up to the door but do NOT enter; go back to the start/exit; may need repeats [C71][NEO] | Rocket Gloves ("Rocket Glove" in [DATA]) |
| The Silhouette (boss) | NEO: get hit once by each element of boss attacks. **CONFLICT** C71: riddle "slap right cheek, then left": hit him from HIS right side, then from HIS left side | Ferromin R |
| The Showdown (final boss) | equip rod, hit boss with it (C71: cast Chante at him) | Legendary Shield |
| The Last Battle | stand/fight on each of the 3 circles (magic circles), going back and forth [NEO][C71] | Spirit Staff |
| The Lonely Ship (hidden) | climb to the very tip of the bow, fish the "phantom fish" (Coelacanth, §2); C71: kill water/wind enemies, leave the fire one (small range) | Soul Pendant (2nd) |

C71 notes: Path = fly up to the two distant platforms. Crystal Hall = fly to both side crystals first, then the
barrel in the water in the middle. Final boss tip: hitting its hands yields stones; summon any spirit when Elma
says the spirits stir → boss loses protection. After The Last Battle: **record → "new journey" (NG+)** [C71] UNVERIFIED.

### 1.7 Familiar Forest (EX map) [NEO][C71]
| stage | condition | reward |
|---|---|---|
| Forest, the first | drop down to barrel near entrance, break it | Sand Charm |
| Forest, the second | kill all, then the special metal shield mushroom | BlamFisher RX (rod) |
| Cave | fish in the pool at the top | Water Emblem |
| Rat Hole (boss) | boss eats yellow stones → spits glue; stand in glue 3× | Ferromin L |
Familiar Forest (追忆森林, "Forest of Recollection" in C71's zh; EN name per NEO) **appears after ALL earlier secret treasures are taken** [C71]. Forest 2 = ball enemy near exit after clearing [C71]. Cave = pool in tree stump, fish (don't jump in); 2 rare fish there [C71]. Rat Hole riddle unknown to C71; boss: feed it a non-earth stone, counter-element emblem + stone, dash-dodge [C71].

### 1.8 Survival Dungeon [NEO]
60 stages, random layouts; boss every 10th (random, except fixed stage 60 ultimate boss). Rewards:
10 Wind Emblem · 20 Omega Ferromin (Max HP WAY up [DATA]) · 30 Food Emblem · 40 TH Shield ·
50 Star Glove · 60 none. After 4th boss: **Divine Staff** for sale in-dungeon only.
Unlock: UNVERIFIED.

**Counts** (secret chests): Plains 1, Terran 7, Ignan 7, Aquan 7, Zephyran 7, Sealed 7, Familiar 4 = **40**,
+ 5 Survival boss rewards. WUR covers Plains + 4 ruins (29); NEO all 40.

### 1.9 [LUCY] cross-check (2026-12-06)
Agrees with §1.1–1.7 on every other condition. Differences (all leads until `[RD]`):
- Tutorial 3: **4 silver slimes** on the SE slope; the last hit of a combo does 4 damage and their HP is low: no
  charged magic needed (vs [WUR] 2-gem charged magic). [RD leg01]: 4 purple slimes idle at (-162, -92), type 12.
- Ruined Main Gate: the **upper-left** pillar of the four (vs [NEO] NE): orientation-dependent, check in a leg.
- Insect King's Lair: lure all big bugs **into** the right-side pool (vs stand in it ~10 s).
- Rewards CONFLICT: Underwater City **Popular Charm** / Forest of Miasma **Magic Necklace** (swapped vs §1.4/1.5);
  Waterways **Wind Emblem** (vs Coin Emblem); Windmill Bridge **Wind Crystal** (vs Earth Crystal); Engine Room "Some
  Amulet" (vs Hallowed Charm); Lonely Ship **Soul Ring** (vs Soul Pendant 2nd); FF Cave Water Charm (vs Water Emblem).
- Silent Church: killing the rest first only recommended (supports "may not be required").
- The Silhouette: hit once by fire, ice, wind and earth (earth = its physical hit while the earth shield is up):
  sides with [NEO] against [C71].
- Sealed Door: after the clear, from the raised platform before the exit doors dash back to halfway down the entry
  stairs (a timed run).
- Rat Hole: boss swallows a **water** crystal, spits snow patches: get stuck 3× (vs yellow stones / glue).
- Familiar Forest stages open once **every other stage is marked clear** on the world map: walk to the back of the
  forest (scene).

## 2. Fishing
- Rod: finish Chapter 3, then talk to the Fisherman ("teacher") on the Plains (tutorial map) several
  times → **Teacher's Pole** [FISH]. Equip rod (type 80) to fish [DATA]. Other rods [DATA]: BlamFisher RX
  (Familiar Forest secret [NEO]), Old Man Pole ("good for small fish"; teacher trade [FISH]), Bassmaster Pole
  ("for The Big One"; **no source**: `../findings/cut-content.md` 4). FISH: every fish catchable with Teacher's Pole; other rods untested.
- Rules [FISH]: 3 sizes (small/big/giant = [DATA] size col 0..3, 0/1 small, 2 big, 3 giant — mapping UNVERIFIED);
  max 3 feints, 4th nibble always a bite; let a fish feint 4× → it leaves, next fish comes; miss → recast;
  each cast rerolls the fish set; cap 99 per fish.
- Some boss rooms don't pause while fishing (Ignan Mural Room: crab keeps attacking) [FISH comment].
- Fish also required by secrets: Forest of Miasma, Familiar Forest Cave, Lonely Ship (§1).

### 2.1 Teacher trades (fish → item) [FISH]
| reward | cost |
|---|---|
| Golden Scales (treasure) | Little Blackfish 12, Seabass 15 |
| Golden Pedestal (treasure) | Pirahna 20, Carp 8 |
| Unthankful Statue (treasure) | Carp 3, Boiled Octopus 5, Rainbow Trout 3 |
| Gold Candy (treasure) | Sea Cucumber 15, Koi 15, Lobster 10, Seabass 20 |
| White Gauntlet (Atk) | Squid 15, Mackerel 2, Giant Oarfish 2, Conger Eel 3 |
| Hallowed Charm (M-Def) | Penguin 2, Catfish 3, East-sea Mackerel 4 |
| **Old Gramophone** (sound test) | Trilobyte 3, Red Sea Cucumber 5, Seabass 3, Little Blackfish 3 |
| Flame Emblem | Firefish 15, Little Redfish 18, Red Sea Cucumber 13, Boiled Octopus 6 |
| Earth Emblem | Rainbow Trout 8, Sweetfish 8, Octopus 12, Red Sea Bream 15 |
| Paralysis Crystal | Snakehead 12, Hammerhead 3, Pufferfish 20 |
| Old Man Pole | Rainbow Trout 3, Carp 2, Eel 5, Catfish 3 |
| Soul Pendant (3rd) | Mecha-Coelacanth 4, Coelacanth 3, Hammerhead 8, Clownfish 10 |
| Salamander Shield (Def+Fire) | Star Snapper 7, Axolotl 5, Clione 6 |
| Pearl Shield (Def+Water) | Manta 3, Axolotl 2, Arowana 5, Mackerel 5 |
| Shell Charm (M-Def+Water) | Aramaki Salmon 5, Mecha-Coelacanth 3, Ocean Sunfish 3, Trilobyte 3, Mantis Shrimp 1, Lobster 1 |
| Wing Charm (M-Def+Wind) | Pufferfish 5, Tube-snout 5, Anglerfish 3, Salmon 3 |
| Omnicharm (M-Def, 65) | Blue Shark 3, "Sperm Whale" 3, Carp Flag 3, Aramaki Salmon 6, Taiyaki 5 |
Trade list may be gated by progress (UNVERIFIED). Taiyaki: also a food? (only fish entry #35 [DATA]).

### 2.2 Fish pools per stage [DATA]
fish.txt: per stage 3 rows `r/g/b` × 5 slots of fish IDs. Rows = separate water bodies: matches FISH's
per-pond lists (e.g. Wetlands r = SE pond Arowana/Seabass/Sweetfish; Plains b = NE pond w/ Seabass).
Exact row↔pond mapping per stage UNVERIFIED. `0` = Little Blackfish: in nearly every row, omitted below. Stage name =
fish.txt JP comment → my mapping.
| stage [DATA] | name | fish (r / g / b) |
|---|---|---|
| 0-1 | Town (fountain; cast to middle [FISH comment]) | r: Little Blackfish, Penguin, Clione |
| 0-2 | The Plains | r: Carp, Can, Sweetfish, Boot · g: Carp, Boot, Can · b: Carp, Can, Seabass |
| 1-1 | Terran Path to the Ruins | r: Can, Boot, Tube-snout |
| 1-2 | Terran Ruined Main Gate | r: Boot, Seabass, Can, Penguin, Sweetfish · g: Seabass, Carp, Can · b: Can, Seabass, Conger Eel, Carp Flag |
| 1-7 | Terran "boss" (= Insect King's Lair? UNVERIFIED) | r: Penguin, Sea Cucumber, Boot, Conger Eel |
| 1-8 | Terran "monster nest" (8th stage? hidden? UNVERIFIED) | r: Trilobyte, Squid, Sea Cucumber, Clownfish |
| 2-1 | Ignan Mountain Path ("forest") | r: Conger Eel, Carp, Boot, Pirahna |
| 2-3 | Ignan Lava Pools ("cave") | Firefish, Little Redfish, Can, **Red Sea Cucumber** (r,g only) |
| 2-4 | Ignan Entrance | Firefish, Little Redfish, Can, Boiled Octopus (r) |
| 2-5 | Ignan Halls of Flame | Firefish, Little Redfish, Can, Boiled Octopus (r,g) |
| 2-6 | Ignan Mural Room (boss) | Firefish, Little Redfish, Can, Boiled Octopus, **Taiyaki** (r only) |
| 2-7 | Ignan Colliseum | Firefish, Little Redfish, Can, Boiled Octopus (r,g) |
| 3-1 | Aquan Wetlands | r: Boot, Seabass, Can, Arowana, Sweetfish · g: Snakehead, Carp, Catfish, Mantis Shrimp, Ocean Sunfish · b: Can, Seabass, Ocean Sunfish, Catfish |
| 3-2 | Aquan Bridge to the Ruins | r: Clione · g: Red Sea Bream, Boot, Koi, Salmon · b: Squid, Salmon, Red Sea Bream, Octopus, Carp Flag |
| 3-3 | Aquan Spiral Corridor | r: Clione · g: Can, Koi, Carp · b: Seabass, Carp, Sea Cucumber |
| 3-7 | Aquan Waterways | r: Axolotl, Trilobyte, Can · g: Pirahna, Carp, Can · b: Clownfish, Seabass, Can |
| 4-1 | Zephyran Forest of Miasma | r: Pirahna, Giant Oarfish, Sea Cucumber · g: Pufferfish, Sea Cucumber · b: Pirahna, Sea Cucumber |
| 4-2 | Zephyran Emperor-Bug's Tomb ("Ohmu") | r: Pirahna, Giant Oarfish, Sea Cucumber, Boot, Aramaki Salmon · g: Pufferfish, Sea Cucumber, East-sea Mackerel · b: Pirahna, East-sea Mackerel, Sea Cucumber, Boot |
| 4-3 | Zephyran Windmill Bridge | r: Mecha-Coelacanth, Lobster, Seabass, Can · g: Eel, Seabass, Hammerhead, Boot · b: Yellowfin Tuna, Mackerel, Eel, Can |
| 4-7 | Zephyran Floating Gardens | r: Mantis Shrimp, Mecha-Coelacanth, Rainbow Trout, **"Sperm Whale"**, Can · g: Rainbow Trout, Can, Mecha-Coelacanth · b: Mantis Shrimp, Axolotl, Boot |
| 5-2 | Sealed Crystal Hall | r: Giant Oarfish, Arowana, Clownfish · g: Arowana, Koi · b: Trilobyte, Squid, Clownfish |
| 5-8 | Sealed Lonely Ship | r: **Coelacanth** only · g: Blue Shark, Salmon, Octopus, Yellowfin Tuna, Manta · b: Aramaki Salmon, Anglerfish, Star Snapper, Lobster, Hammerhead |
| 7-1 | Familiar Forest rest area (entrance) | Rainbow Trout, Koi, Carp, Seabass, Boot, Sweetfish, Can |
| 7-2 | Familiar Forest 1 | as 7-1 + **Taiyaki** (r), Pirahna |
| 7-3 | Familiar Forest 2 | as 7-1 + Snakehead (g) |
| 7-4 / 7-6 | onigiri-drop hole (event only) / Rat Hole | Little Blackfish, Clione, Clownfish |
| 7-5 | Familiar Forest Cave | Little Blackfish, Clione, Clownfish, Axolotl |
Guide cross-checks: Lonely Ship E side Octopus/Blue Shark/Salmon/Manta/Tuna, W side Lobster/Star Snapper/
Anglerfish/Hammerhead/Aramaki, bow = Coelacanth [FISH] = data g/b/r. Windmill Bridge S/NW/open sea [FISH]
= data r/b/g. Clione under raised drawbridge AR2 [FISH] + AR3 [FISH comment] = data 3-2r/3-3r. Aramaki +
Oarfish in ZR2, cast near S of E tree [FISH comment] = 4-2r. Sperm Whale centre pool Floating Gardens
[FISH comment] = 4-7r. Taiyaki tip: fish Ignan lava fish in IR6 first, then Red Sea Cucumber in IR3 [FISH comment].
CONFLICT: FISH says Ignan Mural Room holes have Little Redfish/Firefish; data has no Little Blackfish there — fine;
FISH lists Mural Room Taiyaki in SW hole = 2-6r.

### 2.3 Fish list [DATA] (id: name, size class)
0 Little Blackfish s0 · 1 Clione 0 · 2 Clownfish 0 · 3 Lobster 0 · 4 Can (trash) · 5 Rainbow Trout 1 ·
6 Koi 1 · 7 Pirahna 1 · 8 Mackerel 1 · 9 Squid 1 · 10 Boot (trash) · 11 Octopus 2 · 12 Ocean Sunfish 2 ·
13 Hammerhead 2 · 14 Giant Oarfish 3 · 15 Yellowfin Tuna 3 · 16 Blue Shark 3 · 17 Carp 1 · 18 Sweetfish 1 ·
19 Seabass 1 · 20 Salmon 2 · 21 Aramaki Salmon 2 · 22 Axolotl 0 · 23 Trilobyte 1 · 24 Red Sea Bream 1 ·
25 "Sperm Whale" 3 · 26 Eel 2 · 27 Conger Eel 2 · 28 Tube-snout 2 · 29 Penguin 1 · 30 Pufferfish 1 ·
31 Manta 3 · 32 Anglerfish 2 · 33 Coelacanth 2 · 34 Mecha-Coelacanth 3 · 35 Taiyaki 1 · 36 Arowana 1 ·
37 Firefish 1 · 38 Little Redfish 0 · 39 Boiled Octopus 2 · 40 Mantis Shrimp 0 · 41 East-sea Mackerel 1 ·
42 Sea Cucumber 0 · 43 Red Sea Cucumber 0 · 44 Catfish 2 · 45 Star Snapper 1 · 46 Carp Flag 2 · 47 Snakehead 1.
= 46 real fish + 2 trash. Other columns (hook timing, impact, 3 gauge speeds, display pos, angle) are
the minigame params — leave to `mechanics.md`/port.

## 3. Collectibles
### 3.1 Sound test (type 30) [DATA: all "Enables sound test options"]
| item | where |
|---|---|
| Music Box | Aquan Spiral Corridor, chest under spiral stairs [NEO] |
| Old Gramophone | teacher fish trade [FISH] |
| Antique Gramophone | UNKNOWN (no fetched source) |

### 3.2 Crystals (type 100, sword element; most = hold button for power attack) [DATA]
| crystal | effect [DATA] | where |
|---|---|---|
| Fire | fire power attack | Aquan Bridge secret [WUR][NEO] |
| Earth | earth power attack | Zephyran Windmill Bridge secret [WUR][NEO] |
| Paralysis | paralyses foes | fish trade [FISH] |
| Darkness | unknown/risky, Atk -10 | Sealed Crystal Hall secret [NEO] |
| Poison / Water / Void (strips foe magic) | — | UNKNOWN (shop? UNVERIFIED) |
| Air | fast attack (not power) | UNKNOWN |

### 3.3 Materials (type 20, "Treasure", not equippable) [DATA]
Insect King Shell, Honey, Wyvern Horn (50000), Water Shroom, Toothpicks, Charred Lizard, Jellystone, Shark
Fin, Gunpowder, Slime Liver, Broken Seal (2000 each unless noted), Black Horn (100000), Gold Horn (200000).
Use + source not in fetched guides (likely sell-for-money or boss drops: Insect King / Wyvern names) — UNVERIFIED.
Treasures (type 0, sell-only): Thankful Statue 2000, Golden Scales 5000, Golden Pedestal 10000, Unthankful
Statue 500, Gold Candy 5000, Hawk Statue 8000 [DATA].

### 3.4 Equipment checklist (where known)
Emblems (stone/drop rate up, type 7): Earth (fish), Flame (fish), Water (Familiar Cave), Wind (Survival 10),
Food (Survival 30), Coin (Aquan Waterways) [FISH][NEO][WUR]. Multi-equip counts: gauntlet/staff/shield/shoes
2, charm 3, rest 1 [DATA col5] (shared per type [DATA header]).
No known source in fetched guides (shop? UNVERIFIED): Dragon Buster, Magician's Staff, Big Shield,
Antivenom, Amber/Jade Shield, Blazing Charm, Ferromin S, recovery foods. Superarm Band and Bassmaster Pole have none (`../findings/cut-content.md` 4, 7).

## 4. Hidden areas
- Hidden stages = each ruin's 7th stage (Insect King's Lair, Colliseum, Waterways, Floating Gardens, Lonely Ship), unlocked by earlier treasures, entered via Speed mode [C71]. Zephyran one = Floating Gardens (likely what [ZHID] covers; not fetched).
- fish.txt has stage 1-8 "土の遺跡・魔物の巣" (Terran monster nest) beyond the 7 named Terran stages and 5-8
  ship beyond 7 Sealed stages → numbering may have gaps or hidden stages [DATA] UNVERIFIED.
- Familiar Forest = "EX map" [DATA]; Survival Dungeon [NEO]: both optional/bonus; unlocks UNVERIFIED.

## 4b. Modes
Speed mode (stage select + best times), Survival mode/Dungeon (60 floors), NG+ "new journey" after the end [C71][NEO]; unlocks UNVERIFIED.

## 5. Gaps
LUCY (+ ZHID) not cross-checked; CONFLICTs above need `[RD]`; Survival + Speed mode unlocks; Sealed Door
condition wording; Antique Gramophone, unsourced crystals/gear; materials' purpose; NG+/difficulty modes
(none in fetched sources); FISH's fish-per-level image.
