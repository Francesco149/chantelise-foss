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
void player_map_effects(void);                     /* FUN_0046dd40: the map's ambient effects around the player (record +0x1b20..+0x1b30) */
uint32_t actor_move(uint8_t *e, uint32_t i, float dist);   /* FUN_0042c860: ground, speed, push, facing, walls, the leash; -> its tick count */
void actor_think(uint8_t *e);                      /* FUN_0042af80: its kind's AI (or stagger / death), then gravity */
uint32_t actors_clips(void);                       /* FUN_0042a760: the 3D actors' animation clocks -> a vertex frame per part; -> 128 */
void actor_die(uint8_t *e);                        /* FUN_0042b6c0: state 2, by kind: explosions, sounds, the kill list, the drop (0x42c830) */
