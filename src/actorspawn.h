/* actorspawn.h — a map's actors as its table lists them; the five paths the leader's followers take. Names: leads. */
#pragma once
#include <stdint.h>

void map_actors(void);             /* FUN_00429e80: once a map: its 100 rows of 0x4dff50, in rings of 6 */
void paths_tick(void);             /* FUN_004249a0: each live path turns to her and steps 0.2; its last 200 places at 0x5d8d30 */
void path_start(uint32_t k);       /* FUN_00424940 */
