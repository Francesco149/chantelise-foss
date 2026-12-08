/* test_scene.c — FUN_00459170's input edges (title-flow.md "Input edges"): edge = held & ~prev; autorepeat = held on the
 * press, then 13 ticks later and every 5 after (timer 12 → 0, fires at 0, reloads 4); a release clears both. The gates are unbound (return 0) on the host. */
#include "check.h"
#include "scene.h"

int main(void)
{
    g_scene = 0;
    int rpt_ticks[64], n = 0;
    for (int t = 0; t < 40; t++) {
        g_pad[0].held = 0x10;
        scene_update();
        if (t == 0) CHECK(g_pad[0].edge == 0x10, "press edge %#x", g_pad[0].edge);
        else CHECK(g_pad[0].edge == 0, "t%d edge %#x while held", t, g_pad[0].edge);
        if (g_pad[0].rpt) rpt_ticks[n++] = t;
    }
    static const int want[] = { 0, 13, 18, 23, 28, 33, 38 };   /* press; the timer 12 counts down, fires at 0 and reloads 4 */
    CHECK(n == (int)(sizeof want / sizeof *want), "%d autorepeats", n);
    for (int i = 0; i < n; i++) CHECK(rpt_ticks[i] == want[i], "autorepeat %d at t%d, want t%d", i, rpt_ticks[i], want[i]);
    g_pad[0].held = 0;
    scene_update();
    CHECK(g_pad[0].edge == 0 && g_pad[0].rpt == 0 && g_pad[0].timer == 12 && g_pad[0].prev == 0, "release");
    CHECK(g_pad[1].edge == 0 && g_pad[1].rpt == 0, "slot 1 untouched");
    puts("test_scene: ok");
    return 0;
}
