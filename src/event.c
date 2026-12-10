/* event.c — src/event.h */
#include "event.h"
#include "gate.h"
#include "retail_data.h"
#include <string.h>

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

RETAIL_STATIC(0x9e0c334, uint32_t, s_9e0c334, );
RETAIL_STATIC(0x52a184, uint32_t, s_ev_pc, );       /* lead: the script's next command */
RETAIL_STATIC(0x9e0c174, int32_t, s_9e0c174, );
RETAIL_STATIC(0x9e0bb4c, int32_t, s_ev_bad, );      /* 1: the script didn't parse (never: 0x45c6e0 returns 1) */
#define EV_CMDS 0x9dc7478u                          /* the parsed commands, 12 bytes each: handler, a, b */

/* FUN_0045ad60 */
uint32_t evt_open_45ad60(uint32_t id)
{
    s_9e0c334 = id;
    gc0(0x45ad69, 0x406150u);
    gc0(0x45ad6e, 0x45ac00u);
    s_ev_pc = EV_CMDS;
    s_9e0c174 = 0; s_ev_bad = 0;
    uint32_t r = gc0(0x45ad89, 0x45c6e0u);
    if (r == 0) s_ev_bad = 1;
    return r;
}

/* the 10 event characters (112 bytes; floats as their dwords: +0xc 800.0, +0x14 / +0x18 2.0, +0x3c.. 8 × 255.0) */
RETAIL_STATIC(0x9e0bb70, uint32_t, s_ev_chr, [10][28]);
RETAIL_STATIC(0x9dcd238, uint8_t, s_ev_text, [0x3e800]);   /* the message rows, 256 bytes each */
RETAIL_STATIC(0x9e0bfd0, int32_t, s_9e0bfd0, [3]);         /* 0, −1, −1 */
RETAIL_STATIC(0x52a1e4, int32_t, s_52a1e4, );
RETAIL_STATIC(0x9e0c16c, int32_t, s_9e0c16c, [2]);         /* −1, 0 */
RETAIL_STATIC(0x9e0c308, int32_t, s_9e0c308, [11]);        /* 0x9e0c308..0x9e0c330: 0 */
RETAIL_STATIC(0x9e0c33c, int32_t, s_9e0c33c, );
RETAIL_STATIC(0x9e0c344, int32_t, s_9e0c344, );
RETAIL_STATIC(0x9e0bb30, int32_t, s_9e0bb30, );
RETAIL_STATIC(0x9e0bb3c, int32_t, s_9e0bb3c, [3]);
RETAIL_STATIC(0x9e0bb68, int32_t, s_9e0bb68, );
RETAIL_STATIC(0x9c5a958, int32_t, s_msg_speed, );          /* the option (save.c), clamped to 0..2 here */
RETAIL_STATIC(0x52a190, int32_t, s_msg_rate, );
RETAIL_STATIC(0x52a194, const int32_t, s_msg_rates, [3]) = { 16, 32, 1024 };

/* FUN_0045ac00 */
uint32_t evt_reset_45ac00(void)
{
    for (int i = 0; i < 10; i++) {
        uint32_t *c = s_ev_chr[i];
        memset(c, 0, sizeof s_ev_chr[i]);
        c[3] = 0x44480000u;
        c[5] = 0x40000000u; c[6] = 0x40000000u;
        for (int k = 15; k < 23; k++) c[k] = 0x437f0000u;
    }
    memset(s_ev_text, 0, sizeof s_ev_text);
    s_9e0bfd0[0] = 0; s_9e0bfd0[1] = -1; s_9e0bfd0[2] = -1;
    s_52a1e4 = -1;
    s_9e0c16c[0] = -1; s_9e0c16c[1] = 0;
    memset(s_9e0c308, 0, sizeof s_9e0c308);
    s_9e0c33c = 0; s_9e0c344 = 0; s_9e0bb30 = 0; s_9e0bb68 = 0;
    memset(s_9e0bb3c, 0, sizeof s_9e0bb3c);
    int32_t v = s_msg_speed;
    if (v < 0) {
        s_msg_speed = 0;
        return (uint32_t)(s_msg_rate = s_msg_rates[0]);
    }
    if (v > 2) s_msg_speed = v = 2;
    s_msg_rate = s_msg_rates[v];
    return (uint32_t)v;
}
