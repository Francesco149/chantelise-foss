/* d3dx_asmout.c — src/d3dx_asmout.h
 *
 * The assembler is a byacc parser whose action is one function with the rule's number. The rules hand their results on through the object's stacks:
 * names wait as copies of their text (with the line each was read on), numbers as DWORDs, parameters as the finished tokens of the shader format.
 * An instruction is written when its rule is reduced: the opcode token, then the parameters, popped and pushed again in order. The code goes on a
 * stack of its own, the constants of `def` on another; the driver puts the two together when the text is done.
 *
 * An error does not stop anything: it is added to the list, `failed` is set and the rule goes on, so a token is still pushed. */
#include "d3dx_asmout.h"
#include "gate.h"
#include "x87.h"
#include <string.h>

#define P(x) ((uint32_t)(uintptr_t)(x))
#define NEW(site, n) gc1(site, 0x4c2132u, n)                              /* operator new, delete */
#define DELETE(site, p) gc1(site, 0x4c20ecu, p)
#define ERROR(site, self, format) gc2(site, 0x496e91u, P(self), format)   /* (assembler, printf format, ..): adds to the list */
/* the C runtime's */
#define ISALPHA(c) gc1(0x49783f, 0x4c407fu, (uint32_t)(int32_t)(signed char)(c))
#define ISDIGIT(c) gc1(0x49785d, 0x4c40adu, (uint32_t)(int32_t)(signed char)(c))
#define ATOI(site, text) gc1(site, 0x4c28ebu, P(text))

/* parameter tokens (D3DSP_* of the shader format) */
#define TOKEN_PARAMETER 0x80000000u
#define NUMBER_MASK 0x00001fffu
#define RELATIVE 0x00002000u                                              /* c[a0.x + n] */
#define SWIZZLE_MASK 0x00ff0000u
#define SWIZZLE_NONE 0x00e40000u                                          /* .xyzw */
#define WRITE_MASK 0x000f0000u
#define MODIFIER_MASK 0x0f000000u
#define MOD_NEGATE 0x01000000u
#define MOD_BIAS 0x02000000u
#define MOD_BIAS_NEGATE 0x03000000u
#define MOD_SIGN 0x04000000u                                              /* _bx2 */
#define MOD_SIGN_NEGATE 0x05000000u
#define MOD_COMPLEMENT 0x06000000u
#define MOD_X2 0x07000000u
#define MOD_X2_NEGATE 0x08000000u
#define MOD_DZ 0x09000000u
#define MOD_DW 0x0a000000u
#define TYPE_MASK 0x70000000u
#define TYPE_TEMP 0x00000000u
#define TYPE_INPUT 0x10000000u
#define TYPE_CONST 0x20000000u
#define TYPE_ADDRESS 0x30000000u                                          /* a0 in a vertex shader, t# in a pixel shader */
#define TYPE_RASTOUT 0x40000000u                                          /* oPos, oFog, oPts: numbers 0 .. 2 */
#define TYPE_ATTROUT 0x50000000u
#define TYPE_TEXOUT 0x60000000u
#define A0_X (TOKEN_PARAMETER | TYPE_ADDRESS)                             /* a0.x: swizzle all x */
#define OPCODE_SUB 3u
#define OPCODE_ADD 2u
#define COISSUE 0x40000000u
#define PS_1_4 0xffff0104u

/* ---- the containers ---- */

/* FUN_004a5143 (also the constructor of the lock of the texture code, dx_lock) */
dx_stack *dx_stack_ctor(dx_stack *self)
{
    self->items = 0;
    self->count = 0;
    self->room = 0;
    self->error = 0;
    return self;
}

/* FUN_004a5153: the pointer stays */
void dx_stack_dtor(dx_stack *self)
{
    if (self->items) DELETE(0x4a515a, self->items);
}

/* FUN_004a5161: 16 places more when full */
uint32_t dx_stack_push(dx_stack *self, uint32_t value)
{
    if (self->count == self->room) {
        uint32_t bigger = NEW(0x4a5175, self->room * 4 + 0x40);
        if (!bigger) return self->error = DX_E_OUTOFMEMORY;
        if (self->items) {
            memcpy((void *)(uintptr_t)bigger, (const void *)(uintptr_t)self->items, (size_t)(self->count * 4));
            DELETE(0x4a51ab, self->items);
        }
        self->room += 16;
        self->items = bigger;
    }
    ((uint32_t *)(uintptr_t)self->items)[self->count] = value;
    self->count++;
    return 0;
}

