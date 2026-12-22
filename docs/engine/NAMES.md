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
| `tables.c` comment on the fish lists | chosen by the rod | chosen by the fish map's colour |
| `eventdraw.c` comment on grey / yellow text | a thought | the message log being browsed |
| `fieldsys.c` comment on item kind 1 | a stone | it heals |
