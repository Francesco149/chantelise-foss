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
void ai_41bce0(uint8_t *e);                        /* FUN_0041bce0: kind 28: wanders by its home, a shot each hop; splashes at the water's edge */
void ai_41bec0(uint8_t *e);                        /* FUN_0041bec0: kind 52: dashes about its home, one in three at the player */
void ai_428680(uint8_t *e);                        /* FUN_00428680: kind 3 (the other variants): leaps round the player, every 4th time a lunge */
void ai_428970(uint8_t *e);                        /* FUN_00428970: kinds 38 85: 0x427600's walker, lying in wait first (state 10) */
void ai_41f380(uint8_t *e);                        /* FUN_0041f380: kind 55: circles like 0x41ec20, never shoots */
void ai_41c0c0(uint8_t *e);                        /* FUN_0041c0c0: kinds 50 54: swings to and fro, backs off, leaps at the player */
void ai_426800(uint8_t *e);                        /* FUN_00426800: kinds 21 87 88 89: weaves about, pounces; can be held (state 2) */
void ai_426c70(uint8_t *e);                        /* FUN_00426c70: kind 53: circles at 12, draws back, rushes */
void ai_426ef0(uint8_t *e);                        /* FUN_00426ef0: kind 73: grows in over 20 ticks */
void ai_41e610(uint8_t *e);                        /* FUN_0041e610: kind 51: hovers about its home, five shots */
void ai_41df10(uint8_t *e);                        /* FUN_0041df10: kind 19: hops; by turns spawns kind-20 hoppers or leaps */
void ai_428d60(uint8_t *e);                        /* FUN_00428d60: kind 8: comes up and goes by the stage clock */
void ai_429410(uint8_t *e);                        /* FUN_00429410: kind 7: the same, with its landing and take-off (variant 2: FUN_00428e90) */
void ai_4290d0(uint8_t *e);                        /* FUN_004290d0: kind 56: a part by variant, on the stage clock */
void ai_4295a0(uint8_t *e);                        /* FUN_004295a0: kind 4: the golem */
double turn_towards(float a, float want, float step);   /* FUN_0046c890: a, one step towards want the short way, in -pi .. pi (st0) */
void golem_brood(void);                            /* FUN_00429d00: kind-11 hoppers until 8 actors live */
void ai_424c00(uint8_t *e);                        /* FUN_00424c00: kind 34: the crab */
void ai_41d2e0(uint8_t *e);                        /* FUN_0041d2e0: kinds 46 83 84: three flying bosses (leads) */
void ai_421040(uint8_t *e);                        /* FUN_00421040: the jelly (lead): two arms sweep; down once both are gone */
void ai_4278c0(uint8_t *e);                        /* FUN_004278c0: eats pickups and attacks by their kind, else slashes */
void ai_422db0(uint8_t *e);                        /* FUN_00422db0: kinds 63 64: the Archdevil's hands, with a joint attack (0x423ff0 calls it) */
void ai_423ff0(uint8_t *e);                        /* FUN_00423ff0: kind 62, the Archdevil's body (65: its part) */
void ai_423800(uint8_t *e);                        /* FUN_00423800: kind 69 and its arms 70 71 (72: its part) */
void ai_4217e0(uint8_t *e);                        /* FUN_004217e0: kinds 47 90 93: the wyvern */
