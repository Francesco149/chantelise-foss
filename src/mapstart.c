/* mapstart.c — src/mapstart.h */
#include "mapstart.h"
#include "crt.h"
#include "gate.h"
#include "retail_data.h"

#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
RETAIL_STATIC(0x9c5af10, uint32_t, s_map, );         /* the current map's record (a VA): +0x1914 the player's start (ints), +0x1b24 snow (lead) */
RETAIL_STATIC(0x9b272b8, int32_t, s_dungeon, );
RETAIL_STATIC(0x9b272dc, int32_t, s_map_cur, );
RETAIL_STATIC(0x9b272e8, uint8_t, s_9b272e8, [64]);  /* a flag per map kind (size: not RE'd) */

/* what every map starts from (address, value) */
static const uint32_t s_reset[][2] = {
    { 0x9b27388u, 0x1u }, { 0x9e6dd7cu, 0x0u }, { 0x9e6dd80u, 0x42340000u }, { 0x9b27378u, 0x0u }, { 0x9b2737cu, 0x0u },
    { 0x9b27380u, 0x0u }, { 0x9b27384u, 0x3f800000u }, { 0x9b275b0u, 0x1u }, { 0x9b273e8u, 0x0u }, { 0x9b273ecu, 0x0u },
    { 0x9b273f0u, 0x0u }, { 0x9b273f4u, 0x0u }, { 0x9b273f8u, 0x0u }, { 0x9b273fcu, 0x0u }, { 0x9b27404u, 0x0u },
    { 0x9b27408u, 0x0u }, { 0x9b2740cu, 0x3f800000u }, { 0x9b27410u, 0x3f800000u }, { 0x9b27414u, 0x0u }, { 0x9b27374u, 0x0u },
    { 0x9b27418u, 0x0u }, { 0x9b27454u, 0x0u }, { 0x9b27458u, 0x0u }, { 0x9b2745cu, 0x0u }, { 0x9b273d4u, 0x0u },
    { 0x9b272c0u, 0x0u }, { 0x9b273c8u, 0x0u }, { 0x9b273ccu, 0x0u }, { 0x9b27278u, 0x0u }, { 0x9b2727cu, 0x0u },
    { 0x9b272e4u, 0x0u }, { 0x9b272e0u, 0x0u }, { 0x9b2728cu, 0x0u }, { 0x9b27290u, 0x0u }, { 0x9b27294u, 0x0u },
    { 0x9b27298u, 0x0u }, { 0x9b2729cu, 0x0u }, { 0x9b272a0u, 0x0u }, { 0x9b272a4u, 0x0u }, { 0x9b272a8u, 0xffffffffu },
    { 0x9b27368u, 0x0u }, { 0x9b27370u, 0x0u }, { 0x9b273a4u, 0xffffffffu }, { 0x9b273a8u, 0x0u }, { 0x9b27394u, 0x1u },
    { 0x9b27398u, 0x0u }, { 0x9b27558u, 0x0u }, { 0x9b273d8u, 0x0u }, { 0x9b273dcu, 0x0u }, { 0x9b273e0u, 0x0u },
    { 0x9b273e4u, 0x0u }, { 0x9b27460u, 0x0u }, { 0x9b27464u, 0x0u }, { 0x9c48dbcu, 0x0u }, { 0x9c48c40u, 0x0u },
    { 0x9c48eecu, 0x0u }, { 0x9c48eccu, 0x0u }, { 0x9c48ec8u, 0x0u }, { 0x9c48c08u, 0x0u }, { 0x9c48ef0u, 0x3f800000u },
    { 0x9c48ef8u, 0x0u }, { 0x9c48eb4u, 0x0u }, { 0x9c48eb8u, 0x0u }, { 0x9c48ebcu, 0x0u }, { 0x9c48ec0u, 0x0u },
    { 0x9c48ec4u, 0x0u }, { 0x9c48c18u, 0x1u }, { 0x9c48ee8u, 0x0u }, { 0x9c48c10u, 0x0u }, { 0x9c48c14u, 0x0u },
    { 0x9c48d9cu, 0x0u }, { 0x9c48da0u, 0x0u }, { 0x9c48da4u, 0x0u }, { 0x9c48ee4u, 0x0u }, { 0x9c48da8u, 0x3f800000u },
    { 0x9c48dacu, 0x3f800000u }, { 0x9c48db0u, 0x3f800000u }, { 0x9c48db4u, 0x3f800000u }, { 0x9c48db8u, 0x3f800000u }, { 0x9c48ee0u, 0xffffffffu },
    { 0x9c48c04u, 0x0u }, { 0x9c48c00u, 0x0u }, { 0x9c48c0cu, 0x0u }, { 0x9c48e1cu, 0x0u }, { 0x9c48e20u, 0x0u },
    { 0x9c48e28u, 0x0u }, { 0x9c48e2cu, 0x0u }, { 0x9c48d40u, 0x0u }, { 0x9c48e0cu, 0x0u }, { 0x9c48e10u, 0x0u },
    { 0x9c48e14u, 0x0u }, { 0x9c48ed4u, 0x0u }, { 0x9c48edcu, 0x0u }, { 0x9c48ed0u, 0x0u }, { 0x9c48f4cu, 0x0u },
    { 0x9c48f50u, 0x0u }, { 0x9c48f54u, 0x0u }, { 0x9c48f58u, 0x0u }, { 0x9c48ba8u, 0x0u }, { 0x9c48bacu, 0x0u },
    { 0x9c48ba4u, 0x0u }, { 0x9c48bd0u, 0x0u }, { 0x9c48bd4u, 0x0u }, { 0x9c48bccu, 0x0u }, { 0x9c48bf8u, 0x0u },
    { 0x9c48bfcu, 0x0u }, { 0x9c48bf4u, 0x0u }, { 0x9c48dc0u, 0xffffffffu }, { 0x9c48e04u, 0x0u }, { 0x9c48e08u, 0x0u },
};
/* the map kinds' own starts: kind, call site, function (0: none), 1: kinds 12..16 (0x9b273d0: effect drawing's picture variant), 2: no 0x9b275f8 */
static const struct { uint8_t kind, flag; uint32_t site, fn; } s_starts[] = {
    { 0, 0, 0x437bda, 0x447db0u }, { 1, 0, 0x437be4, 0x449340u }, { 2, 0, 0x437bee, 0x449a00u }, { 3, 0, 0x437bf8, 0x449e10u },
    { 4, 0, 0x437c02, 0x44a2c0u }, { 5, 0, 0x437c0c, 0x0u }, { 6, 0, 0x437c16, 0x44a630u }, { 7, 0, 0x437c20, 0x44a9a0u },
    { 8, 0, 0x437c2a, 0x4474d0u }, { 9, 0, 0x437c34, 0x44ad00u }, { 10, 0, 0x437c3e, 0x44eb60u }, { 11, 0, 0x437c48, 0x44f020u },
    { 12, 1, 0x437c58, 0x44f460u }, { 13, 1, 0x437c68, 0x44f9c0u }, { 14, 1, 0x437c78, 0x450020u }, { 15, 1, 0x437c88, 0x44df40u },
    { 16, 1, 0x437c98, 0x44afc0u }, { 18, 0, 0x437ca2, 0x450460u }, { 19, 0, 0x437cac, 0x450870u }, { 20, 0, 0x437cb6, 0x450d20u },
    { 21, 0, 0x437cc0, 0x451160u }, { 22, 0, 0x437cca, 0x451780u }, { 23, 0, 0x437cd4, 0x44e700u }, { 24, 2, 0x437ce4, 0x451c50u },
    { 26, 0, 0x437cee, 0x452150u }, { 27, 0, 0x437cf8, 0x4525b0u }, { 28, 0, 0x437d02, 0x452980u }, { 29, 0, 0x437d0c, 0x452e60u },
    { 30, 0, 0x437d13, 0x453350u }, { 31, 0, 0x437d1a, 0x453710u }, { 32, 0, 0x437d21, 0x44b0f0u }, { 33, 0, 0x437d28, 0x453f10u },
    { 34, 0, 0x437d2f, 0x4542d0u }, { 35, 0, 0x437d36, 0x4547f0u }, { 36, 0, 0x437d3d, 0x454ba0u }, { 37, 0, 0x437d44, 0x455540u },
    { 38, 0, 0x437d4b, 0x455d40u }, { 39, 0, 0x437d52, 0x4566d0u }, { 40, 0, 0x437d59, 0x457940u }, { 41, 0, 0x437d60, 0x44b2b0u },
    { 42, 0, 0x437d67, 0x44bf60u }, { 43, 0, 0x437d6e, 0x44c5d0u }, { 44, 0, 0x437d75, 0x44c9f0u }, { 45, 0, 0x437d7c, 0x44cd60u },
    { 46, 0, 0x437d83, 0x44d100u }, { 47, 0, 0x437d8a, 0x44d450u },
};

