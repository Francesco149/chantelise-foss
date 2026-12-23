/* fieldsys.c — src/fieldsys.h */
#include "fieldsys.h"
#include "actor.h"
#include "rng.h"
#include "gate.h"
#include "x87.h"
#include "retail_data.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define KIND W(0x9c5b01cu + 6968u * W(0x9b272dcu))
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define PL 0x9c48d90u                                /* the player's position */
#define HP F(0x9c48f44u)
#define EYE 0x9b27580u                               /* the sequences' camera: from, to, on */
#define LOOK 0x9b27598u
#define CAMERA W(0x9b272e4u)
static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static void sound(uint32_t site, uint32_t id) { gc1(site, 0x47b710u, id); }
static void effect(uint32_t site, uint32_t x, uint32_t y, uint32_t z, uint32_t kind, uint32_t size)
{
    uint32_t a[7] = { 0, x, y, z, kind, size, 1 };
    gcn(site, 0x443b50u, 7, a);
}
static void flash_on(uint32_t site) { gc0(site, 0x458e20u); }
static void back_to_play(void) { CAMERA = 0; W(0x9b275b0u) = 1; }

/* FUN_00446e40 */
void scene_lift(void)
{
    const uint32_t o = 0x9ce3728u + 668u * W(0x9dbe608u);
    int32_t n = I(0x9b27400u);
    CAMERA = 0;
    if (n == 0) { flash_on(0x446e6c); F(o + 4) = (float)((long double)F(o + 16) - 2.0f); n = I(0x9b27400u); }
    if (n == 30) { sound(0x446e8c, 364); effect(0x446ea7, W(o), W(o + 4), W(o + 8), 46, 0x3de147aeu); n = I(0x9b27400u); }
    if (n >= 30 && n <= 50) {
        F(o + 4) = (float)((long double)(n - 30) * 0.1f + ((long double)F(o + 16) - 2.0f));
        F(o) = (float)(((long double)rand01() - 0.5f) * 0.5f + F(o + 12));
        F(o + 8) = (float)(((long double)rand01() - 0.5f) * 0.5f + F(o + 20));
        n = I(0x9b27400u);
    }
    if (n == 50) for (uint32_t i = 0; i != 12; i += 4) W(o + i) = W(o + 12 + i);
    if (n > 0) {
        long double t = I(0x9b27400u), a = t * 0.002f + 3.1415927f;
        W(LOOK) = W(o + 12); F(LOOK + 4) = (float)((long double)F(o + 16) + 3.0f); W(LOOK + 8) = W(o + 20);
        F(EYE) = (float)(x87_fsin(a) * 20.0f + F(o + 12));
        F(EYE + 4) = (float)((long double)F(o + 16) + 10.0f - t * 0.01f);
        F(EYE + 8) = (float)(x87_fcos(a) * (20.0f - t * 0.01f) + F(o + 20));
        CAMERA = 1;
    }
    I(0x9b27400u) = n + 1;
    if (I(0x9b273f8u) == 0) back_to_play();
}

