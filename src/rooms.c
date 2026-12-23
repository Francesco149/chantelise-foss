/* rooms.c — src/rooms.h. Every script: the clock, from its 60th tick on whether anybody is left (the way on opens) and whether the map's secret
 * is found (0x446dd0 opens the hidden chest), then the two ways out at the edges of the map. A comparison is written the way round retail makes it,
 * so that a place that is no number falls on the same side. IDA had no function of any of these (tools/ida/missed.tsv). */
#include "rooms.h"
#include "maptick.h"
#include "x87.h"

#define PHASE I(0x9b27394u)
#define SCRIPT_PAD I(0x9b273a4u)                     /* the buttons a script holds her pad to; -1: the player's */
#define ACT I(0x9c48ed0u)                            /* what she does, for how long */
#define ACT_FOR I(0x9c48ed4u)
#define HITS I(0x9c48ec4u)                           /* taken on this map (lead) */
#define FLOOR F(0x9c48c10u)                          /* the ground's height under her */
#define VISITED(s) B((s) + 0x37c9)
#define EACH_THING(o) for (uint32_t o = 0x9ce37b0u; o != 0x9cf3ca0u; o += 668)     /* +0 kind, +0x1dc broken / out */
typedef long double ld;

static uint32_t bits(ld v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }

static int32_t whole(int32_t kind)
{
    int32_t n = 0;
    EACH_THING(o) n += I(o) == kind && I(o + 0x1dc) == 0;
    return n;
}
static ld from_her(float x, float z)
{
    const ld dx = (ld)x - HER_X, dz = (ld)z - HER_Z;
    return x87_fsqrt(dz * dz + dx * dx);
}
static int stood_still(void) { return ACT == 16 && ACT_FOR >= 120; }

/* the older scripts note where she goes before they ask for the map, the later ones (maptick.h) after it */
static void go_on(const way *w, uint32_t s)
{
    if (PRACTICE != 0) { round_over(w); return; }
    FROM_BACK = 0;
    REACHED(s) = 1;
    gc3(w->warp_on, 0x458c70u, MAP + 1, 0, 0);
    gc0(w->back_on, 0x46ea50u);
}
static void go_back(uint32_t s1, uint32_t s2, uint32_t maps)
{
    FROM_BACK = 1;
    gc3(s1, 0x458c70u, MAP - maps, 0, 0);
    gc0(s2, 0x46ea50u);
}
static void back_at(uint32_t s1, uint32_t s2, float edge)
{
    if (HER_Z >= edge) return;
    if (PRACTICE != 0) HER_Z = edge; else go_back(s1, s2, 1);
}

/* FUN_0044a440: the clock runs only after the 60 ticks are looked at */
void grand_stair_tick(void)
{
    static const way k_way = { 0x44a563, 0x44a569, 0x44a571, 0x44a5d1, 0x44a5d9 };
    const uint32_t s = SLOT;
    if (TICKS >= 60) {
        if (whole(3) == 0) gc0(0x44a49d, 0x446dd0u);
        beaten(s);
    }
    TICKS++;
    if (HER_Z > 122.0f) {
        if (CLEARED == 0) HER_Z = 122.0f; else go_on(&k_way, s);
        return;
    }
    back_at(0x44a61b, 0x44a623, -117.0f);
}

/* FUN_0044a7a0: the way back lies below the stairs */
void hall_tick(void)
{
    static const way k_way = { 0x44a8be, 0x44a8c4, 0x44a8cc, 0x44a92c, 0x44a934 };
    const uint32_t s = SLOT;
    if (++TICKS >= 60) {
        if (whole(4) == 0) gc0(0x44a803, 0x446dd0u);
        beaten(s);
    }
    if (HER_Z > 77.0f) {
        if (CLEARED == 0) HER_Z = 77.0f; else go_on(&k_way, s);
        return;
    }
    if (!(HER_Y >= 10.0f)) back_at(0x44a989, 0x44a991, -25.0f);
}

