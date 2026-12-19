/* fieldsmall.h — small things of the field (names: leads) */
#pragma once
#include <stdint.h>

uint32_t mesh_shaded(uint32_t self, uint32_t mesh);   /* FUN_00404ae0 (ecx; pops 4): skinned by the vertex shader for its bones a vertex */
void map_talk_tick(void);                 /* FUN_004013d0: what the sisters say after some minutes in four kinds of map */
void gauge_frame_draw(float x, float y, float w, float filled);   /* FUN_00407830 */
int32_t actor_sighted(uint32_t e, float *off, int32_t anywhere);   /* FUN_0046eab0: she could aim at it; off: pixels from the middle */
uint32_t spell_line(void);                /* FUN_0046ecc0: the text for 0x9b27370; 0: none */
int32_t segments_cross(const uint32_t *a, const uint32_t *b);      /* FUN_0042fb10: x y, x y */
