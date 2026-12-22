/* crt_init.c — src/crt_init.h */
#include "crt_init.h"
#include "crt_pure.h"
#include "gate.h"
#include <string.h>

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((uint8_t *)(uintptr_t)(a))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define H(a) (*(uint16_t *)(uintptr_t)(a))
#define SYS0(site, slot) gc0(site, W(slot))
#define SYS(site, slot, ...) gcn(site, W(slot), sizeof((uint32_t[]){ __VA_ARGS__ }) / 4, (uint32_t[]){ __VA_ARGS__ })   /* through retail's import table */
#define MALLOC(site, n) gc1(site, 0x4c22adu, n)
#define FAIL(site, error) gc1(site, 0x4c2fbfu, error)        /* __amsg_exit */
#define MB_KIND(c) (*AT(0x9ea13c1u + (c)))                   /* a byte's part in the code page: 4 the first of two, 8 the second, 0x10 capital, 0x20 small */
#define MB_CASE(c) (*AT(0x9ea12c0u + (c)))                   /* … and the letter in the other case */
#define CODEPAGE W(0x9ea12a4u)
#define MB_SET W(0x9ea12bcu)
#define MB_LCID W(0x9ea14c4u)

/* ---- characters ---- */
/* FUN_004c80db. Retail lets the callee write its answer over its own arguments, from the upper half of c on: the second word (asked for with a
 * two-byte character) lands on `what`, which is read as the mask afterwards */