/* FUN_0044ab20 */
void cave_tick(void)
{
    static const way k_way = { 0x44ac38, 0x44ac3e, 0x44ac46, 0x44aca5, 0x44acad };
    const uint32_t s = SLOT;
    if (++TICKS >= 60) {
        if (I(0x5dfca4u) == 1 && gc1(0x44ab68, 0x429dc0u, MAP) == 1 && I(0x5ddc6cu) == 3) gc0(0x44ab7d, 0x446dd0u);
        beaten(s);
    }
    if (HER_Z > 115.0f) {
        if (CLEARED == 0) HER_Z = 115.0f; else go_on(&k_way, s);
        return;
    }
    back_at(0x44acf0, 0x44acf8, -77.0f);
}

/* FUN_0044f1b0 */
void volcano_path_tick(void)
{
    static const way k_way = { 0x44f378, 0x44f37e, 0x44f386, 0x44f3b9, 0x44f3c1 };
    const uint32_t s = SLOT;
    if (++TICKS % 220 == 1) {                        /* the first of six vents that lies 8 to 30 above her */
        for (uint32_t p = 0x529ef8u; p != 0x529f58u; p += 16) {
            const ld under = (ld)HER_Y - F(p + 4);
            if (under > -8.0f || !(under >= -30.0f)) continue;
            gc5(0x44f251, 0x442580u, 38, W(p), bits((ld)F(p + 4) + 16.0f), W(p + 8), W(p + 12));
            break;
        }
    }
    if (TICKS >= 60) {
        if (living() == 0) opened(s, 120, 3);
        if (whole(4) == 0) gc0(0x44f2fb, 0x446dd0u);
    }
    if (HER_Y > 115.0f) {
        const ld edge = ((ld)HER_X + 146.0f) * 0.5f + 240.0f;
        if (!(HER_Z >= edge)) {
            if (CLEARED == 0) HER_Z = (float)edge; else on(&k_way, s);
            return;
        }
    }
    if (!(HER_Y >= 2.0f)) back_at(0x44f445, 0x44f44d, -16.0f);
}

/* FUN_0044b020: no way out but the round's end */
void colliseum_tick(void)
{
    static const way k_way = { 0x44b07c, 0x44b082, 0x44b08a, 0, 0 };
    TICKS++;
    gc3(0x44b033, 0x44ae80u, 1, 5, 1);               /* foes_kept */
    if (TICKS > 60 && living() == 0) round_over(&k_way);
    if (TICKS < 60) return;
    if (HER_Y > -0.2f) { if (++MARK(0) > 600) gc0(0x44b0dc, 0x446dd0u); }
    else MARK(0) = 0;
}

/* FUN_00450a50 */
void ruins_bridge_tick(void)
{
    static const way k_way = { 0x450c37, 0x450c3d, 0x450c45, 0x450c92, 0x450c9a };
    const uint32_t s = SLOT;
    if (++TICKS >= 60) {
        if (living() == 0) {
            opened(s, 180, 2);
            const uint32_t door = 0x9ce3728u + 668u * W(0x9dbe718u);
            if (I(door + 0x264) == 0) {
                I(door + 0x264) = 1;
                gc4(0x450b33, 0x446a90u, 120, 4, 4, 0x3f800000u);
                gc1(0x450b3d, 0x47b710u, 0x171);
                I(0x9b27418u) = 1;
            }
        }
        for (uint32_t i = 0; i != 2; i++) if (!(from_her(F(0x52a030u + 12 * i), F(0x52a034u + 12 * i)) >= 20.0f)) MARK(i) = 1;
        if (!(HER_Y >= 6.5f)) { MARK(0) = 0; MARK(1) = 0; }                      /* she left the railing */
        if (marks(2) == 2) gc0(0x450be5, 0x446dd0u);
    }
    if (HER_Z > 160.0f) {
        if (CLEARED == 0) HER_Z = 160.0f; else on_by(&k_way, s, VISITED(s) == 0);
        return;
    }
    back_at(0x450d0c, 0x450d14, -251.0f);
}

