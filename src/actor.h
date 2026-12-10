/* actor.h — the field's actors: animation records, the player's per-tick tail, the actor (enemy / object) loop.
 * Names: leads (read from the code; field-state.md has the player's confirmed fields). */
#pragma once
#include <stdint.h>

/* one animation player (the player has three: body, 2 overlays) */
typedef struct anim_rec {
    int32_t state;      /* row of the character's animation table */
    int32_t w1;
    int32_t t;          /* ticks in this frame */
    int32_t total;      /* ticks in this state */
    int32_t frame;
    int32_t want;       /* the state asked for last */
} anim_rec;

anim_rec *anim_set(anim_rec *a, int32_t state);    /* FUN_0046c7d0: restarts on a new state (state 1: always); → a */
anim_rec *anim_step(anim_rec *a, int32_t chr);     /* FUN_0046c800: one tick; end codes 1023 hold the last frame, −1 loop; → a */
void player_tail(void);                            /* FUN_0046dee0: 0x46dd40, 3 animations, gravity / ground, Chante follows */
uint32_t actors_tick(void);                        /* FUN_0042d050: the 128 actors of 0x57fd30, then 0x42a760 (its EAX) */
