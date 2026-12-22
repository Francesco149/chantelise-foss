/* rooms.h — fourteen maps' tick scripts, reached by map_tick()'s tail jumps only (names: the game's list of places, or leads) */
#pragma once

void grand_stair_tick(void);              /* FUN_0044a440: map kind 4, Grand Staircase: the secret opens with every torch out */
void hall_tick(void);                     /* FUN_0044a7a0: map kind 6, Hall: … with every crate (kind 4) broken */
void cave_tick(void);                     /* FUN_0044ab20: map kind 7, Cave: … when the first and only one beaten is of kind 3 */
void volcano_path_tick(void);             /* FUN_0044f1b0: map kind 11, Volcano Path: the wall beside her breathes fire; every crate broken */
void colliseum_tick(void);                /* FUN_0044b020: map kind 16, Colliseum: foes without end; ten seconds off the ground */
void ruins_bridge_tick(void);             /* FUN_00450a50: map kind 19, Bridge to the Ruins: both ends in one go; a door to open */
void spiral_corridor_tick(void);          /* FUN_00450ec0: map kind 20, Spiral Corridor: up, round a ledge; a talk at the first visit */
void waterways_tick(void);                /* FUN_00451d90: map kind 24, Waterways: the wraiths are not counted; go far without a fight */
void bug_tomb_tick(void);                 /* FUN_00452740: map kind 27, Emperor-Bug's Tomb: to the far end, high up, unhurt */
void tempest_path_tick(void);             /* FUN_004534e0: map kind 30, The Tempest: to a high place in thirty seconds */
void lonely_ship_tick(void);              /* FUN_0044b350: map kind 41, The Lonely Ship: three come in one after another */
void forest_second_tick(void);            /* FUN_0044cb70: map kind 44, Forest, the Second: beaten, a last one comes; then the secret */
void forest_pit_tick(void);               /* FUN_0044ceb0: map kind 45, the pit in the forest: her sister talks, then she falls on */
void forest_cave_tick(void);              /* FUN_0044d280: map kind 46, the forest's Cave: the secret is to stand still two seconds */
