/* fieldcam.c — src/fieldcam.h. Names: leads. */
#include "fieldcam.h"
#include "crt.h"
#include "gate.h"
#include "pacer.h"
#include "rng.h"
#include "x87.h"
#include <string.h>

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define MAP W(0x9c5af10u)
#define HER 0x9c48d90u                               /* x y z */
#define FLOOR F(0x9dbe5ccu)                          /* the height the camera follows, smoothed */
#define LIFT F(0x9dbe5d0u)                           /* raised over ground it would sink into */
#define TURN F(0x9e6dd7cu)
#define CUT I(0x9b275b0u)                            /* 1: go there at once */
#define EYE 0x9b27580u                               /* smoothed: eye, 0x9b27598: what it looks at */
#define LOOK 0x9b27598u
#define VIEW_EYE 0x9e6dcfcu
#define VIEW_LOOK 0x9e6dd08u
#define SHAKE F(0x9b27568u)
#define FAR_BY ((long double)F(0x9b27378u) + F(0x527498u))   /* adjustable (debug) + the default */
#define EYE_UP ((long double)F(0x9b2737cu) + F(0x5274a0u))
#define LOOK_UP ((long double)F(0x9b27380u) + F(0x52749cu))

#define MIPMAP 0x52751cu
#define CANG 0x527528u
#define DIST 0x527530u
#define HEIT 0x527538u

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
typedef struct aim { float ex, ez, look[3], y148; long double ey; } aim;   /* the eye's height stays on the x87 stack */

static void floor_followed(void)
{
    const long double near_her = (long double)F(HER + 4) - 4.0f;
    const float nf = (float)near_her, lowest = (float)I(MAP + 0x1b18);
    long double h = F(0x9c48c10u);                   /* the ground under her */
    if (near_her > h) h = nf;
    if (h < lowest) h = lowest;
    if (CUT != 0) h += 3.0f;
    else h = (h - FLOOR) * 0.1f + FLOOR + 0.3f;
    FLOOR = (float)h;
}
static void behind(aim *a, float far, float from_x, float from_z)
{
    a->ex = (float)(x87_fsin(TURN) * far + from_x);
    a->ez = (float)(from_z - x87_fcos(TURN) * far);
}
/* her and the actor she watches both in the picture */
static void aim_between(aim *a, int32_t who)
{
    const uint32_t e = 0x57fd30u + 2848u * (uint32_t)who;
    const long double dx = (long double)F(HER) - F(e + 0x3e0);
    long double dz = (long double)F(HER + 8) - F(e + 0x3e8);
    if (dx == 0.0f && dz == 0.0f) dz = 0.01f;
    float far = (float)FAR_BY;
    const long double away = x87_fsqrt(dz * dz + dx * dx) + far;
    long double ty = (long double)F(e + 0x3e4) - 3.0f;
    if (I(e + 0x420) == 4) ty += 5.0f;
    float low = F(e + 0x3f0);
    const long double under = (long double)F(HER + 4) - 10.0f;
    if (low < under) low = (float)under;
    if (ty < low) ty = low;
    long double q = (ty - FLOOR) * far * 0.8f / away;
    if (q < -3.0f) q += 3.0f;
    else if (q < 0.0f) q = 0.0f;
    const long double up = LOOK_UP;
    const float upf = (float)up;
    a->look[0] = F(HER); a->look[2] = F(HER + 8);
    a->look[1] = (float)(up + FLOOR + q);
    far = (float)(q * 1.7999999523162842f + far);
    a->ey = EYE_UP + upf + FLOOR;
    a->y148 = (float)a->ey;
    behind(a, far, F(HER), F(HER + 8));
}
static void aim_behind(aim *a)
{
    const int32_t t = I(0x9b273e8u);                 /* pulls back while she stands still */
    const long double b = t <= 60 ? 0.0f : t < 240 ? x87_fsin((long double)(t - 60) * 0.008726646192371845f) * 5.0f : 5.0f;
    a->look[0] = F(HER); a->look[2] = F(HER + 8);
    a->look[1] = (float)(LOOK_UP + FLOOR);
    const float far = (float)(FAR_BY + b);
    a->ey = EYE_UP + b + a->look[1];
    a->y148 = (float)a->ey;
    behind(a, far, a->look[0], a->look[2]);
}
/* not under the ground there */
static void lifted(aim *a)
{
    float hit[24] = { 0 };                           /* ground_hit */
    if (CUT != 0) LIFT = 0.0f;
    if (gc4(0x43eb34, 0x42ebd0u, bits(a->ex), bits(a->ey + 5.0f), bits(a->ez), P(hit)) == 1 && hit[1] > 0.8f) {
        long double g = (long double)hit[3] + 3.0f;
        if (a->y148 < g) {
            g -= a->y148;
            if (LIFT < g) {
                const long double s = (long double)LIFT + 0.5f;
                LIFT = (float)s;
                if (s > g) LIFT = (float)g;
            }
        }
    }
    a->ey = (long double)LIFT + a->y148;
    if (LIFT > 0.0f) {
        const long double s = (long double)LIFT - 0.2f;
        LIFT = (float)s;
        if (s < 0.0f) LIFT = 0.0f;
    }
}
static void nearer(uint32_t at, long double to) { F(at) = (float)((to - F(at)) * 0.2f + F(at)); }

