/* effects.c — src/effects.h */
#include "effects.h"
#include "ground.h"
#include "crt.h"
#include "rng.h"
#include "gate.h"
#include "x87.h"
#include "retail_data.h"

typedef struct fx {
    float p[3], v[3], rot[3], f24[3];                /* +0 +0xc +0x18 +0x24 */
    int32_t kind, t;                                 /* +0x30 +0x34: its ticks, negative: not yet */
    float s;                                         /* +0x38: size */
    int32_t w3c, w40, w44;
    uint32_t own;                                    /* +0x48 (a VA) */
    int32_t w4c, m[16];                              /* +0x50: a matrix, or a wall hit */
} fx;
_Static_assert(sizeof(fx) == 144 && sizeof(ground_hit) == 64, "retail layout");

RETAIL_STATIC(0x9d2e598, fx, s_fx, [4096]);
RETAIL_STATIC(0x527654, int32_t, s_fx_last, );
RETAIL_STATIC(0x9c48ee4, const float, s_pl_side, );  /* a player angle (lead: the way she faces) */
RETAIL_STATIC(0x9c48e04, const int32_t, s_9c48e04, );
RETAIL_STATIC(0x9e6dd7c, const float, s_cam_yaw, );
RETAIL_STATIC(0x9b27458, const int32_t, s_wind_on, );
RETAIL_STATIC(0x9b2745c, const float, s_wind_yaw, );

typedef long double ld;
static ld R(void) { return rand01(); }
static ld turn(void) { return (ld)rand01() * 6.2831855f; }
static int32_t life(void) { return (int32_t)((uint32_t)crt_rand() % 100u) + 20; }
static void bits(float *f, uint32_t u) { *(uint32_t *)(void *)f = u; }
static void spin(fx *f) { for (int k = 0; k != 3; k++) f->rot[k] = (float)turn(); }
static void set_v(fx *f, float x, float y, float z) { f->v[0] = x; f->v[1] = y; f->v[2] = z; }
/* p = the origin + k v, the velocity as given (some kinds unrounded) */
static void out(fx *f, const float *o, ld vx, ld vy, ld vz, float k)
{
    f->p[0] = (float)(vx * k + o[0]); f->p[1] = (float)(vy * k + o[1]); f->p[2] = (float)(vz * k + o[2]);
}
static void in(fx *f, const float *o, ld vx, ld vy, ld vz, float k)
{
    f->p[0] = (float)(o[0] - vx * k); f->p[1] = (float)(o[1] - vy * k); f->p[2] = (float)(o[2] - vz * k);
}
/* a point beside the player's facing: (sin m + cos, cos m + sin) k */
static void beside(float *a, float *b, ld ang, float m, ld k, float ox, float oz, int add)
{
    float s = (float)x87_fsin(ang), c = (float)x87_fcos(ang);
    ld x = ((ld)s * m + c) * k, z = ((ld)c * m + s) * k;
    *a = (float)(add ? x + ox : x); *b = (float)(add ? z + oz : z);
}
static void drift(fx *f, float k, float ky) { f->v[0] = (float)((R() - 0.5f) * k); f->v[1] = (float)((R() - 0.5f) * ky); f->v[2] = (float)((R() - 0.5f) * k); }
static void rise(fx *f, float k, float ky) { f->v[0] = (float)((R() - 0.5f) * k); f->v[1] = (float)((R() + 0.2f) * ky); f->v[2] = (float)((R() - 0.5f) * k); }
/* 31 69 100 109: a point beside the player, then */
static void dust(fx *f, const float *o)
{
    float k = (float)((R() - 0.5f) * 1.8f), s = (float)x87_fsin(s_pl_side), c = (float)x87_fcos(s_pl_side);
    f->p[0] = (float)(((ld)s * 0.1f + c) * k + o[0]);
    f->p[1] = (float)(R() + o[1]);
    f->p[2] = (float)(((ld)c * 0.1f + s) * k + o[2]);
}
/* 51 62 76 77 81 85 87 and 50 61 75: rings lying about the axis: rot = (angle, 0, tilt) */
static float half_turns(int32_t c, float from) { return (float)((ld)c * 3.1415927f + from); }