static uint32_t arrive(uint32_t site, uint32_t x)
{
    uint32_t e = gc4(site, 0x41de00u, x, 0x3f28f5c3u, 0, 66);   /* actor_spawn, at height 0.66 */
    I(e + 0xa18) = 10; W(e + 0xaa8) = 0;
    return e;
}
/* FUN_004556b0 */
void scene_arrival(void)
{
    CAMERA = 0;
    if (I(0x9b27400u) == 0) flash_on(0x4556c3);
    if (I(0x9b27400u) == 30) {
        sound(0x4556da, 364);
        effect(0x4556f0, 0, 0x3f28f5c3u, 0, 46, 0x3de147aeu);
        if (W(0x9dbe768u) == 0) { W(0x9dbe768u) = 1; W(0x9dbe748u) = arrive(0x455714, 0); }
        else if (W(0x9dbe768u) == 1) { W(0x9dbe768u) = 2; W(0x9dbe74cu) = arrive(0x455754, 0xbf800000u); W(0x9dbe750u) = arrive(0x455781, 0x3f800000u); }
    }
    if (I(0x9b27400u) >= 30)
        for (uint32_t p = 0x9dbe748u; p != 0x9dbe754u; p += 4) {   /* they fade in */
            if (W(p) == 0) continue;
            F(W(p) + 0xaa8) = (float)((long double)F(W(p) + 0xaa8) + 0.05f);
            if (F(W(p) + 0xaa8) > 1.0f) F(W(p) + 0xaa8) = 1.0f;
        }
    if (I(0x9b27400u) > 0) {
        long double t = I(0x9b27400u), k = t * 0.01f;
        float a = (float)(t * 0.002f + 3.1415927f);
        W(LOOK) = 0; W(LOOK + 4) = 0x406a3d71u; W(LOOK + 8) = 0;
        CAMERA = 1;
        F(EYE) = (float)(x87_fsin(a) * 20.0f);
        F(EYE + 4) = (float)(10.66f - k);
        F(EYE + 8) = (float)(x87_fcos(a) * (20.0f - k));
    }
    I(0x9b27400u)++;
    if (I(0x9b273fcu) == 0) back_to_play();
}

/* the camera at `a` round the map's point, `r` out and `far` deep, `k` nearer */
static void view(long double a, float r, float far, long double k)
{
    const float x = F(0x9dbe5f4u), y = F(0x9dbe5f8u), z = F(0x9dbe5fcu);
    F(LOOK) = x; F(LOOK + 4) = (float)((long double)y + 1.0f); F(LOOK + 8) = z;
    F(EYE) = (float)(x87_fsin(a) * r + x);
    F(EYE + 4) = (float)((long double)y + 5.0f - k);
    F(EYE + 8) = (float)(x87_fcos(a) * (far - k) + z);
}
/* FUN_00446ff0 */
void scene_map(void)
{
    int32_t n = I(0x9b27408u);
    CAMERA = 0;
    if (n == 0) { flash_on(0x447007); n = I(0x9b27408u); }
    if (n > 0) {
        const uint32_t st = W(0x9dbe614u);
        if (KIND == 3 || st == 2 || st == 4) {
            view(3.1415927f, 50.0f, 70.0f, (long double)n * 0.01f);
            if (KIND != 3 && st == 4) {              /* the picture goes dark, a burst of effects */
                if (n >= 60) {
                    long double v = (long double)F(0x9b27384u) - 0.05f;
                    F(0x9b27384u) = (float)v;
                    if (!(v >= 0.0f)) F(0x9b27384u) = 0.0f;
                }
                if (n == 50) { sound(0x447119, 376); n = I(0x9b27408u); }
                if (n >= 50 && n < 70) {
                    for (int i = 0; i != 26; i++) {
                        float a = (float)((long double)rand01() * 6.2831855f), r = (float)((long double)rand01() * 70.0f + 10.0f);
                        uint32_t size = bits((long double)rand01() + 3.0f), y = bits(x87_fcos(a) * r - 1.8f), x = bits(x87_fsin(a) * r + 5.0f);
                        effect(0x4471aa, x, y, 0x41600000u, 109, size);
                    }
                    n = I(0x9b27408u);
                }
            }
        } else {
            long double a = (long double)n * 0.002f;
            float s = (float)a, t = (float)n;
            a = st == 3 ? (long double)s + 6.2831855f : a + F(0x9dbe60cu) + 3.1415927f;
            view(a, 30.0f, 40.0f, (float)((long double)t * 0.01f));
        }
        CAMERA = 1;
    }
    I(0x9b27408u) = n + 1;
    if (I(0x9b27404u) == 1 && (KIND == 3 || W(0x9dbe614u) == 2)) flash_on(0x447367);
    if (I(0x9b27404u) == 0) back_to_play();
    gc0(0x447389, 0x43a990u);                        /* objects_tick */
}

