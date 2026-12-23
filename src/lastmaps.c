/* lastmaps.c — src/lastmaps.h. Names: leads. */
#include "lastmaps.h"
#include "crt.h"
#include "gate.h"
#include "rng.h"
#include "x87.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define HER_X F(0x9c48d90u)
#define HER_Y F(0x9c48d94u)
#define HER_Z F(0x9c48d98u)
#define FACING F(0x9c48ee4u)
#define VIEW F(0x9e6dd7cu)
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define MAP W(0x9b272dcu)
#define KIND W(0x9c5b01cu + 6968u * MAP)
#define PRACTICE I(0x9b272b0u)
#define IN_ROUND I(0x9b272b8u)
#define ROUND I(0x9b272bcu)
#define TICKS I(0x9b27398u)
#define PHASE I(0x9b27394u)
#define SCRIPT_PAD I(0x9b273a4u)                     /* the buttons a script holds her pad to; -1: the player's */
#define CLEARED I(0x9dbe614u)
#define FROM_BACK I(0x9dbe610u)
#define GUEST I(0x9dbe684u)
#define VIEW_SET I(0x9b272e4u)
#define EYE_X F(0x9b27580u)
#define EYE_Y F(0x9b27584u)
#define EYE_Z F(0x9b27588u)
#define AT_X F(0x9b27598u)
#define AT_Y F(0x9b2759cu)
#define AT_Z F(0x9b275a0u)
#define EACH(e) for (uint32_t e = 0x580150u; e != 0x5d9150u; e += 2848)   /* +0 kind, +4 state */
typedef long double ld;

