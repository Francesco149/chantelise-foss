/* spellcast.c — src/spellcast.h. Names: leads. */
#include "spellcast.h"
#include "gate.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define GEMS(k) I(0x9c48df4u + 4 * (k))              /* how many of each colour she put in (lead) */
#define SHOT 0x441450u
#define LASTING 0x46fb50u

typedef struct shout { uint32_t site; uint16_t sound; uint8_t line; } shout;
typedef struct spell { uint32_t sound_site; uint16_t sound; uint32_t how, site; uint8_t arg; shout other, odd, even; } spell;
/* other: while 0x9b27350 is set; odd / even: her turns */
static const spell k_spell[16] = {
    { 0x46fbe6, 0x17a, SHOT, 0x46fbf3, 12, { 0x46fc17, 0x273, 36 }, { 0x46fc39, 0x1d1, 10 }, { 0x46fc52, 0x1d2, 11 } },
    { 0x46fc66, 0x175, SHOT, 0x46fc73, 8, { 0x46fc97, 0x274, 37 }, { 0x46fcb9, 0x1d5, 14 }, { 0x46fcd2, 0x1d6, 15 } },
    { 0x46fce6, 0x15d, SHOT, 0x46fcf7, 1, { 0x46fd1b, 0x271, 34 }, { 0x46fd3c, 0x1c9, 2 }, { 0x46fd55, 0x1ca, 3 } },
    { 0x46fd69, 0x17c, SHOT, 0x46fd76, 5, { 0x46fd9a, 0x272, 35 }, { 0x46fdbc, 0x1cd, 6 }, { 0x46fdd5, 0x1ce, 7 } },
    { 0x46fde9, 0x178, SHOT, 0x46fdf6, 19, { 0x46fe1a, 0x278, 41 }, { 0x46fe3c, 0x1d3, 12 }, { 0x46fe55, 0x1d4, 13 } },
    { 0, 0, 0, 0, 0, { 0x470060, 0x277, 40 }, { 0x470081, 0x1d7, 16 }, { 0x47009a, 0x1d8, 17 } },
    { 0x4700ae, 0x181, SHOT, 0x4700bb, 18, { 0x4700df, 0x275, 38 }, { 0x470101, 0x1cb, 4 }, { 0x47011a, 0x1cc, 5 } },
    { 0x47012e, 0x180, SHOT, 0x47013b, 11, { 0x47015f, 0x276, 39 }, { 0x470181, 0x1cf, 8 }, { 0x47019a, 0x1d0, 9 } },
    { 0, 0, SHOT, 0x4701b1, 24, { 0x4701d5, 0x27b, 44 }, { 0x4701f7, 0x24d, 22 }, { 0x470210, 0x28a, 23 } },
    { 0, 0, SHOT, 0x470227, 23, { 0x47024b, 0x27c, 45 }, { 0x47026d, 0x24e, 24 }, { 0x470286, 0x28b, 25 } },
    { 0x47029a, 0x222, SHOT, 0x4702a7, 35, { 0x4702cb, 0x279, 42 }, { 0x4702ed, 0x250, 18 }, { 0x470306, 0x28d, 19 } },
    { 0, 0, 0, 0, 0, { 0x4703da, 0x27a, 43 }, { 0x4703fb, 0x24f, 20 }, { 0x470414, 0x28c, 21 } },
    { 0, 0, LASTING, 0x470425, 0, { 0x470449, 0x27f, 48 }, { 0x47046b, 0x249, 30 }, { 0x470484, 0x24a, 31 } },
    { 0, 0, LASTING, 0x470499, 1, { 0x4704bd, 0x280, 49 }, { 0x4704de, 0x24b, 32 }, { 0x4704f7, 0x24c, 33 } },
    { 0, 0, LASTING, 0x470508, 2, { 0x47052c, 0x27d, 46 }, { 0x47054e, 0x245, 26 }, { 0x470567, 0x246, 27 } },
    { 0, 0, LASTING, 0x470578, 3, { 0x470598, 0x27e, 47 }, { 0x4705ba, 0x247, 28 }, { 0x4705d3, 0x248, 29 } },
};

static void sound(uint32_t site, uint32_t id) { gc1(site, 0x47b710u, id); }
static void sparks(uint32_t site, uint32_t y, uint32_t kind, uint32_t size, uint32_t colour)
{
    const uint32_t a[7] = { 0, W(0x9c48d90u), y, W(0x9c48d98u), kind, size, colour };
    gcn(site, 0x443b50u, 7, a);
}
/* armour for half a minute, by the gems' colours */
static void armour(void)
{
    static const struct { uint32_t one, two; uint8_t colour; } k_gem[3] = { { 0x46ff3c, 0x46ff6b, 0 }, { 0x46ff9b, 0x46ffca, 2 }, { 0x46fffa, 0x470029, 3 } };
    static const uint32_t k_at[3] = { 0, 2, 3 };
    uint8_t set = 0;
    I(0x9c48ef8u) = 30;
    sound(0x46fe73, 0x17d);
    I(0x9c48e1cu) = 1800;
    for (uint32_t i = 0; i != 3; i++) {
        const int32_t n = GEMS(k_at[i]);
        if (n == 1 || n == 2) set |= (uint8_t)(n << (2 * i));
    }
    B(0x9c48e24u) = set;
    if (GEMS(4) == 2) sparks(0x46ff0c, W(0x9c48c10u), 65, 0x3f800000u, 1);
    for (uint32_t i = 0; i != 3; i++) {
        if (GEMS(k_at[i]) <= 0) continue;
        sparks(k_gem[i].one, W(0x9c48c10u), 65, 0x3f800000u, k_gem[i].colour);
        if (GEMS(k_at[i]) > 1) sparks(k_gem[i].two, W(0x9c48c10u), 65, 0x3f800000u, 1);
    }
    gc4(0x47003c, 0x446a90u, 8, 4, 4, 0x3f000000u);
}
static void healed(void)
{
    I(0x9c48e2cu) = 30;
    gc2(0x470335, 0x46e510u, GEMS(2) > 0 ? 80 : 50, 1);
    if (GEMS(0) > 0) I(0x9c48e20u) = 1800;
    if (GEMS(1) > 0) { I(0x9c48f54u) = 0; I(0x9c48f50u) = 0; }
    sparks(0x470383, W(0x9c48d94u), 60, 0x3dcccccdu, 1);
    sparks(0x4703a6, W(0x9c48d94u), 90, 0x3dcccccdu, 1);
    sound(0x4703b0, 0x22b);
    I(0x9c48ef8u) = 30;
}

/* FUN_0046fbb0 */
int32_t spell_cast(int32_t n, int32_t target)
{
    if (target != -1) sound(0x46fbc5, 0x29a);
    if ((uint32_t)n > 15) return -1;
    const spell *s = &k_spell[n];
    if (s->sound_site != 0) sound(s->sound_site, s->sound);
    if (n == 5) armour();
    else if (n == 11) healed();
    else if (s->how == SHOT) gc3(s->site, SHOT, 0x9c48b88u, s->arg, (uint32_t)target);
    else gc1(s->site, LASTING, s->arg);
    if (target != -1) return -1;
    const shout *c = I(0x9b27350u) != 0 ? &s->other : (B(0x9c48edcu) & 1) != 0 ? &s->odd : &s->even;
    sound(c->site, c->sound);
    return c->line;
}
