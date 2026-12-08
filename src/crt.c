/* crt.c — MSVC6 CRT functions the game calls (single-threaded libc) */
#include "crt.h"
#include "retail_data.h"

RETAIL_GLOBAL(0x536f60, uint32_t, g_crt_holdrand, ) = 1;

/* FUN_004c2900 rand(): the LCG 214013·x + 2531011, bits 16..30 */
int crt_rand(void)
{
    g_crt_holdrand = g_crt_holdrand * 214013u + 2531011u;
    return (int)((g_crt_holdrand >> 16) & 0x7fffu);
}
