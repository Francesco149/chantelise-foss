# Names in `src/` that mislead

Found while documenting. To be renamed in one go, when no port module is in work; then this file goes. One line each: where, what the name says, what the code does.

| where | says | does |
|---|---|---|
| `framedraw.c` `WIPE` | a wipe | the pause counter |
| `framedraw.c` `TITLE` | the title | an event is running |
| `fieldbits.c` `loader_busy()` | a loader runs | the event's count of full-screen pictures |
| `fieldbits.c` `title_draw()` | draws the title | draws events |
| `fielddraw.c` `walkers_draw_*` | walking people | map objects |
| `boot.c` `samples_reset()` | sound samples | clears the debug text grid |
| `scene.h` "hit stop" | the game stops at a hit | read by drawing code only: an after-image |
| `effecttick.c` records at `0x9ce2808` | stones | `hertick.c` uses them as fish: which is it, or both? |
| `audio.c` | 64 map records | 50 fit before the next block |
| `hits.c` `by_spell()`, `by_blow()` | a spell's harm; a blow's or a thing's | the other way round: `by_spell()` is her sword (attack), `by_blow()` her spells (magic). Better: sword_harm, spell_harm |
| `hits.c` `ITEM` | the spell behind the shot | the thrower on her side: her own record (`0x9c48b88`) |
| `hits.c` `HER_BURN`, `burns()` | she burns | paralysis: half steps, prevented by the Antivenom |
| `hertick.c` `burning()` | burning | poison (purple; a tenth of full health a second) |
| `shotspawn.c` `REACH` (+0xb0) | how far it reaches | the factor on a spell's damage |
| `shotspawn.c` `SPIN` (+0xa4) | turning | the hit radius (`shottick.c` calls it `RADIUS`, and +0x90 `SPIN`) |
| `shotspawn.c` `FORCE` (+0xb4) | strength | the factor on how long it lasts (`shottick.c`: `SPAN`) |
| `shotspawn.c` `STAYS`, `SPLITS`, `SEEKS` (+0xb8, +0xb9, +0xba) | stays, splits, seeks | paralysis and poison in units of 150 ticks; how many hits it goes on after |
| `shotspawn.c` `gems` `many`, `third`, `big`, `last` | | the mixed stones: wind, earth, fire, water |
| `helperfly.c` `WATER` | the water's height | her own height (`0x9c48d94`) |
| `helperfly.c` `cast_voice()` | her shout at a cast | her shout at a charged blow |
| `fieldstep.c` `SCENE` comment | 1 the world map, 8 the field | 1 the field, 8 the world map |
| `fieldcam.c` `aim_behind()` comment | pulls back while she stands still | after her death (`0x9b273e8`) |
| `actor.c` `coin_kind()`, `s_coin_bias` | coins | the colour of a stone; the four emblems |
| `fieldsys.c` `pickup_take()` comments | healing; a stone | Ferromin (full health); food |
| `ailord.c` `SPELL` | a spell of hers is under way | she is held fast (`0x9c48f58`) |
