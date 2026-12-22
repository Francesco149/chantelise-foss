/* maptick.h — what the maps' tick scripts have in common: retail wrote it out in every one of them, the port has it once (caverns.c, rooms.c).
 * A script is called once a tick by map_tick() (fieldsys.c) for the map's kind. Names: leads. */
#pragma once
#include <stdint.h>
#include "gate.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define HER_X F(0x9c48d90u)
#define HER_Y F(0x9c48d94u)
#define HER_Z F(0x9c48d98u)
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define MAP W(0x9b272dcu)
#define KIND W(0x9c5b01cu + 6968u * MAP)
#define PRACTICE I(0x9b272b0u)
#define TICKS I(0x9b27398u)                          /* since the map began */
#define CLEARED I(0x9dbe614u)                        /* nobody is left: the way on is open */
#define FROM_BACK I(0x9dbe610u)                      /* 1: she comes in by the far door */
#define MARK(i) I(0x9dbe6bcu + 4 * (uint32_t)(i))    /* the script's own counters */
#define REACHED(s) B((s) + 0x3a70 + KIND)
#define BEATEN(s) B((s) + 0x3ad4 + KIND)

typedef struct way { uint32_t drawn, warp, back, warp_on, back_on; } way;               /* the call sites of one way on */

static inline int32_t living(void)
{
    int32_t n = 0;
    for (uint32_t e = 0x580154u; e != 0x5d9154u; e += 2848) n += I(e) != 0;
    return n;
}
/* the map is won: the banner for `shown` ticks, `how` it looks */
static inline void opened(uint32_t s, int32_t shown, int32_t how)
{
    if (CLEARED == 0) { CLEARED = how; I(0x9b27404u) = shown; I(0x9b27408u) = 0; }
    if (PRACTICE == 0) BEATEN(s) = 1;
}
static inline void beaten(uint32_t s) { if (living() == 0) opened(s, 120, 1); }
static inline int32_t marks(int32_t n)
{
    int32_t set = 0;
    for (int32_t i = 0; i != n; i++) set += MARK(i) != 0;
    return set;
}
/* a practice round is over: the next room is drawn, or the round ends */
static inline void round_over(const way *w)
{
    if (I(0x9b272b8u) == 1) {
        I(0x9b272bcu)++;
        const uint32_t next = gc0(w->drawn, 0x477510u);
        gc3(w->warp, 0x458c70u, next, 0, 0);
        gc0(w->back, 0x46ea50u);
        FROM_BACK = 0;
    } else if (I(0x9b273ecu) == 0) I(0x9b273ecu) = 1;
}
/* to the next map; `flag`: the warp's third argument */
static inline void on_by(const way *w, uint32_t s, uint32_t flag)
{
    if (PRACTICE != 0) { round_over(w); return; }
    gc3(w->warp_on, 0x458c70u, MAP + 1, 0, flag);
    gc0(w->back_on, 0x46ea50u);
    FROM_BACK = 0;
    REACHED(s) = 1;
}
static inline void on(const way *w, uint32_t s) { on_by(w, s, 0); }
/* the way back at z = edge; in practice it is shut */
static inline void back(uint32_t s1, uint32_t s2, float edge)
{
    if (HER_Z >= edge) return;
    if (PRACTICE != 0) { HER_Z = edge; return; }
    gc3(s1, 0x458c70u, MAP - 1, 0, 0);
    gc0(s2, 0x46ea50u);
    FROM_BACK = 1;
}
