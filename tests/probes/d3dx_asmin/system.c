/* what d3dx_asmin's callees are in its probes: an allocator that can fail, the error list, the lexer (a script of tokens), the grammar's action and the
 * parser (which only say what they saw and set what they are told to), and the system the driver asks: locale, registry, modules, Direct3D's two
 * validators, the process heap. State at FS (tools/port/probelib.py): FS[0] the next block, FS[1] allocations so far, FS[2] the first that fails
 * (0: none), FS[3] 1: all after it fail too, FS[4] / FS[5] the lexer's place. Answers at FDATA */
typedef unsigned int u;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
#define D(k) (((volatile u *)FDATA)[k])
#define G(a) (*(volatile u *)(a))
#define OWN __attribute__((used))
#define STD __attribute__((stdcall, used))
static __attribute__((noinline)) void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
static void text(const char *s) { if (!s) { h(0x6e756c6c); return; } for (u n = 0; n < 600 && s[n]; n++) h((unsigned char)s[n]); h(0); }
OWN u c_new(u n)
{
    h(0x21); h(n);
    u k = ++F(1);
    if (F(2) && (k == F(2) || (F(3) && k > F(2)))) return 0;
    u p = F(0); F(0) = p + ((n + 31) & ~15u); return p;
}
OWN void c_delete(u p) { h(0x22); h(p); }
/* (assembler, format, ..): the lines it would name and what tells one syntax error from another, the parser's globals. It changes nothing */
OWN void c_error(u self, u format)
{
    h(0x23); h(self); h(format);
    h(G(self + 0x1d0)); h(G(self + 0x3d8)); h(G(self + 0x3dc));
    for (u a = 0x9e9fe1cu; a <= 0x9e9fe30u; a += 4) h(G(a));
}
/* the scripted lexer: entries (token, how often, the token at the odd turns) at FDATA + 0x40, a count of 0 ends it: then 0 for ever */
__attribute__((thiscall, used)) u c_lex(u self)
{
    h(0x24); h(self);
    for (u a = 0x9e9fe1cu; a <= 0x9e9fe30u; a += 4) h(G(a));
    for (;;) {
        u n = D(16 + 3 * F(4) + 1);
        if (!n) return 0;
        if (F(5) < n) return D(16 + 3 * F(4) + (F(5)++ & 1 ? 2 : 0));
        F(4)++; F(5) = 0;
    }
}
/* the grammar's action: what it was told and where the stacks stand */
__attribute__((thiscall, used)) void c_rule(u self, u rule)
{
    h(0x25); h(self); h(rule);
    for (u a = 0x9e9fe1cu; a <= 0x9e9fe30u; a += 4) h(G(a));
}
__attribute__((thiscall, used)) void c_debug(u self)
{
    h(0x26); h(self); h(G(self + 0xb0)); h(G(self + 0xb8)); h(G(self + 0xc4));
}
/* the parser: sets pixel_shader = D(1), version = D(2), adds D(3) to n_errors, returns D(0) */
OWN u c_parse(void)
{
    u self = G(0x9e9fe38u);
    h(0x27); h(self);
    for (u o = 0xac; o <= 0xc4; o += 4) h(G(self + o));
    h(G(self + 0x1d0)); text((const char *)(self + 0x1d4)); h(G(self + 0x2d4)); text((const char *)(self + 0x2d8));
    h(G(self + 0x3d8)); h(G(self + 0x3dc)); h(G(self + 0x3e0)); h(G(self + 0x3e4));
    G(self + 0xac) = D(1); G(self + 0xb4) = D(2); G(self + 0xa4) += D(3);
    return D(0);
}
/* the locale: its name is where D(4) points; the copy is a block, or D(5) instead */
OWN u c_setlocale(u category, const char *name) { h(0x28); h(category); if (name) text(name); else h(0); return D(4); }
OWN u c_strdup(const char *s)
{
    h(0x29); text(s);
    if (D(5) || !s) return 0;
    u n = 0; while (s[n]) n++;
    char *p = (char *)c_new(n + 1);
    if (p) for (u i = 0; i <= n; i++) p[i] = s[i];
    return (u)p;
}
OWN void c_free(u p) { h(0x2a); h(p); text((const char *)p); }
STD u f_reg_open(u root, const char *key, u *out) { h(0x2b); h(root); text(key); if (!D(6)) *out = 0x5e9; return D(6); }
/* type, size and value are what D(8 .. 10) say, written when the answer D(7) is 0 */
STD u f_reg_query(u key, const char *name, u reserved, u *type, u *data, u *size)
{
    h(0x2c); h(key); text(name); h(reserved); h(*size);
    if (!D(7)) { *type = D(8); *size = D(9); *data = D(10); }
    return D(7);
}
STD u f_reg_close(u key) { h(0x2d); h(key); return 0; }
/* the modules: D(11) says which calls find what: bit 0 / 1 GetModuleHandleA / LoadLibraryA of d3d8d.dll, bit 2 / 3 of d3d8.dll */
static u module(const char *name, u bit) { u d = name[4] == 'd'; u b = (d ? 0 : 2) + bit; return D(11) >> b & 1 ? 0x10000000u + b : 0; }
STD u f_module(const char *name) { h(0x2e); text(name); return module(name, 0); }
STD u f_load(const char *name) { h(0x2f); text(name); return module(name, 1); }
/* a validator says D(13), writes D(14) through its last argument when it has one */
STD u f_validate_vs(const u *code, u declaration, u caps, u want, u *said)
{
    h(0x31); h((u)code); h(code[0]); h(code[1]); h(declaration); h(caps); h(want); h(said != 0);
    if (said) *said = D(14);
    return D(13);
}
STD u f_validate_ps(const u *code, u caps, u want, u *said)
{
    h(0x32); h((u)code); h(code[0]); h(code[1]); h(caps); h(want); h(said != 0);
    if (said) *said = D(14);
    return D(13);
}
STD u f_proc(u module_, const char *name)
{
    h(0x30); h(module_); text(name);
    if (D(12)) return 0;
    return name[8] == 'P' ? (u)f_validate_ps : (u)f_validate_vs;
}
STD u f_heap(void) { h(0x33); return 0x4ea9; }
STD u f_heap_free(u heap, u flags, const char *p) { h(0x34); h(heap); h(flags); h((u)p); text(p); return 1; }
