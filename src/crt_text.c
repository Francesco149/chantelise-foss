/* crt_text.c — src/crt_text.h */
#include "crt_text.h"
#include "crt_locale.h"
#include "crt_pure.h"
#include "gate.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((uint8_t *)(uintptr_t)(a))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define SYS(site, slot, ...) gcn(site, W(slot), sizeof((uint32_t[]){ __VA_ARGS__ }) / 4, (uint32_t[]){ __VA_ARGS__ })   /* through retail's import table */
#define MALLOC(site, n) gc1(site, 0x4c22adu, n)
#define FREE(site, p) gc1(site, 0x4c2140u, p)
#define ERRNO I(0x9e9feb0u)
#define OS_ERRNO W(0x9e9feb4u)
#define CTYPE_LCID W(0x9ea00b8u)                             /* the locale of LC_CTYPE; 0: "C" */
#define LOCALE_CP W(0x9ea00c8u)
#define WIDEST I(0x5374ecu)                                  /* bytes in the widest character */
#define LEAD(c) ((*AT(W(0x5372e0u) + 2u * (uint32_t)(uint8_t)(c) + 1) & 0x80) != 0)

/* ---- strings ---- */
/* FUN_004cba30 */
int32_t crt_strcmp(const uint8_t *a, const uint8_t *b)
{
    while (*a == *b) { if (*a == 0) return 0; a++; b++; }
    return *a < *b ? -1 : 1;
}
/* FUN_004cad50 */
uint8_t *crt_strcat(uint8_t *to, const uint8_t *from) { crt_strcpy(to + crt_strlen(to), from); return to; }
/* FUN_004cbc00 */
int32_t crt_strncmp(const uint8_t *a, const uint8_t *b, uint32_t n)
{
    for (; n != 0; n--, a++, b++) {
        if (*a != *b) return *a < *b ? -1 : 1;
        if (*a == 0) return 0;
    }
    return 0;
}
static int among(uint8_t c, const uint8_t *set) { for (; *set != 0; set++) if (*set == c) return 1; return 0; }
/* FUN_004cbbc0 */
uint32_t crt_strcspn(const uint8_t *s, const uint8_t *set) { uint32_t n = 0; while (s[n] != 0 && !among(s[n], set)) n++; return n; }
/* FUN_004cbc40 */
uint32_t crt_strpbrk(const uint8_t *s, const uint8_t *set) { while (*s != 0 && !among(*s, set)) s++; return *s != 0 ? P(s) : 0; }
/* FUN_004d0420: where c is, the end's zero too; 0: nowhere */
uint32_t crt_strchr(const uint8_t *s, uint32_t c) { for (; *s != (uint8_t)c; s++) if (*s == 0) return 0; return P(s); }
/* FUN_004d0391 */
uint32_t crt_mbschr(const uint8_t *s, uint32_t c)
{
    if (W(0x9ea12bcu) == 0) return crt_strchr(s, c);         /* a single byte code page */
    for (; *s != 0; s++) {
        if ((*AT(0x9ea13c1u + *s) & 4) != 0) {
            const uint32_t lead = *s++;
            if (*s == 0) return 0;
            if (c == (*s | lead << 8)) return P(s - 1);
        } else if (c == *s) break;
    }
    return c == *s ? P(s) : 0;
}

/* ---- the locale. A category k = 0 .. 5 has three words at 0x5370a8 + 12 k: its title, the locale's name, what sets it up ---- */
#define TITLE(k) W(0x5370a8u + 12u * (k))
#define NAME(k) W(0x5370acu + 12u * (k))
#define ALL_NAMES NAME(0)
#define LCID_OF(k) W(0x9ea00b0u + 4u * (k))
#define ID_OF(k) (0x9ea00d0u + 6u * (k))                     /* language, country, code page */
#define SET_UP(k) W(0x5370b0u + 12u * (k))
#define NAME_C 0x536f9cu                                     /* "C", the one name that was not allocated */
#define FULL_NAME 0x537024u                          /* the last name looked up, in full .. */
#define ASKED_NAME 0x536fa0u                         /* .. and as it was asked for */

