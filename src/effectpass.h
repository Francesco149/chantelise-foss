/* effectpass.h — drops, shots and effects that are one textured quad (names: leads) */
#pragma once
#include <stdint.h>

void drops_draw(void);                    /* FUN_0040f850 */
void bound_reset(void);                   /* FUN_00410ed0: forget which texture was bound last */
void bound_texture(uint32_t texture);     /* FUN_00410ee0: bind it unless it is */
