/* skinforms.h — the skinned mesh in its three other forms (this card's is the shader's, src/skinning.c), the movie let go (names: leads).
 * self = the model, mesh = its mesh container; -> an HRESULT. Checked by rhost's --probe with made-up D3DX objects */
#pragma once
#include <stdint.h>

uint32_t skin_blended(uint32_t self, uint32_t mesh);    /* FUN_00403a80: fixed vertex blending; what needs too many matrices goes to software */
uint32_t skin_shader(uint32_t self, uint32_t mesh);     /* FUN_00403bb0: a palette of up to 28 */
uint32_t skin_indexed(uint32_t self, uint32_t mesh);    /* FUN_00403cf0: indexed blending */
uint32_t skin_software(uint32_t self, uint32_t mesh);   /* FUN_00403e00: the processor's: an attribute table, room for the bones */
uint32_t draw_indexed(uint32_t self, uint32_t mesh);    /* FUN_00404e40 */
uint32_t draw_software(uint32_t self, uint32_t mesh);   /* FUN_00404fd0 */
void reset_457c20(void);                                /* FUN_00457c20 */
uint32_t game_window(void);                             /* FUN_0040b3a0 */
void movie_free(void);                                  /* FUN_0040b550 */
void font_free(uint32_t self);                          /* FUN_00406130 */
