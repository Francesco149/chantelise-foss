/* town.c — src/town.h. Names: leads. */
#include "town.h"
#include "gate.h"
#include "pacer.h"
#include "x87.h"

#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define HER_X F(0x9c48d90u)
#define HER_Y F(0x9c48d94u)
#define HER_Z F(0x9c48d98u)
#define FAIRY_X F(0x9c48c1cu)
#define FAIRY_Y F(0x9c48c20u)
#define FAIRY_Z F(0x9c48c24u)
#define FACING F(0x9c48ee4u)
#define VIEW_ANGLE F(0x9e6dd7cu)
#define TICKS I(0x9b27398u)
#define SCRIPT_PAD I(0x9b273a4u)                     /* the buttons a script holds her pad to; -1: the player's */
#define VIEW_SET I(0x9b272e4u)                       /* the script places the view: */
#define AT_X F(0x9b27598u)
#define AT_Y F(0x9b2759cu)
#define AT_Z F(0x9b275a0u)
#define EYE_X F(0x9b27580u)
#define EYE_Y F(0x9b27584u)
#define EYE_Z F(0x9b27588u)
#define HINT I(0x9c48ec8u)                           /* the button's sign over her, 0 .. 10 */
#define PRESSED (B(W(0x9c48eb0u) + 4) & 0x10)
#define GOING I(0x9b27284u)                          /* the scene to go to */
#define AT_SHOP I(0x9dbe62cu)                        /* the doors: 1 while the picture closes */
#define AT_DOOR2 I(0x9dbe634u)
#define AT_DOOR3 I(0x9dbe630u)
#define LEAVING I(0x9dbe638u)
#define GUEST I(0x9dbe684u)                          /* ticks at the special shop's keeper */
#define THING(i) (0x9ce3728u + 668u * (i))           /* a placed object's record; +0x264: open */
#define T(o) B(s + 0x3700 + (o))                     /* the story's flags in the save */

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static int32_t ftol(long double v) { return (int32_t)(int64_t)v; }
static void event(uint32_t site, uint32_t set, uint32_t n, uint32_t how) { gc3(site, 0x447400u, set, n, how); }
static void at_shop(uint32_t site) { gc3(site, 0x46e4a0u, 0xc1f00000u, 0xc1633333u, 0x3fc90fdbu); }   /* she stands before the first door */
static void fairy(uint32_t site, uint32_t how) { gc2(site, 0x46c7d0u, 0x9c48bb0u, how); }
static void closing(uint32_t site) { gc2(site, 0x458680u, 0, 17); }
static void says(uint32_t site, uint32_t x, uint32_t y, uint32_t text) { gc4(site, 0x407070u, x, y, 0, text); }
static void shine(uint32_t site, uint32_t kind, uint32_t size)
{
    const uint32_t a[7] = { 0, W(0x9c48d90u), bits((long double)HER_Y + 0.20000000298023224f), W(0x9c48d98u), kind, size, 1 };
    gcn(site, 0x443b50u, 7, a);
}
static void then_event(uint32_t site, uint32_t set, uint32_t n, uint32_t how, uint32_t x, uint32_t z, uint32_t turn)
{
    const uint32_t a[6] = { set, n, how, x, z, turn };
    gcn(site, 0x447440u, 6, a);
}
static long double away(float x, float z)
{
    const long double dx = (long double)x - HER_X, dz = (long double)z - HER_Z;
    return x87_fsqrt(dz * dz + dx * dx);
}
static void hint_up(void) { if (++HINT > 10) HINT = 10; }
static void hint_down(long double d) { if (d < 9.0f && HINT > 0) HINT--; }