int32_t crt_isctype(int32_t c, int32_t what)
{
    const uint32_t table = W(0x5372e0u);
    if ((uint32_t)(c + 1) <= 0x100) return *(const uint16_t *)(uintptr_t)(table + 2u * (uint32_t)c) & what;
    uint8_t text[4] = { (uint8_t)c, 0, 0, 0 };
    uint16_t kind[2] = { (uint16_t)((uint32_t)c >> 16), (uint16_t)what };
    uint32_t n = 1;
    if ((*AT(table + 2u * ((uint32_t)c >> 8 & 0xff) + 1) & 0x80) != 0) { text[0] = (uint8_t)(c >> 8); text[1] = (uint8_t)c; n = 2; }
    const uint32_t a[7] = { 1, P(text), n, P(kind), 0, 0, 1 };
    return gcn(0x4c8139, 0x4ce08du, 7, a) != 0 ? kind[0] & kind[1] : 0;   /* ___crtGetStringTypeA */
}
/* FUN_004c8f47: -2 the DOS one, -3 Windows', -4 the locale's */
uint32_t crt_system_cp(uint32_t cp)
{
    W(0x9e9ff78u) = 0;
    if (cp < 0xfffffffcu || cp == 0xffffffffu) return cp;
    W(0x9e9ff78u) = 1;
    if (cp == 0xfffffffeu) return SYS0(0x4c8f61, 0x4d10c0u);   /* GetOEMCP */
    if (cp == 0xfffffffdu) return SYS0(0x4c8f76, 0x4d10c4u);   /* GetACP */
    return W(0x9ea00c8u);
}
/* FUN_004c8f91 */
uint32_t crt_cp_lcid(uint32_t cp) { return cp == 932 ? 0x411 : cp == 936 ? 0x804 : cp == 949 ? 0x412 : cp == 950 ? 0x404 : 0; }
static void no_kinds(void) { crt_memset(AT(0x9ea13c0u), 0, 0x101); }
/* FUN_004c8fc4 */
void crt_set_sbcs(void)
{
    no_kinds();
    CODEPAGE = MB_SET = MB_LCID = 0;
    W(0x9ea12b0u) = W(0x9ea12b4u) = W(0x9ea12b8u) = 0;
}
/* FUN_004c8fed */
void crt_set_sb_up_low(void)
{
    uint8_t info[20];                                /* CPINFO: the widest character, the default one, the ranges of first bytes */
    if (SYS(0x4c9001, 0x4d10c8u, CODEPAGE, P(info)) == 1) {   /* GetCPInfo */
        uint8_t all[256], small[256], capital[256];
        uint16_t kind[512];
        for (int c = 0; c < 256; c++) all[c] = (uint8_t)c;
        all[0] = ' ';
        for (const uint8_t *r = info + 6; r[0] != 0; r += 2) for (uint32_t c = r[0]; c <= r[1]; c++) all[c] = ' ';
        const uint32_t cp = CODEPAGE, lcid = MB_LCID;
        const uint32_t a[7] = { 1, P(all), 256, P(kind), cp, lcid, 0 }, b[8] = { lcid, 0x100, P(all), 256, P(small), 256, cp, 0 }, d[8] = { lcid, 0x200, P(all), 256, P(capital), 256, cp, 0 };
        gcn(0x4c9087, 0x4ce08du, 7, a);              /* ___crtGetStringTypeA */
        gcn(0x4c90ab, 0x4ce32du, 8, b);              /* ___crtLCMapStringA */
        gcn(0x4c90d3, 0x4ce32du, 8, d);
        for (uint32_t c = 0; c < 256; c++) {
            if ((kind[c] & 1) != 0) { MB_KIND(c) |= 0x10; MB_CASE(c) = small[c]; }
            else if ((kind[c] & 2) != 0) { MB_KIND(c) |= 0x20; MB_CASE(c) = capital[c]; }
            else MB_CASE(c) = 0;
        }
        return;
    }
    for (uint32_t c = 0; c < 256; c++) {
        if (c >= 'A' && c <= 'Z') { MB_KIND(c) |= 0x10; MB_CASE(c) = (uint8_t)(c + 32); }
        else if (c >= 'a' && c <= 'z') { MB_KIND(c) |= 0x20; MB_CASE(c) = (uint8_t)(c - 32); }
        else MB_CASE(c) = 0;
    }
}
/* FUN_004c8dae */
int32_t crt_setmbcp(int32_t which)
{
    const uint32_t cp = gc1(0x4c8dba, 0x4c8f47u, (uint32_t)which);   /* _getSystemCP */
    if (cp == CODEPAGE) return 0;
    uint8_t info[20];
    uint32_t known = 0x537510u;                      /* the library's own tables of five code pages */
    while (known < 0x537600u && W(known) != cp) known += 0x30;
    if (cp == 0) crt_set_sbcs();
    else if (known < 0x537600u) {
        no_kinds();
        for (uint32_t k = 0; k < 4; k++)
            for (const uint8_t *r = AT(known + 16 + 8 * k); r[0] != 0 && r[1] != 0; r += 2)
                for (uint32_t c = r[0]; c <= r[1]; c++) MB_KIND(c) |= *AT(0x537508u + k);
        MB_SET = 1;
        CODEPAGE = cp;
        MB_LCID = crt_cp_lcid(cp);
        for (uint32_t k = 0; k < 12; k += 4) W(0x9ea12b0u + k) = W(known + 4 + k);
    } else if (SYS(0x4c8df6, 0x4d10c8u, cp, P(info)) == 1) {   /* GetCPInfo */
        no_kinds();
        CODEPAGE = cp;
        MB_LCID = 0;
        if (*(const uint32_t *)(const void *)info > 1) {
            for (const uint8_t *r = info + 6; r[0] != 0 && r[1] != 0; r += 2) for (uint32_t c = r[0]; c <= r[1]; c++) MB_KIND(c) |= 4;
            for (uint32_t c = 1; c < 255; c++) MB_KIND(c) |= 8;
            MB_LCID = crt_cp_lcid(cp);
            MB_SET = 1;
        } else MB_SET = 0;
        W(0x9ea12b0u) = W(0x9ea12b4u) = W(0x9ea12b8u) = 0;
    } else {
        if (W(0x9e9ff78u) == 0) return -1;
        crt_set_sbcs();
    }
    gc0(0x4c8f36, 0x4c8fedu);                        /* _setSBUpLow */
    return 0;
}
/* FUN_004c9172 */
void crt_init_mbctable(void)
{
    if (W(0x9ea1608u) != 0) return;
    gc1(0x4c917d, 0x4c8daeu, 0xfffffffdu);           /* __setmbcp */
    W(0x9ea1608u) = 1;
}

