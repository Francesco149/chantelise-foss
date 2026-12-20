/* soundstart.h — DirectMusic: made before the first frame, dropped after the last (names: leads) */
#pragma once
#include <stdint.h>

uint32_t sound_make(void);     /* FUN_0047b2d0: the performance, 3 paths, 27 pieces of music, the WAVE resources; -> al: made */
uint32_t sound_unload(void);   /* FUN_0047c390 */
uint32_t sound_drop(void);     /* FUN_0047c460 */
