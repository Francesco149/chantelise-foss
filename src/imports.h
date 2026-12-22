/* imports.h — the three system functions the game calls through a jump of the linker's: they go where the exe's import table says */
#pragma once
#include <stdint.h>

uint32_t import_directinput8_create(uint32_t instance, uint32_t version, uint32_t iid, uint32_t out, uint32_t outer);       /* FUN_0047fb60 */
uint32_t import_direct3d_create8(uint32_t version);                                            /* FUN_004c2090 */
uint32_t import_directxfile_create(uint32_t out);                                              /* FUN_004c2096 */