static void shown(uint32_t site, uint32_t format, int32_t row, long double v)
{
    char b[256];
    const double d = (double)v;
    uint32_t a[4] = { P(b), format };
    memcpy(&a[2], &d, 8);
    gcn(site, 0x4c238fu, 4, a);
    dbg_text_put(30, row, b);
}

/* the matrices that turn a sheet to the camera (0x9b276a4 x 0x9b276e4 = 0x9b27724); the angle, and the distance on the ground */
static void turned(float *angle, float *away_z)
{
    const long double dx = (long double)F(VIEW_EYE) - F(VIEW_LOOK);
    float dz = (float)((long double)F(VIEW_EYE + 8) - F(VIEW_LOOK + 8));
    if (dx == 0.0f && dz == 0.0f) dz = 0.01f;
    *angle = (float)(x87_fpatan(dx, dz) + 3.1415927410125732f);
    *away_z = dz;
    const long double len = x87_fsqrt((long double)dz * dz + dx * dx);
    if (len != 0.0f)
        gc2(0x43eea8, 0x4810c1u, 0x9b276a4u, bits(1.5700000524520874f - x87_fpatan(len, (long double)F(VIEW_EYE + 4) - F(VIEW_LOOK + 4))));
    else for (uint32_t i = 0; i != 16; i++) F(0x9b276a4u + 4 * i) = i % 5 == 0 ? 1.0f : 0.0f;
    gc2(0x43ef5e, 0x48115du, 0x9b276e4u, bits(*angle));
    gc3(0x43ef72, 0x4806e0u, 0x9b27724u, 0x9b276a4u, 0x9b276e4u);
}
/* how much of the sun is free: eight points round the eye (retail's z has the distance in it and no angle) */
static void sun_probed(float angle, float away_z)
{
    const float s = (float)x87_fsin(angle), c = (float)(x87_fcos(angle) * away_z);
    I(0x9b27460u) = 0;
    for (int32_t i = 0; i != 8; i++) {
        const uint32_t m = MAP;
        const long double a = (long double)i * 0.7853981852531433f;
        float hit;
        const uint32_t v[7] = { bits(x87_fsin(a) * 4.0f * s + F(VIEW_EYE)), bits(x87_fcos(a) * 4.0f + F(VIEW_EYE + 4) + 4.0f), bits((long double)c + F(VIEW_EYE + 8)),
                                bits((long double)F(m + 0x1a7c) - F(VIEW_EYE)), bits(F(m + 0x1a80) - ((long double)F(VIEW_EYE + 4) + 4.0f)),
                                bits((long double)F(m + 0x1a84) - F(VIEW_EYE + 8)), P(&hit) };
        if (gcn(0x43f03f, 0x42f5d0u, 7, v) == 0) I(0x9b27460u)++;
    }
    F(0x9b27464u) = (float)(((long double)I(0x9b27460u) - F(0x9b27464u)) * 0.1f + F(0x9b27464u));
}
static void marker(void)
{
    float a[16], b[16], m[16];
    const float eye[3] = { 0.0f, 0.0f, 0.0f }, up[3] = { 0.0f, 1.0f, 0.0f };
    gc4(0x43f089, 0x481043u, P(a), 0, 0, 0);
    gc4(0x43f09d, 0x481043u, P(b), 0, 0, 0xc2a00000u);   /* -80 */
    gc3(0x43f0b7, 0x4806e0u, P(m), P(b), P(a));
    const float at[3] = { m[12], W(0x9c5af0cu) != 0 ? m[13] : 0.0f, m[14] };
    gc4(0x43f147, 0x4815ebu, 0x9b27764u, P(eye), P(at), P(up));   /* D3DXMatrixLookAtRH */
    F(0x9b277a4u) = (float)x87_fpatan(m[12], m[14]);
}
static int32_t jolt(int32_t n) { return (int32_t)((uint32_t)crt_rand() % (uint32_t)n) - n / 2; }
static void shaken(void)
{
    if (I(0x9b2755cu) > 0) {
        if (--I(0x9b2755cu) == 0) { I(0x9b27560u) = 0; I(0x9b27564u) = 0; SHAKE = 0.0f; }
        else {
            if (I(0x9b2756cu) > 0) I(0x9b27560u) = jolt(I(0x9b2756cu));
            if (I(0x9b27570u) > 0) I(0x9b27564u) = jolt(I(0x9b27570u));
            if (F(0x9b27574u) > 0.0f) SHAKE = (float)(((long double)rand01() - 0.5f) * F(0x9b27574u) * 0.5f);
        }
    }
    F(VIEW_EYE + 4) = (float)((long double)SHAKE + F(VIEW_EYE + 4));
    F(VIEW_LOOK + 4) = (float)((long double)SHAKE + F(VIEW_LOOK + 4));
}