/* the new game's first visit */
static void first_visit(void)
{
    if (TICKS == 1) { SCRIPT_PAD = 0; event(0x447f1b, 1, 0, 4); }
    if (TICKS == 2) { SCRIPT_PAD = 0; event(0x447f35, 1, 3, 1); }
    if (TICKS == 3) {
        SCRIPT_PAD = 0;
        event(0x447f53, 1, 4, 0);
        I(0x9b2741cu) = 0;
        I(THING(W(0x9dbe63cu)) + 0x264) = 0;
        at_shop(0x447f84);
    }
}
/* her sister takes on a body for a while, and flies off */
static void changed(uint32_t s)
{
    SCRIPT_PAD = 0;
    if (TICKS == 60) {
        shine(0x448071, 36, 0x3f800000u);
        gc1(0x44807b, 0x458e40u, 150);
        gc1(0x448085, 0x47b710u, 0x176);
        gc1(0x44808b, 0x40adc0u, 1);
    }
    if (TICKS == 96) { gc1(0x4480a1, 0x47b710u, 0x17b); shine(0x4480d0, 49, 0x3e99999au); }
    const int32_t t = TICKS;
    if (t < 290) {
        I(0x9c48ba0u) = 4; I(0x9c48bc8u) = 0;
        W(0x9c48ee4u) = 0x405d2b0bu;
        I(0x9c48c18u) = 3;
        FAIRY_X = -1.0f; FAIRY_Z = -40.0f;
        FAIRY_Y = (float)(x87_fsin((long double)I(0x9c48edcu) * 0.03999999910593033f) * 0.20000000298023224f + 3.0999999046325684f);
    }
    if (t >= 180) {
        long double v = (long double)(t - 180) * 0.05000000074505806f;
        if (v > 1.0f) v = 1.0f;
        F(0x9c48da8u) = (float)(1.0f - v);
        F(0x9c48dacu) = (float)(v + 1.0f);
    }
    if (t == 200) {
        const uint32_t e = gc4(0x4481a3, 0x41de00u, W(0x9c48d90u), W(0x9c48d94u), W(0x9c48d98u), 56);
        W(0x9dbe5f0u) = e;
        I(e + 0xa90) = 5;
        I(W(0x9dbe5f0u) + 0xab4) = 1;
        F(W(0x9dbe5f0u) + 0xaa8) = 1.0f;
    }
    if (TICKS == 271) event(0x4481e6, 3, 8, 0);
    if (TICKS == 310) {
        gc1(0x4481ff, 0x407750u, 0x3f333333u);
        says(0x448214, 0x43be0000u, 0x43480000u, 0x5291bcu);   /* "I'm back!" */
        gc2(0x44821b, 0x407730u, 0, 0);
    }
    if (TICKS >= 290) {
        I(0x9c48c18u) = 3;
        if (FAIRY_X > -32.0f) {
            fairy(0x448253, 2);
            FAIRY_X = (float)((long double)FAIRY_X - 0.3499999940395355f);
            FAIRY_Z = (float)((long double)FAIRY_Z + 0.2800000011920929f);
        } else fairy(0x448287, 0);
        AT_X = FAIRY_X; AT_Y = 5.0f; AT_Z = FAIRY_Z;
        VIEW_SET = 1;
        EYE_Y = 6.0f;
        EYE_X = (float)(x87_fsin(VIEW_ANGLE) * 10.0f + FAIRY_X);
        EYE_Z = (float)((long double)FAIRY_Z - x87_fcos(VIEW_ANGLE) * 10.0f);
        const long double turn = (long double)VIEW_ANGLE + 0.10000000149011612f;
        VIEW_ANGLE = (float)turn;
        if (turn > 0.9110618829727173f) W(0x9e6dd7cu) = 0x3f693b5au;
    }
    if (TICKS == 320) gc2(0x44832b, 0x458680u, 0, 120);
    if (TICKS == 380) { gc1(0x448340, 0x407140u, 0); fairy(0x44834b, 0); }
    if (TICKS == 440) I(0x9b277c4u) = 1;
    else if (TICKS == 442) {
        T(0xcc) = 0; T(0xcd) = 1; T(0xaf) = 0;
        I(0x9b2742cu) = 1;
        I(W(0x9dbe5f0u) + 0x424) = 0;
        event(0x4483a1, 4, 0, 4);
        then_event(0x4483ba, 4, 1, 4, 0xc1f00000u, 0xc1633333u, 0x3fc90fdbu);
        at_shop(0x4483ce);
        F(0x9c48da8u) = 1.0f; F(0x9c48dacu) = 1.0f;
        FAIRY_X = -34.0f; FAIRY_Z = -14.0f;
    }
}
/* somebody waits in the town */
static void met(uint32_t s)
{
    if (TICKS >= 742) return;
    SCRIPT_PAD = 0;
    if (TICKS == 330) I(gc4(0x448443, 0x41de00u, 0x40000000u, 0, 0xc1f00000u, 56) + 0xab4) = 1;
    if (TICKS == 1) {
        HER_X = 0.0f; HER_Z = -44.0f;
        F(0x9c48da8u) = 0.0f; F(0x9c48dacu) = 0.0f;
        event(0x448484, 3, 0, 1);
    }
    if (TICKS == 179) event(0x44849b, 3, 1, 1);
    if (TICKS == 120) gc2(0x4484af, 0x458680u, 0, 60);
    int32_t t = TICKS;
    VIEW_SET = 1;
    if (t < 180) {
        AT_Y = 8.0f; EYE_Y = 10.0f;
        AT_X = (float)((long double)t * -0.029999999329447746f);
        EYE_X = AT_X;
        AT_Z = (float)((long double)t * 0.029999999329447746f - 20.0f);
        EYE_Z = (float)((long double)AT_Z - 20.0f);
    } else {
        const float x = (float)((long double)HER_X - 1.0f), z = HER_Z;
        float far_ = 18.0f;
        I(0x9c48c18u) = 3;
        if (t == 181) { FAIRY_X = -24.0f; FAIRY_Z = -17.0f; }
        FAIRY_Y = (float)(x87_fsin((long double)I(0x9c48edcu) * 0.03999999910593033f) * 0.20000000298023224f + 3.0f);
        if (t > 380) {
            const long double turn = (long double)VIEW_ANGLE + 0.05000000074505806f;
            VIEW_ANGLE = turn > 0.0f ? 0.0f : (float)turn;
            const long double v = 18.0f - (long double)(t - 380) * 0.5f;
            far_ = v < 10.0f ? 10.0f : (float)v;
        } else VIEW_ANGLE = (float)-x87_fpatan((long double)x - -24.0f, (long double)z - -17.0f);
        if (t >= 190 && t < 340) {
            fairy(0x448625, 2);
            FAIRY_X = (float)(((long double)x - -24.0f) * 0.006666666828095913f + FAIRY_X);
            FAIRY_Z = (float)(((long double)z - -17.0f) * 0.006666666828095913f + FAIRY_Z);
        } else fairy(0x44866d, 0);
        if (TICKS == 340) {
            gc1(0x448686, 0x407750u, 0x3ecccccdu);
            says(0x44869b, 0x43b90000u, 0x435c0000u, 0x5291acu);   /* "Wait a moment." */
            gc2(0x4486a2, 0x407730u, 1, 1);
        }
        if (TICKS == 390) gc1(0x4486b7, 0x407140u, 1);
        t = TICKS;
        I(0x9c48ba0u) = 0; I(0x9c48bc8u) = 0;
        FACING = (float)(3.1415927410125732f - (long double)VIEW_ANGLE);
        AT_X = FAIRY_X; AT_Y = 5.0f; AT_Z = FAIRY_Z;
        EYE_Y = 6.0f;
        EYE_X = (float)(x87_fsin(VIEW_ANGLE) * far_ + FAIRY_X);
        EYE_Z = (float)((long double)FAIRY_Z - x87_fcos(VIEW_ANGLE) * far_);
    }
    if (t >= 700) {
        HER_X = 2.0f; HER_Z = -30.0f;
        long double v = (long double)(t - 700) * 0.05000000074505806f;
        if (v > 1.0f) v = 1.0f;
        F(0x9c48da8u) = (float)v;
        F(0x9c48dacu) = (float)(2.0f - v);
    }
    if (t == 480) event(0x4487a6, 3, 2, 0);
    if (TICKS == 740) event(0x4487bd, 3, 3, 0);
    if (TICKS == 741) {
        W(0x9c48ee8u) = W(0x9e6dd7cu);
        FACING = (float)(3.1415927410125732f - (long double)VIEW_ANGLE);
        T(0xc5) = 1;
    }
}
/* the first door: Aira's shop, or what happens on the way in */
static void shop_door(uint32_t s)
{
    const uint32_t door = THING(W(0x9dbe63cu));
    if (AT_SHOP != 0) {
        SCRIPT_PAD = 0;
        if (gc0(0x448829, 0x458830u) == 0) return;
        AT_SHOP = 0;
        if (T(0xbf) != 0 && T(0xc4) == 0 && T(0xc2) == 0) { T(0xc2) = 1; event(0x448866, 2, 3, 1); }
        else if (T(0xc5) == 1 && T(0xcf) == 0 && T(0xc8) == 0) { T(0xc8) = 1; event(0x448896, 3, 4, 1); }
        else if (T(0xbc) == 0 && T(0xac) != 0 && T(0xad) != 0) { T(0xbc) = 1; event(0x4488c6, 1, 5, 1); }
        else {
            GOING = 6;
            gc1(0x4488d8, 0x479510u, 0);
            gc0(0x4488dd, 0x458b10u);
            gc2(0x4488e5, 0x458790u, 0, 17);
        }
        at_shop(0x4488fc);
        I(door + 0x264) = 0;
        return;
    }
    const long double d = away(-34.0f, -14.199999809265137f);
    if (d < 4.0f) hint_up(); else hint_down(d);
    if (d < 4.0f && PRESSED) {
        SCRIPT_PAD = 0;
        I(door + 0x264) = 1;
        AT_SHOP = 1;
        closing(0x4489aa);
    }
}
static void second_door(uint32_t s)
{
    if (AT_DOOR2 != 0) {
        SCRIPT_PAD = 0;
        if (gc0(0x4489c4, 0x458830u) == 0) return;
        AT_DOOR2 = 0;
        if (T(0xc5) == 1 && T(0xcb) == 0 && T(0xc7) == 0) {
            if (T(0xc3) == 1) { T(0xc7) = 1; event(0x448a08, 8, 2, 1); return; }
            if (T(0xc3) == 0) { T(0xc3) = 1; T(0xc7) = 1; event(0x448a4a, 8, 3, 1); return; }
        }
        if (T(0xc3) != 0) {
            GOING = 11;
            gc0(0x448a6b, 0x430df0u);
            gc0(0x448a70, 0x458b10u);
            gc2(0x448a78, 0x458790u, 0, 17);
        } else { event(0x448a89, 8, 1, 1); T(0xc3) = 1; }
        return;
    }
    const long double d = away(23.0f, 42.0f);
    if (!(d < 4.0f)) { hint_down(d); return; }
    if (T(0xbf) == 0) return;
    if (PRESSED) { SCRIPT_PAD = 0; AT_DOOR2 = 1; closing(0x448afc); }
    hint_up();
}
#define DOOR3 0x4220cccdu, 0xc0866666u, 0x4096cbe4u
static void third_door(uint32_t s)
{
    const uint32_t door = THING(W(0x9dbe640u));
    if (AT_DOOR3 != 0) {
        if (T(0xbf) == 0) {
            gc3(0x448b7e, 0x46e4a0u, DOOR3);
            event(0x448b87, 2, 1, 1);
            then_event(0x448ba0, 2, 2, 0, DOOR3);
            AT_DOOR3 = 0;
            T(0xbf) = 1; T(0xb5) = 1; T(0xb9) = 1;
        } else if (T(0xcf) != 0 && T(0xd0) == 0) {
            SCRIPT_PAD = 0;
            if (gc0(0x448bea, 0x458830u) == 0) return;
            T(0xd0) = 1; T(0xb7) = 1;
            event(0x448c0a, 4, 4, 1);
            AT_DOOR3 = 0;
        }
        return;
    }
    const long double d = away(44.20000076293945f, -4.199999809265137f);
    I(door + 0x264) = 0;
    if (!(d < 4.0f)) { hint_down(d); return; }
    if (!((T(0xbc) == 1 && T(0xbd) == 0) || (T(0xbe) != 0 && T(0xbf) == 0) || (T(0xcf) != 0 && T(0xd0) == 0))) return;
    if (PRESSED) {
        AT_DOOR3 = 0;
        if (T(0xcf) != 0 && T(0xd0) == 0) { SCRIPT_PAD = 0; AT_DOOR3 = 1; closing(0x448cdd); }
        else if (T(0xbe) != 0) {
            event(0x448cf6, 1, 9, 3);
            then_event(0x448d0f, 2, 0, 4, DOOR3);
            AT_DOOR3 = 1;
        } else { event(0x448d23, 1, 6, 0); T(0xbd) = 1; T(0xb4) = 1; }
        gc3(0x448d4c, 0x46e4a0u, W(0x9c48d90u), W(0x9c48d98u), 0x3fc90fdbu);
        W(0x9c48ee8u) = 0x40a0d97cu; W(0x9e6dd7cu) = 0x40a0d97cu;
    }
    hint_up();
}
static void way_out(void)
{
    if (LEAVING != 0) {
        SCRIPT_PAD = 0;
        if (gc0(0x448db2, 0x458830u) == 0) return;
        gc0(0x448dbb, 0x461640u);
        GOING = 8;
        gc0(0x448dca, 0x458b10u);
        gc2(0x448dd2, 0x458790u, 0, 17);
    } else if (HER_Z < -50.0f) { LEAVING = 1; closing(0x448df5); }
}

