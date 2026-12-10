/* ending.h — the staff roll (leg 19: credits f50331; recet lead r_scene_staff_roll_tick 0x41b0c0) */
#pragma once
#include <stdint.h>

uint32_t staff_roll_start(void);   /* FUN_0041b070: 0x479030, tick 0x57fd10 = 0, 0x430740(32.0f, −64.0f) (its EAX) */
int32_t staff_roll_done(void);     /* FUN_0041b0a0: 0x57fd10 ≥ 6240 */
uint32_t staff_roll_tick(void);    /* FUN_0041b0c0: the credits' tick (×10 / ×40 with pad 0x20 / 0x40 held); 6240: the two closing events, the
                                    * 'Save your victory data?' prompt, the save, back to the title */
