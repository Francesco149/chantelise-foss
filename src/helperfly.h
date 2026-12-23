/* helperfly.h — how her four helpers fly and strike, her voice at a charged blow, a fish put in the water (names: leads). No recorded leg meets them:
 * checked by rhost's --probe. r = the helper's record: what its fields are, src/hertick.c */
#pragma once
#include <stdint.h>

void helper_3(uint32_t r);     /* FUN_00470750: floats beside her, swaying */
void helper_1(uint32_t r);     /* FUN_00470930: keeps close before her */
void helper_0(uint32_t r);     /* FUN_00470b20: circles ahead of her */
void helper_2(uint32_t r);     /* FUN_00470db0: darts from point to point */
void charge_voice(void);       /* FUN_00471210: one of her shouts at random */
void fish_put(uint32_t x, uint32_t y, uint32_t z, uint32_t kind);   /* FUN_00443960: in the first free place of eight, near x, y, z, where the bed is deep enough */