/* FUN_00450ec0: the corridor winds up; both ways out lie across a slanted line */
void spiral_corridor_tick(void)
{
    static const way k_way = { 0x45105e, 0x451064, 0x45106c, 0x4510a0, 0x4510a8 };
    const uint32_t s = SLOT;
    if (++TICKS == 1 && PRACTICE == 0 && VISITED(s) == 0) { VISITED(s) = 1; gc3(0x450f1b, 0x447400u, 3, 5, 1); }
    if (TICKS >= 60) {
        beaten(s);
        const ld dx = -0.87f - (ld)HER_X, dy = 89.72f - (ld)HER_Y, dz = 46.72f - (ld)HER_Z;
        if (!(x87_fsqrt(dz * dz + dy * dy + dx * dx) >= 3.0f)) gc0(0x450fe1, 0x446dd0u);
    }
    if (HER_Y > 150.0f) {
        const ld edge = -1.3f - ((ld)HER_X + 26.0f) * 0.32f;
        if (!(HER_Z >= edge)) {
            if (CLEARED == 0) HER_Z = (float)edge; else on(&k_way, s);
            return;
        }
    }
    if (HER_Y >= 5.0f) return;
    const ld edge = -50.0f - ((ld)HER_Z - 29.0f) * 0.58f;
    if (HER_X >= edge) return;
    if (PRACTICE != 0) HER_X = (float)edge; else go_back(0x45113e, 0x451146, 1);
}

/* FUN_00451d90: no way back */
void waterways_tick(void)
{
    static const way k_way = { 0x451f39, 0x451f3f, 0x451f47, 0x451f75, 0x451f7d };
    const uint32_t s = SLOT;
    if (++TICKS > 120) gc0(0x451dbf, 0x451fc0u);     /* wraiths_kept */
    if (TICKS >= 60) {
        int32_t others = 0;
        for (uint32_t e = 0x580150u; e != 0x5d9150u; e += 2848) {
            const int32_t state = I(e + 4);
            if (state == 2) MARK(0) = 1;             /* somebody was beaten: no secret any more */
            others += state != 0 && !(state == 1 && I(e) == 88);
        }
        if (others == 0) opened(s, 120, 1);
        if (MARK(0) == 0 && !(from_her(100.0f, -302.0f) >= 10.0f) && !(HER_Y >= -23.0f) && !__builtin_islessgreater(HER_Y, FLOOR)) gc0(0x451ec8, 0x446dd0u);
    }
    if (!(HER_X > 112.0f) || HER_Y >= -22.0f) return;
    if (CLEARED == 0) HER_X = 112.0f; else on(&k_way, s);
}

/* FUN_00452740 */
void bug_tomb_tick(void)
{
    static const way k_way = { 0x4528ae, 0x4528b4, 0x4528bc, 0x4528f0, 0x4528f8 };
    const uint32_t s = SLOT;
    if (++TICKS >= 60) {
        beaten(s);
        if (FROM_BACK == 0 && !(from_her(0.0f, 106.0f) >= 5.0f) && HER_Y > 25.0f && HITS == 0) gc0(0x452843, 0x446dd0u);
    }
    if (HER_Z > 116.0f && HER_Y > 0.0f) {
        if (CLEARED == 0) HER_Z = 116.0f; else on(&k_way, s);
        return;
    }
    back(0x452960, 0x452968, -117.0f);
}

/* FUN_004534e0 */
void tempest_path_tick(void)
{
    static const way k_way = { 0x45363e, 0x453644, 0x45364c, 0x453680, 0x453688 };
    const uint32_t s = SLOT;
    if (++TICKS >= 60) {
        beaten(s);
        if (FROM_BACK == 0 && !(from_her(-62.0f, 257.0f) >= 8.0f) && HER_Y > 87.0f && I(0x9b272b4u) < 1800) gc0(0x4535ea, 0x446dd0u);
    }
    if (HER_Z > 287.0f) {
        if (CLEARED == 0) HER_Z = 287.0f; else on(&k_way, s);
        return;
    }
    back_at(0x4536f6, 0x4536fe, -230.0f);
}

