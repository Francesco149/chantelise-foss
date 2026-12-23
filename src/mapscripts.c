/* mapscripts.c — src/mapscripts.h. Every script: the stage clock (0x9b27398), where she stands and looks (her own place when she comes
 * back from the next map: 0x9dbe610), the hidden chest 0x446bd0, doors 0x4465a0, the light she came in by (effect 48) and the way out
 * (47, its point 0x9dbe5f4) unless the map is cleared (0x9dbe614). Names: leads. */
#include "mapscripts.h"
#include "gate.h"
#include "retail_data.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define CLOCK W(0x9b27398u)
#define PHASE W(0x9b27394u)
#define PRACTICE W(0x9b272b0u)                       /* Practice Mode */
#define BACK (W(0x9dbe610u) == 1)
#define CLEARED W(0x9dbe614u)
#define OBJECT(i) (0x9ce3728u + 668u * (i))          /* +0 x, +0x70 its turn, +0x88 kind, +0x264 open */
static uint32_t raw(float f) { uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static void at(float x, float y, float z) { F(0x9c48d90u) = x; F(0x9c48d94u) = y; F(0x9c48d98u) = z; }
static void at_z(float z) { F(0x9c48d98u) = z; }
static void look(float yaw, float cam) { F(0x9c48ee4u) = yaw; F(0x9e6dd7cu) = cam; F(0x9c48ee8u) = cam; }
static void zero(uint32_t a, int n) { for (; n > 0; n--, a += 4) W(a) = 0; }
static void hidden_at(uint32_t site, float x, float y, float z, float yaw)
{
    const float p[3] = { x, y, z }, half[3] = { 0.5f, 0.5f, 0.5f };
    gc3(site, 0x446bd0u, P(p), P(half), raw(yaw));
}
static uint32_t door(uint32_t site, float x, float y, float z, float w, float h, float d, uint32_t kind)
{
    const float p[3] = { x, y, z }, size[3] = { w, h, d };
    return gc4(site, 0x4465a0u, P(p), P(size), 0, kind);   /* object_place */
}
static void light(uint32_t site, float x, float y, float z, uint32_t kind, uint32_t n)
{
    const uint32_t a[7] = { 0, raw(x), raw(y), raw(z), kind, 0x3de147aeu, n };
    gcn(site, 0x443b50u, 7, a);
}
static void practice_light(uint32_t site, float x, float y, float z, uint32_t n) { if (PRACTICE != 0) light(site, x, y, z, 48, n); }
static void way_out(float x, float y, float z, float yaw) { F(0x9dbe5f4u) = x; F(0x9dbe5f8u) = y; F(0x9dbe5fcu) = z; F(0x9dbe60cu) = yaw; }
static int cleared(void)
{
    CLEARED = 0;
    if (PRACTICE != 0 || B(SLOT + 0x3ad4 + W(0x9c5b01cu + 6968u * W(0x9b272dcu))) == 0) return 0;
    CLEARED = 1;
    return 1;
}
static void gates_open(void)                         /* a pair of sliding doors, kinds 9 and 10, 13 apart from the middle */
{
    for (uint32_t i = 0; i != 100; i++) {
        const uint32_t o = OBJECT(i);
        if (W(o + 0x88) == 10) { W(o + 0x264) = 1; F(o) = -13.0f; }
        else if (W(o + 0x88) == 9) { W(o + 0x264) = 1; F(o) = 13.0f; }
    }
}
static int fresh(uint32_t flag) { return PRACTICE == 0 && B(SLOT + flag) == 0; }
static uint32_t spawn(uint32_t site, float x, float y, float z, uint32_t kind) { return gc4(site, 0x41de00u, raw(x), raw(y), raw(z), kind); }

/* FUN_00447db0 */
void map_kind_0(void)
{
    W(0x9dbe62cu) = 0; W(0x9dbe634u) = 0; W(0x9dbe630u) = 0; W(0x9dbe638u) = 0; W(0x9dbe684u) = 0;
    W(0x9dbe63cu) = door(0x447e11, -33.65f, 0.2f, -12.0f, 4.3f, 4.5f, 5.0f, 5);
    W(0x9dbe640u) = door(0x447e58, 45.0f, 0.4f, -5.75f, 4.5f, 4.8f, 5.0f, 6);
    hidden_at(0x447e95, 0.0f, 0.0f, -10.5f, 0.0f);
}
/* FUN_00449340 */
void map_kind_1(void)
{
    CLOCK = 0; W(0x9dbe638u) = 0;
    gc0(0x449376, 0x44b4a0u);
    at(4e+01f, -3.0f, -122.0f);
    hidden_at(0x4493d5, -163.0f, -4.2f, -8.7f, 0.0f);
    if (PRACTICE != 0 && W(0x9b2741cu) == 0) light(0x449409, 16.0f, -3.8f, -197.0f, 48, 0);
    if (cleared()) return;
    way_out(-6e+01f, -2.2f, 193.0f, 0.0f);
    light(0x44949b, -6e+01f, -2.2f, 197.0f, 47, 0);
}
/* FUN_00449a00 */
void map_kind_2(void)
{
    CLOCK = 0; W(0x9dbe638u) = 0; W(0x9dbe644u) = 0;
    if (BACK) { at(35.0f, 2.0f, 1.2e+02f); look(3.1415927f, 3.1415927f); }
    hidden_at(0x449ab8, 41.0f, 2.0f, 0.5f, 0.0f);
    practice_light(0x449add, 0.0f, 1.0f, -104.0f, 0);
    if (cleared()) return;
    way_out(35.0f, 2.2f, 1.3e+02f, 0.0f);
    light(0x449b68, 35.0f, 2.2f, 1.3e+02f, 47, 0);
}
/* FUN_00449e10 */
void map_kind_3(void)
{
    CLOCK = 0;
    if (BACK) { at(0.0f, -9.0f, 64.0f); look(3.1415927f, 3.1415927f); }
    W(0x9dbe63cu) = door(0x449ec0, 0.0f, 0.0f, 9e+01f, 4.3f, 4.5f, 5.0f, 9);
    W(0x9dbe640u) = door(0x449ed8, 0.0f, 0.0f, 9e+01f, 4.3f, 4.5f, 5.0f, 10);
    hidden_at(0x449f1e, 44.0f, 0.0f, 22.0f, 0.0f);
    practice_light(0x449f46, 6.5f, 0.0f, -142.0f, 0);
    if (cleared()) gates_open();
    else way_out(0.0f, 0.0f, 89.0f, 0.0f);
}
/* FUN_0044a2c0 */
void map_kind_4(void)
{
    CLOCK = 0;
    if (BACK) { at(0.0f, -6e+01f, 1.2e+02f); look(3.1415927f, 3.1415927f); }
    hidden_at(0x44a371, 0.0f, -48.0f, 47.5f, 3.1415927f);
    practice_light(0x44a396, 0.0f, 0.0f, -119.0f, 0);
    if (cleared()) return;
    way_out(0.0f, -60.8f, 124.0f, 0.0f);
    light(0x44a425, 0.0f, -60.8f, 124.0f, 47, 0);
}
/* FUN_0044a630 */
void map_kind_6(void)
{
    CLOCK = 0;
    if (BACK) { at(0.0f, 16.0f, 68.0f); look(3.1415927f, 3.1415927f); }
    hidden_at(0x44a6de, 36.0f, 0.0f, 0.0f, 0.0f);
    practice_light(0x44a703, 0.0f, 0.0f, -27.0f, 0);
    if (cleared()) return;
    way_out(0.0f, 17.1f, 79.0f, 0.0f);
    light(0x44a792, 0.0f, 17.1f, 79.0f, 47, 0);
}
/* FUN_0044a9a0 */
void map_kind_7(void)
{
    CLOCK = 0;
    if (BACK) { at(-25.0f, 0.0f, 105.0f); look(3.1415927f, 3.1415927f); }
    hidden_at(0x44aa4e, -17.0f, 0.0f, 73.0f, 0.0f);
    practice_light(0x44aa79, 57.0f, 9.5f, -79.0f, 0);
    if (cleared()) return;
    way_out(-26.0f, 0.0f, 117.0f, 0.0f);
    light(0x44ab08, -26.0f, 0.0f, 117.0f, 47, 0);
}
/* FUN_004474d0 */
void map_kind_8(void)
{
    const int first = fresh(0x37c0);
    F(0x9c48d90u) = 0.0f; F(0x9c48d94u) = 0.0f;
    PHASE = 0; CLOCK = 0; W(0x9dbe684u) = 0;
    at_z(first ? -85.0f : -15.6f);
    if (first) {
        spawn(0x447564, 0.0f, 0.0f, 0.0f, 7); spawn(0x447564, 0.0f, 0.0f, 0.0f, 8);
        W(0x9dbe618u) = 2;
    } else { W(0x9dbe618u) = 0; CLOCK = 930; }
    hidden_at(0x4475c6, 41.0f, 0.0f, -47.0f, 0.0f);
    practice_light(0x4475e7, 0.0f, 0.0f, -87.0f, 0);
}
/* FUN_0044eb60 */
void map_kind_10(void)
{
    zero(0x9dbe6bcu, 5);
    CLOCK = 0; W(0x9dbe714u) = 0;
    if (BACK) { at(-9.0f, 21.2f, 96.0f); look(2.8274333f, -2.8274333f); }
    else at(9.0f, 0.0f, -79.0f);
    hidden_at(0x44ec58, -38.0f, 22.0f, 71.7f, 0.0f);
    if (cleared()) return;
    way_out(-9.0f, 21.2f, 1e+02f, 0.0f);
    light(0x44eced, -9.0f, 21.0f, 1e+02f, 47, 0x3b0);
    practice_light(0x44ed15, 1e+01f, 0.0f, -93.0f, 0);
}
/* FUN_0044f020 */
void map_kind_11(void)
{
    CLOCK = 0;
    if (BACK) { at(-139.0f, 117.0f, 244.0f); look(5.340708f, -5.340708f); }
    else at_z(-6.0f);
    hidden_at(0x44f0da, -85.6f, 19.71f, 103.8f, 0.0f);
    if (!cleared()) {
        way_out(-139.0f, 117.0f, 241.0f, 0.0f);
        light(0x44f16c, -139.0f, 117.0f, 241.0f, 47, 0x1a0);
    }
    practice_light(0x44f198, 2.3f, -3.6f, -18.0f, 0);
}
/* FUN_0044f460 */
void map_kind_12(void)
{
    CLOCK = 0;
    const uint32_t was = BACK ? 10 : 0;
    if (BACK) { at(-6.0f, -14.0f, 103.0f); look(3.1415927f, -3.1415927f); }
    for (uint32_t i = 0; i != 9; i++) W(0x9dbe698u + 4 * i) = was;
    W(0x9dbe6bcu) = 0;
    hidden_at(0x44f533, 7.5f, 0.0f, -91.0f, 0.0f);
    if (cleared()) return;
    way_out(-6.0f, -14.0f, 105.0f, 0.0f);
    light(0x44f5c6, -6.0f, -14.0f, 108.0f, 47, 0);
    practice_light(0x44f5ee, 0.2f, 0.0f, -114.0f, 0);
}
/* FUN_0044f9c0 */
void map_kind_13(void)
{
    CLOCK = 0; W(0x9dbe720u) = 0;
    if (BACK) { at(0.0f, 32.3f, 1.2e+02f); look(3.1415927f, 3.1415927f); }
    else at(0.0f, 0.0f, -88.0f);
    W(0x9dbe718u) = door(0x44fa90, 0.0f, 32.3f, 129.0f, 4.3f, 4.5f, 5.0f, 9);
    W(0x9dbe71cu) = door(0x44faa8, 0.0f, 32.3f, 129.0f, 4.3f, 4.5f, 5.0f, 10);
    hidden_at(0x44faee, 44.0f, 0.0f, 22.0f, 0.0f);
    practice_light(0x44fb13, 0.0f, 0.0f, -102.0f, 0);
    if (cleared()) gates_open();
    else way_out(0.0f, 32.0f, 1.4e+02f, 0.0f);
}
/* FUN_00450020 */
void map_kind_14(void)
{
    CLOCK = 0;
    if (BACK) { at(-1e+01f, 9.3f, 243.0f); look(3.1415927f, -3.1415927f); }
    hidden_at(0x4500cf, 37.0f, -5.0f, 29.0f, 0.0f);
    zero(0x9dbe6bcu, 10);
    if (cleared()) return;
    way_out(-1e+01f, 9.0f, 2.5e+02f, 0.0f);
    light(0x45016b, -1e+01f, 9.0f, 2.5e+02f, 47, 0);
    practice_light(0x450190, 0.0f, 0.0f, -17.0f, 0);
}
/* FUN_0044df40 */
void map_kind_15(void)
{
    const int first = fresh(0x37c6);
    F(0x9b27378u) = 2.0f; CLOCK = 0; W(0x9dbe68cu) = 0; W(0x9dbe684u) = 0; F(0x9b27380u) = 1.0f;
    zero(0x9dbe6bcu, 10);
    if (first) { at(0.0f, 0.6f, -5e+01f); W(0x9dbe694u) = 1; }
    else { at(0.0f, 0.6f, 16.5f); CLOCK = 380; look(3.1415927f, 3.1415927f); W(0x9dbe694u) = 0; }
    hidden_at(0x44e056, 2e+01f, 0.0f, 0.0f, 0.0f);
}
/* FUN_00450460 */
void map_kind_18(void)
{
    CLOCK = 0; W(0x9dbe714u) = 0;
    if (BACK) { at(5e+01f, 0.0f, 308.0f); look(3.1415927f, -3.1415927f); }
    else at_z(-97.0f);
    hidden_at(0x450524, 59.0f, -0.17f, 247.4f, 0.0f);
    if (!cleared()) {
        way_out(5e+01f, 0.0f, 312.0f, 0.0f);
        light(0x4505b0, 5e+01f, 0.0f, 312.0f, 47, 0);
    }
    practice_light(0x4505d9, 59.0f, 0.0f, -1.1e+02f, 0);
}
/* FUN_00450870 */
void map_kind_19(void)
{
    CLOCK = 0;
    if (BACK) { at(0.0f, 3.0f, 1.4e+02f); look(3.1415927f, -3.1415927f); }
    else at_z(-239.0f);
    hidden_at(0x450930, 0.0f, 3.1f, 49.0f, 0.0f);
    W(0x9dbe718u) = door(0x450973, 0.0f, 3.2f, 143.572f, 5.15f, 5.15f, 5.1f, 11);
    zero(0x9dbe6bcu, 10);
    if (cleared()) {
        for (uint32_t i = 0; i != 100; i++) {
            const uint32_t o = OBJECT(i);
            if (W(o + 0x88) == 11) { W(o + 0x264) = 1; F(o + 0x70) = -1.1327188f; W(0x9b27418u) = 1; }
        }
        return;
    }
    way_out(0.0f, 10.2f, 124.0f, 0.0f);
    practice_light(0x450a40, -3.6f, 0.0f, -253.0f, 0);
}
/* FUN_00450d20 */
void map_kind_20(void)
{
    CLOCK = 0;
    if (BACK) at(-13.0f, 150.8f, -1.8f);
    else at(-35.3f, -1.09f, 22.96f);
    look(0.62831855f, -0.62831855f);
    hidden_at(0x450dee, 15.0f, -1.0f, 1.8f, 0.0f);
    if (!cleared()) {
        way_out(-18.0f, 1.5e+02f, -8.0f, 3.1415927f);
        light(0x450e80, -16.0f, 1.5e+02f, -6.0f, 47, 0x240);
    }
    practice_light(0x450eaf, -46.0f, -1.0f, 18.0f, 0xa9);
}
/* FUN_00451160 */
void map_kind_21(void)
{
    CLOCK = 0;
    if (BACK) { at(-64.0f, 0.5f, 2e+02f); look(3.1415927f, 3.1415927f); }
    else F(0x9c48d90u) = 58.0f;
    hidden_at(0x45121b, -49.0f, 2.7f, 151.0f, 0.0f);
    zero(0x9dbe6bcu, 10);
    if (cleared()) return;
    way_out(-61.0f, 5.27f, 203.0f, 0.0f);
    light(0x4512b7, -64.0f, 0.27f, 203.0f, 47, 0);
    practice_light(0x4512df, 58.0f, 0.0f, -1.1e+02f, 0);
}
/* FUN_00451780 */
void map_kind_22(void)
{
    CLOCK = 0;
    if (BACK) { at(0.0f, 0.3f, 46.0f); look(3.1415927f, -3.1415927f); }
    else at_z(-55.0f);
    hidden_at(0x45183f, -15.0f, 0.0f, 12.0f, 0.0f);
    W(0x9dbe6bcu) = 0;
    const uint32_t d = door(0x45188c, 0.0f, 4.08f, 64.0f, 6.5f, 6.5f, 6.5f, 15);
    W(0x9dbe718u) = d;
    if (cleared()) {
        if (W(OBJECT(d) + 0x264) == 0) { W(OBJECT(d) + 0x264) = 1; F(OBJECT(d)) = -1e+01f; W(0x9b27418u) = 1; }
    } else way_out(0.0f, 8.0f, 7e+01f, 0.0f);
    practice_light(0x451958, 0.0f, 0.0f, -7e+01f, 0);
}
/* FUN_0044e700 */
void map_kind_23(void)
{
    zero(0x9dbe6bcu, 7);
    PHASE = 0; CLOCK = 0; W(0x9dbe68cu) = 0; W(0x9dbe684u) = 0; F(0x9b27378u) = 2.0f; F(0x9b27380u) = 1.0f;
    at(0.0f, 0.6f, PRACTICE != 0 ? -20.5f : -2e+01f);
    hidden_at(0x44e7a9, 2e+01f, -2.3f, -18.4f, 0.0f);
}
/* FUN_00453f10 */
void map_kind_33(void)
{
    PHASE = ~0u; PRACTICE = 0; CLOCK = 0;
    F(0x9b27380u) = 8.5f; F(0x9b27378u) = 3.0f; F(0x9b2737cu) = -0.5f;
}
/* FUN_004566d0 */
void map_kind_39(void)
{
    W(0x9b27358u) = 2; W(0x9b27350u) = 1; PHASE = 0; CLOCK = 0; W(0x9dbe76cu) = 0;
    zero(0x9dbe6bcu, 3);
    const uint32_t boss = spawn(0x456717, 0.0f, 0.0f, -5.0f, 69);
    W(boss + 0xa18) = 10;
    spawn(0x45672f, 0.0f, 0.0f, -5.0f, 72);
    spawn(0x456745, 1e+01f, 4.0f, -5.0f, 70);
    spawn(0x45675b, -1e+01f, 4.0f, -5.0f, 71);
    if (PRACTICE != 0) { W(0x9b27350u) = 0; PHASE = 3; CLOCK = 0; W(0x9b27358u) = 1; }
    hidden_at(0x4567c7, 8.5f, -1.333f, -75.0f, 0.0f);
}

/* ---- batch 30: the kinds 26 .. 40 ---- */
/* FUN_00452150 */
void map_kind_26(void)
{
    CLOCK = 0; W(0x9dbe714u) = 0;
    if (BACK) { at(-7e+01f, 0.0f, 8e+01f); look(1.5707964f, -1.5707964f); }
    hidden_at(0x452208, 41.0f, 0.0f, 88.0f, 0.0f);
    if (!cleared()) {
        way_out(-75.0f, 0.0f, 8e+01f, -1.5707964f);
        light(0x452297, -75.0f, 0.0f, 8e+01f, 47, 0x100);
    }
    practice_light(0x4522bd, 0.0f, 0.0f, -78.0f, 0);
}
/* FUN_004525b0 */
void map_kind_27(void)
{
    CLOCK = 0;
    if (BACK) { at(0.0f, 27.5f, 111.0f); look(3.1415927f, -3.1415927f); }
    else at(0.0f, 2.4f, -107.0f);
    hidden_at(0x452674, -39.0f, 0.23f, -46.5f, 0.0f);
    if (!cleared()) {
        way_out(0.0f, 27.5f, 118.0f, 0.0f);
        light(0x452700, 0.0f, 27.5f, 118.0f, 47, 0);
    }
    practice_light(0x452729, 0.0f, 2.5f, -119.0f, 0);
}
/* FUN_00452980 */
void map_kind_28(void)
{
    CLOCK = 0;
    if (BACK) { at(0.0f, 28.0f, 105.0f); look(3.1415927f, -3.1415927f); }
    W(0x9dbe6bcu) = 0;
    hidden_at(0x452a3d, 5.0f, 29.0f, 84.0f, 0.0f);
    const uint32_t d = door(0x452a80, 0.0f, 132.0f, 161.0f, 4.3f, 4.5f, 4.5f, 13);
    W(0x9dbe71cu) = d;
    if (cleared()) { W(OBJECT(d) + 0x264) = 1; W(0x9dbe718u) = ~0u; }
    else {
        W(0x9b27418u) = 1;
        W(0x9dbe718u) = door(0x452b94, 0.0f, 3e+01f, 122.0f, 4.0f, 4.0f, 4.0f, 12);
    }
    if (CLEARED == 0) way_out(0.0f, 79.0f, -9e+01f, 0.0f);
    practice_light(0x452b44, 0.0f, 29.0f, -174.0f, 0);
}
/* FUN_00452e60 */
void map_kind_29(void)
{
    static const float P6[6][3] = {
        { 1.412f, 0.307f, -1.391f }, { -66.28f, -26.7f, -1.391f }, { -52.847f, -31.226f, -95.737f },
        { -2.032f, -19.961f, -125.224f }, { 1.412f, -21.669f, -1.391f }, { 68.664f, -22.412f, 27.927f } };
    CLOCK = 0;
    if (BACK) { at(66.5f, 83.5f, -9.0f); look(1.5707964f, 1.5707964f); }
    else at(-47.0f, 35.0f, -115.0f);
    for (int i = 0; i != 6; i++) {
        const float s = i == 0 ? 3.0f : 5.0f;
        door(0x453056, P6[i][0], P6[i][1], P6[i][2], s, s, s, 20);
    }
    hidden_at(0x4530a6, 11.7f, 25.3f, 27.8f, 0.0f);
    if (cleared()) return;
    way_out(74.0f, 83.6f, -8.0f, 1.5707964f);
    light(0x45313f, 74.0f, 83.6f, -8.0f, 47, 0x100);
    practice_light(0x45316a, -46.0f, 34.0f, -127.0f, 0);
}
/* FUN_00453350 */
void map_kind_30(void)
{
    CLOCK = 0;
    if (BACK) { at(0.0f, 0.3f, 46.0f); look(3.1415927f, -3.1415927f); }
    else at(0.0f, 0.0f, -2.2e+02f);
    hidden_at(0x453414, -62.0f, 88.0f, 2.4e+02f, 0.0f);
    if (!cleared()) {
        way_out(-63.0f, 88.0f, 289.0f, 0.0f);
        light(0x4534a3, -63.0f, 88.0f, 289.0f, 47, 0);
    }
    practice_light(0x4534c9, 0.0f, 0.0f, -232.0f, 0);
}
/* FUN_00453710 */
void map_kind_31(void)
{
    const int first = fresh(0x37d3);
    CLOCK = 0; PHASE = 0; F(0x9b27378u) = 3.0f; F(0x9b27380u) = -1.0f;
    W(0x52a0a8u) = 120; W(0x9dbe72cu) = 0; W(0x9dbe730u) = 0; W(0x9dbe684u) = 0;
    if (first) { W(0x9dbe72cu) = 2; at(-69.2f, -20.5f, -8.4f); look(0.0f, 0.0f); }
    else { at(0.0f, 0.6f, 20.5f); look(3.1415927f, -3.1415927f); }
    hidden_at(0x45382d, -23.0f, 0.0f, 28.6f, 0.0f);
}
/* FUN_004542d0 */
void map_kind_34(void)
{
    PHASE = 0; CLOCK = 0; W(0x9dbe75cu) = 0;
    zero(0x9dbe6bcu, 10);
    if (BACK) { at(11.5f, -3.2f, 67.0f); look(3.1415927f, -3.1415927f); }
    else at(0.0f, -15.0f, -398.0f);
    hidden_at(0x4543bb, -9.5f, -2.48f, -213.0f, 0.0f);
    W(0x9b27418u) = 1;
    F(0x9b27384u) = (float)((long double)F(0x9b27384u) - 0.05f);
    if (cleared()) { W(0x9b27418u) = 0; F(0x9b27384u) = 0.0f; return; }
    way_out(5.0f, 3e+01f, 0.0f, 0.0f);
    practice_light(0x454470, 4.2f, -18.6f, -424.0f, 0);
}
/* FUN_004547f0 */
void map_kind_35(void)
{
    CLOCK = 0;
    if (BACK) { at(0.0f, -8.7f, 158.0f); look(3.1415927f, -3.1415927f); }
    else at(0.0f, 0.0f, -115.0f);
    hidden_at(0x4548b4, -9.9f, -22.3f, 24.0f, 0.0f);
    W(0x9dbe6bcu) = 0;
    if (!cleared()) {
        way_out(0.0f, -8.7f, 162.0f, 0.0f);
        light(0x45494a, 0.0f, -8.7f, 163.0f, 47, 0);
    }
    practice_light(0x454973, 0.0f, -0.16f, -134.0f, 0);
}
/* FUN_00454ba0 */
void map_kind_36(void)
{
    CLOCK = 0; PHASE = 0;
    if (BACK) { at(0.0f, 28.0f, 105.0f); look(3.1415927f, -3.1415927f); }
    else at(0.0f, -9.0f, -123.0f);
    W(0x9dbe760u) = door(0x454c6b, 0.0f, 0.0f, 9e+01f, 4.8f, 4.5f, 4.6f, 18);
    W(0x9dbe764u) = door(0x454c82, 0.0f, 0.0f, 9e+01f, 4.8f, 4.5f, 4.6f, 19);
    hidden_at(0x454cc7, 25.0f, 0.0f, -1.53f, 0.0f);
    W(0x9dbe6bcu) = 0; W(0x9dbe6c0u) = 0;
    if (cleared()) { W(OBJECT(W(0x9dbe760u)) + 0x264) = 1; W(OBJECT(W(0x9dbe764u)) + 0x264) = 1; }
    else way_out(0.0f, 1e+01f, 9e+01f, 0.0f);
    practice_light(0x454d94, 0.0f, -14.8f, -135.0f, 0);
}
/* FUN_00455540 */
void map_kind_37(void)
{
    zero(0x9dbe744u, 4);
    PHASE = 0; CLOCK = 0; W(0x9dbe768u) = 0;
    if (BACK) { at(-64.0f, 0.5f, 2e+02f); look(3.1415927f, 3.1415927f); }
    else at_z(-115.0f);
    zero(0x9dbe6bcu, 3);
    hidden_at(0x455630, 26.0f, 0.0f, -18.0f, 0.0f);
    if (!cleared()) way_out(71.0f, 83.6f, -8.0f, 0.0f);
}
/* FUN_00455d40 */
void map_kind_38(void)
{
    PHASE = 0; CLOCK = 0; F(0x9b27378u) = 2.0f; F(0x9b27380u) = 1.0f;
    if (PRACTICE != 0) { PHASE = 5; W(0x9b27350u) = 1; }
    if (BACK) { at(0.0f, 0.3f, 46.0f); look(3.1415927f, -3.1415927f); }
    else at_z(-52.0f);
    hidden_at(0x455e35, 37.0f, -5.0f, 29.0f, 0.0f);
    W(0x9dbe760u) = door(0x455e78, 0.0f, 0.0f, 0.0f, 5.0f, 5.0f, 5.0f, 16);
    W(0x9dbe764u) = door(0x455e90, 0.0f, 0.0f, 0.0f, 5.0f, 5.0f, 5.0f, 17);
    W(spawn(0x455ea2, 0.0f, 0.0f, 0.0f, 62) + 0xa18) = 10;
    W(spawn(0x455ebd, 1e+01f, 0.0f, 0.0f, 63) + 0xa18) = 10;
    W(spawn(0x455ed6, -1e+01f, 0.0f, 0.0f, 64) + 0xa18) = 10;
    W(spawn(0x455ee9, 0.0f, 0.0f, 0.0f, 65) + 0xa18) = 10;
    if (!cleared()) way_out(0.0f, 0.0f, 5e+01f, 0.0f);
}
/* FUN_00457940 */
void map_kind_40(void)
{
    CLOCK = 0;
    at(112.0f, 0.0f, -5.0f); look(3.1415927f, -3.1415927f);
}

/* ---- batch 31: the kinds left, the hidden chest, kind 1's counters ---- */
/* FUN_00446bd0 */
uint32_t hidden_place(uint32_t at3, uint32_t half3, uint32_t yaw)
{
    const uint32_t o = gc4(0x446be1, 0x4465a0u, at3, half3, yaw, 8);
    W(0x9dbe608u) = o;
    W(OBJECT(o) + 0x264) = 3;
    return o;
}
/* FUN_0044b4a0 */
void map_kind_1_reset(void)
{
    const uint32_t step = PRACTICE != 0 ? W(0x9b272c4u) : 0;
    W(0x9b272a8u) = step;
    W(0x9dbe64cu) = step != 0 ? 8 : 0; W(0x9dbe650u) = step != 0 ? 23 : 0;
    zero(0x9dbe654u, 9);                             /* .. 0x9dbe674 */
    W(0x9b272a4u) = 0;
}
/* FUN_0044ad00 */
void map_kind_9(void)
{
    W(0x9dbe648u) = 0;
    hidden_at(0x44ad49, -41.0f, 0.0f, -47.0f, 0.0f);
    practice_light(0x44ad6e, 0.0f, 0.0f, -85.0f, 0);
}
/* FUN_0044afc0 */
void map_kind_16(void)
{
    W(0x9dbe648u) = 0; W(0x9dbe6bcu) = 0;
    hidden_at(0x44b00a, -2e+01f, -1.3f, 24.0f, 0.0f);
}
/* FUN_00451c50 */
void map_kind_24(void)
{
    CLOCK = 0; W(0x9dbe714u) = 0; W(0x9dbe728u) = 0;
    look(3.1415927f, -3.1415927f);
    hidden_at(0x451ce0, 1e+02f, -23.16f, -303.0f, 0.0f);
    W(0x9dbe6bcu) = 0;
    if (cleared()) return;
    way_out(114.0f, -23.0f, -304.0f, 1.5707964f);
    light(0x451d75, 114.0f, -23.0f, -304.0f, 47, 0x100);
}
/* FUN_0044b0f0 */
void map_kind_32(void)
{
    hidden_at(0x44b130, -75.0f, -48.14f, 4.0f, 0.0f);
    zero(0x9dbe6bcu, 20);
}
/* FUN_0044b2b0 */
void map_kind_41(void)
{
    at(0.0f, 0.0f, -55.0f); look(0.0f, 0.0f);
    hidden_at(0x44b32c, 14.0f, 0.0f, -41.0f, 0.0f);
    zero(0x9dbe6bcu, 20);
}
/* FUN_0044bf60 */
void map_kind_42(void)
{
    int all = 1;                                     /* every map of the list 0x529e28 done: so is this one */
    for (uint32_t p = 0x529e28u; p != 0x529eb4u; p += 4) if (B(SLOT + 0x3738 + W(p)) != 2) all = 0;
    if (all) B(SLOT + 0x37bb) = 1;
    W(0x9dbe678u) = 0; W(0x9dbe680u) = 0; W(0x9dbe67cu) = 0; W(0x9dbe684u) = 0;
    if (B(SLOT + 0x37bb) != 0) { CLEARED = 1; return; }
    CLEARED = 0;
    light(0x44bfe6, -4e+01f, 0.0f, 38.0f, 47, 0);
}
/* FUN_0044c5d0 */
void map_kind_43(void)
{
    CLOCK = 0; W(0x9dbe678u) = 0;
    if (BACK) { at(-3e+01f, 0.2f, 146.0f); look(3.1415927f, 3.1415927f); }
    hidden_at(0x44c688, 37.0f, -5.0f, 29.0f, 0.0f);
    practice_light(0x44c6b0, 0.0f, 33.0f, -112.0f, 0);
    if (cleared()) return;
    way_out(-3e+01f, 0.2f, 151.0f, 0.0f);
    light(0x44c73f, -3e+01f, 0.0f, 151.0f, 47, 0);
}
/* FUN_0044c9f0 */
void map_kind_44(void)
{
    CLOCK = 0; W(0x9dbe688u) = 0;
    if (BACK) { at(1e+01f, 3.0f, 95.0f); look(3.1415927f, 3.1415927f); }
    hidden_at(0x44caa8, 39.0f, -5.3f, 32.0f, 0.0f);
    practice_light(0x44cad0, 0.0f, -1.5f, -114.0f, 0);
    if (cleared()) return;
    way_out(1e+01f, 3.1f, 109.0f, 0.0f);
    light(0x44cb62, 1e+01f, 3.1f, 109.0f, 47, 0);
}
/* FUN_0044cd60 */
void map_kind_45(void)
{
    CLOCK = 0;
    if (BACK) { at(-5.6f, 0.0f, -1.1f); look(3.1415927f, 3.1415927f); }
    else at(-1.0f, 0.0f, -63.0f);
    hidden_at(0x44ce2e, 36.0f, 0.0f, 0.0f, 0.0f);
    practice_light(0x44ce53, 0.0f, 0.0f, -68.0f, 0);
    cleared();
}
/* FUN_0044d100 */
void map_kind_46(void)
{
    CLOCK = 0;
    if (BACK) look(3.1415927f, 3.1415927f);
    at(3e+01f, 8e+01f, 35.0f);
    hidden_at(0x44d1ae, 35.7f, 43.7f, 17.5f, 0.0f);
    practice_light(0x44d1d6, 0.0f, 17.0f, -92.0f, 0);
    if (cleared()) return;
    way_out(-44.0f, -9.6f, 258.0f, 0.0f);
    light(0x44d268, -44.0f, -9.6f, 258.0f, 47, 0);
}
/* FUN_0044d450 */
void map_kind_47(void)
{
    PHASE = 0; CLOCK = 0; W(0x9dbe68cu) = 0; W(0x9dbe690u) = 0; W(0x9dbe684u) = 0;
    F(0x9b27378u) = 2.0f; F(0x9b27380u) = 1.0f;
    if (fresh(0x37fe)) at(0.0f, 0.6f, -9e+01f);
    else { at(0.0f, 0.6f, -20.5f); CLOCK = 230; }
    hidden_at(0x44d52f, 2e+01f, 0.0f, 0.0f, 0.0f);
}