/* FUN_0041bb80 */
void actors_animate(void)
{
    for (uint32_t e = 0x57fd30u; e != 0x5d8d30u; e += 0xb20) {
        uint32_t k = 0x5249f8u + 100 * W(e + 0x420);
        if (W(e + 0x424) != 0 && W(k) == 0) anim_step((anim_rec *)(uintptr_t)e, I(k + 4));
    }
}

/* FUN_004406b0: tail jumps; for 14 of these scripts (rooms.c) they are all that leads there, IDA had no function of them */
void map_tick(void)
{
    static const struct { uint32_t site, fn; } T[48] = {
        { 0x4406db, 0x447eb0 }, { 0x4406e0, 0x4494b0 }, { 0x4406e5, 0x449b80 }, { 0x4406ea, 0x44a010 }, { 0x4406ef, 0x44a440 }, { 0x0, 0x0 },
        { 0x4406f9, 0x44a7a0 }, { 0x4406fe, 0x44ab20 }, { 0x440703, 0x447600 }, { 0x440708, 0x44ad80 }, { 0x44072b, 0x44ed30 }, { 0x440730, 0x44f1b0 },
        { 0x440735, 0x44f600 }, { 0x44073a, 0x44fbe0 }, { 0x44073f, 0x4501a0 }, { 0x440744, 0x44e070 }, { 0x440749, 0x44b020 }, { 0x0, 0x0 },
        { 0x44074e, 0x4505f0 }, { 0x440753, 0x450a50 }, { 0x440758, 0x450ec0 }, { 0x44075d, 0x4512f0 }, { 0x440762, 0x451970 }, { 0x440767, 0x44e7c0 },
        { 0x44076c, 0x451d90 }, { 0x0, 0x0 }, { 0x440771, 0x4522d0 }, { 0x440776, 0x452740 }, { 0x44077b, 0x452bb0 }, { 0x440780, 0x453180 },
        { 0x440785, 0x4534e0 }, { 0x44078a, 0x453840 }, { 0x44078f, 0x44b150 }, { 0x440794, 0x453f50 }, { 0x440799, 0x454480 }, { 0x44079e, 0x454980 },
        { 0x4407a3, 0x454db0 }, { 0x4407a8, 0x4558b0 }, { 0x4407ad, 0x455f70 }, { 0x4407b2, 0x4567e0 }, { 0x4407b7, 0x457990 }, { 0x4407bc, 0x44b350 },
        { 0x44070d, 0x44c000 }, { 0x440712, 0x44c750 }, { 0x440717, 0x44cb70 }, { 0x44071c, 0x44ceb0 }, { 0x440721, 0x44d280 }, { 0x440726, 0x44d990 },
    };
    uint32_t k = KIND;
    if (k < 48 && T[k].fn != 0) gc0(T[k].site, T[k].fn);
}

static void hurt_pose(uint32_t site) { gc2(site, 0x46c7d0u, 0x9c48b88u, 1); }
/* FUN_00447bd0 */
void fall_check(void)
{
    if (I(0x9b273e8u) == 0) {
        const int32_t low = I(W(0x9c5af10u) + 0x1b18);
        if ((long double)(low - 2) > F(PL + 4) || (low == -1000 && W(0x9c48e48u) == 1)) {
            if (W(0x9b27374u) == 0) {
                gc1(0x447c4e, 0x46f950u, I(0x9b273ecu) > 0 || I(0x9c48f4cu) > 0 ? 0 : 3);
                if (!(HP > 0.0f)) HP = 0.0f;
                W(0x9b27374u) = 60;
            }
        }
    }
    if (I(0x9b27374u) <= 0) return;
    I(0x9b27374u)--;
    W(0x9c48ed0u) = 1; W(0x9c48e28u) = 30;
    hurt_pose(0x447cad);
    if (W(0x9b27374u) != 0) return;
    if (!(HP > 0.0f)) {
        HP = 0.0f;
        if (W(0x9b273e8u) == 0) W(0x9b273e8u) = 1;
        W(0x9c48e28u) = 30; W(0x9c48ed0u) = 1;
        hurt_pose(0x447d04);
        return;
    }
    for (uint32_t i = 0; i != 12; i += 4) W(PL + i) = W(0x9b272c8u + i);
    W(0x9c48ee4u) = W(0x9b272d4u);
    W(0x9b275b0u) = 1;
    gc3(0x447d4e, 0x46e4a0u, W(PL), W(PL + 8), W(0x9c48ee4u));   /* player_set */
    W(0x9c48ed0u) = 0;
    W(0x9e6dd7cu) = W(0x9c48ee8u) = W(0x9c48ee4u);
    W(0x9c48e28u) = 0;
}

