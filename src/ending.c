/* ending.c — src/ending.h */
#include "ending.h"
#include "gate.h"
#include "retail_data.h"

RETAIL_STATIC(0x57fd10, int32_t, s_staff_t, );   /* the staff roll's tick (0x41b0c0 counts it) */

/* FUN_0041b070 */
uint32_t staff_roll_start(void)
{
    gc0(0x41b070, 0x479030u);
    s_staff_t = 0;
    return gc2(0x41b089, 0x430740u, 0x42000000u, 0xc2800000u);   /* (32.0f, −64.0f) */
}

/* FUN_0041b0a0 */
int32_t staff_roll_done(void) { return s_staff_t >= 6240; }
