/* rng.c — the game's random helpers */
#include "rng.h"
#include "crt.h"

/* FUN_0045d550: fild (rand() & 0x7fff); fmul dword [0x4d5a80] (= 2^-15) — exact at any x87 precision */
double rand01(void)
{
    return (double)(crt_rand() & 0x7fff) * (double)0x1p-15f;
}
