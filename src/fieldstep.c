/* fieldstep.c — src/fieldstep.h */
#include "fieldstep.h"
#include "ground.h"
#include "crt.h"
#include "gate.h"
#include "x87.h"
#include "retail_data.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define MAP I(0x9b272dcu)
#define KIND W(0x9c5b01cu + 6968u * (uint32_t)MAP)
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define SCENE W(0x9b27284u)                          /* the scene to go to: 1 the field, 8 the world map */
#define CLEAR I(0x9b273ecu)                          /* ticks into a dungeon floor's / map's "cleared" sequence */
#define DOWN I(0x9b273e8u)                           /* ... into the one after she falls */
#define TIME W(0x9b272b4u)                           /* ticks played on this map */
#define DUNGEON I(0x9b272b8u)
#define FLOOR I(0x9b272bcu)
#define BUTTON (W(0x9e6d7fcu) & 0x10)
RETAIL_STATIC(0x9c48d90, const float, s_pl_pos, [3]);
RETAIL_STATIC(0x9c48f44, const float, s_pl_hp, );

typedef struct pickup {                              /* 512 at 0x9cd2808 */
    float p[3], v[3], w18[3];
    float ground;                                    /* +0x24 */
    int32_t kind, age;                               /* +0x28: 0..3 bits and coins, 4..6 what she draws in (leads), -1 free */
    float scale;                                     /* +0x30 */
    int32_t w34, state, w3c;                         /* +0x38: 0 flies, 1 lies, 2 3 picked up */
    ground_hit at;                                   /* +0x40 */
} pickup;
_Static_assert(sizeof(pickup) == 128 && __builtin_offsetof(pickup, kind) == 0x28 && __builtin_offsetof(pickup, state) == 0x38 && __builtin_offsetof(pickup, at) == 0x40, "retail layout");
RETAIL_STATIC(0x9cd2808, pickup, s_pick, [512]);
#define PICKS W(0x57fd08u)
static int drawn_in(const pickup *k) { return k->kind == 4 || k->kind == 5 || k->kind == 6; }
static int small(const pickup *k) { return k->kind >= 0 && k->kind <= 3; }

static void sound(uint32_t site, uint32_t id) { gc1(site, 0x47b710u, id); }
/* from a map of kinds 42..48 (the hidden ones, lead): to the first of them, the map of kind 42 */
static int hidden(uint32_t kind) { return kind >= 42 && kind <= 48; }
static void to_first_hidden(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e)
{
    gc0(a, 0x461640u); gc0(b, 0x437690u);
    SCENE = 1;
    MAP = (int32_t)gc1(c, 0x468770u, 42);
    W(0x9b272b0u) = 0;
    gc0(d, 0x458b10u); gc2(e, 0x458790u, 0, 17);
}
static void to_worldmap(uint32_t a, uint32_t b, uint32_t c) { gc0(a, 0x461640u); SCENE = 8; gc0(b, 0x458b10u); gc2(c, 0x458790u, 0, 17); }

/* the survival dungeon's ten best (floor, ticks), best first */
static void record_run(void)
{
    const uint32_t t = SLOT + 0x4248;
    uint32_t c = 0;
    for (; c != 10; c++) {
        int32_t floor = I(t + 8 * c), ticks = I(t + 8 * c + 4);
        if (ticks == 0 || FLOOR > floor || (FLOOR == floor && (int32_t)TIME < ticks)) break;
    }
    if (c == 10) return;
    for (uint32_t k = 9; k > c; k--) { W(t + 8 * k) = W(t + 8 * k - 8); W(t + 8 * k + 4) = W(t + 8 * k - 4); }
    I(t + 8 * c) = FLOOR; W(t + 8 * c + 4) = TIME;
}

static void cleared(void)
{
    int32_t e = CLEAR;
    int closing = 0;
    if (e == 2) { sound(0x440941, 486); sound(0x44094b, 371); e = CLEAR; }
    if (I(0x9b273f0u) == 1 && e == 80) { sound(0x44096a, 367); sound(0x440974, 488); e = CLEAR; }
    if (e < 118) CLEAR = ++e;
    else if (BUTTON && e < 120) { CLEAR = 120; closing = 1; }
    if (!closing) {
        if (e == 2) {                                /* the best time for this map */
            uint32_t best = SLOT + 0x3b38 + 4 * KIND;
            I(0x9b273f0u) = 0;
            if (W(best) != 0 && W(best) <= TIME) return;
            I(0x9b273f0u) = 1;
            W(best) = TIME;
            e = CLEAR;
        }
        if (e < 120) return;
        closing = e == 120;
    }
    if (closing) { gc2(0x440a09, 0x458680u, 0, 17); CLEAR = 121; }
    if (gc0(0x440a41, 0x458830u) == 0) return;
    CLEAR = 0;
    if (hidden(KIND)) to_first_hidden(0x440a75, 0x440a7a, 0x440a87, 0x440a97, 0x440a9f);
    else to_worldmap(0x440acc, 0x440adb, 0x440ae3);
}