/* FUN_004c3d7f: a locale's full name, its numbers and code page. "C": all zero; else the last name asked for is kept with its answer */
uint32_t crt_expandlocale(const uint8_t *name, uint8_t *out, uint8_t *id, uint32_t *cp)
{
    if (name == 0) return 0;
    if (name[0] == 'C' && name[1] == 0) {
        out[1] = 0;
        out[0] = 'C';
        if (id != 0) crt_memset(id, 0, 6);
        if (cp != 0) *cp = 0;
        return P(out);
    }
    if (crt_strcmp(AT(FULL_NAME), name) != 0 && crt_strcmp(AT(ASKED_NAME), name) != 0) {
        uint8_t *parts = (uint8_t *)g_gate.buf(0x4c3d7fu);                                    /* 0x88 bytes in retail's frame: globals keep pointers into it */
        if (crt_lc_strtolc(parts, name) != 0) return 0;
        if (gc3(0x4c3e19, 0x4cbc7au, P(parts), 0x9e9ff24u, P(parts)) == 0) return 0;          /* ___get_qualified_locale */
        W(0x9e9ff2cu) = *(uint16_t *)(uintptr_t)0x9e9ff28u;
        crt_lc_lctostr(AT(FULL_NAME), parts);
        crt_strcpy(AT(ASKED_NAME), *name != 0 ? name : AT(FULL_NAME));
    }
    if (id != 0) crt_memcpy(id, AT(0x9e9ff24u), 6);
    if (cp != 0) *cp = W(0x9e9ff2cu);
    crt_strcpy(out, AT(FULL_NAME));
    return FULL_NAME;
}
/* FUN_004c3bab */
uint32_t crt_setlocale_set_cat(uint32_t k, const uint8_t *name)
{
    uint8_t full[132], id[8];
    uint32_t cp;
    if (gcn(0x4c3bcd, 0x4c3d7fu, 5, (uint32_t[]){ P(name), P(full), P(id), P(&cp), k }) == 0) return 0;   /* __expandlocale */
    const uint32_t mine = MALLOC(0x4c3beb, crt_strlen(full) + 1);
    if (mine == 0) return 0;
    const uint32_t old = NAME(k), old_lcid = LCID_OF(k), old_cp = LOCALE_CP;
    NAME(k) = P(crt_strcpy(AT(mine), full));
    LCID_OF(k) = *(uint16_t *)(void *)id;
    crt_memcpy(AT(ID_OF(k)), id, 6);
    if (k == 2) LOCALE_CP = cp;
    if (k == 1) W(0x9ea00ccu) = cp;
    if (gc0(0x4c3c7c, SET_UP(k)) != 0) {             /* failed: all as before but the three numbers at ID_OF(k), which retail puts aside and forgets */
        NAME(k) = old;
        FREE(0x4c3c92, mine);
        LCID_OF(k) = old_lcid;
        LOCALE_CP = old_cp;
        return 0;
    }
    if (old != NAME_C) FREE(0x4c3cb5, old);
    return NAME(k);
}
/* FUN_004c3cc6: one name if all categories have the same, else "LC_COLLATE=..;LC_CTYPE=..;.." */
uint32_t crt_setlocale_get_all(void)
{
    int same = 1;
    if (ALL_NAMES == 0) ALL_NAMES = MALLOC(0x4c3cdb, 0x351);
    *AT(ALL_NAMES) = 0;
    for (uint32_t k = 1; k <= 5; k++) {
        if (k > 1) {
            crt_strcat(AT(ALL_NAMES), AT(0x4db06cu));                                         /* ";" */
            if (crt_strcmp(AT(NAME(k - 1)), AT(NAME(k))) != 0) same = 0;
        }
        crt_strcats(AT(ALL_NAMES), 3, (uint32_t[]){ TITLE(k), 0x4db074u, NAME(k) });          /* "=" */
    }
    if (!same) return ALL_NAMES;
    FREE(0x4c3d6c, ALL_NAMES);
    ALL_NAMES = 0;
    return NAME(2);
}
/* FUN_004c39a5 */
uint32_t crt_setlocale(int32_t category, const uint8_t *name)
{
    if (category < 0 || category > 5) return 0;
    if (category != 0) return name != 0 ? gc2(0x4c39d4, 0x4c3babu, (uint32_t)category, P(name)) : NAME((uint32_t)category);
    if (name == 0) return gc0(0x4c3b9d, 0x4c3cc6u);  /* __setlocale_get_all */
    uint8_t one[132];
    int set = 0;
    if (name[0] == 'L' && name[1] == 'C' && name[2] == '_') {   /* what get_all makes: title=name;title=name .. */
        const uint8_t *at = name;
        uint32_t e = crt_strpbrk(at, AT(0x4db070u));             /* "=;" */
        if (e == 0) return 0;
        for (;;) {
            const uint32_t n = e - P(at);
            if (n == 0 || *AT(e) == ';') return 0;
            uint32_t k = 1;
            while (k <= 5 && !(crt_strncmp(AT(TITLE(k)), at, n) == 0 && crt_strlen(AT(TITLE(k))) == n)) k++;
            const uint8_t *value = AT(e + 1);
            const uint32_t m = crt_strcspn(value, AT(0x4db06cu));
            if (m == 0 && *value != ';') return 0;
            if (k <= 5) {
                crt_strncpy(one, value, m);
                one[m] = 0;
                if (gc2(0x4c3ac9, 0x4c3babu, k, P(one)) != 0) set++;
            }
            at = value + m;
            if (*at == 0 || *++at == 0) break;
            e = crt_strpbrk(at, AT(0x4db070u));
            if (e == 0) return 0;
        }
        return set != 0 ? gc0(0x4c3b9d, 0x4c3cc6u) : 0;
    }
    if (gcn(0x4c3b1f, 0x4c3d7fu, 5, (uint32_t[]){ P(name), P(one), 0, 0, 0 }) == 0) return 0;
    int all = 1;
    for (uint32_t k = 1; k <= 5; k++) {
        if (crt_strcmp(one, AT(NAME(k))) == 0 || gc2(0x4c3b54, 0x4c3babu, k, P(one)) != 0) set++;
        else all = 0;
    }
    if (!all) return set != 0 ? gc0(0x4c3b9d, 0x4c3cc6u) : 0;
    const uint32_t r = gc0(0x4c3b7a, 0x4c3cc6u);
    FREE(0x4c3b87, ALL_NAMES);
    ALL_NAMES = 0;
    return r;
}

