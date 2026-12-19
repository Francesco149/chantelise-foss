/* mapobj.c — src/mapobj.h */
#include "mapobj.h"
#include "gate.h"
#include "rng.h"
#include "retail_data.h"

typedef struct mapobj {
    float x, y, z;
    int32_t wc[3];
    float jx, w1c, jz;                               /* +0x18: the trembling */
    int32_t shake;                                   /* +0x24: ticks of it left */
    int32_t w28[16];
    int32_t age;                                     /* +0x68 */
    float a, b, c, d;                                /* +0x6c .. +0x78: angles, speeds, clocks by kind */
    float w7c, h;
    int32_t w84, kind, w8c[17], part[100], w260, state, count;   /* +0x88, +0xd0, +0x264, +0x268 */
    int32_t w26c[12];
} mapobj;
_Static_assert(sizeof(mapobj) == 668 && __builtin_offsetof(mapobj, age) == 0x68 && __builtin_offsetof(mapobj, h) == 0x80 && __builtin_offsetof(mapobj, part) == 0xd0
               && __builtin_offsetof(mapobj, state) == 0x264, "retail layout");
RETAIL_STATIC(0x9ce3728, mapobj, s_obj, [100]);
RETAIL_STATIC(0x9b27404, const int32_t, s_9b27404, );
RETAIL_STATIC(0x9b277bc, const int32_t, s_9b277bc, );

static void sound(uint32_t site, uint32_t id) { gc1(site, 0x47b710u, id); }
static uint32_t raw(const float *f) { return *(const uint32_t *)(const void *)f; }
static void glow(uint32_t site, const mapobj *o, long double y, uint32_t kind, uint32_t size, int32_t i)
{
    float f = (float)y;
    uint32_t a[7] = { 0, raw(&o->x), raw(&f), raw(&o->z), kind, size, (uint32_t)i };
    gcn(site, 0x443b50u, 7, a);
}
/* 17 a tick up to `top`, on all its parts; a sound when the count passes `at` */
static void fade(mapobj *o, uint32_t site, int32_t at, uint32_t id, int32_t top)
{
    o->count += 17;
    if (o->count == at) sound(site, id);
    if (o->count > top) o->count = top;
    for (int k = 0; k != 100; k++) o->part[k] = o->count;
}
/* the comparisons see the unrounded value */
static void slide(mapobj *o, float step, float lim)
{
    long double x = (long double)o->x + step;
    o->x = (float)x;
    if (step < 0.0f ? !(x >= lim) : x > lim) o->x = lim;
}

/* FUN_0043a990 */
void objects_tick(void)
{
    for (int32_t i = 0; i != 100; i++) {
        mapobj *o = &s_obj[i];
        const int32_t st = o->state;
        long double v;
        if (o->kind == -1 || st == 3) continue;
        switch (o->kind) {
        case 10: case 19: if (st == 1) slide(o, -0.1f, -13.0f); break;
        case 9: case 18: if (st == 1) slide(o, 0.1f, 13.0f); break;
        case 15: if (st == 1) slide(o, -0.1f, -10.0f); break;
        case 16: case 20: o->a = (float)((long double)o->a + 0.0025f); break;
        case 17: o->a = (float)((long double)o->a - 0.0025f); break;
        case 21:
            if (st == 0) o->a = (float)((long double)o->a + 0.01f);
            else if (st == 1 && (o->count += 17) == 17) sound(0x43aa95, 659);
            break;
        case 12:                                     /* rolls off after 192 ticks, falls from 225, gone at 325 */
            if (st != 1) break;
            v = (long double)o->d + 1.0f;
            o->d = (float)v;
            if (v >= 192.0f) {
                long double k = 1.0f;
                if (v >= 225.0f) { k = 1.0f - (v - 225.0f) * 0.01f; if (!(k >= 0.0f)) k = 0.0f; }
                o->x = (float)(k * 0.4f + o->x);
                o->c = (float)(k * 0.05f + o->c);
            }
            if (v >= 225.0f) { long double w = (v - 225.0f) * 0.05f; if (w > 1.5f) w = 1.5f; o->y = (float)(o->y - w); }
            if (!(v < 285.0f || v > 285.0f)) sound(0x43abd5, 664);
            if (o->d >= 325.0f) o->kind = -1;
            break;
        case 13: {
            if (st != 1) break;
            const float top = s_9b27404 > 0 ? 0.02f : 0.01f;
            v = (long double)o->d + 0.00005f;
            o->d = (float)v;
            if (v > top) o->d = top;
            o->c = (float)((long double)o->c - o->d);
            break;
        }
        case 11:
            if (st != 1) break;
            v = (long double)o->b - 0.01f;
            o->b = (float)v;
            if (!(v >= -1.1327188f)) o->b = -1.1327188f;
            break;
        case 5: case 6:                              /* a door leaf: shuts (0), opens (1) */
            if (st == 0) {
                v = (long double)o->a - 0.1f;
                o->a = (float)v;
                if (!(v >= 0.15f) && v >= 0.05f) sound(0x43af4a, 336);
                if (!(o->a >= 0.0f)) o->a = 0.0f;
            } else if (st == 1) {
                v = (long double)o->a + 0.1f;
                o->a = (float)v;
                if (!(v >= 0.15f) && v >= 0.05f) sound(0x43af99, 347);
                if (o->a > 1.8849558f) o->a = 1.8849558f;
            }
            break;
        case 4: if (st == 1) fade(o, 0x43acdd, 17, 318, 1020); break;
        case 14: if (st == 1) fade(o, 0x43ad47, 17, 658, 1020); break;
        case 7: case 8: if (st == 2) fade(o, 0, -1, 0, 1496); break;   /* (the count is a multiple of 17: no sound) */
        case 3:
            if (st == 1) fade(o, 0x43adc2, 765, 357, 1496);
            if (o->age == 0) {
                if (s_9b277bc == 0) {
                    glow(0x43ae2c, o, (long double)o->h * 1.2f + o->y, 19, 0x400ccccdu, i);
                    glow(0x43ae51, o, (long double)o->y + 0.1f, 20, 0x404ccccdu, i);
                }
                glow(0x43ae7c, o, (long double)o->h * 1.2f + o->y, 18, 0x3e051eb8u, i);
            }
            if (o->age == 2) glow(0x43aeb1, o, (long double)o->h * 1.2f + o->y, 18, 0x3e051eb8u, i);
            break;
        default: if (st == 1) o->state = 0; break;
        }
        if (o->shake != 0) {
            o->shake--;
            o->jx = (float)(((long double)rand01() - 0.5f) * 0.5f);
            o->jz = (float)(((long double)rand01() - 0.5f) * 0.5f);
        } else o->jx = o->jz = 0.0f;
        o->age++;
    }
}
