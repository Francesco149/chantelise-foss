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
