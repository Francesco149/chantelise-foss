/* actor.c — src/actor.h */
#include "actor.h"
#include "gate.h"
#include "x87.h"
#include "retail_data.h"
#include <string.h>

#define A(p) ((uint32_t)(uintptr_t)(p))

/* FUN_0046c7d0 */
anim_rec *anim_set(anim_rec *a, int32_t state)
{
    if (a->want != state || state == 1) {
        a->want = state; a->frame = 0; a->t = 0; a->total = 0;
        a->state = state;
    }
    return a;
}

/* frames: 24 bytes each, +0 the picture (1023 / −1: end codes), +0x14 its ticks; 1024 bytes a state, 20568 a character */
RETAIL_STATIC(0x9b27838, uint8_t, s_anim, [0x114b30]);
#define ANIM(chr, frame, state, off) \
    (*(const int32_t *)(const void *)&s_anim[((uint32_t)(state) << 10) + 24u * ((uint32_t)(frame) + 857u * (uint32_t)(chr)) + (off)])

/* FUN_0046c800 */
anim_rec *anim_step(anim_rec *a, int32_t chr)
{
    int32_t f = a->frame, st = a->state;
    if (a->t >= ANIM(chr, f, st, 0x14u)) {
        a->frame = f + 1; a->t = 0;
        int32_t pic = ANIM(chr, f + 1, st, 0u);
        if (pic == 1023) {
            a->frame = f; a->t = 1;
            a->total++;
            return a;
        }
        if (pic == -1) { a->frame = 0; a->total = 0; }
    }
    a->t++;
    a->total++;
    return a;
}

RETAIL_STATIC(0x9c48b88, anim_rec, s_pl_anim, );
RETAIL_STATIC(0x9c48bb0, anim_rec, s_pl_anim2, );
RETAIL_STATIC(0x9c48bd8, anim_rec, s_pl_anim3, );
RETAIL_STATIC(0x9c48dbc, int32_t, s_pl_chr, );
RETAIL_STATIC(0x9c48d90, float, s_pl_pos, [3]);      /* px py pz */
RETAIL_STATIC(0x9c48da0, float, s_pl_vy, );
RETAIL_STATIC(0x9c48c10, float, s_pl_ground, );
RETAIL_STATIC(0x9c48c18, int32_t, s_pl_mode, );      /* 4: Chante stays where she is */
RETAIL_STATIC(0x9c48c1c, float, s_ch_pos, [3]);      /* lead: Chante, hovering beside the player */
RETAIL_STATIC(0x9c48c38, float, s_ch_bob, );
RETAIL_STATIC(0x9c48edc, int32_t, s_pl_t, );
RETAIL_STATIC(0x9e6dd7c, float, s_cam_yaw, );

#define ANIM_STEP 0x46c800u

/* FUN_0046dee0 */
void player_tail(void)
{
    gc0(0x46dee1, 0x46dd40u);
    gc2(0x46def1, ANIM_STEP, A(&s_pl_anim), (uint32_t)s_pl_chr);
    gc2(0x46defd, ANIM_STEP, A(&s_pl_anim2), 1);
    gc2(0x46df09, ANIM_STEP, A(&s_pl_anim3), 42);
    gc2(0x46df15, 0x46c7d0u, A(&s_pl_anim), 0);
    long double v = (long double)s_pl_vy - 0.03f;
    s_pl_vy = (float)v;
    if (!(v >= -2.0f)) s_pl_vy = -2.0f;
    long double y = (long double)s_pl_pos[1] + s_pl_vy;
    s_pl_pos[1] = (float)y;
    if (!(y > s_pl_ground)) {
        s_pl_pos[1] = s_pl_ground;
        if (!(s_pl_vy >= 0.0f)) s_pl_vy = 0.0f;
    }
    if (s_pl_mode != 4) {
        long double g = s_pl_ground, h = (long double)s_pl_pos[1] - 5.0f;
        if (h > g) g = (float)h;
        long double a = -(long double)s_cam_yaw;
        s_ch_pos[0] = (float)(((long double)s_pl_pos[0] - x87_fcos(a) - s_ch_pos[0]) * 0.1f + s_ch_pos[0]);
        s_ch_pos[1] = (float)((x87_fsin((long double)s_pl_t * 0.04f) * 0.2f + g + 3.0f - s_ch_pos[1]) * 0.1f + s_ch_pos[1]);
        s_ch_pos[2] = (float)((x87_fsin(a) + s_pl_pos[2] - s_ch_pos[2]) * 0.1f + s_ch_pos[2]);
        s_ch_bob = (float)(x87_fsin((long double)s_pl_t * 0.04f) * 0.2f + 3.1f);
    }
    s_pl_t++;
}

#define ACTOR_SZ 0xb20u
RETAIL_STATIC(0x57fd30, uint8_t, s_actor, [128][ACTOR_SZ]);
RETAIL_STATIC(0x5249f8, int32_t, s_actor_kind, [71 * 25 + 50]);   /* 100 bytes a kind (size: not RE'd): +0 model (0: a sprite), +4 its character */
#define I32(p) (*(int32_t *)(void *)(p))
#define F32(p) (*(float *)(void *)(p))

/* the kinds this loop runs (the others have their own tick) */
static int kind_here(int32_t k)
{
    switch (k) {
    case 7: case 8: case 9: case 10: case 26: case 31: case 32: case 33: case 34: case 56: case 60: case 62: case 63: case 64: case 65:
    case 69: case 70: case 71: case 72: return 1;
    default: return 0;
    }
}

/* FUN_0042d050 */
uint32_t actors_tick(void)
{
    for (uint32_t i = 0; i != 128; i++) {
        uint8_t *e = s_actor[i];
        int32_t kind = I32(e + 0x420);
        if (I32(e + 0x424) == 0 || !kind_here(kind)) continue;
        const int32_t *k = &s_actor_kind[25 * kind];
        long double dx = (long double)s_pl_pos[0] - F32(e + 0x410), dy = (long double)s_pl_pos[1] - F32(e + 0x414),
                    dz = (long double)s_pl_pos[2] - F32(e + 0x418);
        float d = (float)(dz * dz + dy * dy + dx * dx);
        if (d > 0.0f) d = (float)x87_fsqrt(d);
        if (I32(e + 0xaa4) > 0) continue;
        long double in = (long double)F32(e + 0xaa8) + 0.05f;
        F32(e + 0xaa8) = (float)in;
        if (in > 1.0f) F32(e + 0xaa8) = 1.0f;
        if (k[0] == 0) {
            if (I32(e + 0xac8) == 0) gc2(0x42d179, ANIM_STEP, A(e), (uint32_t)k[1]);
        } else {
            for (int j = 0; j < 2; j++) F32(e + 0x50 + 4 * j) = (float)((long double)F32(e + 0x50 + 4 * j) + 1.0f);
        }
        if (I32(e + 0x1c) > 0) I32(e + 0x1c)--;
        if (I32(e + 0x43c) > 0) I32(e + 0x43c)--;
        int32_t st = I32(e + 0x424);
        if (st == 2) gc1(0x42d1c7, 0x42b6c0u, A(e));
        else if (st == 1) {
            gc1(0x42d1d7, 0x42af80u, A(e));
            if (I32(e + 0x424) == 0) continue;
        }
        uint32_t db; memcpy(&db, &d, 4);
        gc3(0x42d1f0, 0x42c860u, A(e), i, db);
    }
    return gc0(0x42d20b, 0x42a760u);
}
