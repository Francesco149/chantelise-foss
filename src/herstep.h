/* herstep.h — where she can go and what she aims at (names: leads) */
#pragma once
#include <stdint.h>

int32_t kept_outside(const float *c, float r, float reach);   /* FUN_0046ca00: her step bent round a post at c; -> 1 it was */
int32_t aimed_at(void);                   /* FUN_00470630: the actor nearest the middle of the picture, else the nearest one; -1 */
int32_t both_sides(const uint32_t *a);    /* FUN_0042fc80: a0 .. a3 a line, then two points: not on one side of it */
int32_t side_of(float ax, float ay, float bx, float by, float x, float y);   /* FUN_0042fcf0: 1, 0, -1 (whole units) */
void shot_thrown(int32_t kind, uint32_t x, uint32_t y, uint32_t z, float way);   /* FUN_00442580: a shot of kind 38 in the first free slot (any other kind: in every free one) */
