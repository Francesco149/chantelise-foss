/* actorrun.h — the field's 128 actors (0x57fd30, 0xb20 bytes each): their tick. Names: leads. */
#pragma once
#include <stdint.h>

void actors_run(void);                             /* FUN_0042d220: wake range, timers, clips, death / AI / movement; then pushes, eye points, falls */
void clips_fade(uint8_t *e, int32_t a, int32_t b, int32_t c, int32_t d);   /* FUN_00420dd0: its four parts to these clips, over 10 ticks */
void ai_422b00(uint8_t *e);                        /* FUN_00422b00: kind 96 (and 42, 43): sinks onto its path's place, sparks round it; dies at 0 */
void notice(int32_t id, int32_t ticks);            /* FUN_0046ec70: the notice asked for, unless one past tick 200 runs */
void actor_sparks(uint32_t site, uint32_t e, int32_t cold, int32_t dark);   /* the sparks round a flying boss, every other tick (+0x394) */
