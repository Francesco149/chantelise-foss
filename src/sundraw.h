/* sundraw.h — the sun and its flare, and where a point lands on the screen (names: leads) */
#pragma once
#include <stdint.h>

void sun_draw(void);                      /* FUN_00406ca0: the sun (or moon) before the map; how far off the screen's middle it is */
void flare_draw(void);                    /* FUN_004069f0: after everything: 14 spots on the line through the middle, the screen brightened */
void view_kept(void);                     /* FUN_00478910: the projection and the view as they are now, for in_sight */
void view_set(const uint32_t *projection, const uint32_t *view);                 /* FUN_00478a70 */
int32_t on_screen(uint32_t x, uint32_t y, uint32_t z, uint32_t out);             /* FUN_00478c80: raw floats; out: x, y (pixels), the depth as an integer; -> 1 */
void projected(uint32_t out, uint32_t v, uint32_t view);                         /* FUN_00478d70 */
void view_scale(uint32_t projection);     /* FUN_00478d00: half the screen times the projection's scale, 0x9e889d0 / d4 */
