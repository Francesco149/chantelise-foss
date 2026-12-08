/* test_rng.c — crt_rand (FUN_004c2900) and rand01 (FUN_0045d550) against retail's own sequence from seed 1
 * (rhost --log-rand on title-newgame, f0: 41, 18467, 6334, 26500, 19169 — the MSVC rand() sequence) */
#include <string.h>
#include "check.h"
#include "crt.h"
#include "rng.h"

int main(void)
{
    static const int want[] = { 41, 18467, 6334, 26500, 19169, 15724, 11478, 29358, 26962, 24464 };
    g_crt_holdrand = 1;
    for (unsigned i = 0; i < sizeof want / sizeof *want; i++) {
        int r = crt_rand();
        CHECK(r == want[i], "draw %u: %d, want %d", i, r, want[i]);
    }
    CHECK(g_crt_holdrand == 0xdf90722bu, "seed after 10 draws %08x", g_crt_holdrand);   /* retail's log: draw 11 starts there */
    g_crt_holdrand = 1;
    double d = rand01();
    CHECK(d == 41.0 / 32768.0, "rand01 %.17g", d);
    g_crt_holdrand = 0x7fffffffu;
    for (int i = 0; i < 100000; i++) { d = rand01(); CHECK(d >= 0.0 && d < 1.0, "rand01 out of range %.17g", d); }
    puts("test_rng: ok");
    return 0;
}
