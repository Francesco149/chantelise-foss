# The minds of the enemies

What each kind of enemy does, when, and with which odds. The record, the tick, the table of kinds with HP and strength are in [actors.md](actors.md); the shots named here by number in [combat.md](combat.md).

`actor_think()` (`0x42af80`) calls one function a tick for each actor that is alive, awake, not stunned and not frozen. A kind without one of its own walks in a circle of 12 at 0.12 a tick.

## The scheme

A mind is a **state** (+0xa18) with a **clock** (+0xa1c), which is counted up first and then compared: "tick 25" is the 25th tick in the state. State 0 is the free one: walk, wait for the moment. The others are one attack each, with fixed ticks, and end in state 0
(`rest()`: state and clock 0). Being staggered also ends in state 0, with both clocks at 0: **a hit starts the waiting again.** State 10 is an entrance or lying in wait.

So to predict an enemy: read its kind and state, and in state 0 the second clock (+0xa20) with the wait (+0xa24).

**What a mind can use** (`ai.c`):

| function | does |
|---|---|
| `turn_to_player()` (`0x41bbd0`) | one step of the facing towards her, nearly always 0.1 (5.7°, half a turn in 31 ticks) |
| `turn_towards()` (`0x46c890`) | the same towards any angle |
| `push()` | adds to the speed along an angle. Steady speed = push / 0.18 |
| `circle()`, `circle_f()` | **makes for its place near her:** r from her, in the direction *the camera looks*, turned by its own angle: −72° to 54° in steps of 18° by the low 3 bits of +0xa14. It follows her with a lag (0.3 of the way a tick), faces her, stops within 1 |
| `sway()` | the same without a fixed place: it swings 8 to either side of a point ahead of her |
| `hover()` | for flyers: climbs when below one height, sinks when above another, 0.1 a tick at most |
| `due()` | the moment to attack: a clock of n ticks; on tick 1 a random wait w is drawn; true on tick w + c |
| `shoot()` → `shots_spawn()` (`0x4426c0`) | a shot of a numbered kind, blows too |
| `player_dist()` | how far she is over the ground. **No mind asks whether it can see her**: walls do not matter |

As the places are taken from the camera, ordinary enemies gather before her *in the picture*; turning the camera makes them walk.

**The common rhythm:** `due()` with 160 ticks, w 0 to 63, c = 100. The clock stands still during the attack. So the first attack comes 101 to 160 ticks after it wakes or was last staggered, the next ones 160 ticks (± 59) of walking after the last. A w of 60 to 63 (1 in 16) never comes true: that round has no attack ([engine-quirks.md](../findings/engine-quirks.md) 36).

## Small enemies

### Harmless slimes
Kinds 11, 12. `ai_41c470()` (`0x41c470`). Never attack. Every round: pick a random point 8 from her, stand 30 ticks, then three small hops towards it, about 3 far together; next round after 110 to 173 ticks. The purple one stands only 10 ticks, comes 10 far and takes 60 to 123.
The purple one has 10 HP, defence 160 and magic defence 500, and it is the only kind on which a hit that lands can do 0; all others lose at least 1.

### Hopping slimes
Kinds 1, 13, 20, 27, 40. `ai_hopper()` (`0x41e260`).

| state | what | next |
|---|---|---|
| 0 | picks a random point 8 from her; from tick 30 hops towards it (three hops, 4 far) | after 60 to 123 ticks (variant 2: 60 to 67, 3: 10 to 17) if on the ground: 1 (kind 27: 2). In the air: another round of 0 |
| 1 | leaps at tick 2; from 10 a blow with its body (16) for 19 ticks. By variant: 0 rises for 15 ticks, up to 5, and drifts 9 ahead; 1 leaps at 0.6, 17 far; 2 and 3 at 0.8, 9 far | 0 on tick 91; variant 3: 61 |
| 2 | kind 27: stands and breathes ten puffs of mist (29: paralysis only from kind 29) ahead, ticks 20 to 92, 8 apart | 0 on tick 100 |
| 10 | slides home (red slimes: to where she stood as they came up) | 0 on tick 90 |

