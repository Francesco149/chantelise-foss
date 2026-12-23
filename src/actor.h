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
uint32_t killed_add(uint32_t map, uint32_t row);      /* FUN_0042c830: one more killed (map, number in its rows: +0xab0), the list at 0x5dbc24; -> its length */
int32_t stone_colour(void);                        /* FUN_004383c0: a stone's colour: a random 0..3, every other stone that of an emblem she wears */
int32_t bits_spawn(uint32_t own, uint32_t x, uint32_t y, uint32_t z, uint32_t kind, int32_t n, float k);   /* FUN_00446880: n bouncing pickups
                                                    * from the 512 at 0x9cd2808 (floats raw); -> how many */
void kill_401540(void);                            /* FUN_00401540: map kinds 43 10 26: every 15th kill 0x46ec70(243, 180) */
void kill_4011a0(void);                            /* FUN_004011a0: map kind 6: every 2nd 0x46ec70(206, 180) */
uint8_t *actor_slot(void);                         /* FUN_0041b8b0: a free record of the 128, reset; 0: none */
double actor_hp_scale(void);                       /* FUN_0041b7e0: the map's hp factor, 1 .. 2.5 (returned in st0) */
uint8_t *actor_spawn(uint32_t x, uint32_t y, uint32_t z, int32_t kind);   /* FUN_0041de00: a new actor there (floats raw), its home there; -> it, 0 */
