/* mapscripts.c — src/mapscripts.h. Every script: the stage clock (0x9b27398), where she stands and looks (her own place when she comes
 * back from the next map: 0x9dbe610), the saving place 0x446bd0, doors 0x4465a0, the light she came in by (effect 48) and the way out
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
#define AGAIN W(0x9b272b0u)                          /* entered by the menu / a warp, not on foot (lead) */
#define BACK (W(0x9dbe610u) == 1)
#define CLEARED W(0x9dbe614u)
#define OBJECT(i) (0x9ce3728u + 668u * (i))          /* +0 x, +0x70 its turn, +0x88 kind, +0x264 open */
static uint32_t raw(float f) { uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static void at(float x, float y, float z) { F(0x9c48d90u) = x; F(0x9c48d94u) = y; F(0x9c48d98u) = z; }
static void at_z(float z) { F(0x9c48d98u) = z; }
static void look(float yaw, float cam) { F(0x9c48ee4u) = yaw; F(0x9e6dd7cu) = cam; F(0x9c48ee8u) = cam; }
static void zero(uint32_t a, int n) { for (; n > 0; n--, a += 4) W(a) = 0; }
static void saver(uint32_t site, float x, float y, float z, float yaw)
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
static void came_in(uint32_t site, float x, float y, float z, uint32_t n) { if (AGAIN != 0) light(site, x, y, z, 48, n); }
static void way_out(float x, float y, float z, float yaw) { F(0x9dbe5f4u) = x; F(0x9dbe5f8u) = y; F(0x9dbe5fcu) = z; F(0x9dbe60cu) = yaw; }
static int cleared(void)
{
    CLEARED = 0;
    if (AGAIN != 0 || B(SLOT + 0x3ad4 + W(0x9c5b01cu + 6968u * W(0x9b272dcu))) == 0) return 0;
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
static int fresh(uint32_t flag) { return AGAIN == 0 && B(SLOT + flag) == 0; }
static uint32_t spawn(uint32_t site, float x, float y, float z, uint32_t kind) { return gc4(site, 0x41de00u, raw(x), raw(y), raw(z), kind); }

/* FUN_00447db0 */
void map_kind_0(void)
{
    W(0x9dbe62cu) = 0; W(0x9dbe634u) = 0; W(0x9dbe630u) = 0; W(0x9dbe638u) = 0; W(0x9dbe684u) = 0;
    W(0x9dbe63cu) = door(0x447e11, -33.65f, 0.2f, -12.0f, 4.3f, 4.5f, 5.0f, 5);
    W(0x9dbe640u) = door(0x447e58, 45.0f, 0.4f, -5.75f, 4.5f, 4.8f, 5.0f, 6);
    saver(0x447e95, 0.0f, 0.0f, -10.5f, 0.0f);
}
/* FUN_00449340 */
void map_kind_1(void)
{
    CLOCK = 0; W(0x9dbe638u) = 0;
    gc0(0x449376, 0x44b4a0u);
    at(4e+01f, -3.0f, -122.0f);
    saver(0x4493d5, -163.0f, -4.2f, -8.7f, 0.0f);
    if (AGAIN != 0 && W(0x9b2741cu) == 0) light(0x449409, 16.0f, -3.8f, -197.0f, 48, 0);
    if (cleared()) return;
    way_out(-6e+01f, -2.2f, 193.0f, 0.0f);
    light(0x44949b, -6e+01f, -2.2f, 197.0f, 47, 0);
}
/* FUN_00449a00 */
void map_kind_2(void)
{
    CLOCK = 0; W(0x9dbe638u) = 0; W(0x9dbe644u) = 0;
    if (BACK) { at(35.0f, 2.0f, 1.2e+02f); look(3.1415927f, 3.1415927f); }
    saver(0x449ab8, 41.0f, 2.0f, 0.5f, 0.0f);
    came_in(0x449add, 0.0f, 1.0f, -104.0f, 0);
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
    saver(0x449f1e, 44.0f, 0.0f, 22.0f, 0.0f);
    came_in(0x449f46, 6.5f, 0.0f, -142.0f, 0);
    if (cleared()) gates_open();
    else way_out(0.0f, 0.0f, 89.0f, 0.0f);
}
/* FUN_0044a2c0 */
void map_kind_4(void)
{
    CLOCK = 0;
    if (BACK) { at(0.0f, -6e+01f, 1.2e+02f); look(3.1415927f, 3.1415927f); }
    saver(0x44a371, 0.0f, -48.0f, 47.5f, 3.1415927f);
    came_in(0x44a396, 0.0f, 0.0f, -119.0f, 0);
    if (cleared()) return;
    way_out(0.0f, -60.8f, 124.0f, 0.0f);
    light(0x44a425, 0.0f, -60.8f, 124.0f, 47, 0);
}
/* FUN_0044a630 */
void map_kind_6(void)
{
    CLOCK = 0;
    if (BACK) { at(0.0f, 16.0f, 68.0f); look(3.1415927f, 3.1415927f); }
    saver(0x44a6de, 36.0f, 0.0f, 0.0f, 0.0f);
    came_in(0x44a703, 0.0f, 0.0f, -27.0f, 0);
    if (cleared()) return;
    way_out(0.0f, 17.1f, 79.0f, 0.0f);
    light(0x44a792, 0.0f, 17.1f, 79.0f, 47, 0);
}
/* FUN_0044a9a0 */
void map_kind_7(void)
{
    CLOCK = 0;
    if (BACK) { at(-25.0f, 0.0f, 105.0f); look(3.1415927f, 3.1415927f); }
    saver(0x44aa4e, -17.0f, 0.0f, 73.0f, 0.0f);
    came_in(0x44aa79, 57.0f, 9.5f, -79.0f, 0);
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
    saver(0x4475c6, 41.0f, 0.0f, -47.0f, 0.0f);
    came_in(0x4475e7, 0.0f, 0.0f, -87.0f, 0);
}
/* FUN_0044eb60 */
void map_kind_10(void)
{
    zero(0x9dbe6bcu, 5);
    CLOCK = 0; W(0x9dbe714u) = 0;
    if (BACK) { at(-9.0f, 21.2f, 96.0f); look(2.8274333f, -2.8274333f); }
    else at(9.0f, 0.0f, -79.0f);
    saver(0x44ec58, -38.0f, 22.0f, 71.7f, 0.0f);
    if (cleared()) return;
    way_out(-9.0f, 21.2f, 1e+02f, 0.0f);
    light(0x44eced, -9.0f, 21.0f, 1e+02f, 47, 0x3b0);
    came_in(0x44ed15, 1e+01f, 0.0f, -93.0f, 0);
}
/* FUN_0044f020 */
void map_kind_11(void)
{
    CLOCK = 0;
    if (BACK) { at(-139.0f, 117.0f, 244.0f); look(5.340708f, -5.340708f); }
    else at_z(-6.0f);
    saver(0x44f0da, -85.6f, 19.71f, 103.8f, 0.0f);
    if (!cleared()) {
        way_out(-139.0f, 117.0f, 241.0f, 0.0f);
        light(0x44f16c, -139.0f, 117.0f, 241.0f, 47, 0x1a0);
    }
    came_in(0x44f198, 2.3f, -3.6f, -18.0f, 0);
}
/* FUN_0044f460 */
void map_kind_12(void)
{
    CLOCK = 0;
    const uint32_t was = BACK ? 10 : 0;
    if (BACK) { at(-6.0f, -14.0f, 103.0f); look(3.1415927f, -3.1415927f); }
    for (uint32_t i = 0; i != 9; i++) W(0x9dbe698u + 4 * i) = was;
    W(0x9dbe6bcu) = 0;
    saver(0x44f533, 7.5f, 0.0f, -91.0f, 0.0f);
    if (cleared()) return;
    way_out(-6.0f, -14.0f, 105.0f, 0.0f);
    light(0x44f5c6, -6.0f, -14.0f, 108.0f, 47, 0);
    came_in(0x44f5ee, 0.2f, 0.0f, -114.0f, 0);
}
/* FUN_0044f9c0 */
void map_kind_13(void)
{
    CLOCK = 0; W(0x9dbe720u) = 0;
    if (BACK) { at(0.0f, 32.3f, 1.2e+02f); look(3.1415927f, 3.1415927f); }
    else at(0.0f, 0.0f, -88.0f);
    W(0x9dbe718u) = door(0x44fa90, 0.0f, 32.3f, 129.0f, 4.3f, 4.5f, 5.0f, 9);
    W(0x9dbe71cu) = door(0x44faa8, 0.0f, 32.3f, 129.0f, 4.3f, 4.5f, 5.0f, 10);
    saver(0x44faee, 44.0f, 0.0f, 22.0f, 0.0f);
    came_in(0x44fb13, 0.0f, 0.0f, -102.0f, 0);
    if (cleared()) gates_open();
    else way_out(0.0f, 32.0f, 1.4e+02f, 0.0f);
}
/* FUN_00450020 */
void map_kind_14(void)
{
    CLOCK = 0;
    if (BACK) { at(-1e+01f, 9.3f, 243.0f); look(3.1415927f, -3.1415927f); }
    saver(0x4500cf, 37.0f, -5.0f, 29.0f, 0.0f);
    zero(0x9dbe6bcu, 10);
    if (cleared()) return;
    way_out(-1e+01f, 9.0f, 2.5e+02f, 0.0f);
    light(0x45016b, -1e+01f, 9.0f, 2.5e+02f, 47, 0);
    came_in(0x450190, 0.0f, 0.0f, -17.0f, 0);
}
/* FUN_0044df40 */
void map_kind_15(void)
{
    const int first = fresh(0x37c6);
    F(0x9b27378u) = 2.0f; CLOCK = 0; W(0x9dbe68cu) = 0; W(0x9dbe684u) = 0; F(0x9b27380u) = 1.0f;
    zero(0x9dbe6bcu, 10);
    if (first) { at(0.0f, 0.6f, -5e+01f); W(0x9dbe694u) = 1; }
    else { at(0.0f, 0.6f, 16.5f); CLOCK = 380; look(3.1415927f, 3.1415927f); W(0x9dbe694u) = 0; }
    saver(0x44e056, 2e+01f, 0.0f, 0.0f, 0.0f);
}
/* FUN_00450460 */
void map_kind_18(void)
{
    CLOCK = 0; W(0x9dbe714u) = 0;
    if (BACK) { at(5e+01f, 0.0f, 308.0f); look(3.1415927f, -3.1415927f); }
    else at_z(-97.0f);
    saver(0x450524, 59.0f, -0.17f, 247.4f, 0.0f);
    if (!cleared()) {
        way_out(5e+01f, 0.0f, 312.0f, 0.0f);
        light(0x4505b0, 5e+01f, 0.0f, 312.0f, 47, 0);
    }
    came_in(0x4505d9, 59.0f, 0.0f, -1.1e+02f, 0);
}
/* FUN_00450870 */
void map_kind_19(void)
{
    CLOCK = 0;
    if (BACK) { at(0.0f, 3.0f, 1.4e+02f); look(3.1415927f, -3.1415927f); }
    else at_z(-239.0f);
    saver(0x450930, 0.0f, 3.1f, 49.0f, 0.0f);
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
    came_in(0x450a40, -3.6f, 0.0f, -253.0f, 0);
}
/* FUN_00450d20 */
void map_kind_20(void)
{
    CLOCK = 0;
    if (BACK) at(-13.0f, 150.8f, -1.8f);
    else at(-35.3f, -1.09f, 22.96f);
    look(0.62831855f, -0.62831855f);
    saver(0x450dee, 15.0f, -1.0f, 1.8f, 0.0f);
    if (!cleared()) {
        way_out(-18.0f, 1.5e+02f, -8.0f, 3.1415927f);
        light(0x450e80, -16.0f, 1.5e+02f, -6.0f, 47, 0x240);
    }
    came_in(0x450eaf, -46.0f, -1.0f, 18.0f, 0xa9);
}
/* FUN_00451160 */
void map_kind_21(void)
{
    CLOCK = 0;
    if (BACK) { at(-64.0f, 0.5f, 2e+02f); look(3.1415927f, 3.1415927f); }
    else F(0x9c48d90u) = 58.0f;
    saver(0x45121b, -49.0f, 2.7f, 151.0f, 0.0f);
    zero(0x9dbe6bcu, 10);
    if (cleared()) return;
    way_out(-61.0f, 5.27f, 203.0f, 0.0f);
    light(0x4512b7, -64.0f, 0.27f, 203.0f, 47, 0);
    came_in(0x4512df, 58.0f, 0.0f, -1.1e+02f, 0);
}
/* FUN_00451780 */
void map_kind_22(void)
{
    CLOCK = 0;
    if (BACK) { at(0.0f, 0.3f, 46.0f); look(3.1415927f, -3.1415927f); }
    else at_z(-55.0f);
    saver(0x45183f, -15.0f, 0.0f, 12.0f, 0.0f);
    W(0x9dbe6bcu) = 0;
    const uint32_t d = door(0x45188c, 0.0f, 4.08f, 64.0f, 6.5f, 6.5f, 6.5f, 15);
    W(0x9dbe718u) = d;
    if (cleared()) {
        if (W(OBJECT(d) + 0x264) == 0) { W(OBJECT(d) + 0x264) = 1; F(OBJECT(d)) = -1e+01f; W(0x9b27418u) = 1; }
    } else way_out(0.0f, 8.0f, 7e+01f, 0.0f);
    came_in(0x451958, 0.0f, 0.0f, -7e+01f, 0);
}
/* FUN_0044e700 */
void map_kind_23(void)
{
    zero(0x9dbe6bcu, 7);
    PHASE = 0; CLOCK = 0; W(0x9dbe68cu) = 0; W(0x9dbe684u) = 0; F(0x9b27378u) = 2.0f; F(0x9b27380u) = 1.0f;
    at(0.0f, 0.6f, AGAIN != 0 ? -20.5f : -2e+01f);
    saver(0x44e7a9, 2e+01f, -2.3f, -18.4f, 0.0f);
}
/* FUN_00453f10 */
void map_kind_33(void)
{
    PHASE = ~0u; AGAIN = 0; CLOCK = 0;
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
    if (AGAIN != 0) { W(0x9b27350u) = 0; PHASE = 3; CLOCK = 0; W(0x9b27358u) = 1; }
    saver(0x4567c7, 8.5f, -1.333f, -75.0f, 0.0f);
}