/* FUN_0044b350: she walks in (stage 0), then the three come */
void lonely_ship_tick(void)
{
    static const way k_way = { 0x44b461, 0x44b467, 0x44b46f, 0, 0 };
    TICKS++;
    if (stood_still() && !(HER_Z >= -166.0f)) gc0(0x44b383, 0x446dd0u);
    if (PHASE == 0) {
        if (TICKS > 60 && HER_Z > -45.0f) { TICKS = 0; PHASE = 1; }
        return;
    }
    if (TICKS == 1) gc4(0x44b3db, 0x41de00u, 0, 0, bits(2.0f), 46);
    if (TICKS == 20) gc4(0x44b3fa, 0x41de00u, bits(15.6f), 0, bits(-10.0f), 83);
    if (TICKS == 40) gc4(0x44b419, 0x41de00u, bits(-15.0f), 0, bits(-10.0f), 84);
    if (TICKS > 60 && living() == 0) round_over(&k_way);
}

/* FUN_0044cb70 */
void forest_second_tick(void)
{
    static const way k_way = { 0x44cc92, 0x44cc98, 0x44cca0, 0x44cd00, 0x44cd08 };
    const uint32_t s = SLOT;
    if (++TICKS >= 60 && living() == 0) {
        if (I(0x9dbe688u) == 0) {
            I(0x9dbe688u) = 1;
            gc4(0x44cbe6, 0x41de00u, bits(47.0f), bits(-5.0f), bits(34.0f), 24);
            opened(s, 120, 1);
        } else {
            gc0(0x44cc13, 0x446dd0u);
            if (PRACTICE == 0) BEATEN(s) = 1;
        }
    }
    if (HER_Z > 107.0f) {
        if (CLEARED == 0) HER_Z = 107.0f; else go_on(&k_way, s);
        return;
    }
    back_at(0x44cd4a, 0x44cd52, -112.0f);
}

/* the sister (0x9c48bb0: her clip) flies beside her, talks at 191 and is off */
static void sister_talks(uint32_t s, int32_t t)
{
    I(0x9c48c18u) = 2;
    if (t < 190) {
        SCRIPT_PAD = 4;
        if (t >= 170) { gc2(0x44cf6f, 0x46c7d0u, 0x9c48bb0u, 0); return; }
        F(0x9c48c1cu) = (float)((ld)HER_X - 1.0f);
        F(0x9c48c20u) = (float)(x87_fsin((ld)I(0x9c48edcu) * 0.04f) * 0.2f + HER_Y + 2.0f);
        F(0x9c48c24u) = (float)((ld)HER_Z + 6.0f);
        gc2(0x44cf5b, 0x46c7d0u, 0x9c48bb0u, 2);
    } else if (t == 191) {
        if (B(s + 0x37fd) == 0) { gc3(0x44cf9a, 0x447400u, 7, 2, 0); B(s + 0x37fd) = 1; }
    } else if (t < 220) {
        gc2(0x44cfb9, 0x46c7d0u, 0x9c48bb0u, 2);
        F(0x9c48c20u) = (float)((ld)F(0x9c48c20u) - 0.3f);
        F(0x9c48c24u) = (float)((ld)F(0x9c48c24u) + 0.3f);
    } else SCRIPT_PAD = 4;
}
/* FUN_0044ceb0: nobody to beat: down the pit is the way on */
void forest_pit_tick(void)
{
    static const way k_way = { 0x44d02f, 0x44d035, 0x44d03d, 0x44d09c, 0x44d0a4 };
    const uint32_t s = SLOT;
    SCRIPT_PAD = 0;
    TICKS++;
    sister_talks(s, TICKS);
    if (!(HER_Y >= -8.0f)) { go_on(&k_way, s); return; }
    back_at(0x44d0e8, 0x44d0f0, -76.0f);
}

/* FUN_0044d280: the way back leads past the pit, two maps down */
void forest_cave_tick(void)
{
    static const way k_way = { 0x44d382, 0x44d388, 0x44d390, 0x44d3f0, 0x44d3f8 };
    const uint32_t s = SLOT;
    if (++TICKS >= 60) beaten(s);
    if (stood_still()) gc0(0x44d32e, 0x446dd0u);
    if (HER_Z > 256.0f) {
        if (CLEARED == 0) HER_Z = 256.0f; else go_on(&k_way, s);
        return;
    }
    if (HER_Z >= -90.0f) return;
    if (PRACTICE != 0) HER_Z = -90.0f; else go_back(0x44d43c, 0x44d444, 2);
}
