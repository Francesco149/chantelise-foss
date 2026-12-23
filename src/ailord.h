/* ailord.h — kind 29, Reginald Drisby, the boss of the Rat Hole, who picks up her stones (names: leads): no recorded leg meets it, checked by rhost's --probe.
 * e = the actor's record: what its fields are, src/ai.c */
#pragma once
#include <stdint.h>

void ai_41faa0(uint8_t *e);                     /* FUN_0041faa0 */
void drisby_struck(uint8_t *e);                 /* FUN_0041fa20: a blow: it flinches, or falls for a while */
void stone_taken(void);                         /* FUN_004015f0: map kind 47: the first stone taken from under her aim is told once */
int32_t found_note(uint32_t map, uint32_t n);   /* FUN_00429e10: one more pair in the list of what was found; -> its length */
int32_t found_is(uint32_t map, uint32_t n);     /* FUN_00429e40 */
void kind_38_float_hit(void);                   /* FUN_00446ba0: her fishing float has hit an actor on map kind 38: the hidden chest appears */
