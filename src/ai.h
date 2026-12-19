/* ai.h — the actors' per-kind AIs (reached from actor_think) and what they share. Names: leads. e = the 0xb20-byte actor record. */
#pragma once
#include <stdint.h>

uint8_t *model_clip(uint8_t *e, int32_t clip);     /* FUN_0041bae0: cross-fades the 3D model to another clip (2 slots); -> e */
void turn_to_player(uint8_t *e, float step);       /* FUN_0041bbd0: the yaw one step towards the player */
void ai_hopper(uint8_t *e);                        /* FUN_0041e260: kinds 1 13 20 27 40 (51's twin: 0x41e610): hops near the player, shoots */
void ai_41c5f0(uint8_t *e);                        /* FUN_0041c5f0: walks, then by variant a jump shot, a spin jump or a 8-shot volley */
void ai_426f60(uint8_t *e);                        /* FUN_00426f60: kinds 57 (a ring of walkers), 60 (the last stage's) and others */
void ai_427130(uint8_t *e);                        /* FUN_00427130: kind 30: stands, its yaw by variant */
void ai_427190(uint8_t *e);                        /* FUN_00427190: waits, then flies off in a circle once the player is within 10 */
void ai_41c470(uint8_t *e);                        /* FUN_0041c470: kinds 11 12: wanders by the player in small hops (12: quicker) */
void ai_41cc80(uint8_t *e);                        /* FUN_0041cc80: kinds 41 42 43: a flyer trailing particles, charges; variant 2 keeps to its home */
void ai_41e840(uint8_t *e);                        /* FUN_0041e840: kinds 0 39 45 74 75 86: circles the player, volleys; kind 45: a group of three, one of them solid (lead) */
void ai_41ec20(uint8_t *e);                        /* FUN_0041ec20: kinds 44 76 77: circles the player, fades in and out, shoots */
void ai_41f650(uint8_t *e);                        /* FUN_0041f650: kind 18: a flyer, dives; variant 2 keeps to its home */
void ai_425da0(uint8_t *e);                        /* FUN_00425da0: kind 14: creeps, then a 4-shot volley */
void ai_425fb0(uint8_t *e);                        /* FUN_00425fb0: kinds 22..25: faces the player, guards within 10, one shot */
void ai_426450(uint8_t *e);                        /* FUN_00426450: kinds 36 78: five shots near, a fan of three beyond 12 */
void ai_426a50(uint8_t *e);                        /* FUN_00426a50: kind 2: circles the player, one lunging shot */
void ai_427600(uint8_t *e);                        /* FUN_00427600: kind 3 (variant 0): the same with another shot, + states 2 / 3: down, up again (lead) */