/* -> 1: the scene changes, this tick ends here */
static int fallen(void)
{
    if (DOWN == 60) {
        sound(0x440b24, W(0x9b27350u) != 0 ? 644 : W(0x9b2734cu) != 0 ? 571 : W(0x9b273acu) & 1 ? 476 : 477);
        if (DUNGEON != 0) record_run();
    }
    const int retry = W(0x9b272b0u) != 0;
    if (DOWN < 120) { DOWN++; return 0; }
    if (DOWN == 120) { if (BUTTON) { gc2(0x440d8b, 0x458680u, 0, 17); DOWN = 121; } return 0; }
    if (gc0(retry ? 0x440be8 : 0x440cf5, 0x458830u) == 0) return 0;
    if (!retry) {
        DOWN = 0;
        gc0(0x440d08, 0x461640u);
        MAP = hidden(KIND) ? (int32_t)gc1(0x440d34, 0x468770u, 42) : 0;
        gc0(0x440d49, 0x437690u);
        SCENE = 1;
        gc0(0x440d54, 0x458b10u); gc2(0x440d5c, 0x458790u, 0, 17);
        DOWN = 0;
        return 1;
    }
    if (hidden(KIND) && DUNGEON == 0) { to_first_hidden(0x440c22, 0x440c27, 0x440c34, 0x440c44, 0x440c4c); DOWN = 0; return 1; }
    DOWN = 0;
    to_worldmap(0x440c6b, 0x440c7a, 0x440c82);
    for (uint32_t i = 0; i != 5; i++) if (I(SLOT + 0x3634 + 4 * i) == 50) W(SLOT + 0x4298 + 4 * i) = 0;
    return 0;
}

static void push_out(pickup *k, float t, float dx, float dz)
{
    long double in = 1.0f - (long double)t;
    k->p[0] = (float)(k->p[0] - dx * in); k->p[2] = (float)(k->p[2] - dz * in);
}
static void pickup_fly(pickup *k)
{
    for (int i = 0; i != 3; i++) k->p[i] = (float)((long double)k->scale * k->v[i] + k->p[i]);
    for (int i = 0; i != 3; i++) k->v[i] = (float)((long double)k->v[i] * 0.97f);
    if (W(0x9e88798u) != 0 && W(0x9b272a8u) <= 1) {  /* kept within 28 of (40, -95) (lead: the first boss' ring) */
        long double dx = 40.0f - (long double)k->p[0], dzl = -95.0f - (long double)k->p[2];
        float dz = (float)dzl;
        long double d = x87_fsqrt(dzl * dz + dx * dx);
        float r = (float)d;
        if (d > 28.0f) { k->p[0] = (float)(40.0f - dx * 28.0f / r); k->p[2] = (float)(-95.0f - (long double)dz * 28.0f / r); }
    }
    for (int32_t q = 0; q != 4; q++) {               /* four rays against the walls */
        ground_hit h;
        long double a = (long double)q * 1.5707964f;
        float t = 0.0f, y = (float)((long double)k->p[1] + 0.6f), dx = (float)(x87_fsin(a) * 1.5f), dz = (float)(x87_fcos(a) * 1.5f);
        uint32_t g[8] = { 0, 0, 0, 0, 0, 0, P(&t), P(&h) };
        h.tri = h.mesh = 0;
        __builtin_memcpy(&g[0], &k->p[0], 4); __builtin_memcpy(&g[1], &y, 4); __builtin_memcpy(&g[2], &k->p[2], 4);
        __builtin_memcpy(&g[3], &dx, 4); __builtin_memcpy(&g[5], &dz, 4);
        if (gcn(0x44100a, 0x42f110u, 8, g) == 0) continue;
        int32_t kind = I(0x5e1520u + 0x2f8020u * (uint32_t)h.mesh + 152u * (uint32_t)h.tri);
        if (kind == 1 || kind == 2) push_out(k, t, dx, dz);
        if (kind == 0) { long double up = h.n[1]; if (!(up >= 0.0f)) up = -up; if (!(up >= 0.05f)) push_out(k, t, dx, dz); }
        k->v[0] = (float)((long double)h.n[0] * 0.1f); k->v[2] = (float)((long double)h.n[2] * 0.1f);
    }
    if (k->age >= 1200) return;
    const int calls = W(0x9c48f10u) != 0;
    k->v[1] = (float)((long double)k->v[1] - 0.05f);
    if (calls && k->age > 60 && drawn_in(k)) {
        float x = (float)(((long double)s_pl_pos[0] - k->p[0]) * 0.2f + k->v[0]), z = (float)(((long double)s_pl_pos[2] - k->p[2]) * 0.2f + k->v[2]);
        k->v[0] = x; k->v[2] = z;
        long double d = (long double)z * z + (long double)x * x;
        if (d > 0.0f) { d = x87_fsqrt(d); if (d > 1.0f) { k->v[0] = (float)((long double)x * 0.5f / d); k->v[2] = (float)((long double)z * 0.5f / d); } }
    }
    uint32_t g[4] = { 0, 0, 0, P(&k->at) };
    __builtin_memcpy(g, k->p, 12);
    if (gcn(0x4411b8, 0x42ebd0u, 4, g) == 0) return;
    k->ground = k->at.y;
    if (!(k->at.y > k->p[1])) return;
    k->p[1] = k->at.y;
    if (k->v[1] >= 0.0f) return;
    if (!(k->v[1] > -0.3f)) { k->v[1] = (float)((long double)k->v[1] * -0.7f); return; }
    k->v[1] = 0.0f;
    if (drawn_in(k) && W(0x9c48f10u) != 0) return;
    k->v[0] = 0.0f; k->v[2] = 0.0f; k->state = 1;
}
static void pickup_taken(pickup *k)
{
    if (k->age == 10) {
        uint32_t g[7] = { 0, 0, 0, 0, 45, 0x3e19999au, 1 };
        __builtin_memcpy(&g[1], k->p, 12);
        gcn(0x44125d, 0x443b50u, 7, g);
    }
    if (k->age > 20 && k->age < 80) k->p[1] = (float)((long double)k->p[1] + 0.05f);
    if (k->age != 120) return;
    if (k->state == 3) gc0(0x441289, 0x446c10u);
    gc1(0x441292, 0x46e770u, (uint32_t)k->kind);
    k->kind = -1;
}
static void pickups(void)
{
    uint32_t n = PICKS;
    int32_t many = 0, old = -1, age = 1200;
    for (uint32_t i = 0; i != n; i++) many += small(&s_pick[i]);
    if (many > 20) {                                 /* over 20 lie about: the oldest one past 1200 ticks goes */
        for (uint32_t i = 0; i != n; i++) if (small(&s_pick[i]) && s_pick[i].age > age) { age = s_pick[i].age; old = (int32_t)i; }
        if (old >= 0) s_pick[old].kind = -1;
    }
    if (PICKS == 0) return;
    uint32_t i = 0;
    do {
        pickup *k = &s_pick[i];
        if (k->kind == -1) continue;
        if (k->state == 2 || k->state == 3) pickup_taken(k);
        else if (k->state == 0) pickup_fly(k);
        k->age++;
        if (drawn_in(k) && k->age == 1200) k->kind = -1;
    } while (++i != PICKS);
}