/* FUN_004a51cf: empty: 0 to the caller and E_FAIL, also kept in the stack. `value` may be null */
uint32_t dx_stack_pop(dx_stack *self, uint32_t *value)
{
    if (self->count == 0) {
        if (value) *value = 0;
        return self->error = DX_E_FAIL;
    }
    self->count--;
    if (value) *value = ((const uint32_t *)(uintptr_t)self->items)[self->count];
    return 0;
}

/* FUN_004a5203 */
uint32_t dx_stack_take_error(dx_stack *self)
{
    uint32_t error = self->error;
    self->error = 0;
    return error;
}

/* FUN_004a520b */
dx_strings *dx_strings_ctor(dx_strings *self)
{
    self->s.items = 0;
    self->s.count = 0;
    self->s.room = 0;
    self->s.error = 0;
    self->characters = 0;
    return self;
}

/* FUN_004a521e: the texts left in it, then the array */
void dx_strings_dtor(dx_strings *self)
{
    if (!self->s.items) return;
    for (uint32_t i = 0; i < self->s.count; i++) {
        uint32_t text = ((const uint32_t *)(uintptr_t)self->s.items)[i];
        if (text) DELETE(0x4a5238, text);
    }
    DELETE(0x4a5246, self->s.items);
}

/* FUN_004a524f: a copy of the text (null stays null). Popped with dx_stack_pop, which leaves `characters` as it was */
uint32_t dx_strings_push(dx_strings *self, const char *text)
{
    if (self->s.count == self->s.room) {
        uint32_t bigger = NEW(0x4a5265, self->s.room * 4 + 0x40);
        if (!bigger) return self->s.error = DX_E_OUTOFMEMORY;
        if (self->s.items) {
            memcpy((void *)(uintptr_t)bigger, (const void *)(uintptr_t)self->s.items, (size_t)(self->s.count * 4));
            DELETE(0x4a528f, self->s.items);
        }
        self->s.room += 16;
        self->s.items = bigger;
    }
    uint32_t copy = 0;
    if (text) {
        uint32_t length = (uint32_t)strlen(text);
        copy = NEW(0x4a52b6, length + 1);
        if (!copy) return self->s.error = DX_E_OUTOFMEMORY;
        memcpy((void *)(uintptr_t)copy, text, length);
        ((char *)(uintptr_t)copy)[length] = 0;
        self->characters += length;
    }
    ((uint32_t *)(uintptr_t)self->s.items)[self->s.count] = copy;
    self->s.count++;
    return 0;
}

/* ---- names ---- */

/* FUN_004976de: ".xyzw" or ".rgba", each at most once and in that order; no text: all four */
uint32_t dx_write_mask(dx_assembler *self, const char *text)
{
    if (!text || !*text) return WRITE_MASK;
    uint32_t mask = 0;
    int last = -1;
    for (const char *p = text; *p; p++) {
        int component;
        switch (*p) {
        case 'r': case 'x': component = 0; break;
        case 'g': case 'y': component = 1; break;
        case 'b': case 'z': component = 2; break;
        case 'a': case 'w': component = 3; break;
        default: goto invalid;
        }
        if (component <= last) goto invalid;
        last = component;
        mask |= 0x10000u << component;
    }
    return mask;
invalid:
    gc3(0x497766, 0x496e91u, P(self), 0x4d7aa8u, P(text));               /* "invalid mask '%s'" */
    self->failed = 1;
    return 0;
}

