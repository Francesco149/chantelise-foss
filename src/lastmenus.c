/* lastmenus.c — src/lastmenus.h. Names: leads. */
#include "lastmenus.h"
#include "gate.h"
#include "rng.h"
#include "x87.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define KIND W(0x9c5b01cu + 6968u * W(0x9b272dcu))
#define KEYS W(0x9e6d7fcu)                           /* 0x10 / 0x20 buttons, 0x40000 up, 0x80000 down */
#define SCENE I(0x9b27284u)
#define VIEW F(0x9e6dd7cu)
typedef long double ld;

static uint32_t bits(ld v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static void sound(uint32_t site, uint32_t id) { gc1(site, 0x47b710u, id); }

/* ---- the line: the float at c1c, its speed c28; eight points from c5c, their speeds from cd4 ---- */
#define FX 0x9c48c1cu
#define FY 0x9c48c20u
#define FZ 0x9c48c24u
#define VX F(0x9c48c28u)
#define VY F(0x9c48c2cu)
#define VZ F(0x9c48c30u)
#define WET F(0x9c48c48u)                            /* the water's height where it fell, 1000: none yet */
#define SETTLED I(0x9e8879cu)
#define EACH(p) for (uint32_t p = 0x9c48c5cu; p != 0x9c48cbcu; p += 12)   /* +0x78: its speed */

static void puff(uint32_t site, uint32_t x, uint32_t y, uint32_t z, uint32_t kind, uint32_t size, uint32_t n)
{
    const uint32_t a[7] = { 0, x, y, z, kind, size, n };
    gcn(site, 0x443b50u, 7, a);
}
static void drops(uint32_t site, uint32_t x, uint32_t y, uint32_t z)
{
    for (int32_t i = 0; i != 4; i++) {
        const uint32_t size = bits((ld)i * 0.30000001192092896f + 0.5f), dz = bits((ld)rand01() - 0.5f + F(z));
        puff(site, bits((ld)rand01() - 0.5f + F(x)), y, dz, 17, size, 1);
    }
}
static int wall(uint32_t site, uint32_t p, uint32_t vx, uint32_t vy, uint32_t vz, float *at, float *hit)
{
    const uint32_t a[8] = { W(p), W(p + 4), W(p + 8), vx, vy, vz, P(at), P(hit) };
    return gcn(site, 0x42f110u, 8, a) != 0;
}
static void throws(void)
{
    if (I(0x9c48e48u) == 1) {                        /* she stands in the water */
        puff(0x46f0a7, W(0x9c48d90u), W(0x9c48d94u), W(0x9c48d98u), 145, 0x3e99999au, 12);
        sound(0x46f0b1, 0x142);
        if (I(W(0x9c5af10u) + 0x1b34) == 0) drops(0x46f115, 0x9c48d90u, W(0x9c48e4cu), 0x9c48d98u);
    }
    const ld a = (ld)VIEW + 3.1415927410125732f;
    W(0x9c48c2cu) = 0xbe4ccccdu;                     /* -0.2 */
    WET = 1000.0f;
    VX = (float)(x87_fsin(a) * -0.5f);
    VZ = (float)(x87_fcos(a) * 0.5f);
    for (int32_t i = 1; i != 10; i++) {
        const uint32_t v = 0x9c48cc8u + 12 * (uint32_t)i;
        const ld k = 0.800000011920929f - (ld)i * 0.05000000074505806f;
        F(v) = (float)-(x87_fsin(a) * k);
        W(v + 4) = 0xbe4ccccdu;
        F(v + 8) = (float)(x87_fcos(a) * k);
    }
    W(0x9c48d84u) = 0;
    SETTLED = 0;
    gc3(0x46f1d7, 0x441450u, 0x9c48b88u, 27, ~0u);
    sound(0x46f1e1, 0x211);
}
/* where it came to rest: deep enough all round, or it comes back */
static void settles(const float *was)
{
    int deep = WET != 1000.0f;
    float hit[16];
    __builtin_memcpy(hit, was, sizeof hit);
    for (int32_t i = 0; WET != 1000.0f && i != 8; i++) {   /* all eight, whatever the first ones say: the query selects a mesh */
        const ld a = (ld)i * 0.7853981852531433f;
        const uint32_t y = W(FY), x = bits(x87_fsin(a) * 4.0f + F(FX)), z = bits(x87_fcos(a) * 4.0f + F(FZ));
        if (gc4(0x46f885, 0x42ebd0u, x, y, z, P(hit)) != 0 && (((int32_t *)(void *)hit)[6] != 1 || hit[7] < hit[3])) deep = 0;
    }
    if ((KIND == 20 && F(0x9c48d94u) > 50.0f) || !deep) { gc2(0x46f8fc, 0x46ec70u, 1, 60); I(0x9c48ed0u) = 0; }
    else { I(0x9c48ed0u) = 14; I(0x9c48ed4u) = 0; }
    B(0x9c48d48u) = 0; W(0x9c48d40u) = 0; W(0x9c48d44u) = 0; B(0x9c48d49u) = 0;
    W(0x9c48d58u) = 0; W(0x9c48d5cu) = 0; W(0x9c48d60u) = 0; W(0x9c48d64u) = 0;
}
/* FUN_0046f060 */
void line_thrown(int32_t t)
{
    float hit[16], at[4];
    const ld a = (ld)VIEW + 3.1415927410125732f;
    if (t == 1) throws();
    else if (t >= 10 && t < 22) {
        VX = (float)(x87_fsin(a) * 0.14000000059604645f + VX);
        VY = (float)((ld)VY + 0.10999999940395355f);
        VZ = (float)((ld)VZ - x87_fcos(a) * 0.14000000059604645f);
    }
    for (int32_t i = 1; i != 9; i++) {
        if (t < i || t >= i + 10) continue;
        const uint32_t v = 0x9c48cc8u + 12 * (uint32_t)i;
        const float k = (float)((ld)i * 0.00800000037997961f + 0.07500000298023224f);
        F(v) = (float)(x87_fsin(a) * k + F(v));
        F(v + 4) = (float)((ld)i * 0.003000000026077032f + F(v + 4) + 0.07999999821186066f);
        F(v + 8) = (float)((ld)F(v + 8) - x87_fcos(a) * k);
    }
    const int32_t pose = I(0x9c48b98u);              /* the rod's end, c50 */
    F(0x9c48c54u) = (float)((ld)F(0x9c48d94u) + (pose == 1 ? 4.0f : 1.0f));
    if (pose <= 1) { W(0x9c48c50u) = W(0x9c48d90u); W(0x9c48c58u) = W(0x9c48d98u); }
    else {
        F(0x9c48c50u) = (float)(x87_fsin(F(0x9c48ee4u)) * 2.5f + F(0x9c48d90u));
        F(0x9c48c58u) = (float)(x87_fcos(F(0x9c48ee4u)) * 2.5f + F(0x9c48d98u));
    }
    W(0x9c48cbcu) = W(FX); F(0x9c48cc0u) = (float)((ld)F(FY) + 1.2999999523162842f); W(0x9c48cc4u) = W(FZ);
    int32_t n = 0;
    if (t == 1) EACH(p) {                            /* drawn straight */
        n++;
        for (uint32_t k = 0; k != 12; k += 4) F(p + k) = (float)(((ld)F(0x9c48cbcu + k) - F(0x9c48c50u + k)) * n * 0.1111111119389534f + F(0x9c48c50u + k));
    } else EACH(p) {
        for (uint32_t k = 0; k != 12; k += 4) F(p + k) = (float)((ld)F(p + k) + F(p + 0x78 + k));
        for (uint32_t k = 0; k != 12; k += 4) F(p + 0x78 + k) = (float)((ld)F(p + 0x78 + k) * 0.9800000190734863f);
        F(p + 0x7c) = (float)((ld)F(p + 0x7c) - 0.029999999329447746f);
    }
    gc2(0x46f449, 0x46c7d0u, 0x9c48b88u, 8);
    I(0x9c48c18u) = 2;
    hit[7] = -1000.0f;
    at[0] = 0.0f;
    if (wall(0x46f494, FX, W(0x9c48c28u), 0, W(0x9c48c30u), at, hit) && t >= 20) {
        VX = 0.0f;
        VZ = 0.0f;
        if (WET == 1000.0f && I(0x9c48d84u) == 0) { I(0x9c48d84u) = 1; gc2(0x46f4dd, 0x46ec70u, 0, 60); }
    }
    F(FX) = (float)((ld)F(FX) + VX);
    F(FZ) = (float)((ld)F(FZ) + VZ);
    W(0x9c48c44u) = W(FX); W(0x9c48c4cu) = W(FZ);
    VX = (float)((ld)VX * 0.9800000190734863f);
    VZ = (float)((ld)VZ * 0.9800000190734863f);
    if (gc4(0x46f554, 0x42ebd0u, W(FX), W(FY), W(FZ), P(hit)) == 0) hit[3] = (float)((ld)F(FY) - 100.0f);
    if (((int32_t *)(void *)hit)[6] == 1) {          /* over water */
        SETTLED = 1;
        WET = hit[7];
        VX = (float)((ld)VX * 0.699999988079071f);
        VZ = (float)((ld)VZ * 0.699999988079071f);
        EACH(p) { F(p + 0x78) = (float)((ld)F(p + 0x78) * 0.699999988079071f); F(p + 0x80) = (float)((ld)F(p + 0x80) * 0.699999988079071f); }
    }
    if (F(FY) > hit[7] && !((ld)F(FY) + VY > hit[7])) {   /* in it goes */
        puff(0x46f621, W(FX), bits(hit[7]), W(FZ), 145, 0x3e99999au, 12);
        sound(0x46f62b, 0x142);
        drops(0x46f680, FX, bits(hit[7]), FZ);
    }
    F(FY) = (float)((ld)F(FY) + VY);
    const ld under = (ld)hit[7] - 1.0f, bed = (ld)hit[3] - 0.5f;
    if (F(FY) < under) F(FY) = (float)under;
    if (t >= 30 && F(FY) < bed) {
        F(FY) = (float)bed;
        VX = 0.0f;
        VZ = 0.0f;
        SETTLED = 1;
        EACH(p) { W(p + 0x78) = 0; W(p + 0x80) = 0; }
    }
    EACH(p) {
        if (gc4(0x46f732, 0x42ebd0u, W(p), W(p + 4), W(p + 8), P(hit)) != 0) {
            if (F(p + 4) < hit[7]) F(p + 4) = hit[7];
            if (F(p + 4) < hit[3]) F(p + 4) = hit[3];
        }
        if (wall(0x46f785, p, W(p + 0x78), W(p + 0x7c), W(p + 0x80), at, hit)) { W(p + 0x78) = 0; W(p + 0x80) = 0; }
    }
    W(0x9c48cbcu) = W(FX); F(0x9c48cc0u) = (float)((ld)F(FY) + 1.2999999523162842f); W(0x9c48cc4u) = W(FZ);
    VY = (float)(((ld)VY - 0.029999999329447746f) * 0.9800000190734863f);
    if (t == 5) { sound(0x46f7ec, 0x157); return; }
    if (t >= 125) SETTLED = 1;
    if (t >= 65 && SETTLED != 0) settles(hit);
}

/* FUN_00430900 */
int32_t exchange_tick(void)
{
    const uint32_t counts = SLOT + 0x3e58;
    if ((KEYS & 0x20) != 0) return 1;
    int32_t at = I(0x9ab1f40u), top = I(0x9ab1f44u);
    if ((KEYS & 0x10) != 0) {
        const uint32_t row = 0x50fd80u + 52 * (uint32_t)(top + at);   /* what it gives, six pairs of what it takes: item, how many */
        int enough = 1;
        for (uint32_t p = row + 4; p != row + 52; p += 8) if (I(p) != -1 && I(p + 4) > I(counts + 4 * W(p))) enough = 0;
        if (enough && gc1(0x43098b, 0x46e6a0u, W(row)) != 0) {
            sound(0x4309a0, 0x14d);
            if (I(row) == 53) { B(0x9c5a95eu) |= 1; gc1(0x4309c0, 0x464950u, ~0u); }
            if (I(row) == 54) { B(0x9c5a95eu) |= 2; gc1(0x4309de, 0x464950u, ~0u); }
            if (I(row) == 55) { B(0x9c5a95eu) |= 4; gc1(0x4309fc, 0x464950u, ~0u); }
            gc1(0x430a07, 0x46e700u, W(row));
            for (uint32_t p = row + 4; p != row + 52; p += 8) if (I(p) != -1) I(counts + 4 * W(p)) -= I(p + 4);
        } else sound(0x430a42, 0x16a);
    } else {
        const int32_t was = at, was_top = top;
        if ((KEYS & 0x40000) != 0) { if (at > 0) at--; else if (top > 0) top--; }
        if ((KEYS & 0x80000) != 0) { if (at < 3) at++; else if (top < I(0x9ab1f28u) - 4) top++; }
        I(0x9ab1f40u) = at;
        I(0x9ab1f44u) = top;
        if (at != was || top != was_top) gc2(0x430ac8, 0x4307b0u, 0x42000000u, bits((ld)(at << 6) + 80.0f));
    }
    gc0(0x430ad0, 0x430770u);
    I(0x9ab1f2cu)++;
    return 0;
}
/* FUN_00477180 */
int32_t dungeon_tick(void)
{
    int32_t *const open = (int32_t *)(uintptr_t)0x9e88934u, *const done = (int32_t *)(uintptr_t)0x9e88930u;
    if (*done != 0) {
        if (*open <= 0) { if (*done == 2) I(0x9e8892cu) = -1; return 1; }
        --*open;
    } else {
        if (*open < 8) ++*open;
        if (*open == 8) {
            if ((KEYS & 0x10) != 0) { sound(0x4771d5, 0x143); *done = 4; }
            else if ((KEYS & 0x20) != 0) { sound(0x4771f2, 0x13d); *done = 2; }
            else gc0(0x477206, 0x477030u);
        }
    }
    gc0(0x47720b, 0x430770u);
    F(0x9e8891cu) = (float)((ld)F(0x9e8891cu) + 1.0f);
    return 0;
}

#define LEAVE_ROW I(0x9e9f240u)
#define LEAVE_T I(0x9e9f244u)
/* FUN_0047de90 */
void leave_menu_start(void)
{
    gc0(0x47de90, 0x479030u);
    LEAVE_ROW = 0;
    LEAVE_T = 0;
    gc2(0x47deab, 0x430740u, 0x435c0000u, 0x43880000u);   /* 220, 272 */
}
static void leave_row(uint32_t noise, int32_t by)
{
    LEAVE_ROW = (LEAVE_ROW + by) % 3;
    sound(noise, 0x146);
    gc2(0x47e025, 0x4307b0u, 0x435c0000u, bits((ld)(40 * LEAVE_ROW) + 272.0f));
}
/* FUN_0047dec0 */
void leave_menu_tick(void)
{
    if (LEAVE_T > 0) {
        if (++LEAVE_T == 30) gc2(0x47dedd, 0x458680u, 0, 17);
        if (LEAVE_T > 30 && gc0(0x47def3, 0x458830u) != 0) {
            gc0(0x47df00, 0x459130u);
            if (LEAVE_ROW == 0) { gc0(0x47df0e, 0x461640u); W(0x9b272dcu) = 0; SCENE = 1; gc0(0x47df27, 0x437690u); }
            else if (LEAVE_ROW == 1) { gc0(0x47df33, 0x4648b0u); gc0(0x47df38, 0x461640u); SCENE = 8; }
            else { SCENE = 0; gc0(0x47df53, 0x461640u); }
            gc0(0x47df58, 0x45faf0u);
            gc0(0x47df5d, 0x458b10u);
            gc2(0x47df66, 0x458790u, 0, 17);
        }
    } else if ((KEYS & 0x10) != 0) {
        LEAVE_T = 1;
        sound(0x47df88, 0x143);
        I(0x9e9f20cu)++;
        gc0(0x47df9b, 0x430770u);
        return;
    } else if ((KEYS & 0x40000) != 0) leave_row(0x47dfc6, 2);
    else if ((KEYS & 0x80000) != 0) leave_row(0x47dfff, 4);
    I(0x9e9f20cu)++;
    gc0(0x47e033, 0x430770u);
}
/* FUN_00459130 */
void scene_left(void)
{
    I(0x9dc101cu) = 1;
    I(0x9dc1010u) = 0;
    if (SCENE != 2) { I(0x9dc1024u) = SCENE; gc0(0x459151, 0x458f00u); }   /* tail jumps */
    else if (I(0x9dc1014u) >= 12) { I(0x9dc101cu) = 0; gc0(0x459165, 0x458f10u); }
}
/* FUN_0045ab90 */
void scene_5_tick(void)
{
    gc0(0x45ab90, 0x4064a0u);
    if (I(0x9e0bb48u) == 0) {
        if (gc0(0x45abcc, 0x45ada0u) != 0) { I(0x9e0bb48u) = 1; gc2(0x45abe3, 0x458680u, 0, 17); }
    } else if (gc0(0x45ab9e, 0x458830u) != 0) {
        SCENE = 0;
        gc0(0x45abb1, 0x45fff0u);
        gc0(0x45abb6, 0x47c4f0u);
        gc2(0x45abbf, 0x458790u, 0, 17);
        gc0(0x45abc7, 0x458b10u);                    /* a tail jump */
    }
}
/* what three scenes show: (group, record, name, width, height) */
/* FUN_0045fdf0 */
void priest_assets(void)
{
    gc5(0x45fe06, 0x45e2e0u, 7, 0x9e56998u, 0x52aea8u, 1024, 512);
    gc5(0x45fe21, 0x45e2e0u, 7, 0x9e56968u, 0x52ae8cu, 512, 512);
    gc5(0x45fe3c, 0x45e2e0u, 7, 0x9e567e8u, 0x52ac1cu, 512, 128);
    gc5(0x45fe57, 0x45e2e0u, 7, 0x9e56978u, 0x52af14u, 1024, 512);
    gc5(0x45fe75, 0x45e2e0u, 7, 0x9e56988u, 0x52af00u, 512, 512);
    gc5(0x45fe90, 0x45e2e0u, 10, 0x9e0de78u, 0x52adb8u, 1024, 512);
    gc5(0x45feab, 0x45e2e0u, 10, 0x9e56938u, 0x52aee8u, 256, 512);
    gc5(0x45fec6, 0x45e2e0u, 10, 0x9e56948u, 0x52ad70u, 256, 1024);
    gc5(0x45fee4, 0x45e2e0u, 10, 0x9e56958u, 0x52ad5cu, 128, 128);
}
/* FUN_0045fbd0 */
void result_assets(void)
{
    gc5(0x45fbe6, 0x45e2e0u, 5, 0x9e0de78u, 0x52adfcu, 1024, 512);
    gc5(0x45fc01, 0x45e2e0u, 5, 0x9e567b8u, 0x52ade4u, 512, 256);
    gc5(0x45fc1c, 0x45e2e0u, 5, 0x9e0d808u, 0x52add0u, 256, 512);
}
/* FUN_0045fb00 */
void over_assets(void)
{
    gc5(0x45fb16, 0x45e2e0u, 9, 0x9e0de78u, 0x52ad34u, 1024, 512);
}
/* FUN_0045faf0 */
void over_assets_free(void) { gc1(0x45faf2, 0x45e2a0u, 4); }
/* FUN_0045f940 */
void title_assets_free(void) { gc1(0x45f942, 0x45e2a0u, 1); }
/* FUN_00430e20 */
uint32_t priest_scene_tick(void) { gc0(0x430e20, 0x477800u); return 0; }
/* FUN_00477b50 */
void dungeon_drawn(void) { gc0(0x477b50, 0x477b60u); }   /* a tail jump */
/* FUN_0047b5d0 */
uint8_t never(void) { return 0; }
