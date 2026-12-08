/* app.c — the main loop's frame pieces */
#include "app.h"

app_calls g_app_calls = {
    (void (*)(void))0x465850u,
    (void (*)(void))0x459170u,
    (uint32_t (*)(void))0x47b790u,
};

/* FUN_00466030: one logic step, called fps-mode + 1 times per pacer tick (0x4661a0). No frame: both calls run at the
 * entry ESP, the third is a tail jump (its EAX is the step's). */
uint32_t app_step(void)
{
    g_app_calls.pad_poll();       /* 0x465850 */
    g_app_calls.scene_update();   /* 0x459170 */
    return g_app_calls.audio_update();   /* 0x47b790 */
}