/* FUN_00497787: up to four of xyzw / rgba, the last one repeated to four; no text: .xyzw */
uint32_t dx_swizzle(dx_assembler *self, const char *text)
{
    if (!text || !*text) return SWIZZLE_NONE;
    uint32_t swizzle = 0, component = 0;
    const char *p = text;
    for (uint32_t shift = 16; shift < 24; shift += 2) {
        if (*p) {
            switch (*p) {
            case 'r': case 'x': component = 0; break;
            case 'g': case 'y': component = 1; break;
            case 'b': case 'z': component = 2; break;
            case 'a': case 'w': component = 3; break;
            default: goto invalid;
            }
            p++;
        }
        swizzle |= component << shift;
    }
    if (!*p) return swizzle;
invalid:
    gc3(0x4977e9, 0x496e91u, P(self), 0x4d7abcu, P(text));               /* "invalid swizzle '%s'" */
    self->failed = 1;
    return 0;
}

/* FUN_00497828: a register's name to its parameter token without bit 31: letters say the kind, digits the number; a pixel shader's may end in a source
 * modifier. `relative`: the name stood before brackets, `index` is what was in them. A name that is accepted without brackets is left cut off at
 * its number (the caller frees it next). Odd: "r_bias" is r0 with a bias, the number being atoi of what follows the letters */
uint32_t dx_register(dx_assembler *self, char *name, uint32_t index, uint32_t relative)
{
    char *digits = name;
    while (*digits && ISALPHA(*digits)) digits++;
    char *rest = digits;
    while (*rest && ISDIGIT(*rest)) rest++;

    uint32_t has_number = *digits != 0, number = 0, modifier = 0, in_range = 1;
    if (self->pixel_shader && *rest == '_') {
        if (!strcmp(rest, "_bias")) { modifier = MOD_BIAS; rest += 5; }
        else if (!strcmp(rest, "_bx2")) { modifier = MOD_SIGN; rest += 4; }
        else if (!strcmp(rest, "_x2")) { modifier = MOD_X2; rest += 3; }
        else if (!strcmp(rest, "_dz") || !strcmp(rest, "_db")) { modifier = MOD_DZ; rest += 3; }
        else if (!strcmp(rest, "_dw") || !strcmp(rest, "_da")) { modifier = MOD_DW; rest += 3; }
    }
    if (has_number) {
        number = ATOI(0x49794a, digits);
        if (number & ~NUMBER_MASK) in_range = 0;
    }

    if (!*rest && in_range) {
        if (!relative) {
            char saved = *digits;
            *digits = 0;
            if (self->pixel_shader) {
                if (has_number) {
                    if (!strcmp(name, "v")) return modifier | number | TYPE_INPUT;
                    if (!strcmp(name, "r")) return modifier | number | TYPE_TEMP;
                    if (!strcmp(name, "c")) return modifier | number | TYPE_CONST;
                    if (!strcmp(name, "t")) return modifier | number | TYPE_ADDRESS;
                }
            } else if (!has_number) {
                if (!strcmp(name, "oPos")) return TYPE_RASTOUT | 0;
                if (!strcmp(name, "oPts")) return TYPE_RASTOUT | 2;
                if (!strcmp(name, "oFog")) return TYPE_RASTOUT | 1;
            } else {
                if (!strcmp(name, "v")) return number | TYPE_INPUT;
                if (!strcmp(name, "r")) return number;
                if (!strcmp(name, "c")) return number | TYPE_CONST;
                if (!strcmp(name, "a")) return number | TYPE_ADDRESS;
                if (!strcmp(name, "oD")) return number | TYPE_ATTROUT;
                if (!strcmp(name, "oT")) return number | TYPE_TEXOUT;
            }
            *digits = saved;
        } else if (!strcmp(name, "c") && !has_number) {
            return modifier | index | TYPE_CONST;
        }
    }

    if (!relative) gc3(0x497b78, 0x496e91u, P(self), 0x4d7b14u, P(name));                 /* "invalid register '%s'" */
    else if (index & RELATIVE) gc4(0x497bab, 0x496e91u, P(self), 0x4d7af0u, P(name), index & NUMBER_MASK);      /* "… '%s[a0.x + %d]'" */
    else gc4(0x497bab, 0x496e91u, P(self), 0x4d7ad4u, P(name), index & NUMBER_MASK);                            /* "… '%s[%d]'" */
    self->failed = 1;
    return 0;
}

/* ---- tokens ---- */

