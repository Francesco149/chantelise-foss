/* herwalk.h — her step carried out: bodies, ledges, walls, the ground (names: leads) */
#pragma once
#include <stdint.h>

void her_walk(void);                      /* FUN_0046ce40 */
int32_t footing(float x, float y, float z, float dx, float dy, float dz, uint32_t hit);   /* FUN_0046cdb0: the ground after that step: 1; 2 none (hit: -100) */