It does not turn before the leap: it strikes where it walked. Variants 2 and 3 (the crown slime's young; all of kind 40) do turn to her while they hop (3 only half of the time); 3 does not stand at first and leaps about every 75 ticks.

### Caterpillar and skeletons
Kind 2: `ai_426a50()` (`0x426a50`). Kind 3, variant 0: `ai_427600()` (`0x427600`). Both: state 0, [place](#the-scheme) 8 from her, common rhythm. State 1, 60 ticks: on ticks 15 to 31 it lunges, 7.5 far; the blow (15 the caterpillar's, 13 the skeleton's, whose sword sounds on tick 15) is made on tick 25 and strikes on 29 to 32.
It no longer turns in state 1: step aside after tick 1.

Kind 3, other variants: `ai_428680()` (`0x428680`). Leaps from place to place: 24 ahead of her in the picture, 16, 8, each time 4 to the other side; the fourth time the lunge of state 1. A leap is state 2: up at 0.5 on tick 15, there on tick 25 if it is no farther than 1 a tick, over on 28. A round takes about 165 ticks.

Kinds 38, 85: `ai_428970()` (`0x428970`). State 10: a heap of bones, neither hit nor aimed at, until she is within 5; 40 ticks later it turns to her and strikes at once (state 1). Then as kind 3. Kind 85 vanishes when it is more than 50 from her.

All of them [get up again](actors.md#dying) after a death by the plain sword.

### Flame caterpillar
Kind 14. `ai_425da0()` (`0x425da0`). As the caterpillar, but nearly still (0.01 a tick). After 61 to 92 ticks four puffs (20) on ticks 20, 24, 28, 32; 40 ticks in all.

### Eyeballs
Kinds 0, 39, 45, 74, 75, 86. `ai_41e840()` (`0x41e840`). Fly 3.5 to 4.5 over the ground (86: 5 to 6), at a [place](#the-scheme) 8 from her, 4 more for each variant. Common rhythm. State 1, 120 ticks, standing in the air, not turning:

| kind | shots |
|---|---|
| 0 | ray 14 on ticks 25, 35, 45 |
| 39, 45, 74, 75 | ray 14 on ticks 25, 30, 35, 40, 45 |
| 86 | one beam (10), made on tick 25; it hurts from about 45 ticks later, for 15 |

They come in threes in kind 45: every 180 ticks one of the three at random becomes solid, the others fade and are as if not there. The death of one ends all three.

### Mushrooms
Kinds 16, 17. `ai_41c5f0()` (`0x41c5f0`). State 0: walks towards a random point 8 from her for 10 to 73 ticks (variant 0) or 30 to 93, then by variant:

| variant | state | attack |
|---|---|---|
| 0 | 1 | on tick 10 a leap at 0.6 with a body blow (16); over on 41 |
| 1 | 2 | on tick 10 a spinning leap at 1.0, body blow 32 (twice the harm); over on 51 |
| 2 | 3 | eight puffs (20) on ticks 20 to 48, 4 apart; over on 64 |

### Bee
Kind 18. `ai_41f650()` (`0x41f650`). Flies 3.5 to 4.5 over the ground, 8 from her, swaying. Its clock has 288 ticks, the wait is 130 to 257. State 1: on tick 15 the sting (26: paralysis for 300 ticks), turning to her until tick 19, diving on 15 to 54; over on 70. Variant 2 keeps within 3 of its home, but dives at her all the same.

### Hive
Kind 30. `ai_427130()` (`0x427130`): hangs, faces by variant. The bees come from the map's script.

### Hermits
Kinds 22 to 25. `ai_425fb0()` (`0x425fb0`). Never leave their place; hop on it at ticks 2, 20, 38 of the 160, and turn to her. **With her within 10 they hide: the sword does 0 and they are not staggered; spells still hurt.** Common rhythm: state 1 opens them for 45 ticks, wherever she is; on tick 13 a shot (33), if she is within 40.

### Porcupines
Kinds 21, 87, 88, 89. `ai_426800()` (`0x426800`). State 0: runs in a wavy line at 0.18 towards a random point 8 from her, for 30 to 93 ticks; then 1 in 8 pounces (state 1), else runs again. State 1: stands 20 ticks, leaps at 0.6 the way it ran, 9 far, with a body blow (16) on tick 25; over once it is on the ground from tick 50 on.
There is a state 2 in which it curls up against her sword (blows 2, 3, 4, 22, 25 in the air); nothing sets it.

### Knights
Kinds 36, 78. `ai_426450()` (`0x426450`). **The sword going against their front half does 0** (where she faces counts, not where she stands) and makes them raise the guard (state 4, 20 ticks); her spells do 0 from any side.

| state | what | next |
|---|---|---|
| 0 | draws a goal: 7 in 8 a point 8 ahead of her in the picture, 1 in 8 its home; walks there | when there, but not before tick 60, or after 100 to 163 ticks: her distance over 12: 2, else 1 |
| 1 | 60 ticks; a step ahead on 16 to 32, five cuts (39) on 29 to 33 | 0 |
| 2 | the same, but on 29 three waves (41): straight and 27° to either side | 0 |

### Ghosts
Kinds 44, 76, 77: `ai_41ec20()` (`0x41ec20`). Sway before her, 8 ahead and up to 8 to the side, 0.5 to 5.5 over the ground. One round is 400 ticks, with a wait w of 0 to 63:

| tick | |
|---|---|
| w + 20 | begins to fade, 4 of 255 a tick; after 48 ticks it is at its faintest (64) and **nothing hits it** |
| w + 280 | comes back |
| w + 300 | state 1: on its tick 43 a ball (1); over on 90 |

Kind 82, the giant: `ai_41ef40()` (`0x41ef40`). The same, back already at w + 180; in place of the ball it calls small skeletons (85), 5 from it: 3 if fewer than 2 live, 2 if fewer than 5, 1 if fewer than 7. They lie as heaps until she is near.

### Bombs
Kinds 41, 42, 43 (red, blue, green). `ai_41cc80()` (`0x41cc80`). Float 0 to 4 over the ground, 8 from her, swaying; variant 2 stays at home. Every 288 ticks, at a moment 130 to 257, and only if she is within 10: state 1, 50 ticks: turns to her until 19, on 15 a body blow (16), a short thrust on 15 to 24.
The danger is the burst when they die: radius 7. Finish them from afar.

### Jellyfish
Kind 55. `ai_41f380()` (`0x41f380`). Drifts before her at 0.04, up to 3.5 over the ground, and never shoots. Those placed by a map carry a shot (9) that hurts and paralyses by touch as long as they live. Those the Electrojelly calls do not have it: harmless.

### Red and pale fish
Kinds 50, 54. `ai_41c0c0()` (`0x41c0c0`). Swim to and fro before her, 18 to either side, 2.5 to 10.5 ahead. After 30 to 93 ticks state 1: backs away from her for 20 ticks, then leaps towards a point 2 from her, rising at 1.0, 0.5 a tick, with a body blow (16); over 20 ticks later (its clock counts by two), and from the beginning.

### Blue fish
Kind 51. `ai_41e610()` (`0x41e610`). Wanders round its home, 2.5 over the ground, slowly. After 60 to 187 ticks state 2: stands for 200 and blows five bubbles (30) on 40, 56, 72, 88, 104.

### Swimmers
Kind 52: `ai_41bec0()` (`0x41bec0`). Rounds of 40 to 71 ticks: a dash of 39 ticks towards a point 8 from its home, or, 1 in 3, 3 from her; on tick 20 a body blow (16), for kind 52 without a radius: it must all but touch her. Kind 28: `ai_41bce0()` (`0x41bce0`): only round its home, in rounds of 110 to 173, 10 far, body blow on tick 38.
Both stop where the water is less than 1 deep.

### Yellow fish
Kind 53. `ai_426c70()` (`0x426c70`). Place 12 from her; clock of 160, the attack already after 10 to 73. State 1: draws back and turns to her until 44, then a rush, 31 far, on 45 to 91, with the sting (26: paralysis) from 55; over on 120. It no longer turns after 44.

### Crown slime
Kind 19. `ai_41df10()` (`0x41df10`). Hops like a slime (60 to 123 ticks), then by turns: state 1: on tick 10 it throws out small ones (20): 3 if fewer than 5 live, 2 if fewer than 8, 1 if fewer than 10; 90 ticks. State 2: leaps onto her, following her for 19 ticks; on 31 a blow (17, radius 3) where it is; 60 ticks.

## Giants

### Giant mushroom
Kind 79. `ai_41c900()` (`0x41c900`). The mushrooms' three attacks in turn, with a walk before each: 60 to 123 ticks, leap; 20, leap again; 20, spinning leap; 90 to 153, puffs (eight, on 60 to 88, 128 in all). Then from the beginning.

### Giant hermit
Kind 80. `ai_426150()` (`0x426150`). Hides like the hermits when she is within 10. Common rhythm; by turns: state 2: 30 ticks still, then slides 13 towards a point 8 from its home, 60 in all; state 1: three shots (33) on 13, 18, 23, to one side, ahead, to the other (36° apart), 45 in all.

### Giant skeleton
Kind 81. `ai_4273a0()` (`0x4273a0`). Place 8 straight ahead of her in the picture; common rhythm; state 1 is three lunges in 100 ticks, blows (13) on 17, 47, 77. It does not turn between them.

### Insect kings
Kind 15. `ai_425920()` (`0x425920`). Three stand on map 8. **The fewer live, the faster they are:** three numbers below are for three, two and one alive.

| state | what | next |
|---|---|---|
| 0 | stands 10 to 73 ticks | if she is within 36° of its front (or 1 in 8 anyway): 7 in 8 the charge (2). Else 3 in 4 walk (1), 1 in 4 shots (3) |
| 1 | walks 180 ticks towards her, turning 0.9° a tick; push 0.02, 0.025, 0.03 | 0 |
| 2 | rears up for 60 ticks, charges on 61 to 120, still turning; push 0.1, 0.15, 0.2 (speed up to 0.6, 0.8, 1.1); blow (21, radius 5) from tick 70; over on 211 | 0 |
| 3 | four times (20, 24, 28, 32) eight puffs (20) to all sides; 60 ticks | 0 |

### Giant bombs
Kinds 46 (fire), 83 (water), 84 (wind). `ai_41d2e0()` (`0x41d2e0`). Fly a figure of eight, 8 wide, round their home. State 0 waits, state 1 is the small attack, state 2 the great one. **The order is fixed:** three small ones 20 ticks apart, a wait of 160, four, 160, four, a wait of 180, the great one, and again.

| | small (60 ticks; 84: 90) | great (80; 83: 150) |
|---|---|---|
| 46 | a homing drop of fire (40) on tick 43 | leaps, and comes down with a blow (17, radius 7) on 55 |
| 83 | ten splinters (71) on 30 to 48 | a hundred splinters, four a tick on 30 to 54, turning after her |
| 84 | two columns of lightning (70) within 8 of her, on 20 and 50; they strike 60 ticks after they are shown | eight columns in a ring 4 to 12 round its home |

The one that ambushes her on map 12 first swoops in for 180 ticks (state 10). Their burst reaches 7, two ticks after death.

## Bosses

**In common.** A script of the map calls the boss in state 10, plays its opening, and gives her the buttons. The place's HP factor is in the numbers below. Bosses are never staggered (Drisby has a rule of his own); those that are models cannot be paralysed, but all can be poisoned.
Most lie dead until the 60th tick, when the script puts the body in the middle, kills all others and starts the closing scene (`boss.c`),
which raises what she can carry: items worn 2 → 3 (golem), 3 → 4 (Electrojelly), 4 → 5 (Drisby); stones a spell 2 → 3 (crab), 3 → 4 (wyvern).

### Golem
Kind 4 with the arms 5 and 6. HP 1500, arms 350 each. `ai_4295a0()` (`0x4295a0`), script `golem_tick()` (`0x447600`). No phases by HP: **what changes is the arms.**

It walks after her at 0.12, turning 1.8° a tick, and goes through a fixed list of twelve (wait in ticks, then action):

| # | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| wait | 60 | 20 | 20 | 100 | 20 | 20 | 20 | 100 | 100 | 60 | 20 | 20 |
| does | punch A | punch A | punch A or B | spin | leap at her | leap to the middle | A or B | A or B | A or B | leap at her | leap at her | leap to the middle |

| action | state | ticks |
|---|---|---|
| punch (A: arm 5, B: arm 6, 1 in 2 each) | 1 | turns until 79, leaps ahead at 80, the fist strikes on 100 (17, radius 7); 160. **With that arm gone: the beam** |
| spin with both arms | 2 | a flash at once; the fists strike on every tick from 76 to 104; 180. With both arms gone a punch instead, whose blow comes from where the arm lies |
| leap | 3 | up at 20, follows her (or the middle) until 79, lands with a blow (17) on 90; 140 |
| beam | 4 | the ray (10) from its head, made on 20; it hurts from 45 ticks later, for 15; 120 |
| reels | 9 | 90, when it loses an arm |

- **An arm** at 0 HP falls 30 ticks later and lies. Both lying for some 160 ticks open the hidden chest: break them first.
- Weak against wind. `golem_brood()` keeps eight actors in the room, itself and the arms among them, with green slimes, 30 from the middle on the side the camera looks to.

### Volcanic crab
Kind 34. HP 3750. `ai_424c00()` (`0x424c00`), script `crab_tick()` (`0x44e070`). **Only its face can be hurt by the sword:** hits that come from within 54° of its front. Blows that meet the shell, the claws or the legs do 0. The code asks this only of the sword, not of spells.

State 0: walks ahead or sideways towards her at 0.08; it does not turn. After 60 ticks, if she is **near** (within 15 and 54° of the front), a claw; else after 120:

| she is | next |
|---|---|
| near | 1 or 2: left or right claw (17, radius 2, on 25 to 39); 110. Then 1 in 2 the other claw, if she is still near |
| in front, farther off | 1 in 2 bubbles (state 4: 49 of them, 36, on 51 to 99, within 9° of the front; 160), 1 in 2 the lava |
| at the side, behind | 1 in 2 the swing (state 3), 1 in 2 the lava |
| | lava (state 5): 80 lumps (37) from its back on 20 to 99, thrown to all sides; 200 |
| | swing: turns round to where she is on 35 to 64, both claws strike on 75 to 79; 95 |

**Pushing it.** A harmful hit adds 40 to its shaking (+0x438), which falls by 1 a tick; above 70 it is shoved along the blow at 1.8, stunned for 60 ticks, and breaks off what it did for the next attack. Two hits less than 10 ticks apart do it, or three in the sword's chain. The four pits, at (±28, −27) and (±28, 24), draw it in from 19 away. (Its leash of 30 is measured from the middle.)
Fallen in (below −10), state 6: after 30 ticks it is thrown out towards the middle and lies **on its back for 180 ticks: every side can be hit, and all harm is doubled**; then 120 to turn over, safe. All four pits used open the hidden chest.

### Electrojelly
Kind 35. HP 3000. `ai_421040()` (`0x421040`), script `stone_lord_tick()` (`0x44e7c0`). Hangs still at 12 over the middle. Spells do nothing to the closed body. The code would let the sword hurt it, but it hangs too high *(as it looks; not tried)*.

Two clocks run beside each other. The first has 400 ticks: on 170 to 226 eight homing bubbles (42), 8 apart; on 190 jellyfish until four actors live. The second has 900:

| tick | |
|---|---|
| 100 | the arm whose turn it is (they take turns) sweeps, if it is whole: 340 ticks. With it the water turns her round the middle, for 340 ticks from tick 160, up to 0.005 a tick |
| 500 | charges |
| 650 | three beams (43) from each whole arm, for 180 ticks; until 849 it turns nearly once round (0.9). Jump them |
| 900 | from the beginning, the other arm's turn |

**An arm** needs one hit: 30 ticks later it is gone. It comes back after 600 ticks, but only while the second clock is below 500. **Both gone:** the cap opens (state 1) for 510 ticks and the arms are whole again after it. Then body hits count, sword and spell. Weak against fire. Three beams jumped open the chest.

### Aeolian wyvern
Kinds 47 with the horns 48, 49; dark 90 to 92, gold 93 to 95 (dungeon). HP 2000, horns 1000 each. `ai_4217e0()` (`0x4217e0`), script `tempest_tick()` (`0x453840`). Its mode is +0xa28:

| mode | what |
|---|---|
| 0, flies | at height 25. State 0: to a random point of the circle of 30; there 1 in 2 breath (state 1: 30 clouds, 48, on 190 to 219; 320) or two fireballs at her (state 2: 72, on 110 and 150; 240) |
| 1, comes down | cannot be hit. Sinks slowly for 80 ticks, then falls; from 60 on towards the nearest of four places 30 from the middle. 110 ticks after it was 10 over the ground: mode 2 |
| 2, on the ground | below |
| 3, takes off | cannot be hit; back to 25 |

**Any hit on the body while it flies, even for 1, brings it down.** Hits on the horns do not. On the ground:

1. State 0: 60 ticks towards her. The fifth time it takes off instead: so **four rounds**.
2. State 3, always: three fireballs (72) on 45, ahead and to both sides; 70. (The code first draws among four attacks and then overwrites the draw: the gust of its wings, state 5, never comes: [engine-quirks.md](../findings/engine-quirks.md) 23.)
3. Then by her place: within 10 and 45° of the front: the head (state 4: 17 on 50, radius 7; 80). Within 10 elsewhere: the roar (state 1: 28 on 60, radius 10; 160). Beyond 20: the breath (state 2: 90 clouds, 47, on 130 to 219, turning after her until 159; 340). Between 10 and 20: nothing.

**By HP** (+0xa90), below 66 % and 33 %: the fireballs in flight are faster (0.8, 1, 1.5), those on the ground spread wider (22°, 27°, 63°), the breath too (± 11°, 18°, 22°). Weak against earth (the gold one has no element). Both horns broken open the chest; each may leave a Wyvern Horn (1 in 20; a Black or Gold Horn for certain from the others).
`storm_brood()`: up to seven others, green slimes, and one ghost now and then.

### Shadow Elise
Kind 66; "it" here. HP 5000, magic defence 600. `ai_4278c0()` (`0x4278c0`), script `shades_tick()` (`0x4558b0`). **It lives on stones:** what it eats is its element and its next spell. A sprite, so it can be paralysed and frozen, but not staggered.

| state | what | next |
|---|---|---|
| 0 | walks to a random point of the circle of 10 round the middle, or, 1 in 4, to where she is. On tick 60 1 in 3: state 3 | she within 8, after tick 30: 1 in 4 state 1, 9 in 16 state 2, 3 in 16 state 3. At its goal, or after 180 ticks: the nearest stone more than 4 away and within 40 of the middle: state 4; none: a new goal |
| 1 | leaps at her and cuts (13) on 16; 80 | 0 |
| 2 | two cuts (51, 52) on 8 and 38, each with a rush; 100 | 0 |
| 3 | turns and runs; 40 | 0 |
| 4 | runs to the stone ("!"), up to 180 ticks; there it takes it on tick 8 and casts on 60. If the stone goes first: 0 | 5 |
| 5 | the spell; 60 (blue: 80, 120, 160) | 0 |

| stone | spell by its HP: above 66 %, above 33 %, below |
|---|---|
| green | 1, 2, 3 rings of 16 balls (61), 10 ticks apart |
| yellow | armor for 300, 600, 900 ticks: harm / 2 |
| red | 1, 1, 2 trails of fire (59) that follow her |
| blue | 1, 3, 5 blocks of ice (58) over her head, 20 ticks apart |

At half HP a second one joins (`0x9dbe768`). **They share the lowest HP**, set each tick. So the last blow on one leaves the other at 0 and standing: one more hit ([engine-quirks.md](../findings/engine-quirks.md) 37). The fight ends when no actor is left. Struck by the balls, the ice and the trail, once each: the chest.
Chante drops two stones every 240 ticks, from tick 1800 on every 180, from 2400 every 120, from 3000 every 60, while fewer than 30 lie.

### Archdevil
Kind 62 (HP 7500), hands 63 and 64 (750 each), part 65. `ai_423ff0()` (`0x423ff0`), hands `ai_422db0()` (`0x422db0`), script `last_stair_tick()` (`0x455f70`).

**The body takes 0** until she calls a spirit (four stones of a colour). 120 ticks later `light_hit()` opens it for **600 ticks**: +0xa28 = 1, it does nothing, and its element is the spirit's (so use another). Else, 100 ticks after the last attack, the next of a fixed row of six:

| # | she is 15 or farther | nearer |
|---|---|---|
| 1 | ball from the mouth (2) | homing drops (3) |
| 2 | bombs (8) | bombs (8) |
| 3 | eight waves (6 / 7) | eight waves |
| 4 | the hands' laser (4, 5) | the hands' laser |
| 5 | eight waves | stamping (1) |
| 6 | homing drops (3) | homing drops |

| state | ticks |
|---|---|
| 1 | three shock waves (28, radius 10) on 150, 160, 170; 180. **Below half HP, if she wears Super Armor: no waves, but the armor is gone on 150** |
| 2, 3 | 55 on tick 1, 60 in all; eight drops (54) on 30, 90 in all |
| 4, 5 | calls the hands (180); they go to both sides of its front, and when both are there each fires 20 times (49, three times the harm) on 15 to 91; it waits 240, and 1200 at most for them |
| 6, 7 | eight waves in all directions on 80 (73; below half HP 74); 250 |
| 8 | red bombs (96) one after another on 1, 17 .. 81: **six**. The code counts to ten, but the state ends on 90 ([engine-quirks.md](../findings/engine-quirks.md) 35) |

The bombs follow a path that turns after her (0.2 a tick, 1.8°), sinking from 8 in 640 ticks, and burst on the ground or 3 from her. **Below half HP** it reddens, and its own shots do × 1.5 (not the hands' nor the bombs').

**The hands** float to 16 and 24 to the sides of the middle, as the camera sees it, and every 200 to 231 ticks attack: three balls (57 the one, 56 the other) on 30, 70, 110; then a wall of fire (35, on 30; both 220 in all); then the rush (60 ticks of warning, 17 on 85, 240 in all); and again. While the body is open they do not attack.
A hand at 0 HP spills 20 stones and sinks; it is back with full HP after 1200 ticks. Each sword blow on one gives a stone 1 in 2.

Hitting anything here with the fishing line opens the chest (`kind_38_float_hit()`, `0x446ba0`, called for shot 27).

### Archdevil, last form
Kind 69 (HP 5000), arms 70 and 71, part 72: these three cannot be hit. `ai_423800()` (`0x423800`), script `showdown_tick()` (`0x4567e0`). It stands in the middle and turns after her. 100 ticks, then one of four, 1 in 4 each, without memory:

| state | ticks |
|---|---|
| 1 | both arms sweep outwards, eight shots each (49), on 60 to 130; 130 |
| 2 | five times ten shots (49), from 60 on every 200; 1100 |
| 3 | a net of eight threads (50) on 90; 200 |
| 4 | the arms in turn, four times, nine shots each time; 530 |

No phases by HP. She stands on all three circles: the chest. Its death starts the ending.

### Reginald Drisby
Kind 29. HP 7500. `ai_41faa0()` (`0x41faa0`), script `map_tick_48()` (`0x44d990`). One model in the story, four others in the dungeon. Rage (+0xa90) 0, 1, 2 by HP below 66 % and 33 %; walks at 0.39, 0.53, 0.67.

| state | what | next |
|---|---|---|
| 0 | strolls to a random point 20 to 30 from the middle; from 30 ticks after his last strike on he hurts by touch (34) | within 16 of the point or after 180 ticks (not before 60), the first that comes true: nothing eaten, a stone lies more than 4 away, 2 in 3: state 3. Something eaten, 1 in 2: 4. 3 in 4: 1. 3 in 4: 2. Else decides again. **If the web holds her: 1 at once** |
| 1 | goes up to her (120 ticks at most) and strikes: once (17 on 25; 60), or twice (25, 56; 99): always at rage 1, 1 in 2 at 2. If she is held: three times, the last with a burst of radius 8 (100; 149) | 0 |
| 2 | walks out by one of seven places and comes in by another | 0 |
| 3 | goes for the stone ("!"), up to 180 ticks; eats it on 38 | she between 20 and 35: 4; else 5 |
| 4 | its spell | 0 |
| 5 | leaps to 20 to 34 from her in 32 ticks | 4; 1 if she is within 10 |

| eaten | spell | rage 0, 1, 2 |
|---|---|---|
| green | a stream of paralysing breath (29), swung from side to side | 50, 100, 100 puffs |
| yellow | **the web** (31): holds her for 500 ticks | 1, 1, 3 |
| red | balls of fire (1) | 1, 2, 3 |
| blue | a stream of bubbles (30) | 50, 100, 100 |

What he ate last stays his element; before that he has none. **Toppling:** only a hit in state 0, before the touch begins, makes him flinch (29 ticks) and adds 30 to his shaking; above 70, so at the third in a row, he falls for 120 ticks. Lying he **cannot be hit**, and he rises with a burst (28, radius 10).
`lord_brood()`: up to five grey porcupines, 50 in all. Held by the web three times: the chest.

## Oddities

- The clock of kinds 50 and 54 counts by two in state 1, so their attack clip never begins.
- The villager of the town who walks (kind 57) starts after 10 ticks × his dealt place; dealt 0 he never does ([engine-quirks.md](../findings/engine-quirks.md) 44).
- States 2 and 3 of the skeletons, 2 of the porcupines and 5 of the wyvern have code but no way in.
- The crab draws a random way to walk and overwrites it.
- With both hands gone when the Archdevil calls them, retail works on an unset pointer. It cannot happen: a dead hand keeps its record.

## Not known

- Why the wyvern's draw is overwritten, and whether the Archdevil's four missing bombs were meant.
- Whether spells hurt the crab from behind in play: the code says yes, no run has tried it.