/* FUN_00437740 */
uint32_t map_start(void)
{
    uint32_t kind;
    gc4(0x43774d, 0x446a90u, 0, 0, 0, 0);
    for (unsigned i = 0; i != sizeof s_reset / sizeof *s_reset; i++) W(s_reset[i][0]) = s_reset[i][1];
    *(uint8_t *)(uintptr_t)0x9c48d48u = 0;
    if (s_dungeon == 0) W(0x9b272b4u) = 0;
    for (uint32_t i = 0; i != 20; i++) W(0x9b27468u + 4 * i) = W(0x9b274b8u + 4 * i) = W(0x9b27508u + 4 * i) = 0;   /* the meshes' offsets */
    for (uint32_t i = 0; i != 10; i++) W(0x9c48f64u + 988 * i) = ~0u;
    for (uint32_t i = 0; i != 3; i++) F(0x9c48d90u + 4 * i) = (float)*(const int32_t *)(uintptr_t)(s_map + 6420 + 4 * i);
    W(0x9c48f48u) = W(0x9c48f44u);
    for (uint32_t r = 0x9ce3790u; r != 0x9cf3c80u; r += 668) {
        W(r + 32) = ~0u; W(r) = 0; W(r + 508) = 0;
        for (uint32_t i = 0; i != 100; i++) W(r + 104 + 4 * i) = W(r + 512);
    }
    gc0(0x437b18, 0x40b8a0u); gc0(0x437b1d, 0x43f250u); gc0(0x437b22, 0x401170u); gc0(0x437b27, 0x40d250u); gc0(0x437b2c, 0x41b760u);
    gc2(0x437b33, 0x47b5d0u, 0, 0);
    gc0(0x437b3b, 0x42e060u);
    gc0(0x437b45, 0x407020u);
    for (uint32_t a = 0x9b27354u; a != 0x9b27368u; a += 4) W(a) = 0;
    W(0x9b27394u) = 0; W(0x9b27398u) = 0;            /* the stage's phase and clock */
    kind = W(0x9c5b01cu + 6968u * (uint32_t)s_map_cur);
    if (s_dungeon == 1) s_9b272e8[kind] = 0;
    W(0x9b275f8u) = 1; W(0x9b273d0u) = 0;
    for (unsigned i = 0; i != sizeof s_starts / sizeof *s_starts; i++) {
        if (s_starts[i].kind != kind) continue;
        if (s_starts[i].flag == 1) W(0x9b273d0u) = 1;
        if (s_starts[i].flag == 2) W(0x9b275f8u) = 0;
        if (s_starts[i].fn != 0) gc0(s_starts[i].site, s_starts[i].fn);
        break;
    }
    for (uint32_t i = 0; i != 3; i++) W(0x9b272c8u + 4 * i) = W(0x9c48d90u + 4 * i);   /* where she comes back to (lead) */
    W(0x9b272d4u) = W(0x9c48ee4u);
    if (W(s_map + 6948) == 0) return W(0x9c48d98u);
    uint32_t at[2] = { W(0x9c48d90u), W(0x9c48d98u) }, up;
    float y = (float)((long double)F(0x9c48d94u) + 2.0f);
    __builtin_memcpy(&up, &y, 4);
    for (int i = 0; i != 200; i++) {                 /* the weather, 200 ticks ahead */
        uint32_t a[7] = { 0, at[0], up, at[1], 79, 0x3f800000u, 1 };
        gcn(0x437e0b, 0x443b50u, 7, a);
        gc0(0x437e13, 0x40d2e0u);
    }
    return 0;
}