static void push_at(uint32_t site, dx_assembler *self, int stack, uint32_t value)
{
    gct1(site, 0x4a5161u, P(&self->stacks[stack]), value);
}
static void emit(uint32_t site, dx_assembler *self, uint32_t token)
{
    push_at(site, self, DX_ASM_CODE, token);
    self->code_bytes += 4;
}

/* a comment token carrying `tag` and the bytes, the last DWORD filled with zeros. Its length (bits 16 .. 30, in DWORDs) counts the tag.
 * site: retail's four calls, for the header, the tag, the whole DWORDs, the rest */
static uint32_t emit_comment(dx_assembler *self, const uint32_t site[4], uint32_t tag, const uint8_t *bytes, uint32_t n)
{
    emit(site[0], self, ((((n + 3) >> 2) + 1) << 16 & 0x7fff0000u) | 0xfffeu);
    emit(site[1], self, tag);
    for (; n >= 4; n -= 4, bytes += 4) {
        uint32_t four;
        memcpy(&four, bytes, 4);
        emit(site[2], self, four);
    }
    if (n) {
        uint32_t last = 0;
        memcpy(&last, bytes, n);
        emit(site[3], self, last);
    }
    return n;                                             /* bytes of the last, partial DWORD */
}

/* FUN_00497c72: with debug information and no file name given, the whole source text goes into the code. Retail then adds a zero DWORD after a last
 * part of exactly four bytes: never, it is at most three */
void dx_debug_source(dx_assembler *self)
{
    if (!self->debug) return;
    static const uint32_t site[4] = { 0x497cb8, 0x497cc5, 0x497ce3, 0x497d1e };
    if (emit_comment(self, site, 0x54584554u /* 'TEXT' */, (const uint8_t *)(uintptr_t)self->source, self->end - self->source) == 4)
        emit(0x497d39, self, 0);
}

/* FUN_00497d48: before an instruction's tokens; also where the statement's line is kept */
void dx_debug_line(dx_assembler *self)
{
    self->statement_line = self->line;
    if (!self->debug) {
        self->debug_line = self->line;
        return;
    }
    if (strcmp(self->debug_file, self->file)) {
        static const uint32_t site[4] = { 0x497de5, 0x497df1, 0x497e11, 0x497e4d };
        emit_comment(self, site, 0x454c4946u /* 'FILE' */, (const uint8_t *)self->file, (uint32_t)strlen(self->file) + 1);
        const char *from = self->file;
        char *to = self->debug_file;
        while ((*to++ = *from++) != 0) { }
    }
    if (self->debug_line != self->line) {
        push_at(0x497e89, self, DX_ASM_CODE, 0x2fffeu);
        push_at(0x497e95, self, DX_ASM_CODE, 0x454e494cu /* 'LINE' */);
        push_at(0x497ea2, self, DX_ASM_CODE, self->line);
        self->code_bytes += 12;
        self->debug_line = self->line;
    }
}

/* ---- the grammar's action ---- */

static uint32_t pop(dx_assembler *self, int stack)
{
    uint32_t value;
    dx_stack_pop(&self->stacks[stack], &value);
    return value;
}
/* retail's push that most rules jump to */
static void push(dx_assembler *self, int stack, uint32_t value)
{
    push_at(0x498bfd, self, stack, value);
}
/* the next name and, into error_line, the line it was read on: errors about it name that line */
static char *pop_name(dx_assembler *self)
{
    uint32_t text;
    dx_stack_pop(&self->names.s, &text);
    dx_stack_pop(&self->stacks[DX_ASM_LINES], &self->error_line);
    self->use_error_line = 1;
    return (char *)(uintptr_t)text;
}
static int is_constant_in_ps14(const dx_assembler *self, uint32_t token)
{
    return self->version == PS_1_4 && (token & TYPE_MASK) == TYPE_CONST;
}
static void push_float(dx_assembler *self, float value)
{
    union { float f; uint32_t u; } bits = { value };
    push(self, DX_ASM_FLOATS, bits.u);
}

