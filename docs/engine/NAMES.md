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
| `effecttick.c` `stone_tick()`, `STONE` (`0x9ce2808`) | lying stones | the fish: the record's kind is a row of `fish.txt`, `big_things()` draws it with `fish_gyoei01.x` or the fish's picture; so also the headers `effecttick.h`, `mapstart.c` `records_9ce2834_reset()` |
| `actorpass.c` `big_things()` | big things | draws those fish |
| `actorpass.c` `carried()` | what she carries | draws the called-up spirits (`0x9c48f64`) |
| `fieldstep.c` `SCENE` comment; `meadow.c` "back to the title" | 1 world map, 8 the field; 8 the title | 1 the field, 8 the world map |
| `fieldstep.c` `leave()`, `again()` | leaves; plays again | to the first hidden map; to the world map |
| `fieldbits.c` `load_scene_2()`, `load_scene_7()` | load a scene | free the texture groups 2 and 7 |
| `lastmenus.c` `shop_started()` (`0x430e20`) | the shop starts | runs the fortune teller's tick |
| `lastmenus.c` `shop_assets()` (`0x45fdf0`) | the shop's pictures | the fortune teller's |
| `lastmenus.c` `over_tick()`, `over_start()` | after she fell | the leave menu (scene 2), which nothing opens |
| `lastmenus.c` `ending_tick()` (`0x45ab90`) | the ending | scene 5: an event, then the title; nothing enters it |
| `boot.c` `slots_reset()` (`0x466470`) | save slots | the glyph cache |
| `scene.c` `s_9dc0fe0`, `framedraw.c` `HELD` | the field behind a menu | a scene or map loader ran since the last full tick |
| `loader.c` `s_map_reload`, `mapload.c` `s_dungeon` (`0x9b272b8`) | a map change inside the field | the second is right: a dungeon run |
| `menu.c` comment on slot +`0x3630` | 0 a town or map, 1 map 0 | 1 is the town; 0 all else, gone on with at the world map |
| `audio.c` | 64 map records | 50 fit before the next block |
| `tables.c` comment on the fish lists | chosen by the rod | chosen by the fish map's colour |
| `eventdraw.c` comment on grey / yellow text | a thought | the message log being browsed |
| `fieldsys.c` comment on item kind 1 | a stone | it heals |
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
| `fieldcam.c` `aim_behind()` comment | pulls back while she stands still | after her death (`0x9b273e8`) |
| `actor.c` `coin_kind()`, `s_coin_bias` | coins | the colour of a stone; the four emblems |
| `fieldsys.c` `pickup_take()` comments | healing; a stone | Ferromin (full health); food |
| `ailord.c` `SPELL` | a spell of hers is under way | she is held fast (`0x9c48f58`) |
| `ailord.c`, `lord_struck()`, `caverns.c` `lord_brood()` | the first round's lord | Reginald Drisby (kind 29), the boss of the Rat Hole |
| `caverns.c` `stone_lord_tick()` (`0x44e7c0`) | a lord of stone | the Electrojelly's map |
| `caverns.c` `tempest_tick()` (`0x453840`), `wyvern_tick()` (`0x453f50`) | the tempest; the wyvern | the wyvern's map; the scene on map 30, without a wyvern |
| `caverns.c` `last_stair_tick()` (`0x455f70`), `showdown_tick()` (`0x4567e0`) | a stair; the showdown | the Archdevil's map (The Showdown); his last form's (The Last Battle) |
| `caverns.c` `lord_beaten()` (`0x446dd0`), `lord_room_set()` (`0x43f260`) | a lord is beaten; sets his room | opens a map's hidden chest; starts a boss' closing scene |
| `lastmaps.c` `map_tick_48()` (`0x44d990`) | map kind 48 | map kind 47 |
| `ai.c` `eater_*`, `twin_*`, `lead_*` | a pickup eater; twins; their leader | Shadow Elise (66); the Archdevil's hands (63, 64); his body (62) |
| `ai.c` `sway_to()` comment | behind the player | ahead of her, as the camera looks |
| `actor.c` `drop_push()` (`0x42c830`), `s_drop` | drops | the list of the killed: map, number in the map's rows |
| `actorrun.c` comment on `push()` | kinds 15 push each other | a kind 15 and any other actor |
| `shottick.c` comment on shot 27 | on her, while she rolls | the float of her fishing line |
| `smallbits.c` `worldmap_music()` (`0x477510`) | the world map's music | the map of the dungeon's next floor |
