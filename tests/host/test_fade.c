/* test_fade.c — FUN_00458630 / 0x458830 / 0x458680 / 0x458790: the fade's phase / counter (src/fade.h) and the grid layout */
#include "check.h"
#include "fade.h"

int main(void)
{
    CHECK(fade_open(0, 17) == 1200, "open eax");
    CHECK(g_fade_phase == -1 && g_fade_count == 0 && g_fade_len == 17, "open state");
    int t = 0;
    while (g_fade_phase != 0) { fade_tick(); t++; CHECK(fade_done() == 0, "open never done"); }
    CHECK(t == 18 && g_fade_count == 0, "open ends after len + 1 ticks (%d)", t);
    CHECK(fade_tick() == 0, "idle tick");
    fade_close(0, 5);
    CHECK(g_fade_phase == 1 && g_fade_count == 1, "close state");
    for (t = 1; !fade_done(); t++) fade_tick();
    CHECK(t == 5 && g_fade_count == 5, "close done at len (t%d)", t);
    CHECK(fade_tick() == 6 && g_fade_count == 6 && fade_tick() == 6 && g_fade_count == 6, "close holds at len + 1");
    CHECK(fade_done() == 0, "done only at len exactly");
    fade_close(2, 100);
    for (t = 1; !fade_done(); t++) fade_tick();
    CHECK(t == 31, "kind 2 done at 31 (t%d)", t);
    puts("test_fade: ok");
    return 0;
}
