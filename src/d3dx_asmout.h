/* d3dx_asmout.h — the half of D3DX 8.1's shader assembler that writes: the grammar's action, register names, masks, swizzles, debug tokens and the two
 * containers the assembler keeps them in (src/d3dx_asmout.c). The reading half (lexer, parser, driver) is retail's and calls these. */
#pragma once
#include "d3dx.h"

/* the grammar's rules as the parser numbers them for the action (docs/findings/d3dx-map.md "The grammar's rules") */
enum {
    DX_RULE_VERSION_VS = 4, DX_RULE_VERSION_PS = 5,
    DX_RULE_DEF = 10,
    DX_RULE_OP0 = 13, DX_RULE_OP1, DX_RULE_OP2, DX_RULE_OP3, DX_RULE_OP4,     /* an instruction of 0 .. 4 parameters */
    DX_RULE_DEST, DX_RULE_DEST_MASK,
    DX_RULE_SOURCE, DX_RULE_NEGATE, DX_RULE_COMPLEMENT,
    DX_RULE_PARAM, DX_RULE_PARAM_SWIZZLE,
    DX_RULE_REGISTER, DX_RULE_REGISTER_INDEXED,
    DX_RULE_INDEX_A0, DX_RULE_INDEX_NUMBER, DX_RULE_INDEX_A0_MORE, DX_RULE_INDEX_NUMBER_MORE,
    DX_RULE_DEF_KEYWORD = 31,
    DX_RULE_OPCODE_FIRST = 32, DX_RULE_OPCODE_LAST = 41,                       /* even: the opcode; odd: with `+` before it */
    DX_RULE_CONSTANT_INT = 42, DX_RULE_CONSTANT_PLUS_INT = 43, DX_RULE_CONSTANT_MINUS_INT = 44,
    DX_RULE_CONSTANT_MINUS_FLOAT = 47,
    DX_RULE_NAME = 48, DX_RULE_INT = 49, DX_RULE_FLOAT = 50
};

uint32_t dx_write_mask(dx_assembler *self, const char *text);
uint32_t dx_swizzle(dx_assembler *self, const char *text);
uint32_t dx_register(dx_assembler *self, char *name, uint32_t index, uint32_t relative);
void dx_debug_source(dx_assembler *self);
void dx_debug_line(dx_assembler *self);
void dx_asm_rule(dx_assembler *self, uint32_t rule);

dx_stack *dx_stack_ctor(dx_stack *self);
void dx_stack_dtor(dx_stack *self);
uint32_t dx_stack_push(dx_stack *self, uint32_t value);
uint32_t dx_stack_pop(dx_stack *self, uint32_t *value);
uint32_t dx_stack_take_error(dx_stack *self);
dx_strings *dx_strings_ctor(dx_strings *self);
void dx_strings_dtor(dx_strings *self);
uint32_t dx_strings_push(dx_strings *self, const char *text);
