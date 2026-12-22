# The heroine and the fairy

How Elise (the player's character; "she", "her") moves, fights, casts, is hurt and grows, and what Chante, her sister in the shape of a fairy, does beside her. Shots, enemies' damage and
effects as objects are in [combat.md](combat.md); the buttons in [system.md](system.md#input); actors in [actors.md](actors.md).

**Units.** Times are in ticks, 60 a second. Lengths are the world's units; for scale, the ray that finds a ceiling over her starts 3.2 above her feet. Speeds are units a tick: times 60 for a second.
Angles are radians. Buttons are named by bit: **attack** `0x10`, **jump** `0x20`, **magic** `0x40`, **camera** `0x80`. In the arithmetic, division ends in a whole number (rounded towards 0) unless said otherwise.

**Names.** What the code does is certain. Names of fields are ours. Items and spells have the names of the game's own files (`item.txt`) and of the lines the sisters say; where we only guess, it is marked.

## The short answers

| question | answer |
|---|---|
| How fast does she run? | 0.3 a tick (18 a second), reached on the 4th tick. 0.4 (24 a second) with Speedboots. 0.2 in deep water |
| How high does she jump? | 3.90, on the 14th tick; from flat ground she is down again on the 32nd. 9.6 forward at full speed (12.8 with Speedboots) |
| How long is she safe after a hit? | 60 ticks (1 second): knocked down for 30, then 30 more. Under Super Armor 30, without the knockdown |
| What does one more point of attack do? | + 0.5 damage on the first two sword blows, + 1 on the third, on the blow in the air and on most charged blows; before the multipliers |
| ... of defense? | − 0.25 damage taken from bodies and blows (M-Defense: from elemental shots). She always loses at least 1 |
| ... of magic? | + 0.5 on every hit of a spell, before the element's × 2 or / 2 |
| Which stones make which spell? | the first stone loaded (the newest in the row) names the element; each further one of the same colour a step up; others change it: [Magic](#magic) |

## Where the code is

`her_tick()` (`0x471280`, `hertick.c`) is her whole tick, called by `field_step()`. It runs in this order:

1. Her voice at a map's start; her counters (`counters()`): safe time, held fast, slowed, poison.
2. `pickups()`: money within 2.5 goes to the purse; the nearest other thing within 2.5 is noted in `0x9c48dc0`.
3. The animations of the two sisters.
4. Gravity, then **what she does** by her state `0x9c48ed0` (`acts()`).
5. Turning floor and wind (`carried()`), the speed limit (`no_faster()`), which side of the sisters is seen (`sides()`), the dodge (`dodges()`).
6. The step itself: `her_walk()` (`0x46ce40`, `herwalk.c`), then friction (`steps()`).
7. The stones and the fairy: `gathers()`, `sister_flies()`, `stone_spent()`, `spell_goes()`.
8. The lock-on and the camera's angle (`aims()`), footsteps, her heartbeat, speech, the ten helpers.

While a menu or an event lies over the field, `player_tail()` (`0x46dee0`, `actor.c`) runs in its place: she stands, falls to the ground, and the fairy drifts beside her.
The camera is `camera_tick()` (`0x43e790`, `fieldcam.c`), stepped by the drawing.

## Her record

988 bytes from `0x9c48b88`. `map_start()` (`0x437740`) clears most of it on every map; `player_set_46e4a0()` (`0x46e4a0`) puts her at a place, standing still. Map scripts also write
position, facing, the fairy's place and mode, and the safe time. "Tick" below is `her_tick()` with its parts.

| offset | address | type | meaning | written by |
|---|---|---|---|---|
| +0x0 | `0x9c48b88` | 40 bytes | her animation (`anim_rec`, `actor.h`): row, frame, ticks; +0x18 which of 8 sides is seen; +0x1c white flash; +0x20 purple (poison) | `anim_set()`, tick; flash 6 by a hit |
| +0x28 | `0x9c48bb0` | 40 bytes | the same for the fairy | tick, scripts |
| +0x50 | `0x9c48bd8` | 40 bytes | the same for Chante's other shape, which scripts show | scripts |
| +0x78 | `0x9c48c00` | int | sword chain: bit 0 pressed again, bit 1 something was met | the blows; `hits.c` |
| +0x7c | `0x9c48c04` | int | dodge clock, 0: not dodging | tick |
| +0x80 | `0x9c48c08` | int | ticks since the jump button; 0 once she stands | tick |
| +0x88 | `0x9c48c10` | float | height of the ground under her, −100: none; the next float is the same for her shadow | `her_walk()` |
| +0x90 | `0x9c48c18` | int | fairy's mode: 0 follows, 1 jumps to her place at once, 2 and 3 held for this tick, 4 held | tick, scripts, `line_thrown()` |
| +0x94 | `0x9c48c1c` | 3 floats | the fairy's place; the float while fishing | tick, `player_tail()`, scripts |
| +0xac | `0x9c48c34` | 3 floats, float | place of Chante's other shape, and whether she is shown | scripts; `player_tail()` the height |
| +0xc8 | `0x9c48c50` | 10 × 3 floats | points of the fishing line; their speeds follow from 0x78 on | tick, `line_thrown()` |
| +0x1b8 | `0x9c48d40` | to +0x207 | fishing, [below](#fishing) | |
| +0x208 | `0x9c48d90` | 3 floats | **position** x, y (up), z: her feet | `her_walk()`, scripts, `fall_check()` |
| +0x214 | `0x9c48d9c` | 3 floats | **velocity** a tick | tick, `hits.c` |
| +0x220 | `0x9c48da8` | 5 floats | drawn width and height of her, of the fairy; the fairy's size (0.75 while fishing) | scripts, tick |
| +0x234 | `0x9c48dbc` | int | her picture sheet, always 0 | `slot_reset_437690()`, `map_start()` |
| +0x238 | `0x9c48dc0` | int | the pickup beside her, −1: none | tick |
| +0x23c | `0x9c48dc4` | 6 ints | **the row of stones**, newest first; −1 empty | `lying_taken()`, tick, `stones_back_46ea50()`, `slot_reset_437690()` |
| +0x254 | `0x9c48ddc` | 6 ints | stones loaded for this spell | tick |
| +0x26c | `0x9c48df4` | 4 ints | loaded stones that differ from the first, by colour | `spell_goes()` |
| +0x27c | `0x9c48e04` | int | how many are loaded | tick |
| +0x280 | `0x9c48e08` | int | ticks the magic button is held since the last one was loaded | tick |
| +0x284 | `0x9c48e0c` | int | ticks since the last one was loaded | tick |
| +0x288 | `0x9c48e10` | int, float | the magic circle: how far it is open, its turn | tick |
| +0x290 | 0x9c48e18 | int | the spell is leaving (1 .. 14) | tick |
| +0x294 | `0x9c48e1c` | int | ticks of Super Armor left | `spell_cast()`, tick; one boss' blow ends it (`ai.c`) |
| +0x298 | `0x9c48e20` | int | ticks of slow healing left | `spell_cast()`, tick |
| +0x29c | `0x9c48e24` | byte | what was mixed into the armor: 2 bits each for wind, fire, water | `spell_cast()` |
| +0x2a0 | `0x9c48e28` | int | ticks she still lies | `hits.c`, `fall_check()`, tick |
| +0x2a4 | `0x9c48e2c` | int | the blue-green glow after healing, from 20 or 30 down (read by `actorpass.c`) | `spell_cast()`, `pickup_take()`, `player_hurt()`, tick |
| +0x2a8 | `0x9c48e30` | `ground_hit` | the ground found: normal, height, triangle, mesh, then water (+0x18: 1 in water, 2 on snow) and its height | `her_walk()` |
| +0x328 | `0x9c48eb0` | address | her buttons' record, set anew each tick; a script can hold them (`0x9b273a4`) | tick |
| +0x32c | `0x9c48eb4` | 2 ints | health the Darkness Crystal took, and the ticks until she gets it | `shots_tick()`, tick |
| +0x334 | `0x9c48ebc` | 2 ints | ticks the attack button is held; it was held | tick |
| +0x33c | `0x9c48ec4` | int | ticks she stood in water on this map; two maps' secrets ask it (one for 600, one for none) | tick |
| +0x340 | `0x9c48ec8` | int | the sign over her head for something the button does, 0 .. 10 | the town's script |
| +0x344 | `0x9c48ecc` | int | 1: on a lower surface not to be stood on, she slides | `her_walk()` |
| +0x348 | `0x9c48ed0` | int | **what she does**, [below](#what-she-does) | nearly all of the above |
| +0x34c | `0x9c48ed4` | int | ticks in it | tick |
| +0x354 | `0x9c48edc` | int | ticks on this map | tick, `player_tail()` |
| +0x358 | `0x9c48ee0` | int | the actor she aims at (its number), −1: none | tick, scripts, helpers (put back) |
| +0x35c | `0x9c48ee4` | float | the way she faces; 0 is +z | tick, scripts |
| +0x360 | `0x9c48ee8` | float | the angle the camera is to take | tick, scripts |
| +0x364 | `0x9c48eec` | int | this blow is a critical one | tick |
| +0x368 | `0x9c48ef0` | 2 floats | how much of the sun reaches her, and what that moves to | tick, `her_walk()` |
| +0x370 | `0x9c48ef8` | int | the fairy's gesture after armor or healing, from 30 | `spell_cast()`, tick |
| +0x374 | `0x9c48efc` | to +0x3bb | equipment, [below](#equipment) | `equip_update_46e070()` |
| +0x3bc | `0x9c48f44` | float | **health** | `player_hurt()`, `player_heal()`, `player_grow()`, `slot_reset_437690()`, `fall_check()`, `hits.c`, tick |
| +0x3c0 | `0x9c48f48` | float | health when the map began; nothing reads it | |
| +0x3c4 | `0x9c48f4c` | int | **ticks nothing can hit her** | tick, `hits.c`, scripts |
| +0x3c8 | `0x9c48f50` | int | poison; no code is known to start it | |
| +0x3cc | `0x9c48f54` | int | ticks she is slowed (paralysis) | `hits.c`, tick, `spell_cast()` |
| +0x3d0 | `0x9c48f58` | 2 ints | ticks she is held fast, and the shot that does it | `hits.c`, tick |
| +0x3d8 | 0x9c48f60 | int | which of two voices this chain has | first blow |

The few addresses without a mark are in `hertick.c` only by their last three digits.
Behind it, from `0x9c48f64`, are ten records of the same size: the [spirits](#the-spirits).

## What she does

`0x9c48ed0`, with its clock `0x9c48ed4`. A state ends in 0 when its last tick is reached; a hit puts state 1 in place of any other.

| state | what | ends | leads to |
|---|---|---|---|
| 0 | free: stands, runs, jumps, falls, dodges, charges | | all below |
| 1 | knocked down; also dead | when `0x9c48e28` is 0 and she lives | 0 |
| 2 | first blow | tick 20; 30 if it met something | 3 |
| 3 | second blow | 30 | 4 |
| 4 | third blow; the blow in the air | 35 | 0 |
| 5, 6 | first and second blow with the Air Crystal | as 2, 3 | 5 → 6 → 2 |
| 7, 8, 9 | the Earth Crystal's blow: on the ground, in the air, landed | 35 | 9, then 0 |
| 11 | bends down; takes the thing on tick 6 | 12 | 0 |
| 12 | casts the fishing line | when the float rests | 14 or 0 |
| 14 | waits for a bite | the attack button | 15, 17 or 0 |
| 15 | reels in | | 16 or 18 |
| 16 | lands the fish | button, from tick 120 | 0 |
| 17, 18 | too late; it got away | 80 | 0 |
| 20 | charged blow, Fire Crystal | 35 | 0 |
| 21 | ... Water Crystal | 35 | 0 |
| 22 | ... Earth Crystal | when she lands, or 50 | 9, or 0 |
| 24, 25, 26, 27 | ... Poison, Paralysis, Void, Darkness Crystal | 40 | 0 |

10, 13, 19 and 23 are not used. The dodge is no state but the clock `0x9c48c04`, which runs in state 0.

In state 0 a press of attack does the first of these that applies:

1. held fast (`0x9c48f58`): nothing;
2. with jump in the same tick and a direction held, on the ground (in the air only with Winged Boots): the dodge. Also without a direction, if jump was pressed in this tick or up to three ticks before;
3. something lies within 2.5: she bends down for it (11);
4. in the last battle only, with the light gathered: throws it (4);
5. a fishing rod is worn, the first map's lessons are over, and no live enemy is within 20: casts the line (12), water or not;
6. the blow: 2 on the ground, 4 in the air; 5 in both with the Air Crystal; 7 or 8 with the Earth Crystal.

**Giving way to a dodge.** With a direction held, the jump button breaks off a blow: the first within its first 6 ticks, the Earth Crystal's on its first (its hop ends the chance; 4 for the one in the air with Winged Boots),
the third within 4 and only with Winged Boots, the casting of the line within 3. The second blow and the charged ones cannot be broken off.

## Moving

Each tick: **push** her velocity, **limit** it, take the step, then multiply by a **friction**. The direction held is taken from the camera's point of view, in eight ways; she turns at once.

| where | push a tick | friction | speed, and when |
|---|---|---|---|
| ground | 0.1 | 0.82 | 0.1, 0.18, 0.25, then 0.3 from the 4th tick |
| ground, Speedboots | 0.1 | 0.82 | 0.4 from the 7th tick |
| air | 0.03 | 0.99 | 0.3 from the 11th tick, from rest |
| ground of a snowy map, without Eskimo Shoes | 0.02 | 0.95 | after 20 ticks 0.26 |
| ground steeper than 60° | 0.001 | 0.82 | |

When the keys are let go on ordinary ground she runs out over 1.3 more. During the blows 2 to 6 the friction on the ground is 0.95. "Snowy" is the map record's +0x1b24 (`windsnow:` in `stage.idx`).

**The limit** (`no_faster()`), for the speed over the ground:

| | limit |
|---|---|
| plain | 0.3, + 0.1 with Speedboots (not where a script holds the buttons) |
| Super Armor with one wind stone, with two | + 0.03, + 0.06 |
| knocked down; charged blows 20 and 26 | 0.5 |
| **in water**, without Mermaid Shoes | 0.3 − 0.1 × depth (depth counted up to 1): replaces all of the above |

Slowed (`0x9c48f54`): half of each step over the ground, whatever the speed. Held fast (`0x9c48f58`): no step at all, no jump and no attack.

**Jump and fall.** The jump sets the upward speed to 0.6; how long the button is held does not matter. Each tick she rises by it, then it is multiplied by 0.95 and 0.03 is taken off (0.005 while falling in a dodge with Winged
Boots). So the heights are 0.6, 1.14, 1.62 ... 3.90 on tick 14, and the fall comes to 0.6 a tick at most. There is no second jump.

**The dodge** ("jumpstep" in the game's manual). A hop with upward speed 0.2 (0.64 high). For 14 ticks 0.3 is added to a speed limited to 0.3 before: 0.6 a tick (0.7 with Speedboots). Then she slides with friction 0.97.
It lasts 34 ticks and carries her about 13 units; running does 10 in that time. She is safe from its first tick for 5 ticks. The two numbers are at `0x9b27604` (30, in hundredths) and
`0x9b27600` (35); the lines `stepspeed:` and `steptime:` in `config.idx` have the same values, but nothing in the exe reads them.
With **Winged Boots** a dodge can start in the air, as often as she likes: press jump again in the air, then attack within 3 ticks, or both with a direction.

**Ground** (`ground_at()`, `0x42ebd0`). She stands on the highest surface at most 1.5 above her feet (but the face of a step higher than 0.7 is
a wall to the feelers, below). Coming down, she is set onto the ground as soon as it is less than 0.5 below:
small steps down do not make her fall. Surfaces have a kind, from the name of their material (table in [maps.md](maps.md#the-ground)):

- steeper than 60° (the normal's height under 0.5), or of kind 1, 2 or 7: she slides, 0.1 × the normal a tick is added to her speed.
- kinds 1 and 2 are not to be stepped on ("ledges"): the step is turned along the edge of the triangle it would cross. If it lies lower than the ground she stands on, she does go, and has no control while she drops to it (`0x9c48ecc`).
- kind 7 exists only while `0x9b27418` is set.
- no ground at all: her ground is −100.

**Walls.** 24 feelers, 1.5 long, in eight directions at heights 0.7, 1 and 2: whatever they meet that is of kind 1, 2 or 7, or of kind 0 and steeper than about 41° from level, pushes her back. So she keeps 1.5 from walls. A ceiling is felt
between 3.2 and 3.7 above her feet, only while she rises, and ends the rise.

**Bodies** (`kept_outside()`, `0x46ca00`). Every live actor and most map objects are round posts, narrower towards the top. Her step is bent along them, and then no faster than 0.05 a tick. Inside one she is pushed out.
During the Fire Crystal's charged blow the actors drawn as pictures (small ones) do not stop her.

**Falling off the map** (`fall_check()`, `0x447bd0`). 2 below the map's `deathheight:`, or touching any water where that is −1000: she loses 3 (nothing while safe or when the map is cleared; defense does not count), and after 60 ticks stands where the map
began, facing as then. There is no later "safe place".

**Carried.** Two bosses move her: a turning floor (up to 0.005 radians a tick round the middle) and a wind that adds 0.1 to her speed on each of 100 ticks. Both come before the speed limit.

## The camera and the lock-on

The camera's heading is `0x9e6dd7c`. It turns towards `0x9c48ee8` by at most 0.063 a tick (3.6°, half a turn in 50 ticks).

| button | what |
|---|---|
| `0x200`, `0x400` | `0x9c48ee8` − 0.05, + 0.05 a tick while held |
| camera, held, no target | `0x9c48ee8` goes behind her, 0.038 a tick (2.2°) |
| camera, tapped (let go after at most 14 ticks) | locks on; with a target already: the next one by number |
| camera, held 30 ticks | lets the target go |
| `0x200` / `0x400` pressed with a target | the nearest target to that side of the picture |

**Which target** (`aimed_at()`, `0x470630`): of the actors within the width of the picture, the one with the smallest sideways distance in pixels from the middle × a weight of its kind (0 for most bosses
and some others: they win always; 0.2 to 1 for the rest). If there is none in the picture, the nearest anywhere, up to 640 away. Walls do not matter. The lock ends when the actor dies, hides, or is more than 10 below her (large ones may be).

With a target `0x9c48ee8` points at it. She herself does not turn to it and her blows do not either: only the camera and the spells use the target.

**Where it stands** (`camera_tick()`). It looks at a point 0.6 above a smoothed height, from 12 behind and 3 above that point. The smoothed height follows the ground under her (at most 4 below her feet, not under `deathheight:`)
by a tenth of the way + 0.3 a frame, so it rests 3 above it: she is seen from 6.6 over the ground, looking at 3.6. Scripts add to the three numbers for some boss maps (`0x9b27378`, `0x9b2737c`, `0x9b27380`).
Eye and target move a fifth of the remaining way each frame. All this is per **drawn frame**: at 30 or 20 frames a second the camera is slower.

- It is lifted (0.5 a frame, down again 0.2) to stay 3 above fairly level ground. It does not look for walls.
- With a target it looks up (or, for one far below, down) by q = 0.8 × 12 × height difference / (distance + 12) and draws back by 1.8 q; q from −3 to 0 counts as 0, below that 3 are added.
- After her death it draws back and up by 5, between tick 60 and tick 240.
- `0x9b272e4` at 1: a script (or the fishing) has placed it.

## The sword

A blow is a *shot* that stays before her for some ticks ([combat.md](combat.md)). It can meet each actor once.

| blow | strikes on ticks | centre | radius | power | her own move |
|---|---|---|---|---|---|
| first (2) | 11 .. 15 | 2 ahead, 2 up | 3 | attack / 2 | none (0.1 a tick with the Air Crystal's third link) |
| second (3) | 7 .. 11 | same | 3 | attack / 2 | 0.2 a tick forward for 9 ticks (0.1 with the Air Crystal) |
| third (4), in the air | 11, 12 | same | 2.8 | attack | on the ground a hop, 0.2 up and forward |
| Earth Crystal (7, 8) | 4 ticks from landing, not before tick 10 | same | 3 | attack | on the ground a hop 0.3 up, 0.2 forward |

An actor is met when the distance over the ground to its middle is less than the radius + its own size: she reaches 5 before her to its edge and 1 behind her. A critical blow has radius 4.5. A wall right before her ends the blow.

**The chain.** The next blow follows if the last one **met something** (an actor; barrels and such with the first blow) *and* attack was pressed again after its 8th tick. It then starts after tick 16 (14 for states 5 and 6).
Without a hit the first blow ends on tick 20. With the Air Crystal the chain is 5, 6, 2, 3, 4: five blows.

**Damage** (`by_spell()` in `hits.c`; the name is wrong, it is the sword's). Steps, each cut to a whole number:

1. n = attack − D/4 for the third blow, the Earth Crystal's, and the charged blows of Fire, Water, Paralysis and Darkness. n = attack / 2 − D/4 for all others. (D: the enemy's defense; attack: `0x9c48f34`.)
2. Super Armor with one fire stone × 1.2, with two × 2.
3. / 2 while the enemy is hard from an earth stone it ate (+0xae4 of its record). × 2 for the Dragon Buster against kinds 47 to 49 and 90 to 95.
4. **Critical: × 3.**
5. The crystal's element: × 2 against its opposite, / 2 against its own (× 3 and / 3 for the charged blows of Fire, Water and Earth). Fire and water are opposites, earth and wind too.
6. At least 1. From 5 on up to a fifth is added at random (0 to n/5 − 1), below 5 it is 0 or 1. An armoured part, or an actor that cannot be hurt just now, gives 0.

So with the bare attack of 24 against defense 10: 9, 9, 21 to 24, and 63 to 74 for a critical.

**Critical** blows are only possible for state 4 (the third and the blow in the air): 5 in 100, 15 with the Strongarm Band, 30 with the Superarm Band, drawn on its 4th tick. Then she is safe for 8 ticks.

**Charged blows.** With a crystal other than Air: hold attack in state 0 for 60 ticks (running and jumping are allowed; the first press still strikes, a hit or a blow starts the count again), then let go. She is safe for 8 ticks.

| crystal | blow | power | extra |
|---|---|---|---|
| Fire | rushes 0.5 a tick for 29 ticks, striking 3 ahead (radius 1) from tick 5 | attack | |
| Water | turns with the sword 4 round her, ticks 5 to 23 | attack | |
| Earth | leaps (0.5 up, 0.3 forward), strikes the ground 3 ahead (radius 4) on landing; meets an actor up to 5 times | attack / 2 | |
| Poison | strikes 2.5 ahead (radius 3), ticks 11 and 12 | attack / 2 | poison 600 ticks |
| Paralysis | same | attack | paralysis 300 ticks |
| Void | same, rushing 0.5 a tick for 19 ticks | attack / 2 | puts out many kinds of enemy shots within 6 |
| Darkness | same place, radius 2, tick 12 | attack | she is healed by the damage of the last hit, 30 ticks later |

Every other hit with the Poison or Paralysis Crystal worn gives 120 ticks of it, those of her spells too ([combat.md](combat.md#states)). Poisoned enemies lose a tenth of their health, 1 to 20, every 60 ticks; paralysed ones move at a fifth of their speed (large ones cannot be paralysed). Any of the three
plain blows can shake a stone out of an enemy: [combat.md](combat.md).

## Magic

**Stones.** Four colours, in the code's numbers: 0 wind (green), 1 earth (yellow), 2 fire (red), 3 water (blue). The row holds six. A stone is taken with attack within 2.5 of it (state 11), or by itself within the same distance with the Backscratcher; with six in the row it stays where it lies.
New ones come in **at the front**.

**Loading** (`gathers()`). While magic is held stones go from the front of the row into the spell:

| stone | on tick | with the Magic Necklace |
|---|---|---|
| 1st | 1 (the press) | 1 |
| 2nd | 35 | 15 |
| 3rd | 74 | 29 |
| 4th | 118 | 43 |

At most as many as the save slot's +0x26 allows: 2 at first, 3 and 4 after two of the bosses (`boss.c`). If she goes on holding for 299 ticks after the last one, the stones fall to the ground and there is no spell.
She can run, jump and fight while loading. A hit does not break it.

**Casting** (`spell_goes()`). The spell leaves when the button is let go, but not before the last stone has been loaded for 30 ticks (3 for a single stone). For up to 13 ticks after it nothing can be loaded.
Hammerball, Fire Wall and Tornado start from Elise, the others from the fairy; they go the way Elise faces, or to the locked target.

**Which spell:** the colour of the first stone loaded, and one step for each further stone of that colour. The other stones are its **mix**. Order among them does not matter.

| step | wind | earth | fire | water |
|---|---|---|---|---|
| 1 | Thunderball | Hammerball | Fire Ball | Aqua Splash |
| 2 | Blitz | Super Armor | Clusterbomb | Icicle Edge |
| 3 | Tornado | Meteor Impact | Fire Wall | Heal |
| 4 | spirit of wind (Sylphie) | of earth (Golem) | of fire (Salamander) | of water (Aqua) |

**Strength** (`by_blow()` in `hits.c`; again the wrong name): each hit does **base × size + magic / 2 − M/4**, where M is the enemy's magic defense and "size" the spell's factor from the mix (1 without). Then / 2 against the same element, × 2 against the opposite,
and up to a fifth more at random as for the sword. The least before the element is 0, or as given; a hit does at least 1.

| spell | base | how it hits |
|---|---|---|
| Thunderball | 90 | a ball, 0.5 a tick, 256 ticks |
| Hammerball | 10 | circles her at 4, meets the same enemy again every 15 ticks; gone after 5 hits or 6000 ticks |
| Fire Ball | 100 | a ball, 1 a tick, 256 ticks |
| Aqua Splash | 80 | homes in on the target, or the nearest enemy; at most 0.3 a tick, 150 ticks |
| Blitz | 150 | three rays drawn, one that strikes: once, what stands on a line 30 long |
| Clusterbomb | 100, its burst 50 | 0.2 a tick; at a hit or after 60 ticks it bursts (radius 8, up to 5 others) |
| Icicle Edge | 200 | 0.5 a tick; holds small enemies still for 200 ticks |
| Tornado | 40 (least 2) | radius 10, from tick 60 to 300; the same enemy every 30 ticks: 8 times. Draws small ones in |
| Meteor Impact | 300 (least 50) | falls from 20 above the target; radius 8 where it lands |
| Fire Wall | 90 (least 5) | radius 4, up to 12 high, for 90 ticks; the same enemy every 10 ticks: up to 8 times |

Tornado and Fire Wall count each hit alone, so a whole Fire Wall is the strongest of these. Without a target Meteor Impact, Fire Wall and Tornado come up or down 15 ahead in the camera's direction.

**The mix**, by the number n of stones of that colour:

| | wind: more of them | earth: lasts, goes through | fire: stronger | water: numbs |
|---|---|---|---|---|
| Thunderball, Fire Ball, Clusterbomb | 2n + 1, size 0.8 | goes on after 2n hits (Clusterbomb: n bursts in all, and 20n ticks longer) | size 1.5n + 1 | paralysis 150 ticks (Thunderball 300); with 2 also poison, 150 (300); with 3 poison 300 (600) |
| Hammerball | n + 1, size 0.8 | nothing | size 2n + 1 | paralysis 150; with 2 poison 150; with 3 poison 900 |
| Aqua Splash | 2n + 1, size 0.8 | goes on after n hits | size 0.5n + 1 | |
| Blitz | | 60 long | size 1.5n + 1 | paralysis 150; with 2 poison 150 |
| Icicle Edge | 2n + 1, size 0.8 | goes on after 2n hits | size 0.5n + 1 | |
| Tornado | | 1.2 times as long | size 2.5 | poison 150 |
| Meteor Impact | three, size 0.5 | | size 1.5 | paralysis 300 |
| Fire Wall | three, size 0.8 | twice as long | | paralysis 150 |

Where both wind and fire are in it, fire's size counts. A colour is never mix to itself. Paralysis does not take on large enemies; small ones it also stuns, for longer than the ticks given here ([combat.md](combat.md#what-a-hit-on-an-actor-does)). (`shot_spawn()`, `0x441450`, `shotspawn.c`. A quirk: the count of "goes on after" is not cleared for a new shot; a record that was used before
can still hold one: [engine-quirks.md](../findings/engine-quirks.md) 27.)

**Super Armor:** 1800 ticks (30 seconds). Damage to her / 2, no knockdown while she lives. Fire: the sword × 1.2, × 2. Wind: faster by 0.03, 0.06. Water: damage / 3, / 4.

**Heal:** + 50 health; + 80 with a fire stone. A wind stone: also 3 every 120 ticks, 15 times (45 in 30 seconds). An earth stone: ends paralysis and poison.

**The fairy's part** is mostly to look at: she keeps 1 beside Elise as the camera sees it, 3 above the ground (at most 5 below Elise), moving a tenth of the way each tick. Nothing can hit her. In fishing she is the bait *(as it looks; the float's place is hers)*.

### The spirits

Four stones of one colour call a spirit (`lasting_start()`, `0x46fb50`): one of ten records of 988 bytes behind hers. It appears 12 ahead, stays 960 ticks (16 seconds) and casts by itself, each time step 1, 2 or 3 of its colour at random, with her magic value, at the locked
target or the one the lock would choose. So Golem may give her Super Armor and Aqua may heal her.

| spirit | moves (`helperfly.c`) | casts |
|---|---|---|
| Sylphie | `helper_0()` circles before her | every 120 ticks |
| Golem | `helper_1()` keeps close, 3 to the side | every 180 ticks |
| Salamander | `helper_2()` darts from point to point | after each flight |
| Aqua | `helper_3()` floats beside her, swaying | every 180 ticks |

| offset | type | meaning |
|---|---|---|
| +0x0 | int | which (0 .. 3 as the colours), −1: free |
| +0x4, +0x10 | 3 floats each | place, speed |
| +0x1c | 3 floats | the point it makes for |
| +0x28 | float | the way it faces |
| +0x2c, +0x30 | floats | an angle and the one it turns to |
| +0x38 | float | step of its next spell, 0 .. 2 |
| +0x3c, +0x40 | floats | fading in and out (first and last 60 ticks) |
| +0x44 | int | its number |
| +0x4c, +0x50, +0x54 | ints | ticks in all, ticks in its state, state (0 arrives, 1 moves, 2 casts) |
| +0x58 .. +0x6c | | two animation clips and the blend between them |

In the last boss' map (kind 38) a spirit instead flies to the middle and strikes the boss' light after 120 ticks.

## Being hurt

A shot meets her if she is not safe (`0x9c48f4c`), lives, and the map is not being cleared. Then (`her()`, `her_harm()` in `hits.c`):

1. Harm = S × attack / 2 − defense / 4 for bodies and blows; S × magic / 2 − M-defense / 4 for shots of an element. Attack and magic are the enemy kind's; S is the place's: 1, then 1.25, 1.5, 2 and 2.5 for the map kinds 10, 18, 26, 34 and up; in the survival dungeon 1.3 + 0.063 × floor (`actor_hp_scale()`; it also scales enemies' health). A few shots are halved, doubled or tripled.
2. Each worn shield or charm of the element / 2, once (blows go by the enemy's element, shots by their own).
3. With any defense above the bare one, 1 blow in 20 counts as 0.
4. Super Armor / 2, / 3 or / 4.
5. At least 1, and the random part as above. So "0" becomes 1 or 2.

**Then** she is safe for 30 ticks, but these only start to count when she no longer lies (`0x9c48e28`): 30 ticks as a rule, 50 or 80 for some heavy blows. Some kinds only trip her: 20 lying + 10 safe. Three shots leave her safe for 120.
A hit in armor takes only the 30. A dodge or a charged blow **sets** the safe time, to 5 or 8, even if more was left.

**Thrown:** 0.3 a tick along the shot's way (0.5 from the great bosses' heavy blows, 0.06 from one kind) and 0.4 up, which lifts her 1.8. She has no control until she stands up. The view is freed and the target kept.

| state | begins | effect | ends |
|---|---|---|---|
| paralysis `0x9c48f54` | certain shots, 300 ticks | half steps over the ground | by itself, or Heal with earth. The Antivenom prevents it |
| held fast `0x9c48f58` | the web, 500 ticks | no step, jump or attack | 1 a tick, and 5 for each tick with a new press of any button |
| poison `0x9c48f50` | never, as far as known | a tenth of full health, 1 to 20, every 60 ticks | by itself, or Heal with earth |

**Healing.** Food picked up: 10, 30, 50 or 100 (Walnut Bread, Egg Toast, Roast Chicken, Ham Sandwich; the amounts are in `item.txt`). Food bought is eaten at once. Heal and the Darkness Crystal, above. Ferromin, below.
Full health (`slot_reset_437690()`, `0x437690`): when a save is loaded, on the world map, after her death, after a boss' closing scene. At a fifth of full health or less her heart beats, every 32 ticks.

## Death

`player_hurt()` (`0x46f950`) at 0 or less: if a **Soul Pendant** is worn and not used, health is full again. The pendant is then spent and cannot be taken off until the world map is reached.

Otherwise the counter `0x9b273e8` starts (`fallen()` in `fieldstep.c`): she lies in state 1, the field goes on, but shots no longer meet anything. After 120 ticks the attack button closes the picture. Then, in the story, she stands in the town (in the
hidden maps, kinds 42 to 48: in the first of them); in practice (`0x9b272b0`) the world map follows. She has full health, and nothing is taken from her: money, items and flags stay as they were.

## Growth

There is no experience. Attack 24, Defense 13, Magic 5 and M-Defense 10 are written into the save slot by every `slot_reset_437690()` and never raised. What grows:

| what | how |
|---|---|
| **full health** (slot +0xc), 30 at first, at most 999 | Ferromin + 10, G + 12, FX + 14, R + 16, S + 18, L + 20, Omega + 25, on buying or finding it; health rises by as much. The priest takes 0 to 10 of it for a hint ([ui.md](ui.md#the-church-scene-11)) |
| stones a spell (slot +0x26) | 2, 3, 4 with the story |
| places for equipment (slot +0x24) | 2, 3, 4, 5 with the story |
| the four values | equipment only |

### Equipment

`equip_update_46e070()` (`0x46e070`) reads the five places (slot +0x3634) whenever the pause menu closes and in `slot_reset_437690()`. How many of a type can be worn at once is in `item.txt`: 2 gauntlets, staffs, shields, shoes; 3 charms; 1 of anything else, crystals among them.

| offset | address | set by | acts |
|---|---|---|---|
| +0x374 | `0x9c48efc` | Speedboots | + 0.1 to the speed limit |
| +0x378 | 0x9c48f00 | Winged Boots | dodge in the air |
| +0x37c | 0x9c48f04 | Mermaid Shoes | water does not slow her |
| +0x380 | 0x9c48f08 | Eskimo Shoes | snow does not make her slide |
| +0x384 | 0x9c48f0c | Backscratcher | takes what lies within 2.5 by itself |
| +0x388 | `0x9c48f10` | Cat Statue | money flies to her after 60 ticks |
| +0x38c | 0x9c48f14 | Magic Necklace | loads a stone every 15 ticks |
| +0x390 | `0x9c48f18` | Antivenom | no paralysis |
| +0x391 | `0x9c48f19` | Poison Crystal | [the sword](#the-sword) |
| +0x392 | `0x9c48f1a` | Paralysis Crystal | |
| +0x393 | `0x9c48f1b` | Fire Crystal | |
| +0x394 | `0x9c48f1c` | Water Crystal | |
| +0x395 | `0x9c48f1d` | Earth Crystal | |
| +0x396 | `0x9c48f1e` | Air Crystal | strikes as wind; five links |
| +0x397 | `0x9c48f1f` | Void Crystal | |
| +0x398 | `0x9c48f20` | Darkness Crystal | also − 10 Defense and M-Defense |
| +0x399 | `0x9c48f21` | a fishing rod, 1 .. 4 | |
| +0x39a | `0x9c48f22` | Flame, Water, Earth, Wind Emblem (4 bytes) | every other stone from an enemy is of that colour |
| +0x39e | `0x9c48f26` | Food Emblem | a second chance (1 in 30) for the place's best drop, and one step better |
| +0x39f | `0x9c48f27` | Coin Emblem | twice the coins |
| +0x3a0 | `0x9c48f28` | Salamander, Pearl, Amber, Jade Shield (4 bytes) | blows of fire, water, earth, wind / 2 |
| +0x3a4 | `0x9c48f2c` | Blazing, Shell, Sand, Wing Charm (4 bytes) | shots of fire, water, earth, wind / 2 |
| +0x3a8 | 0x9c48f30 | Strongarm 15, Superarm Band 30; else 5 | critical blows in 100 |
| +0x3ac | `0x9c48f34` | Attack | 24 + gauntlets (+ 20 .. 70 each) |
| +0x3b0 | `0x9c48f38` | Defense | 13 + shields (+ 15 .. 65) |
| +0x3b4 | `0x9c48f3c` | Magic | 5 + staffs (+ 20 .. 70) |
| +0x3b8 | `0x9c48f40` | M-Defense | 10 + charms (+ 15 .. 65) |

## Fishing

With a rod, state 12 throws the line (`line_thrown()`, `0x46f060`). It settles after 65 to 125 ticks; unless the float is in water, with water all round it at a distance of 4 too, she stops. The water calls up to five fish by the place's list in `fish.txt`; which list, a picture of the map tells ([../formats/tables.md](../formats/tables.md#fishtxt-fish-and-where-they-bite)).

- **Bite** (14): when the fish lets go of the float, attack must come within a time of the fish's own (`fish.txt`, mostly 10 to 40 ticks): 15. Too early, or up to 30 ticks too late: 17. When nothing pulls: the line comes in (from tick 35).
- **Reeling** (15): a mark `0x9c48d50` runs from 0 to 100 and back, up to three rounds, each with its own speed. First press: the strength h. Second press, while it comes back near 0: the aim. The fish has 100 `0x9c48d80`. A round takes 80 × (1 − cos(π h / 200)), 100 for a press past 99,
  times how near the aim was within half the fish's zone `0x9c48d68`. At the zone's edge and outside it the fish is gone (18). Who answers a bite with fewer than 10 ticks left has a slower mark in all rounds (× 0.8 to 0.98).
- At 0 it is caught: size at random from the fish's least up to one tenth under its most; the slot keeps the record and the count.
- The rods: the second slows the mark to 0.9, the third to 0.8 for the two smaller sizes, the fourth to 0.8 for the two larger. The third keeps the largest size away, the fourth the two smaller.

She is safe while fishing (from state 13 on, 5 ticks set anew each tick).

## Not known

- What would poison her: `0x9c48f50` is only cleared and counted down.
- Why `0x9c48f48` is kept: written, never read.
- Who was meant to read `stepspeed:` and `steptime:`.
