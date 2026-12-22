"""the changes of src/d3dx_asmin.c no probe can notice, each with why"""
CLEARED = "the driver, called next with the same three places, writes 0 there before anything reads it"
NAMES = "no opcode's name is longer than 12: a word of 15 or 16 bytes is none either way (at 16 one byte goes past part[16], into nothing read)"
PART = "a part of 15 or 16 bytes is no shift and not \"sat\": the word is an identifier either way, and nothing is kept"
CUT = "the message stands behind \"(1) : (Assembly Error) \" in a line of 256 bytes, so its bytes from the 233rd on are never seen, and \"syntax error\" is 13"

PAST = "past the line's end every later loop has nothing to do: no digits and no name, as with the bound"
LAST = "at the name's end the step over a second backslash only leaves the loop, which ends there anyway"

NO_EFFECT = [
    ("dx_assemble_shader", "if (constants) *constants = 0;", "*constants = 0;", "", CLEARED),
    ("dx_assemble_shader", "if (constants) *constants = 0;", "0", "1", CLEARED),
    ("dx_assemble_shader", "if (code) *code = 0;", "*code = 0;", "", CLEARED),
    ("dx_assemble_shader", "if (code) *code = 0;", "0", "1", CLEARED),
    ("dx_assemble_shader", "if (errors) *errors = 0;", "*errors = 0;", "", CLEARED),
    ("dx_assemble_shader", "if (errors) *errors = 0;", "0", "1", CLEARED),
    ("dx_assemble_shader", "uint32_t a[8] = { source, length, 0 /* no file name */, 1 /* the first line */, flags, P(constants), P(code), P(errors) };", "1", "0",
     "the driver takes a first line of 0 as 1"),
    ("dx_assembler_ctor", "for (int k = 0; k < 7; k++) dx_stack_ctor(&self->stacks[k]);", "k < 7", "k <= 7",
     "stacks[7] is the error list's stack: the same four zeros the next line writes"),
    ("dx_asm_error", "message[255] = 0;", "message[255] = 0;", "", CUT),
    ("dx_asm_error", "message[255] = 0;", "255", "256", CUT),
    ("dx_asm_error", "message[255] = 0;", "255", "254", CUT),
    ("dx_asm_error", "message[255] = 0;", "0", "1", CUT),
    ("dx_asm_classify", "if ((uint32_t)(end - word) > 15) return DX_TOK_IDENTIFIER;", "(uint32_t)(end - word) > 15", "(uint32_t)(end - word) >= 15", NAMES),
    ("dx_asm_classify", "if ((uint32_t)(end - word) > 15) return DX_TOK_IDENTIFIER;", "15", "16", NAMES),
    ("dx_asm_classify", "if (n > 15) return DX_TOK_IDENTIFIER;", "n > 15", "n >= 15", PART),
    ("dx_asm_classify", "if (n > 15) return DX_TOK_IDENTIFIER;", "n > 15", "n >= 15", PART),
    ("dx_asm_classify", "if (n > 15) return DX_TOK_IDENTIFIER;", "15", "16", PART),
    ("dx_asm_classify", "if (n > 15) return DX_TOK_IDENTIFIER;", "15", "16", PART),
    ("dx_asm_classify", "if (!self->pixel_shader) return DX_TOK_IDENTIFIER;", "return DX_TOK_IDENTIFIER;", "",
     "never taken at the second part: a word has one only behind a first, and a vertex shader's word with a first part has returned above"),
    ("line_directive", "if (p < self->at)", "p < self->at", "p <= self->at",
     "no quote before the line's end: the name comes to 1 byte instead of 0, and both give up"),
    ("line_directive", "if (digits >= 256) digits = 255;", "256", "255", "a number of 255 bytes is cut to 255: as it was"),
    ("line_directive", "while (p < self->at && !ISSPACE(0x497f8f, CH(p))) p++;", "p < self->at && !ISSPACE(0x497f8f, CH(p))", "!!(!ISSPACE(0x497f8f, CH(p)))", PAST),
    ("line_directive", "while (p < self->at && !ISSPACE(0x497f8f, CH(p))) p++;", "p < self->at", "p <= self->at", PAST),
    ("line_directive", "while (p < self->at && ISSPACE(0x497fb0, CH(p))) p++;", "p < self->at && ISSPACE(0x497fb0, CH(p))", "!!(ISSPACE(0x497fb0, CH(p)))", PAST),
    ("line_directive", "while (p < self->at && ISSPACE(0x497fb0, CH(p))) p++;", "p < self->at", "p <= self->at", PAST),
    ("line_directive", "while (p < self->at && *AT(p) != '\"') p++;", "p < self->at && *AT(p) != '\"'", "!!(*AT(p) != '\"')", PAST),
    ("line_directive", "while (p < self->at && *AT(p) != '\"') p++;", "p < self->at", "p <= self->at", PAST),
    ("line_directive", "if (c == '\\\\' && p < close && (char)*AT(p) == c) p++;", "c == '\\\\' && p < close", "!!(c == '\\\\')", LAST),
    ("line_directive", "if (c == '\\\\' && p < close && (char)*AT(p) == c) p++;", "p < close", "p <= close", LAST),
    ("entry", "return n >= 0 && n <= YYTABLESIZE && TABLE(YYCHECK, n) == key ? n : -1;", "n >= 0 && n <= YYTABLESIZE", "!!(n <= YYTABLESIZE)",
     "an index below 0 then comes back as it is, and every caller takes it for none, as it takes -1"),
    ("entry", "if (!n) return -1;", "1", "2", "every caller asks only whether it is below 0"),
    ("next_token", "if (t < 0) I(YYCHAR) = 0;", "t < 0", "t <= 0", "0 is written where 0 stands"),
    ("dx_asm_assemble", "memcpy(AT(data + 8), AT(0x4d7e04u), 36);                          /* \"D3DX8 Shader Assembler Version 0.91\" */", "36", "37",
     "the byte behind the text is written again, by the first token or by the end token"),
    ("dx_asm_assemble", "uint32_t key = P(code), type = flags, value = 0, size = 0, dll = 0, debug_runtime = 0;", "0", "1",
     "`value` is read only behind a query that succeeded, which wrote it; `size` is set to 4 before the query"),
    ("dx_asm_assemble", "uint32_t key = P(code), type = flags, value = 0, size = 0, dll = 0, debug_runtime = 0;", "0", "1",
     "`value` is read only behind a query that succeeded, which wrote it; `size` is set to 4 before the query"),
]
