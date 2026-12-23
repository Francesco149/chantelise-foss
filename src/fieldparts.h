/* fieldparts.h — the field's small parts: the first map's lessons, chests, hidden notices, what actors do when struck (names: leads) */
#pragma once
#include <stdint.h>

void lesson_next(void);                   /* FUN_0044b520 */
void lesson_talked(void);                 /* FUN_0044b550: steps 9, 11: her spell slot full enough */
void lesson_cleared(void);                /* FUN_0044b5b0: steps 8, 10: nothing left lying about */
void lesson_0(void);                      /* FUN_0044b610 */
void lesson_1(void);                      /* FUN_0044b640 */
void lesson_2(void);                      /* FUN_0044b670 */
void lesson_3(void);                      /* FUN_0044b6a0: for 60 ticks */
void lesson_4(void);                      /* FUN_0044b6e0 */
void lesson_5(void);                      /* FUN_0044b710 */
void lesson_6(void);                      /* FUN_0044b740 */
void lying_taken(void);                   /* FUN_0046e9d0: the thing she stands at: a stone into the row of six, else pickup_take */
void pair_clip(uint32_t rec, uint32_t clip);       /* FUN_0046fb00: a record's clip pair: to the other side with this clip */
void light_hit(int32_t from);             /* FUN_00471060: the last fight's light (kind 62) struck, by side */
void thrown_tick(uint32_t rec);           /* FUN_00471170: thrown off, turning, slowly falling */
void marks_stood(void);                   /* FUN_00446ad0: map kinds 3, 10: where she stands counts */
void name_show(uint32_t ticks, uint32_t kind);     /* FUN_00407670: not in a round against lords */
void bubble_at(uint32_t x, uint32_t y);   /* FUN_00407770 */
int32_t bubble_read(void);                /* FUN_00407790: all its letters out */
uint32_t field_9dbe614(void);             /* FUN_00447d80 */
void summon_count(void);                  /* FUN_004566c0 */
void clear_9e6f6e8(void);                 /* FUN_004678b0 */
void hidden_4(void);                      /* FUN_004011f0: hidden notices, by map kind and a count */
void hidden_23(void);                     /* FUN_00401240 */
void hidden_14_15(void);                  /* FUN_004012e0 */
void hidden_12(void);                     /* FUN_00401380 */
void hidden_44(void);                     /* FUN_004015a0 */
void clip_to(uint32_t e, uint32_t clip);  /* FUN_0041bb30: an actor's clip pair to this clip, from its start */
void jelly_arm(uint32_t e, int32_t side); /* FUN_00420f00 */
void jelly_struck(uint32_t e);            /* FUN_00420f70 */
void wyvern_struck(uint32_t e);           /* FUN_00421740 */
void crab_struck(uint32_t e);             /* FUN_00424b70 */
int32_t held_by(uint32_t e);              /* FUN_00429dc0: how many entries of the 1024 at 0x5dbc24 are its; 0 when no end is found */
void still_struck(uint32_t e);            /* FUN_004237f0 */
int32_t barrel_holds(int32_t barrel);     /* FUN_00438360: what barrel `barrel` holds, by map kind; -1: not listed */
int32_t lying_put(uint32_t unused, uint32_t x, uint32_t y, uint32_t z, uint32_t kind);   /* FUN_00446760: -> its place; -1: all 512 taken */
uint32_t found_before(int32_t kind);      /* FUN_00446d70: this map kind's chest, in the save */
void built_chest_opened(void);            /* FUN_00446da0: the chest built into the map (object kind 7) stays open */
void warp_arm(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f);   /* FUN_00447440 */
void shade_fell(const int32_t *e);        /* FUN_004554f0: map kind 37: kinds 61, 58, 60 each a mark */
void shop_open(uint32_t kind);            /* FUN_00479510 */
void chest_opened(uint32_t e);            /* FUN_00437ef0: what jumps out of it */