/* FUN_00440890 */
void field_step(void)
{
    W(0x9b273a8u) = 0; W(0x9dbe5d4u) = 0;
    /* something holds the field still: only it runs */
    if (I(0x9b273f8u) > 0) { I(0x9b273f8u)--; gc0(0x4408b7, 0x446e40u); goto out; }
    if (I(0x9b273fcu) > 0) { I(0x9b273fcu)--; gc0(0x4408d0, 0x4556b0u); goto out; }
    if (I(0x9b27404u) > 0) { I(0x9b27404u)--; gc0(0x4408e9, 0x446ff0u); goto out; }
    if (I(0x9b27420u) > 0) { W(0x9dbe5d4u) = 1; I(0x9b27420u)--; gc0(0x44090c, 0x41bb80u); goto out; }
    if (I(0x9b273f4u) > 0) I(0x9b273f4u)--;
    if (CLEAR > 0) cleared();
    else if (DOWN == 0) TIME++;
    if (DOWN > 0 && fallen()) return;
    if (I(0x9b27414u) > 0) I(0x9b27414u)--;
    if (I(0x9b27414u) % 3 != 0) return;              /* slow motion: two ticks of three are dropped whole */
    if (DUNGEON == 0 || ++I(0x9b272c0u) > 120) {
        if (s_pl_hp > 0.0f) gc0(0x440de7, 0x4406b0u);
        gc0(0x440dec, 0x447bd0u);
        gc0(0x440df1, 0x471280u);                    /* the player */
        if (CLEAR == 0) gc0(0x440dfe, 0x42d220u);
        gc0(0x440e03, 0x43b020u);                    /* the shots */
        gc0(0x440e08, 0x42a760u);                    /* actors_clips */
        gc0(0x440e0d, 0x43a990u);                    /* objects_tick */
    }
    pickups();
    for (uint32_t a = 0x9c3be44u; a != 0x9c3c1c4u; a += 28) if (I(a) > 0) I(a)--;
out:
    gc0(0x4412fb, 0x40d2e0u);                        /* the effects */
    gc0(0x441300, 0x4405d0u);                        /* field_kind_tick */
    uint32_t b = P(g_gate.buf(0x440890u));
    static const struct { uint32_t put, show, fmt, row; } L[3] = { { 0x441341, 0x441352, 0x527644, 4 }, { 0x44136d, 0x44137e, 0x52763c, 5 }, { 0x441399, 0x4413aa, 0x527634, 6 } };
    gc3(0x441315, 0x4c238fu, b, 0x4df5c4, (uint32_t)crt_rand());   /* a draw per tick, for the debug text */
    gc3(0x441326, 0x457d20u, 0, 4, b);
    for (int i = 0; i != 3; i++) {
        double v = s_pl_pos[i];
        uint32_t g[4] = { b, L[i].fmt, 0, 0 };
        __builtin_memcpy(&g[2], &v, 8);
        gcn(L[i].put, 0x4c238fu, 4, g);
        gc3(L[i].show, 0x457d20u, 0, L[i].row, b);
    }
}
