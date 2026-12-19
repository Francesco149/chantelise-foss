/* shots.c — src/shots.h */
#include "shots.h"
#include "crt.h"
#include "rng.h"
#include "gate.h"
#include "x87.h"
#include "retail_data.h"

#define A(p) ((uint32_t)(uintptr_t)(p))
#define E(o) (*(float *)(void *)(e + (o)))         /* the actor: ai.c's offsets */
#define I(o) (*(int32_t *)(void *)(e + (o)))
#define YAW E(0x41c)
typedef struct shot {
    int32_t kind, w4, w8, wc, w10;
    uint32_t owner;                                  /* +0x14: the actor (a VA) */
    int32_t w18[16];
    float pos[3], v[3], f70[3], aim[3];              /* +0x58 +0x64 +0x70 +0x7c */
    float pitch, yaw, roll;                          /* +0x88 */
    int32_t t, w98, w9c, wa0;                        /* +0x94: its ticks */
    float fa4;
    int32_t wa8, wac;
    float fb0, fb4;
    int32_t wb8;
    int32_t m[16];                                   /* +0xbc: the actor's matrix +0x398 */
    float scale;                                     /* +0xfc */
    int32_t w100, w104, w108, serial, w110;
} shot;
_Static_assert(sizeof(shot) == 0x114 && __builtin_offsetof(shot, m) == 0xbc && __builtin_offsetof(shot, serial) == 0x10c, "retail layout");

RETAIL_STATIC(0x9cb0008, shot, s_shots, [512]);
RETAIL_STATIC(0x527650, int32_t, s_shot_last, );     /* the record used last, -1: none was free */
RETAIL_STATIC(0x9dbe5e8, int32_t, s_shot_serial, );
RETAIL_STATIC(0x9c48d90, const float, s_pl_pos, [3]);
RETAIL_STATIC(0x9b273ac, int32_t, s_fan_phase, );
#define S_ESHOT 0x527658u                            /* "ESHOT :%4d  " */

static void bits(float *f, uint32_t u) { *(uint32_t *)(void *)f = u; }
static void raw(float *to, const void *from) { *(int32_t *)(void *)to = *(const int32_t *)from; }
static void raw3(float *to, const uint8_t *from) { for (int k = 0; k != 3; k++) raw(&to[k], from + 4 * k); }
static float any_angle(void) { return (float)((long double)rand01() * 6.2831855f); }
static void roll_and_go(shot *s) { s->roll = any_angle(); s->fa4 = 0.0f; s->scale = 1.0f; }
static void to_matrix(shot *s) { uint32_t r; raw((float *)(void *)&r, &s->roll); gc2(0x442f58, 0x48115du, A(s->m), r); }
static void tilt(shot *s, const uint8_t *e) { s->pitch = (float)x87_fpatan(0.1f, 0.5f); raw(&s->yaw, e + 0x41c); }
/* straight ahead at k a tick */
static void ahead(shot *s, uint8_t *e, float k) { s->v[0] = (float)(x87_fsin(YAW) * k); s->v[2] = (float)(x87_fcos(YAW) * k); }
static void two_steps_out(shot *s, uint8_t *e)
{
    s->pos[0] = (float)((long double)s->v[0] + s->v[0] + E(0x3ec));
    s->pos[2] = (float)((long double)s->v[2] + s->v[2] + E(0x3f4));
}

int32_t shot_serial(void) { return s_shot_serial++; }

