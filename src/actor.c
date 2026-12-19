/* actor.c — src/actor.h */
#include "actor.h"
#include "gate.h"
#include "x87.h"
#include "rng.h"
#include "crt.h"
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

RETAIL_STATIC(0x9c5af10, uint32_t, s_map, );         /* the current map's record (a VA) */
#define MAP_I32(off) (*(const int32_t *)(uintptr_t)(s_map + (off)))
#define EFFECT 0x443b50u   /* (0, x, y, z, effect, scale, how many) */

static uint32_t fbits(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static void effect(uint32_t site, float x, float y, float z, uint32_t id, float scale, uint32_t n)
{
    uint32_t a[7] = { 0, fbits(x), fbits(y), fbits(z), id, fbits(scale), n };
    gcn(site, EFFECT, 7, a);
}

/* FUN_0046dd40 */
void player_map_effects(void)
{
    if (MAP_I32(0x1b20) != 0 && s_pl_t % 100 == 0) effect(0x46dd8e, s_pl_pos[0], (float)((long double)s_pl_pos[1] + 2.0f), s_pl_pos[2], 24, 1.0f, 2);
    if (MAP_I32(0x1b24) != 0) effect(0x46ddd5, s_pl_pos[0], (float)((long double)s_pl_pos[1] + 2.0f), s_pl_pos[2], 79, 1.0f, 2);
    if (MAP_I32(0x1b28) != 0 && s_pl_t % 2 == 0) effect(0x46de30, s_pl_pos[0], (float)((long double)s_pl_pos[1] + 2.0f), s_pl_pos[2], 88, 1.0f, 1);
    if (MAP_I32(0x1b30) != 0 && s_pl_t % 15 == 0) effect(0x46de81, s_pl_pos[0], s_pl_pos[1], s_pl_pos[2], 63, 2.0f, 1);
    if (MAP_I32(0x1b2c) != 0 && s_pl_t % 32 == 0) effect(0x46ded5, s_pl_pos[0], s_pl_pos[1], s_pl_pos[2], 86, 1.0f, 1);
}

RETAIL_STATIC(0x5e1520, const int32_t, s_tri_kind, [778248 * 4]);   /* a mesh triangle's kind: 38 dwords a triangle, 778248 a mesh (count: not RE'd) */
#define KIND(e) I32((e) + 0x420)
#define E(o) F32(e + (o))          /* +0x3ec x y z, +0x3f8 speed, +0x404 push, +0x410 home, +0x3dc the ground */
#define SCALE(o, k) (E(o) = (float)((long double)E(o) * (k)))

static int32_t tri_kind(int32_t mesh, int32_t tri) { return s_tri_kind[778248 * mesh + 38 * tri]; }

static void actor_step(uint8_t *e, const float *k)
{
    uint32_t a[4] = { fbits((float)((long double)E(0x3f8) + E(0x3ec))), fbits(E(0x3f0)), fbits((float)((long double)E(0x3f4) + E(0x400))), A(e + 0x9d0) };
    if (gcn(0x42c8c1, 0x42ebd0u, 4, a) != 0) {
        I32(e + 0x3dc) = I32(e + 0x9dc);
        if (tri_kind(I32(e + 0x9e4), I32(e + 0x9e0)) == 1 && MAP_I32(0x1ad8) != 0) { I32(e + 0x3f8) = 0; I32(e + 0x400) = 0; }
        long double dx = (long double)E(0x3f8) + E(0x3ec) - s_pl_pos[0], dz = (long double)E(0x3f4) + E(0x400) - s_pl_pos[2];
        long double d = dx * dx + dz * dz;
        if (d > 0.0f) d = x87_fsqrt(d);
        long double h = (long double)E(0x3f0) - s_pl_pos[1];
        if (h < 0.0f) h = -h;
        long double top = (long double)k[11] * k[9];
        top += top;
        if (h < top) {                               /* touching the player: slower */
            long double r = x87_fcos(h * 1.5707964f / top) * k[10] * k[9];
            if (r < 0.0f) r = 0.0f;
            if (d < r && KIND(e) != 63 && KIND(e) != 64 && KIND(e) != 29) { SCALE(0x3f8, 0.3f); SCALE(0x400, 0.3f); }
        }
    } else I32(e + 0x3dc) = (int32_t)0xc2c80000u;    /* -100.0 */
    long double vx = E(0x3f8), vy = E(0x3fc);
    float vz;
    if (I32(e + 0xac4) > 0) {
        vx *= 0.2f;
        if (I32(e + 0x434) != 0) vy *= 0.2f;
        E(0x3f0) = (float)(vy + E(0x3f0));
        vz = (float)((long double)E(0x400) * 0.2f);
    } else {
        vz = E(0x400);
        if (I32(e + 0x434) != 0) vy *= 0.1f;
        E(0x3f0) = (float)(vy + E(0x3f0));
    }
    E(0x3ec) = (float)(vx + E(0x3ec) + E(0x404));
    E(0x3f4) = (float)((long double)vz + E(0x3f4) + E(0x40c));
    SCALE(0x404, 0.95f); SCALE(0x40c, 0.95f);
    if (E(0x3f0) < E(0x3dc)) { I32(e + 0x3fc) = 0; I32(e + 0x3f0) = I32(e + 0x3dc); }
}

/* rays from the body outwards: pushed back out of walls */
static void actor_walls(uint8_t *e, int32_t rays)
{
    char *fr = g_gate.buf(0x42c860u);                /* retail's frame: the hit record at entry - 0x40, t in the third argument's slot */
    uint8_t *hit = (uint8_t *)fr + 0x28;
    float *t = (float *)(void *)(fr + 0x74);
    int32_t rows = I32(e + 0x9c8) != 0 ? 2 : 1;
    for (int32_t j = 0; j != rows; j++) {
        int32_t kind = KIND(e);
        float y = (float)((long double)E(0x3f0) + 0.6f);
        if (kind == 66) y = (float)((long double)E(0x3f0) + 0.8f);
        if (kind == 15) y = (float)((long double)E(0x3f0) + 1.0f);
        if (j == 1) {
            y = (float)((long double)E(0x3dc) + 0.8f);
            long double lo = (long double)E(0x3f0) - 5.0f;
            if (y < lo) y = (float)lo;
        }
        float n = (float)rays;
        for (int32_t q = 0; q != rays; q++) {
            const float *k = (const float *)(const void *)&s_actor_kind[25 * KIND(e)];
            long double a = (long double)q * 6.2831855f / n;
            float r = (float)((long double)k[21] * k[9] * 1.2f);
            float dx = (float)(x87_fsin(a) * r), dz = (float)(x87_fcos(a) * r);
            I32(hit + 0x14) = 0; I32(hit + 0x10) = 0;
            *t = 0.0f;
            uint32_t g[8] = { fbits(E(0x3ec)), fbits(y), fbits(E(0x3f4)), fbits(dx), 0, fbits(dz), A(t), A(hit) };
            if (gcn(0x42cdfc, 0x42f110u, 8, g) == 0) continue;
            uint32_t w = (uint32_t)tri_kind(I32(hit + 0x14), I32(hit + 0x10));
            if (w > 2 && w != 7) continue;
            long double in = 1.0f - (long double)*t;
            E(0x3ec) = (float)(E(0x3ec) - in * dx);
            E(0x3f4) = (float)(E(0x3f4) - in * dz);
        }
    }
}

/* FUN_0042c860 */
uint32_t actor_move(uint8_t *e, uint32_t i, float dist)
{
    const int32_t *k = &s_actor_kind[25 * KIND(e)];
    if (I32(e + 0xa5c) == 0) actor_step(e, (const float *)(const void *)k);
    if (I32(e + 0x9bc) == 0 || I32(e + 0x430) > 0) { SCALE(0x3f8, 0.82f); SCALE(0x400, 0.82f); }
    SCALE(0x3fc, 0.98f);
    long double yaw = (long double)s_cam_yaw + E(0x41c);
    if (KIND(e) == 66) I32(e + 0x18) = (int32_t)(int64_t)((yaw + 0.3926991f) * 1.2732395f + 8.0f) & 7;
    else I32(e + 0x18) = 2 * ((int32_t)(int64_t)((yaw + 0.031415928f) * 0.63661975f + 4.0f) & 3) + 1;
    long double v = (long double)E(0x3f8) * E(0x3f8) + (long double)E(0x400) * E(0x400), sp = 0.0f;
    float v4 = (float)v;
    if (v > 0.0f) sp = x87_fsqrt(v4);
    /* wall checks every tick when fast, else every 2nd (near), 4th or 8th */
    uint32_t ph = (uint32_t)I32(e + 0x394) ^ i;
    int due = sp > 0.02f || (ph & (!(dist >= 60.0f) ? 1u : sp < 0.01f ? 7u : 3u)) == 0;
    if (I32(e + 0x9c4) == 0 && due) actor_walls(e, k[22]);
    if (I32(e + 0x9c0) == 0) {                       /* the leash to its home */
        float hx = E(0x410), dx = (float)((long double)hx - E(0x3ec));
        long double hz = E(0x418), dz = hz - E(0x3f4), d = dz * dz + (long double)dx * dx, r = 30.0f;
        if (d > 0.0f) d = x87_fsqrt(d);
        switch (KIND(e)) {
        case 66: r = 40.0f; break;
        case 18: case 50: case 53: r = 50.0f; break;
        case 63: case 64: r = 60.0f; break;
        }
        if (d > r) {
            E(0x3ec) = (float)(hx - r * dx / d);
            E(0x3f4) = (float)(hz - dz * r / d);
        }
    }
    if (KIND(e) == 55 && I32(e + 0xa90) == 1) {      /* kept 18 from the middle */
        float ax = -E(0x3ec);
        long double az = -(long double)E(0x3f4), d = az * az + (long double)ax * ax;
        if (d > 0.0f) d = x87_fsqrt(d);
        else { d = 0.01f; az = 0.01f; }
        if (d < 18.0f) {
            E(0x3ec) = (float)((long double)ax * -18.0f / d);
            E(0x3f4) = (float)(az * -18.0f / d);
        }
    }
    return (uint32_t)++I32(e + 0x394);
}

RETAIL_STATIC(0x9b2760c, int32_t, s_9b2760c, );
RETAIL_STATIC(0x4dfe50, const float, s_crab_spot, [4][2]);   /* (+-28, -27), (+-28, 24) */

/* each kind's AI (+0x9c8: 0 falls, 1 / 2 floats; +0x9c4: no walls) */
static void actor_ai(uint8_t *e)
{
#define AI(site, fn) gc1(site, fn, A(e)); return
    switch (KIND(e)) {
    case 4: AI(0x42afc4, 0x4295a0u);
    case 15: AI(0x42afd2, 0x425920u);
    case 30: I32(e + 0x9c8) = 1; AI(0x42afea, 0x427130u);
    case 29: AI(0x42aff8, 0x41faa0u);
    case 34: AI(0x42b006, 0x424c00u);
    case 63: case 64: AI(0x42b014, 0x422db0u);
    case 62: case 65: AI(0x42b022, 0x423ff0u);
    case 69: case 70: case 71: case 72: AI(0x42b030, 0x423800u);
    case 35: I32(e + 0x3d8) = s_9b2760c; AI(0x42b04a, 0x421040u);
    case 47: case 90: case 93: AI(0x42b058, 0x4217e0u);
    case 22: case 23: case 24: case 25: AI(0x42b066, 0x425fb0u);
    case 80: AI(0x42b074, 0x426150u);
    case 36: case 78: AI(0x42b082, 0x426450u);
    case 21: case 87: case 88: case 89: AI(0x42b090, 0x426800u);
    case 2: AI(0x42b09e, 0x426a50u);
    case 14: AI(0x42b0ac, 0x425da0u);
    case 81: AI(0x42b0ba, 0x4273a0u);
    case 3: if (I32(e + 0xa90) != 0) { AI(0x42b0df, 0x428680u); } AI(0x42b0d2, 0x427600u);
    case 66: AI(0x42b0ed, 0x4278c0u);
    case 38: case 85: AI(0x42b0fb, 0x428970u);
    case 44: case 76: case 77: I32(e + 0x9c8) = 2; AI(0x42b113, 0x41ec20u);
    case 82: I32(e + 0x9c8) = 2; AI(0x42b12b, 0x41ef40u);
    case 55: I32(e + 0x9c8) = 2; AI(0x42b143, 0x41f380u);
    case 45: I32(e + 0x9c8) = 2; AI(0x42b15b, 0x41e840u);
    case 0: case 39: case 74: case 75: case 86: I32(e + 0x9c8) = 1; AI(0x42b173, 0x41e840u);
    case 18: I32(e + 0x9c8) = 1; AI(0x42b18b, 0x41f650u);
    case 51: I32(e + 0x9c8) = 1; AI(0x42b1a3, 0x41e610u);
    case 50: case 54: AI(0x42b1b1, 0x41c0c0u);
    case 52: AI(0x42b1bf, 0x41bec0u);
    case 53: AI(0x42b1cd, 0x426c70u);
    case 11: case 12: AI(0x42b1db, 0x41c470u);
    case 28: AI(0x42b1e9, 0x41bce0u);
    case 40: I32(e + 0xa90) = 3; AI(0x42b201, 0x41e260u);
    case 1: case 13: case 20: case 27: AI(0x42b201, 0x41e260u);
    case 19: AI(0x42b20f, 0x41df10u);
    case 46: case 83: case 84: AI(0x42b21d, 0x41d2e0u);
    case 41: case 42: case 43: AI(0x42b22b, 0x41cc80u);
    case 96: AI(0x42b239, 0x422b00u);
    case 16: case 17: AI(0x42b247, 0x41c5f0u);
    case 79: AI(0x42b255, 0x41c900u);
    case 7: AI(0x42b263, 0x429410u);
    case 56: AI(0x42b271, 0x4290d0u);
    case 8: AI(0x42b27f, 0x428d60u);
    case 73: AI(0x42b28d, 0x426ef0u);
    case 9: case 10: case 31: case 32: case 33: case 57: case 58: case 59: case 60: case 61: I32(e + 0x9c4) = 1; AI(0x42b2a5, 0x426f60u);
    case 26: I32(e + 0x9c8) = 1; I32(e + 0x9c4) = 1; AI(0x42b2c7, 0x427190u);
    }
#undef AI
    E(0x3f8) = (float)(x87_fsin(E(0x41c)) * 0.12f);
    E(0x400) = (float)(x87_fcos(E(0x41c)) * 0.12f);
    E(0x41c) = (float)((long double)E(0x41c) + 0.01f);
}

static void shake_and_se(uint32_t shake, uint32_t se_site, uint32_t se)
{
    gc4(shake, 0x446a90u, 8, 4, 4, 0x3f800000u);
    gc1(se_site, 0x47b710u, se);
}

/* held (+0x430 ticks of stagger / death, or +0xac8): kind 29's landing dust, kind 34 off the arena's corners */
static void actor_held(uint8_t *e)
{
    int32_t kind = KIND(e);
    if (kind == 29) {
        if (I32(e + 0x30 + 4 * I32(e + 0x2c)) != 16) return;
        if (I32(e + 0x430) == 100 || I32(e + 0x430) == 82) {
            shake_and_se(0x42b349, 0x42b353, 352);
            for (int i = 0; i != 8; i++) {
                float f = (float)i;
                long double r = (long double)rand01() - 0.5f;
                float x = (float)(r + (E(0x3ec) - x87_fsin(E(0x41c)) * f));
                r = (long double)rand01() - 0.5f;
                float z = (float)(r + x87_fcos(E(0x41c)) * f + E(0x3f4));
                effect(0x42b3e1, x, 0.5f, z, 43, 0.4f, 1);
            }
        }
        if (I32(e + 0x430) == 20) {
            shake_and_se(0x42b40f, 0x42b419, 360);
            for (int i = 0; i != 8; i++) {
                float x = (float)((long double)rand01() - 0.5f + E(0x3ec));
                float z = (float)((long double)rand01() - 0.5f + E(0x3f4));
                effect(0x42b46a, x, 0.5f, z, 43, 0.4f, 1);
            }
        }
    } else if (kind == 34) {
        for (int i = 0; i != 4; i++) {
            long double dx = (long double)s_crab_spot[i][0] - E(0x3ec), dz = (long double)s_crab_spot[i][1] - E(0x3f4);
            float dzf = (float)dz;
            long double d = dz * dzf + dx * dx;
            if (d > 0.0f) d = x87_fsqrt(d);
            if (!(d < 19.0f)) continue;
            I32(e + 0x9c4) = 1;
            E(0x3f8) = (float)(dx * 0.01f + E(0x3f8));
            E(0x400) = (float)((long double)dzf * 0.01f + E(0x400));
        }
        if (E(0x3f0) < -5.0f) { E(0x3f0) = -5.0f; I32(e + 0x430) = 0; }
    } else if (I32(e + 0x9c8) == 1) SCALE(0x3fc, 0.75f);
}

/* FUN_0042af80 */
void actor_think(uint8_t *e)
{
    if (I32(e + 0x430) > 0 || I32(e + 0xac8) > 0) actor_held(e);
    else actor_ai(e);
    if (I32(e + 0x9c8) == 0) {
        long double v = (long double)E(0x3fc) - 0.05f;
        E(0x3fc) = (float)v;
        if (KIND(e) != 4 && v < -0.7f) E(0x3fc) = -0.7f;
    }
}

/* ---- 3D actors: which vertex frame each of the model's parts shows ---- */
typedef struct { int32_t first, last, hold; } clip;  /* ms: first..last; hold 0: loops */
RETAIL_STATIC(0x4df994, const clip, s_clip_golem, [11]);      /* (sizes: up to the next table) */
RETAIL_STATIC(0x4dfa18, const clip, s_clip_29, [19]);
RETAIL_STATIC(0x4dfafc, const clip, s_clip_hand, [4]);        /* kinds 63 64 70 71 */
RETAIL_STATIC(0x4dfb2c, const clip, s_clip_62, [14]);         /* 62 69 */
RETAIL_STATIC(0x4dfbd4, const clip, s_clip_crab, [15]);
RETAIL_STATIC(0x4dfc88, const clip, s_clip_35, [14]);
RETAIL_STATIC(0x4dfd30, const clip, s_clip_47, [18]);         /* 47 90 93 */
RETAIL_STATIC(0x4dfe08, const clip, s_clip_rest, [6]);

static int32_t ms_frame(long double ms) { return (int32_t)(int64_t)(ms * 16.666666f); }

/* the two blended states (+0x30), their clocks (+0x50), 100 parts each (+0x70, +0x200) */
static void clip_pair(uint8_t *e, const clip *tab)
{
    for (int j = 0; j != 2; j++) {
        float *t = (float *)(void *)(e + 0x50 + 4 * j);
        const clip *c = &tab[I32(e + 0x30 + 4 * j)];
        long double a = c->first, len = (long double)c->last - a;
        if (!(len > *t)) *t = c->hold != 0 ? (float)len : (float)((long double)*t - len);
        for (int i = 0; i != 100; i++) I32(e + 0x70 + 400 * j + 4 * i) = ms_frame(a + *t);
    }
}

/* kinds 47 90 93: state 6 at 1.5 x speed */
static void clip_pair_scaled(uint8_t *e)
{
    for (int j = 0; j != 2; j++) {
        float *t = (float *)(void *)(e + 0x50 + 4 * j);
        int32_t st = I32(e + 0x30 + 4 * j);
        const clip *c = &s_clip_47[st];
        long double k = st == 6 ? 1.5f : 1.0f, a = c->first, len = ((long double)c->last - a) / k;
        if (!(len > *t)) *t = c->hold != 0 ? (float)len : (float)((long double)*t - len);
        for (int i = 0; i != 100; i++) I32(e + 0x70 + 400 * j + 4 * i) = ms_frame(k * *t + a);
    }
}

/* kind 35: four state pairs, each over its own run of parts */
static void clip_parts(uint8_t *e, uint32_t state, uint32_t part, int n)
{
    for (uint32_t j = 0; j != 2; j++) {
        float *t = (float *)(void *)(e + state + 0x20 + 4 * j);
        const clip *c = &s_clip_35[I32(e + state + 4 * j)];
        float len = (float)((long double)c->last - c->first);
        if (!(*t < len)) {
            if (c->hold != 0) *t = len;
            else {
                long double v = *t;
                do v -= len; while (!(v < len));
                *t = (float)v;
            }
        }
        for (int i = 0; i != n; i++) I32(e + 0x70 + 400 * j + 4 * (part + (uint32_t)i)) = ms_frame((long double)c->first + *t);
    }
}

/* FUN_0042a760 */
uint32_t actors_clips(void)
{
    for (int n = 0; n != 128; n++) {
        uint8_t *e = s_actor[n];
        if (I32(e + 0x424) == 0 || I32(e + 0xaac) > 0 || I32(e + 0xaa4) > 0 || s_actor_kind[25 * KIND(e)] == 0) continue;
        switch (KIND(e)) {
        case 4:
            clip_pair(e, s_clip_golem);
            /* part 25 sways */
            I32(e + 0xd4) = I32(e + 0x264) = ms_frame(x87_fsin((long double)I32(e + 0x394) * 0.1f) * 2.5f + 667.5f);
            break;
        case 48: case 49: case 91: case 92: case 94: case 95: case 5: case 6: {   /* as its owner */
            int32_t o = I32(e + 0x9cc);
            if (o == -1) break;
            const uint8_t *s = s_actor[o];
            I32(e + 0x28) = *(const int32_t *)(const void *)(s + 0x28);
            for (uint32_t i = 0; i != 400; i += 4) {
                I32(e + 0x70 + i) = *(const int32_t *)(const void *)(s + 0x70 + i);
                I32(e + 0x200 + i) = *(const int32_t *)(const void *)(s + 0x200 + i);
            }
            break;
        }
        case 29: clip_pair(e, s_clip_29); break;
        case 63: case 64: case 70: case 71: clip_pair(e, s_clip_hand); break;
        case 65: case 72:                            /* as actor 0 */
            for (uint32_t i = 0; i != 800; i += 4) I32(e + 0x70 + i) = I32(s_actor[0] + 0x70 + i);
            I32(e + 0x28) = I32(s_actor[0] + 0x28);
            I32(e + 0x2c) = I32(s_actor[0] + 0x2c);
            break;
        case 62: case 69: clip_pair(e, s_clip_62); break;
        case 34: clip_pair(e, s_clip_crab); break;
        case 35:
            clip_parts(e, 0x30, 0, 100);
            clip_parts(e, 0x38, 18, 22);
            clip_parts(e, 0x40, 48, 6);
            clip_parts(e, 0x48, 40, 8);
            break;
        case 47: case 90: case 93: clip_pair_scaled(e); break;
        default: clip_pair(e, s_clip_rest);
        }
    }
    return 128;
}

/* ---- dying ---- */
RETAIL_STATIC(0x9b27414, int32_t, s_9b27414, );      /* 120 as a boss starts to die (lead: the bgm fade) */
RETAIL_STATIC(0x9b27420, int32_t, s_9b27420, );
RETAIL_STATIC(0x9b27454, int32_t, s_9b27454, );
RETAIL_STATIC(0x9b27394, int32_t, s_9b27394, );      /* the last boss's phase, its ticks */
RETAIL_STATIC(0x9b27398, int32_t, s_9b27398, );
RETAIL_STATIC(0x9b272b0, int32_t, s_9b272b0, );
RETAIL_STATIC(0x9b272ac, uint32_t, s_slot, );
RETAIL_STATIC(0x9b272dc, uint32_t, s_map_no, );
RETAIL_STATIC(0x9c3c368, const uint8_t, s_save, [3][17068]);
RETAIL_STATIC(0x9c5b01c, const int32_t, s_map_kind, [1742 * 64]);
RETAIL_STATIC(0x5dfca4, int32_t, s_dead_n, );
RETAIL_STATIC(0x5ddc6c, int32_t, s_dead, [10]);      /* the first 10 kinds killed on this map */

#define AGE(e) I32((e) + 0xaa0)
static void clip_to(uint32_t site, uint8_t *e, uint32_t size) { gc2(site, 0x41bae0u, A(e), size); }   /* its death clip (ai.c model_clip) */
static void se(uint32_t site, uint32_t id) { gc1(site, 0x47b710u, id); }
static void shake(uint32_t site, uint32_t t, uint32_t x, uint32_t y, float k) { gc4(site, 0x446a90u, t, x, y, fbits(k)); }
/* at its middle */
static void burst(uint32_t site, const uint8_t *ce, uint32_t id, float scale)
{
    uint8_t *e = (uint8_t *)(uintptr_t)ce;
    const float *k = (const float *)(const void *)&s_actor_kind[25 * KIND(e)];
    effect(site, E(0x3ec), (float)((long double)k[9] * k[11] + E(0x3f0)), E(0x3f4), id, scale, 1);
}
static void dead_note(int32_t kind)
{
    if (s_dead_n < 10) s_dead[s_dead_n] = kind;
    s_dead_n++;
}

static void die_15(uint8_t *e)
{
    E(0x3f0) = (float)((long double)-AGE(e) * 0.07f);
    if (AGE(e) == 1) {
        if (I32(e + 0xa90) == 2) s_9b27414 = 120;
        shake(0x42b7a8, 120, 4, 4, 1.0f);
        se(0x42b7b2, 369);
        I32(e + 0xa5c) = 1;
        clip_to(0x42b7c4, e, 5);
    }
    if (AGE(e) == 120) I32(e + 0x424) = 0;
    float z = (float)(((long double)rand01() - 0.5f) * 5.0f + E(0x3f4));
    float x = (float)(((long double)rand01() - 0.5f) * 5.0f + E(0x3ec));
    effect(0x42b824, x, 0.5f, z, 43, 0.3f, 1);
    if ((AGE(e) & 0xf) != 0) return;
    se(0x42b83f, 328);
    x = (float)(((long double)rand01() - 0.5f) * 3.0f + E(0x3ec));
    float y = (float)((long double)rand01() * 3.0f);
    z = (float)(((long double)rand01() - 0.5f) * 3.0f + E(0x3f4));
    effect(0x42b8a3, x, y, z, 15, 0.4f, 1);
    effect(0x42b8b6, x, y, z, 3, 0.2f, 1);
}

/* the last boss's hands: sink, back up after 1200 ticks */
static void die_hand(uint8_t *e)
{
    I32(e + 0xa5c) = 1;
    clip_to(0x42c670, e, 1);
    if (AGE(e) == 1)
        for (int i = 20; i != 0; i--) {
            uint32_t v = gc0(0x42c687, 0x4383c0u);
            uint32_t a[7] = { A(&s_pl_anim), (uint32_t)I32(e + 0x3e0), (uint32_t)I32(e + 0x3e4), (uint32_t)I32(e + 0x3e8), v, 1, 0x3f800000u };
            gcn(0x42c6ae, 0x446880u, 7, a);
        }
    if (AGE(e) == 1) {
        burst(0x42c6ee, e, 15, 0.8f);
        burst(0x42c71e, e, 2, 0.4f);
        se(0x42c728, 328);
        se(0x42c732, 319);
    }
    int32_t t = AGE(e);
    if (t >= 0 && t < 100) {
        long double a = (long double)t * 0.1f;
        if (a > 1.5707964f) a = 1.5707964f;
        E(0x3f0) = (float)((x87_fcos(a) - 1.0f) * 3.0f);
    }
    if (s_9b27394 >= 7 || t < 1200 || !(E(0x3f0) < 0.0f)) return;
    long double y = (long double)E(0x3f0) + 0.05f;
    E(0x3f0) = (float)y;
    if (y < 0.0f) return;
    I32(e + 0x3f0) = 0; I32(e + 0xa5c) = 0;
    I32(e + 0x428) = I32(e + 0x42c);
    if (s_save[s_slot][0x37ab] != 0) SCALE(0x42c, 0.1f);
    I32(e + 0x424) = 1;
}

static void die_69(uint8_t *e)
{
    I32(e + 0x9c8) = 2; I32(e + 0x3fc) = 0; I32(e + 0x9c0) = 1;
    if ((s_9b27394 == 6 && s_9b27398 >= 30) || s_9b27394 == 27) {
        if (s_9b27394 == 6 && s_9b27398 == 30) se(0x42ba3b, 368);
        effect(0x42ba6a, 0.0f, 8.0f, -15.0f, 104, (float)((long double)rand01() * 0.5f + 1.0f), 0xffffffffu);
    }
    if (s_9b27394 == 10) {
        E(0x3f0) = -40.0f;
        if (AGE(e) % 20 == 0) effect(0x42babe, E(0x3ec), -20.0f, E(0x3f4), 103, 1.0f, 1);
    } else if (AGE(e) >= 300) clip_to(0x42b959, e, 13);
    else if (AGE(e) >= 2) clip_to(0x42ba17, e, 12);
}

static void die_29(uint8_t *e)
{
    clip_to(0x42bada, e, 18);
    if (AGE(e) == 1) s_9b27414 = 120;
    if (AGE(e) == 20 || AGE(e) == 38) { shake(0x42bb12, 8, 4, 4, 1.0f); se(0x42bb1c, 360); }
    if (AGE(e) == 200) gc1(0x42bb32, 0x458e40u, 80);
    if (AGE(e) == 280 || AGE(e) == 284) {
        shake(0x42bb5f, 24, 4, 4, 1.0f);
        se(0x42bb69, 360);
        gc1(0x42bb70, 0x458e40u, 32);
    }
}

/* +0xa8c: knocked out, up again at 100 */
static void die_knocked(uint8_t *e)
{
    if (AGE(e) == 1) { gc2(0x42bb94, 0x46c7d0u, A(e), 7); se(0x42bb9e, 335); }
    if (AGE(e) == 60) { gc2(0x42bbb2, 0x46c7d0u, A(e), 8); se(0x42bbbc, 334); }
    if (AGE(e) == 100) { gc0(0x42bbd1, 0x4011a0u); I32(e + 0x424) = 1; }
}

/* kinds 46 83 84 */
static void die_big(uint8_t *e)
{
    gc2(0x42c4fe, 0x46c7d0u, A(e), 7);
    I32(e + 0x1c) = 0;
    if (AGE(e) == 1) {
        dead_note(KIND(e));
        s_9b27420 = 60;
        burst(0x42c570, e, 93, 0.2f);
    }
    if (AGE(e) == 2) {
        shake(0x42c58c, 32, 16, 16, 2.0f);
        gc3(0x42c595, 0x4426c0u, A(e), 17, 1);
        gc1(0x42c59c, 0x458e40u, 32);
        se(0x42c5a6, 328);
    }
    if (AGE(e) % 8 == 2) { burst(0x42c5ed, e, 15, 1.0f); burst(0x42c61c, e, 2, 1.0f); }
    if (AGE(e) == 30) {
        I32(e + 0x424) = 0;
        if (I32(e + 0xad8) == 0) gc2(0x42c653, 0x42c830u, s_map_no, (uint32_t)I32(e + 0xab0));
    }
}

/* everything else goes in one tick: its sound and effect */
static void die_small(uint8_t *e)
{
    static const struct { uint8_t kind, id; uint16_t se; float scale; uint32_t site; } k_fx[] = {
        { 3, 38, 335, 1.5f, 0x42c364 }, { 38, 38, 335, 1.5f, 0x42c364 }, { 1, 37, 337, 1.0f, 0x42c32c }, { 20, 37, 337, 1.0f, 0x42c32c },
        { 28, 37, 337, 1.0f, 0x42c32c }, { 19, 37, 337, 2.0f, 0x42bd23 }, { 11, 56, 337, 1.0f, 0x42c2f4 }, { 27, 56, 337, 1.0f, 0x42c2f4 },
        { 12, 57, 337, 1.0f, 0x42c2da }, { 24, 57, 337, 1.0f, 0x42c2da }, { 13, 58, 337, 1.0f, 0x42bd66 }, { 18, 70, 337, 1.0f, 0x42bda8 },
        { 36, 122, 337, 1.0f, 0x42bde5 }, { 78, 123, 337, 1.0f, 0x42be04 }, { 50, 124, 337, 1.0f, 0x42be41 }, { 51, 125, 337, 1.0f, 0x42be7e },
        { 52, 126, 337, 1.0f, 0x42be9d }, { 53, 127, 337, 1.0f, 0x42beda }, { 54, 128, 337, 1.0f, 0x42bf17 }, { 55, 129, 337, 1.0f, 0x42bf39 },
        { 87, 135, 337, 1.0f, 0x42bf79 }, { 88, 134, 337, 1.0f, 0x42bfb9 }, { 89, 136, 337, 1.0f, 0x42bfdb }, { 44, 137, 337, 1.0f, 0x42c01b },
        { 77, 138, 337, 1.0f, 0x42c05b }, { 76, 139, 337, 1.0f, 0x42c07d }, { 39, 140, 337, 1.0f, 0x42c29f }, { 45, 140, 337, 1.0f, 0x42c29f },
        { 74, 141, 337, 1.0f, 0x42c0ce }, { 75, 142, 337, 1.0f, 0x42c10e }, { 17, 143, 0, 1.0f, 0 }, { 23, 143, 0, 1.0f, 0 }, { 25, 144, 0, 1.0f, 0 },
        { 16, 71, 337, 1.0f, 0x42c257 }, { 22, 71, 337, 1.0f, 0x42c257 }, { 21, 73, 337, 1.0f, 0x42c187 }, { 0, 40, 319, 1.0f, 0x42c1c3 },
        { 2, 39, 319, 1.0f, 0x42c21f }, { 14, 39, 319, 1.0f, 0x42c21f }, { 255, 15, 319, 0.4f, 0x42c1e7 },   /* the rest */
    };
    if (AGE(e) == 1) dead_note(KIND(e));
    if (AGE(e) < 0) return;
    I32(e + 0x424) = 0;
    if (I32(e + 0xad8) == 0) gc2(0x42bc4d, 0x42c830u, s_map_no, (uint32_t)I32(e + 0xab0));
    shake(0x42bc60, 8, 4, 4, 1.0f);
    if (KIND(e) == 45)                               /* its group (+0xadc) dies with it */
        for (int i = 0; i != 128; i++) {
            uint8_t *o = s_actor[i];
            if (I32(o + 0x424) != 1 || KIND(o) != 45 || I32(o + 0xadc) != I32(e + 0xadc) || I32(o + 0xae0) == I32(e + 0xae0)) continue;
            I32(o + 0x428) = 0; I32(o + 0xa8c) = 0; AGE(o) = 0;
            I32(o + 0x424) = 2;
        }
    int32_t kind = KIND(e);
    if (kind == 41 || kind == 42 || kind == 43 || kind == 96) {
        se(0x42c37e, 328);
        burst(0x42c3ad, e, 15, 0.8f);
        burst(0x42c3dc, e, 2, 0.4f);
        shake(0x42c3ec, 16, 4, 4, 1.0f);
        gc3(0x42c41a, 0x4426c0u, A(e), 17, s_map_kind[s_map_no * 1742u] == 38 ? 2 : 1);
        kind = KIND(e);
        if (kind == 42) burst(0x42c4bc, e, 131, 1.0f);
        else if (kind == 43) burst(0x42c4bc, e, 132, 1.0f);
        else if (kind == 41 || kind == 96) burst(0x42c4bc, e, 130, 1.0f);
    } else {
        int i = 0;
        while (k_fx[i].kind != 255 && k_fx[i].kind != kind) i++;
        if (kind == 18) gc0(0x42bd9e, 0x401540u);
        if (k_fx[i].se != 0) se(k_fx[i].site, k_fx[i].se);
        burst(0x42c4bc, e, k_fx[i].id, k_fx[i].scale);
    }
    burst(0x42c4eb, e, 2, 0.2f);
}

/* FUN_0042b6c0 */
void actor_die(uint8_t *e)
{
    E(0x3fc) = (float)((long double)E(0x3fc) - 0.05f);
    int32_t age = ++AGE(e);
    switch (KIND(e)) {
    case 4:
        if (s_9b272b0 == 0 && age == 20) se(0x42b736, 539);
        if (AGE(e) == 1) s_9b27414 = 120;
        clip_to(0x42b754, e, 10);
        break;
    case 15: die_15(e); break;
    case 35:
        E(0x3f0) = 12.0f;
        gc5(0x42b8de, 0x420dd0u, A(e), 13, 13, 13, 13);
        s_9b27454 = 0;
        break;
    case 47: case 90: case 93: I32(e + 0x9bc) = 0; clip_to(0x42c81e, e, 15); break;
    case 34: clip_to(0x42b91b, e, 14); break;
    case 63: case 64: die_hand(e); break;
    case 62:
        if (age >= 302) clip_to(0x42b959, e, 13);
        else if (age >= 2) clip_to(0x42ba17, e, 12);
        break;
    case 65: clip_to(0x42b971, e, 12); break;
    case 72:
        I32(e + 0x9c8) = 2; I32(e + 0x3fc) = 0; I32(e + 0x9c0) = 1;
        if (age >= 300) clip_to(0x42b959, e, 13);
        else clip_to(0x42b9ae, e, 12);
        break;
    case 69: die_69(e); break;
    case 29: die_29(e); break;
    default:
        if (I32(e + 0xa8c) != 0) die_knocked(e);
        else if (KIND(e) == 46 || KIND(e) == 83 || KIND(e) == 84) die_big(e);
        else die_small(e);
    }
}

RETAIL_STATIC(0x5dbc24, uint32_t, s_drop, [1038][2]);    /* (size: up to its counter) */
RETAIL_STATIC(0x5ddc94, int32_t, s_drop_n, );

/* FUN_0042c830 */
uint32_t drop_push(uint32_t map, uint32_t item)
{
    int32_t n = s_drop_n;
    s_drop[n][0] = map; s_drop[n][1] = item;
    return (uint32_t)(s_drop_n = n + 1);
}

RETAIL_STATIC(0x9b273d4, int32_t, s_coin_calls, );
RETAIL_STATIC(0x9c48f22, const uint8_t, s_coin_bias, [4]);   /* 1, 2, 0, 3 (lead: an equipped item's) */

/* FUN_004383c0 */
int32_t coin_kind(void)
{
    int32_t v = crt_rand() & 3;
    if (s_map_kind[1742 * s_map_no] == 31 && v == 2 && (crt_rand() & 1) == 0) v = 0;
    if (++s_coin_calls & 1) {
        if (s_coin_bias[2]) v = 0;
        else if (s_coin_bias[0]) v = 1;
        else if (s_coin_bias[1]) v = 2;
        else if (s_coin_bias[3]) v = 3;
    }
    return (v + 1) & 3;
}

typedef struct bit_rec {                             /* a pickup (names: leads) */
    uint32_t pos[3];
    float v[3];
    int32_t w18[4];
    int32_t kind;                                    /* -1: free */
    int32_t phase;
    float k;
    int32_t w34, w38;
    uint32_t own;
    int32_t w40[16];
} bit_rec;
_Static_assert(sizeof(bit_rec) == 0x80, "retail layout");
RETAIL_STATIC(0x9cd2808, bit_rec, s_bits, [512]);

/* FUN_00446880 */
int32_t bits_spawn(uint32_t own, uint32_t x, uint32_t y, uint32_t z, uint32_t kind, int32_t n, float k)
{
    int32_t r = n, done = 0;
    if (n <= 0) return r;
    for (int i = 0; i != 512; i++) {
        bit_rec *b = &s_bits[i];
        if (b->kind != -1) continue;
        b->own = own;
        b->pos[0] = x; b->pos[1] = y; b->pos[2] = z;
        b->v[2] = 0.0f; b->v[1] = 0.0f; b->v[0] = 0.0f;
        int32_t ph = crt_rand() & 7;
        b->kind = (int32_t)kind;
        b->phase = ph;
        b->k = 1.0f;
        b->w38 = 0;
        float s = (float)(((long double)rand01() + 0.2f) * 0.5f);
        if (s_map_kind[1742 * s_map_no] != 38) s = (float)(((long double)rand01() * 0.2f + 1.0f) * 0.5f);
        long double al = (long double)rand01() * 6.2831855f;
        float a = (float)al;
        b->v[0] = (float)(x87_fsin(al) * s * k);
        b->v[1] = (float)(((long double)rand01() + 0.2f) * k * 0.5f);
        r = ++done;
        b->v[2] = (float)(x87_fcos(a) * s * k);
        if (done == n) break;
    }
    return r;
}

RETAIL_STATIC(0x539c10, int32_t, s_kills_15, );
RETAIL_STATIC(0x539c04, int32_t, s_kills_2, );

/* FUN_00401540 */
void kill_401540(void)
{
    int32_t k = s_map_kind[1742 * s_map_no];
    if (k != 43 && k != 10 && k != 26) return;
    if (++s_kills_15 == 15) { s_kills_15 = 0; gc2(0x40158e, 0x46ec70u, 243, 180); }
}

/* FUN_004011a0 */
void kill_4011a0(void)
{
    if (s_map_kind[1742 * s_map_no] != 6) return;
    if (++s_kills_2 == 2) { s_kills_2 = 0; gc2(0x4011e2, 0x46ec70u, 206, 180); }
}

/* ---- spawning (batch 11) ---- */
RETAIL_STATIC(0x9b27278, int32_t, s_spawned, );      /* every record taken so far */
RETAIL_STATIC(0x9b272b8, int32_t, s_dungeon, );      /* 1: hp by the floor below (lead: the survival dungeon) */
RETAIL_STATIC(0x9b272bc, int32_t, s_dungeon_floor, );
RETAIL_STATIC(0x9b272dc, int32_t, s_map_cur, );
RETAIL_STATIC(0x9b272ac, int32_t, s_slot_cur, );
#define MAP_TIER(m) (*(const int32_t *)(const void *)(uintptr_t)(0x9c5b01cu + 6968u * (uint32_t)(m)))
#define SLOT_WEAK(s) (*(const uint8_t *)(uintptr_t)(0x9c3c368u + 17068u * (uint32_t)(s) + 0x37abu))

/* FUN_0041b8b0 */
uint8_t *actor_slot(void)
{
    static const uint16_t zero[] = { 0xb14, 0xb1c, 0xad8, 0x9c0, 0x9bc, 0x9c4, 0x41c, 0x3f8, 0x3fc, 0x400, 0x404, 0x408, 0x40c, 0x9e8, 0xae4, 0x9c8, 0x438,
        0xad0, 0xad4, 0xa78, 0xa10, 0x1c, 0x20, 0x24, 0x430, 0x434, 0x43c, 0xa8c, 0xa84, 0xa98, 0xa6c, 0xa70, 0xa74, 0xaa4, 0xaa8, 0xa18, 0xa1c, 0xa20,
        0xa24, 0xa28, 0xa2c, 0xa30, 0xaa0, 0xab4, 0xab8, 0xabc, 0x394, 0xac0, 0xac4, 0x28, 0x2c, 0x390, 0xa5c, 0xa90, 0xa9c, 0xa94 };
    static const uint16_t none[] = { 0xadc, 0xae0, 0xa88, 0xacc, 0x14, 0x9cc };
    int32_t i = 0;
    while (i != 128 && I32(s_actor[i] + 0x424) != 0) i++;
    if (i == 128) return 0;
    uint8_t *e = s_actor[i];
    s_spawned++;
    for (int k = 0; k != 10; k++) { I32(e + 0xaec + 4 * k) = -1; I32(e + 0xa34 + 4 * k) = 0; }
    for (unsigned k = 0; k != sizeof zero / sizeof *zero; k++) I32(e + zero[k]) = 0;
    for (unsigned k = 0; k != sizeof none / sizeof *none; k++) I32(e + none[k]) = -1;
    I32(e + 0xae8) = i;
    E(0x3dc) = -1000.0f;
    E(0xa7c) = 1.0f; E(0xa80) = 1.0f;
    I32(e + 0x3d8) = 255;
    for (int k = 0; k != 8; k++) { I32(e + 0x30 + 4 * k) = 0; I32(e + 0x50 + 4 * k) = 0; }
    for (int k = 0; k != 100; k++) { I32(e + 0x70 + 4 * k) = 0; I32(e + 0x200 + 4 * k) = 0; }
    I32(e + 0x18) = 1;
    anim_set((anim_rec *)(void *)e, 0);
    return e;
}

/* FUN_0041b7e0 */
double actor_hp_scale(void)
{
    if (s_dungeon == 1) return (double)((long double)s_dungeon_floor * 0.062711865f + 1.3f);
    int32_t t = MAP_TIER(s_map_cur);
    return t >= 10 && t <= 17 ? 1.25 : t >= 18 && t <= 25 ? 1.5 : t >= 26 && t <= 33 ? 2.0 : t >= 34 && t <= 49 ? 2.5 : 1.0;
}

/* FUN_0041de00 */
uint8_t *actor_spawn(uint32_t x, uint32_t y, uint32_t z, int32_t kind)
{
    uint8_t *e = actor_slot();
    if (!e) return 0;
    rand01();                                        /* drawn and dropped */
    I32(e + 0x424) = 1; I32(e + 0xa10) = 0; I32(e + 0xaac) = 0;
    I32(e + 0xa14) = crt_rand() & 0x3f;
    I32(e + 0x420) = kind; I32(e + 0xa90) = 0;
    I32(e + 0x3ec) = (int32_t)x; I32(e + 0x3f0) = (int32_t)y; I32(e + 0x3f4) = (int32_t)z;
    I32(e + 0x410) = (int32_t)x; I32(e + 0x414) = (int32_t)y; I32(e + 0x418) = (int32_t)z;
    long double hp = (long double)actor_hp_scale() * s_actor_kind[25 * kind + 2];
    E(0x42c) = (float)hp;
    if (SLOT_WEAK(s_slot_cur) != 0) E(0x42c) = (float)(hp * 0.1f);
    I32(e + 0x428) = I32(e + 0x42c);
    I32(e + 0x41c) = 0x40490fdb;                     /* pi */
    I32(e + 0xa18) = 0; I32(e + 0xad8) = 1;
    return e;
}
