/* shots.h — the 512 shots, hers and enemies' (the "ESHOT" table). Names: leads. */
#pragma once
#include <stdint.h>

void shots_spawn(uint8_t *e, int32_t pattern, int32_t w4);   /* FUN_004426c0: actor e fires: 1 shot (43: 6; 50 54: 8) into free records */
int32_t shot_serial(void);                                   /* FUN_00441440: 0, 1, 2, .. */
