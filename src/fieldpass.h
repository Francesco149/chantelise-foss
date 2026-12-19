/* fieldpass.h — passes of the field's frame: picture sheets (the party, flat actors), the party and the actors, the objects (names: leads) */
#pragma once
#include <stdint.h>

void sheet_draw(uint32_t anim, int32_t sheet, int32_t tex, uint32_t at, uint32_t colour);   /* FUN_004346d0: one picture out of 8 x 8 cells, two triangles each */
void party_draw(void);                    /* FUN_00432330: the party's sheets and their weapons, then every actor with a model (0x431ad0) */
void objects_draw(int32_t pass);          /* FUN_00433a60: the map's objects of one pass: the animated ones, then the still ones by material */
