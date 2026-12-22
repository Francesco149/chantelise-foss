# Actors: enemies, bosses, people

Everything that lives on a map beside the two sisters is an **actor**: one of 128 records at `0x57fd30`. This document says what a record holds, how an actor comes, lives and dies, what the table of kinds means. What
each kind *does* is in [minds.md](minds.md). The heroine ("she") is in [heroine.md](heroine.md); what a shot or blow does and what it costs in [combat.md](combat.md); the map scripts that call actors in [maps.md](maps.md).

**Units.** Ticks, 60 a second; the world's lengths; speeds a tick; radians (0 faces +z, π/2 faces +x). "Rises at 0.3" is the upward speed set; the peak is in [the table of jumps](#ground-and-gravity). Chances are those of `rand()`.

**Names.** What the code does is certain. Kinds are named after their sprite lists and models (`slime.idx`, `kani` = crab), checked against the pictures and [../game/bosses.md](../game/bosses.md). Names of fields and states are ours.

## The short answers

| question | answer |
|---|---|
| When does an enemy wake? | when she comes within 40 of its **home**, and less than 10 above or below it. It stops when she is more than 100 away over the ground |
| Does it hurt to touch one? | no. Only shots hurt, and a "blow" is a shot too. Jellyfish placed by a map carry one with them, and Drisby makes one while he walks |
| What does a hit do to it? | its mind goes back to the start and it lies stunned for 40 ticks (sword) or 30 (spell). Kinds with "never staggered" go on |
| How far does it follow? | at most 30 from its home; a few kinds 40 to 60; the golem, the wyvern, Drisby and the Insect Kings anywhere |
| How much HP has it? | the table's × the place: 1, 1.25, 1.5, 2, 2.5 from the first ruin to the palace |
| Who comes back? | a killed one stays away until she next picks a place on the world map. Those called by scripts are not noted |
| Does walking away heal it? | no, its HP stays as long as the map does |

## Where the code is

| function | does |
|---|---|
| `map_actors()` (`0x429e80`, `actorspawn.c`) | places a map's actors, on its first tick |
| `actor_spawn()` (`0x41de00`, `actor.c`) | one more, for scripts and for actors that call others |
| `actors_run()` (`0x42d220`, `actorrun.c`) | the tick of all; calls the next four |
| `actor_think()` (`0x42af80`, `actor.c`) | picks the mind by kind, then gravity |
| `actor_move()` (`0x42c860`, `actor.c`) | the step: ground, walls, the leash to its home |
| `actor_die()` (`0x42b6c0`, `actor.c`) | each tick of dying |
| `actors_clips()` (`0x42a760`, `actor.c`) | which frame each part of a 3D model shows |
| `actor_hurt()` (`0x42a210`, `fieldhp.c`) | takes HP; at 0 starts the dying and gives the drops |
| `actors_tick()` (`0x42d050`, `actor.c`) | the reduced tick behind a menu or an event |

The minds ([minds.md](minds.md)) are in `ai.c`; Reginald Drisby's in `ailord.c`; the Insect King's and four giants' in `airare.c`; the scripts of the boss places in `caverns.c` and `lastmaps.c`; what follows a boss' death in `boss.c`.

## The record

2848 (0xb20) bytes. `actor_slot()` (`0x41b8b0`) finds the first free one and resets it. A field not listed is not known to be read. "Mind" as the writer means the kind's own function, which may use the field its own way.

