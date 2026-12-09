/* event.c — src/event.h */
#include "event.h"
#include "gate.h"
#include "retail_data.h"

RETAIL_STATIC(0x9dbe61c, int32_t, s_evt_on, );     /* field.c: evt_447490 runs 0x447400 while set */
RETAIL_STATIC(0x9b2726c, int32_t, s_evt_id, );     /* lead: the event script id (0x45ad60's argument) */
RETAIL_STATIC(0x52a290, int32_t, s_ev_bgm_a, );    /* audio.c: the event's bgm selectors (lead) */
RETAIL_STATIC(0x52a294, int32_t, s_ev_bgm_b, );
RETAIL_STATIC(0x9b2728c, int32_t, s_event, );      /* scene.c: the event flag (2 here) */
RETAIL_STATIC(0x9e0bb48, int32_t, s_9e0bb48, );

/* FUN_00447400 */
uint32_t evt_start_447400(int32_t a, int32_t b, uint32_t c)
{
    s_evt_on = 0; s_evt_id = 0;
    s_ev_bgm_b = b; s_ev_bgm_a = a;
    s_event = 2;
    return gc1(0x44742e, 0x458b40u, c);
}

/* FUN_0045ab70 */
uint32_t evt_45ab70(void)
{
    s_9e0bb48 = 0;
    return gc1(0x45ab80, 0x45ad60u, (uint32_t)s_evt_id);
}
