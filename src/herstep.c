/* herstep.c — src/herstep.h. Names: leads. */
#include "herstep.h"
#include "gate.h"
#include "rng.h"
#include "x87.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define HER_X F(0x9c48d90u)
#define HER_Y F(0x9c48d94u)
#define HER_Z F(0x9c48d98u)
#define STEP_X F(0x9c48d9cu)
#define STEP_Z F(0x9c48da4u)
#define SLOP 9.999999747378752e-05f
#define PI 3.1415927410125732f

static int32_t ftol(long double v) { return (int32_t)(int64_t)v; }
static long double size(long double v) { return v < 0.0f ? -v : v; }

/* straight out (or, when she is farther than r2, in) */
static int32_t pushed(float r2, float now, float dx, float dz)
{
    const long double d = (long double)r2 - now;
    STEP_X = (float)(-(d * dx / now) * 0.5f);
    STEP_Z = (float)(-(d * dz / now) * 0.5f);
    return 1;
}
/* along the rim: to where she would be, set back on it */
static int32_t slid(const float *c, float to_x, float to_z, float vx, float vz, float next)
{
    const float way = (float)x87_fpatan(vx, vz), r = (float)((long double)next + SLOP);
    long double a = x87_fpatan(vx, vz) + SLOP;
    float nx = (float)(c[0] - x87_fsin(a) * r - to_x);
    long double nz = c[2] - x87_fcos(a) * r - to_z;
    long double speed = x87_fsqrt((long double)STEP_Z * STEP_Z + (long double)STEP_X * STEP_X);
    const float speedf = (float)speed;
    float len = (float)x87_fsqrt(nz * nz + (long double)nx * nx);
    const long double step = x87_fpatan(STEP_X, STEP_Z) + PI, rim = x87_fpatan(nx, nz) + PI, between = step - rim;
    if (size(between) > 1.5707963705062866f && size(between) < 4.71238899230957f) {   /* the other way round */
        a = (long double)way - SLOP;
        nx = (float)(c[0] - x87_fsin(a) * r - to_x);
        nz = c[2] - x87_fcos(a) * r - to_z;
        speed = speedf;
        len = (float)x87_fsqrt(nz * nz + (long double)nx * nx);
    } else if (speed < 0.009999999776482582f) speed = 0.009999999776482582f;
    STEP_X = (float)((long double)nx / len * speed * 0.5f);
    STEP_Z = (float)(nz / len * speed * 0.5f);
    return 1;
}

/* FUN_0046ca00 */
int32_t kept_outside(const float *c, float r, float reach)
{
    const float to_x = (float)((long double)HER_X + STEP_X), vx = (float)((long double)c[0] - to_x), to_z = (float)((long double)HER_Z + STEP_Z);
    const long double zl = (long double)c[2] - to_z;
    float vz = (float)zl, next = (float)(zl * vz + (long double)vx * vx);
    const long double up = size((long double)c[1] - HER_Y);
    if (next > 0.0f) next = (float)x87_fsqrt(next); else { vz = 0.01f; next = 0.01f; }
    if (up > reach) return 0;
    const long double cut = x87_fcos(up * 1.5707963705062866f / reach) * r;   /* round at the top */
    const float r2 = cut < 0.0f ? 0.0f : (float)cut;
    float dx = (float)((long double)c[0] - HER_X);
    const long double dzl = (long double)c[2] - HER_Z;
    const float dz = (float)dzl;
    const long double nowl = x87_fsqrt((long double)dz * dz + (long double)dx * dx);
    float now = (float)nowl;
    if (nowl == 0.0f) { now = 0.001f; dx = (float)((long double)c[0] + 0.0010000000474974513f - HER_X); }
    if (now < next) return 0;                        /* on her way out */
    if (now < r2) return pushed(r2, now, dx, dz);
    if (!(next < r2)) return 0;
    const int32_t doing = I(0x9c48ed0u);
    if (doing >= 2 && doing <= 6) return STEP_X == 0.0f && STEP_Z == 0.0f ? 0 : pushed(r2, now, dx, dz);
    return slid(c, to_x, to_z, vx, vz, next);
}

