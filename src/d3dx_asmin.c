/* d3dx_asmin.c — src/d3dx_asmin.h
 *
 * D3DXAssembleShader keeps a dx_assembler on its own stack. The driver points it at the text and runs the parser, a byacc machine that asks the
 * lexer for a token at a time and calls the grammar's action (src/d3dx_asmout.c) at each reduction; the action leaves the code's tokens on the
 * assembler's stacks, the `def`s apart from the rest. The driver then makes the buffers, asks d3d8.dll whether the shader is sound and hands the
 * error list out as one text.
 *
 * The parser keeps its own place in globals and finds the assembler in one (DX_ASSEMBLER): one assembly at a time.
 * The lexer reads the text as signed characters, which shows with bytes over 0x7f and 0 (dx_asm_lex). */
#include "d3dx_asmin.h"
#include "d3dx_asmout.h"
#include "d3dx_core.h"
#include "gate.h"
#include <string.h>

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((uint8_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define CH(a) ((int32_t)*(const signed char *)(uintptr_t)(a))             /* a byte of the text, as retail's `char` widens */
#define SYS(site, slot, ...) gcn(site, W(slot), sizeof((uint32_t[]){ __VA_ARGS__ }) / 4, (uint32_t[]){ __VA_ARGS__ })   /* through retail's import table */
#define SLOT(self, off) W(*(const uint32_t *)(uintptr_t)(self) + (off))

/* the C runtime's */
#define NEW(site, n) gc1(site, 0x4c2132u, n)                              /* operator new, delete */
#define FREE(site, p) gc1(site, 0x4c2140u, p)
#define SETLOCALE(site, name) gc2(site, 0x4c39a5u, LC_NUMERIC_, name)
#define LC_NUMERIC_ 4u
#define TEXT_C 0x4d663cu                                                 /* "C" */
#define ISSPACE(site, c) gc1(site, 0x4c40d5u, (uint32_t)(c))
#define ERROR(site, self, format) gc2(site, 0x496e91u, P(self), format)    /* (assembler, printf format, ..): adds to the list */

/* results */
#define D3DXERR_INVALIDDATA 0x88760b59u
#define D3DXASM_DEBUG 1u
#define D3DXASM_SKIPVALIDATION 2u
#define SATURATE 0x00100000u

/* ---- the life of an assembler ---- */

/* FUN_00493190. The assembler is retail's local: its address goes into DX_ASSEMBLER, and what the constructor and the driver do not write is what
 * the stack held. `source` null or `length` 0: D3DERR_INVALIDCALL, the three results null */
uint32_t dx_assemble_shader(uint32_t source, uint32_t length, uint32_t flags, uint32_t *constants, uint32_t *code, uint32_t *errors)
{
    dx_assembler *self = (dx_assembler *)(void *)g_gate.buf(0x493190u);
    dx_assembler_ctor(self);
    uint32_t result = 0;
    if (constants) *constants = 0;
    if (code) *code = 0;
    if (errors) *errors = 0;
    uint32_t a[8] = { source, length, 0 /* no file name */, 1 /* the first line */, flags, P(constants), P(code), P(errors) };
    const uint32_t r = g_gate.call(0x4931d7, 0x4991c7u, P(self), 8, a);
    if ((int32_t)r < 0) result = r;
    gct0(0x4931e8, 0x496e02u, P(self));
    return result;
}

/* FUN_00496d59. Everything else is left as it was: the driver writes what is read before the lexer and the parser do */
dx_assembler *dx_assembler_ctor(dx_assembler *self)
{
    dx_strings_ctor(&self->names);
    for (int k = 0; k < 7; k++) dx_stack_ctor(&self->stacks[k]);
    dx_strings_ctor(&self->errors);
    W(DX_ASSEMBLER) = P(self);
    self->failed = 0;
    self->constant_bytes = 0;
    self->code_bytes = 0;
    self->n_errors = 0;
    return self;
}

/* FUN_00496e02: the members, the last first */
void dx_assembler_dtor(dx_assembler *self)
{
    gct0(0x496e20, 0x4a521eu, P(&self->errors));
    static const uint32_t site[7] = { 0x496e74, 0x496e68, 0x496e5c, 0x496e50, 0x496e44, 0x496e38, 0x496e2c };
    for (int k = 6; k >= 0; k--) gct0(site[k], 0x4a5153u, P(&self->stacks[k]));
    gct0(0x496e7f, 0x4a521eu, P(&self->names));
}

/* ---- errors ---- */

/* FUN_00496e91: `format` with its arguments, at most 256 bytes, becomes "file(line) : (Assembly Error) .." in the list. Three syntax errors are
 * told apart by where the lexer stands: behind a word of a line, no whole statement so far means no version yet, `def` behind code is too late,
 * anything else is a statement left unfinished (named with the line of the last whole one). Line 0 is said as 1 */
uint32_t dx_asm_error(dx_assembler *self, const char *format, uint32_t arguments)
{
    char message[256], text[256];
    gc4(0x496eb1, 0x4c402fu, P(message), sizeof message, P(format), arguments);   /* _vsnprintf */
    message[255] = 0;
    if (self->in_statement && !strcmp(message, "syntax error")) {
        if (!self->statement_line) {
            gc5(0x496f3d, 0x4c3fdeu, P(text), sizeof text, 0x4d78ccu, P(self->file), self->line);   /* _snprintf, ".. shader version expected" */
        } else if (self->code_bytes && !strcmp(self->token, "def")) {
            gc5(0x496f3d, 0x4c3fdeu, P(text), sizeof text, 0x4d7888u, P(self->file), self->line);   /* ".. constant definition in shader body" */
        } else {
            gc5(0x496f3d, 0x4c3fdeu, P(text), sizeof text, 0x4d7858u, P(self->file), self->statement_line);   /* ".. statement incomplete" */
        }
    } else {
        uint32_t line = self->use_error_line ? self->error_line : self->line;
        if (!line) line = 1;
        const uint32_t a[6] = { P(text), sizeof text, 0x4d7838u, P(self->file), line, P(message) };    /* "%s(%d) : (Assembly Error) %s" */
        gcn(0x496f94, 0x4c3fdeu, 6, a);
    }
    text[255] = 0;
    const uint32_t r = gct1(0x496fad, 0x4a524fu, P(&self->errors), P(text));
    self->n_errors++;
    self->failed = 1;
    return r;
}

/* FUN_004a5302: the texts of a list as one, a line each, in an ID3DXBuffer (none: null). The buffer is sized by the count and the length of the
 * texts, so a text that found no memory leaves its byte at the end unwritten */
uint32_t dx_asm_errors_buffer(dx_strings *self, uint32_t *buffer)
{
    *buffer = 0;
    if (!self->characters) return 0;
    dx_buffer *b = (dx_buffer *)(void *)AT(NEW(0x4a5329, sizeof(dx_buffer)));
    if (b) dx_buffer_ctor(b);
    if (!b) return DX_E_OUTOFMEMORY;
    const uint32_t r = gct1(0x4a536a, SLOT(b, XBUFFER_INIT), P(b), self->s.count + self->characters + 1);
    if ((int32_t)r < 0) {
        gct1(0x4a537a, SLOT(b, XBUFFER_DTOR), P(b), 1);
        return r;
    }
    uint8_t *to = AT(gc1(0x4a5383, SLOT(b, XBUFFER_POINTER), P(b)));
    for (uint32_t i = 0; i < self->s.count; i++) {
        const uint32_t text = ((const uint32_t *)(uintptr_t)self->s.items)[i];
        if (!text) continue;
        const uint32_t n = (uint32_t)strlen((const char *)AT(text));
        memcpy(to, AT(text), n);
        to[n] = '\n';
        to += n + 1;
    }
    *to = 0;
    *buffer = P(b);
    return 0;
}

/* ---- `def` ---- */

/* FUN_00497bc9: a constant's register and four values onto the stack of their own. A pixel shader gets the instruction `def` (0x51, the register
 * written whole), a vertex shader the declaration token that loads one constant (D3DVSD_CONST), which goes to the caller beside the code. The bytes
 * are counted before the pushes, and nobody asks this stack whether it found memory: the driver then pops zeros */
void dx_asm_def(dx_assembler *self, uint32_t constant, const uint32_t value[4])
{
    if ((constant & 0x70000000u) != 0x20000000u /* no c# */ || (constant & 0x2000u) /* c[a0.x + n] */) {
        ERROR(0x497bed, self, 0x4d7b84u);                                  /* "invalid constant" */
        self->failed = 1;
        return;
    }
    dx_stack *s = &self->stacks[DX_ASM_CONSTANTS];
    if (self->pixel_shader) {
        self->constant_bytes += 24;
        gct1(0x497c17, 0x4a5161u, P(s), 0x51u);
        constant |= 0x000f0000u;
    } else {
        self->constant_bytes += 20;
        constant = (constant & 0x1fffu) | 0x82000000u;
    }
    gct1(0x497c3d, 0x4a5161u, P(s), constant);
    gct1(0x497c4a, 0x4a5161u, P(s), value[0]);
    gct1(0x497c54, 0x4a5161u, P(s), value[1]);
    gct1(0x497c5e, 0x4a5161u, P(s), value[2]);
    gct1(0x497c68, 0x4a5161u, P(s), value[3]);
}

/* ---- words ---- */

#define PIXEL_14 0xffff0104u
typedef struct op { const char *word; uint16_t opcode, token; } op;
static const op *find(const op *list, const char *word)
{
    for (; list->word; list++)
        if (!strcmp(list->word, word)) return list;
    return 0;
}

/* FUN_00496fc7: the word the lexer just read (`token`) as an opcode: name[_shift][_sat]. The opcode's number and the modifiers' bits are kept in
 * the assembler, the answer is the parser's token (DX_TOK_OP0 .. OP4 by the number of parameters, DX_TOK_IDENTIFIER: no opcode, nothing kept).
 * The names are case sensitive. A pixel shader takes modifiers on any opcode; a vertex shader has none, and no '_' either. The opcodes of the two
 * kinds of shader are looked for only in their own, and ps.1.4 has its own list of texture words; `frc` is found in a pixel shader too */
uint32_t dx_asm_classify(dx_assembler *self)
{
    static const op both[] = { { "nop", 0, DX_TOK_OP0 }, { "mov", 1, DX_TOK_OP2 }, { "add", 2, DX_TOK_OP3 }, { "sub", 3, DX_TOK_OP3 },
                               { "mad", 4, DX_TOK_OP4 }, { "mul", 5, DX_TOK_OP3 }, { "dp3", 8, DX_TOK_OP3 }, { "dp4", 9, DX_TOK_OP3 },
                               { "frc", 19, DX_TOK_OP2 }, { 0, 0, 0 } };
    static const op pixel[] = { { "lrp", 18, DX_TOK_OP4 }, { "cnd", 80, DX_TOK_OP4 }, { "cmp", 88, DX_TOK_OP4 }, { 0, 0, 0 } };
    static const op pixel_14[] = { { "phase", 0xfffd, DX_TOK_OP0 }, { "texcrd", 64, DX_TOK_OP2 }, { "texkill", 65, DX_TOK_OP1 },
                                   { "texdepth", 87, DX_TOK_OP1 }, { "texld", 66, DX_TOK_OP2 }, { "bem", 89, DX_TOK_OP3 }, { 0, 0, 0 } };
    static const op pixel_13[] = { { "texcoord", 64, DX_TOK_OP1 }, { "texkill", 65, DX_TOK_OP1 }, { "tex", 66, DX_TOK_OP1 },
                                   { "texbem", 67, DX_TOK_OP2 }, { "texbeml", 68, DX_TOK_OP2 }, { "texreg2ar", 69, DX_TOK_OP2 },
                                   { "texreg2gb", 70, DX_TOK_OP2 }, { "texm3x2pad", 71, DX_TOK_OP2 }, { "texm3x2tex", 72, DX_TOK_OP2 },
                                   { "texm3x3pad", 73, DX_TOK_OP2 }, { "texm3x3tex", 74, DX_TOK_OP2 }, { "texm3x3spec", 76, DX_TOK_OP3 },
                                   { "texm3x3vspec", 77, DX_TOK_OP2 }, { "texm3x2depth", 84, DX_TOK_OP2 }, { "texdp3", 85, DX_TOK_OP2 },
                                   { "texreg2rgb", 82, DX_TOK_OP2 }, { "texm3x3", 86, DX_TOK_OP2 }, { "texdp3tex", 83, DX_TOK_OP2 }, { 0, 0, 0 } };
    static const op vertex[] = { { "rcp", 6, DX_TOK_OP2 }, { "rsq", 7, DX_TOK_OP2 }, { "min", 10, DX_TOK_OP3 }, { "max", 11, DX_TOK_OP3 },
                                 { "slt", 12, DX_TOK_OP3 }, { "sge", 13, DX_TOK_OP3 }, { "exp", 14, DX_TOK_OP2 }, { "log", 15, DX_TOK_OP2 },
                                 { "lit", 16, DX_TOK_OP2 }, { "dst", 17, DX_TOK_OP3 }, { "m4x4", 20, DX_TOK_OP3 }, { "m4x3", 21, DX_TOK_OP3 },
                                 { "m3x4", 22, DX_TOK_OP3 }, { "m3x3", 23, DX_TOK_OP3 }, { "m3x2", 24, DX_TOK_OP3 }, { "expp", 78, DX_TOK_OP2 },
                                 { "logp", 79, DX_TOK_OP2 }, { 0, 0, 0 } };
    /* the word cut at its first two '_': name, then the parts behind each, the second to the word's end */
    const char *word = self->token, *end = word, *first = 0, *first_end = 0, *second = 0, *second_end = 0;
    while (*end && *end != '_') end++;
    if (*end) {
        first = end + 1;
        for (first_end = first; *first_end && *first_end != '_'; first_end++) { }
        if (*first_end) {
            second = first_end + 1;
            for (second_end = second; *second_end; second_end++) { }
        }
    }
    char part[16];
    if ((uint32_t)(end - word) > 15) return DX_TOK_IDENTIFIER;
    memcpy(part, word, (size_t)(end - word));
    part[end - word] = 0;

    const op *found = find(both, part);
    if (!found && self->pixel_shader) {
        found = find(pixel, part);
        if (!found) found = find(self->version >= PIXEL_14 ? pixel_14 : pixel_13, part);
    } else if (!found) {
        found = find(vertex, part);
    }
    if (!found) return DX_TOK_IDENTIFIER;

    uint32_t modifiers = 0;
    if (first) {
        if (!self->pixel_shader) return DX_TOK_IDENTIFIER;
        const uint32_t n = (uint32_t)(first_end - first);
        if (n > 15) return DX_TOK_IDENTIFIER;
        memcpy(part, first, n);
        part[n] = 0;
        if (!strcmp(part, "x8")) modifiers = 0x03000000u;                  /* D3DSPDM_SHIFT */
        else if (!strcmp(part, "x4")) modifiers = 0x02000000u;
        else if (!strcmp(part, "x2")) modifiers = 0x01000000u;
        else if (!strcmp(part, "d2")) modifiers = 0x0f000000u;
        else if (!strcmp(part, "d4")) modifiers = 0x0e000000u;
        else if (!strcmp(part, "d8")) modifiers = 0x0d000000u;
        else {                                                           /* no shift: it has to be the saturation, and the last part */
            if (second) return DX_TOK_IDENTIFIER;
            second = first;
            second_end = first_end;
        }
    }
    if (second) {
        if (!self->pixel_shader) return DX_TOK_IDENTIFIER;
        const uint32_t n = (uint32_t)(second_end - second);
        if (n > 15) return DX_TOK_IDENTIFIER;
        memcpy(part, second, n);
        part[n] = 0;
        if (strcmp(part, "sat")) return DX_TOK_IDENTIFIER;
        modifiers |= SATURATE;
    }
    self->opcode = found->opcode;
    self->modifiers = modifiers;
    return found->token;
}

/* ---- the lexer ---- */

/* a word or number [start, self->at) into `token`, cut off at 255 bytes; the place stays behind all of it */
static void take(dx_assembler *self, uint32_t start)
{
    uint32_t n = self->at - start;
    if (n >= 256) n = 255;
    memcpy(self->token, AT(start), n);
    self->token[n] = 0;
}

/* to the line's end, which stays */
static void skip_line(dx_assembler *self)
{
    for (self->at++; self->at < self->end && *AT(self->at) != '\n'; self->at++) { }
}

/* FUN_00497ebf's `#line n "file"`, [start, self->at). The number is the word behind the first word (`#line`, or whatever begins so), the file what
 * stands between the next two quotes, `\\` standing for one `\`. Retail bounds the number's copy and not the file's: a name of more than 255 bytes
 * runs on over the assembler's fields behind it, one of more than 531 over D3DXAssembleShader's frame */
static void line_directive(dx_assembler *self, uint32_t start)
{
    uint32_t p = start;
    while (p < self->at && !ISSPACE(0x497f8f, CH(p))) p++;
    while (p < self->at && ISSPACE(0x497fb0, CH(p))) p++;
    const uint32_t number = p;
    while (p < self->at && !ISSPACE(0x497fd6, CH(p))) p++;
    const uint32_t number_end = p;
    while (p < self->at && *AT(p) != '"') p++;
    const uint32_t open = p;
    if (p < self->at)
        for (p++; p < self->at && *AT(p) != '"'; p++) { }
    const uint32_t close = p;

    uint32_t digits = number_end - number, name = close - open;            /* name: the opening quote counts */
    if (digits >= 256) digits = 255;
    if (digits) {
        char text[256] = "";                                             /* the copy's end is there already */
        memcpy(text, AT(number), digits);
        self->line = gc1(0x498075, 0x4c28ebu, P(text)) - 1;                /* atoi; the newline behind counts it up again */
    }
    if (name <= 1) return;
    char *to = self->file;
    for (p = open + 1; p < close;) {
        const char c = (char)*AT(p++);
        *to = c;
        if (c == '\\' && p < close && (char)*AT(p) == c) p++;
        to++;
    }
    *to = 0;
}

/* FUN_00497ebf: the next token. Comments are `;` and `//` to the line's end and C's; `#line` only in a line's first column, any other `#` there is an
 * error. Words are a letter and then letters, digits and '_'; numbers are digits, and, once there is a version, '.' and 'e' make them floats (a sign
 * behind an 'e' belongs to them, so does an 'f' at the end, which is dropped). Any other byte is its own token, as a signed char: the parser takes
 * 0 and every negative one, so every byte over 0x7f that is no space and no letter, for the end of the text */
int32_t dx_asm_lex(dx_assembler *self)
{
    self->in_statement = 0;
    int32_t c = 0;
    while (self->at < self->end) {
        c = CH(self->at);
        if (c == '\n') {
            self->line++;
            self->at++;
            self->line_start = self->at;
            continue;
        }
        if (ISSPACE(0x497f05, c)) {
            self->at++;
            continue;
        }
        if (c == '#') {
            if (self->at != self->line_start) goto token;
            const uint32_t start = self->at;
            for (self->at++; self->at < self->end && *AT(self->at) != '\n'; self->at++) { }
            if ((int32_t)(self->at - start) > 5 && !memcmp(AT(start), "#line", 5)) line_directive(self, start);
            else ERROR(0x498151, self, 0x4d7bc4u);                         /* "preprocessor directives are not supported" */
            continue;
        }
        if (c == ';') {
            skip_line(self);
            continue;
        }
        if (c != '/') goto token;
        if (self->at + 1 >= self->end) goto token;
        if (*AT(self->at + 1) == '/') {
            skip_line(self);
            continue;
        }
        if (*AT(self->at + 1) != '*') goto token;
        for (self->at += 2;; ) {
            if (self->at >= self->end) {
                ERROR(0x498151, self, 0x4d7ba0u);                          /* "comment extends past end-of-file" */
                break;
            }
            if (*AT(self->at) == '*' && self->at + 1 < self->end && *AT(self->at + 1) == '/') {
                self->at += 2;
                break;
            }
            if (*AT(self->at) == '\n') {
                self->line++;
                self->line_start = self->at + 1;
            }
            self->at++;
        }
    }
    if (self->at != self->end) return -1;
    self->at++;
    self->in_statement = 1;
    return DX_TOK_END;

token:;
    const uint32_t start = self->at;
    if (gc1(0x4981ca, 0x4c407fu, (uint32_t)c)) {                           /* isalpha */
        for (self->at++; self->at < self->end; self->at++)
            if (!gc1(0x4981f3, 0x4c40fdu, (uint32_t)CH(self->at)) && *AT(self->at) != '_') break;    /* isalnum */
        take(self, start);
        self->in_statement = 1;
        if (!strcmp(self->token, "vs")) return DX_TOK_VS;
        if (!strcmp(self->token, "ps")) return DX_TOK_PS;
        if (!strcmp(self->token, "def")) return DX_TOK_DEF;
        const uint32_t kind = dx_asm_classify(self);
        if (kind == DX_TOK_IDENTIFIER) self->in_statement = 0;
        return (int32_t)kind;
    }
    if (gc1(0x4982cd, 0x4c40adu, (uint32_t)c)) {                           /* isdigit */
        int32_t kind = DX_TOK_INT;
        for (self->at++; self->at < self->end; self->at++) {
            if (gc1(0x4982fd, 0x4c40adu, (uint32_t)CH(self->at))) continue;
            const uint8_t d = *AT(self->at);
            if (!(self->version && (d == '.' || d == 'e')) && !((d == '+' || d == '-') && *AT(self->at - 1) == 'e')) break;
            kind = DX_TOK_FLOAT;
        }
        take(self, start);
        if (self->version && self->at < self->end && *AT(self->at) == 'f') {
            kind = DX_TOK_FLOAT;
            self->at++;
        }
        return kind;
    }
    if (*AT(self->at) == '+') self->in_statement = 1;
    self->at++;
    return c;
}

/* ---- the parser ---- */

/* byacc's tables, in the exe's .data: all int16, indexed as yyparse does */
#define TABLE(a, i) (((const int16_t *)(uintptr_t)(a))[i])
#define YYLHS 0x533520u                       /* by rule: the nonterminal it makes */
#define YYLEN 0x533588u                       /* by rule: how many symbols it takes */
#define YYDEFRED 0x5335f0u                    /* by state: the rule it reduces without looking ahead, or 0 */
#define YYDGOTO 0x5336b8u                     /* by nonterminal: the state after it, unless YYGINDEX says otherwise */
#define YYSINDEX 0x5336e8u                    /* by state: where its shifts lie in YYTABLE, or 0 */
#define YYRINDEX 0x5337b0u                    /* … its reductions */
#define YYGINDEX 0x533878u                    /* by nonterminal: where its exceptions to YYDGOTO lie */
#define YYTABLE 0x5338a8u                     /* states and rules */
#define YYCHECK 0x533ab8u                     /* by the same index: the token or state the entry is for */
#define YYTABLESIZE 0x107
#define YYERRCODE 256                         /* the token `error` */
#define YYFINAL 3
/* its variables, in .bss */
#define YYSS 0x9e9fa30u                       /* int16[500], the states */
#define YYSS_LAST 0x9e9fe16u
#define YYVS 0x9e9f260u                       /* uint32_t[500], their values (all nothing: the lexer gives none) */
#define YYLVAL 0x9e9fe18u
#define YYVAL 0x9e9fe1cu
#define YYVSP 0x9e9fe20u
#define YYSSP 0x9e9fe24u
#define YYCHAR 0x9e9fe28u
#define YYERRFLAG 0x9e9fe2cu
#define YYNERRS 0x9e9fe30u
#define TOP (*(int16_t *)(uintptr_t)W(YYSSP))

/* the entry of a row for `key`: its index, or -1 */
static int32_t entry(uint32_t index, int32_t row, int32_t key)
{
    int32_t n = TABLE(index, row);
    if (!n) return -1;
    n += key;
    return n >= 0 && n <= YYTABLESIZE && TABLE(YYCHECK, n) == key ? n : -1;
}
static void push(int32_t state, uint32_t value)
{
    W(YYSSP) += 2;
    TOP = (int16_t)state;
    W(YYVSP) += 4;
    W(W(YYVSP)) = value;
}
static void next_token(uint32_t site)
{
    const int32_t t = (int32_t)gct0(site, 0x497ebfu, W(DX_ASSEMBLER));
    I(YYCHAR) = t;
    if (t < 0) I(YYCHAR) = 0;
}

/* FUN_00498d0e: byacc's yyparse, with its recovery (skip to a state that takes `error`). 0: the text was taken, 1: given up */
uint32_t dx_asm_parse(void)
{
    int32_t state = 0, rule, n;
    W(YYNERRS) = 0;
    W(YYERRFLAG) = 0;
    W(YYSSP) = YYSS;
    W(YYVSP) = YYVS;
    *(int16_t *)(uintptr_t)YYSS = 0;
discard:
    I(YYCHAR) = -1;
loop:
    rule = TABLE(YYDEFRED, state);
    if (rule) goto reduce;
    if (I(YYCHAR) < 0) next_token(0x498d60);
    n = entry(YYSINDEX, state, I(YYCHAR));
    if (n >= 0) {
        if (W(YYSSP) >= YYSS_LAST) goto overflow;
        state = TABLE(YYTABLE, n);
        push(state, W(YYLVAL));
        I(YYCHAR) = -1;
        if (I(YYERRFLAG) > 0) I(YYERRFLAG)--;
        goto loop;
    }
    n = entry(YYRINDEX, state, I(YYCHAR));
    if (n >= 0) {
        rule = TABLE(YYTABLE, n);
        goto reduce;
    }
    if (!I(YYERRFLAG)) {
        ERROR(0x49903d, W(DX_ASSEMBLER), 0x4d7900u);                       /* "syntax error" */
        W(YYNERRS)++;
    }
    if (I(YYERRFLAG) >= 3) {                                             /* nothing shifted since `error`: drop the token */
        if (!I(YYCHAR)) return 1;
        goto discard;
    }
    I(YYERRFLAG) = 3;
    for (;;) {
        n = entry(YYSINDEX, TOP, YYERRCODE);
        if (n >= 0) {
            if (W(YYSSP) >= YYSS_LAST) goto overflow;
            state = TABLE(YYTABLE, n);
            push(state, W(YYLVAL));
            goto loop;
        }
        if (W(YYSSP) <= YYSS) return 1;
        W(YYVSP) -= 4;
        W(YYSSP) -= 2;
    }

reduce:;
    const int32_t length = TABLE(YYLEN, rule);
    W(YYVAL) = W(W(YYVSP) - 4u * (uint32_t)length + 4);
    /* the action's numbers are byacc's rules + 1, but the first two */
    if (rule >= 1 && rule <= 49) gct1(0x498f54, 0x4983d7u, W(DX_ASSEMBLER), (uint32_t)(rule <= 2 ? rule - 1 : rule + 1));
    const int32_t lhs = TABLE(YYLHS, rule);
    W(YYSSP) -= 2u * (uint32_t)length;
    const int32_t top = TOP;
    W(YYVSP) -= 4u * (uint32_t)length;
    if (!top && !lhs) {                                                  /* the start symbol: done if the text is */
        state = YYFINAL;
        push(state, W(YYVAL));
        if (I(YYCHAR) < 0) next_token(0x498faf);
        if (!I(YYCHAR)) return 0;
        goto loop;
    }
    n = entry(YYGINDEX, lhs, top);
    state = n >= 0 ? TABLE(YYTABLE, n) : TABLE(YYDGOTO, lhs);
    if (W(YYSSP) >= YYSS_LAST) goto overflow;
    push(state, W(YYVAL));
    goto loop;

overflow:
    ERROR(0x4990f4, W(DX_ASSEMBLER), 0x4d7d80u);                           /* "yacc stack overflow" */
    return 1;
}

/* ---- the driver ---- */

/* an ID3DXBuffer of `size` bytes, or 0 where retail answers E_OUTOFMEMORY; `site`: retail's calls of new and of the slot Init */
static dx_buffer *buffer_of(uint32_t site_new, uint32_t site_init, uint32_t size)
{
    dx_buffer *b = (dx_buffer *)(void *)AT(NEW(site_new, sizeof(dx_buffer)));
    if (b) dx_buffer_ctor(b);
    if (!b) return 0;
    if ((int32_t)gct1(site_init, SLOT(b, XBUFFER_INIT), P(b), size) < 0) {
        gct1(0x499439, SLOT(b, XBUFFER_DTOR), P(b), 1);
        return 0;
    }
    return b;
}

/* FUN_004991c7: assembles `length` bytes at `source`. `file` names the text in errors (and in the debug tokens; with no name the whole source goes
 * into the code instead), `line` is its first line's number (0: 1). The constants' buffer is for a vertex shader only, and there even without a
 * `def`; a pixel shader's `def`s stand before its code. Unless told to skip it, d3d8.dll (d3d8d.dll with the registry's LoadDebugRuntime) checks
 * the code; what it says goes into the errors, and a shader it refuses stays in the caller's hands though the call fails. Retail reads the checker's
 * input through the file name when no code buffer was asked for: a crash */
uint32_t dx_asm_assemble(dx_assembler *self, uint32_t source, uint32_t length, const char *file, uint32_t line, uint32_t flags, uint32_t *constants,
                         uint32_t *code, uint32_t *errors)
{
    if (constants) *constants = 0;
    if (code) *code = 0;
    if (errors) *errors = 0;
    if (!source || !length) return DX_E_INVALIDCALL;
    self->source = source;
    self->line_start = source;
    self->at = source;
    self->end = source + length;
    self->line = line ? line : 1;
    self->debug = flags & D3DXASM_DEBUG;
    self->in_statement = 0;
    self->statement_line = 0;
    self->use_error_line = 0;
    self->error_line = 0;
    self->pixel_shader = 0;
    self->version = 0;
    if (file) {
        const char *from = file;
        for (char *to = self->file; (*to++ = *from++) != 0;) { }           /* unbounded, like the lexer's */
    } else {
        self->file[0] = 0;
        gct0(0x49928a, 0x497c72u, P(self));                                 /* dx_debug_source */
    }
    self->debug_file[0] = 0;
    self->debug_line = 0;

    const uint32_t was = gc1(0x4992a5, 0x4c397au, SETLOCALE(0x49929f, 0));  /* _strdup: the locale's numbers are C's while it reads */
    if (!was || strcmp((const char *)AT(was), "C")) SETLOCALE(0x4992cd, TEXT_C);
    if (gc0(0x4992d8, 0x498d0eu)) self->failed = 1;
    if (was) {
        if (strcmp((const char *)AT(was), "C")) SETLOCALE(0x499306, was);
        FREE(0x499310, was);
    }

    /* retail has one slot for the locale's copy, the buffers' results and the checker's: a checker that is not there leaves what stood in it, a
     * heap address or a success, and only the sign is asked */
    int32_t checked = (int32_t)was;
    uint32_t checker_input = P(file);
    if (!self->failed && constants && !self->pixel_shader) {
        dx_buffer *b = buffer_of(0x499337, 0x49936a, self->constant_bytes);
        if (!b) return DX_E_OUTOFMEMORY;
        const uint32_t data = gc1(0x499380, SLOT(b, XBUFFER_POINTER), P(b));
        while (self->constant_bytes) {
            self->constant_bytes -= 4;
            dx_stack_pop(&self->stacks[DX_ASM_CONSTANTS], (uint32_t *)(uintptr_t)(data + self->constant_bytes));
        }
        *constants = P(b);
    }
    if (!self->failed && code) {
        const uint32_t code_bytes = self->code_bytes;
        uint32_t size = code_bytes + 48;                                  /* version, the assembler's comment (11 DWORDs), the end token */
        if (self->pixel_shader) size += self->constant_bytes;
        dx_buffer *b = buffer_of(0x4993f5, 0x49942a, size);
        if (!b) return DX_E_OUTOFMEMORY;
        const uint32_t data = gc1(0x49944c, SLOT(b, XBUFFER_POINTER), P(b));
        W(data) = self->version;
        W(data + 4) = 0x0009fffeu;                                        /* a comment of 9 DWORDs */
        memcpy(AT(data + 8), AT(0x4d7e04u), 36);                          /* "D3DX8 Shader Assembler Version 0.91" */
        W(data + size - 4) = 0x0000ffffu;
        uint32_t to = data + size - 8;
        for (uint32_t left = code_bytes; left; left -= 4, to -= 4)
            dx_stack_pop(&self->stacks[DX_ASM_CODE], (uint32_t *)(uintptr_t)to);
        if (self->pixel_shader)
            for (; self->constant_bytes; to -= 4) {
                dx_stack_pop(&self->stacks[DX_ASM_CONSTANTS], (uint32_t *)(uintptr_t)to);
                self->constant_bytes -= 4;
            }
        *code = P(b);
        checker_input = P(b);
    }

    if (!self->failed && !(flags & D3DXASM_SKIPVALIDATION)) {
        if (!self->code_bytes) {
            ERROR(0x49963d, self, 0x4d7d94u);                              /* "statement expected" */
        } else {
            uint32_t key = P(code), type = flags, value = 0, size = 0, dll = 0, debug_runtime = 0;
            if (SYS(0x4994ff, 0x4d1000u, 0x80000002u /* HKLM */, 0x4d7de8u /* "SOFTWARE\Microsoft\Direct3D" */, P(&key)) == 0) {
                size = 4;
                if (SYS(0x499525, 0x4d1004u, key, 0x4d7dd4u /* "LoadDebugRuntime" */, 0, P(&type), P(&value), P(&size)) == 0 &&
                    type == 4 /* REG_DWORD */ && size == 4)
                    debug_runtime = value != 0;
                SYS(0x499546, 0x4d1008u, key);                             /* RegCloseKey */
            }
            if (debug_runtime) {
                dll = SYS(0x499556, 0x4d117cu, 0x4d7794u);                 /* GetModuleHandleA "d3d8d.dll" */
                if (!dll) dll = SYS(0x499561, 0x4d1178u, 0x4d7794u);       /* LoadLibraryA */
            }
            if (!dll) {
                dll = SYS(0x499571, 0x4d117cu, 0x4d77b0u);                 /* "d3d8.dll" */
                if (!dll) dll = SYS(0x49957c, 0x4d1178u, 0x4d77b0u);
            }
            if (dll) {
                uint32_t said = 0;
                const uint32_t want = errors != 0, out = errors ? P(&said) : 0;
                if (self->pixel_shader) {
                    const uint32_t check = SYS(0x4995b2, 0x4d1174u, dll, 0x4d7dc0u);    /* GetProcAddress "ValidatePixelShader" */
                    if (check)
                        checked = (int32_t)gc4(0x4995ce, check, gc1(0x4995ca, SLOT(checker_input, XBUFFER_POINTER), checker_input), 0, want, out);
                } else {
                    const uint32_t check = SYS(0x4995d9, 0x4d1174u, dll, 0x4d7da8u);    /* "ValidateVertexShader" */
                    if (check)
                        checked = (int32_t)gc5(0x4995f6, check, gc1(0x4995f2, SLOT(checker_input, XBUFFER_POINTER), checker_input), 0, 0, want, out);
                }
                if (checked < 0) self->failed = 1;
                if (said) {
                    gct1(0x499619, 0x4a524fu, P(&self->errors), said);
                    self->n_errors++;
                    SYS(0x49962f, 0x4d118cu, gcn(0x499628, W(0x4d1160u), 0, 0), 0, said);   /* HeapFree, GetProcessHeap */
                }
            }
        }
    }

    if (self->n_errors && errors) {
        const uint32_t r = gct1(0x49965a, 0x4a5302u, P(&self->errors), P(errors));
        if ((int32_t)r < 0) return r;
    }
    return self->failed ? D3DXERR_INVALIDDATA : 0;
}