/* ---- arguments, environment ---- */
#define LEADS(c) ((MB_KIND(c) & 4) != 0)
/* FUN_004c9608: counted, and written if there is somewhere to */
void crt_parse_cmdline(const uint8_t *p, uint32_t *argv, uint8_t *to, int32_t *n_args, int32_t *n_chars)
{
#define PUT(c) do { const uint8_t c_ = (c); ++*n_chars; if (to != 0) *to++ = c_; } while (0)
    *n_chars = 0;
    *n_args = 1;
    if (argv != 0) *argv++ = P(to);
    if (*p == '"') {                                 /* the program's name: no \ before its " */
        while (*++p != '"' && *p != 0) {
            if (LEADS(*p)) { ++*n_chars; if (to != 0) *to++ = *p++; }   /* quirk: while only counting, the second byte is looked at as a first one */
            PUT(*p);
        }
        PUT(0);
        if (*p == '"') p++;
    } else {
        uint8_t c;
        do {
            PUT(*p);
            c = *p++;
            if (LEADS(c)) { PUT(*p); p++; }
        } while (c != ' ' && c != 0 && c != '\t');
        if (c == 0) p--;
        else if (to != 0) to[-1] = 0;
    }
    int quoted = 0;
    for (;;) {
        while (*p == ' ' || *p == '\t') p++;
        if (*p == 0) break;
        if (argv != 0) *argv++ = P(to);
        ++*n_args;
        for (;;) {
            int copy = 1;
            uint32_t slashes = 0;
            for (; *p == '\\'; p++) slashes++;
            if (*p == '"') {
                if ((slashes & 1) == 0) {
                    if (quoted && p[1] == '"') p++;  /* "" inside quotes: one */
                    else copy = 0;
                    quoted = !quoted;
                }
                slashes >>= 1;
            }
            for (; slashes != 0; slashes--) PUT('\\');
            if (*p == 0 || (!quoted && (*p == ' ' || *p == '\t'))) break;
            if (copy) {
                if (LEADS(*p)) { PUT(*p); p++; }
                PUT(*p);
            }
            p++;
        }
        PUT(0);
    }
    if (argv != 0) *argv = 0;
    ++*n_args;
#undef PUT
}
/* FUN_004c956f */
void crt_setargv(void)
{
    if (W(0x9ea1608u) == 0) gc0(0x4c9581, 0x4c9172u);   /* ___initmbctable */
    SYS(0x4c9592, 0x4d110cu, 0, 0x9e9ff80u, 0x104);  /* GetModuleFileNameA */
    W(0x9e9fee8u) = 0x9e9ff80u;
    const uint32_t line = *AT(W(0x9ea1600u)) != 0 ? W(0x9ea1600u) : 0x9e9ff80u;
    int32_t n_args, n_chars;
    const uint32_t count[5] = { line, 0, 0, P(&n_args), P(&n_chars) };
    gcn(0x4c95b6, 0x4c9608u, 5, count);              /* _parse_cmdline */
    const uint32_t argv = MALLOC(0x4c95c5, (uint32_t)(n_chars + 4 * n_args));
    if (argv == 0) FAIL(0x4c95d5, 8);
    const uint32_t write[5] = { line, argv, argv + 4u * (uint32_t)n_args, P(&n_args), P(&n_chars) };
    gcn(0x4c95ec, 0x4c9608u, 5, write);
    W(0x9e9fed0u) = argv;
    I(0x9e9feccu) = n_args - 1;
}
/* FUN_004c94b6: each VAR=value in its own block; what begins with = (the drives' folders) left out */
void crt_setenvp(void)
{
    if (W(0x9ea1608u) == 0) gc0(0x4c94c3, 0x4c9172u);   /* ___initmbctable */
    uint32_t n = 0;
    for (const uint8_t *s = AT(W(0x9e9ff18u)); *s != 0; s += crt_strlen(s) + 1) if (*s != '=') n++;
    uint32_t to = W(0x9e9fed8u) = MALLOC(0x4c94f0, 4 * n + 4);
    if (to == 0) FAIL(0x4c9504, 9);
    uint32_t size;
    for (const uint8_t *s = AT(W(0x9e9ff18u)); *s != 0; s += size) {
        size = crt_strlen(s) + 1;
        if (*s == '=') continue;
        if ((W(to) = MALLOC(0x4c9525, size)) == 0) FAIL(0x4c9533, 9);
        crt_strcpy(AT(W(to)), s);
        to += 4;
    }
    gc1(0x4c9553, 0x4c2140u, W(0x9e9ff18u));         /* _free */
    W(0x9e9ff18u) = 0;
    W(to) = 0;
    W(0x9ea1604u) = 1;
}
/* FUN_004c945e */
uint32_t crt_wincmdln(void)
{
    if (W(0x9ea1608u) == 0) gc0(0x4c9467, 0x4c9172u);   /* ___initmbctable */
    const uint8_t *p = AT(W(0x9ea1600u));
    if (*p == '"') {
        while (*++p != '"' && *p != 0) if (crt_ismbblead(*p) != 0) p++;
        if (*p == '"') p++;
    } else while (*p > ' ') p++;
    while (*p != 0 && *p <= ' ') p++;
    return P(p);
}
/* FUN_004c97bc: a copy of the environment, from Unicode if the system has it so */
uint32_t crt_environment(void)
{
    uint32_t wide = 0, narrow = 0;
    if (W(0x9ea0084u) == 0) {
        if ((wide = SYS0(0x4c97d7, 0x4d10acu)) != 0) W(0x9ea0084u) = 1;             /* GetEnvironmentStringsW */
        else if ((narrow = SYS0(0x4c97eb, 0x4d10b0u)) != 0) W(0x9ea0084u) = 2;      /* GetEnvironmentStrings */
        else return 0;
    }
    if (W(0x9ea0084u) == 1) {
        if (wide == 0 && (wide = SYS0(0x4c9817, 0x4d10acu)) == 0) return 0;
        const uint16_t *e = (const uint16_t *)AT(wide);
        while (*e != 0) { do e++; while (*e != 0); e++; }
        const uint32_t n = (P(e) - wide) / 2 + 1;
        const uint32_t size = SYS(0x4c984f, 0x4d1180u, 0, 0, wide, n, 0, 0, 0, 0);  /* WideCharToMultiByte */
        uint32_t to = 0;
        if (size != 0 && (to = MALLOC(0x4c9858, size)) != 0 && SYS(0x4c9871, 0x4d1180u, 0, 0, wide, n, to, size, 0, 0) == 0) {
            gc1(0x4c987b, 0x4c2140u, to);            /* _free */
            to = 0;
        }
        SYS(0x4c988a, 0x4d10b4u, wide);              /* FreeEnvironmentStringsW */
        return to;
    }
    if (W(0x9ea0084u) != 2 || (narrow == 0 && (narrow = SYS0(0x4c989d, 0x4d10b0u)) == 0)) return 0;
    const uint8_t *e = AT(narrow);
    while (*e != 0) { do e++; while (*e != 0); e++; }
    const uint32_t size = P(e) - narrow + 1, to = MALLOC(0x4c98bf, size);
    if (to != 0) crt_memcpy(AT(to), AT(narrow), size);
    SYS(0x4c98db, 0x4d10b8u, narrow);                /* FreeEnvironmentStringsA */
    return to;
}
/* FUN_004cfafd */
uint32_t crt_getenv(const uint8_t *name)
{
    if (W(0x9ea1604u) == 0) return 0;
    if (W(0x9e9fed8u) == 0 && (W(0x9e9fee0u) == 0 || gc0(0x4cfb1b, 0x4cfe60u) != 0 || W(0x9e9fed8u) == 0)) return 0;   /* ___wtomb_environ */
    if (name == 0) return 0;
    const uint32_t n = crt_strlen(name);
    for (uint32_t e = W(0x9e9fed8u); W(e) != 0; e += 4)
        if (crt_strlen(AT(W(e))) > n && *AT(W(e) + n) == '=' && gc3(0x4cfb5b, 0x4cfe21u, W(e), P(name), n) == 0) return W(e) + n + 1;   /* __mbsnbicoll */
    return 0;
}