/* FUN_00470630 */
int32_t aimed_at(void)
{
    float best = 640.0f, off;
    int32_t pick = -1;
    for (int32_t i = 0; i != 128; i++) {
        const uint32_t e = 0x57fd30u + 2848u * (uint32_t)i;
        if (I(e + 0x424) == 0) continue;
        off = 0.0f;
        if (gc3(0x470669, 0x46eab0u, e, P(&off), 0) == 0) continue;
        const long double t = size((long double)off * F(0x524a48u + 100u * W(e + 0x420)));   /* some draw her aim more */
        if (t < best) { best = (float)t; pick = i; }
    }
    if (pick != -1) return pick;
    for (int32_t i = 0; i != 128; i++) {
        const uint32_t e = 0x57fd30u + 2848u * (uint32_t)i;
        if (I(e + 0x424) == 0) continue;
        off = 0.0f;
        if (gc3(0x4706ee, 0x46eab0u, e, P(&off), 1) == 0) continue;
        const long double dx = (long double)HER_X - F(e + 0x3ec), dz = (long double)HER_Z - F(e + 0x3f4), t = x87_fsqrt(dz * dz + dx * dx);
        if (t < best) { best = (float)t; pick = i; }
    }
    return pick;
}

/* FUN_0042fcf0 */
int32_t side_of(float ax, float ay, float bx, float by, float x, float y)
{
    const int32_t v = ftol(((long double)ay - by) * x + ((long double)by - y) * ax + ((long double)y - ay) * bx);
    return v > 0 ? 1 : v == 0 ? 0 : -1;
}

/* FUN_0042fc80 */
int32_t both_sides(const uint32_t *a)
{
    const float *f = (const float *)(const void *)a;
    const int32_t p = side_of(f[0], f[1], f[2], f[3], f[4], f[5]), q = side_of(f[0], f[1], f[2], f[3], f[6], f[7]);
    return p * q <= 0;
}

/* FUN_00442580 */
void shot_thrown(int32_t kind, uint32_t x, uint32_t y, uint32_t z, float way)
{
    static const int16_t k_clear[] = { 0, -0xc, -8, -4, -0x30, -0x2c, -0x28, -0x80, 0x10, 0x70, 4 };
    for (uint32_t p = 0x9cb009cu; p != 0x9cd289cu; p += 276) {
        if (I(p - 0x94) != 0) continue;
        for (uint32_t i = 0; i != sizeof k_clear / sizeof *k_clear; i++) W(p + (uint32_t)(int32_t)k_clear[i]) = 0;
        W(p - 0x3c) = x; W(p - 0x38) = y; W(p - 0x34) = z;
        I(p - 0x90) = 1; I(p - 0x94) = kind;
        I(p + 8) = -1; I(p - 0x88) = -1;
        F(p + 0x68) = 1.0f;
        W(p + 0x78) = gc0(0x4425fb, 0x441440u);
        F(p + 0x1c) = 1.0f;
        if (kind != 38) continue;
        float t[16];
        gc2(0x442614, 0x48115du, p + 0x28, 0);
        gc2(0x44261f, 0x4810c1u, P(t), 0);
        gc3(0x44262b, 0x4806e0u, p + 0x28, P(t), p + 0x28);
        F(p - 0x38) = (float)((long double)F(p - 0x38) + 2.0f);
        W(p - 0x2c) = 0;
        F(p - 0x30) = (float)(x87_fsin(way) * 4.0f);
        F(p - 0x28) = (float)(x87_fcos(way) * 4.0f);
        F(p - 4) = (float)((long double)rand01() * 6.2831854820251465f);
        F(p + 0x68) = (float)((long double)rand01() * 0.5f + 1.5f);
        return;
    }
}
