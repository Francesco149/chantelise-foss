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