/* she has pressed the button beside someone; 1: the bubble is closed now */
static int32_t talked(uint32_t s, uint32_t e, int32_t chapter)
{
    const float dx = (float)((long double)F(e - 0x34) - HER_X), dz = (float)((long double)F(e - 0x2c) - HER_Z);
    const int32_t kind = I(e);
    int32_t line = -1, lines = 1, who = -1;
#define TO_HER (float)x87_fpatan(-(long double)dx, -(long double)dz)
    SCRIPT_PAD = 0;
    if (kind == 31) {                                /* the keeper of the special shop */
        GUEST = 1;
        F(e - 4) = TO_HER;
        const long double a = x87_fpatan(dx, dz);
        FACING = (float)a;
        const int32_t side = ftol((a + VIEW_ANGLE + 0.39269909262657166f) * 1.2732394933700562f + 8.0f) & 7;
        I(e + 0x5fc) = 1;
        I(0x9c48ba0u) = side; I(0x9c48bc8u) = side;
        W(0x9b275a4u) = W(e - 0x34); F(0x9b275a8u) = 3.0f; W(0x9b275acu) = W(e - 0x2c);
    }
    if (kind == 32) {
        F(e - 4) = TO_HER;
        FACING = (float)x87_fpatan(dx, dz);
        gc1(0x448fba, 0x458bc0u, 0);
    }
    switch (I(e)) {
    case 9:
        if (T(0xac) != 0) { who = 0; break; }
        line = 0; lines = 4;
        if (I(e + 0x5fc) >= 4) T(0xac) = 1;
        break;
    case 10:
        if (T(0xad) != 0) { who = 1; break; }
        line = 5; lines = 3;
        if (I(e + 0x5fc) >= 3) T(0xad) = 1;
        break;
    case 57: who = 2; break;
    case 58: who = 3; break;
    case 59: who = 4; break;
    }
    if (who != -1) {                                 /* eight lines by person and chapter, round and round */
        const uint32_t row = 0x5277e8u + 32 * (uint32_t)(who * 7 + chapter);
        if (I(row + 4 * W(e + 0x608)) == -1) I(e + 0x608) = 0;
        lines = 1;
        line = I(row + 4 * W(e + 0x608));
    }
    if (line == -1 || gc0(0x4490a2, 0x407790u) == 0) return 0;
    F(e - 4) = TO_HER;
    FACING = (float)x87_fpatan(dx, dz);
    const int32_t n = I(e + 0x5fc);
    if (n >= lines) return 1;
    says(0x4490f4, 0x43ce0000u, 0x42e00000u, W(0x5276a0u + 4 * (uint32_t)(n + line)));
    I(e + 0x5fc)++;
    return 0;
}
static void people(uint32_t s)
{
    for (uint32_t e = 0x580150u; e != 0x5d9150u; e += 2848) {
        if (I(e + 4) == 0) continue;
        const long double dx = (long double)HER_X - F(e - 0x34), dz = (long double)HER_Z - F(e - 0x2c);
        const long double d = x87_fsqrt(dz * dz + dx * dx);
        int32_t chapter = 0;
        if (T(0xbe) != 0) chapter = 1;
        if (T(0xbf) != 0) chapter = 2;
        if (T(0xc4) != 0) chapter = 3;
        if (T(0xcf) != 0) chapter = 4;
        if (T(0xd5) != 0) chapter = 5;
        if (T(0xe5) != 0) chapter = 6;
        if (d < 5.0f ? PRESSED && talked(s, e, chapter) : I(e + 0x5fc) > 0) {
            I(e + 0x5fc) = 0;
            I(e + 0x608)++;
            gc1(0x44912c, 0x407140u, 1);
        }
        if (I(e + 0x5fc) > 0) {                      /* the bubble stays at the one who talks */
            float at[8];
            gc4(0x449158, 0x478c80u, W(e - 0x34), bits((long double)F(e - 0x30) + 3.0f), W(e - 0x2c), P(at));
            gc2(0x44917b, 0x407770u, bits((long double)at[0] + 48.0f), bits((long double)at[1] - 64.0f));
            gc1(0x449185, 0x407750u, 0x3ecccccdu);
        }
    }
}
/* the view goes over to the special shop's keeper, then the shop opens */
static void to_keeper(void)
{
    if (GUEST <= 0) return;
    SCRIPT_PAD = 0;
    if (GUEST < 10) GUEST++;
    long double w = 6.2831854820251465f - (long double)FACING - 0.9424778819084167f;
    while (w < -3.1415927410125732f) w += 6.2831854820251465f;
    while (w > 3.1415927410125732f) w -= 6.2831854820251465f;
    const float want = (float)w;
    const uint32_t a[3] = { W(0x9e6dd7cu), bits(want), 0x3da0d97cu };
    const long double r = g_gate.callf(0x449237, 0x46c890u, 3, a);
    VIEW_ANGLE = (float)r;
    F(0x9c48ee8u) = (float)r;
    const long double side = r + 1.5707963705062866f;
    const float off = (float)((long double)GUEST * 0.5f);
    W(0x9b2759cu) = W(0x9b275a8u);
    VIEW_SET = 1;
    AT_X = (float)(x87_fsin(side) * off + F(0x9b275a4u));
    AT_Z = (float)((long double)F(0x9b275acu) - x87_fcos(side) * off);
    EYE_X = (float)(x87_fsin(r) * F(0x527498u) + AT_X);
    EYE_Y = (float)((long double)F(0x9b275a8u) + F(0x5274a0u));
    EYE_Z = (float)((long double)AT_Z - x87_fcos(r) * F(0x527498u));
    if (r != want || GUEST < 10) return;
    gc1(0x4492ef, 0x479510u, 2);
    gc0(0x4492f4, 0x479500u);
    gc1(0x4492fa, 0x458b80u, 0);
    GUEST = 0;
}

