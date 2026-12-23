/* clock.c — src/clock.h */
#include "clock.h"
#include "gate.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define SLOT(a) (*(uint32_t *)(uintptr_t)(a))        /* through retail's import table */
#define TIME_GET_TIME(site) gc0(site, SLOT(0x4d1250u))

/* FUN_00465f30: whether the counter works is read from the numbers (both were 0), not from what the calls return.
 * counter * 1000 / frequency, signed, the lower 32 bits: it starts again from 0 every 49.7 days since the machine's start */
uint32_t clock_ms(void)
{
    int64_t per_second = 0, now = 0;
    gc1(0x465f4e, SLOT(0x4d1104u), P(&per_second));  /* QueryPerformanceFrequency */
    gc1(0x465f59, SLOT(0x4d1108u), P(&now));         /* QueryPerformanceCounter */
    if (now == 0) return TIME_GET_TIME(0x465f6d);
    if (per_second == 0) return TIME_GET_TIME(0x465f87);
    return (uint32_t)((int64_t)((uint64_t)now * 1000u) / per_second);
}
