/* effects.h — the 4,096 effect records (the "EFFECT" table). Names: leads. */
#pragma once
#include <stdint.h>

/* FUN_00443b50: effect `kind` at (x, y, z), from 1 to 128 free records by kind (some kinds: n of them) */
void effect_spawn(const uint8_t *own, float x, float y, float z, int32_t kind, float size, int32_t n);