| offset | type | meaning | written by |
|---|---|---|---|
| +0x0 | 24 bytes | **sprites:** animation, `anim_rec` (`actor.h`): clip, –, ticks in the frame, ticks in the clip, frame, clip asked for last | `anim_set()`, `anim_step()` |
| +0x18 | int | which of 8 sides the camera sees | `actor_move()` |
| +0x1c | int | ticks of white flash: 6 (sword and small hits), 30 (spells) | `hits.c`, tick |
| +0x20 | int | 1 while poisoned: drawn purple, unless +0x24 is set (only kind 66 sets it) | tick |
| +0x28 | float | **models:** how far the fade between two clips has gone, 0.1 a tick | `model_clip()`, tick |
| +0x2c | int | which of the two is the newer, 0 or 1 | `model_clip()`, `clips_fade()` |
| +0x30 | 8 ints | the clips: pairs, old and new. Only kind 35 uses all four pairs (body, crown, two arms) | the same |
| +0x50 | 8 floats | their clocks, in ticks | the same, tick |
| +0x70, +0x200 | 100 ints each | the millisecond each of the model's parts shows, for the two clips | `actors_clips()` |
| +0x394 | int | ticks it has run; stands still while it sleeps | `actor_move()` |
| +0x398 | 16 floats | a matrix copied into its shots | no writer known |
| +0x3d8 | int | opacity, 255 solid. Below 255 it is drawn in the pass for see-through things | minds (kind 35: from `0x9b2760c`) |
| +0x3dc | float | height of the ground under it; −100: none | `actor_move()`, two minds |
| +0x3e0 | 3 floats | **its middle**: what is aimed at and hit, and where drops and numbers appear | `actors_run()` |
| +0x3ec | 3 floats | **position**: x, y (up), z of its feet | `actor_move()`, minds, scripts |
| +0x3f8 | 3 floats | **velocity** | minds, `hits.c`, `actor_move()` |
| +0x404 | 3 floats | an extra push, × 0.95 a tick: the Tornado draws small ones in (y is not used) | `shottick.c` |
| +0x410 | 3 floats | **home** | placing, some scripts |
| +0x41c | float | the way it faces | minds, scripts |
| +0x420 | int | **kind**, a row of [the table](#the-table-of-kinds) | placing |
| +0x424 | int | **0 free, 1 alive, 2 dying** (or lying, for a skeleton) | placing, `actor_hurt()`, `actor_die()`, scripts |
| +0x428, +0x42c | floats | HP, full HP | placing, `actor_hurt()`; the shades' script |
| +0x430 | int | **ticks of stun**: the mind does not run | `hits.c`, tick |
| +0x434 | int | lifted by a Tornado: all its rising and falling × 0.1. [Never ends](#oddities) | `hits.c` |
| +0x438 | int | how shaken it is: kinds 29, 34, 47 and its likes. Falls by 1 a tick for the first two | `lord_struck()`, `crab_struck()`, `wyvern_struck()` |
| +0x43c | int | ticks its HP bar shows, 30 after a hit | `actor_hurt()`, tick |
| +0x440 | float | depth in the picture (negative before the camera); −70 is where sprites fade and can no longer be aimed at | `actors_run()` |
| +0x444 | 10 × 64 bytes | models: the ground under each joint (`ground_hit`), for shadows | drawing (`model_place()`) |
| +0x6c4 | 10 × 3 floats | **models: the joints** `point_01` .. `point_10`; blows start from them and hits are tested on them | drawing |
| +0x73c | 10 × 16 floats | their matrices | drawing |
| +0x9bc | int | 1: the step has no friction | minds |
| +0x9c0 | int | 1: no leash | minds, parts |
| +0x9c4 | int | 1: walls do not stop it | minds |
| +0x9c8 | int | 0 falls; 1 floats, and loses its rise while stunned; 2 floats, and keeps it | `actor_think()`, minds |
| +0x9cc | int | for parts: the number of the actor it hangs on, −1 loose or none | scripts, tick |
| +0x9d0 | `ground_hit` | the ground found last; its water flag is +0x9e8 | `actor_move()` |
| +0xa14 | int | its place among the others round her: the low 3 bits | placing; kinds 29, 66: the stone it goes for |
| +0xa18 | int | **state of its mind** | mind, `hits.c` (0 at a stagger), scripts |
| +0xa1c | int | **ticks in the state** | the same |
| +0xa20 | int | a second clock, or a count | mind, `hits.c` |
| +0xa24 | int | a random wait, or a count | mind |
| +0xa28 .. +0xa58 | ints | the mind's own; Electrojelly: clips +0xa34, arms +0xa4c, their clocks +0xa54 | mind |
| +0xa5c | int | 1: takes no step at all (someone else moves it) | minds, `actor_die()` |
| +0xa60, +0xa68 | floats | a place it makes for, or her place followed with a lag | mind |
| +0xa6c .. +0xa74 | floats | the mind's own: an aim, an angle | mind |
| +0xa78 | float | 1.0 once it was hit | `hits.c`, kinds 21, 87 to 89 |
| +0xa7c, +0xa80 | floats | drawn width and height, 1 normal | scenes |
| +0xa84 | int | the "!" over its head, 0 to 10 | kinds 29, 66 |
| +0xa88 | int | element it has now, −1: the table's | kinds 29, 66; `light_hit()` for kind 62 |
| +0xa8c | int | 1: this death is only a fall, it gets up | `actor_hurt()` |
| +0xa90 | int | **variant** from the map's row; for kinds 15, 29, 47, 62, 66 how angry it is | placing, scripts, minds |
| +0xa9c | int | 1: wakes by the distance over the ground alone | placing |
| +0xaa0 | int | ticks of dying | `actor_die()` |
| +0xaa4 | int | **1 asleep, 2 too far, 0 runs, −1 never sleeps** | placing, tick |
| +0xaa8 | float | fades in by 0.05 a tick | tick, scenes |
| +0xaac | int | ticks to wait before anything | placing |
| +0xab0 | int | its number in the map's list, for the list of the killed | placing |
| +0xab4 | int | 1: **as if not there**: no hit, no aim, no body | minds, scripts |
| +0xab8 | int | 1: nothing hits it, but it can be aimed at | minds |
| +0xabc | int | 1: cannot be aimed at | minds |
| +0xac0 | int | ticks of poison left | `hits.c`, tick |
| +0xac4 | int | ticks of paralysis left | `hits.c`, tick |
| +0xac8 | int | ticks frozen (Icicle Edge, 200): no mind, no animation. Not for models | `hits.c`, tick |
| +0xacc | int | the thing it leaves for certain, −1: by chance | placing |
| +0xad0 | int | 1: not staggered just now | minds |
| +0xad4 | int | 1: the sword does 0 just now | kinds 21 to 25, 80, 87 to 89 |
| +0xad8 | int | 1: called by a script or another actor: its death is not noted | `actor_spawn()` |
| +0xadc, +0xae0 | ints | the map's row and its number in the row's ring; −1 for called ones | placing |
| +0xae4 | int | ticks it is hard: harm / 2 (kind 66 after a yellow stone) | mind, tick |
| +0xae8 | int | its own number, 0 to 127 | `actor_slot()` |
| +0xaec | 10 ints, int | the last ten shots that hit it (a shot meets it once), and where the next goes (+0xb14) | `hits.c` |
| +0xb1c | int | kind 62: how red it is, 0 to 30 | mind |

Some fields serve the scripts as counters: a villager's +0xa1c is the line of the talk he is at.

## Coming

**Placed by the map.** No file holds enemies: the exe has 100 rows of 40 bytes a map at `0x4dff50`. On the map's first tick of `actors_run()`, `map_actors()` goes through the rows of the map (`0x9b272dc`):

| offset | meaning | values |
|---|---|---|
| +0x0 | ticks to wait | 0 in every row used; −1 ends the list; **−2 no actor**, but the kind's picture is loaded |
| +0x4 | home x, y, z | |
| +0x10 | kind | |
| +0x14 | how many | one stands on the place itself, several on a ring of 6 round it, all with the same home |
| +0x18 | variant (+0xa90) | 0 to 4 |
| +0x1c | 1: placed even if it was killed before | two rows (map 5, the flame caterpillars) |
| +0x20 | a thing the **first** of the ring leaves for certain | −1: none. A few leave Walnut Bread or Egg Toast |
| +0x24 | 1: height does not matter for waking | seven rows of maps 5 and 6 |

HP = table × `actor_hp_scale()` (`0x41b7e0`): 1; 1.25 for map kinds 10 to 17; 1.5 for 18 to 25; 2 for 26 to 33; 2.5 for 34 to 49; in the survival dungeon 1.3 + 0.0627 × floor. The save flag +0x37ab makes it a tenth.
It faces −z (π). Asleep (+0xaa4 = 1), except the people and the hive (kinds 7, 9, 10, 30 to 33, 57 to 61): −1.
The place round her is dealt from a shuffled 0 to 7. In a tutorial map nothing is placed until its lessons are over (`0x9b272a8` −1 or 2).

**Called.** `actor_spawn()` gives an actor that is awake at once, with its home where it appears, variant 0, a random place round her, and +0xad8 = 1. There is no picture unless a row of the map names the kind: this is what the −2 rows are for.
The models are loaded by map kind (`s_needs` in `mapload.c`).

| who calls | what | when |
|---|---|---|
| hive's map scripts (`caverns.c`, `lastmaps.c`) | bees, variant 1 | while a hive lives, up to 3 (maps 9 and 40) or 4 (23) |
| `worm_up()` | red slimes, map 11 | every 180 ticks up to 6, at the nearest of nine holes within 50, twice a hole; gone when 60 away |
| `foes_kept()` | five others of a list, 30 in all | while a giant of the hidden colosseums lives (kinds 15, 45, 79, 80, 86) |
| `wraiths_kept()` | blue porcupines, 10 to 15 from her, up to 2 | while a giant ghost lives (map 22) |
| `golem_brood()`, `storm_brood()`, `lord_brood()` | the bosses' company | [minds.md](minds.md#bosses) |
| the minds of kinds 19, 35, 62, 82 | slimes, jellyfish, bombs, skeletons | [minds.md](minds.md) |

## The tick of an actor

`actors_run()` runs in the free field only: not behind menus and events, not once the map is cleared, and one tick of three in slow motion. For each record in use, in order (`one()` in `actorrun.c`):

1. Two distances from **its home** to her: in space (d) and over the ground (r).
2. +0xaac counts down; while it does, nothing else.
3. **Sleep.** From 1 to 0 when d < 40 and the height differs by less than 10 (with +0xa9c: r < 40). From 0 to 2 when r > 100, back when r ≤ 100. Once awake it never goes back to 1. While asleep it is not drawn, aimed at or hit.
4. Fades in over 20 ticks. Paralysis and hardness count down. Poison takes a tenth of full HP, 1 to 20, every 60 ticks; it can kill.
5. Parts (kinds 5, 6, 48, 49, 91, 92, 94, 95) go their own way here: they take the place and facing of the actor they hang on.
6. Animation: a sprite's by one tick (not while frozen); a model's clocks and the fade between its clips.
7. Flash, HP bar, stun and freezing count down.
8. Alive: `actor_think()`. Dying: `actor_die()`.
9. `actor_move()`.

Then, for all: an insect king pushes itself apart from any actor it overlaps (no other kind does: **enemies walk through each other**); the middle +0x3e0 is worked out; and a sprite that is below the map's `deathheight:`, or touches water where that is −1000, dies at once and leaves nothing.

### Ground and gravity

`actor_think()` runs the mind if neither +0x430 nor +0xac8 is above 0. Then, unless it floats (+0x9c8), 0.05 is taken off the upward speed, down to −0.7 at most (the golem has no limit). `actor_move()` then:

1. Looks for the ground under **the next place** (`ground_at()`: the highest surface up to 1.5 above its feet). On maps with `gakecheck:` a cliff's face there stops it: it does not walk over the edge.
2. Close to her (within its own width, less with height) its speed over the ground is × 0.3; not for kinds 29, 63, 64.
3. Steps. Paralysed: a fifth of the way over the ground. Below the ground: set onto it, upward speed 0. "On the ground" in a mind means that y is exactly the ground's.
4. **Friction:** speed over the ground × 0.82, in the air too; not if +0x9bc is set, but always while stunned. Upward speed × 0.98.
5. **Walls:** 4 feelers (great models 16) of length 1.2 × size × +0x54 of the table, 0.6 above its feet; floating ones have a second row 0.8 above the ground. Surfaces of kind 0, 1, 2, 7 push it back. Each tick when it moves faster than 0.02, else every 2nd, 4th or 8th.
6. **The leash:** no farther than 30 over the ground from its home; 40 for kind 66, 50 for 18, 50 and 53, 60 for 63 and 64; none with +0x9c0.

Because of the friction a mind that adds k each tick comes to k / 0.18: "push 0.02" is a speed of 0.11, 6.7 a second; she runs 18 a second.

| rises at | 0.2 | 0.3 | 0.4 | 0.5 | 0.6 | 0.7 | 0.8 | 1.0 | 2.3 (golem) |
|---|---|---|---|---|---|---|---|---|---|
| peak | 0.3 | 0.7 | 1.3 | 2.0 | 2.9 | 3.9 | 5.0 | 7.6 | 33 |
| down again on tick | 7 | 11 | 15 | 18 | 22 | 25 | 29 | 36 | 88 |

**Behind a menu or an event** `actors_tick()` runs only the people, the props and the bosses of a list by kind (`kind_here()`: 7 to 10, 26, 31 to 34, 56, 60, 62 to 65, 69 to 72): fading, animation, mind and step. All other enemies stand still.

### Animation

A sprite kind has the clips of its list (`idx/*.idx`, [../formats/tables.md](../formats/tables.md)): in every enemy's list 0 waits, **1 is hurt**, 2 walks, 3 to 5 jump, 6 on attack; skeletons crumble with 7 and rise with 8. `anim_set()` starts a clip only if another was asked for
last, or if it is clip 1. The logic does not wait for clips: every mind counts its own ticks. Models have their clips as spans of milliseconds in the exe (`0x4df994` on, `s_clip_…` in `actor.c`); `model_clip()` changes to one over 10 ticks. For models the picture does reach the
logic in one way: **the joints** (+0x6c4), from which fists strike and on which hits are tested, are filled in by drawing.

## Being hurt

What the harm is: [combat.md](combat.md). What it does to the actor (`actor_met()` in `hits.c`):

- **Who can be hit:** state 1, awake, +0xab4 and +0xab8 both 0, and not one of the last ten shots that hit it already.
- **Stagger**, unless its kind is never staggered (+0x40 of the table), +0xad0 is set, an armoured part was hit, or a spell bounced off: its mind is set to state 0 and its two clocks to 0, clip 1 plays, and it is thrown 0.7 a tick along the blow (three times that by the third blow, half with the Air Crystal)
  and rises at 0.3; with the friction 0.7 comes to 4 units. A Tornado throws it straight up at 1.2.
- **Stun** (+0x430): sword 40 ticks, the Paralysis Crystal's charged blow 300, spells 30; a spell with water in it 60 × (4 + 1 for each step of paralysis). For kinds never staggered it is 0 again at once.
  While stunned it does nothing but fall and slide.
- So any hit breaks off an attack that has not struck yet, and a chain of blows less than 40 ticks apart holds an ordinary enemy still.
- **Paralysis** (+0xac4) slows its step to a fifth but not its mind; models shake it off at once. **Poison** (+0xac0), above.
- **Stones** come from sword blows (not the charged ones), with the chance in the table, and only if the blow did harm (a hermit in hiding gives them all the same).

## Dying

`actor_hurt()` at HP 0 or less sets state 2 and, at once, gives the **drops**, in this order:

1. **Money**: the kind's coins in pix, as pieces of 100, 50 and 10; twice with the Coin Emblem. In the Archdevil's room a stone instead.
2. Its own certain thing (+0xacc), if the map gave it one; then row 3 and 4 are left out.
3. 1 in 30 (with the Food Emblem a second try): food by place: Walnut Bread up to map kind 16, Egg Toast for 18 to 24 and 26 to 32, else Roast Chicken. With the emblem one better.
4. Else, one after another until one comes, the six treasures, 1 in n:

   | map kinds | Thankful Statue | Golden Scales | Golden Pedestal | Unthankful Statue | Gold Candy | Hawk Statue |
   |---|---|---|---|---|---|---|
   | 2, 3, 4, 6, 7, 9 | 300 | 200 | 200 | 800 | 1000 | 2000 |
   | 10 to 14, 16 | 500 | 200 | 100 | 800 | 1000 | 2000 |
   | 18 to 22, 24 | 800 | 500 | 300 | 200 | 800 | 1000 |
   | 26 to 30, 32 | 1000 | 800 | 500 | 300 | 200 | 1000 |
   | all others | 1000 | 1000 | 800 | 500 | 200 | 200 |
5. In any case the kind's own thing, with its chance in 1000. From a model it goes straight into the bag.

In the town, on map kind 42 and before the end of the first lessons nothing is dropped (`map_kind_1_open()`, `0x44b770`).

**Then** `actor_die()` runs each tick:

| kinds | dying |
|---|---|
| most | gone on the first tick, with a burst of their colour, and noted |
| 3, 38 (skeletons) | killed by the sword without a Fire, Water, Earth or Air Crystal: full HP, they lie for 100 ticks and **get up**. A spell, poison or a blow with one of those crystals ends them |
| 41, 42, 43, 96 (bombs) | gone, and burst: a shot of kind 17, radius 7, for 20 ticks. It hurts her; in the Archdevil's room both sides |
| 45 | the two others of its three die too |
| 46, 83, 84 (giant bombs) | burst on tick 2, gone on tick 30 |
| 15 | sinks for 120 ticks; not noted |
| 63, 64 | come back after 1200 ticks ([minds.md](minds.md#archdevil)) |
| the bosses | keep state 2 and lie; the map's script goes on from +0xaa0 |

**Noted** means: the pair (map number, +0xab0) goes into the list at `0x5dbc24` (`drop_push()`, `0x42c830`), and `map_actors()` leaves that one out from then on. The list is emptied by `map_state_reset()` (`0x437710`): a place chosen on the world map, a new game, a continued one; also by a restart
and at each map of a dungeon run. So walking back and forth inside a ruin does not bring them back, nor does falling into a pit. +0xab0 is the place in the count of all actors of the map's rows, so it holds as long as the rows do.

**A map is cleared** when no record is in use: each map's script counts them itself (most from tick 60), some leaving out a kind (red slimes, kind 24, 25, 54, 81).

## The table of kinds

At `0x5249f8`, 100 bytes a kind, in the exe's data. Rows 0 to 96 are filled, 97 to 99 are empty; the next table (map objects) begins behind them.

| offset | type | meaning | read by |
|---|---|---|---|
| +0x0 | int | 1: a 3D model, 0: a sprite | everywhere. Only sprites freeze, stay paralysed, are drawn in by a Tornado, or die by falling |
| +0x4 | int | model slot, or character number (`chrNN.bmp`, `0x52a474`) | drawing, `anim_step()` |
| +0x8 | int | HP | placing |
| +0xc | int | money it leaves, in pix | `actor_hurt()` |
| +0x10 | int | attack | `hits.c`: blows |
| +0x14 | int | defence | `hits.c`: her sword |
| +0x18 | int | magic | `hits.c`: shots of an element |
| +0x1c | int | magic defence | `hits.c`: her spells |
| +0x20 | int | element: 0 fire, 1 water, 2 wind, 3 earth, 4 none | `hits.c`, the ring of the aim |
| +0x24 | float | **size**; the four below are multiplied by it | everywhere; a body blow's radius is 0.6 × size |
| +0x28 | float | radius of its body, for her step and for kind 15 | `herwalk.c`, `actor_move()` |
| +0x2c | float | height of its middle over its feet | `actors_run()`; twice this is its body's height |
| +0x30 | float | radius at which it is hit | `hits.c` |
| +0x34 | float | size of its shadow, 0: none | `shadows.c` |
| +0x38 | float | 1, for kinds 31 and 32 2 | nothing known |
| +0x3c | float | a model's scale | `actor_model_draw()` |
| +0x40 | int | 1: **never staggered** | `hits.c` |
| +0x44 | int | 1, 2: sparks and a clang when hit | `hits.c` |
| +0x48 | int | 1: her spells do 0 and bounce off | `hits.c`; only the knights, 36 and 78 |
| +0x4c | float | chance in 100 that a sword blow shakes out a stone | `hits.c` |
| +0x50 | float | weight for her aim: smaller wins, 0 always | `aimed_at()` |
| +0x54 | float | length of the wall feelers | `actor_move()` |
| +0x58 | int | how many: 4 or 16 | `actor_move()` |
| +0x5c | int | the thing it leaves (item + 7), −1: none | `actor_hurt()` |
| +0x60 | int | its chance in 1000 | `actor_hurt()` |

A shot without an owner takes row 37 for its attack.

### All enemies

HP before the [factor of the place](#coming). "Where" are map numbers, the places' order in `stage.idx`: 0 town, 1 plains, 2 to 8 Terran, 9 to 15 Ignan, 16 to 22 Aquan, 23 to 30 Zephyran, 31 to 38 the palace and its hidden ship, 39 to 44 the forest. "Script": called, not placed. Speed is over the ground,
walking; then of the attack. Never staggered (+0x40): 4 to 6, 12, 15, 19, 24, 30, 34, 35, 46 to 49, 54, 62 to 66, 69 to 72, 79 to 84, 86, 90 to 95.
Sprites can be named only by their pictures; colours are those of the sheets.

| kind | what | HP | coins | attack | defence | magic | M-def. | element | size | stone % | own item, in 1000 | speed | mind | where |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 0 | eyeball, yellow | 25 | 40 | 30 | 10 | 24 | 30 | earth | 1 | 30 |  | .11 | [eyeballs](minds.md#eyeballs) | 4, 5, 6, 43; script, 8 |
| 1 | slime, blue | 30 | 30 | 15 | 40 | 0 | 10 | water | 0.8 | 20 |  | .11 | [hopping slimes](minds.md#hopping-slimes) | 2, 3, 4, 6, 9, 16, 17, 18, 40, 41 |
| 2 | caterpillar | 60 | 20 | 20 | 10 | 0 | 30 | earth | 1 | 25 |  | .11 | [caterpillar and skeletons](minds.md#caterpillar-and-skeletons) | 2, 3, 6, 9, 10, 23, 24, 25, 40; script, 8 |
| 3 | skeleton | 80 | 70 | 15 | 10 | 0 | 40 | earth | 1 | 25 | Charred Lizard 5 | .11; leaps 1 | [caterpillar and skeletons](minds.md#caterpillar-and-skeletons) | 5, 6, 25, 27, 43; script, 8 |
| 4 | **Terran Golem** | 1500 | 0 | 30 | 60 | 30 | 0 | earth | 1.3 | 35 |  | .12 | [golem](minds.md#golem) | script, 7 |
| 5 | its arm, at yaw − 90° | 350 | 290 | 20 | 40 | 30 | 100 | earth | 1.3 | 25 |  |  | [golem](minds.md#golem) | script, 7 |
| 6 | its arm, at yaw + 90° | 350 | 290 | 20 | 40 | 30 | 100 | earth | 1.3 | 25 |  |  | [golem](minds.md#golem) | script, 7 |
| 11 | slime, green | 30 | 10 | 15 | 20 | 0 | 0 | wind | 0.6 | 20 |  | .08 | [harmless slimes](minds.md#harmless-slimes) | 1, 3, 10; script, 1, 28 |
| 12 | slime, purple | 10 | 130 | 15 | 160 | 0 | 500 | none | 0.6 | 20 |  | .25 | [harmless slimes](minds.md#harmless-slimes) | 1; script, 2 |
| 13 | slime, yellow | 40 | 10 | 15 | 20 | 0 | 10 | earth | 0.4 | 20 |  | .11 | [hopping slimes](minds.md#hopping-slimes) | 5, 6, 10; script, 8 |
| 14 | flame caterpillar | 60 | 20 | 20 | 10 | 20 | 30 | earth | 1.1 | 25 |  | .01 | [flame caterpillar](minds.md#flame-caterpillar) | 4, 5, 6, 25; script, 8 |
| 15 | **Insect King** (three of them) | 2000 | 300 | 45 | 60 | 0 | 0 | earth | 1.4 | 25 | Insect King Shell 300 | .11 .. 1.1 | [insect kings](minds.md#insect-kings) | 8 |
| 16 | mushroom, red | 40 | 20 | 13 | 0 | 0 | 30 | earth | 0.8 | 25 | Water Shroom 5 | .06 | [mushrooms](minds.md#mushrooms) | 9, 10, 23, 41, 43; script, 15 |
| 17 | mushroom, purple | 80 | 20 | 20 | 0 | 0 | 30 | fire | 0.8 | 25 | Water Shroom 5 | .06 | [mushrooms](minds.md#mushrooms) | 11, 12, 32; script, 15 |
| 18 | bee | 15 | 10 | 10 | 10 | 0 | 30 | wind | 0.4 | 25 |  | .22 | [bee](minds.md#bee) | 9, 11, 41; hives |
| 19 | crown slime | 1000 | 300 | 15 | 50 | 0 | 10 | water | 1.4 | 20 | Slime Liver 300 | .11 | [crown slime](minds.md#crown-slime) | 33, 41, 43 |
| 20 | its young | 30 | 0 | 15 | 0 | 0 | 10 | water | 0.4 | 1 |  | .11 | [hopping slimes](minds.md#hopping-slimes) | kind 19 |
| 21 | porcupine, grey | 60 | 10 | 20 | 10 | 0 | 30 | earth | 0.7 | 25 |  | .18 | [porcupines](minds.md#porcupines) | 43; script, 44 |
| 22 | hermit mushroom, red | 60 | 20 | 20 | 10 | 0 | 30 | earth | 0.9 | 25 |  | 0 | [hermits](minds.md#hermits) | 10, 25, 41, 43 |
| 23 | hermit, magenta | 60 | 20 | 20 | 30 | 0 | 30 | fire | 1 | 25 |  | 0 | [hermits](minds.md#hermits) | 24, 25, 31, 32 |
| 24 | hermit, grey and orange | 60 | 20 | 20 | 60 | 0 | 30 | none | 1 | 25 |  | 0 | [hermits](minds.md#hermits) | 12; script, 41 |
| 25 | hermit, grey and blue | 60 | 20 | 20 | 100 | 0 | 30 | none | 1 | 0 |  | 0 | [hermits](minds.md#hermits) | 26 |
| 27 | slime, green, with mist | 30 | 10 | 15 | 20 | 0 | 0 | wind | 0.9 | 20 |  | .11 | [hopping slimes](minds.md#hopping-slimes) | 23, 25, 26, 27 |
| 28 | slime, blue, of the water | 30 | 10 | 15 | 20 | 0 | 0 | water | 0.6 | 20 |  | .25 | [swimmers](minds.md#swimmers) | 9, 40 |
| 29 | **Reginald Drisby** | 3000 | 300 | 20 | 60 | 15 | 20 | none | 1 | 100 |  | .39 .. .67 | [reginald drisby](minds.md#reginald-drisby) | script, 44 |
| 30 | beehive | 200 | 300 | 0 | 0 | 0 | 0 | earth | 1 | 25 | Honey 100 | 0 | [hive](minds.md#hive) | 9, 23, 40 |
| 34 | **Volcanic Crab** | 3000 | 300 | 30 | 80 | 20 | 250 | fire | 1 | 30 |  | .08 | [volcanic crab](minds.md#volcanic-crab) | script, 14 |
| 35 | **Electrojelly** | 2000 | 300 | 20 | 60 | 25 | 0 | water | 1.4 | 100 | Jellystone 100 | 0 | [electrojelly](minds.md#electrojelly) | script, 21 |
| 36 | armoured knight | 200 | 20 | 20 | 30 | 0 | 30 | none | 0.9 | 25 |  | .11 | [knights](minds.md#knights) | 13, 17, 25, 32 |
| 38 | skeleton lying in wait | 80 | 70 | 15 | 10 | 0 | 40 | earth | 1 | 25 | Charred Lizard 5 | .11 | [caterpillar and skeletons](minds.md#caterpillar-and-skeletons) | 12, 13, 19 |
| 39 | eyeball, red | 85 | 40 | 30 | 10 | 30 | 30 | fire | 1 | 30 |  | .11 | [eyeballs](minds.md#eyeballs) | 12, 13; script, 15, 29 |
| 40 | slime, red | 40 | 10 | 15 | 20 | 0 | 10 | fire | 1 | 20 |  | .11 | [hopping slimes](minds.md#hopping-slimes) | script, 11, 15 |
| 41 | fireball (bomb), red | 80 | 70 | 25 | 10 | 0 | 40 | fire | 1 | 25 | Gunpowder 5 | .13 | [bombs](minds.md#bombs) | 11, 12, 31 |
| 42 | bomb, blue | 80 | 70 | 35 | 10 | 0 | 40 | water | 1 | 25 | Gunpowder 5 | .13 | [bombs](minds.md#bombs) | 17, 18, 20, 32 |
| 43 | bomb, green | 60 | 70 | 45 | 10 | 0 | 40 | wind | 1 | 25 | Gunpowder 5 | .13 | [bombs](minds.md#bombs) | 24, 26, 27, 33 |
| 44 | ghost, dark | 75 | 100 | 30 | 0 | 0 | 30 | fire | 1 | 30 | Broken Seal 5 | .13 | [ghosts](minds.md#ghosts) | 13; script, 28 |
| 45 | eyeballs, three of which one is solid | 25 | 60 | 30 | 10 | 0 | 30 | fire | 1 | 30 |  | .11 | [eyeballs](minds.md#eyeballs) | 33 |
| 46 | giant fireball | 500 | 70 | 25 | 10 | 0 | 40 | fire | 2.3 | 25 |  | .13 | [giant bombs](minds.md#giant-bombs) | script, 12, 38 |
| 47 | **Aeolian Wyvern** | 1000 | 300 | 40 | 20 | 35 | 350 | wind | 1 | 30 |  | 2 | [aeolian wyvern](minds.md#aeolian-wyvern) | script, 28 |
| 48 | its horn | 500 | 300 | 40 | 20 | 35 | 350 | wind | 1 | 30 | Wyvern Horn 50 |  | [aeolian wyvern](minds.md#aeolian-wyvern) | script, 28 |
| 49 | its horn | 500 | 300 | 40 | 20 | 35 | 350 | wind | 1 | 30 | Wyvern Horn 50 |  | [aeolian wyvern](minds.md#aeolian-wyvern) | script, 28 |
| 50 | fish, red | 25 | 50 | 30 | 10 | 0 | 30 | fire | 0.6 | 30 | Shark Fin 5 | .13; leaps .5 | [red and pale fish](minds.md#red-and-pale-fish) | 16 |
| 51 | fish, blue | 25 | 70 | 30 | 10 | 20 | 30 | water | 0.6 | 30 | Shark Fin 5 | .06 | [blue fish](minds.md#blue-fish) | 19 |
| 52 | fish, green | 25 | 50 | 23 | 10 | 20 | 30 | wind | 0.6 | 30 | Shark Fin 5 | .12 | [swimmers](minds.md#swimmers) | 23, 24, 32 |
| 53 | fish, yellow | 50 | 50 | 25 | 10 | 20 | 30 | earth | 0.7 | 30 | Shark Fin 5 | .11; .67 | [yellow fish](minds.md#yellow-fish) | 16 |
| 54 | fish, pale | 25 | 40 | 30 | 10 | 20 | 30 | none | 1 | 30 | Shark Fin 5 | .13; leaps .5 | [red and pale fish](minds.md#red-and-pale-fish) | script, 20 |
| 55 | jellyfish | 25 | 30 | 30 | 10 | 0 | 30 | fire | 1 | 100 | Jellystone 5 | .04 | [jellyfish](minds.md#jellyfish) | 19, 20, 31; kind 35 |
| 62 | **Archdevil** | 3000 | 0 | 50 | 20 | 30 | 250 | none | 1 | 30 |  | 0 | [archdevil](minds.md#archdevil) | script, 35 |
| 63 | his hand, at x = 10 | 300 | 0 | 30 | 20 | 50 | 250 | none | 1 | 50 |  | .12 | [archdevil](minds.md#archdevil) | script, 35 |
| 64 | his hand, at x = −10 | 300 | 0 | 30 | 20 | 50 | 250 | none | 1 | 50 |  | .12 | [archdevil](minds.md#archdevil) | script, 35 |
| 65 | a part of his | 300 | 0 | 50 | 20 | 50 | 250 | none | 1 | 30 |  | 0 | [archdevil](minds.md#archdevil) | script, 35 |
| 66 | **Shadow Elise** | 2000 | 0 | 15 | 10 | 30 | 600 | none | 1 | 0 |  | .18; .4 | [shadow elise](minds.md#shadow-elise) | script, 34 |
| 69 | **Archdevil, last form** | 2000 | 0 | 10 | 20 | 20 | 250 | none | 1 | 30 |  | 0 | [archdevil last form](minds.md#archdevil-last-form) | script, 36 |
| 70 | his arm | 300 | 0 | 10 | 20 | 20 | 250 | none | 1 | 30 |  |  | [archdevil last form](minds.md#archdevil-last-form) | script, 36 |
| 71 | his arm | 300 | 0 | 10 | 20 | 20 | 250 | none | 1 | 30 |  |  | [archdevil last form](minds.md#archdevil-last-form) | script, 36 |
| 72 | a part of his | 300 | 0 | 10 | 20 | 0 | 250 | none | 1 | 30 |  |  | [archdevil last form](minds.md#archdevil-last-form) | script, 36 |
| 74 | eyeball, blue | 95 | 40 | 30 | 10 | 30 | 30 | water | 1 | 30 |  | .11 | [eyeballs](minds.md#eyeballs) | 18, 19, 20; script, 29 |
| 75 | eyeball, green | 105 | 40 | 30 | 10 | 30 | 30 | wind | 1 | 30 |  | .11 | [eyeballs](minds.md#eyeballs) | 26, 27, 32; script, 29 |
| 76 | ghost, purple | 65 | 40 | 30 | 10 | 30 | 30 | wind | 1 | 30 | Broken Seal 5 | .13 | [ghosts](minds.md#ghosts) | 26, 27 |
| 77 | ghost, orange | 85 | 40 | 30 | 10 | 40 | 30 | earth | 1 | 30 | Broken Seal 10 | .13 | [ghosts](minds.md#ghosts) | 32, 33 |
| 78 | knight of the last palace | 200 | 20 | 20 | 70 | 0 | 30 | none | 0.9 | 25 |  | .11 | [knights](minds.md#knights) | 31, 32 |
| 79 | giant mushroom | 600 | 400 | 13 | 0 | 20 | 30 | earth | 1.5 | 25 |  | .06 | [giant mushroom](minds.md#giant-mushroom) | 15 |
| 80 | giant hermit | 600 | 500 | 20 | 10 | 15 | 30 | earth | 2 | 25 |  | .44 | [giant hermit](minds.md#giant-hermit) | 15 |
| 81 | giant skeleton | 800 | 250 | 15 | 10 | 0 | 40 | earth | 1.5 | 25 | Charred Lizard 100 | .11 | [giant skeleton](minds.md#giant-skeleton) | script, 19 |
| 82 | giant ghost | 800 | 40 | 30 | 10 | 0 | 30 | wind | 1.4 | 30 | Broken Seal 100 | .13 | [ghosts](minds.md#ghosts) | 22 |
| 83 | giant bomb, blue | 500 | 70 | 35 | 10 | 15 | 40 | water | 2.3 | 25 |  | .13 | [giant bombs](minds.md#giant-bombs) | 20; script, 38 |
| 84 | giant bomb, green | 500 | 70 | 45 | 10 | 20 | 40 | wind | 2.3 | 25 |  | .13 | [giant bombs](minds.md#giant-bombs) | 27; script, 38 |
| 85 | small skeleton | 30 | 10 | 15 | 10 | 0 | 40 | earth | 0.7 | 5 | Charred Lizard 3 | .11 | [caterpillar and skeletons](minds.md#caterpillar-and-skeletons) | kind 82 |
| 86 | giant eyeball | 800 | 40 | 30 | 10 | 35 | 30 | earth | 2.3 | 30 |  | .11 | [eyeballs](minds.md#eyeballs) | 29 |
| 87 | porcupine, red | 60 | 10 | 60 | 10 | 0 | 30 | fire | 0.7 | 25 | Toothpicks 5 | .18 | [porcupines](minds.md#porcupines) | script, 44 in a dungeon |
| 88 | porcupine, blue | 60 | 10 | 20 | 10 | 0 | 30 | water | 0.6 | 25 | Toothpicks 5 | .18 | [porcupines](minds.md#porcupines) | script, 22 |
| 89 | porcupine, yellow | 60 | 10 | 20 | 10 | 0 | 30 | earth | 0.7 | 25 | Toothpicks 5 | .18 | [porcupines](minds.md#porcupines) | 32 |
| 90 | **dark wyvern** | 1000 | 300 | 40 | 20 | 35 | 350 | wind | 1 | 30 |  | 2 | [aeolian wyvern](minds.md#aeolian-wyvern) | dungeon |
| 91 | its horn | 500 | 300 | 40 | 20 | 35 | 350 | wind | 1 | 30 | Black Horn 1000 |  | [aeolian wyvern](minds.md#aeolian-wyvern) | dungeon |
| 92 | its horn | 500 | 300 | 40 | 20 | 35 | 350 | wind | 1 | 30 | Black Horn 1000 |  | [aeolian wyvern](minds.md#aeolian-wyvern) | dungeon |
| 93 | **Gold Wyvern** | 1000 | 300 | 40 | 20 | 35 | 350 | none | 1 | 30 |  | 2 | [aeolian wyvern](minds.md#aeolian-wyvern) | dungeon |
| 94 | its horn | 500 | 300 | 40 | 20 | 35 | 350 | none | 1 | 30 | Gold Horn 1000 |  | [aeolian wyvern](minds.md#aeolian-wyvern) | dungeon |
| 95 | its horn | 500 | 300 | 40 | 20 | 35 | 350 | none | 1 | 30 | Gold Horn 1000 |  | [aeolian wyvern](minds.md#aeolian-wyvern) | dungeon |
| 96 | the Archdevil's bomb | 80 | 70 | 25 | 10 | 0 | 40 | fire | 1 | 25 | Gunpowder 5 | .2 | [archdevil](minds.md#archdevil) | kind 62 |

### People and props

| kind | what | seen |
|---|---|---|
| 7, 8 | Elma, and what goes with her in the scene (`book.idx`) | the opening of the first ruin's boss; before the wyvern |
| 9, 10, 57, 58, 59 | villagers (`murabito_01` .. `05`) | the town. 57 walks: 120 ticks at 0.05, 120 standing, then back |
| 26 | pigeon: flies up in a circle when she is within 10 | the town |
| 31 | the merchant | the forest, the dungeon |
| 32 | the fisherman; in the forest the one who has the third music thing (item 55) | the plains, map 39 |
| 56 | Elma, smaller, by variant | the crab's opening, the town, map 37 |
| 60 | Aira (`aira_chibi`) | the plains' lessons, the palace |
| 61 | the priest *(by the file's name, `bouzu`)* | map 37 |
| 73 | a figure (`chibi_dot`) that grows in over 20 ticks | map 30 |

Their function is `ai_426f60()` (`0x426f60`) for 9, 10, 31 to 33 and 57 to 61: they stand, facing −z, until a script turns them. 7, 8 and 56 play their part by the map's clock `0x9b27398`. Kinds 33, 67 and 68 have rows but neither a map nor a script uses them; 37 is only the row for shots without an owner.

## To add an enemy

1. **A row in the table of kinds.** 97 to 99 are free. Every column counts but +0x38; for a small sprite take over kind 2's row and change HP, coins, attack to element, size, and what it leaves. With a hit radius of 0 only a blow's own radius can still meet it.
2. **Its look.** A sprite: a character number with its list and its sheet (55 fit, all used; `clips_load()`, `map_load()`), clip 1 for being hurt and 6 for the attack. A model: a slot, a loader entry in `s_needs`, spans of its clips and a case in `actors_clips()` (without one the last table is taken), and joints `point_01` on if it strikes from them.
3. **A mind:** a case in `actor_ai()` (`actor.c`). Copy `ai_426a50()`, the simplest whole one. Set +0x9c8 for a flyer, +0x9c0 to let it off the leash. End each attack with state and clock at 0: a stagger puts it there from anywhere.
4. **Where it is:** a row for the map at `0x4dff50` (before the −1), or a call of `actor_spawn()` *and* a row with −2 for its picture. At most 128 at once.
5. **Its death:** a line in `k_fx` (`die_small()`); without one it bursts like the rest.
6. **The lists that know kinds by number:** `kind_here()` if it is to move behind events; `actor_move()` for a longer leash; `hits.c` for guards and parts; the map's script if the way is to open without it.

## Oddities

- **+0x434 is never counted down** for ordinary actors (only the loose parts of the golem and the wyvern do it). Whatever a Tornado has lifted falls and leaps at a tenth for the rest of its life. The original's code is the same.
- The tenth of HP by the save flag is taken again each time a hand of the Archdevil comes back.
- An actor that finds no free record is not placed and not counted, and the numbers of all after it shift by one. No map comes near 128.
- Two of the parts' ways to come loose (the wyvern's horns falling off) have code that nothing reaches: a dead horn is simply gone.

## Not known

- What +0x38 of the table was for, and +0x398 of the record.
- The kinds 33, 67 and 68.
- `0x5ddc6c` keeps the first ten kinds killed on a map; nothing reads it.
