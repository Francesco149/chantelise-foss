/* event.h — small event-scene pieces (dialogue.md; names: leads) */
#pragma once
#include <stdint.h>

uint32_t evt_start_447400(int32_t a, int32_t b, uint32_t c);   /* FUN_00447400: 0x9dbe61c = 0x9b2726c = 0, 0x52a290 = a, 0x52a294 = b,
                                                                * event flag 0x9b2728c = 2, then 0x458b40(c) (its EAX) */
uint32_t evt_45ab70(void);      /* FUN_0045ab70: 0x9e0bb48 = 0, then 0x45ad60(0x9b2726c) (its EAX) */
uint32_t evt_open_45ad60(uint32_t id);   /* FUN_0045ad60: the message font 0x406150, the reset, the script parser 0x45c6e0 (iv/iv%d_%d.ivt); → its EAX */
uint32_t evt_reset_45ac00(void);   /* FUN_0045ac00: characters, message rows, flags; the message rate from the option (16 / 32 / 1024) */