/* FUN_0043e790 */
void camera_tick(void)
{
    aim a;
    float angle, away_z;
    const int32_t held = I(0x9b272e4u);
    floor_followed();
    if (held == 1) {                                 /* it stays where it is */
        a.ey = F(EYE + 4);
        FLOOR = (float)((long double)F(0x9c48c10u) + 3.0f);
        for (uint32_t i = 0; i != 3; i++) a.look[i] = F(LOOK + 4 * i);
        a.ex = F(EYE); a.ez = F(EYE + 8);
    } else {
        if (I(0x9c48ee0u) >= 0) aim_between(&a, I(0x9c48ee0u)); else aim_behind(&a);
        if (held == 0 && I(0x9b275f8u) != 0) lifted(&a);
    }
    if (CUT != 0) {
        F(EYE + 4) = (float)a.ey;
        F(EYE) = a.ex; F(EYE + 8) = a.ez;
        CUT = 0;
        for (uint32_t i = 0; i != 3; i++) F(LOOK + 4 * i) = a.look[i];
    } else {
        nearer(EYE, a.ex); nearer(EYE + 4, a.ey); nearer(EYE + 8, a.ez);
        for (uint32_t i = 0; i != 3; i++) nearer(LOOK + 4 * i, a.look[i]);
    }
    F(VIEW_EYE) = F(EYE); F(VIEW_EYE + 8) = F(EYE + 8);
    F(VIEW_EYE + 4) = (float)((long double)SHAKE + F(EYE + 4));
    F(VIEW_LOOK) = F(LOOK); F(VIEW_LOOK + 8) = F(LOOK + 8);
    F(VIEW_LOOK + 4) = (float)((long double)SHAKE + F(LOOK + 4));
    shown(0x43ed67, HEIT, 0, LOOK_UP);
    shown(0x43ed9b, DIST, 1, FAR_BY);
    shown(0x43edd0, CANG, 2, EYE_UP);
    shown(0x43edff, MIPMAP, 3, F(0x9e6f6d0u));
    turned(&angle, &away_z);
    sun_probed(angle, away_z);
    marker();
    shaken();
    gc0(0x43f236, 0x401640u);                        /* the view matrix */
}

/* FUN_00401640 */
void view_made(void)
{
    const float up[3] = { 0.0f, 1.0f, 0.0f };
    float tilt[16], m[16];
    gc4(0x401674, 0x4815ebu, 0x9e6dc7cu, VIEW_EYE, VIEW_LOOK, P(up));
    gc2(0x40168e, 0x4811fau, P(tilt), bits((long double)F(0x539d44u) * 0.5f));
    gc3(0x4016a2, 0x4806e0u, P(m), 0x9e6dc7cu, P(tilt));
    memcpy((void *)(uintptr_t)0x9e6dc7cu, m, 64);
}