static void rule_version(dx_assembler *self, int pixel)
{
    uint32_t minor = pop(self, DX_ASM_INTS), major = pop(self, DX_ASM_INTS);
    if ((major | minor) & ~0xffu) {
        ERROR(0x49842e, self, 0x4d7d70u);                                /* "invalid version" */
        return;
    }
    self->pixel_shader = (uint32_t)pixel;
    self->version = (pixel ? 0xffff0000u : 0xfffe0000u) | major << 8 | minor;
    self->statement_line = self->line;
}

/* `def c#, x, y, z, w` */
static void rule_def(dx_assembler *self)
{
    uint32_t constant = pop(self, DX_ASM_PARAMS), value[4];
    for (int i = 3; i >= 0; i--) value[i] = pop(self, DX_ASM_FLOATS);
    uint32_t arguments[2] = { constant, P(value) };
    g_gate.call(0x4984df, 0x497bc9u, P(self), 2, arguments);             /* thiscall: the `def` token and its four values */
}

/* an instruction: the parameters stand destination first on their stack, the opcode under its modifiers (shift, saturate: part of the destination) */
static void rule_instruction(dx_assembler *self, int parameters)
{
    uint32_t parameter[4];
    for (int i = parameters - 1; i >= 0; i--) parameter[i] = pop(self, DX_ASM_PARAMS);
    uint32_t modifiers = pop(self, DX_ASM_OPCODES), opcode = pop(self, DX_ASM_OPCODES);
    if (parameters == 3 && !self->pixel_shader && (opcode & 0xffffu) == OPCODE_SUB) {   /* vertex shaders: sub is add of the negated */
        parameter[2] ^= MOD_NEGATE;
        opcode = (opcode & 0xffff0000u) | OPCODE_ADD;
    }
    if (parameters) parameter[0] |= modifiers;
    static const uint32_t site[5][5] = {                  /* retail has a rule for each count, so a call for each push */
        { 0x498508 }, { 0x498546, 0x498554 }, { 0x49859f, 0x4985ad, 0x4985b7 }, { 0x498638, 0x498646, 0x498650, 0x49865a },
        { 0x4986bb, 0x4986c9, 0x4986d3, 0x4986dd, 0x4986e7 } };
    push_at(site[parameters][0], self, DX_ASM_CODE, opcode);
    for (int i = 0; i < parameters; i++) push_at(site[parameters][i + 1], self, DX_ASM_CODE, parameter[i]);
    self->code_bytes += 4u + 4u * (uint32_t)parameters;
}

/* a source with `-` before it */
static uint32_t negated(dx_assembler *self, uint32_t token)
{
    if (is_constant_in_ps14(self, token)) {
        ERROR(0x4987f9, self, 0x4d7d44u);                                /* "constant modifiers not supported in ps.1.4" */
        return token;
    }
    uint32_t with;
    switch (token & MODIFIER_MASK) {
    case 0: with = MOD_NEGATE; break;
    case MOD_BIAS: with = MOD_BIAS_NEGATE; break;
    case MOD_SIGN: with = MOD_SIGN_NEGATE; break;
    case MOD_X2: with = MOD_X2_NEGATE; break;
    case MOD_DZ: case MOD_DW:
        ERROR(0x4987f9, self, 0x4d7d14u);                                /* "negate and divide modifiers cannot be combined" */
        return token;
    default: return token;
    }
    return (token & ~MODIFIER_MASK) | with;
}

/* a source with `1 -` before it. The number is not looked at: "0 - r0" is the same */
static uint32_t complemented(dx_assembler *self, uint32_t token)
{
    if (!self->pixel_shader) ERROR(0x4988d2, self, 0x4d7ce8u);           /* "complement not supported in vertex shaders" */
    else if (is_constant_in_ps14(self, token)) ERROR(0x4988d2, self, 0x4d7d44u);
    else if (token & MODIFIER_MASK) ERROR(0x4988d2, self, 0x4d7cb8u);    /* "complement cannot be used with other modifiers" */
    return (token & ~MODIFIER_MASK) | MOD_COMPLEMENT;
}

/* what goes into the brackets of c[..] when a0.x stands there */
static void check_a0(dx_assembler *self, uint32_t site, uint32_t token)
{
    if (self->pixel_shader) ERROR(site, self, 0x4d7900u);                 /* "syntax error" */
    else if (token != A0_X) ERROR(site, self, 0x4d7c90u);                 /* "illegal register in index expression" */
}

