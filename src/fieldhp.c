/* fieldhp.c — src/fieldhp.h */
#include "fieldhp.h"
#include "crt.h"
#include "gate.h"
#include "retail_data.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define MAP_KIND I(0x9c5b01cu + 6968u * W(0x9b272dcu))
#define HP F(0x9c48f44u)
#define PL 0x9c48d90u
#define LUCKY B(0x9c48f26u)                          /* two items worn (leads): better drops, twice the coins */
#define RICH B(0x9c48f27u)
#define OWNER 0x9c48b88u
#define ONE 0x3f800000u
static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static void sound(uint32_t site, uint32_t id) { gc1(site, 0x47b710u, id); }
static uint32_t roll(uint32_t n) { return (uint32_t)crt_rand() % n; }

static void drop(uint32_t site, uint32_t e, int32_t kind)
{
    const uint32_t a[7] = { OWNER, W(e + 0x3e0), W(e + 0x3e4), W(e + 0x3e8), (uint32_t)kind, 1, ONE };
    gcn(site, 0x446880u, 7, a);                      /* bits_spawn */
}
static uint32_t area(uint32_t map_kind)
{
    switch (map_kind) {
    case 2: case 3: case 4: case 6: case 7: case 9: return 0;
    case 10: case 11: case 12: case 13: case 14: case 16: return 1;
    case 18: case 19: case 20: case 21: case 22: case 24: return 2;
    case 26: case 27: case 28: case 29: case 30: case 32: return 3;
    default: return 4;
    }
}
/* what an actor leaves: its own item, one in 30 the area's best, else by the area's six odds */
static void drops(uint32_t e)
{
    static const uint16_t odds[5][6] = { { 300, 200, 200, 800, 1000, 2000 }, { 500, 200, 100, 800, 1000, 2000 }, { 800, 500, 300, 200, 800, 1000 },
                                         { 1000, 800, 500, 300, 200, 1000 }, { 1000, 1000, 800, 500, 200, 200 } };
    const int32_t own = I(e + 0xacc);
    if (own != -1) { drop(0x42a6af, e, own); return; }
    if (roll(30) == 0 || (LUCKY != 0 && roll(30) == 0)) {
        const int32_t k = MAP_KIND;
        const int32_t best = k <= 16 ? 87 : (k >= 18 && k <= 24) || (k >= 26 && k <= 32) ? 88 : 89;
        drop(0x42a6af, e, LUCKY != 0 ? best + 1 : best);
        return;
    }
    const uint16_t *o = odds[area(W(0x9c5b01cu + 6968u * W(0x9b272dcu)))];
    for (int i = 0; i != 6; i++) if (roll(o[i]) == 0) { drop(0x42a6af, e, 103 + i); return; }
}

/* FUN_0042a210 */
void actor_hurt(uint8_t *p, int32_t n, int32_t how, int32_t kills)
{
    const uint32_t e = (uint32_t)(uintptr_t)p, row = 0x5249f8u + 100u * W(e + 0x420);
    I(e + 0x43c) = 30;
    F(e + 0x428) = (float)((long double)F(e + 0x428) - n);
    gc5(0x42a276, 0x4469b0u, W(e + 0x3e0), W(e + 0x3e4), W(e + 0x3e8), (uint32_t)n, (uint32_t)how);
    if (F(e + 0x428) > 0.0f) return;
    W(e + 0x428) = 0; W(e + 0xa8c) = 0;
    if (I(e + 0x420) == 6 || I(e + 0x420) == 5) gc1(0x42a2b4, 0x4473a0u, e);
    if ((I(e + 0x420) == 3 || I(e + 0x420) == 38) && kills == 0) { W(e + 0xa8c) = 1; W(e + 0x428) = W(e + 0x42c); }   /* these get up again */
    const uint32_t again = W(e + 0xa8c);
    W(e + 0xaa0) = 0;
    W(e + 0x424) = 2;
    if (again != 0 || gc0(0x42a309, 0x44b770u) == 0) return;
    const int32_t coins = I(row + 0xc) * (RICH != 0 ? 2 : 1);
    if (MAP_KIND == 38) {
        const uint32_t c = gc0(0x42a342, 0x4383c0u);
        const uint32_t a[7] = { OWNER, W(e + 0x3e0), W(e + 0x3e4), W(e + 0x3e8), c, 1, ONE };
        gcn(0x42a369, 0x446880u, 7, a);
    } else if (coins > 0) gc5(0x42a392, 0x4467c0u, OWNER, W(e + 0x3e0), W(e + 0x3e4), W(e + 0x3e8), (uint32_t)coins);
    drops(e);
    if (I(row + 0x5c) > 0 && I(row + 0x60) > (int32_t)roll(1000)) {   /* the kind's own item, +0x60 in 1000 */
        if (W(row) == 0) drop(0x42a6fa, e, I(row + 0x5c));
        else gc1(0x42a712, 0x46e770u, W(row + 0x5c));                 /* a big one: straight into the bag */
    }
    crt_rand();                                      /* drawn and dropped (retail) */
}

