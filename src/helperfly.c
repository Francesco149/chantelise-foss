/* helperfly.c — src/helperfly.h. No scenario reaches them: checked by rhost's --probe. */
#include "helperfly.h"
#include "crt.h"
#include "gate.h"
#include "rng.h"
#include "x87.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define G(a) (*(float *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(o) (*(float *)(uintptr_t)(r + (o)))
#define I(o) (*(int32_t *)(uintptr_t)(r + (o)))
#define HER_X G(0x9c48d90u)
#define HER_Z G(0x9c48d98u)
#define SWAY G(0x9e6dd7cu)
#define GROUND G(0x9c48c10u)
#define HER_Y G(0x9c48d94u)
#define TICKS (*(int32_t *)(uintptr_t)0x9c48edcu)
#define AIM W(0x9c48ee0u)
#define TURN 6.2831854820251465f
typedef long double ld;

static uint32_t bits(ld v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static float turned(uint32_t site, uint32_t a, uint32_t want, uint32_t step)
{
    const uint32_t v[3] = { a, want, step };
    return (float)g_gate.callf(site, 0x46c890u, 3, v);
}
static float third(void) { return (float)(int32_t)((uint32_t)crt_rand() % 3u); }

/* the spell that goes with F(0x38), at what she would aim at; her own aim stays */
static void strike(uint32_t r, uint32_t aim, uint32_t cast)
{
    const int32_t spell = (int32_t)(int64_t)((ld)F(0x38) * 4.0f + I(0));
    const uint32_t keep = AIM;
    if (keep == ~0u) AIM = gc0(aim, 0x470630u);
    gc2(cast, 0x46fbb0u, (uint32_t)spell, W(r + 0x44));
    AIM = keep;
}
/* the second state: 60 ticks, the spell at 25 */
static void striking(uint32_t r, uint32_t aim, uint32_t cast, uint32_t raised, uint32_t lowered)
{
    if (++I(0x50) == 25) strike(r, aim, cast);
    if (I(0x50) == 60) { I(0x50) = 0; I(0x54) = I(0x4c) > 59940 ? 3 : 1; }
    if (I(0x50) < 60) gc2(raised, 0x46fb00u, r, 1);
    else gc2(lowered, 0x46fb00u, r, 0);
}

/* FUN_00470750 */
void helper_3(uint32_t r)
{
    if (I(0x54) == 2) { striking(r, 0x4708ba, 0x4708c9, 0x47090a, 0x47091a); return; }
    if (I(0x54) != 1) return;
    I(0x50)++;
    gc2(0x470770, 0x46fb00u, r, 0);
    if (I(0x50) == 1) { F(0x38) = third(); F(0x30) = (float)((ld)rand01() * TURN); }
    F(0x2c) = turned(0x4707b8, W(r + 0x2c), W(r + 0x30), 0x3d1a6a63u);
    const float low = (float)((ld)HER_Y - 5.0f);
    const ld y = !(GROUND >= low) ? (ld)low : (ld)GROUND, t = I(0x4c), s = x87_fsin(t * 0.019999999552965164f) * 1.5f, a = -(ld)SWAY;
    const float z = (float)(HER_Z - x87_fsin(a) * s);
    F(4) = (float)((x87_fcos(a) * s + HER_X - F(4)) * 0.05000000074505806f + F(4));
    F(8) = (float)((x87_fsin(t * 0.03999999910593033f) * 0.4000000059604645f + y + 5.0f - F(8)) * 0.10000000149011612f + F(8));
    F(12) = (float)(((ld)z - F(12)) * 0.05000000074505806f + F(12));
    if (I(0x50) == 120) { I(0x50) = 0; I(0x54) = 2; }
}
/* FUN_00470930 */
void helper_1(uint32_t r)
{
    F(0x2c) = turned(0x470945, W(r + 0x2c), W(r + 0x30), 0x3d1a6a63u);
    const float low = (float)((ld)HER_Y - 5.0f);
    ld y = (ld)GROUND + 2.0f;
    if (!(y >= low)) y = low;
    const ld a = -(ld)SWAY;
    const float z = (float)(HER_Z - x87_fsin(a) * 3.0f);
    F(0x10) = (float)((x87_fcos(a) * 3.0f + HER_X - F(4)) * 0.15000000596046448f);
    F(0x14) = (float)((y - F(8)) * 0.10000000149011612f);
    const ld vz = ((ld)z - F(12)) * 0.15000000596046448f;
    F(0x18) = (float)vz;
    const ld v = x87_fsqrt((ld)F(0x10) * F(0x10) + vz * vz);
    if (v > 0.20000000298023224f) {
        F(0x10) = (float)((ld)F(0x10) * 0.20000000298023224f / v);
        F(0x18) = (float)(vz * 0.20000000298023224f / v);
    }
    if (I(0x50) == 120) { I(0x50) = 0; I(0x54) = 2; }
    if (I(0x54) == 1) {
        gc2(0x470a2b, 0x46fb00u, r, 0);
        if (++I(0x50) == 1) { F(0x38) = third(); F(0x30) = (float)((ld)rand01() * TURN); }
    } else if (I(0x54) == 2) striking(r, 0x470ab0, 0x470abf, 0x470b03, 0x470b13);
}
/* the ground under her, or 5 below the water */
static float low_place(void)
{
    const ld low = (ld)HER_Y - 5.0f;
    const float g = GROUND;
    return !(g >= low) ? (float)low : g;
}
/* the point it makes for: ahead of her, on a circle of 8 at angle a */
static void point(uint32_t r, ld a, float y, float above)
{
    const ld s = -(ld)SWAY;
    F(0x1c) = (float)(x87_fsin(a) * 8.0f + x87_fsin(s) * 12.0f + HER_X);
    F(0x20) = (float)(x87_fsin((ld)TICKS * 0.019999999552965164f) * 0.20000000298023224f + y + above);
    F(0x24) = (float)(x87_fcos(a) * 8.0f + x87_fcos(s) * 12.0f + HER_Z);
}
/* FUN_00470b20 */
void helper_0(uint32_t r)
{
    const float y = low_place();
    I(0x50)++;
    gc2(0x470b5a, 0x46fb00u, r, 0);
    if (I(0x50) % 120 == 1) {
        F(0x38) = third();
        F(0x30) = (float)((ld)rand01() * TURN);
        F(0x2c) = (float)((ld)rand01() * TURN);
    }
    F(0x2c) = (float)(I(0x50) % 240 < 120 ? (ld)F(0x2c) + 0.06283185631036758f : (ld)F(0x2c) - 0.06283185631036758f);
    if (I(0x50) % 120 == 60) strike(r, 0x470c09, 0x470c18);
    point(r, F(0x2c), y, 7.0f);
    const ld vx = ((ld)F(0x1c) - F(4)) * 0.0020000000949949026f + F(0x10);
    F(0x10) = (float)vx;
    F(0x14) = (float)(((ld)F(0x20) - F(8)) * 0.009999999776482582f + F(0x14));
    F(0x18) = (float)(((ld)F(0x24) - F(12)) * 0.0020000000949949026f + F(0x18));
    F(0x28) = turned(0x470cfb, W(r + 0x28), bits(x87_fpatan(vx, F(0x18))), 0x3dc104fbu);
    if (I(0x54) == 2) striking(r, 0x470d3e, 0x470d4d, 0x470d8f, 0x470da1);
}
/* FUN_00470db0 */
void helper_2(uint32_t r)
{
    const float y = low_place();
    if (I(0x54) == 2) { striking(r, 0x470fe2, 0x470ff1, 0x471032, 0x471042); return; }
    if (I(0x54) != 1) return;
    I(0x50)++;
    F(0x38) = third();
    gc2(0x470e13, 0x46fb00u, r, 0);
    if (I(0x50) == 1) {
        const ld a = (ld)rand01() * TURN;
        F(0x2c) = (float)a;
        point(r, a, y, 2.0f);
    }
    const int32_t t = I(0x50);
    if (t <= 0) return;
    const ld dx = (ld)F(0x1c) - F(4), dz = (ld)F(0x24) - F(12);
    const float dy = (float)((ld)F(0x20) - F(8)), dzf = (float)dz;
    const ld far = x87_fsqrt(dz * dzf + (ld)dy * dy + dx * dx);
    const float d = (float)far;
    if (!(far > 0.20000000298023224f)) { I(0x50) = 0; I(0x54) = 2; return; }
    const ld vx = dx * 0.05000000074505806f / d + F(0x10);
    F(0x10) = (float)vx;
    F(0x14) = (float)((ld)dy * 0.05000000074505806f / d + F(0x14));
    const ld vz = (ld)dzf * 0.05000000074505806f / d + F(0x18);
    F(0x18) = (float)vz;
    const ld v = x87_fsqrt(vz * vz + vx * vx), most = (ld)t * 0.004000000189989805f + 0.03999999910593033f;
    if (!(v > most)) return;
    F(0x10) = (float)(most * F(0x10) / v);
    F(0x14) = (float)(most * F(0x14) / v);
    F(0x18) = (float)(most * F(0x18) / v);
}
/* FUN_00471210 */
void charge_voice(void)
{
    if (W(0x9b2734cu) != 0) {
        const uint32_t k = (uint32_t)crt_rand() % 3u;
        if (k == 0) gc1(0x471253, 0x47b710u, 0x270);
        else if (k == 1) gc1(0x471245, 0x47b710u, 0x28e);
        else gc1(0x471237, 0x47b710u, 0x260);
    } else if ((crt_rand() & 1) != 0) gc1(0x47126a, 0x47b710u, 0x25b);
    else gc1(0x471278, 0x47b710u, 0x25c);
}
/* FUN_00443960 */
void fish_put(uint32_t x, uint32_t y, uint32_t z, uint32_t kind)
{
    static const float k_size[4] = { 0.8f, 1.2f, 1.6f, 2.0f };
    uint32_t r = 0x9ce2810u;
    while (I(0x24) != -1) { r += 0x1e4; if (r == 0x9ce3730u) return; }
    W(r + 4) = x; W(r + 8) = y; W(r + 12) = z;
    W(r - 8) = x; W(r - 4) = y; W(r) = z;
    I(0x10) = 0; I(0x14) = 0; I(0x28) = 0; I(0x20) = 0; I(0x3c) = 0;
    I(0x44) = (int32_t)((uint32_t)crt_rand() % 120u);
    I(0x40) = (int32_t)((uint32_t)crt_rand() % 120u + 60u);
    I(0x18) = 0;
    const uint32_t size = W(0x5109acu + 820u * kind);
    if (size <= 3) F(0x2c) = k_size[size];
    const float from = (float)(((ld)rand01() + 1.2000000476837158f) * 5.0f);
    float a = (float)((ld)rand01() * TURN);
    I(0x10) = 0;
    F(0x14) = (float)((ld)rand01() * TURN);
    if (W(0x9c5b01cu + 6968u * W(0x9b272dcu)) != 0) W(r + 0x24) = kind;
    float at[3]; __builtin_memcpy(at, (uint32_t[3]){ x, y, z }, 12);
    const float top = (float)((ld)at[1] + 0.5f);
    for (int i = 0; i != 100; i++) {
        float hit[16];
        hit[7] = -1000.0f;
        const float px = (float)(x87_fsin(a) * from + at[0]), py = (float)((ld)top - (ld)F(0x2c) * 0.25f);
        F(4) = px; F(8) = py;
        const float pz = (float)(x87_fcos(a) * from + at[2]);
        F(12) = pz;
        if (gc4(0x443ad1, 0x42ebd0u, bits(px), bits(py), bits(pz), P(hit)) != 0 && !((ld)hit[3] + 0.10000000149011612f >= hit[7])) { W(r + 0x24) = kind; break; }
        a = (float)((ld)a + 0.06283185631036758f);
    }
    I(0x28) = 0;
}
