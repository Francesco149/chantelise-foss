/* crt.h — the statically linked MSVC6 CRT (single-threaded libc: globals, no per-thread data), ported by replacement */
#pragma once
#include <stdint.h>

extern uint32_t g_crt_holdrand;   /* retail 0x536f60, the seed rand() steps (rhost pins it to 19937 at frame 0) */

int crt_rand(void);               /* FUN_004c2900 */
