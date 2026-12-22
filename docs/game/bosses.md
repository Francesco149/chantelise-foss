# Bosses

Order = story order. EN names per **[FAN]** / **[LYNX]**; JP-v1 names per **[DEV]** (fan translation of the
Hawaiian-style JP names). Paraphrased; every fact tagged; guide facts = leads until `[RD]`. **No source gives boss
HP** — read it from rhost actor state. Source table: `walkthrough.md` §Sources (same tags).

General
- 7 bosses: 4 ruin bosses (stage 6 of each ruin), 2 in the Sealed Palace, 1 in Familiar Forest [FAN].
- Each boss stage also has a hidden-chest trick; the stage clears the instant the boss body dies, so do part-
  breaking first (or in Practice Mode, which never advances the plot) [DEV][MAN][LYNX].
- Rehearse in Practice Mode before the Story run; a death restarts the ruin from stage 1 [LYNX].
- Stones: bring stones from the previous stage; adds / barrels / torches / grass in the room drop more [LYNX][DEV][C71].
- Lock-on can be cycled to boss parts (arms, horns) with the camera/target button [DEV][WUR].
- Dodge = attack+jump together (jump-step/dash) — essential vs most bosses [LYNX][JILL].
- Strong generic opener once 4 stones exist: R,R then Y,Y (any 2 reds then 2 yellows) cast at once = strength-boosted
  Super Armor, then sword [DEV][CLAY]. [DEV] calls this the "easy boss strategy"; fails on Electrojelly and on the
  last Archdevil form [DEV].