/* FUN_00447eb0 */
void town_tick(void)
{
    const uint32_t s = 0x9c3c368u + 17068u * W(0x9b272acu);
    SCRIPT_PAD = -1;
    VIEW_SET = 0;
    TICKS++;
    if (I(0x9b2741cu) == 1) first_visit();
    else if (T(0xce) == 1) { event(0x447f9e, 4, 3, 0); T(0xce) = 0; T(0xcf) = 1; at_shop(0x447fc0); }
    else if (T(0xcd) == 1) { event(0x447fdb, 4, 2, 1); T(0xcd) = 0; T(0xce) = 1; T(0xec) = 1; }
    else if (T(0xd4) == 1) { T(0xd4) = 0; event(0x448012, 5, 4, 1); at_shop(0x448026); }
    else if (T(0xcc) == 1) changed(s);
    else if (T(0xc4) == 1 && T(0xc5) == 0) met(s);
    else shop_door(s);
    second_door(s);
    third_door(s);
    way_out();
    if (SCRIPT_PAD == -1 && I(0x9c48ed0u) == 0) people(s);
    to_keeper();
    char b[256];
    gc3(0x449318, 0x4c238fu, P(b), 0x529130u, (uint32_t)TICKS);   /* "SC:%4d" */
    dbg_text_put(0, 7, b);
}