static uint32_t bits(ld v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static int32_t living(void) { int32_t n = 0; EACH(e) n += I(e + 4) != 0; return n; }
static int32_t things(int32_t kind, int32_t state)
{
    int32_t n = 0;
    for (uint32_t p = 0x9ce398cu; p != 0x9cf3e7cu; p += 0x29c) n += I(p - 0x1dc) == kind && I(p) == state;
    return n;
}
/* a round is over: the next one is drawn */
static void next_round(uint32_t drawn, uint32_t warp, uint32_t back)
{
    ROUND++;
    const uint32_t next = gc0(drawn, 0x477510u);
    gc3(warp, 0x458c70u, next, 0, 0);
    gc0(back, 0x46ea50u);
    FROM_BACK = 0;
}
static void round_over(uint32_t drawn, uint32_t warp, uint32_t back)
{
    if (IN_ROUND == 1) next_round(drawn, warp, back);
    else if (I(0x9b273ecu) == 0) I(0x9b273ecu) = 1;
}

/* FUN_0044ae80 */
void foes_kept(int32_t row, uint32_t kinds, uint32_t clips)
{
    int32_t callers = 0, others = 0;
    EACH(e) {
        const int32_t k = I(e);
        if (I(e + 4) == 1 && (k == 15 || k == 79 || k == 80 || k == 45 || k == 86)) callers++;
        else if (I(e + 4) != 0) others++;
    }
    if (callers <= 0) return;
    for (int32_t n = 5 - others; n > 0; n--) {
        gc0(0x44af1e, 0x41b8b0u);
        if (I(0x9dbe648u) >= 30) continue;
        const float a = (float)((ld)rand01() * 6.2831854820251465f);
        const uint32_t r = (uint32_t)crt_rand();
        const uint32_t e = gc4(0x44af74, 0x41de00u, bits(x87_fsin(a) * -20.0f), 0, bits(x87_fcos(a) * 20.0f), W(0x527c48u + 4 * (10 * (uint32_t)row + r % kinds)));
        if (e == 0) continue;
        W(e + 0xa90) = (uint32_t)crt_rand() % clips;
        I(0x9dbe648u)++;
    }
}
/* FUN_0044ad80 */
void map_tick_9(void)
{
    char b[256];
    TICKS++;
    gc3(0x44ad99, 0x44ae80u, 0, 5, 1);
    if (TICKS > 60 && living() == 0 && PRACTICE != 0) round_over(0x44adeb, 0x44adf1, 0x44adf9);
    gc3(0x44ae2d, 0x4c238fu, P(b), 0x529130u, W(0x9b27398u));
    gc3(0x44ae3b, 0x457d20u, 0, 7, P(b));
    if (HER_Z < -83.0f) HER_Z = -83.0f;
    if (I(0x9c48ec4u) >= 600) gc0(0x44ae6c, 0x446dd0u);
}
/* FUN_0044b150 */
void map_tick_32(void)
{
    TICKS++;
    gc3(0x44b166, 0x44ae80u, 2, 6, 4);
    if (TICKS > 60 && living() == 0) round_over(0x44b1af, 0x44b1b5, 0x44b1bd);
    for (uint32_t i = 0; i != 13; i++) {
        const uint32_t p = 0x527cc0u + 12 * i;
        const float dx = (float)((ld)F(p) - HER_X), dz = (float)((ld)F(p + 8) - HER_Z);
        ld dy = (ld)F(p + 4) - HER_Y, d = (ld)dz * dz + (ld)dx * dx;
        if (dy < 0.0f) dy = -dy;
        if (d > 0.0f) d = x87_fsqrt(d);
        if (d < 5.0f && dy < 2.0f) I(0x9dbe6bcu + 4 * i) = 1;
    }
    int32_t n = 0;
    for (uint32_t i = 0; i != 13; i++) n += I(0x9dbe6bcu + 4 * i) != 0;
    if (n == 13 && ++I(0x9dbe6f0u) > 30) gc0(0x44b29f, 0x446dd0u);
}

/* she speaks to the keeper e: they face each other, the view will go over (keeper_view) */
static void keeper_met(uint32_t e, float dx, float dz)
{
    GUEST = 1;
    F(e - 4) = (float)x87_fpatan(-(ld)dx, -(ld)dz);
    const ld a = x87_fpatan(dx, dz);
    FACING = (float)a;
    const int32_t side = (int32_t)(int64_t)((a + VIEW + 0.39269909262657166f) * 1.2732395f + 8.0f) & 7;
    I(0x9c48ba0u) = side; I(0x9c48bc8u) = side;
    I(e + 0x5fc) = 1;
    W(0x9b275a4u) = W(e - 0x34); F(0x9b275a8u) = 3.0f; W(0x9b275acu) = W(e - 0x2c);
}
/* what she stands before (under 5 off) with the button down */
static int before(uint32_t e, float *dx, float *dz)
{
    if (I(e + 4) == 0) return 0;
    *dx = (float)((ld)F(e - 0x34) - HER_X);
    const ld z = (ld)F(e - 0x2c) - HER_Z;
    *dz = (float)z;
    return x87_fsqrt(z * *dz + (ld)*dx * *dx) < 5.0f && (B(W(0x9c48eb0u) + 4) & 0x10) != 0;
}
/* the view goes over to the keeper; -> 1 there */
static int keeper_view(uint32_t turn)
{
    if (GUEST <= 0) return 0;
    SCRIPT_PAD = 0;
    if (GUEST < 10) GUEST++;
    ld w = 6.2831854820251465f - (ld)FACING - 0.9424778819084167f;
    while (w < -3.1415927410125732f) w += 6.2831854820251465f;
    while (w > 3.1415927410125732f) w -= 6.2831854820251465f;
    const float want = (float)w;
    const uint32_t v[3] = { W(0x9e6dd7cu), bits(want), 0x3da0d97cu };
    const ld r = g_gate.callf(turn, 0x46c890u, 3, v);
    VIEW = (float)r;
    F(0x9c48ee8u) = (float)r;
    const ld side = r + 1.5707963705062866f;
    const float off = (float)((ld)GUEST * 0.5f);
    W(0x9b2759cu) = W(0x9b275a8u);
    VIEW_SET = 1;
    AT_X = (float)(x87_fsin(side) * off + F(0x9b275a4u));
    AT_Z = (float)((ld)F(0x9b275acu) - x87_fcos(side) * off);
    EYE_X = (float)(x87_fsin(r) * F(0x527498u) + AT_X);
    EYE_Y = (float)((ld)F(0x9b275a8u) + F(0x5274a0u));
    EYE_Z = (float)((ld)AT_Z - x87_fcos(r) * F(0x527498u));
    return r == want && GUEST >= 10;
}

/* the opening of the dungeon, seen from afar */
static void gate_shown(void)
{
    int32_t t = TICKS;
    SCRIPT_PAD = 0;
    if (t == 1) {
        I(0x9b27284u) = 10;
        gc0(0x44c0aa, 0x4678b0u);
        gc0(0x44c0af, 0x458b10u);
        gc2(0x44c0b7, 0x458790u, 0, 17);
        t = TICKS;
    }
    if (t < 720) {
        AT_Y = 4.0f; AT_Z = -20.0f; EYE_Y = 5.0f; EYE_Z = 10.0f;
        VIEW_SET = 1;
        AT_X = (float)((ld)TICKS * 0.029999999329447746f - 32.0f);
        EYE_X = (float)((ld)AT_X - 5.0f);
    } else VIEW_SET = 0;
    if (t == 600) { gc2(0x44c135, 0x458680u, 1, 120); t = TICKS; }
    if (t == 800) { gc2(0x44c14c, 0x458790u, 1, 120); t = TICKS; }
    if (t == 900) { gc3(0x44c168, 0x447400u, 7, 1, 0); I(0x9b2741cu) = 0; }
}
static void dungeon_entered(void)
{
    SCRIPT_PAD = 0;
    const int32_t n = (int32_t)gc0(0x44c1e6, 0x476d60u);
    I(0x9dbe67cu) = 0;
    if (n == -1) { gc3(0x44c215, 0x46e4a0u, W(0x9c48d90u), bits((ld)HER_Z - 1.0f), W(0x9c48ee4u)); return; }
    gc0(0x44c222, 0x429d90u);
    gc0(0x44c227, 0x447d90u);
    if (n == 0) { gc3(0x44c23a, 0x458c70u, MAP + 1, 0, 0); PRACTICE = 0; return; }
    const uint32_t to = gc1(0x44c255, 0x468770u, W(0x529eb0u + 4 * (uint32_t)n));
    gc3(0x44c25e, 0x458c70u, to, 0, 0);
    PRACTICE = 1;
}
/* FUN_0044c000 */
void map_tick_42(void)
{
    const uint32_t s = SLOT;
    SCRIPT_PAD = -1;
    if (++TICKS > 120 && B(s + 0x37bb) == 1 && B(s + 0x37f3) == 0) {
        gc3(0x44c05a, 0x447400u, 7, 1, 0);
        B(s + 0x37f3) = 1;
        CLEARED = 1;
    }
    if (I(0x9b2741cu) == 2 && TICKS <= 900) gate_shown();
    else {
        if (I(0x9dbe678u) != 0) {
            SCRIPT_PAD = 0;
            if (gc0(0x44c189, 0x458830u) != 0) {
                gc0(0x44c192, 0x461640u);
                I(0x9b27284u) = 8;
                gc0(0x44c1a1, 0x458b10u);
                gc2(0x44c1a9, 0x458790u, 0, 17);
            }
        } else if (HER_Z < -50.0f) { I(0x9dbe678u) = 1; gc2(0x44c1cc, 0x458680u, 0, 17); }
        if (I(0x9dbe67cu) != 0) dungeon_entered();
        else if (HER_X < -26.0f && HER_X > -38.0f) {
            if (B(s + 0x37bb) == 0) { if (HER_Z > 36.0f) HER_Z = 36.0f; }
            else if (HER_Z > 34.0f) { HER_Z = 34.0f; gc1(0x44c2d5, 0x458c00u, 0); SCRIPT_PAD = 0; I(0x9dbe67cu) = 1; }
        }
        if (I(0x9dbe680u) == 1) { I(0x9dbe680u) = 0; gc1(0x44c2f9, 0x40b080u, 55); gc1(0x44c300, 0x46e700u, 55); }
        if (I(0x9c48ed0u) == 0) EACH(e) {
            float dx, dz;
            if (!before(e, &dx, &dz)) continue;
            if (I(e) == 31) keeper_met(e, dx, dz);
            else if (I(e) == 32) {
                const uint8_t said = B(s + 0x3812);
                if (said > 2) continue;
                if (said < 2) B(s + 0x3812) = said + 1;
                if (said == 0) { gc3(0x44c403, 0x447400u, 7, 6, 0); I(0x9dbe680u) = 1; }
                else gc3(0x44c42c, 0x447400u, 7, said == 1 ? 7 : 8, 0);
                SCRIPT_PAD = 0;
            }
        }
    }
    VIEW_SET = 0;
    if (!keeper_view(0x44c4e4)) return;
    gc1(0x44c59c, 0x479510u, 2);
    gc0(0x44c5a1, 0x479500u);
    gc1(0x44c5a7, 0x458b80u, 0);
    GUEST = 0;
}
/* FUN_0044c750 */
void map_tick_43(void)
{
    const uint32_t s = SLOT;
    TICKS++;
    if (PRACTICE == 0 && FROM_BACK == 0 && TICKS == 30) gc2(0x44c79f, 0x407670u, 150, 0);
    if (TICKS >= 60) {
        if (living() == 0) {
            if (CLEARED == 0) { I(0x9b27404u) = 120; I(0x9b27408u) = 0; CLEARED = 1; }
            if (PRACTICE == 0) B(s + 0x3ad4 + KIND) = 1;
        }
        if (things(4, 0) == 0) gc0(0x44c84b, 0x446dd0u);
        if (TICKS >= 60) {
            int32_t callers = 0, called = 0;
            EACH(e) if (I(e + 4) != 0) { callers += I(e) == 30; called += I(e) == 18 && I(e + 0x670) == 1; }
            if (callers > 0 && called < 3) {
                const uint32_t e = gc4(0x44c8ae, 0x41de00u, bits(((ld)rand01() - 0.5f) * 30.0f), 0, 0xc2280000u, 18);
                if (e != 0) { W(e + 0x410) = 0; W(e + 0x414) = 0; F(e + 0x418) = -42.0f; W(e + 0xa90) = 1; }
            }
        }
    }
    if (HER_Z > 149.0f) {
        if (CLEARED == 0) HER_Z = 149.0f;
        else if (PRACTICE != 0) round_over(0x44c923, 0x44c929, 0x44c931);
        else {
            gc3(0x44c962, 0x458c70u, MAP + 1, 0, 0);
            gc0(0x44c96a, 0x46ea50u);
            FROM_BACK = 0;
            B(s + 0x3a70 + KIND) = 1;
        }
    } else if (HER_Z < -110.0f) {
        if (PRACTICE != 0) { HER_Z = -110.0f; return; }
        FROM_BACK = 1;
        gc3(0x44c9d5, 0x458c70u, MAP - 1, 0, 0);
        gc0(0x44c9dd, 0x46ea50u);
    }
}

/* FUN_0044d540 */
void keeper_tick(void)
{
    if (IN_ROUND != 1) return;
    if (I(0x9c48ed0u) == 0) EACH(e) {
        float dx, dz;
        if (before(e, &dx, &dz) && I(e) == 31) keeper_met(e, dx, dz);
    }
    if (!keeper_view(0x44d6d7)) return;
    gc1(0x44d7a3, 0x479510u, ROUND < 39 ? 3 : 4);
    gc0(0x44d7ab, 0x479500u);
    gc1(0x44d7b2, 0x458b80u, 0);
    GUEST = 0;
}
/* the ten best results: the last round's goes in at its time's place */
static void result_kept(uint32_t s)
{
    const uint32_t row = s + 0x4248;                 /* round, time */
    const int32_t time = I(0x9b272b4u);
    uint32_t i = 0;
    while (I(row + 8 * i + 4) != 0 && ROUND <= I(row + 8 * i) && (ROUND != I(row + 8 * i) || time >= I(row + 8 * i + 4))) if (++i == 10) return;
    for (uint32_t k = 9; k != i; k--) { W(row + 8 * k) = W(row + 8 * k - 8); W(row + 8 * k + 4) = W(row + 8 * k - 4); }
    I(row + 8 * i) = 60;
    I(row + 8 * i + 4) = time;
}
/* FUN_0044d7d0 */
void lord_gone(int32_t n)
{
    const uint32_t s = SLOT;
    if (n < 450) SCRIPT_PAD = 0;
    if (n == 450) {
        if (ROUND == 59) {
            const int again = B(s + 0x37f0) != 0 && B(s + 0x37f5) == 0;
            B(s + 0x37f4) = 1;
            if (again) gc3(0x44d83c, 0x447400u, 9, 7, 0);
            else gc3(0x44d84c, 0x447400u, 9, 6, 0);
        } else {
            gc4(0x44d864, 0x41de00u, 0x41e00000u, 0, 0xc1000000u, 31);   /* 28, 0, -8: the keeper */
            gc0(0x44d86c, 0x446dd0u);
        }
    } else if (n == 451 && B(s + 0x37f0) != 0 && B(s + 0x37f5) == 0) { B(s + 0x37f5) = 1; gc1(0x44d898, 0x46e770u, 82); }
    if (ROUND != 59) return;
    if (n >= 572 && gc0(0x44d8b8, 0x458830u) != 0) {
        result_kept(SLOT);
        gc0(0x44d952, 0x461640u);
        I(0x9b27284u) = 8;
        gc0(0x44d961, 0x458b10u);
        gc2(0x44d96a, 0x458790u, 0, 17);
    }
    if (n == 571) gc2(0x44d984, 0x458680u, 0, 17);
}

/* the first round opens: her sister talks, then the view from the far end */
static void round_opens(uint32_t s)
{
    int32_t t = TICKS;
    VIEW_SET = 1;
    VIEW = 2.356194496154785f;
    if (t == 231) {
        gc1(0x44da72, 0x458e40u, 80);
        t = TICKS;
        if (t == 231) { gc2(0x44da8f, 0x407670u, 300, 1); gc1(0x44da96, 0x458e40u, 32); t = TICKS; }
    }
    if (t <= 230) {
        uint32_t clip = 0;
        I(0x9c48c18u) = 2;
        if (t <= 200) {
            W(0x9c48c1cu) = W(0x9c48d90u);
            F(0x9c48c20u) = (float)(x87_fsin((ld)I(0x9c48edcu) * 0.03999999910593033f) * 0.20000000298023224f + HER_Y + 2.0f);
            F(0x9c48c24u) = (float)((ld)HER_Z + 6.0f);
            clip = 2;
        }
        gc2(0x44db10, 0x46c7d0u, 0x9c48bb0u, clip);
        t = TICKS;
        SCRIPT_PAD = 10;
    }
    if (t > 230) {
        VIEW = 0.0f;
        AT_X = 0.0f; AT_Y = 5.0f; AT_Z = 0.0f; EYE_X = 0.0f; EYE_Y = 5.0f;
        const ld z = (ld)(t - 230) * 0.5f - 40.0f;
        EYE_Z = z > -20.0f ? -20.0f : (float)z;
    } else {
        W(0x9b27598u) = W(0x9c48d90u); AT_Y = 2.0f; W(0x9b275a0u) = W(0x9c48d98u); EYE_Y = 5.0f;
        EYE_X = (float)(x87_fsin(2.670353889465332) * 15.0f + HER_X);
        EYE_Z = (float)((ld)HER_Z - x87_fcos(2.670353889465332) * 15.0f);
    }
    if (t == 230) { gc3(0x44dc10, 0x447400u, 7, 3, 0); B(s + 0x37fe) = 1; }
}
/* the lord (the first actor) has fallen */
static void lord_falls(void)
{
    I(0x9c48f4cu) = 10;
    if (IN_ROUND == 0) SCRIPT_PAD = 0;
    if (I(0x5807d0u) >= 300) {
        I(0x580108u) -= 2;
        if (I(0x580108u) < 0) { I(0x580108u) = 0; I(0x5807e8u) = 1; I(0x5807e4u) = 1; }
        if (I(0x5807d0u) < 348) {
            const float x = (float)(((ld)rand01() - 0.5f) * 10.0f + F(0x58011cu)), z = (float)((ld)rand01() * 12.0f + F(0x580124u));
            const uint32_t a[7] = { 0, bits(x), 0x3f000000u, bits(z), 69, 0x3ecccccdu, 3 };
            gcn(0x44dd04, 0x443b50u, 7, a);
        }
    }
    if (IN_ROUND == 1) gc1(0x44dd21, 0x44d7d0u, W(0x5807d0u));
    if (I(0x5807d0u) != 60) return;
    gc0(0x44dd39, 0x43f260u);
    F(0x58011cu) = 0.0f; W(0x580120u) = 0; F(0x580124u) = 0.0f; W(0x58014cu) = 0xc0490fdbu;
    W(0x9c48ee0u) = ~0u;
    gc0(0x44dd70, 0x40d250u);
    EACH(e) if (I(e + 4) == 1) { I(e + 4) = 2; I(e + 0x680) = 0; }
}
/* FUN_0044d990 */
void map_tick_47(void)
{
    const uint32_t s = SLOT;
    if (++TICKS > 490) gc0(0x44d9c8, 0x44de20u);
    SCRIPT_PAD = -1;
    int opening = 0;                                 /* the lord is set at 231 */
    if (PHASE == 1) {
        if (IN_ROUND == 1 && TICKS > 240) { next_round(0x44da12, 0x44da18, 0x44da20); opening = PHASE == 0; }
    } else if (PHASE == 0) {
        VIEW_SET = 0;
        if (TICKS < 520) SCRIPT_PAD = 0;
        opening = 1;
        if (TICKS < 506) { round_opens(s); opening = PHASE == 0; }
    }
    if (opening && TICKS == 231) W(gc4(0x44dc3a, 0x41de00u, 0, 0, 0, 29) + 0xa18) = 10;
    if (I(0x580154u) == 2) lord_falls();
    if (PHASE != 0 || TICKS <= 60) return;
    if (IN_ROUND == 1) {
        gc0(0x44ddaf, 0x44d540u);
        if (things(8, 2) == 1) { TICKS = 0; PHASE = 1; }
        return;
    }
    if (I(0x9c48f58u) == 500) I(0x9dbe690u)++;
    if (I(0x9dbe690u) >= 3) gc0(0x44de0b, 0x446dd0u);
}

/* FUN_00451fc0 */
void wraiths_kept(void)
{
    int32_t near_her = 0, callers = 0;
    EACH(e) {
        if (I(e + 4) != 1) continue;
        if (I(e) == 82) callers++;
        if (I(e) != 88) continue;
        const ld dx = (ld)HER_X - F(e - 0x34), dz = (ld)HER_Z - F(e - 0x2c);
        if (x87_fsqrt(dz * dz + dx * dx) > 40.0f) I(e + 4) = 0;
        else near_her++;
    }
    if (callers <= 0) return;
    for (int32_t n = 2 - near_her; n > 0; n--) {
        if (I(0x9dbe728u) >= 5000) continue;
        const ld a = (ld)rand01() * 6.2831854820251465f;
        const float sx = (float)x87_fsin(a), sz = (float)x87_fcos(a);
        uint32_t e = 0;
        for (int i = 0; i != 10 && e == 0; i++) {
            float hit[16];
            crt_rand();
            const ld d = (ld)rand01() * 5.0f + 10.0f;
            const uint32_t x = bits((ld)HER_X - sx * d), y = bits((ld)HER_Y + 5.0f), z = bits((ld)HER_Z - sz * d);
            if (gc4(0x4520d1, 0x42ebd0u, x, y, z, P(hit)) == 0) continue;
            ld dy = (ld)hit[3] - F(0x9c48c10u);
            if (dy < 0.0f) dy = -dy;
            if (!(dy > 3.0f)) e = gc4(0x45210c, 0x41de00u, x, bits(hit[3]), z, 88);
        }
        if (e == 0) continue;
        I(e + 0xa90) = crt_rand() & 1;
        I(0x9dbe728u)++;
    }
}

/* FUN_00476d60 */
int32_t dungeon_choice(void) { return I(0x9e8892cu); }
/* FUN_00476d70 */
void dungeon_menu_reset(void)
{
    gc2(0x476d7a, 0x430740u, 0x43600000u, 0x43080000u);   /* 224, 136 */
    I(0x9e88928u) = 10;
    I(0x9e8892cu) = 0;
}
/* FUN_004308a0 */
void list_menu_reset(void)
{
    gc0(0x4308a0, 0x479030u);
    I(0x9ab1f2cu) = 0;
    gc2(0x4308b9, 0x430740u, 0x42000000u, 0x42a00000u);   /* 32, 80 */
    I(0x9ab1f40u) = 0;
    I(0x9ab1f44u) = 0;
    int32_t n = 0;
    while (I(0x50fd80u + 52 * (uint32_t)n) != -1) n++;
    I(0x9ab1f28u) = n;
}
/* FUN_00479500 */
void keeper_stock(void)
{
    I(0x9e9e674u) = 1;
    gc0(0x47950a, 0x479100u);                        /* a tail jump */
}