/* FUN_00446c10 */
void hidden_taken(void)
{
    static const struct { uint16_t need[6], mark; } G[5] = {
        { { 0x373a, 0x373b, 0x373c, 0x373e, 0x373f, 0x3740 }, 0x3a78 }, { { 0x3742, 0x3743, 0x3744, 0x3745, 0x3746, 0x3747 }, 0x3a7f },
        { { 0x374a, 0x374b, 0x374c, 0x374d, 0x374e, 0x374f }, 0x3a87 }, { { 0x3752, 0x3753, 0x3754, 0x3755, 0x3756, 0x3757 }, 0x3a8f },
        { { 0x375a, 0x375b, 0x375c, 0x375d, 0x375e, 0x375f }, 0x3a97 } };
    const uint32_t s = SLOT;
    B(s + 0x3738 + KIND) = 2;
    for (int g = 0; g != 5; g++) {
        int all = 1;
        for (int i = 0; i != 6; i++) all &= B(s + G[g].need[i]) == 2;
        if (all) B(s + G[g].mark) = 1;
    }
}

static void sparkle(uint32_t site, uint32_t kind) { effect(site, W(PL), W(PL + 4), W(PL + 8), kind, 0x3dcccccdu); }
/* FUN_0046e770 */
void pickup_take(int32_t kind)
{
    if (kind < 7) {
        const uint32_t s = SLOT;
        const int32_t money = kind == 4 ? 100 : kind == 5 ? 50 : 10;
        if (kind < 4) return;
        I(s + 0x20) += money;
        if (I(s + 0x20) > 9999999) I(s + 0x20) = 9999999;
        gc5(0x46e9af, 0x446a20u, W(PL), W(PL + 4), W(PL + 8), 10, 2);
        sound(0x46e9b9, 332);
        return;
    }
    const uint32_t i = (uint32_t)kind - 7, item = 0x9e8bc70u + 596 * i;
    if ((int32_t)i >= 88 && (int32_t)i <= 95) {      /* Ferromin: full health */
        sound(0x46e7c6, 353);
        uint32_t v = gc1(0x46e7cc, 0x46e5b0u, i);
        gc5(0x46e7f4, 0x446a20u, W(PL), bits((long double)F(PL + 4) + 0.5f), W(PL + 8), v, 3);
        sparkle(0x46e818, 35); sparkle(0x46e83c, 52);
        W(0x9c48e2cu) = 30;
        sound(0x46e853, 354);
        gc1(0x46e859, 0x40b080u, i);
        return;
    }
    if (W(item + 12) == 1) {                         /* food: it heals */
        gc2(0x46e86f, 0x46e510u, W(item + 8), 1);
        sound(0x46e879, 353);
        sparkle(0x46e89d, 34); sparkle(0x46e8c1, 35);
        W(0x9c48e2cu) = 30;
        sound(0x46e8d8, 354);
        gc1(0x46e8de, 0x40b080u, i);
        return;
    }
    if (i >= 53 && i <= 55) { B(0x9c5a95eu) |= (uint8_t)(1u << (i - 53)); gc1(0x46e91e, 0x464950u, ~0u); }   /* kept outside the save slots: saved at once */
    gc1(0x46e927, 0x40b080u, i);
    if (gc1(0x46e92d, 0x46e700u, i) != 0) sound(0x46e942, 332);
}