/* ---- through the system's Unicode ---- Which half of the API there is (1: wide, 2: narrow) is asked once a function, with one character:
 * L"\0" at 0x4dbc84, "\0" at 0x4dbc80. The wide copies are on the stack. Retail does that in a __try: a text of more than the stack's rest (1 MB)
 * gives 0 there; here it is a stack overflow. PORT-DEBT(crt-text-stack): its callers hand over one character, 256 characters or a variable's name */
#define WIDE(n) ((uint16_t *)__builtin_alloca(2 * (n)))
#define WIDE_ONE 0x4dbc84u
#define NARROW_ONE 0x4dbc80u
#define TO_WIDE(site, cp, flags, s, n, to, room) SYS(site, 0x4d10a4u, cp, flags, P(s), (uint32_t)(n), P(to), (uint32_t)(room))   /* MultiByteToWideChar */

/* FUN_004ce08d: GetStringType over a narrow text */
int32_t crt_string_type(uint32_t info, const uint8_t *s, int32_t n, uint16_t *to, uint32_t cp, uint32_t lcid, uint32_t strict)
{
    uint16_t kind;
    if (W(0x9ea0150u) == 0) {
        if (SYS(0x4ce0cc, 0x4d1084u, 1, WIDE_ONE, 1, P(&kind)) != 0) W(0x9ea0150u) = 1;              /* GetStringTypeW */
        else if (SYS(0x4ce0e6, 0x4d1088u, 0, 1, NARROW_ONE, 1, P(&kind)) != 0) W(0x9ea0150u) = 2;    /* GetStringTypeA */
    }
    if (W(0x9ea0150u) == 2) return (int32_t)SYS(0x4ce11a, 0x4d1088u, lcid != 0 ? lcid : CTYPE_LCID, info, P(s), (uint32_t)n, P(to));
    if (W(0x9ea0150u) != 1) return 0;
    if (cp == 0) cp = LOCALE_CP;
    const uint32_t k = TO_WIDE(0x4ce152, cp, strict != 0 ? 9 : 1, s, n, 0, 0);
    if (k == 0) return 0;
    uint16_t *wide = WIDE(k);
    crt_memset((uint8_t *)wide, 0, 2 * k);
    const uint32_t m = TO_WIDE(0x4ce1a8, cp, 1, s, n, wide, k);
    return m != 0 ? (int32_t)SYS(0x4ce1ba, 0x4d1084u, info, P(wide), m, P(to)) : 0;
}
/* FUN_004ce32d: LCMapString over a narrow text; 0x400: a sort key, bytes and not text */
int32_t crt_lcmap(uint32_t lcid, uint32_t flags, const uint8_t *s, int32_t n, uint8_t *to, int32_t room, uint32_t cp, uint32_t strict)
{
    if (W(0x9ea0154u) == 0) {
        if (SYS(0x4ce36f, 0x4d107cu, 0, 0x100, WIDE_ONE, 1, 0, 0) != 0) W(0x9ea0154u) = 1;           /* LCMapStringW */
        else if (SYS(0x4ce38b, 0x4d1080u, 0, 0x100, NARROW_ONE, 1, 0, 0) != 0) W(0x9ea0154u) = 2;    /* LCMapStringA */
    }
    if (n > 0) n = (int32_t)crt_strncnt(s, (uint32_t)n);
    if (W(0x9ea0154u) == 2) return (int32_t)SYS(0x4ce3d4, 0x4d1080u, lcid, flags, P(s), (uint32_t)n, P(to), (uint32_t)room);
    if (W(0x9ea0154u) != 1) return 0;
    if (cp == 0) cp = LOCALE_CP;
    const uint32_t k = TO_WIDE(0x4ce40c, cp, strict != 0 ? 9 : 1, s, n, 0, 0);
    if (k == 0) return 0;
    uint16_t *wide = WIDE(k);
    if (TO_WIDE(0x4ce464, cp, 1, s, n, wide, k) == 0) return 0;
    uint32_t m = SYS(0x4ce47a, 0x4d107cu, lcid, flags, P(wide), k, 0, 0);
    if (m == 0) return 0;
    if ((flags & 0x400) != 0) {
        if (room == 0) return (int32_t)m;
        if ((int32_t)m > room) return 0;
        return SYS(0x4ce4ad, 0x4d107cu, lcid, flags, P(wide), k, P(to), (uint32_t)room) != 0 ? (int32_t)m : 0;
    }
    uint16_t *mapped = WIDE(m);
    if (SYS(0x4ce515, 0x4d107cu, lcid, flags, P(wide), k, P(mapped), m) == 0) return 0;
    return (int32_t)SYS(0x4ce53a, 0x4d1180u, cp, 0x220, P(mapped), m, room != 0 ? P(to) : 0, (uint32_t)room, 0, 0);   /* WideCharToMultiByte */
}
/* a text of one byte against nothing: that byte alone is no character if it is a first half */
static int half(const uint8_t *info, uint8_t c)
{
    if (*(const uint32_t *)(const void *)info < 2) return 0;
    for (const uint8_t *r = info + 6; r[0] != 0 && r[1] != 0; r += 2) if (c >= r[0] && c <= r[1]) return 1;
    return 0;
}
/* FUN_004cfece: CompareString over narrow texts: 1 less, 2 equal, 3 greater, 0 failed */
int32_t crt_compare(uint32_t lcid, uint32_t flags, const uint8_t *a, int32_t na, const uint8_t *b, int32_t nb, uint32_t cp)
{
    if (W(0x9ea0254u) == 0) {
        if (SYS(0x4cff0c, 0x4d1060u, 0, 0, WIDE_ONE, 1, WIDE_ONE, 1) != 0) W(0x9ea0254u) = 1;          /* CompareStringW */
        else if (SYS(0x4cff29, 0x4d1064u, 0, 0, NARROW_ONE, 1, NARROW_ONE, 1) != 0) W(0x9ea0254u) = 2; /* CompareStringA */
    }
    if (na > 0) na = (int32_t)crt_strncnt(a, (uint32_t)na);
    if (nb > 0) nb = (int32_t)crt_strncnt(b, (uint32_t)nb);
    if (W(0x9ea0254u) == 2) return (int32_t)SYS(0x4cff87, 0x4d1064u, lcid, flags, P(a), (uint32_t)na, P(b), (uint32_t)nb);
    if (W(0x9ea0254u) != 1) return 0;
    if (cp == 0) cp = LOCALE_CP;
    if (na == 0 || nb == 0) {
        if (na == nb) return 2;
        if (nb > 1) return 1;
        if (na > 1) return 3;
        uint8_t info[20];
        if (SYS(0x4cffd8, 0x4d10c8u, cp, P(info)) == 0) return 0;                                      /* GetCPInfo */
        if (na > 0) return half(info, *a) ? 2 : 3;
        if (nb > 0) return half(info, *b) ? 2 : 1;
    }
    const uint32_t ka = TO_WIDE(0x4d0057, cp, 9, a, na, 0, 0);
    if (ka == 0) return 0;
    uint16_t *wa = WIDE(ka);
    if (TO_WIDE(0x4d00b8, cp, 1, a, na, wa, ka) == 0) return 0;
    const uint32_t kb = TO_WIDE(0x4d00cb, cp, 9, b, nb, 0, 0);
    if (kb == 0) return 0;
    uint16_t *wb = WIDE(kb);
    if (TO_WIDE(0x4d0117, cp, 1, b, nb, wb, kb) == 0) return 0;
    return (int32_t)SYS(0x4d012f, 0x4d1060u, lcid, flags, P(wa), ka, P(wb), kb);
}
/* FUN_004cfe21: n characters without regard to case, by the multibyte code page: < 0, 0, > 0 */
int32_t crt_mbsnbicoll(const uint8_t *a, const uint8_t *b, uint32_t n)
{
    if (n == 0) return 0;
    const int32_t r = (int32_t)gcn(0x4cfe48, 0x4cfeceu, 7, (uint32_t[]){ W(0x9ea14c4u), 1, P(a), n, P(b), n, W(0x9ea12a4u) });
    return r != 0 ? r - 2 : 0x7fffffff;
}
/* FUN_004cc98c */
int32_t crt_tolower(int32_t c)
{
    if (CTYPE_LCID == 0) return c >= 'A' && c <= 'Z' ? c + 32 : c;
    if (c < 256 && (WIDEST > 1 ? gc2(0x4cc9d2, 0x4c80dbu, (uint32_t)c, 1) : *AT(W(0x5372e0u) + 2u * (uint32_t)c) & 1u) == 0) return c;
    uint8_t s[2] = { (uint8_t)c }, low[4];
    uint32_t n = 1;
    if (LEAD(c >> 8)) { s[0] = (uint8_t)(c >> 8); s[1] = (uint8_t)c; n = 2; }
    const uint32_t r = gcn(0x4cca2f, 0x4ce32du, 8, (uint32_t[]){ CTYPE_LCID, 0x100, P(s), n, P(low), 3, 0, 1 });   /* ___crtLCMapStringA */
    return r == 0 ? c : r == 1 ? low[0] : low[0] | low[1] << 8;
}
/* FUN_004cda4b */
int32_t crt_wctomb(uint8_t *to, uint32_t c)
{
    if (to == 0) return 0;
    if (CTYPE_LCID == 0) {
        if ((uint16_t)c <= 0xff) { *to = (uint8_t)c; return 1; }
    } else {
        uint32_t odd = 0;
        uint16_t w = (uint16_t)c;
        const uint32_t r = SYS(0x4cda94, 0x4d1180u, LOCALE_CP, 0x220, P(&w), 1, P(to), (uint32_t)WIDEST, 0, P(&odd));
        if (r != 0 && odd == 0) return (int32_t)r;
    }
    ERRNO = 42;                                      /* EILSEQ */
    return -1;
}
/* FUN_004ce1d6 */
int32_t crt_mbtowc(uint16_t *to, const uint8_t *s, uint32_t n)
{
    if (s == 0 || n == 0) return 0;
    if (*s == 0) { if (to != 0) *to = 0; return 0; }
    if (CTYPE_LCID == 0) { if (to != 0) *to = *s; return 1; }
    if (!LEAD(*s)) {
        if (TO_WIDE(0x4ce28e, LOCALE_CP, 9, s, 1, to, to != 0) != 0) return 1;
    } else if (WIDEST > 1 && (int32_t)n < WIDEST) {
    } else {
        if (WIDEST > 1 && TO_WIDE(0x4ce24f, LOCALE_CP, 9, s, WIDEST, to, to != 0) != 0) return WIDEST;
        if (n >= (uint32_t)WIDEST && s[1] != 0) return WIDEST;
    }
    ERRNO = 42;
    return -1;
}