/* ---- the handles, the exit list ---- */
static void no_handles(uint32_t block) { for (uint32_t at = block; at < block + 0x100; at += 8) { *AT(at + 4) = 0; W(at) = 0xffffffffu; *AT(at + 5) = 10; } }
/* FUN_004c7aa7: the table of handles, with what a C program that started this one hands down, and the three standard ones */
uint32_t crt_ioinit(void)
{
    uint32_t start[17];                              /* STARTUPINFOA */
    const uint32_t first = MALLOC(0x4c7ab3, 0x100);
    if (first == 0) FAIL(0x4c7ac1, 27);
    W(0x9ea14e0u) = first;
    I(0x9ea15e0u) = 32;
    no_handles(first);
    SYS(0x4c7b00, 0x4d1138u, P(start));              /* GetStartupInfoA */
    if ((start[12] >> 16) != 0 && start[13] != 0) {  /* cbReserved2, lpReserved2: how many, their flags, the handles */
        int32_t n = I(start[13]);
        const uint32_t flags = start[13] + 4, handles = flags + (uint32_t)n;
        if (n >= 0x800) n = 0x800;
        for (uint32_t block = 0x9ea14e4u; I(0x9ea15e0u) < n; block += 4) {
            const uint32_t b = MALLOC(0x4c7b43, 0x100);
            if (b == 0) { n = I(0x9ea15e0u); break; }
            I(0x9ea15e0u) += 32;
            W(block) = b;
            no_handles(b);
        }
        for (int32_t k = 0; k < n; k++) {
            const uint32_t h = W(handles + 4u * (uint32_t)k);
            const uint8_t f = *AT(flags + (uint32_t)k);
            if (h == 0xffffffffu || (f & 1) == 0 || ((f & 8) == 0 && SYS(0x4c7ba6, 0x4d10d4u, h) == 0)) continue;   /* GetFileType */
            const uint32_t at = W(0x9ea14e0u + 4u * (uint32_t)(k >> 5)) + 8u * ((uint32_t)k & 31);
            W(at) = h;
            *AT(at + 4) = f;
        }
    }
    for (uint32_t k = 0; k < 3; k++) {
        const uint32_t at = W(0x9ea14e0u) + 8 * k;
        if (W(at) != 0xffffffffu) { *AT(at + 4) |= 0x80; continue; }
        *AT(at + 4) = 0x81;
        const uint32_t h = SYS(0x4c7bff, 0x4d10d8u, k == 0 ? -10u : k == 1 ? -11u : -12u);   /* GetStdHandle */
        const uint32_t kind = h != 0xffffffffu ? SYS(0x4c7c0d, 0x4d10d4u, h) : 0;
        if (kind != 0) W(at) = h;
        if (kind == 0 || (kind & 0xff) == 2) *AT(at + 4) |= 0x40;   /* none, or a console */
        else if ((kind & 0xff) == 3) *AT(at + 4) |= 8;
    }
    return SYS(0x4c7c44, 0x4d10dcu, W(0x9ea15e0u));  /* SetHandleCount */
}
/* FUN_004cd66f: the table of FILEs, the first twenty in the library's own data */
void crt_initstdio(void)
{
    int32_t n = I(0x9ea12a0u);
    if (n == 0) n = I(0x9ea12a0u) = 512;
    else if (n < 20) n = I(0x9ea12a0u) = 20;
    if ((W(0x9ea0284u) = gc2(0x4cd691, 0x4c453fu, (uint32_t)n, 4)) == 0) {   /* _calloc */
        I(0x9ea12a0u) = 20;
        if ((W(0x9ea0284u) = gc2(0x4cd6aa, 0x4c453fu, 20, 4)) == 0) FAIL(0x4cd6bc, 26);
    }
    for (uint32_t k = 0; k < 20; k++) W(W(0x9ea0284u) + 4 * k) = 0x5381c8u + 0x20 * k;
    for (uint32_t k = 0; k < 3; k++) {
        const uint32_t h = W(W(0x9ea14e0u) + 8 * k);
        if (h == 0xffffffffu || h == 0) W(0x5381d8u + 0x20 * k) = 0xffffffffu;
    }
}
/* FUN_004c2671 */
uint32_t crt_onexit(uint32_t fn)
{
    const uint32_t list = W(0x9ea1610u), used = W(0x9ea160cu) - list;
    if (gc1(0x4c2678, 0x4c7eecu, list) < used + 4) { /* __msize */
        const uint32_t more = gc2(0x4c26a6, 0x4c7dccu, list, gc1(0x4c2697, 0x4c7eecu, list) + 16);   /* _realloc */
        if (more == 0) return 0;
        W(0x9ea1610u) = more;
        W(0x9ea160cu) = more + (uint32_t)((int32_t)used >> 2) * 4;
    }
    W(W(0x9ea160cu)) = fn;
    W(0x9ea160cu) += 4;
    return fn;
}
/* FUN_004c26de */
int32_t crt_atexit(uint32_t fn) { return gc1(0x4c26e2, 0x4c2671u, fn) != 0 ? 0 : -1; }   /* __onexit */
/* FUN_004c26f0 */
void crt_onexitinit(void)
{
    if ((W(0x9ea1610u) = MALLOC(0x4c26f5, 0x80)) == 0) FAIL(0x4c2706, 24);
    W(W(0x9ea1610u)) = 0;
    W(0x9ea160cu) = W(0x9ea1610u);
}

