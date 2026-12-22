# Shots, hits, damage, effects

What flies, strikes and burns in the field: the 512 **shots** (every blow, spell and enemy attack is one), what they meet, what it costs, what a hit sets off, and the 4096 **effects** as game
objects. Her own moves, spells and equipment are in [heroine.md](heroine.md), what enemies decide in [actors.md](actors.md), how all of it is drawn in [rendering.md](rendering.md).

**Units and words.** As in [heroine.md](heroine.md): ticks (60 a second), units a tick, radians; a division ends in a whole number, rounded towards 0. "Kind n" of a shot, an actor or an effect are three
different lists. **Element numbers** here are 0 fire, 1 water, 2 wind, 3 earth, 4 none; the stones' colours have other numbers (0 wind, 1 earth, 2 fire, 3 water).

**Names.** What the code does is certain. Names of fields and of shots are ours. Enemies are named by their picture's or model's file, or by what the game calls them.

## The short answers

| question | answer |
|---|---|
| What is a blow? | a shot like any other, which its kind puts before its owner on every tick |
| How often can one shot hurt the same enemy? | once, until it takes a new number; some kinds do that every few ticks |
| ... and her? | whenever she is not safe; a hit makes her safe |
| Can enemies hurt each other? | only by the few shots of side 2: explosions, the joined hands' beam |
| What does her sword do? | (attack or attack / 2) − D / 4, then factors, then up to a fifth more: [Her sword](#her-sword) |
| Her spells? | base × size + magic / 2 − M / 4, × 2 or / 2 by the element: [Her spells](#her-spells) |
| An enemy's blow? | S × attack / 2 − defense / 4 ... : [What she loses](#what-she-loses) |
| Is there a combo counter? | no. Only a bit that says "the last blow met something" (`0x9c48c00`, bit 1), which lets the next one follow |

## Where the code is

| file | function | what |
|---|---|---|
| `shotspawn.c` | `shot_spawn()` (`0x441450`) | her shots are born: blows and spells |
| `shots.c` | `shots_spawn()` (`0x4426c0`) | an actor's |
| `herstep.c` | `shot_thrown()` (`0x442580`) | the boulder |
| `shottick.c` | `shots_tick()` (`0x43b020`) | a tick of all: moved, tried, stopped by walls, ended |
| `hits.c` | `shot_hits()` (`0x438480`) | one trial: whom does this shot meet at this place, and what follows |
| `fieldhp.c` | `actor_hurt()` (`0x42a210`), `player_hurt()` (`0x46f950`) | the health; death and what falls out |
| `effects.c`, `effecttick.c` | `effect_spawn()` (`0x443b50`), `effects_tick()` (`0x40d2e0`) | effects |

In a tick of the free field (`field_step()`) she moves first, then the actors, then the shots, so a shot is moved and tried in the very tick it was made; its clock is then 1. While a menu or an event
lies over the field, shots stand still and effects go on.

## The shot

512 records of 276 bytes from `0x9cb0008`. `records_reset()` (`0x40d250`) frees all at a map's start. "Hers" is `shot_spawn()`, "actors'" is `shots_spawn()`, "tick" is `shots_tick()`.

| offset | type | meaning | written by |
|---|---|---|---|
| +0x0 | int | **kind**; 0: the record is free | all three; tick (0 at its end) |
| +0x4 | int | **side**: 0 hers, 1 an enemy's, 2 meets both | hers 0; actors' the caller's third argument; boulder 1 |
| +0x8 | int | the record's own number | `records_reset()` |
| +0xc | int | who of hers casts: −1 she herself, 0 .. 9 a spirit | hers; others −1 |
| +0x10 | address | her record (`0x9c48b88`), also for a spirit's shot | hers only |
| +0x14 | address | the **owner**, an actor; 0: none | actors'; boulder 0; hers leaves it |
| +0x18 | 64 bytes | the ground under it (`ground_hit`), height at +0x24 | tick, boulder only |
| +0x58 | 3 floats | **place** | all; tick |
| +0x64 | 3 floats | **velocity**, units a tick | all; tick |
| +0x70 | 3 floats | by kind: what to add to her place when it homes; the place it strikes (70); wobble of the drawn rays (19, 43) | hers (19), actors' (40, 42, 43, 54, 70) |
| +0x7c | 3 floats | the point a ray goes to (50) | actors' |
| +0x88, +0x8c, +0x90 | floats | pitch, **yaw**, roll | all; tick |
| +0x94 | int | **its clock**: ticks since it was made; below 0 it waits | all; tick |
| +0x98 | int | **stage**: has landed, how many it met, which of a set; by kind | all; tick; `her_tick()` ends the glue with 2 |
| +0x9c | int | which of the eight rays (50), else −1 | all |
| +0xa4 | float | **radius** of the trial | all; nearly every kind sets it anew in its tick |
| +0xac | int | which arm of the Electrojelly (43) | actors' |
| +0xb0 | float | factor on a spell's base damage ("size" in heroine.md) | all (1), spells |
| +0xb4 | float | factor on how long it lasts | hers; actors' only 35 (5) |
| +0xb8 | byte | **paralysis** it gives, in 150 ticks | hers |
| +0xb9 | byte | **poison** it gives, in 150 ticks | hers |
| +0xba | byte | how many more it goes on through | hers, some spells only |
| +0xbc | 16 floats | a matrix: its tumbling, or the owner's | all; tick (boulder) |
| +0xfc | float | **size**, drawn and for some kinds the radius | all; tick |
| +0x104 | int | set to 0 at birth, no reader found | all |
| +0x10c | int | its **number**, from the counter `0x9dbe5e8` (`shot_serial()`, `0x441440`); who was met remembers it | all; tick |

+0xa0, +0xa8, +0x100, +0x108 and +0x110 are not touched by any of these.

**What birth leaves alone** (quirks: the new shot has what the record's last one left there). Hers: owner, +0x70, +0xba. Actors': +0x10, +0x70, +0x7c, +0xac, +0xb4, +0xb8, +0xb9. So kind 59 homes on a point beside her that an earlier
shot chose, and a side-2 shot in a record where a numbing spell was numbs whom it meets.

**No room.** `shots_spawn()` writes the pattern's number to the debug text and gives up; `0x527650` holds the last record used, −1 if none was free (the wyvern's mind reads it). The others give up without a word.
A kind that neither spawner knows takes *every* free record, each with that kind.

## How a shot is born

**Hers:** `shot_spawn(who, kind, from)`. `from` is −1 for herself, 0 .. 9 for a spirit. It starts at the fairy, 0.5 lower (or at the spirit), standing still; the kind's own function (`ball()`, `meteor()`, `circling()` ...) then sets the place, the way and
what the mix changes, and returns how many there are to be.

**An actor's:** `shots_spawn(actor, kind, side)`. It starts at the actor's place, owner and matrix filled in, size 1, radius 0, clock 0; `shot_setup()` does the rest and returns the count: 1, but 6 for kind 43 and 8 for 50 and 54. The minds often lend the actor
another place and yaw for the call, so that the shot comes from a hand or a mouth.

**The boulder:** `shot_thrown(38, x, y, z, yaw)`; the script of map kind 11 (not ported yet) sends one about every 220 ticks from one of its places. This function makes one shot for kind 38 only: any other kind fills every free record.

**To add a kind**

1. A free number: 6, 7, 64, or from 75 on. `step()` knows all others.
2. A case in `shot_setup()` (or `shaped()` for hers) that returns the count. It must set the place if not the actor's own, velocity, yaw, size, and each of the fields listed above as left alone that the kind reads.
3. A case in `step()` of `shottick.c`: set the radius, call `shot_hits()` on the ticks when it is to hurt, end it at a clock with `ends()`, return `WALLS` if walls stop it, `FREE` if not. **Without a case it is never tried and never ends** by itself, but walls stop it.
   For more than one hit on the same enemy give it a new number (`new_id()`).
4. Whether it hurts by magic or as a blow: against her a case with its element in `her_harm()`; against actors a base and an element in `by_blow()` and its number in the list in `actor_met()`. If in neither list, it counts as a blow.
5. If heavy: how she is thrown, `thrown()`. If the Void Crystal is to put it out: `struck_down()` in `hertick.c`.
6. A picture: [rendering.md](rendering.md). Without one it is unseen, but works.

## A tick of a shot

`shots_tick()`, for each used record in order: place += velocity; clock + 1; then `step()` by kind (the tables below). After that, unless the kind goes through walls, a ray from its place along its velocity: if it crosses a surface of kind 0 or 1
within the next step, the shot ends. A shot that stands still has no such way to go. Two exceptions:

- **her sword** (2, 3, 4, 22): the ray runs from 0.6 behind the blow's middle to 0.4 ahead of it, and there are sparks and a sound;
- **kind 14** goes on, but its clock is set to 112 as long as the wall is before it: it is gone 8 ticks after passing it.

"Tried" means a call of `shot_hits()` at the present place. "Up to 5" means as often as somebody new is met, five at most: **one trial meets one actor, her, or one thing**. The bracket gives the ticks of its clock on which it is tried.

### Hers

Numbers of damage and the stones' mixes are in [heroine.md](heroine.md#magic). R: radius.

| kind | what | R | tried | place, speed | goes | ends |
|---|---|---|---|---|---|---|
| 2, 3 | first, second blow | 3 (critical 4.5) | 4 .. 8, up to 5 | 2 ahead, 2 up | | wall; 20; when she is knocked down |
| 4 | third blow, blow in the air | 2.8 (4.5) | 7, 8, up to 5 | same | | same |
| 22 | as 4 | | | | | never made |
| 25 | Earth Crystal's blow | 3 | 1 .. 4, up to 5 | same | | wall; 6; knocked down |
| 62 | charged, Fire | 1 | every | 3 ahead, 1.5 up | | 25, or her state ends |
| 63 | charged, Water | its size: 0.6 up to 1, from 16 on shrinking | 1 .. 19 | 4 round her, 2 up, 0.42 radians a tick | | 20, or her state ends |
| 65 | charged, Earth | 4 | 1 .. 9, 5 trials a tick, new number every 2nd tick | 3 ahead | | 10; knocked down |
| 66, 67, 68 | charged, Paralysis, Poison, Void | 3 | 7, 8, up to 5 | 2.5 ahead, 2 up | | 20, or her state ends |
| 69 | charged, Darkness | 2 | 8 only, once | same | | same |
| 27 | the fishing float in flight | 2 | every | on the float, 1 up | | at its first hit; when the throw ends |
| 44 | the light of the last battle | 3 | every | 0.7 | wall | first hit; 120 |
| 1 | Fire Ball | 3 | every | 1 | wall | when it may go on no more; 256 |
| 12 | Thunderball | 1 | every | 0.5 | wall | same |
| 11 | Icicle Edge | 1 | every | 0.5 | wall | same |
| 5 | Aqua Splash | 0.5 | from 17 | thrown at 0.4, then homes, at most 0.3 | wall | same; 150. New number every 30 ticks |
| 18 | Clusterbomb | 1; the burst 8 | every; 5 for the burst | 0.2 | through | at a hit or on 60 (+ 20 for each earth stone) it bursts. New number every 8 ticks |
| 19 | Blitz | 1 | 5 .. 14, at 20 points of its line | from the caster, points 1.5 apart (earth: 3) | wall | 48. Only the first of its three rays is tried |
| 8 | Hammerball | 3 | every, up to 5 | 4 round her, 0.1 radians a tick | (stands) | 5 hits; 6000. New number every 15 ticks |
| 23 | Meteor Impact | 3 × size; landing 8 × size | every; landing up to 30 | falls at 0.3 | through | 9 ticks after landing; 200 |
| 24 | Tornado | 10 | 64 .. 299, every 5th | stands | through | drawn to 1200. New number every 30 ticks. Earth: 359 |
| 35 | Fire Wall | 4 × size | 11 .. 89, every 3rd, at 2 to 5 heights 3 apart | stands | through | 136. New number every 10 ticks. Earth: 179 and 272 |

- "May go on" is +0xba. Fire Ball, Thunderball, Icicle Edge and Aqua Splash lose one of it at each hit; without any they end. (It is not cleared at birth: a quirk noted in heroine.md.)
- Homing of Aqua Splash: rises for 16 ticks, then up to clock 99 each tick velocity += 0.01 × the way to the target, × 0.92. The target is the locked actor, else the nearest live one at any distance.
- Tornado also pulls: from 61 to 249 every small actor within 30 gets 0.02 a tick towards it.

### The enemies'

"By" is the actor's kind; the names are in [the table](#the-actors-numbers). "Element" is the one her charm halves and means magic against M-Defense; "blow" means attack against Defense. She is met within R + 2: [below](#whom-a-shot-meets).

| kind | what | by | element | R | tried | place, speed | walls | ends |
|---|---|---|---|---|---|---|---|---|
| 9 | its own body | 55 | blow, paralyses | 0.1 × its size − 0.3 | every | on it | | when the actor is not alive |
| 13 | slash | 3, 38, 85, 66, 81 | blow | 0.5 | 5 .. 8 | 2 ahead, 2 up | | 30 |
| 15, 51, 52, 53 | same; 53 never made | 15: 2; 51, 52: 66 | blow | 0.5 | 5 .. 8 | same | | 30 |
| 16 | body thrown forward | 1, 13, 20, 28, 40 (slimes), 16, 17, 79, 41 .. 43, 21, 87 .. 89, 50, 52, 54 | blow | 0.6 × its size (52: 0) | 1 .. 19 | same | | 30 |
| 32 | same, whirling: **twice the harm** | 16, 17, 79 | blow | same | 1 .. 19 | same | | 30 |
| 26 | sting | 18, 53 | blow, paralyses | −1.5 | 1 .. 29 | same | | 30 |
| 17 | heavy blow or blast | bosses, bombs | blow | [below](#heavy-blows) | | | | |
| 21 | charge | 15 | blow | 5 | 1 | 2 ahead, 2 up | | 1 |
| 34 | the lord's body: attack / 4 | 29 | blow | 3 | 1 | 1 ahead, 1 up | | 1 |
| 39 | thrust | 36, 78 | blow | 0.5 | 5 .. 15 | 0.5 | through | 30 |
| 41 | flying cut, three in a fan | 36, 78 | blow | 0.5 | 5 .. 299 | 0.3 | through | 300 |
| 56 | sphere | 64 | blow | 2 | every | 0.5 | stop | 300 |
| 57 | ball | 63 | wind | 3 | every | 0.5 | stop | 300 |
| 1 | fire ball | 44, 76, 77, 56 (Elma, in a scene); 29 | fire | 0; 29: 3 | every | 0.4, sinking 0.08; 29: at her, 1 | stop | at a hit; 256 |
| 10 | ray | 4, 86 | fire | 1 | 45 .. 59, 20 points 2 apart | from a joint, its head *(as it looks)*; sinks 0.3 a point. 86: from its place, 0.1 | stop | 75 |
| 14 | gust, growing 0.05 a tick | 0, 39, 45, 74, 75 | wind | 0.1 × size | every | 0.3, sinking 0.06 | clock to 112 | 120 |
| 20 | spores, a cloud | 14, 15, 16, 17, 79 | fire | 0.1 × size | 1 .. 71 | 0.05 to 0.1 | stop | 80 |
| 28 | quake | 29, 47, 90, 93, 62 | earth | 10 | every | on the actor | | 10 |
| 29 | foul breath | 27, 29 | wind; 29's paralyses | 0.1 × size | 1 .. 247 | 0.1 to 0.2 | stop | 256 |
| 30 | bubble, bounces | 29, 51 | water | 0.2 × size | 1 .. 151 | 0.1 to 0.9 (51: a tenth of it) | stop | 160 |
| 36 | fire bubble, bounces | 34 | fire | same | same | 0.1 to 0.9 | stop | 160 |
| 37 | lava, lies where it lands | 34 | fire | 0.2 × size | 1 .. 151 | thrown up, falls 0.02 a tick² | stop | 120 after landing; 160 |
| 31 | glue | 29 | no harm: [holds her](#states) | half its size, up to 5 | once it lies | 0.5, falls 0.01 a tick² | through | when she is free again |
| 33 | spit | 22 .. 25, 80 | earth | 0.05 | every | 0.3, falls 0.003 a tick² | stop | 300 |
| 35 | fire wall, as her spell | 63, 64 | fire | 4 | 11 .. 449, every 3rd | 8 ahead, stands | through | 680 |
| 38 | boulder | none | blow | 1.5 × size (1.5 to 2) | every | rolls at 0.36, bounces off walls | | at the hall's end, or 10 below her |
| 40 | fire ball, homes | 46 | fire | 0 | every | [below](#homing) | stop | at a hit; 256 |
| 42 | bubble, homes | 35 | water | 0 | every | below | stop | same |
| 54 | eight lights, home | 62 | water | 0 | every | below | stop | same; near the floor |
| 43 | ray of an arm, 3 drawn, 1 tried | 35 | wind | 1 | 5 .. 179, 20 points 2.5 apart | from the arm, sideways; sinks 0.3 a point | stop | 205, or when the arm is struck |
| 45, 46, 72 | thunder ball; 45, 46 never made | 47, 90, 93 | wind | 72: only the burst, 6 | when it meets the ground, up to 30 | 0.8 (aimed ones 0.8 to 1.5) | stop | at the ground; 256 |
| 47, 48 | breath | 47, 90, 93 | wind | 0.1 × size | 1 .. 247 | 0.5 to 0.67, 48: half | stop | 256 |
| 49 | red sphere: **three times the harm** | 69 .. 71; 63, 64 | blow | 3 × size: 1.2; 63, 64: 2.1 | every | 0.8, sinking to 0 | stop | 256 |
| 50 | net of eight rays | 69 | fire | −0.5 | 90 .. 119, 20 points | from eight joints of its model to eight places in a row across her; each starts 4 ticks after the last | through | 150 |
| 55 | red bottle | 62 | water, side 2 | 16 | at landing, once | 0.4, falls | through | bursts where it lands |
| 58 | ice from above | 66 | water | 0.5; landing 3 | every | from 20 above her, up to 2.5 aside, 0.3 a tick | through | at a hit; at the ground; 120 |
| 59 | runs and leaves 60 behind on every tick | 66 | fire | (not tried) | | 0.6, bends to her from 31 to 119 | through | 256 |
| 60 | flame on the ground | (59) | fire | 0.1 | 8 .. 99 | stands | | 120 |
| 61 | lightning ball | 66 | wind | 0 | every | 0.3 | stop | 300 |
| 70 | lightning on a place | 84 | wind | 2 | 60 .. 64 | stands | | 110 |
| 71 | ice spear | 83, 47, 90, 93 | water | 0.5 | from 33 | stands 30 ticks, then + 0.05 a tick | stop | 200 |
| 73, 74 | long flame, turning | 62 | fire | 0.1 | see below | 40 points 1.5 apart; from 101 on it turns 0.01, (74) 0.02 the other way | (stands) | 440 |

- A shot that does not say "at a hit" flies on through her; she is safe for a while, which is what keeps it from hitting again.
- 73, 74: the point i lies from clock 2i + 4 to 2i + 200 where it hurts: the flame runs out, and dies from the root.
- The glue (31, "web" in `shottick.c`): she is held if she comes within its radius + 2 while no more than 0.1 above it: a jump clears it. It waits as long as it takes.
- 57 and 61 differ only in what `shot_setup()` gives them; 39 and 41 have the same code but for the clock.

<a id="heavy-blows"></a>**Heavy blows (17)** are made by the owner's kind:

| owner | R | tried | place | ends |
|---|---|---|---|---|
| 5, 6 (Golem's fists), 4 (its jump), 46 (its stamp), 41 .. 43, 46, 83, 84, 96 (as they burst), 47, 90, 93 (head) | 7 | every, up to 5 | where it was made | 20 |
| 19 | 3 | same | same | 5 |
| 34 (claws) | 2 | same; a new shot on each of 15 (or 5) ticks | at the claw | 1 |
| 29 | 5, in its longer strikes 6 (from its clock 56) and 8 (100) | every | 4 ahead, 1 up | 10 |
| 63, 64 | 4 | every, up to 5 | goes with the hand | 30 |

<a id="homing"></a>**Homing** (`homing()`, `after_her()`): from clock 31 the velocity is bent to a point near her (chosen at birth: up to 1.5 aside, 1 to 2 up) by about 0.005 × the way and slowed, × 0.95 a tick: 40 up to 119 and never faster than 0.25; 42 up to 199, its pull growing from 0 over 100 ticks and × 0.98, 0.25;
54 up to 69 and between 0.3 and 0.6, towards 1 to 2 above height 0, ending at 0.15.

**Side 2.** Made so: the blasts of bombs on map kind 38 (`die_small()`), the Archdevil's quake (28), its bottle (55) and the joined hands' spheres (49).

## Whom a shot meets

`shot_hits()`, in this order; the first that is met ends the trial:

1. Nobody, once she has fallen (`0x9b273e8`) or the map is being cleared (`0x9b273ec`).
2. **Actors**, for sides 0 and 2, while she lives, in the order of their records.
3. **Her**, for sides 1 and 2, if her safe time `0x9c48f4c` is 0.
4. **Things** of the map, for sides 0 and 2, in the order of their records.

| side | hurts | who makes it |
|---|---|---|
| 0 | actors, things | she, the spirits |
| 1 | her | actors, the boulder |
| 2 | actors, things, her | [above](#heavy-blows) |

**An actor** is left out if it is not alive (+0x424 other than 1), asleep or too far (+0xaa4 above 0), hidden or out of play (+0xab4 or +0xab8 is 1), or if this shot's number is among the last ten that met it (+0xaec). There is no safe time for enemies: the number is
all that protects them. A shot of side 2 also spares kinds 62 and 65, and spares 63 and 64 unless its owner is a 96. So a bomb thrown up by the Archdevil can hurt its hands.

It is met when both hold (R the shot's radius; w, h the actor's half width and middle height, in [the table](#the-actors-numbers)):

- distance over the ground from the shot to the actor's middle < R + w;
- difference in height between the shot and its middle (h above its place) < R / 2 + h.

Three actors are more than one such cylinder:

| actor | parts, in the order tried |
|---|---|
| 34 Volcanic Crab | its body, then six points of its claws and legs at half w and h. **Armoured** against the sword: the six points, and the body unless the blow comes from within 54° of its front. Turned over (state 6, step 1) nothing is armoured |
| 35 Electrojelly | its body at its hanging middle, then its two arms at half size: armoured, met only while the cap is shut and the arm is not already down |
| 62 Archdevil | its body; armoured and hard unless its light has been struck (+0xa28) |

"Armoured" stops the sword only; "hard" stops magic only. So the crab's shell does nothing against spells, and the jelly's shut cap nothing against the sword (whose harm is small against its defense of 60); a spell that meets one of its arms harms it in full.

**She** is a cylinder of half width 2. She is met when the distance over the ground < R + 2, and her feet are less than R above the shot and less than R + 5 below it.

**A thing** (barrel, torch, tree ...: `0x9ce3728`) is met when the distance over the ground < R + its radius × its size, and the shot is above its foot and below its height × its size. Radius and height are in the table at `0x527108`, 36 bytes a kind (+0xc, +0x10).
Kinds 5, 6, 9 to 13, 18 and 19 (doors, lifts and the like) are never met.

## What a hit on an actor does

`actor_met()`, in its order:

1. The actor remembers the shot's number.
2. The harm is worked out: [her sword](#her-sword), [her spells](#her-spells), or the fishing float: 20 − D / 4, at least 0, with nothing at random.
3. **Hit stop:** the field stands still for some ticks (`0x9b27420`; only effects and the actors' pictures go on): 4 for the sword, 2 with the Air Crystal, 8 for a critical one, 8 for a spell; 2 for Hammerball and Fire Wall; none for Tornado, for Meteor Impact in the air, and where a spell bounces off.
4. **Stagger** (+0x430): 40 ticks after the sword, 300 after the Paralysis Crystal's charged blow, 30 after a spell; 300 after a spell that numbs once, 360 twice (60 × (4 + n)); the float gives none. While it lasts its mind stands still, and what it was about to do is forgotten.
   None if it is of a kind that does not stagger (N in the table), if it is steadfast just now (+0xad0), or if the blow struck armour.
5. **Thrown back,** under the same conditions: 0.7 a tick along the shot's way and 0.3 up. Third blow and blow in the air × 3 (2.1), Air Crystal / 2, Icicle Edge not at all, Tornado straight up, 0.12 a tick at first. Each tick × 0.82, so 3.9 units in all and 11.7 for those two, less where walls or
   she herself are in the way. Paralysed: a fifth.
6. Sparks and a sound. Then what is special to the kind, [below](#poise-and-bosses).
7. Paralysis and poison: [States](#states).
8. `actor_hurt()`: the number over it, its health bar for 30 ticks, its health, its end.

**A quirk of direction.** The way is the shot's velocity. Shots that stand still have none, and the code then takes +z of the world: enemies struck by a charged blow, Hammerball, Fire Wall or a landed Meteor Impact fly towards +z, wherever she stands.
A Clusterbomb's burst throws along the bomb's own way.

### Her sword

`by_spell()` (the names are swapped, [NAMES.md](NAMES.md)). It holds for every shot that is not in the spells' list: her blows, the last battle's light, and **shots of side 2**, whose harm to other enemies so follows *her* attack (but not her armor, critical blow or crystal). The steps, with the crystals and the critical
blow, are in [heroine.md](heroine.md#the-sword). In short, D the defense:

n = A − D / 4 (kinds 4, 22, 25, 62, 63, 66, 69) or A / 2 − D / 4 (all others); × Super Armor's fire; / 2 if the actor is hard from an earth stone; × 2 for each Dragon Buster against wyverns; × 3 critical; × or / the crystal's element; then the random part.

- **The random part** (`spread()`): below 1 it becomes 1. Then below 5: + 0 or 1. From 5 on: + 0 to n / 5 − 1, so 5 to 9 stay as they are.
- **0** if the actor guards (+0xad4) or the blow struck armour. Actor 12 has no random part and no least: the sword must bring more than 40 before the factors.
- **Guard.** The great mushrooms (22 .. 25, 80) guard while they stand and she is within 10; not while they spit or walk. The knights (36, 78) guard against any blow of the sword that comes from their front half. Spells pass the mushrooms' guard; the knights take no harm from spells at all.
- **Skeletons** (3, 38) that fall to a plain blow get up after 100 ticks with full health, as often as you like. They stay down after a spell, after poison, after the float, or if she wears the Fire, Water, Earth or Air Crystal.

### Her spells

`by_blow()`. n = base × size − (M / 4 − magic / 2), the bracket and the product each cut to a whole number first; not below the spell's least; / 2 against the same element (against actor 29 / 4), × 2 against the opposite one; / 2 if hard from an earth stone; then the random part. Bases, sizes
and the mix: [heroine.md](heroine.md#magic).

| shot | element | base | least |
|---|---|---|---|
| 1 Fire Ball | fire | 100 | 0 |
| 5 Aqua Splash | water | 80 | 0 |
| 8 Hammerball | earth | 10 | 0 |
| 11 Icicle Edge | water | 200 | 0 |
| 12 Thunderball | wind | 90 | 0 |
| 18 Clusterbomb | fire | 100, burst 50 | 0 |
| 19 Blitz | wind | 150 | 0 |
| 23 Meteor Impact | earth | 300 | 50 |
| 24 Tornado | wind | 40 | 2 |
| 35 Fire Wall | fire | 90 | 5 |

Opposites: fire and water, wind and earth. An actor's element is its kind's, unless it has taken another (+0xa88): Shadow Elise and the lord of the Rat Hole from the stones they eat, the Archdevil from the spirit that struck its light. An actor of no element takes the plain harm.
0 comes out only for what is hard to magic (36, 78, the shut jelly's body, the Archdevil in its shell) and for actor 12, which has no random part here either.

### Worked examples

| blow | sum | gives | seen in play |
|---|---|---|---|
| first blow, attack 24, on a slime (1: D 40) | 12 − 10 = 2 | 2 or 3 | 3, 2 |
| third blow on it | 24 − 10 = 14 | 14 or 15 | 15 |
| critical third blow on a crawler (2: D 10) | 24 − 2.5 → 21, × 3 = 63 | 63 .. 74 | |
| Thunderball, magic 5, on a floating eye (0: M 30, earth) | 90 − 5 = 85, × 2 = 170 | 170 .. 203 | 178 |
| same on the Golem (M 0, earth) | 90 + 2 = 92, × 2 = 184 | 184 .. 219 | 216 to 218 |
| green, then red, on the Golem | 90 × 2.5 = 225, + 2, × 2 = 454 | 454 .. 543 | 475 to 508 |
| Aqua Splash on the crab (M 250, fire) | 80 − 60 = 20, × 2 = 40 | 40 .. 47 | 45 |
| same, turned over | | 80 .. 94 | 80 |
| Meteor Impact on the wyvern (M 350, wind) | 300 − 85 = 215, × 2 = 430 | 430 .. 515 | 438 to 496 |

(Seen: [../game/mechanics.md](../game/mechanics.md), [../game/bosses.md](../game/bosses.md). The notes do not name the foe of the first two rows; D 40 is what fits all three blows.)

### States

| state | field | from | what it does |
|---|---|---|---|
| paralysis | +0xac4 | charged Paralysis blow 300; any hit of hers with the Paralysis Crystal 120, **spells too**; spells mixed with water 150 or 300 | its steps over the ground × 0.2. Not on large actors (L). A spell's numbing also staggers it, which is the greater part |
| poison | +0xac0 | charged Poison blow 600; any hit with the Poison Crystal 120; mixed spells 150 to 900 | on every 60th tick a tenth of its full health, 1 to 20. Works on large ones too |
| stuck | +0xac8 | Icicle Edge 200, on small ones | mind and picture stand still |
| hard | +0xae4 | Shadow Elise's own spell: 300, 600, 900 | harm / 2 |

- They are set, not added. The crystal's 120 are set even by a blow that was guarded; the mix's only if nothing was armoured or hard.
- "Any hit": the crystal is asked for each shot of side 0, whatever its kind.

**After a Tornado** a small actor that was thrown up keeps a mark (+0x434) which scales its upward and downward steps by 0.1. It is counted down only for the bosses' loose parts, so for a common enemy it seems to stay for good: it falls and jumps at a tenth from then on. *(Read from the
code; not looked for in play.)*

### Poise and bosses

Some actors gather blows in +0x438, which their mind lowers by 1 a tick (so not while they stagger):

| actor | each hit | above | then |
|---|---|---|---|
| 29, lord | 30, only while not steadfast; 29 ticks of stagger | 70: three quick ones | down for 120 ticks, then gets up in 39 with a quake (28); cannot be met all that time |
| 34, crab | 40, only for harm above 0 | 70: two quick ones | 60 ticks of stagger, thrown 1.8 along the blow and 0.8 up. Below −10 (a pit) it comes up turned over: all harm × 2 for 180 ticks |
| 47, 90, 93, wyvern in the air | 40 | 30: the first | comes down |

- **Electrojelly:** a hit on an arm, even for 0, puts it down after 30 ticks, for 600 or more. With both down the cap opens for 510 ticks. While it is shut a hit on the body harms by the sword only.
- **Archdevil (62):** can be harmed for 600 ticks after a spirit has struck its light (`light_hit()`, `0x471060`).

(The crab is pushed 1.8 × the blow's unit way in x; in z the original multiplies by the way's length where it should divide. For the sword the length is 1 and it does not show.)

### What a hit and a kill give

Nothing at all falls on map 0 (the town), on map kind 42 and in most of the lessons (`0x44b770`).

**A stone from a blow.** Shots 2, 3, 4 and 22 with harm above 0, or on an actor that guards: the kind's chance in 100 (the table), one stone of a random colour. Charged blows, the Earth Crystal's blow and spells shake out none.
The colour (`coin_kind()`, `0x4383c0`): 1 in 4 each; every other stone is of the colour of an emblem she wears; on map kind 31 half of the blue ones are yellow instead.

**A kill** (`actor_hurt()`), in this order:

1. **Coins:** the kind's amount, twice with the Coin Emblem, in pieces of 100, 50 and 10 (`number_digits()`, `0x4467c0`). It handles amounts up to 990: for 1000 no piece at all comes out. So actor 80 (500) gives *nothing* to who wears the Coin Emblem. On map kind 38 a stone falls instead.
2. **One thing:** the one the map's list gives this actor (+0xacc); else 1 in 30 (a second try with the Food Emblem) the place's food; else the first that comes up of six treasures:

| map kinds | food (with the emblem) | Thankful Statue | Golden Scales | Golden Pedestal | Unthankful Statue | Gold Candy | Hawk Statue |
|---|---|---|---|---|---|---|---|
| 2, 3, 4, 6, 7, 9 | Walnut Bread (Egg Toast) | 1 in 300 | 200 | 200 | 800 | 1000 | 2000 |
| 10 .. 14, 16 | same | 500 | 200 | 100 | 800 | 1000 | 2000 |
| 18 .. 22, 24 | Egg Toast (Roast Chicken) | 800 | 500 | 300 | 200 | 800 | 1000 |
| 26 .. 30, 32 | same | 1000 | 800 | 500 | 300 | 200 | 1000 |
| all others | up to 16 Walnut Bread; 23, 31 Egg Toast; 17, 25 and from 33 on Roast Chicken (Ham Sandwich) | 1000 | 1000 | 800 | 500 | 200 | 200 |

3. **The kind's own thing**, besides: skeletons Charred Lizard, mushrooms (16, 17) Water Shroom, bombs (41 .. 43, 96) Gunpowder, fish Shark Fin, jellyfish Jellystone, mouths (87 .. 89) Toothpicks, ghosts Broken Seal: 5 in 1000 (77: 10; 85: 3). Giant ones: 19 Slime Liver 300, 81 Charred Lizard 100, 82 Broken Seal 100, 15 Insect King Shell 300,
   30 Honey 100, 35 Jellystone 100. Horns: 48, 49 Wyvern Horn 50; 91, 92 Black Horn and 94, 95 Gold Horn always. A large actor's goes straight into the bag.

What lies about and how it is picked up: [maps.md](maps.md), [heroine.md](heroine.md). The actor's end itself (bombs burst, giants fall): [actors.md](actors.md).

## Things that are struck

`things()`, `thing_met()`. Kinds of the record's +0x88; +0x260 is what it can stand, −1: any amount. A first or second blow takes 1, a third blow 2, every other shot 5.

| kind | what *(by its model's file)* | stands | gives, once |
|---|---|---|---|
| 0, 2 | tree, a taller grass | −1 | earth stone at the first hit |
| 1 | grass | −1 | by its number: every third a wind stone, every third 10 coins. Only the sword's blows meet it |
| 3 | torch | 5 | fire stone when it goes out |
| 4 | barrel | 3 | water stone when it breaks; five barrels in the game hold food (list at `0x5274a4`), once until the list of found things is emptied |
| 7, 8 | chest | 1 | `chest_opened()`; only a blow of the sword or the fishing float opens it |
| 14 | candle stand | 3 | nothing |
| 21 | *(model not looked up)* | 1 | nothing; it is gone |
| 15, 16, 17, 20 | | −1 | nothing |

"A blow of the sword" here is 2, 3, 4, 22, 25: the charged blows do not open chests. The numbers of the hits a thing has met are kept as for actors. Only the first blow (2) counts as "met something" for the next link of the chain when it strikes a thing.

## What she loses

`her()`, `her_harm()`. S is the place's factor (`actor_hp_scale()`: 1, then 1.25, 1.5, 2, 2.5; [heroine.md](heroine.md#being-hurt)); it scales the enemies' health too.

1. **By an element** (the shot's, in [the table](#the-enemies)): S × magic / 2 − M-Defense / 4; then / 2 with the charm of that element.
   **By a blow**: S × attack / 2 − Defense / 4 (shot 34: S × attack / 4); shot 32 × 2; then / 2 with the shield of the *actor's* element; with a shield worn, 1 in 20 is 0. The attack and magic are the owner's kind's; the boulder uses the row of kind 37: attack 10.
2. Shot 49 × 3. From the Archdevil or its hands with +0xa90 at 1 (for 62: below half its health) × 1.5.
3. Super Armor / 2, with one water stone / 3, with two / 4.
4. The random part, as for the sword: at least 1.

| blow | at Defense 13, M-Defense 10 | gives | seen |
|---|---|---|---|
| slime's jump (1) | 15 / 2 − 3.25 | 4 or 5 | |
| crab's bubble, S 1.25, magic 20 | 12.5 − 2.5 = 10 | 10 or 11 | 10 |
| crab's claw at Defense 43, attack 30 | 18.75 − 10.75 = 8 | 8 | 8 |
| last form's red sphere, S 2.5, attack 10 | 12.5 − 3.25 → 9, × 3 = 27 | 27 .. 31 | 27 to 29 |
| joined hands' beam, S 2.5, attack 30 | 37.5 − 3.25 → 34, × 3 = 102 | 102 .. 121 | "100 and more" |

So against the last form **Defense** counts for its spheres and **M-Defense** for its net (50).

**Then** `thrown()`, unless Super Armor holds. How long she lies and is safe, by the actor and its shot:

| struck by | lies | safe after | thrown |
|---|---|---|---|
| most | 30 | 30 | 0.3 along the shot's way, 0.4 up |
| shots 17 and 32 of all actors not named here | 50 | 30 | same |
| actors 50, 52, 53 (fish), 81 | 20 | 10 | same |
| actor 66 | 20 | 10 | 0.06 |
| quake (28) of all but actor 29 | 30 | 30 | 1, which the limit makes 0.5 |
| actor 29: its quake (28) | 80 | 30 | same |
| actor 29: its strikes (17) | 20 | 10 | 0.3. Held fast, she is let go after 200 at most |
| actor 29: its foul breath (29) | as it was | 30 | same, and paralysis |
| actor 34: its claws (17) | 50 | 30 | 0.5 the way the crab faces |
| actors 63, 64: fists (17) | 50 | 30 | 1.5 (limit 0.5) the way the hand faces |
| the wyverns' breath (47, 48) | as it was, mostly not at all | 120 | 0.3 |
| red sphere (49) | 30 | 120 | 0.3 |

- The way is the shot's velocity; if it stands still, away from it.
- Hit stop 4. What a hit does not break: [heroine.md](heroine.md#magic).
- **Paralysis, 300 ticks:** the sting (26), the jellyfish (55), the lord's foul breath. **Held fast, 500:** the glue (31).
- Bodies alone do no harm: only the jellyfish wears a shot (9) all its life. All others hurt by the shot they make when they strike.

## Things that last

- **Hammerball, Tornado, Fire Wall** of hers and the **fire wall, flames and glue** of enemies are ordinary shots with a long clock; the tables above have them.
- **The Void Crystal's charged blow** ends shots within 6 of a point 1.5 above her feet, on the first 19 ticks: kinds 1, 10, 14, 20, 28, 29, 30, 33, 36, 37, 40, 42, 43, 46 .. 50, 54 .. 59, 61 (`struck_down()`). Not the walls of fire (35), flames (60), lightning (70), ice spears (71), thunder balls (72), nor blows.
  It does not ask whose they are: her own Fire Ball (1) goes too.
- **The spirits** (`lasting_start()`, `0x46fb50`, and `helperfly.c`): [heroine.md](heroine.md#the-spirits). Their spells are shots of hers with +0xc set to the spirit's number, start at the spirit and use her magic value.
- **Super Armor, healing**: not shots: `spell_cast()` (`0x46fbb0`) sets her counters.
- The Archdevil's bombs, the giant slime's young and all other enemies that are called up are actors.
- One step of the last battle's script clears every shot at once (`caverns.c`).

## Effects

Sparks, smoke, rings, leaves, rain: 4096 records of 144 bytes from `0x9d2e598`. `records_reset()` frees them at a map's start. **They hurt nobody and nothing meets them.** What they do to the game:

- **They draw random numbers**, some a dozen for each record, from the same `rand()` as everything else. Leaving one out changes all that follows.
- **Kind 110** becomes a stone: it flies for 100 ticks to a point within 15 of the middle and is then a pickup of a random colour (`effects_tick()`). In the fight with Shadow Elise two come at a time.
- They go on during hit stop, events and the menus that lie over the field; not in the pause menu.

| offset | type | meaning | written by |
|---|---|---|---|
| +0x0 | 3 floats | place | spawn, tick |
| +0xc | 3 floats | velocity; for rings +0xc is the turn a tick | spawn, tick |
| +0x18 | 3 floats | angles | spawn, tick |
| +0x24 | 3 floats | place relative to what it goes with; in some kinds a push or a turn's centre | spawn, tick |
| +0x30 | int | **kind**; 0: free | spawn, tick |
| +0x34 | int | its clock; below 0: not to be seen yet | spawn, tick |
| +0x38 | float | size; for many kinds also the factor on its step | spawn |
| +0x3c | int | n of the call, or a flag (few kinds) | spawn |
| +0x40 | int | its own span, or n (18, 19, 20: the number of a thing) | spawn |
| +0x44 | int | whose it is (number of an actor or a shot), or a random phase | spawn, tick |
| +0x48 | address | first argument of the call | spawn |
| +0x50 | 64 bytes | a matrix (80) or a wall's record (79, 88) | spawn |

**`effect_spawn(own, x, y, z, kind, size, n)`** (`0x443b50`); size is a float, handed over by its bits where the caller uses `gcn()`.

- `own`: only kinds 80, 115 and 119 read it: it must be her record. Others: 0.
- `n`: by kind the number of records, the number of an actor (26, 120, 149), of a shot (33, 29; −1: the fairy) or of a thing (18, 19, 20), a span, or nothing.
- `0x527654` holds the last record taken, −1 if none was free: the Archdevil's hands change theirs through it. The rest of a burst that finds no room is left out.
- A kind it does not know takes every free record.

A new kind needs: a case in `fx_setup()` that returns true on its last record; a case in `effect_tick()` that ends it, or it stays; a picture.

**Those that a fight makes** (life in ticks; what they look like is our reading):

| kind | records | life | when |
|---|---|---|---|
| 1, 25 | 8, 1 | 24, 16 | sparks and flash of any hit |
| 3, 15 | 8, 8 | 24, 16 | critical hit |
| 41, 42 | 14, 1 | 40, 8 | on armour, on a wall |
| 91 | 3 | 32 | a spell bounces off |
| 26, 27 | 1, n | as long as it is stunned or stuck; 32 | Icicle Edge's hit: n is the actor's number |
| 117 | n | up to 64 | Darkness Crystal: drawn to her after 16 to 31 |
| 44, 98, 99 | 32, 1, 1 | 24; until let go; 24 | critical blow begins; a charge is full; it gathers |
| 32, 33 | 1, 1 | until the cast; 32 | loading a spell; motes, also of shot 44 |
| 74 | 8 | 24 | Blitz, at the caster |
| 28; 29; 5 | 1; 1; n | 16; 13; 24 | tails of Aqua Splash; Thunderball and others; fire balls |
| 61, 62, 89 | 20, 4, n | 2.7 × n, 48, 32 | Tornado |
| 78 | 3 | 16 .. 31 | Fire Wall |
| 81, 82, 83, 54 | n, 8, 1, n | 32, 24, 24, 16 .. 31 | meteors and bursts |
| 16, 113 | n, n | 24, 64 | water, the bottle's burst |
| 66, 67 | 1, 24 | 16, 24 | quakes |
| 43 | n | 32 | dust |
| 59 | n | 32 | poison |
| 84 | 1 | 120 | a flame or lava on the ground |
| 37 .. 40, 55 .. 58, 70 .. 73, 122 .. 132, 134 .. 144 | 12 | 32 | pieces of a dying enemy, a kind for each |

Bursts with several records often start one after another (the clock begins below 0). The rest are weather (24, 63, 79, 86, 88), lights of places and scenes (18 .. 20, 36, 47, 48, 65, 97, 114), healing (34, 35, 45, 60, 90, 52, 53), footprints (80) and ripples (17). Their shapes: [rendering.md](rendering.md).

## The actors' numbers

From the kinds' table in the exe (`0x5249f8`, 100 bytes a kind): +0x8 health, +0xc coins, +0x10 attack, +0x14 defense, +0x18 magic, +0x1c M-defense, +0x20 element, +0x24 size, +0x2c and +0x30 (× size: h, w), +0x0 mark L, +0x40 N, +0x44 H, +0x48 M, +0x4c stone,
+0x5c and +0x60 own thing and its chance. At birth health is × S, the place's factor (and × 0.1 if the save slot's +0x37ab is set). The wayside people (7 to 10, 26, 31 to 33, 56 to 61, 67, 68, 73) are left out.

Marks: **L** large (3D model): no paralysis. **N** never staggers and is not thrown back (the crab: [above](#poise-and-bosses)). **H** sounds and sparks as if hard; the harm is the same. **M** spells bounce off.

| kind | what | health | attack | D | magic | M | element | w | h | marks | stone % | coins |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 0 | floating eye | 25 | 30 | 10 | 24 | 30 | earth | 1.50 | 1.50 |  | 30 | 40 |
| 1 | slime | 30 | 15 | 40 | 0 | 10 | water | 1.60 | 1.60 |  | 20 | 30 |
| 2 | crawler (`omu`) | 60 | 20 | 10 | 0 | 30 | earth | 2.00 | 2.00 |  | 25 | 20 |
| 3 | skeleton | 80 | 15 | 10 | 0 | 40 | earth | 2.00 | 2.00 |  | 25 | 70 |
| 4 | Terran Golem | 1500 | 30 | 60 | 30 | 0 | earth | 5.20 | 5.20 | LNH | 35 | 0 |
| 5 | its arm | 350 | 20 | 40 | 30 | 100 | earth | 2.60 | 2.60 | LNH | 25 | 290 |
| 6 | its arm | 350 | 20 | 40 | 30 | 100 | earth | 2.60 | 2.60 | LNH | 25 | 290 |
| 11 | slime | 30 | 15 | 20 | 0 | 0 | wind | 1.20 | 1.20 |  | 20 | 10 |
| 12 | slime, hard | 10 | 15 | 160 | 0 | 500 | none | 1.20 | 1.20 | NH | 20 | 130 |
| 13 | slime | 40 | 15 | 20 | 0 | 10 | earth | 0.80 | 0.80 |  | 20 | 10 |
| 14 | crawler (`omu`) | 60 | 20 | 10 | 20 | 30 | earth | 2.20 | 2.20 |  | 25 | 20 |
| 15 | insect king | 2000 | 45 | 60 | 0 | 0 | earth | 4.20 | 4.20 | LNH | 25 | 300 |
| 16 | mushroom | 40 | 13 | 0 | 0 | 30 | earth | 1.60 | 1.60 |  | 25 | 20 |
| 17 | mushroom | 80 | 20 | 0 | 0 | 30 | fire | 1.60 | 1.60 |  | 25 | 20 |
| 18 | bee | 15 | 10 | 10 | 0 | 30 | wind | 0.60 | 0.60 |  | 25 | 10 |
| 19 | slime, giant | 1000 | 15 | 50 | 0 | 10 | water | 2.80 | 2.80 | N | 20 | 300 |
| 20 | slime, young of 19 | 30 | 15 | 0 | 0 | 10 | water | 0.80 | 0.80 |  | 1 | 0 |
| 21 | mouth | 60 | 20 | 10 | 0 | 30 | earth | 1.40 | 1.40 |  | 25 | 10 |
| 22 | great mushroom | 60 | 20 | 10 | 0 | 30 | earth | 1.80 | 1.80 |  | 25 | 20 |
| 23 | great mushroom | 60 | 20 | 30 | 0 | 30 | fire | 2.00 | 2.00 |  | 25 | 20 |
| 24 | great mushroom | 60 | 20 | 60 | 0 | 30 | none | 2.00 | 2.00 | NH | 25 | 20 |
| 25 | great mushroom | 60 | 20 | 100 | 0 | 30 | none | 2.00 | 2.00 |  | 0 | 20 |
| 27 | slime | 30 | 15 | 20 | 0 | 0 | wind | 1.80 | 1.80 |  | 20 | 10 |
| 28 | slime | 30 | 15 | 20 | 0 | 0 | water | 1.20 | 1.20 |  | 20 | 10 |
| 29 | lord of the Rat Hole | 3000 | 20 | 60 | 15 | 20 | none | 3.00 | 8.00 | L | 100 | 300 |
| 30 | hive (drops honey) | 200 | 0 | 0 | 0 | 0 | earth | 1.50 | 1.50 | LN | 25 | 300 |
| 34 | Volcanic Crab | 3000 | 30 | 80 | 20 | 250 | fire | 3.00 | 4.00 | LNH | 30 | 300 |
| 35 | Electrojelly | 2000 | 20 | 60 | 25 | 0 | water | 4.20 | 2.80 | LN | 100 | 300 |
| 36 | knight | 200 | 20 | 30 | 0 | 30 | none | 1.80 | 1.80 | M | 25 | 20 |
| 37 | (no actor) | 25 | 10 | 10 | 0 | 0 | earth | 1.50 | 1.50 |  | 30 | 40 |
| 38 | skeleton | 80 | 15 | 10 | 0 | 40 | earth | 2.00 | 2.00 |  | 25 | 70 |
| 39 | floating eye | 85 | 30 | 10 | 30 | 30 | fire | 1.50 | 1.50 |  | 30 | 40 |
| 40 | slime | 40 | 15 | 20 | 0 | 10 | fire | 2.00 | 2.00 |  | 20 | 10 |
| 41 | bomb | 80 | 25 | 10 | 0 | 40 | fire | 2.00 | 2.00 |  | 25 | 70 |
| 42 | bomb | 80 | 35 | 10 | 0 | 40 | water | 2.00 | 2.00 |  | 25 | 70 |
| 43 | bomb | 60 | 45 | 10 | 0 | 40 | wind | 2.00 | 2.00 |  | 25 | 70 |
| 44 | ghost | 75 | 30 | 0 | 0 | 30 | fire | 1.50 | 1.50 |  | 30 | 100 |
| 45 | floating eye | 25 | 30 | 10 | 0 | 30 | fire | 1.50 | 1.50 |  | 30 | 60 |
| 46 | bomb, giant | 500 | 25 | 10 | 0 | 40 | fire | 4.60 | 4.60 | N | 25 | 70 |
| 47 | Aeolian Wyvern | 1000 | 40 | 20 | 35 | 350 | wind | 3.00 | 8.00 | LNH | 30 | 300 |
| 48 | its horn | 500 | 40 | 20 | 35 | 350 | wind | 3.00 | 1.00 | LNH | 30 | 300 |
| 49 | its horn | 500 | 40 | 20 | 35 | 350 | wind | 3.00 | 1.00 | LNH | 30 | 300 |
| 50 | fish | 25 | 30 | 10 | 0 | 30 | fire | 0.90 | 0.90 |  | 30 | 50 |
| 51 | fish | 25 | 30 | 10 | 20 | 30 | water | 0.90 | 0.90 |  | 30 | 70 |
| 52 | fish | 25 | 23 | 10 | 20 | 30 | wind | 0.90 | 0.90 |  | 30 | 50 |
| 53 | fish | 50 | 25 | 10 | 20 | 30 | earth | 1.05 | 1.05 |  | 30 | 50 |
| 54 | fish | 25 | 30 | 10 | 20 | 30 | none | 1.50 | 1.50 | NH | 30 | 40 |
| 55 | jellyfish | 25 | 30 | 10 | 0 | 30 | fire | 1.50 | 1.50 |  | 100 | 30 |
| 62 | Archdevil | 3000 | 50 | 20 | 30 | 250 | none | 3.00 | 6.00 | LNH | 30 | 0 |
| 63 | its hand | 300 | 30 | 20 | 50 | 250 | none | 3.00 | 6.00 | LNH | 50 | 0 |
| 64 | its hand | 300 | 30 | 20 | 50 | 250 | none | 3.00 | 6.00 | LNH | 50 | 0 |
| 65 | its part | 300 | 50 | 20 | 50 | 250 | none | 3.00 | 6.00 | LNH | 30 | 0 |
| 66 | Shadow Elise | 2000 | 15 | 10 | 30 | 600 | none | 2.00 | 3.00 | NH | 0 | 0 |
| 69 | Archdevil, last form | 2000 | 10 | 20 | 20 | 250 | none | 3.00 | 6.00 | LNH | 30 | 0 |
| 70 | its hand | 300 | 10 | 20 | 20 | 250 | none | 3.00 | 6.00 | LNH | 30 | 0 |
| 71 | its hand | 300 | 10 | 20 | 20 | 250 | none | 3.00 | 6.00 | LNH | 30 | 0 |
| 72 | its part | 300 | 10 | 20 | 0 | 250 | none | 3.00 | 6.00 | LNH | 30 | 0 |
| 74 | floating eye | 95 | 30 | 10 | 30 | 30 | water | 1.50 | 1.50 |  | 30 | 40 |
| 75 | floating eye | 105 | 30 | 10 | 30 | 30 | wind | 1.50 | 1.50 |  | 30 | 40 |
| 76 | ghost | 65 | 30 | 10 | 30 | 30 | wind | 1.50 | 1.50 |  | 30 | 40 |
| 77 | ghost | 85 | 30 | 10 | 40 | 30 | earth | 1.50 | 1.50 |  | 30 | 40 |
| 78 | knight | 200 | 20 | 70 | 0 | 30 | none | 1.80 | 1.80 | M | 25 | 20 |
| 79 | mushroom, giant | 600 | 13 | 0 | 20 | 30 | earth | 3.00 | 3.00 | N | 25 | 400 |
| 80 | great mushroom, giant | 600 | 20 | 10 | 15 | 30 | earth | 4.00 | 4.00 | N | 25 | 500 |
| 81 | skeleton, giant | 800 | 15 | 10 | 0 | 40 | earth | 3.00 | 3.00 | N | 25 | 250 |
| 82 | ghost, giant | 800 | 30 | 10 | 0 | 30 | wind | 2.10 | 2.10 | N | 30 | 40 |
| 83 | bomb, giant | 500 | 35 | 10 | 15 | 40 | water | 4.60 | 4.60 | N | 25 | 70 |
| 84 | bomb, giant | 500 | 45 | 10 | 20 | 40 | wind | 4.60 | 4.60 | N | 25 | 70 |
| 85 | skeleton, called by 82 | 30 | 15 | 10 | 0 | 40 | earth | 1.40 | 1.40 |  | 5 | 10 |
| 86 | floating eye, giant | 800 | 30 | 10 | 35 | 30 | earth | 3.45 | 2.30 | N | 30 | 40 |
| 87 | mouth | 60 | 60 | 10 | 0 | 30 | fire | 1.40 | 1.40 |  | 25 | 10 |
| 88 | mouth | 60 | 20 | 10 | 0 | 30 | water | 1.20 | 1.20 |  | 25 | 10 |
| 89 | mouth | 60 | 20 | 10 | 0 | 30 | earth | 1.40 | 1.40 |  | 25 | 10 |
| 90 | wyvern 2 | 1000 | 40 | 20 | 35 | 350 | wind | 3.00 | 8.00 | LNH | 30 | 300 |
| 91 | its horn | 500 | 40 | 20 | 35 | 350 | wind | 3.00 | 1.00 | LNH | 30 | 300 |
| 92 | its horn | 500 | 40 | 20 | 35 | 350 | wind | 3.00 | 1.00 | LNH | 30 | 300 |
| 93 | wyvern 3 | 1000 | 40 | 20 | 35 | 350 | none | 3.00 | 8.00 | LNH | 30 | 300 |
| 94 | its horn | 500 | 40 | 20 | 35 | 350 | none | 3.00 | 1.00 | LNH | 30 | 300 |
| 95 | its horn | 500 | 40 | 20 | 35 | 350 | none | 3.00 | 1.00 | LNH | 30 | 300 |
| 96 | bomb, of 62 | 80 | 25 | 10 | 0 | 40 | fire | 2.00 | 2.00 |  | 25 | 70 |

## Not known

- Kinds 45, 46 and 53 of the enemies' shots and 22 of hers have code and nothing in `src/` that makes them.
- What +0x104 of a shot was for.
- Whether the mark a Tornado leaves (+0x434) is seen in play.
- What thing kind 21 looks like.
