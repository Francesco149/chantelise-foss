/* mapstart.h — a map starts: every field global back to its first value, then the map kind's own start */
#pragma once
#include <stdint.h>

uint32_t map_start(void);   /* FUN_00437740 */
uint32_t boss_end_reset(void);   /* FUN_0043f250 */
uint32_t kills_reset(void);      /* FUN_00401170 */
uint32_t records_reset(void);    /* FUN_0040d250 */
void bubble_reset(void);         /* FUN_00407020 */
uint32_t actors_reset(void);     /* FUN_0041b760 */
void records_9ce2834_reset(void);   /* FUN_0040d2c0 */
void timer_57ce0c_reset(void);      /* FUN_0040b0a0 */
