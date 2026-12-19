/* actorspawn.c — src/actorspawn.h */
#include "actorspawn.h"
#include "actor.h"
#include "ai.h"
#include "gate.h"
#include "x87.h"
#include "retail_data.h"
#include <string.h>

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define MADE W(0x5dfca8u)                            /* actors listed so far: each one's number in the kill list */
#define DONE W(0x5dfca0u)

typedef struct spawn_row {                           /* 0x4dff50: 100 a map */
    int32_t wait;                                    /* ticks; -1 the last row, -2 none */
    float x, y, z;
    int32_t kind, n, variant, always, item, apart;   /* always: even when killed before; item: its own drop */
} spawn_row;
_Static_assert(sizeof(spawn_row) == 40, "retail layout");

static int awake(int32_t kind)                       /* these never wait for her */
{
    return kind == 7 || kind == 9 || kind == 10 || kind == 30 || kind == 31 || kind == 32 || kind == 33 || (kind >= 57 && kind <= 61);
}
static void spawn(const spawn_row *r, uint32_t row, int32_t j, uint32_t s)
{
    uint8_t *p = actor_slot();
    if (p == 0) return;
    const uint32_t e = (uint32_t)(uintptr_t)p;
    I(e + 0x420) = r->kind;
    if (j == 0) I(e + 0xacc) = r->item;
    F(e + 0x410) = r->x; F(e + 0x414) = r->y; F(e + 0x418) = r->z;
    if (r->n == 1) { F(e + 0x3ec) = r->x; F(e + 0x3f0) = r->y; F(e + 0x3f4) = r->z; }
    else {
        long double a = (long double)j * 6.2831855f / r->n;
        F(e + 0x3ec) = (float)(x87_fsin(a) * 6.0f + r->x);
        F(e + 0x3f0) = r->y;
        F(e + 0x3f4) = (float)(x87_fcos(a) * 6.0f + r->z);
    }
    if (I(e + 0x420) == 55) gc3(0x42a01b, 0x4426c0u, e, 9, 1);   /* shots_spawn */
    W(e + 0xadc) = row; I(e + 0xae0) = j;
    W(e + 0x424) = 1;
    W(e + 0xa14) = W(0x5ddc4cu + 4u * (W(0x5dfcacu) & 7));       /* its place in the circles round her */
    W(0x5dfcacu)++;
    W(e + 0xa60) = W(0x9c48d90u); W(e + 0xa68) = W(0x9c48d98u);
    const int32_t kind = I(e + 0x420);
    I(e + 0xa90) = r->variant; I(e + 0xa9c) = r->apart;
    long double hp = (long double)actor_hp_scale() * I(0x524a00u + 100u * (uint32_t)kind);
    F(e + 0x42c) = (float)hp;
    if (B(s + 0x37ab) != 0) F(e + 0x42c) = (float)(hp * 0.1f);
    W(e + 0x428) = W(e + 0x42c);
    I(e + 0xaac) = r->wait;
    I(e + 0xaa4) = 1;
    if (awake(kind)) { I(e + 0xaa4) = -1; F(e + 0xaa8) = 1.0f; }
    if (kind == 29) I(e + 0xa18) = 10;
    if (kind == 38) { I(e + 0xa18) = 10; gc2(0x42a15c, 0x46c7d0u, e, 7); }   /* anim_set */
    W(e + 0xab0) = MADE;
    MADE++;
    F(e + 0x41c) = 3.1415927f;
}

/* FUN_00429e80 */
void map_actors(void)
{
    const uint32_t s = SLOT;
    if (I(0x9b272a8u) != -1 && I(0x9b272a8u) != 2) return;
    if (DONE == 0)
        for (uint32_t i = 0; i != 100; i++) {
            const spawn_row *r = (const spawn_row *)(uintptr_t)(0x4dff50u + 40u * (i + 100u * W(0x9b272dcu)));
            if (r->wait == -1) break;
            if (r->wait == -2 || r->n == 0) continue;
            int32_t j = 0;
            do {
                if (r->always == 0 && gc2(0x429f22, 0x42a1d0u, W(0x9b272dcu), MADE) != 0) MADE++;   /* killed before */
                else spawn(r, i, j, s);
            } while (++j != r->n);
        }
    DONE++;
}

#define PATH(k) (0x5d8d30u + 2400u * (k))            /* 200 places: x, z, yaw; the newest first */
#define HEAD(k) (0x5ddc24u + 8u * (k))
#define YAW(k) (0x5dbc10u + 4u * (k))
/* FUN_004249a0 */
void paths_tick(void)
{
    for (uint32_t k = 0; k != 5; k++) {
        if (W(0x5dfcb4u + 4 * k) == 0) continue;
        const uint32_t p = PATH(k), at = HEAD(k), y = YAW(k);
        memmove((void *)(uintptr_t)(p + 12), (const void *)(uintptr_t)p, 199 * 12);
        long double dx = (long double)F(0x9c48d90u) - F(at), dz = (long double)F(0x9c48d98u) - F(at + 4), q = dx * dx + dz * dz;
        if (!(q > 0.0f || q < 0.0f)) dz = 0.01f;
        long double a = x87_fpatan(dx, dz);
        while (!(a >= -3.1415927f)) a += 6.2831855f;
        while (a > 3.1415927f) a -= 6.2831855f;
        long double v = turn_towards(F(y), (float)a, 0.031415928f);
        F(y) = (float)v;
        while (!(v >= -3.1415927f)) { v = (long double)F(y) + 6.2831855f; F(y) = (float)v; }
        v = F(y);
        while (v > 3.1415927f) { v = (long double)F(y) - 6.2831855f; F(y) = (float)v; }
        W(0x57fd18u + 4 * k)++;
        const float step = (float)(x87_fcos(F(y)) * 0.2f);
        F(at) = (float)(x87_fsin(F(y)) * 0.2f + F(at));
        F(at + 4) = (float)((long double)step + F(at + 4));
        W(p) = W(at); W(p + 4) = W(at + 4); W(p + 8) = W(y);
        if (W(0x57fd18u + 4 * k) == 2000) W(0x5dfcb4u + 4 * k) = 0;
    }
}

/* FUN_00424940 */
void path_start(uint32_t k)
{
    W(0x57fd18u + 4 * k) = 0;
    W(0x5dfcb4u + 4 * k) = 1;
    memset((void *)(uintptr_t)PATH(k), 0, 2400);
    W(HEAD(k)) = 0; W(HEAD(k) + 4) = 0; W(YAW(k)) = 0;
}
