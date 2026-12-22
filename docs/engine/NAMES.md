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
| `mapscripts.c` `save_place()`, `saver()` (`0x446bd0`), header "the saving place" | where she saves | places the hidden chest (object kind 8, state 3) |
| `caverns.c` `lord_beaten()` (`0x446dd0`), called by many map scripts | a lord has been beaten | a place's condition is met: its hidden chest appears |
| `fieldsys.c` `map_done()` (`0x446c10`) | the map is done | the hidden chest's item is taken: the place's "Clear!" byte |
| `fieldparts.c` `found_hidden()` (`0x446da0`), `chest_opened()` "a hidden one" | a hidden thing was found | the chest built into the map (object kind 7) stays open |
| `fieldparts.c` `chest_holds()` (`0x438360`) | what a chest holds | what a barrel holds |
| `teller.c`, `map_teller_tick()`, `lastmenus.c`: "fortune teller" (also `README.md`, `heroine.md`) | the fortune teller | the priest, at the church door; the fortune teller's house (Elma's) is the third door |
| `plains.c` `girl()`, "the girl" | a girl | the fisherman (actor kind 32) |
| `plains.c` `bees`; `ruins.c` "something to find" | bees | actor kind 12, the purple slime |
| `caverns.c` `worm_hall_tick()`, `worm_up()`, `worms` | worms | actor kind 40, a slime (red sheet) |
| `caverns.c` `mages`, `plants` | mages; plants | actor kinds 24 and 25, big mushrooms |
| `meadow.c` `SISTER`, "her sister walks up"; `caverns.c` `HIM` | her sister; a man | actor kind 60, Aira |
| `caverns.c` `stone_lord_tick()` | a stone lord | the jellyfish boss's stage (kind 23) |
| `caverns.c` `wyvern_tick()` (kind 33) | the wyvern | the red moon's story scenes, no fight |
| `caverns.c` `tempest_tick()` (kind 31) | "The Tempest" (a place: kind 30) | the wyvern fight at Mountain Summit |
| `caverns.c` `last_stair_tick()`, `showdown_tick()` | (leads) | the places the game calls "The Showdown" (kind 38) and "The Last Battle" (39) |
| `caverns.c` `lords_down()`, `lord_room_set()` | lords that lie; a room | opened hidden chests; the boss is down (starts `boss.c`'s ending) |
| `PROMPT` (`0x9b273a4`; `town.c`, `plains.c`, `caverns.c` and others) | a prompt | the buttons a script holds her pad to; -1: the player's |
| `mapscripts.c` `AGAIN` (`0x9b272b0`) | entered again, by a warp | Practice Mode |
| `mapstart.c` comment "1: a boss stage (0x9b273d0)" | a boss stage | set for kinds 12..16; read only by effect drawing, as a picture variant |
| `smallbits.c` `worldmap_music()` (`0x477510`) | the world map's music | the map number of the dungeon's next floor |
| `smallbits.c` `map_kind_1_open()` (`0x44b770`) | something of kind 1 is open | whether things on this map drop anything |
| `actor.c` `drop_push()`, `s_drop` (`0x5dbc24`) | a drop | records an actor killed on a map |
| `scene.c` `FADE_OUT` (`0x458790`) | a fade out | `fade_open()` |
| `hits.c`, `hertick.c` `SHAKE` (`0x9b27420`) | the picture shakes | hit stop: the field stands still that many ticks (`field_step()`). The shaking is `0x446a90` |
| `scene.c` `scene_freeze()` (`0x458e40`), `ai.c` `FREEZE` | the game stops | starts the after-image |
| `hits.c` comment "slowed, burning" (+0xac4, +0xac0) | burning | paralysis, poison |
| `shottick.c` kind 0x1b "on her, while she rolls" | a dodge | the fishing float while the line is thrown (her state 12) |
| `shottick.c` `bottle()` "a moment after it lands" | a delay | bursts in the tick it lands |
| `shottick.c` `web()` | a web | the lord's yellow glue |
| `shots.h` "the 512 enemy shots" | only enemies' | hers too |
| `ailord.c` `kind_38_over()` (`0x446ba0`) | map 38 is over | the float has hit an actor there: the hidden chest appears |
| `caverns.c` `lord_beaten()` (`0x446dd0`) | a boss is beaten | the map's hidden chest appears (each map has its own condition) |
| `smallbits.c` `map_kind_1_open()` (`0x44b770`) | a map of kind 1 is open | whether enemies and things may drop anything here |
| `smallbits.c` `number_digits()` (`0x4467c0`) | digits of a number | drops coins of 100, 50 and 10 |
| `effecttick.c` kind 0x6e "falls out as a coin", `effectdraw.c` `coins()` | a coin | a stone |
| `fieldhp.c` `actor_hurt()` `kills` | the blow kills | 0 a plain blow (a skeleton gets up again), 1 magic, 2 a crystal's |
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
| `JAPANESE` (`text.c`, `quads.c`, `titledraw.c`, `maplists.c`, `overlay.c`) | Japanese text | `fontmode2`: all text in a Windows font |
| `smallbits.c` `banner_draw()` (`0x479a40`) | a banner | the yes / no box |
| `smallbits.c` `speech_reset()` (`0x430df0`) | speech | sets up the priest's screen |
| `scene.c` `s_maxhp_menu` (`0x9b27298`) | a grid to raise the maximum HP | the priest's screen over the field; it costs maximum HP |
| `huddraw.c` `practice_round()` | a round of practice | the floor banner of the Survival Dungeon |
| `screens.c` `menu_page_1()`, `menu_page_2()`, `menu_page_3()`; `chapter` in the second | numbers; the story's chapter | the pages items, spells, options; the stones she can load (`+0x26`) |
| `menu.c`, `menu.h` "status page", "magic-item list"; `shoptick.c` "magic page" | status; magic | the equipment page and its list of what can be worn |
| `menu.c` comment on `0x9e9e674` | weapon and item shop, else another | 1: the travelling merchant (no room, no voices) |
| `shopdraw.c` comment in `price()` "she bought already" (tab 1) | bought | sold |
| `fielddraw.c`, `fieldbits.c`, `actorpass.c`, `xfile.c` comments `D3DXMatrixPerspectiveFovLH` (`0x481733`), `fieldcam.c` `D3DXMatrixLookAtLH` (`0x4815eb`) | left-handed | right-handed (`d3dxmath.c`): what is in front has negative z |
| `shadows.c` comment "ZERO, INVSRCCOLOR: darkens" | destination × (1 − source) | the value is 3, `SRCCOLOR`: destination × source |
| `smallbits.c`, `quads.c` comments on format `0x1c4` | position, diffuse, texture | also a specular colour (0) |
| `fielddraw.c` `flat_actors_draw()` `height` | height | depth in the view (+0x440) |
| `effectdraw.c` `burning()` | burns | the bolts beside who is paralysed |
| `effectdraw.c` `sign()`, `sign_2()`, "words and marks", `SIGNS` | signs | pieces of a dying enemy; the sheet has also leaves, balls and glue |
| `effectdraw.c` `effects_draw()` `fire`, `dark` | crystals of fire, darkness | the Poison and the Paralysis Crystal (`0x9c48f19`, `0x9c48f1a`) |
| `effectdraw.c` `whirlwind()`, `whirlwind_eye()` (shot 35) | the Tornado | the Fire Wall; the Tornado (24) is effects 61, 62, 89 |
| `effectdraw.c` `trails()` "the same for her sister's" (shots 51 to 53) | the fairy's | enemies' |
| `effectdraw.c` `last_light()` (effect 13) | a light | black smoke |
| `effectdraw.c` `barrier()`, `well()`, `crown()` | (leads) | by look: nine blades in a row, four cones of light, eight blades in a ring |
| `effectpass.c` "twelve coins" (effect 108), "coins" (pickups 0 to 3) | coins | stones; the coins are pickups 4 to 6 |
| `effectpass.c` `splinters()` | splinters | blades of grass (21) and leaves (22, 24) |
| `fieldpass.c` `party_draw()` | draws the party | the fairy's shine and the see-through models |
| `overlay.c` `player_rings_draw()`, `quads.c` `small_texture()` | rings round her; a small texture | the magic circle, into its render target |
| `actorpass.c` `STONE`, `stones()` | stones to pick up | rocks (`train_iwa.x`) |