/* ---- files ---- */
#define FD_FLAGS(fd) (AT(W(0x9ea14e0u + 4u * (uint32_t)((fd) >> 5)) + 8u * ((uint32_t)(fd) & 31) + 4))   /* 1 open, 0x80 text */
#define FD_OPEN(fd) ((uint32_t)(fd) < W(0x9ea15e0u) && (*FD_FLAGS(fd) & 1) != 0)
/* FUN_004cfdab: 0x4000 text, 0x8000 binary; the mode before */
int32_t crt_setmode(int32_t fd, int32_t mode)
{
    if (!FD_OPEN(fd)) { ERRNO = 9; return -1; }
    uint8_t *f = FD_FLAGS(fd);
    const int was = (*f & 0x80) != 0;
    if (mode == 0x8000) *f &= 0x7f;
    else if (mode == 0x4000) *f |= 0x80;
    else { ERRNO = 22; return -1; }
    return was ? 0x4000 : 0x8000;
}
/* FUN_004cf5a9: longer: filled with zeros; the place in the file stays */
int32_t crt_chsize(int32_t fd, int32_t size)
{
    if (!FD_OPEN(fd)) { ERRNO = 9; return -1; }
    int32_t r = 0;
    const uint32_t place = gc3(0x4cf5e9, 0x4c7c52u, (uint32_t)fd, 0, 1);                     /* __lseek */
    if (place == 0xffffffffu) return -1;
    const uint32_t end = gc3(0x4cf601, 0x4c7c52u, (uint32_t)fd, 0, 2);
    if (end == 0xffffffffu) return -1;
    int32_t more = size - (int32_t)end;
    if (more > 0) {
        uint8_t zeros[4096];
        crt_memset(zeros, 0, sizeof zeros);
        const uint32_t mode = gc2(0x4cf634, 0x4cfdabu, (uint32_t)fd, 0x8000);
        while (more > 0) {
            const uint32_t n = gc3(0x4cf653, 0x4c8c01u, (uint32_t)fd, P(zeros), more < 4096 ? (uint32_t)more : 4096);   /* __write */
            if (n == 0xffffffffu) { if (OS_ERRNO == 5) ERRNO = 13; r = -1; break; }
            more -= (int32_t)n;
        }
        gc2(0x4cf682, 0x4cfdabu, (uint32_t)fd, mode);
    } else if (more < 0) {
        gc3(0x4cf693, 0x4c7c52u, (uint32_t)fd, (uint32_t)size, 0);
        const uint32_t h = gc1(0x4cf699, 0x4cd5dbu, (uint32_t)fd);                            /* __get_osfhandle */
        if (gc1(0x4cf6a2, W(0x4d106cu), h) == 0) { ERRNO = 13; OS_ERRNO = gc0(0x4cf6c0, W(0x4d1170u)); r = -1; }   /* SetEndOfFile, GetLastError */
    }
    gc3(0x4cf6d1, 0x4c7c52u, (uint32_t)fd, place, 0);
    return r;
}

