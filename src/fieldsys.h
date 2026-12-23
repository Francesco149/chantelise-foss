/* fieldsys.h — small parts of the field's tick (fieldstep.c calls them through its gates). Names: leads. */
#pragma once
#include <stdint.h>

void scene_lift(void);             /* FUN_00446e40: a map object (0x9dbe608) rises back to its place, shaking; the camera circles it */
void scene_arrival(void);          /* FUN_004556b0: one actor, then two more appear in the middle (kind 66); the camera circles */
void scene_map(void);              /* FUN_00446ff0: the camera on a point of the map (0x9dbe5f4) while its objects move */
void actors_animate(void);         /* FUN_0041bb80: only the sprite actors' animations */
void map_tick(void);               /* FUN_004406b0: the map kind's own script */
void fall_check(void);             /* FUN_00447bd0: below the map: hurt, then back at the last safe place after 60 ticks, or down */
void hidden_taken(void);           /* FUN_00446c10: the hidden chest's item is taken: the place's "Clear!" byte; a world whose six are gets its mark */
void pickup_take(int32_t kind);    /* FUN_0046e770: money (4..6), an item (7..) */