/* FUN_0046f950 */
void player_hurt(int32_t n)
{
    const uint32_t s = SLOT;
    const float d = (float)n;
    long double twice = (long double)I(s + 12) + I(s + 12), left = (long double)HP - d;
    const float after = (float)(left + left), low = (float)(twice * 0.2f);
    if (!(after > low) && after > 0.0f && (long double)HP + HP > low) {
        const int other = W(0x9b27350u) != 0 ? 641 : W(0x9b2734cu) != 0 ? 569 : 478;
        sound(0x46fa29, (uint32_t)(crt_rand() & 1 ? other : other + 1));
    }
    left = (long double)HP - d;
    HP = (float)left;
    if (left > 0.0f) return;
    for (uint32_t i = 0; i != 5; i++) {
        const uint32_t used = s + 0x4298 + 4 * i;
        if (I(used - 0xc64) + 7 != 57 || W(used) != 0) continue;
        HP = (float)I(s + 12);
        sound(0x46fa80, 657);
        const uint32_t x = W(PL), y = W(PL + 4), z = W(PL + 8);
        W(0x9c48e2cu) = 30;
        const uint32_t a[7] = { 0, x, y, z, 60, 0x3dcccccdu, 1 }, b[7] = { 0, x, y, z, 90, 0x3dcccccdu, 1 };
        gcn(0x46faae, 0x443b50u, 7, a); gcn(0x46fad2, 0x443b50u, 7, b);
        W(used) = 1;
    }
}

static void healed(uint32_t s, int32_t n)
{
    if (HP > 0.0f) HP = (float)((long double)n + HP);
    if (HP > (long double)I(s + 12)) HP = (float)I(s + 12);
}
/* FUN_0046e510 */
void player_heal(int32_t n, int32_t show)
{
    const uint32_t s = SLOT;
    if (show != 0) gc5(0x46e55b, 0x446a20u, W(PL), bits((long double)F(PL + 4) + 0.5f), W(PL + 8), (uint32_t)n, 1);
    healed(s, n);
}
/* FUN_0046e5b0 */
int32_t player_grow(int32_t item)
{
    static const uint8_t by[7] = { 10, 12, 14, 16, 18, 20, 25 };
    const uint32_t s = SLOT, i = (uint32_t)item - 88;
    const int32_t n = i <= 6 ? by[i] : 10;
    I(s + 12) += n;
    if (I(s + 12) > 999) I(s + 12) = 999;
    healed(s, n);
    return n;
}

/* FUN_00446a20 */
void number_show(uint32_t x, uint32_t y, uint32_t z, int32_t n, int32_t kind)
{
    for (uint32_t r = 0x9c3be38u; r != 0x9c3c1b8u; r += 28) {
        if (W(r + 12) != 0) continue;
        W(r) = x; W(r + 8) = z; W(r + 4) = y;
        I(r + 12) = I(r + 16) = kind == 1 || kind == 3 ? 90 : 60;
        I(r + 24) = kind; I(r + 20) = n;
        return;
    }
}

/* FUN_0046e700 */
int32_t item_add(int32_t item)
{
    const uint32_t s = SLOT, n = W(s + 0x362c);
    int32_t have = 0;
    for (uint32_t i = 0; i != n; i++) have += (int8_t)B(s + 0x2c + i) == item;
    if (n != 0 && have >= 99) return 0;
    B(s + 0x2c + n) = (uint8_t)item;
    W(s + 0x362c)++;
    return 1;
}