/* record c of the effect -> 1: the last one */
static int fx_setup(fx *f, const uint8_t *own, const float *o, int32_t kind, float size, int32_t n, int32_t c)
{
    const float s = f->s;
    float k, a, vz;
    ld al, vl, kl;
#define LAST(w) return c + 1 == (w)
#define AT_LEAST(w) return c + 1 >= (w)
#define ANGLE() (al = turn(), a = (float)al)
    switch (kind) {
    case 1: case 2: case 3: case 82: case 94: case 101:
        k = (float)(R() + 1.2f); a = (float)turn();
        if (kind == 101) k = (float)((ld)k * 0.5f);
        f->v[0] = (float)(x87_fsin(a) * s * k);
        f->v[1] = (float)(kind == 82 ? R() * s * 1.5f : (R() - 0.5f) * s * 3.0f);
        vl = x87_fcos(a) * s * k; f->v[2] = (float)vl;
        out(f, o, f->v[0], f->v[1], vl, 3.0f);
        f->w40 = life(); f->t = 0;
        LAST(8);
    case 121:
        k = (float)(R() + 0.2f); ANGLE();
        f->v[0] = (float)(x87_fsin(al) * s * k * 0.5f);
        vl = (R() - 0.5f) * s; f->v[1] = (float)vl;
        vz = (float)((x87_fcos(a) * k - (ld)k * 3.0f) * s); f->v[2] = vz;
        out(f, o, f->v[0], vl, vz, 3.0f);
        f->w40 = life(); f->t = -(c / 2);
        LAST(128);
    case 105:
        kl = R() + 0.2f; k = (float)(kl + kl); ANGLE();
        f->v[0] = (float)(x87_fsin(al) * s * k);
        vl = (R() - 0.5f) * s * 3.0f; f->v[1] = (float)vl;
        vz = (float)(x87_fcos(a) * s * k); f->v[2] = vz;
        out(f, o, f->v[0], vl, vz, 3.0f);
        f->w40 = life(); f->t = -(c / 2);
        LAST(128);
    case 104:
        k = (float)((R() + 1.2f) * 0.2f); al = turn();
        f->v[0] = (float)(x87_fsin(al) * s * k); f->v[1] = (float)(x87_fcos(al) * s * k);
        vl = (R() - 0.5f) * s * k; vl = vl + vl; f->v[2] = (float)vl;
        in(f, o, f->v[0], f->v[1], vl, 48.0f);
        f->t = 0;
        LAST(1);
    case 102: set_v(f, 0.0f, 0.0f, -1.0f); f->w40 = life(); f->t = 0; LAST(1);
    case 147: case 148: case 35: case 25: case 68: case 46: case 30: return 1;
    case 115: case 119:
        kl = (R() + 1.2f) * 0.2f;
        a = *(const float *)(const void *)(own + 0x35c);
        f->v[1] = 0.0f;
        f->v[0] = (float)-(x87_fsin(a) * s * kl); f->v[2] = (float)-(x87_fcos(a) * s * kl);
        for (int i = 0; i != 3; i++) f->p[i] = (float)((R() - 0.5f) * s * 15.0f + o[i]);
        f->w40 = life(); f->t = 0;
        LAST(n);
    case 99: case 120: case 149:
        k = (float)(R() + 1.2f); ANGLE();
        f->v[0] = (float)(x87_fsin(al) * s * k);
        vl = (R() - 0.5f) * s * 3.0f; f->v[1] = (float)vl;
        vz = (float)(x87_fcos(a) * s * k); f->v[2] = vz;
        in(f, o, f->v[0], vl, vz, 40.0f);
        f->f24[0] = (float)((ld)f->v[0] * -40.0f); f->f24[1] = (float)(vl * -40.0f); f->f24[2] = (float)((ld)vz * -40.0f);
        f->w40 = life();
        if (kind != 99) f->w44 = n;
        f->t = 0;
        LAST(1);
    case 93:
        k = (float)(R() + 1.2f); ANGLE();
        f->v[0] = (float)(x87_fsin(al) * s * k);
        vl = (R() - 0.5f) * s * 3.0f; f->v[1] = (float)vl;
        f->t = -c; f->w40 = -c;
        vz = (float)(x87_fcos(a) * s * k); f->v[2] = vz;
        out(f, o, f->v[0], vl, vz, 4.0f);
        LAST(45);
    case 83:
        k = (float)((R() + 2.2f) * 8.0f); a = (float)turn();
        vl = (R() + 1.5f) * s * 3.0f;
        set_v(f, 0.0f, (float)vl, 0.0f);
        f->p[1] = (float)(vl * 3.0f + o[1]);
        f->p[0] = (float)(x87_fsin(a) * s * k + o[0]); f->p[2] = (float)(x87_fcos(a) * s * k + o[2]);
        f->w40 = life(); f->t = 0;
        LAST(1);
    case 74:
        k = (float)(R() + 1.2f); ANGLE();
        f->v[0] = (float)(x87_fsin(al) * s * k);
        f->v[1] = (float)((R() - 0.5f) * s * 3.0f);
        f->v[2] = (float)(x87_fcos(a) * s * k);
        spin(f);
        f->w40 = n; f->t = -4 * c;
        LAST(8);
    case 67:
        kl = (R() + 2.2f) * s; k = (float)(kl + kl); a = (float)turn();
        set_v(f, 0.0f, (float)((R() + 0.5f) * s * 3.0f), 0.0f);
        f->rot[0] = 0.0f; f->rot[1] = a; f->rot[2] = 0.0f;
        f->p[0] = (float)(x87_fsin(a) * k + o[0]);
        f->p[1] = (float)(o[1] - (ld)s * 8.0f);
        f->p[2] = (float)(x87_fcos(a) * k + o[2]);
        f->w40 = life(); f->t = 0;
        LAST(24);
    case 64:
        k = (float)(R() + 1.2f); al = (ld)c * 0.7853982f; a = (float)al;
        f->v[0] = (float)(x87_fsin(al) * s * k);
        vl = R() * s * 1.5f; f->v[1] = (float)vl;
        vz = (float)(x87_fcos(a) * s * k); f->v[2] = vz;
        out(f, o, f->v[0], vl, vz, 3.0f);
        f->w40 = life(); f->t = 0;
        LAST(8);
    case 54: case 116: case 117:
        k = (float)(R() + 0.5f); ANGLE();
        f->v[0] = (float)(x87_fsin(al) * s * k);
        f->v[1] = (float)((R() - 0.5f) * s * 3.0f);
        f->v[2] = (float)(x87_fcos(a) * s * k);
        f->w40 = (crt_rand() & 15) + 16; f->t = 0;
        f->s = (float)((R() + 1.0f) * size);
        LAST(n);
    case 78:
        k = (float)((R() + 1.5f) * 3.0f); ANGLE();
        vz = (float)x87_fsin(al);
        f->v[0] = (float)((ld)k * s * vz * 0.1f);
        f->v[1] = (float)((R() + 0.5f) * s * 1.5f);
        vl = x87_fcos(a) * s * k; f->v[2] = (float)(vl * 0.1f);
        f->p[0] = (float)((ld)k * s * vz + o[0]); f->p[2] = (float)(vl + o[2]);
        f->w40 = (crt_rand() & 15) + 16; f->t = 0;
        f->s = (float)((R() + 1.0f) * size);
        LAST(3);
    case 52:                                         /* its first velocity (two draws of it) is overwritten */
        k = (float)(R() + 1.2f); R(); R();
        f->v[0] = (float)((ld)k * s); f->v[1] = (float)turn(); vl = turn(); f->v[2] = (float)vl;
        f->t = -c;
        in(f, o, f->v[0], f->v[1], vl, 24.0f);
        LAST(24);
    case 53:
        f->rot[0] = 0.0f; f->rot[1] = (float)turn(); f->rot[2] = (float)turn();
        f->t = -c;
        in(f, o, f->v[0], f->v[1], f->v[2], 24.0f);
        LAST(1);
    case 49:
        k = (float)((R() + 2.0f) * size * 3.0f); al = turn();
        set_v(f, 0.0f, 1.5f, 0.0f);
        f->p[0] = (float)(x87_fsin(al) * k + o[0]); f->p[2] = (float)(x87_fcos(al) * k + o[2]);
        f->w40 = life(); f->t = -c * 2;
        LAST(64);
    case 44:
        k = (float)((R() + 1.2f) * 0.2f); ANGLE();
        f->v[0] = (float)(x87_fsin(al) * s * k);
        vl = (R() - 0.5f) * s * 0.5f; f->v[1] = (float)vl;
        vz = (float)(x87_fcos(a) * s * k); f->v[2] = vz;
        out(f, o, f->v[0], vl, vz, 20.0f);
        f->w40 = life(); f->t = -c;
        LAST(32);
    case 41:
        k = (float)((R() + 0.2f) * 0.6f); ANGLE();
        f->v[0] = (float)(x87_fsin(al) * k);
        f->v[1] = (float)((R() - 0.2f) * 0.8f);
        f->v[2] = (float)(x87_fcos(a) * k);
        LAST(14);
    case 32: f->t = 0; LAST(1);
    case 65: case 97: case 98: case 114: f->w3c = n; f->t = 0; LAST(1);
    case 96: LAST(1);
    case 33:
        f->rot[1] = (float)turn(); f->rot[2] = (float)turn();
        drift(f, 0.03f, 0.03f);
        f->t = 0; f->w44 = n;
        LAST(1);
    case 50:
        f->rot[1] = 0.0f; bits(&f->rot[2], 0x3fc90fdbu); f->t = 0;
        f->rot[0] = half_turns(c, 1.5707964f);
        f->w44 = crt_rand() & 255;
        LAST(2);
    case 76: case 85: case 75:
        f->rot[1] = 0.0f; bits(&f->rot[2], 0x3fc90fdbu);
        f->rot[0] = half_turns(c, 0.7853982f);
        f->p[1] = (float)((R() - 1.0f) * s * 0.5f + o[1]);
        k = (float)(kind == 75 ? (ld)(c + 1) * 0.1f : (R() + 0.2f) * 0.2f);
        f->v[0] = c & 1 ? -k : k;
        f->t = 0;
        f->s = (float)((1.0f - (ld)(float)c * 0.2f) * s);
        if (kind == 75) { f->w44 = 2 * c; LAST(3); }
        f->w44 = crt_rand() & 255;
        LAST(1);
    case 51: case 77: case 81: case 87: case 62:
        f->rot[1] = 0.0f;
        f->rot[0] = kind == 62 ? half_turns(c, 0.7853982f) : (float)turn();
        if (kind == 62) f->rot[2] = (float)(R() * 0.2f + 1.5707964f);
        else bits(&f->rot[2], kind == 87 && n != 0 ? 0xbfc90fdbu : 0x3fc90fdbu);
        f->p[1] = (float)((R() - 0.5f) * s * 4.0f + o[1]);
        f->v[0] = (float)((R() + 0.2f) * 0.2f);
        f->t = 0;
        f->w44 = crt_rand() & 255;
        if (kind == 87) { f->w44 = n; LAST(1); }
        LAST(kind == 62 ? 4 : n);
    case 61:
        f->rot[1] = 0.0f; f->rot[0] = half_turns(c, 0.7853982f);
        f->rot[2] = (float)(R() * 0.2f);
        for (int i = 0; i != 3; i++) f->f24[i] = o[i];
        f->v[0] = (float)((R() + 2.0f) * 0.1f); f->v[1] = (float)R();
        f->w44 = c; f->t = (-30 - c) * 2; f->w40 = n;
        LAST(20);
    case 69: case 109:
        dust(f, o);
        drift(f, 0.03f, 0.06f);
        f->f24[1] = (float)(R() * 0.015f);
        f->s = (float)((R() + 0.5f) * s);
        f->t = 0;
        if (kind == 109) f->w44 = (crt_rand() & 31) + 65;
        LAST(n);
    case 31: case 100: dust(f, o); drift(f, 0.03f, 0.03f); f->t = 0; LAST(1);
    case 108: set_v(f, 0.0f, 0.0f, 0.0f); f->t = 0; LAST(1);
    case 110:
        k = (float)(R() * 15.0f); al = turn();
        f->f24[1] = 1.0f;
        a = (float)(x87_fcos(al) * k); f->f24[0] = a;
        vl = x87_fsin(al) * k; f->f24[2] = (float)vl;
        f->v[0] = (float)(((ld)a - f->p[0]) * 0.01f);
        f->v[1] = (float)((1.0f - (ld)f->p[1]) * 0.01f);
        f->v[2] = (float)((vl - f->p[2]) * 0.01f);
        f->t = 0;
        LAST(1);
    case 34: case 60: case 90: {
        k = (float)(kind == 34 ? R() + 0.5f : (R() + 0.5f) * 0.2f); al = turn();
        ld h = R();
        beside(&f->f24[0], &f->f24[2], al, kind == 90 ? 4.1f : 0.1f, k, 0.0f, 0.0f, 0);
        f->f24[1] = (float)(kind == 34 ? h : kind == 60 ? h * 0.2f + 4.0f : h * 0.2f);
        rise(f, kind == 34 ? 0.03f : 0.1f, kind == 60 ? -0.1f : 0.1f);
        f->t = kind == 90 ? (-8 - c) * 2 : -4 - c;
        LAST(20);
    }
    case 45:
        k = (float)(R() + 0.5f); al = turn();
        beside(&f->p[0], &f->p[2], al, 0.1f, k, f->p[0], f->p[2], 1);
        f->p[1] = (float)(R() + f->p[1]);
        rise(f, 0.03f, 0.1f);
        f->t = (-2 - c) * 2;
        LAST(20);
    case 29:
        for (int i = 0; i != 3; i++) f->v[i] = (float)((R() - 0.5f) * s * 12.0f);
        f->rot[2] = (float)turn();
        f->w44 = n;
        return 1;
    case 107: f->rot[0] = (float)turn(); /* fall through */
    case 66: f->rot[1] = (float)turn(); /* fall through */
    case 4: case 28: case 95: case 112: case 146: f->rot[2] = (float)turn(); return 1;
    case 26: f->w44 = n; return 1;
    case 91: f->w44 = c; f->t = 0; LAST(3);
    case 47: case 48: f->rot[1] = (float)((ld)n * 0.0061359233f); return 1;
    case 36: gc1(0x446563, 0x40adc0u, (uint32_t)-1); /* fall through */
    case 19: case 20: case 42: f->w40 = n; return 1;
    case 21:
        f->v[0] = (float)((R() - 0.5f) * s * 0.3f);
        f->v[1] = (float)((R() + 0.5f) * s * 0.2f);
        f->v[2] = (float)((R() - 0.5f) * s * 0.3f);
        spin(f);
        f->t = -c;
        LAST(n);
    case 22:
        f->v[1] = 0.0f;
        f->v[0] = (float)((R() - 0.5f) * s * 0.3f); f->v[2] = (float)((R() - 0.5f) * s * 0.3f);
        vl = R() - 0.5f; f->p[1] = (float)(vl + vl + f->p[1]);
        a = (float)turn(); kl = R() * 6.0f + 1.0f;
        f->p[0] = (float)(x87_fsin(a) * kl + f->p[0]); f->p[2] = (float)(x87_fcos(a) * kl + f->p[2]);
        spin(f);
        f->t = -c;
        LAST(n);
    case 24: {
        f->v[0] = (float)(R() * 0.1f + 0.2f);
        spin(f);
        k = (float)((R() - 0.5f) * 20.0f); ANGLE();
        f->p[0] = (float)(x87_fsin(al) * k + f->p[0]);
        float b = -s_cam_yaw;
        f->p[0] = (float)(x87_fsin(b) * 5.0f + f->p[0] - (ld)f->v[0] * 60.0f);
        f->p[1] = (float)(R() * 10.0f + f->p[1] - (ld)f->v[1] * 60.0f);
        f->p[2] = (float)(x87_fcos(a) * k + x87_fcos(b) * 5.0f + f->p[2] - (ld)f->v[2] * 60.0f);
        f->t = -c;
        LAST(n);
    }
    case 88: {                                       /* rain: falls from 200 ticks up to the first thing it meets */
        f->v[0] = (float)((R() - 0.5f) * 0.05f);
        f->v[1] = (float)((R() * 0.21f + 0.1f) * -0.25f);
        f->v[2] = (float)((R() - 0.5f) * 0.05f);
        spin(f);
        f->p[1] = (float)((R() - 1.0f) * 5.0f + f->p[1]);
        a = (float)turn(); kl = R() * 30.0f;
        ld b = -(ld)s_cam_yaw;
        float hit = 0.0f;
        f->w44 = 400;
        f->p[0] = (float)(x87_fsin(a) * kl + x87_fsin(b) * 15.0f + f->p[0] - (ld)f->v[0] * 200.0f);
        f->p[1] = (float)(f->p[1] - (ld)f->v[1] * 200.0f);
        f->p[2] = (float)(x87_fcos(a) * kl + x87_fcos(b) * 15.0f + f->p[2] - (ld)f->v[2] * 200.0f);
        if (wall_ray(f->p[0], f->p[1], f->p[2], (float)((ld)f->v[0] * 400.0f), (float)((ld)f->v[1] * 400.0f), (float)((ld)f->v[2] * 400.0f), &hit,
                     (ground_hit *)(void *)f->m) != 0)
            f->w44 = (int32_t)(int64_t)((ld)hit * 400.0f);
        if (crt_rand() & 1) {
            ld w = f->w44;
            f->w44 = 200;
            for (int i = 0; i != 3; i++) f->p[i] = (float)(w * f->v[i] + f->p[i]);
            f->v[1] = -f->v[1];
        }
        LAST(n);
    }
    case 79: {
        if (s_wind_on > 0) {
            kl = R() * 0.6f + 0.5f;
            f->v[0] = (float)(x87_fsin(s_wind_yaw) * kl); f->v[2] = (float)(x87_fcos(s_wind_yaw) * kl);
        } else { f->v[0] = (float)(R() * 0.6f + 0.2f); f->v[2] = 0.0f; }
        f->v[1] = (float)(-0.1f - R() * 0.1f);
        spin(f);
        k = (float)((R() - 0.5f) * 80.0f); ANGLE();
        f->p[0] = (float)(x87_fsin(al) * k + f->p[0]);
        float b = -s_cam_yaw, hit = 0.0f;
        f->p[0] = (float)(x87_fsin(b) * 10.0f + f->p[0] - (ld)f->v[0] * 50.0f);
        f->p[1] = (float)(R() * 10.0f - 5.0f + f->p[1] - (ld)f->v[1] * 50.0f);
        f->w44 = 1000;
        f->p[2] = (float)(x87_fcos(a) * k + x87_fcos(b) * 10.0f + f->p[2] - (ld)f->v[2] * 50.0f);
        wall_ray(f->p[0], f->p[1], f->p[2], (float)((ld)f->v[0] * 100.0f), (float)((ld)f->v[1] * 100.0f), (float)((ld)f->v[2] * 100.0f), &hit,
                 (ground_hit *)(void *)f->m);        /* only the record is used */
        f->t = -c;
        LAST(n);
    }
    case 63: case 86:
        set_v(f, 0.0f, (float)((R() * 0.1f + 0.2f) * 0.25f), 0.0f);
        spin(f);
        f->p[0] = (float)((R() - 0.5f) * 20.0f + f->p[0]);
        a = -s_cam_yaw;
        f->p[0] = (float)(x87_fsin(a) * 15.0f + f->p[0]);
        f->p[2] = (float)((R() - 0.5f) * 20.0f + x87_fcos(a) * 15.0f + f->p[2]);
        f->t = -c;
        LAST(n);
    case 16: case 145:
        f->v[0] = (float)((R() - 0.5f) * 0.7f); f->v[1] = (float)((R() + 0.5f) * 0.97999996f); f->v[2] = (float)((R() - 0.5f) * 0.7f);
        f->t = -c;
        f->w40 = (crt_rand() & 15) - 2;
        f->w3c = n >= 10;
        if (n < 10) f->v[1] = (float)((ld)f->v[1] * 0.7f);
        LAST(n);
    case 15:
        f->v[0] = (float)((R() - 0.5f) * 3.2f); f->v[1] = (float)((R() + 0.1f) * 0.8f); f->v[2] = (float)((R() - 0.5f) * 3.2f);
        crt_rand();
        f->t = -c;
        LAST(8);
    case 106:
        kl = R() + 0.2f; k = (float)(kl + kl); al = turn();
        f->v[0] = (float)(x87_fsin(al) * s * k * 0.5f); f->v[1] = (float)(x87_fcos(al) * s * k * 0.5f);
        vl = (R() - 0.5f) * s * 1.5f; f->v[2] = (float)vl;
        out(f, o, f->v[0], f->v[1], vl, 3.0f);
        f->w40 = life(); f->t = -c;
        LAST(n);
    case 113:
        kl = R() + 0.2f; k = (float)(kl + kl); ANGLE();
        f->v[0] = (float)(x87_fsin(al) * s * k * 0.5f);
        f->v[1] = (float)(R() * s * 1.25f);
        f->v[2] = (float)(x87_fcos(a) * s * k * 0.5f);
        f->w40 = life(); f->t = -c;
        LAST(n);
    case 80:
        for (int i = 0; i != 16; i++) f->m[i] = *(const int32_t *)(const void *)(own + 0x2a8 + 4 * i);
        *(int32_t *)(void *)&f->rot[1] = *(const int32_t *)(const void *)(own + 0x35c); /* fall through */
    case 17:
        bits(&f->v[0], 0x3ca3d70au); bits(&f->v[1], 0x3b03126fu); f->v[2] = 0.0f;   /* 0.02, 0.002 */
        f->t = -(int32_t)((uint32_t)crt_rand() % 24u);
        LAST(1);
    case 6: case 7: case 8: case 9: f->w44 = s_9c48e04; return 1;
    case 18: case 84: f->t = 0; f->w40 = n; f->w44 = 0; AT_LEAST(1);
    case 5: case 10: case 11: case 12: case 92: case 111: case 13: case 14: case 27: case 43: case 59: case 118: case 103:
        k = (float)(R() * 0.5f); ANGLE();
        f->v[0] = (float)(x87_fsin(al) * k);
        f->v[1] = (float)((kind == 103 ? R() + 0.1f : R() - 0.5f) * 0.5f);
        f->v[2] = (float)(x87_fcos(a) * k);
        f->t = 0;
        f->rot[2] = (float)turn();
        AT_LEAST(n);
    case 89:
        k = (float)((R() + 2.0f) * 0.3f); ANGLE();
        f->v[0] = (float)(x87_fsin(al) * k);
        f->t = 0;
        f->v[1] = (float)((R() + 0.5f) * 0.2f);
        vl = x87_fcos(a) * k; f->v[2] = (float)vl;
        f->p[0] = (float)(f->p[0] - (ld)f->v[0] * 20.0f);
        f->p[1] = (float)((ld)f->p[1] + 0.5f);
        f->p[2] = (float)(f->p[2] - vl * 20.0f);
        f->rot[2] = (float)turn();
        AT_LEAST(n);
    case 37: case 38: case 39: case 40: case 55: case 56: case 57: case 58: case 70: case 71: case 72: case 73: case 122: case 123: case 124: case 125:
    case 126: case 127: case 128: case 129: case 130: case 131: case 132: case 134: case 135: case 136: case 137: case 138: case 139: case 140: case 141:
    case 142: case 143: case 144:
        f->v[0] = (float)((R() - 0.5f) * s * 1.6f); f->v[1] = (float)((R() + 0.1f) * s * 0.4f); f->v[2] = (float)((R() - 0.5f) * s * 1.6f);
        k = (float)((R() + 0.2f) * 0.5f); ANGLE();
        f->p[0] = (float)(x87_fsin(al) * k + f->p[0]);
        f->p[1] = (float)(R() * 0.5f + f->p[1]);
        f->p[2] = (float)(x87_fcos(a) * k + f->p[2]);
        f->rot[0] = (float)R();
        k = (float)((R() + 0.5f) * 0.2f); f->rot[1] = c & 1 ? -k : k;
        f->rot[2] = (float)turn();
        f->t = 0;
        f->w44 = (int32_t)((uint32_t)crt_rand() % 10u);
        LAST(12);
    }
    return 0;                                        /* no such effect: every free record is taken */
}

void effect_spawn(const uint8_t *own, float x, float y, float z, int32_t kind, float size, int32_t n)
{
    const float o[3] = { x, y, z };
    int32_t c = 0;
    s_fx_last = -1;
    for (int32_t i = 0; i != 4096; i++) {
        fx *f = &s_fx[i];
        if (f->kind != 0) continue;
        s_fx_last = i;
        f->own = (uint32_t)(uintptr_t)own;
        for (int k = 0; k != 3; k++) { f->p[k] = o[k]; f->v[k] = 0.0f; f->rot[k] = 0.0f; }
        f->t = 0; f->w44 = 0; f->kind = kind; f->s = size;
        if (fx_setup(f, own, o, kind, size, n, c)) return;
        c++;
    }
    char *b = g_gate.buf(0x443b50u);
    gc3(0x44644a, 0x4c238fu, (uint32_t)(uintptr_t)b, 0x527668u, (uint32_t)kind);   /* "EFFECT :%4d " */
    gc3(0x446457, 0x457d20u, 50, 0, (uint32_t)(uintptr_t)b);
}