/* ---- what map_start resets through functions of their own ---- */
static void fill(uint32_t from, uint32_t to, uint32_t step, uint32_t v) { for (uint32_t a = from; a != to; a += step) W(a) = v; }
/* FUN_0043f250 */
uint32_t boss_end_reset(void) { W(0x9dbe5b0u) = 0; W(0x9dbe5b4u) = 0; return 0; }
/* FUN_00401170 */
uint32_t kills_reset(void) { fill(0x539c04u, 0x539c28u, 4, 0); return 0; }
/* FUN_0040d250: the effects, the pickups, the shots (each shot's number to +8), 32 records of 28 bytes */
uint32_t records_reset(void)
{
    fill(0x9d2e5c8u, 0x9dbe5c8u, 144, 0);
    fill(0x9cd2830u, 0x9ce2830u, 128, ~0u);
    for (uint32_t i = 0; i != 512; i++) { W(0x9cb0008u + 276 * i) = 0; W(0x9cb0010u + 276 * i) = i; }
    fill(0x9c3be44u, 0x9c3c1c4u, 28, 0);
    return gc0(0x40d2b0, 0x40d2c0u);
}
/* FUN_00407020: the speech bubble */
void bubble_reset(void)
{
    W(0x57cdd8u) = W(0x57cddcu) = W(0x57cdd4u) = W(0x57cdecu) = 0;
    fill(0x57cdacu, 0x57cdbcu, 4, 0);
    gc0(0x407053, 0x40b0a0u);
    fill(0x57cdf0u, 0x57cdfcu, 4, 0);
}
/* FUN_0041b760: no actors; a shuffle of 0..7 */
uint32_t actors_reset(void)
{
    uint32_t *d = (uint32_t *)(uintptr_t)0x5ddc4cu, k = 0;
    fill(0x580154u, 0x5d9154u, 0xb20, 0);
    W(0x5dfc9cu) = W(0x5dfca0u) = W(0x5dfca8u) = 0;
    for (uint32_t i = 0; i != 8; i++) d[i] = i;
    for (uint32_t i = 0; i != 8; i++) { uint32_t was = d[i]; k = (uint32_t)crt_rand() & 7; d[i] = d[k]; d[k] = was; }
    W(0x5dfca4u) = 0;
    return k;
}
/* FUN_0040d2c0 */
void fish_reset(void) { fill(0x9ce2834u, 0x9ce3754u, 484, ~0u); }
/* FUN_0040b0a0 */
void timer_57ce0c_reset(void) { W(0x57ce0cu) = 0; }