/* ---- the time zone ---- */
#define ZONE W(0x538450u)                            /* seconds behind Greenwich */
#define HAS_SUMMER W(0x538454u)
#define SUMMER_BIAS I(0x538458u)
#define NAME AT(W(0x5384dcu))
#define SUMMER_NAME AT(W(0x5384e0u))
/* FUN_004ce57c */
void crt_tzset_once(void) { if (W(0x9ea0210u) == 0) { gc0(0x4ce585, 0x4ce591u); W(0x9ea0210u)++; } }   /* __tzset */
static void zone_name(uint32_t site, uint32_t from, uint8_t *to)
{
    uint32_t odd;
    if (SYS(site, 0x4d1180u, W(0x9ea00c8u), 0x220, from, 0xffffffffu, P(to), 63, 0, P(&odd)) != 0 && odd == 0) to[63] = 0;   /* WideCharToMultiByte */
    else to[0] = 0;
}
static const uint8_t *digits(const uint8_t *p) { while (*p >= '0' && *p <= '9') p++; return p; }
/* FUN_004ce591 */
void crt_tzset(void)
{
    W(0x9ea0158u) = 0;
    W(0x5384f8u) = W(0x5384e8u) = 0xffffffffu;
    const uint32_t tz = gc1(0x4ce5b4, 0x4cfafdu, 0x4dbcf0u);   /* _getenv("TZ") */
    if (tz == 0) {
        if (SYS(0x4ce5c9, 0x4d114cu, 0x9ea0160u) == 0xffffffffu) return;   /* GetTimeZoneInformation */
        W(0x9ea0158u) = 1;
        ZONE = 60 * W(0x9ea0160u);
        if (H(0x9ea01a6u) != 0) ZONE += 60 * W(0x9ea01b4u);
        HAS_SUMMER = H(0x9ea01fau) != 0 && W(0x9ea0208u) != 0;
        SUMMER_BIAS = HAS_SUMMER != 0 ? (int32_t)(60 * (W(0x9ea0208u) - W(0x9ea01b4u))) : 0;
        zone_name(0x4ce65e, 0x9ea0164u, NAME);
        zone_name(0x4ce698, 0x9ea01b8u, SUMMER_NAME);
        return;
    }
    const uint8_t *p = AT(tz);                       /* PST8PDT: a name, the hours, a name */
    if (*p == 0 || (W(0x9ea020cu) != 0 && strcmp((const char *)p, (const char *)AT(W(0x9ea020cu))) == 0)) return;
    gc1(0x4ce6e3, 0x4c2140u, W(0x9ea020cu));         /* _free */
    if ((W(0x9ea020cu) = MALLOC(0x4ce6f0, crt_strlen(p) + 1)) == 0) return;
    crt_strcpy(AT(W(0x9ea020cu)), p);
    crt_strncpy(NAME, p, 3);
    p += 3;
    NAME[3] = 0;
    int minus = 0;
    if (*p == '-') { minus = 1; p++; }
    ZONE = 3600 * gc1(0x4ce733, 0x4c2860u, P(p));    /* _atol */
    while (*p == '+' || (*p >= '0' && *p <= '9')) p++;
    if (*p == ':') {
        p++;
        ZONE += 60 * gc1(0x4ce761, 0x4c2860u, P(p));
        p = digits(p);
        if (*p == ':') {
            p++;
            ZONE += gc1(0x4ce78c, 0x4c2860u, P(p));
            p = digits(p);
        }
    }
    if (minus) ZONE = 0 - ZONE;
    HAS_SUMMER = (uint32_t)(int32_t)(int8_t)*p;
    if (*p != 0) { crt_strncpy(SUMMER_NAME, p, 3); SUMMER_NAME[3] = 0; }
    else SUMMER_NAME[0] = 0;
}
/* FUN_004ce99b: the day and the millisecond summer time starts or ends on: the n-th weekday of a month (5: the last), or a date */
void crt_cvtdate(int32_t start, int32_t by_week, int32_t year, int32_t month, int32_t week, int32_t weekday, int32_t day, int32_t hour, int32_t minute, int32_t second, int32_t ms)
{
    const int32_t *const before = (const int32_t *)AT((year & 3) == 0 ? 0x538500u : 0x538534u);   /* the days before each month, less one. Quirk: [0] of the leap years' holds the result below */
    int32_t d;
    if (by_week == 1) {
        const int32_t first = before[month] + 1, on = (365 * year + ((year - 1) >> 2) + first - 25563) % 7;
        d = first + 7 * week - on + weekday - (on < weekday ? 7 : 0);
        if (week == 5 && d > before[month + 1]) d -= 7;
    } else d = before[month] + day;
    if (start == 1) {
        I(0x5384ecu) = d;
        I(0x5384e8u) = year;
        I(0x5384f0u) = ms + 1000 * (second + 60 * (minute + 60 * hour));
        return;
    }
    int32_t at = ms + 1000 * (second + SUMMER_BIAS + 60 * (minute + 60 * hour));
    if (at < 0) { at += 86400000; d--; }
    else if (at >= 86400000) { at -= 86400000; d++; }
    I(0x538500u) = at;
    I(0x5384fcu) = d;
    I(0x5384f8u) = year;
}
static void cvt(uint32_t site, int32_t start, int32_t year, uint32_t z)   /* z: a SYSTEMTIME; its year 0: the n-th weekday */
{
    const int by_week = H(z) == 0;
    const uint32_t a[11] = { (uint32_t)start, by_week, (uint32_t)year, H(z + 2), by_week ? H(z + 6) : 0u, by_week ? H(z + 4) : 0u, by_week ? 0u : H(z + 6), H(z + 8), H(z + 10), H(z + 12), H(z + 14) };
    gcn(site, 0x4ce99bu, 11, a);                     /* _cvtdate */
}
/* FUN_004ce7ef */
int32_t crt_isindst(const int32_t *tm)
{
    if (HAS_SUMMER == 0) return 0;
    const int32_t year = tm[5], day = tm[7];
    if (year != I(0x5384e8u) || year != I(0x5384f8u)) {
        if (W(0x9ea0158u) != 0) { cvt(0x4ce888, 1, year, 0x9ea01f8u); cvt(0x4ce8d7, 0, year, 0x9ea01a4u); }
        else {                                       /* none known: first Sunday of April, last of October, at two */
            const uint32_t a[11] = { 1, 1, (uint32_t)year, 4, 1, 0, 0, 2, 0, 0, 0 }, b[11] = { 0, 1, (uint32_t)year, 10, 5, 0, 0, 2, 0, 0, 0 };
            gcn(0x4ce906, 0x4ce99bu, 11, a);
            gcn(0x4ce91b, 0x4ce99bu, 11, b);
        }
    }
    const int32_t from = I(0x5384ecu), to = I(0x5384fcu);
    if (from < to) {
        if (day < from || day > to) return 0;
        if (day > from && day < to) return 1;
    } else {                                         /* the southern half */
        if (day < to || day > from) return 1;
        if (day > to && day < from) return 0;
    }
    const int32_t ms = 1000 * (tm[0] + 60 * (tm[1] + 60 * tm[2]));
    return day == from ? ms >= I(0x5384f0u) : ms < I(0x538500u);
}
