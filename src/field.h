/* field.h — small field-scene pieces the scene update reaches every tick (names: leads; gates: src/gate.h) */
#pragma once
#include <stdint.h>

uint32_t field_tick(void);      /* FUN_00440690: 0x46dee0, 0x42d050, 0x43a990, 0x40d2e0 (recet lead: scene1_particles_tick),
                                 * then a tail jmp to 0x4405d0 (its EAX) */
uint32_t bubble_tick(void);     /* FUN_004076a0: speech-bubble timers (closes bubble 1 at 180 ticks), then 0x40b0b0 (its EAX) */
uint32_t evt_447490(void);      /* FUN_00447490: if 0x9dbe61c: 0x447400(620, 624, 628) and 0x46e4a0(600, 604, 5ec) */
uint32_t tex_free8(void);       /* FUN_0045fff0: 0x45e2a0(8) = Release every texture record of group 8 (table 0x9e0cf38..0x9e0d1b8;
                                 * recet lead 0x473c0c) */