/* shot n of the pattern -> the pattern's count; 0: no such pattern (it never ends: every free record is taken) */
static int32_t shot_setup(shot *s, uint8_t *e, int32_t pat, int32_t n)
{
    long double sl, cl, al;
    float k, f;
    switch (pat) {
    case 9: case 17: case 28: case 34: return 1;
    case 45: case 46: case 72:
        if (pat == 72) s->scale = 1.5f;
        raw3(s->pos, e + 0x3ec);
        ahead(s, e, 0.8f);
        s->v[1] = (float)(pat == 46 ? ((long double)rand01() - 1.0f) * 0.1f : ((long double)rand01() * 0.4f + 0.6f) * -0.8f);
        s->roll = any_angle();
        return 1;
    case 35:
        s->pos[0] = (float)(x87_fsin(YAW) * 8.0f + E(0x3ec));
        raw(&s->pos[1], e + 0x3f0);
        s->pos[2] = (float)(x87_fcos(YAW) * 8.0f + E(0x3f4));
        s->fb4 = 5.0f; s->fa4 = 0.0f;
        return 1;
    case 55:
        s->scale = 3.0f;
        raw3(s->pos, e + 0x3ec);
        ahead(s, e, 0.4f);
        s->v[1] = 0.0f;
        s->roll = any_angle();
        return 1;
    case 49:
        raw3(s->pos, e + 0x6c4);
        ahead(s, e, 0.8f);
        s->v[1] = (float)((long double)s->pos[1] * -0.01f);
        s->scale = I(0x420) >= 69 && I(0x420) <= 72 ? 0.4f : 0.7f;
        s->roll = any_angle();
        return 1;
    case 1:
        sl = x87_fsin(YAW); cl = x87_fcos(YAW);
        if (I(0x420) == 29) {                        /* at the player */
            s->pos[0] = (float)(sl * 2.5f + E(0x3ec));
            s->pos[1] = (float)((long double)E(0x3f0) + 8.0f);
            long double z = cl * 2.5f + E(0x3f4);
            s->pos[2] = (float)z;
            float dx = (float)((long double)s_pl_pos[0] - s->pos[0]), dy = (float)((long double)s_pl_pos[1] + 2.0f - s->pos[1]);
            long double dz = s_pl_pos[2] - z, d = x87_fsqrt(dz * dz + (long double)dy * dy + (long double)dx * dx);
            if (d > 0.0f) { s->v[0] = (float)(dx / d); s->v[1] = (float)(dy / d); s->v[2] = (float)(dz / d); }
            s->scale = 4.0f; s->fa4 = 3.0f;
        } else {
            s->pos[0] = (float)(sl * 0.5f + E(0x3ec));
            s->pos[1] = (float)((long double)E(0x3f0) + 1.5f);
            f = (float)cl;
            s->pos[2] = (float)(cl * 0.5f + E(0x3f4));
            bits(&s->v[1], 0xbda3d70bu);             /* -0.08 and one ulp */
            s->v[0] = (float)(sl * 0.4f);
            s->v[2] = (float)((long double)f * 0.4f);
        }
        s->roll = any_angle();
        return 1;
    case 43:
        s->roll = (float)((long double)n * 2.0943952f + 1.5707964f);
        raw(&s->yaw, e + 0x41c);
        s->pitch = (float)((long double)rand01() * 300.0f + 10.0f);
        s->f70[0] = (float)(((long double)rand01() + 0.5f) * 0.31415927f);
        s->f70[1] = any_angle();
        s->pos[0] = (float)(x87_fsin(YAW) * 0.5f + E(0x3ec));
        s->pos[1] = (float)((long double)E(0x3f0) + 1.5f);
        s->pos[2] = (float)(x87_fcos(YAW) * 0.5f + E(0x3f4));
        ahead(s, e, 2.0f);
        s->v[1] = 0.0f;
        s->w98 = n % 3;
        s->wac = n >= 3;
        return 6;
    case 40: case 42: case 54:
        f = (float)(((long double)rand01() + 1.0f) * 0.7853982f);
        al = crt_rand() & 1 ? (long double)f + YAW : (long double)YAW - f;
        if (pat == 54) {
            raw3(s->pos, e + 0x6d0 + 12 * n);
            s->v[0] = (float)(((long double)s->pos[0] - E(0x3ec)) * 0.02f);
            long double up = (s->pos[1] - ((long double)E(0x3f0) + 10.0f)) * 0.02f;
            s->v[1] = (float)up;
            if (!(up >= 0.0f)) s->v[1] = 0.0f;
            s->v[2] = (float)(((long double)s->pos[2] - E(0x3f4)) * 0.02f);
        } else {
            if (pat == 42) al = (long double)rand01() * 3.1415927f;
            sl = x87_fsin(al); cl = x87_fcos(al);
            f = (float)sl;
            s->pos[0] = (float)(sl * 0.5f + E(0x3ec));
            s->pos[1] = (float)((long double)E(0x3f0) + 4.0f);
            s->pos[2] = (float)(cl * 0.5f + E(0x3f4));
            s->v[0] = (float)((long double)f * 0.4f);
            bits(&s->v[1], 0x3e0f5c29u);             /* 0.14 */
            s->v[2] = (float)(cl * 0.4f);
        }
        s->f70[0] = (float)(((long double)rand01() - 0.5f) * 3.0f);
        s->f70[1] = (float)((long double)rand01() + 1.0f);
        s->f70[2] = (float)(((long double)rand01() - 0.5f) * 3.0f);
        s->roll = any_angle();
        if (pat == 42) { s->v[1] = -s->v[1]; s->pos[1] = (float)((long double)s->pos[1] - 4.0f); }
        return pat == 54 ? 8 : 1;
    case 31:
        sl = x87_fsin(YAW); cl = x87_fcos(YAW);
        f = (float)sl;
        s->pos[0] = (float)(sl * 2.5f + E(0x3ec));
        s->pos[1] = (float)((long double)E(0x3f0) + 8.0f);
        s->pos[2] = (float)(cl * 2.5f + E(0x3f4));
        bits(&s->v[1], 0xbd4ccccdu);                 /* -0.05 */
        s->fa4 = 0.0f;
        s->v[0] = (float)((long double)f * 0.5f);
        s->v[2] = (float)(cl * 0.5f);
        return 1;
    case 37:
        k = (float)(((long double)rand01() + 1.0f) * 0.25f);
        al = (long double)rand01() * 6.2831855f;
        f = (float)al;
        s->v[0] = (float)(x87_fsin(al) * k);
        s->v[1] = (float)((long double)rand01() * 0.8f + 0.2f);
        s->v[2] = (float)(x87_fcos(f) * k);
        roll_and_go(s);
        return 1;
    case 30: case 36:
        k = (float)((long double)rand01() * 0.8f + 0.1f);
        s->scale = pat == 30 ? 2.0f : 1.0f;
        sl = x87_fsin(YAW); cl = x87_fcos(YAW);
        s->pos[0] = (float)(sl * 2.5f + E(0x3ec));
        s->pos[1] = (float)((long double)E(0x3f0) + (pat == 30 ? 8.8f : 3.5f));
        s->pos[2] = (float)(cl * 2.5f + E(0x3f4));
        if (I(0x420) == 51) {
            s->pos[0] = (float)(sl * 0.5f + E(0x3ec));
            s->pos[1] = (float)((long double)E(0x3f0) + 0.5f);
            s->pos[2] = (float)(cl * 0.5f + E(0x3f4));
            s->scale = 0.8f;
            k = (float)((long double)k * 0.1f);
        }
        s->v[0] = (float)(sl * k);
        s->v[2] = (float)(cl * k);
        if (pat == 30) s->v[1] = (float)-((long double)rand01() * k);
        else {
            f = (float)((long double)rand01() * 0.8f - 0.4f);
            s->v[1] = (float)((long double)rand01() * f * 0.5f);
        }
        s->roll = any_angle();
        s->fa4 = 0.0f;
        return 1;
    case 47: case 48:
        k = (float)((long double)rand01() * 0.17f + 0.5f);
        if (pat == 48) k = (float)((long double)k * 0.5f);
        ahead(s, e, k);
        s->v[1] = (float)(pat == 47 ? ((long double)rand01() - 0.5f) * 0.1f : ((long double)rand01() - 1.5f) * k);
        roll_and_go(s);
        s->scale = 2.0f;
        return 1;
    case 29:
        if (I(0x420) == 27) {
            k = (float)((long double)rand01() * 0.05f + 0.15f);
            al = ((long double)rand01() - 0.5f) * 0.15707964f + YAW;
            sl = x87_fsin(al); cl = x87_fcos(al);
            f = (float)sl;
            s->pos[0] = (float)(sl * 0.5f + E(0x3ec));
            s->pos[1] = (float)((long double)E(0x3f0) + 1.2f);
            s->pos[2] = (float)(cl * 0.5f + E(0x3f4));
            s->v[0] = (float)((long double)k * f);
            s->v[1] = (float)((long double)k * 0.1f);
            s->v[2] = (float)(k * cl);
            roll_and_go(s);
            return 1;
        }
        k = (float)((long double)rand01() * 0.07f + 0.1f);
        sl = x87_fsin(YAW); cl = x87_fcos(YAW);
        s->pos[0] = (float)(sl * 2.5f + E(0x3ec));
        s->pos[1] = (float)((long double)E(0x3f0) + 8.8f);
        s->pos[2] = (float)(cl * 2.5f + E(0x3f4));
        f = (float)sl; s->v[0] = (float)((long double)k * f);
        s->v[1] = (float)(k - (long double)rand01() * 0.3f);
        f = (float)cl; s->v[2] = (float)((long double)k * f);
        roll_and_go(s);
        s->scale = 2.0f;
        return 1;
    case 59: ahead(s, e, 0.6f); s->v[1] = 0.0f; s->fa4 = 0.0f; return 1;
    case 73: case 74: raw(&s->yaw, e + 0x41c); /* fall through */
    case 60: s->fa4 = 0.0f; s->w98 = crt_rand(); return 1;
    case 14:
        ahead(s, e, 0.3f);
        bits(&s->v[1], 0xbd75c28fu);                 /* -0.06 */
        two_steps_out(s, e);
        s->pos[1] = (float)((long double)E(0x3f0) + 0.68f);
        tilt(s, e);
        s->fa4 = 20.0f;
        return 1;
    case 58:                                         /* from above the player */
        s->v[0] = 0.0f; bits(&s->v[1], 0xbe99999au); s->v[2] = 0.0f;
        s->pos[0] = (float)(((long double)rand01() - 0.5f) * 5.0f + s_pl_pos[0]);
        s->pos[1] = (float)((long double)s_pl_pos[1] + 20.0f);
        s->pos[2] = (float)(((long double)rand01() - 0.5f) * 5.0f + s_pl_pos[2]);
        bits(&s->pitch, 0x3fc90fdbu);
        s->roll = any_angle();
        to_matrix(s);
        s->fa4 = 0.0f;
        return 1;
    case 71:
        s->pitch = 0.0f;
        raw(&s->yaw, e + 0x41c);
        s->roll = any_angle();
        to_matrix(s);
        s->fa4 = 0.0f;
        return 1;
    case 33:
        ahead(s, e, 0.3f);
        bits(&s->v[1], 0x3e051eb8u);                 /* 0.13 */
        s->scale = 0.5f;
        two_steps_out(s, e);
        s->pos[1] = (float)((long double)E(0x3f0) + 1.06f);
        s->fa4 = 20.0f;
        tilt(s, e);
        return 1;
    case 56: case 57:
        ahead(s, e, 0.5f);
        s->v[1] = 0.0f; s->scale = 3.8f;
        raw3(s->pos, e + 0x6c4);
        s->fa4 = 3.0f;
        tilt(s, e);
        return 1;
    case 61:
        ahead(s, e, 0.3f);
        s->v[1] = 0.0f; s->scale = 1.0f;
        two_steps_out(s, e);
        raw(&s->pos[1], e + 0x3f0);
        s->fa4 = 0.0f;
        tilt(s, e);
        return 1;
    case 20:
        f = (float)(((long double)rand01() - 0.5f) * 0.62831855f + YAW);
        al = ((long double)rand01() + 1.0f) * 0.05f;
        s->v[0] = (float)(x87_fsin(f) * al);
        bits(&s->v[1], 0x3ca3d70au);                 /* 0.02 */
        s->v[2] = (float)(x87_fcos(f) * al);
        raw(&s->pos[0], e + 0x3ec);
        s->pos[1] = (float)((long double)E(0x3f0) + 1.8f);
        raw(&s->pos[2], e + 0x3f4);
        s->roll = any_angle();
        s->fa4 = 20.0f;
        return 1;
    case 70: s->v[1] = 0.5f; raw3(s->f70, e + 0x3ec); return 1;
    case 13: case 15: case 16: case 21: case 26: case 32: case 39: case 41: case 51: case 52: case 53:
        ahead(s, e, pat == 41 ? 0.3f : 0.5f);
        s->v[1] = 0.0f;
        s->pos[0] = (float)((long double)s->v[0] + E(0x3ec));
        s->pos[1] = (float)((long double)E(0x3f0) + 2.0f);
        s->pos[2] = (float)((long double)E(0x3f4) + s->v[2]);
        raw(&s->yaw, e + 0x41c);
        s->roll = any_angle();
        s->fa4 = 20.0f;
        return 1;
    case 10:
        raw(&s->pos[0], e + 0x3ec);
        s->pos[1] = (float)((long double)E(0x3f0) + 11.0f);
        raw(&s->pos[2], e + 0x3f4);
        ahead(s, e, 2.0f);
        bits(&s->v[1], 0xbe4ccccdu);                 /* -0.2 */
        return 1;
    case 50: {                                       /* eight in a row across the player, 4 ticks apart */
        static const int32_t place[8] = { -3, -1, -4, 2, 1, 3, -2, 4 };
        long double w = (long double)place[(s_fan_phase + n) % 8] * 5.0f;
        w = w > 0.0f ? w - 3.0f : w + 3.0f;
        al = -(long double)YAW;
        s->aim[0] = (float)(x87_fcos(al) * w + s_pl_pos[0]);
        s->aim[1] = (float)((long double)s_pl_pos[1] + 2.0f);
        s->aim[2] = (float)(x87_fsin(al) * w + s_pl_pos[2]);
        raw(&s->pos[0], e + 0x3ec);
        s->pos[1] = (float)((long double)E(0x3f0) + 11.0f);
        raw(&s->pos[2], e + 0x3f4);
        ahead(s, e, 2.0f);
        s->v[1] = 0.0f;
        s->w9c = n; s->t = -4 * n;
        return 8;
    }
    }
    return 0;
}

/* FUN_004426c0 */
void shots_spawn(uint8_t *e, int32_t pat, int32_t w4)
{
    int32_t n = 0;
    s_shot_last = -1;
    for (int32_t i = 0; i != 512; i++) {
        shot *s = &s_shots[i];
        if (s->kind != 0) continue;
        s_shot_last = i;
        s->kind = pat; s->w4 = w4; s->owner = A(e);
        s->t = 0; s->pitch = s->yaw = s->roll = 0.0f;
        s->v[0] = s->v[1] = s->v[2] = 0.0f;
        raw3(s->pos, e + 0x3ec);
        for (int k = 0; k != 16; k++) s->m[k] = I(0x398 + 4 * k);
        s->fa4 = 0.0f; s->scale = 1.0f; s->w9c = -1; s->w104 = 0; s->w98 = 0; s->wc = -1;
        s->serial = shot_serial();
        s->fb0 = 1.0f;
        int32_t count = shot_setup(s, e, pat, n);
        if (++n == count) return;
    }
    char *b = g_gate.buf(0x4426c0u);
    gc3(0x4438e4, 0x4c238fu, A(b), S_ESHOT, (uint32_t)pat);
    gc3(0x4438f2, 0x457d20u, 50, 1, A(b));
}
