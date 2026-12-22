/* d3dx_asmin.h — the half of D3DX 8.1's shader assembler that reads: D3DXAssembleShader, the assembler's construction, the lexer, the opcode words,
 * the byacc parser and the driver that puts the result together; also `def`, the error list and the buffer it is handed out in (src/d3dx_asmin.c).
 * The grammar's action and the containers are src/d3dx_asmout.h. */
#pragma once
#include "d3dx.h"

/* what the lexer hands the parser besides the characters themselves and 0, the end */
enum {
    DX_TOK_VS = 257, DX_TOK_PS, DX_TOK_DEF,
    DX_TOK_OP0, DX_TOK_OP1, DX_TOK_OP2, DX_TOK_OP3, DX_TOK_OP4,     /* an opcode, by the number of its parameters */
    DX_TOK_IDENTIFIER, DX_TOK_INT, DX_TOK_FLOAT,
    DX_TOK_END                                                       /* once, behind the last byte */
};

uint32_t dx_assemble_shader(uint32_t source, uint32_t length, uint32_t flags, uint32_t *constants, uint32_t *code, uint32_t *errors);
dx_assembler *dx_assembler_ctor(dx_assembler *self);
void dx_assembler_dtor(dx_assembler *self);
uint32_t dx_asm_assemble(dx_assembler *self, uint32_t source, uint32_t length, const char *file, uint32_t line, uint32_t flags, uint32_t *constants,
                         uint32_t *code, uint32_t *errors);
uint32_t dx_asm_classify(dx_assembler *self);
int32_t dx_asm_lex(dx_assembler *self);
uint32_t dx_asm_parse(void);
void dx_asm_def(dx_assembler *self, uint32_t constant, const uint32_t value[4]);
uint32_t dx_asm_error(dx_assembler *self, const char *format, uint32_t arguments);
uint32_t dx_asm_errors_buffer(dx_strings *self, uint32_t *buffer);