| # | boss (EN / [DEV] JP-tr) | where | element / weak | attacks | strategy + gear | hidden chest | |
|---|---|---|---|---|---|---|---|
| 1 | **Terran Golem** / Kane Lu Honua | Terran Ruins › Deepest Caverns (Ch1) | weak **wind/green** (lightning) [LYNX][FAN][C71] | **Beat** (raises 1 arm → fist slam; dash the other way); **Trample** (leaps, body slam; dash as it lands); **Rotation Lariat** (both arms up, spins when you're close; blinks first); **Beam** from head once an arm is gone (long range, step off-line) [DEV][LYNX][FAN] | high physical resist → magic. Gear 1 staff + 1 shield (or Speedboots) [LYNX][DEV]. Lock on, keep distance; best spell = Thunderball + red (pick red first, then green) [LYNX]. Green slimes respawn = stone source [DEV]. Ham Sandwich chest in room (one-time) [LYNX][DEV] | break both arms before the body (target arms) → Ferromin [DEV][WUR][NEO]; [RD leg03b] code: script counts types 5 / 6 with +2588 ≥ 160 → `0x446dd0` (not exercised) | after: equip slot 3 [LYNX]. [RD leg03b] body (type 4) **1500 HP**, arms (5 / 6) 350; hits 11–12; green ×1 = 216–218, **green then red = 475–508**, red then green = 82, sword 2–9 (ungeared, Atk 24); 3rd slot shown in town after |
| 2 | **Volcanic Crab** ([LYNX]; "Volcanicrab" [FAN]) / Peleka Mapuaa | Ignan Ruins › Mural Room (Ch2) | fire; weak **water** [LYNX][FAN][DEV] | **Scissors** pincer strikes (when you stand in front); **Eruption**: lava/flames from its back land around it (stay far, or right beside the shell); **Bubbles** stream ahead; body swing when turning; spin-jump at you if you stay behind/beside [DEV][LYNX] | shell immune. Weak spot CONFLICT: face only [DEV] / behind the pincers after baiting a pincer strike [LYNX] / face or behind pincers [C71]. A full 3-hit combo pushes it back → knock it into one of the 4 lava pits → it lands upside-down mid-room → free hits, more stone drops [LYNX][DEV][C71]. Icicle Edge (2 blue) = best spell [LYNX]. Gear: Water Crystal (Aira, 20,000) + 2 gloves, or 2 staves + shield/Speedboots [LYNX]; Speedboots + Solid Gauntlet + Water Crystal [DEV] | push it into all 4 pits (unequip gloves to avoid killing it) → Strongarm Band (crit up) [NEO][DEV] | |
| 3 | **Electrojelly** / Kanaloa Haoli | Aquan Ruins › Guardian of the Ruins (Ch3, played as Elma) | weak **fire** [LYNX][FAN] | **Bubbles** (slow, homing for a while); **Electric Shock**: line of electricity from each side arm while it spins once — jump it when the arm is low; **Current/whirlpool** pushes you round (move with it) [DEV][LYNX][FAN] | sword never damages the body. Hit both side arms (any hit) within a short window → cap lifts → magic: Fire Wall (3 red) best, 2 casts can end it [LYNX][DEV][FAN]. An arm left active revives the other on its next shock [DEV]. Respawning jellyfish = stones [DEV]. Gear: 2 staves + charm/Speedboots [LYNX]; staff + stick + charm [DEV] | dodge the electric attack 4× (jump) → Ferromin G [DEV][WUR][NEO] | first boss not summoned by Elma [FAN] |
| 4 | **Aeolian Wyvern** ([FAN]; "Atolian" [LYNX]) / Laa Maomao | Zephyran Ruins › Mountain Summit (Ch4) | weak **earth/yellow** [LYNX][FAN] (C71 suggests 2-blue ice shards for range — accuracy, not weakness) | airborne: poison/green gas breath on random spots, 2 thunder balls; grounded: same breaths aimed, head swing / spin if you're beside/behind (knockdown); the guides' wing gust that pushes back [DEV][LYNX][FAN] is in the code but never chosen ([quirk 23](../findings/engine-quirks.md)) | any magic hit on the **body** brings it down (horn hits count less); lock on in the first moments of the fight and don't touch the camera [LYNX]. Ground phase: Meteor Impact (3 yellow) 2–4× kills, or Earth Crystal + 2 gloves sword combo from slightly to the side [LYNX]. Stockpile yellows before calling it down (pick the 1-stone trigger colour last) [LYNX]. Retreating downhill toward the entrance makes grounded breaths pass over [DEV]. Ice floor slides; Eskimo Shoes optional [LYNX][DEV] | break both horns before the body → Soul Pendant (JP: revival ring) [NEO][DEV][WUR] | |
| 5 | **Shadow Elise** ("The Silhouette"; "Shadow" [CLAY]) | Sealed Palace › The Silhouette (Ch5; wave 1 of 3) | resists magic heavily (1–2 dmg) [JILL][CLAY] | sword; picks stones from the room centre and casts: red = winding ground fire trail (fixed path, multi-hit), green = lightning balls around her, blue = ice block dropped on you, yellow = her own Super Armor [DEV]; a 2nd shadow joins halfway (shared HP bar) [JILL][CLAY] | sword it: Super Armor (2 yellow) or R,R,Y,Y boosted version + Darkness Crystal charged hits to heal [CLAY][DEV]. Or keep Aquamarine (4 water summon) up to heal, Sylphid (4 wind) vs the 2nd shadow [JILL]. Gear: Darkness Crystal + glove + charms [CLAY][DEV]; 2 charms + shield + glove [JILL] | get hit once by each elemental spell (fire, water, wind [DEV]; "every element" [NEO]) → Ferromin R. CONFLICT: [C71] reads riddle as hit her right side then stand on her left | ⚠ don't waste HP: waves 2–3 follow without a save [JILL] |
| 6 | **Archdevil** (The Showdown; "The Forgotten Archdevil" [CLAY]) / Puu Honua o Hornaunau form 1 | Sealed Palace › The Showdown (wave 2) | body immune until a 4-stone summon; the summoned element becomes its element [FAN][DEV] | hands: seeking water droplets, black hammer sphere, rocket punch, joined-hands fire streams / giant laser (100+ dmg), thunderball, firewall shielding hands, quake, small blue lasers, summons red bombs; body: laser from the back; enrage at half HP (red, faster spiral fire) [DEV][JILL][FAN] | destroy a hand (always vulnerable; respawns later) → stone spill → cast **4 identical stones** = summon → barrier ring drops → hit the body hard until damage shows 0, repeat [DEV][CLAY][FAN][JILL]. Wind summon + strong sword / earth crystal = fast kill [FAN]. Darkness Crystal charged hits on hands to heal [DEV][CLAY]. Gear: Darkness Crystal, ATK glove, MDEF charms [CLAY][DEV]; 3 charms + 1–2 gloves [JILL] | hit it with the fishing rod → Legendary Shield [DEV][NEO][C71] | Elma returns (true form) after it [DEV] |
| 7 | **Archdevil** last form (The Last Battle; "Archdevil Out of Reach" [CLAY], "The Coward" [JILL]) / Puu Honua o Hornaunau form 2 | Sealed Palace › The Last Battle (wave 3), in space | — | red-sphere spread, curved red waves, aimed red stream (repeated), laser net [DEV][JILL] | Elise can't reach it: first hit Elma's light ball 3×, then Chante joins; press attack to fire Chante's charged ball (wait between shots) [CLAY][JILL]. Spread / laser net → stand at the centre circle; curved wave → just take it; aimed stream → edge slowly sideways, shoot in the pause [DEV]. No healing here [CLAY]. Damage taken: CONFLICT — uses physical DEF (shields; Legendary Shield → 1 dmg) [FAN][JILL comments][CLAY comments] vs keep MDEF high [DEV]. Gear: 2 ATK + 2 DEF/MDEF; Strongarm Band good, crystals useless here [FAN][CLAY] | jump on each of the 3 magic circles → Spirit Staff (JP: Ghost Staff) [NEO][DEV][C71] | end: ⚠ QTE — press Attack (Z) [DEV]; then ending |
| F | **Reginald Drisby** ([FAN]) / Johnny Jijio | Familiar Forest › Rat Hole (post-game) | none until it eats a stone, then that element [DEV] | hammer: downward swing, triple strike, trample, aura when rising; eats floor stones (mark shown first): red = flame (long), blue = bubbles, yellow = sticky glue (roots you), green = paralysis breath (short) [DEV][NEO][C71] | R,R,Y,Y boosted Super Armor + sword [DEV]; or let it eat one non-earth stone, wear the counter emblem, magic it with the opposite element, dash away [C71]. 3 hits topple it — back off before it rises [DEV] | step in its yellow-stone glue 3× → Ferromin L [NEO][DEV] | |

## Survival Dungeon bosses [DEV][NEO]
| floor | boss | EN reward [NEO] |
|---|---|---|
| 10 | random ruin boss (1–4) | Wind Emblem |
| 20 | Rat Hole boss variant (sword) | Omega Ferromin |
| 30 | random ruin boss | Food Emblem |
| 40 | random ruin boss, "dark" (harder hits) | TH Shield; Divine Staff buyable after |
| 50 | Rat Hole boss variant (big blade) | Star Glove |
| 60 | **Gold Wyvern** (Wyvern variant; Meteor Impact weaker) | none [NEO]; break horns → Golden Horn ×2 (sell ~197,000) [DEV] |
4-stone combos: R,R,Y,Y vs Golem/Crab; Y,Y,B,B in theory vs Jelly/Wyvern but R,R,Y,Y after grounding the Wyvern works better [DEV].

## Other notable fights (not bosses)
- Tutorial 3: 4 purple high-defence slimes (optional; gloves) [LYNX].
- Ignan › Entrance to the Ruins: giant floating fireball after the room is cleared (finish with magic) [LYNX].
- Aquan › Silent Church: giant blue bomb (fire) [LYNX]; Underwater City: giant skeleton (hidden-chest spawn) [WUR].
- Zephyran: giant green bombs (Emperor-Bug's Tomb top, The Tempest east) [LYNX].
- Terran › Insect King's Lair: 3 giant bugs [LYNX].

## Gaps
- Boss HP / damage numbers: none sourced → rhost ([RD leg03b] Golem done, row 1).
- ~~Volcanic Crab weak-spot CONFLICT~~ settled [RD leg05c]: **face only, for the sword**: its body hits count only within ±54° of the crab's facing
  (FUN_00438480); shell and the 6 part spheres (pincers, legs) take 0 from it. Spells pass the shell from any side (code: [combat.md](../engine/combat.md#whom-a-shot-meets)). "Behind the pincers" = the same front cone.
  [RD leg05c] 3750 hp, Def 80 / MDef 250; sword 1–5 at Atk 24; water ×2: blue 45 (flipped 80), blue+red 121 (286), Icicle Edge (2 blue)
  ~310 (620), Blitz (2 green, range < ~16) 91–104 (~200), blue+green 8, red+red 23. Elise casts ≤ 2 stones in Ch2. ~3 quick front hits
  stagger it and push ~18 along Elise's facing; below y −10 it drops into the nearest pit ((±28, −27) / (±28, 24)): no damage, upside-down
  180 ticks (every side hittable, ×2), rights itself over 120. No adds in this room (the add spawner needs a type-29 actor): stones only
  from the 30 % drop per landed damaging hit. Its hits at Def 43: pincer 8, bubbles 10, eruption lava 11 (Super Armor halves: 4). All 4 pits
  → hidden-chest reveal (f192367); the chest was not found (Strongarm Band unconfirmed).
- [RD leg08b] **Electrojelly**: actor type 35 in slot 0, **3000 hp** (AI `sub_421040`). Any melee hit on an arm → broken 30 ticks later;
  both broken → cap open (`jelly_st` 1) for 510 ticks; a broken arm reverts when its own timer ≥ 600 and `jelly_cyc` < 500 (not "the other arm
  revives it"). Open body: 1 red 204–239, 1 green 95–109, 3 yellow (Meteor Impact) 337, 1 yellow 0, **sword 9** ("sword never damages the
  body" is wrong when open); Fire Wall not measured. Bubbles (hazard 42, 8 per wave, homing) 16–18 at Def 43; shock beams (hazard 43, 3 per
  intact arm at `jelly_cyc` 650); whirl + current at `jelly_cyc` 100; adds = jellyfish type 55 until 4 live actors (the stone source). Riddle:
  **3** beams jumped over, run to age 205 and never hit (`kairou` 0x9dbe6d4 ≥ 3; not 4) → chest (20, −2.4, −18.4), one melee hit → **Ferromin G**
  (item 89, max hp +12).
- [RD leg13] **Aeolian Wyvern** stage (Mountain Summit, `map` 28, script 0x453840, code-read only): arrival spawns types 7 / 8 (160 hp) at
  (0, 0.65, 0); `summit_phase` (0x9b27394) 0 → 1 standing on ground above y −1, → 2 within 24 of (0, 0) (intro, control locked); boss actors
  at phase-2 tick 622 = types 47 / 48 / 49 (90–92 / 93–95 by difficulty 0x9e6d7f0); phase 3 at 892 sets story byte slot +14291; revisit /
  practice = 240-tick intro. Body dead → at its +2720 counter 60 every other actor dies except 48 / 49 / 91 / 92 / 94 / 95 (the two side
  parts: the horns?); hidden reveal `0x446dd0` once none of those is live (> 60 ticks after the spawn) — matches the [NEO][DEV][WUR] riddle
  "break both horns before the body" → Soul Pendant (lead, unconfirmed). Boss slot 0x9dbe72c.
- [RD leg14] **Aeolian Wyvern** (AI `sub_4217E0`; beaten f140918): body type 47 in slot `wy_slot` (0x9dbe72c = 2), horns 48 / 49 (slots 3 /
  4, no AI: follow the body's bones). hp 1000 / 500 / 500 × stage mult 2.0 = **2000 / 1000 / 1000**; Def 20, M-Def 350, element **wind**
  (earth ×2); 30 % stone per damaging sword hit. Airborne (y 25): flies to a random r-30 point at ≤ 2/tick, overshoots to r ~45–65 (often off
  the walkable arena), then breath (shots t190–219) or 2 aimed thunderballs (t110 / 150). **Any body hit while airborne grounds it** (even
  Aqua Splash for 1); horn hits never do (that branch is dead code). Grounded: **four** rounds, each opened by 3 fireballs, then by her place
  head swing (front, t50), roar, breath (90 shots) or nothing; then rises ([minds.md](../engine/minds.md#aeolian-wyvern); corrected 2026-12-22 from the code, was 5 rounds with a gust). At 52 max hp: thunderball 21–23, breath 21, head swing 31–33. Damage: sword 27–33 (finisher 59–70),
  ×2 per equipped Dragon Buster (item 6); Fire Ball 15–17; **Meteor Impact (3 yellow) 438–496 on the body AND both horns in one cast**.
  Adds (`sub_453E30`): ~7 green slimes 11 (60, 20 % stone) / fliers 44 (150) while the body lives — the stone source (types 7 / 8 = intro
  props). **Riddle confirmed**: no live 48 / 49 → once-byte 0x9b272e8[31], chest prop 0 (−23, 28.6) revealed (`chest28`), one sword hit →
  **Soul Pendant** (item 50); the body's state doesn't matter in code (the horns survive its death). Kill route used: farm stones → 1-stone
  cast from under the hover spot (grounded ×4) → sword horns → Meteor ×2 (horns dead, body 531) → body by sword. Reward: `stone_cap` 3 → **4**.
- [RD leg17] Final-run stats from the type table (× stage mult 2.5): **Shadow Elise** type 66 hp 5000, Def 10, M-Def 600 (magic useless:
  sword); **Archdevil** body 62 hp 7500, Def 20, hands 63 / 64 hp 750, Mag 50; **last form** types 69–72 Atk 10, Mag 20. Incoming at our gear
  (Def 13 / M-Def 55): Shadow Elise spell ~24, hand spell ~49 per hit. Code: a hit with the thrown fishing float reveals the hidden chest of
  map kind 38, The Showdown (as the guides say: fishing rod → Legendary Shield; not played).
- [RD leg18] **Shadow Elise** (The Silhouette, map 34, mapscript 37 = `sub_4558B0`; AI `sub_4278C0`; beaten without the Soul Pendant):
  phases (`summit_phase` dword): pz > −42 for 30 t → event → spawn (tick 10 of the next phase), event at 20 → fight from 21 (a 300-tick opening is in
  the code, phase 2, but nothing enters it) → none live → events → map 35. **Shared hp bar** in
  code (every tick all shadows get the lowest hp); at < 50 % a 120-t cutscene adds shadow 2. Stages by hp (> 66 / 33–66 / < 33 %). She
  wanders r 10 around the centre; within 8: single slash, double slash or backstep (physical 16); then walks to the nearest stone and casts:
  green 16-ball rings ×1/2/3, yellow **Super Armor** 300/600/900 t (halves our damage on THAT shadow), red homing fire trail ×1/2 (flames;
  outlives her), blue ice ×1/3/5; her spells 23–26 at M-Def 55. Stones: 2 near Elise every 240 → 60 ticks (≤ 30 on the floor). Our sword
  59–69 / 121–135 full. **3 blue stones = Heal +50.** **Riddle (code)**: be hit once by green balls (kind 61), ice (58) and trail flames
  (60) → chest (26, −18) → **Ferromin R** (+16 max hp; NEO right, C71 wrong). ⚠ Killing shadow 1 leaves shadow 2 at hp 0 (stale pointer):
  one more hit; a live fire trail then burns Elise during the no-input phase 4 — finish with `--hold 150 --avoid "hp < MAX"`.
- [RD leg19] **Archdevil** (The Showdown, map 35, mapscript 38 = `sub_455F70`; body AI `sub_423FF0`, hands `sub_422DB0`): intro phases 0–5
  (events 5-13 pictures, 5-14 / 5-15 need A; Elma's return is HERE, in the intro), fight = phase 6. **Body (7500 hp, Def 20) takes 0 damage
  except in a 600-tick window**: a 4-stone summon (never acts on this map) calls `sub_471060` at its tick 120 → body +2600 = 1 and the
  body's element = the summon's; the body doesn't attack in the window. Outside it: ring shot, back laser, 6 red bombs (type 96, contact blast
  ~30; [quirk 35](../findings/engine-quirks.md)), 8 radial shots, joined-hands giant laser (lethal), close quake; below half hp **enrage ×1.5**. Hands 63 / 64 (750, hover y 6 — sword
  reaches): 50 % stone per hit; a dead hand spills 20 random stones, respawns full after 1200 t. Sword 57–63 / ~120 jump. Used: 6 windows
  (red ×4, green, blue), ~650–1500 each. Body dead → its counter 60 → phase 7: all other actors die, 400-t camera → map 36. **Hidden chest
  (code): the fishing float, thrown, hits any actor (shot kind 27: [combat.md](../engine/combat.md#hers)) → chest (37, −5, 29)**: the guides' fishing rod
  is right, it is not the Darkness Crystal; reward Legendary Shield unconfirmed; not done.
- [RD leg19] **The Last Battle** (map 36, mapscript 39 = `sub_4567E0`; last form type 69, AI `sub_423800`): 3 Chante shots on Elma's light
  ball (`lb_shots`) → event 5-18 → fight in **Chante mode** (`cmode`: A fires a shot once the charge ≥ 60; each shot = a normal sword hit
  57–66 → 5000 hp = 84 shots). Attacks every 100 t: laser net, aimed bursts, spread, arm sweeps; **27–29 per hit at Def 13 / M-Def 55** (spheres and
  arm sweeps: shot kind 49, three times the harm, against Defense: 27–31 by the code, [combat.md](../engine/combat.md#what-she-loses)). Hidden chest (code): stand on all 3 magic circles → chest (8.5, −1.3, −75) (not done). Last form
  dead → phase 27: **the final throw fires by script at tick 80; the 'Now!' bubble (t200–260) reads no input** in this build.
- ~~Last-form DEF-vs-MDEF CONFLICT~~ settled by the code: both. Defense for the red spheres, M-Defense for the laser net ([combat.md](../engine/combat.md#what-she-loses)).
- [DEV] is JP v1: EN v1.x may differ in rewards / tuning.
