/* quads.h — the quad batch (6 vertices a quad at 0x539d88, 32 bytes each), the turned quad, centred and revealed text, two textures. */
#pragma once
#include <stdint.h>

void quad_add(float *to, const float *from, uint32_t tex, uint32_t colour);       /* FUN_00405980: scales `to` in place */
void quad_add_whole(float *to, const float *from, uint32_t tex, uint32_t colour);   /* FUN_00405bc0: the same, the source rectangle not half a pixel short */
void quad_add_mirrored(float *to, const float *from, uint32_t tex, uint32_t colour);   /* FUN_004058d0 */
void quad_add_pixels(const float *to, const float *from, uint32_t tex, uint32_t colour);   /* FUN_00405910 */
void quad_turned(const float *at, const uint32_t *uv, uint32_t colour);           /* FUN_00407160 */
void text_centred(uint32_t x, uint32_t y, uint32_t text, uint32_t colour, uint32_t scale);   /* FUN_00467550: float bits */
int32_t text_revealed(uint32_t x, uint32_t y, uint32_t text, uint32_t colour, uint32_t scale, int32_t n);   /* FUN_0040a750 */
void wide_texture(void);                             /* FUN_00464f40 */
void magic_circle_texture(void);                     /* FUN_00464f90: the magic circle's render target */