/* FUN_004983d7: `rule` as the parser numbers it (0, 1 and the numbers not named here do nothing). Afterwards a stack that ran dry or found no
 * memory is reported; the constants' and the opcodes' stacks are not asked, nor those behind the first that failed */
void dx_asm_rule(dx_assembler *self, uint32_t rule)
{
    switch (rule) {
    case DX_RULE_VERSION_VS: rule_version(self, 0); break;
    case DX_RULE_VERSION_PS: rule_version(self, 1); break;
    case DX_RULE_DEF: rule_def(self); break;
    case DX_RULE_OP0: rule_instruction(self, 0); break;
    case DX_RULE_OP1: rule_instruction(self, 1); break;
    case DX_RULE_OP2: rule_instruction(self, 2); break;
    case DX_RULE_OP3: rule_instruction(self, 3); break;
    case DX_RULE_OP4: rule_instruction(self, 4); break;
    case DX_RULE_DEST: push(self, DX_ASM_PARAMS, pop(self, DX_ASM_PARAMS) | WRITE_MASK); break;
    case DX_RULE_DEST_MASK: {
        char *name = pop_name(self);
        uint32_t token = pop(self, DX_ASM_PARAMS);
        uint32_t mask = gct1(0x498749, 0x4976deu, P(self), P(name));
        push_at(0x49875f, self, DX_ASM_PARAMS, mask | (token & ~(uint32_t)WRITE_MASK));
        DELETE(0x498767, P(name));
        self->use_error_line = 0;
        break;
    }
    case DX_RULE_SOURCE: {
        uint32_t token = pop(self, DX_ASM_PARAMS);
        push_at(0x49878c, self, DX_ASM_PARAMS, token);
        if (is_constant_in_ps14(self, token) && (token & MODIFIER_MASK)) ERROR(0x49842e, self, 0x4d7d44u);
        break;
    }
    case DX_RULE_NEGATE: push(self, DX_ASM_PARAMS, negated(self, pop(self, DX_ASM_PARAMS))); break;
    case DX_RULE_COMPLEMENT: {
        pop(self, DX_ASM_INTS);
        push(self, DX_ASM_PARAMS, complemented(self, pop(self, DX_ASM_PARAMS)));
        break;
    }
    case DX_RULE_PARAM: push(self, DX_ASM_PARAMS, (pop(self, DX_ASM_PARAMS) & ~SWIZZLE_MASK) | SWIZZLE_NONE); break;
    case DX_RULE_PARAM_SWIZZLE: {
        char *name = pop_name(self);
        uint32_t token = pop(self, DX_ASM_PARAMS);
        uint32_t swizzle = gct1(0x498943, 0x497787u, P(self), P(name));
        push_at(0x49875f, self, DX_ASM_PARAMS, swizzle | (token & ~SWIZZLE_MASK));
        DELETE(0x498767, P(name));
        self->use_error_line = 0;
        break;
    }
    case DX_RULE_REGISTER: {
        char *name = pop_name(self);
        uint32_t token = gct3(0x498985, 0x497828u, P(self), P(name), 0, 0);
        push_at(0x498993, self, DX_ASM_PARAMS, token | TOKEN_PARAMETER);
        DELETE(0x49899b, P(name));
        self->use_error_line = 0;
        break;
    }
    case DX_RULE_REGISTER_INDEXED: {
        char *name = pop_name(self);
        uint32_t index = pop(self, DX_ASM_PARAMS);
        uint32_t token = gct3(0x4989e6, 0x497828u, P(self), P(name), index, 1);
        push_at(0x49875f, self, DX_ASM_PARAMS, token | TOKEN_PARAMETER);
        DELETE(0x498767, P(name));
        self->use_error_line = 0;
        break;
    }
    case DX_RULE_INDEX_A0: {
        check_a0(self, 0x498a22, pop(self, DX_ASM_PARAMS));
        push(self, DX_ASM_PARAMS, RELATIVE);
        break;
    }
    case DX_RULE_INDEX_NUMBER: {
        uint32_t number = pop(self, DX_ASM_INTS);
        if (number & ~NUMBER_MASK) ERROR(0x498a50, self, 0x4d7c78u);     /* "illegal register number" */
        push(self, DX_ASM_PARAMS, number);
        break;
    }
    case DX_RULE_INDEX_A0_MORE: {                                        /* a0.x + .. */
        uint32_t more = pop(self, DX_ASM_PARAMS), a0 = pop(self, DX_ASM_PARAMS);
        if (self->pixel_shader || a0 != A0_X) check_a0(self, 0x498aab, a0);
        else if (more & RELATIVE) ERROR(0x498aab, self, 0x4d7c44u);      /* "a0.x can only appear once in an index expression" */
        push(self, DX_ASM_PARAMS, more | RELATIVE);
        break;
    }
    case DX_RULE_INDEX_NUMBER_MORE: {                                    /* number + .. */
        uint32_t number = pop(self, DX_ASM_INTS), more = pop(self, DX_ASM_PARAMS);
        if (((more & NUMBER_MASK) + number) & ~NUMBER_MASK) ERROR(0x498aee, self, 0x4d7c78u);
        push(self, DX_ASM_PARAMS, (more & ~NUMBER_MASK) | ((more + number) & NUMBER_MASK));
        break;
    }
    case DX_RULE_DEF_KEYWORD: self->statement_line = self->line; break;
    case DX_RULE_CONSTANT_INT: case DX_RULE_CONSTANT_PLUS_INT: case DX_RULE_CONSTANT_MINUS_INT: {
        long double number = pop(self, DX_ASM_INTS);                     /* unsigned, to float by the current rounding */
        if (rule == DX_RULE_CONSTANT_MINUS_INT) number = -number;
        push_float(self, (float)number);
        break;
    }
    case DX_RULE_CONSTANT_MINUS_FLOAT: {
        union { uint32_t u; float f; } value = { pop(self, DX_ASM_FLOATS) };
        push_float(self, -x87_moved(value.f));                           /* through the FPU: a signalling NaN comes out quiet */
        break;
    }
    case DX_RULE_NAME:
        gct1(0x498bbc, 0x4a524fu, P(&self->names), P(self->token));
        push(self, DX_ASM_LINES, self->line);
        break;
    case DX_RULE_INT: push(self, DX_ASM_INTS, ATOI(0x498bd3, self->token)); break;
    case DX_RULE_FLOAT: {
        uint32_t value = 0;                      /* retail: unwritten, and pushed so if the text is no number; the lexer's always starts with a digit */
        gc3(0x498bef, 0x4c2975u, P(self->token), 0x4d7c18u, P(&value));  /* sscanf(token, "%f", &value) */
        push(self, DX_ASM_FLOATS, value);
        break;
    }
    default:
        if (rule >= DX_RULE_OPCODE_FIRST && rule <= DX_RULE_OPCODE_LAST) {
            uint32_t opcode = self->opcode;
            if (rule & 1u) {                                             /* `+`: issued together with the instruction before */
                if (!self->pixel_shader) ERROR(0x498b43, self, 0x4d7c1cu);       /* "coissue not supported in vertex shaders" */
                opcode = self->opcode | COISSUE;
            }
            push_at(0x498b16, self, DX_ASM_OPCODES, opcode);
            push_at(0x498b23, self, DX_ASM_OPCODES, self->modifiers);
            gct0(0x498b2a, 0x497d48u, P(self));
        }
        break;
    }

    if ((int32_t)dx_stack_take_error(&self->names.s) < 0 || (int32_t)dx_stack_take_error(&self->stacks[DX_ASM_LINES]) < 0 ||
        (int32_t)dx_stack_take_error(&self->stacks[DX_ASM_INTS]) < 0 || (int32_t)dx_stack_take_error(&self->stacks[DX_ASM_PARAMS]) < 0 ||
        (int32_t)dx_stack_take_error(&self->stacks[DX_ASM_CODE]) < 0 || (int32_t)dx_stack_take_error(&self->stacks[DX_ASM_FLOATS]) < 0)
        gc3(0x498c55, 0x496e91u, P(self), 0x4d7bf8u, 955);               /* "Internal assembler error! %d" */
}
