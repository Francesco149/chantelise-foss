/* clock.h — the game's clock. The product's; the harness has a virtual one in its place (tools/rhost/rhost.c hook_clock) */
#pragma once
#include <stdint.h>

uint32_t clock_ms(void);                             /* FUN_00465f30: milliseconds, from the performance counter, else timeGetTime */