/* ---- the environment, changed ---- */
#define ENVIRON W(0x9e9fed8u)                                /* the narrow table; what start-up made of it: 0x9e9fedc; the wide one: 0x9e9fee0 */
#define WENVIRON W(0x9e9fee0u)
/* FUN_004d02d2 */
int32_t crt_findenv(const uint8_t *name, uint32_t n)
{
    uint32_t e = ENVIRON;
    for (; W(e) != 0; e += 4)
        if (gc3(0x4d02ea, 0x4cfe21u, P(name), W(e), n) == 0) {                                /* __mbsnbicoll */
            const uint8_t c = *AT(W(e) + n);
            if (c == '=' || c == 0) return (int32_t)(e - ENVIRON) >> 2;
        }
    return -((int32_t)(e - ENVIRON) >> 2);
}
/* FUN_004d032a */
uint32_t crt_copy_environ(uint32_t from)
{
    if (from == 0) return 0;
    uint32_t n = 0;
    while (W(from + 4 * n) != 0) n++;
    const uint32_t copy = MALLOC(0x4d0356, 4 * n + 4);
    if (copy == 0) gc1(0x4d0366, 0x4c2fbfu, 9);      /* __amsg_exit */
    uint32_t k = 0;
    for (; W(from + 4 * k) != 0; k++) W(copy + 4 * k) = gc1(0x4d0378, 0x4c397au, W(from + 4 * k));   /* __strdup */
    W(copy + 4 * k) = 0;
    return copy;
}
/* FUN_004d014b: "NAME=value" (kept, not copied), "NAME=": taken out */
int32_t crt_setenv(const uint8_t *text, int32_t tell_system)
{
    if (text == 0) return -1;
    const uint32_t eq = crt_mbschr(text, '=');
    if (eq == 0 || eq == P(text)) return -1;
    const int out = *AT(eq + 1) == 0;
    if (ENVIRON == W(0x9e9fedcu)) ENVIRON = gc1(0x4d018a, 0x4d032au, ENVIRON);
    if (ENVIRON == 0) {
        if (tell_system != 0 && WENVIRON != 0) {
            if (gc0(0x4d01a6, 0x4cfe60u) != 0) return -1;                                     /* ___wtomb_environ */
        } else {
            if (out) return 0;
            ENVIRON = MALLOC(0x4d01c1, 4);
            if (ENVIRON == 0) return -1;
            W(ENVIRON) = 0;
            if (WENVIRON == 0) {
                WENVIRON = MALLOC(0x4d01dc, 4);
                if (WENVIRON == 0) return -1;
                W(WENVIRON) = 0;
            }
        }
    }
    const uint32_t table = ENVIRON;
    int32_t k = (int32_t)gc2(0x4d01fd, 0x4d02d2u, P(text), eq - P(text));                     /* _findenv */
    if (k >= 0 && W(table) != 0) {
        const uint32_t at = table + 4u * (uint32_t)k;
        if (out) {
            FREE(0x4d0219, W(at));
            for (uint32_t e = at; W(e) != 0; e += 4, k++) W(e) = W(e + 4);
            const uint32_t less = gc2(0x4d0238, 0x4c7dccu, table, 4u * (uint32_t)k);          /* _realloc */
            if (less != 0) ENVIRON = less;
        } else W(at) = P(text);                      /* quirk: the old text is not freed */
    } else {
        if (out) return 0;
        if (k < 0) k = -k;
        const uint32_t more = gc2(0x4d0260, 0x4c7dccu, table, 4u * (uint32_t)k + 8);
        if (more == 0) return -1;
        W(more + 4u * (uint32_t)k) = P(text);
        W(more + 4u * (uint32_t)k + 4) = 0;
        ENVIRON = more;
    }
    if (tell_system != 0) {
        const uint32_t copy = MALLOC(0x4d0290, crt_strlen(text) + 2);
        if (copy != 0) {
            crt_strcpy(AT(copy), text);
            const uint32_t value = copy + (eq - P(text));
            *AT(value) = 0;
            SYS(0x4d02be, 0x4d105cu, copy, out ? 0 : value + 1);                              /* SetEnvironmentVariableA */
            FREE(0x4d02c5, copy);
        }
    }
    return 0;
}
/* FUN_004cfe60: the narrow environment out of the wide one */
int32_t crt_wtomb_environ(void)
{
    for (uint32_t e = WENVIRON; W(e) != 0; e += 4) {
        const uint32_t n = SYS(0x4cfe83, 0x4d1180u, 1, 0, W(e), 0xffffffffu, 0, 0, 0, 0);     /* WideCharToMultiByte */
        if (n == 0) return -1;
        const uint32_t text = MALLOC(0x4cfe8c, n);
        if (text == 0 || SYS(0x4cfea5, 0x4d1180u, 1, 0, W(e), 0xffffffffu, text, n, 0, 0) == 0) return -1;
        gc2(0x4cfeb0, 0x4d014bu, text, 0);           /* ___crtsetenv */
    }
    return 0;
}
