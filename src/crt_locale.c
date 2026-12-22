/* crt_locale.c — src/crt_locale.h */
#include "crt_locale.h"
#include "crt_pure.h"
#include "crt_text.h"
#include "gate.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((uint8_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define TOLOWER(site, c) gc1(site, 0x4cc98cu, c)

/* ---- texts without regard to case ---- */
static uint8_t low(uint8_t c) { return c >= 'A' && c <= 'Z' ? (uint8_t)(c + 32) : c; }
/* FUN_004cefe0: -1, 0, 1. Outside the "C" locale only the low bytes of what tolower gives are compared, and what is above them stays in the
 * registers: the next character is asked for with it, and an end after such a character returns it */
int32_t crt_stricmp(const uint8_t *a, const uint8_t *b)
{
    if (W(0x9ea00b8u) == 0) {
        for (;; a++, b++) {
            if (low(*a) != low(*b)) return low(*a) < low(*b) ? -1 : 1;
            if (*a == 0) return 0;
        }
    }
    uint32_t ca = 0, cb = 0;
    for (;; a++, b++) {
        cb = (cb & ~0xffu) | *b;
        ca = (ca & ~0xffu) | *a;
        if (*a != *b) {
            ca = TOLOWER(0x4cf04c, ca);
            cb = TOLOWER(0x4cf056, cb);
            if ((uint8_t)ca != (uint8_t)cb) return (uint8_t)ca < (uint8_t)cb ? -1 : 1;
        }
        if ((uint8_t)cb == 0) return (int32_t)cb;
    }
}
/* FUN_004cf070: the same for n characters; here all of what tolower gives counts, and an end is only seen when nothing is left above it */
int32_t crt_strnicmp(const uint8_t *a, const uint8_t *b, uint32_t n)
{
    if (n == 0) return 0;
    uint32_t ca = 0, cb = 0;
    if (W(0x9ea00b8u) == 0) {
        do {
            ca = *a; cb = *b;
            if (ca == 0 || cb == 0) break;
            a++; b++;
            ca = low((uint8_t)ca); cb = low((uint8_t)cb);
        } while (ca == cb && --n != 0);
    } else {
        do {
            ca = (ca & ~0xffu) | *a;
            cb = (cb & ~0xffu) | *b;
            if (ca == 0 || cb == 0) break;
            a++; b++;
            cb = TOLOWER(0x4cf0ed, cb);
            ca = TOLOWER(0x4cf0f7, ca);
        } while (ca == cb && --n != 0);
    }
    return ca == cb ? 0 : ca < cb ? -1 : 1;
}
/* FUN_004cef84: the digits the wrong way round, then turned */
void crt_xtoa(uint32_t v, uint8_t *to, uint32_t radix, int32_t minus)
{
    if (minus != 0) { *to++ = '-'; v = 0u - v; }
    uint8_t *first = to;
    do {
        const uint32_t d = v % radix;
        v /= radix;
        *to++ = (uint8_t)(d > 9 ? d + 'W' : d + '0');
    } while (v != 0);
    *to-- = 0;
    do {
        const uint8_t t = *to;
        *to-- = *first;
        *first++ = t;
    } while (first < to);
}
/* FUN_004cef57 */
uint8_t *crt_itoa(int32_t v, uint8_t *to, uint32_t radix)
{
    if (radix == 10 && v < 0) crt_xtoa((uint32_t)v, to, 10, 1);
    else crt_xtoa((uint32_t)v, to, radix, 0);
    return to;
}

/* ---- a name in three parts: language, + 0x40 country, + 0x80 code page ---- */
/* FUN_004c3e9a */
void crt_strcats(uint8_t *to, int32_t n, const uint32_t *texts) { for (; n > 0; n--) crt_strcat(to, AT(*texts++)); }
/* FUN_004c3ebf: "language_country.codepage" taken apart, up to a ',': 0 done, -1 no such form */
int32_t crt_lc_strtolc(uint8_t *parts, const uint8_t *name)
{
    crt_memset(parts, 0, 0x88);
    if (*name == 0) return 0;
    if (*name == '.' && name[1] != 0) { crt_strcpy(parts + 0x80, name + 1); return 0; }
    for (int32_t part = 0;; part++) {
        const uint32_t n = crt_strcspn(name, AT(0x4db078u));                                  /* "_.," */
        if (n == 0) return -1;
        const uint8_t end = name[n];
        if (part == 0) { if ((int32_t)n >= 0x40 || end == '.') return -1; }
        else if (part == 1) { if ((int32_t)n >= 0x40 || end == '_') return -1; }
        else if (end != 0 && end != ',') return -1;                                           /* the third is the last: it ends here or never */
        crt_strncpy(parts + 0x40 * part, name, n);
        if (end == ',' || end == 0) return 0;
        name += n + 1;
    }
}
/* FUN_004c3f8b: and put together */
void crt_lc_lctostr(uint8_t *to, const uint8_t *parts)
{
    crt_strcpy(to, parts);
    if (parts[0x40] != 0) crt_strcat(crt_strcat(to, AT(0x4db080u)), parts + 0x40);              /* "_" */
    if (parts[0x80] != 0) crt_strcat(crt_strcat(to, AT(0x4db07cu)), parts + 0x80);              /* "." */
}

/* ---- which locale of the system is meant: the names go into globals, the system lists its locales, a callback looks at each ---- */
#define COUNTRY_LCID W(0x9ea0110u)                           /* the locale whose country it is .. */
#define LANGUAGE_LCID W(0x9ea00f4u)                          /* .. and the one whose language */
#define COUNTRY_SHORT W(0x9ea00f8u)                          /* three letters: an abbreviation */
#define PRIMARY W(0x9ea00fcu)                                /* so many letters say the language, without its variety */
#define LANGUAGE_SHORT W(0x9ea0100u)
#define LANGUAGE W(0x9ea0104u)                               /* the names asked for */
#define COUNTRY W(0x9ea0108u)
#define FOUND W(0x9ea010cu)                                  /* 1 a country, 2 a language's kind, 4 both whole, 0x100 the language's locale, 0x200 the language whole */
#define INFO(site, lcid, what, to, room) gc4(site, W(0x9ea0114u), lcid, what, P(to), room)   /* GetLocaleInfoA, or the library's own */
#define LANGUAGE_NAME (LANGUAGE_SHORT != 0 ? 3u : 0x1001u)
#define COUNTRY_NAME (COUNTRY_SHORT != 0 ? 7u : 0x1002u)
#define GO_ON (~FOUND >> 2 & 1)                              /* a callback's answer: list on until 4 is set */

/* FUN_004cc4c7: whatever is no digit of a hexadecimal number counts as its code - 0x30 */
uint32_t crt_lcid_from_hex(const uint8_t *s)
{
    uint32_t v = 0;
    for (; *s != 0; s++) {
        int8_t c = (int8_t)*s;
        if (c >= 'a' && c <= 'f') c = (int8_t)(c - 39);
        else if (c >= 'A' && c <= 'F') c = (int8_t)(c - 7);
        v = 16 * (v - 3) + (uint32_t)(int32_t)c;
    }
    return v;
}
/* FUN_004cc500: how many letters it begins with */
int32_t crt_primary_len(const uint8_t *s)
{
    int32_t n = 0;
    while ((s[n] >= 'A' && s[n] <= 'Z') || (s[n] >= 'a' && s[n] <= 'z')) n++;
    return n;
}
/* FUN_004cc32a: 0 for the ten locales that share their country with a more usual one */
int32_t crt_default_country(uint32_t lcid)
{
    for (uint32_t e = 0x537ce4u; e < 0x537cf8u; e += 2) if (*(uint16_t *)(uintptr_t)e == (uint16_t)lcid) return 0;
    return 1;
}
/* FUN_004cc349: is this the usual variety of its language? If not: 0 when the whole name was asked for and it is the bare language */
int32_t crt_default_language(uint32_t lcid, int32_t whole)
{
    uint8_t hex[120];
    if (INFO(0x4cc363, (lcid & 0x3ff) | 0x400, 1, hex, 120) == 0) return 0;
    if (crt_lcid_from_hex(hex) == lcid || whole == 0) return 1;
    return crt_primary_len(AT(LANGUAGE)) != (int32_t)crt_strlen(AT(LANGUAGE));
}
/* FUN_004cbdf7: other names (table: name, three letters; sorted) for a language or a country: name set to the three letters. The last comparison */
int32_t crt_translate_name(uint32_t table, int32_t last, uint32_t *name)
{
    int32_t first = 0, r = 1;
    while (first <= last && r != 0) {
        const int32_t k = (first + last) / 2;
        const uint32_t e = table + 8u * (uint32_t)k;
        r = (int32_t)gc2(0x4cbe25, 0x4cefe0u, *name, W(e));                                   /* __strcmpi */
        if (r == 0) *name = e + 4;
        else if (r < 0) last = k - 1;
        else first = k + 1;
    }
    return r;
}
/* FUN_004cbed6: EnumSystemLocales' callback when both names are given */
uint32_t crt_lang_country_proc(const uint8_t *hex)
{
    uint8_t is[120];
    const uint32_t lcid = crt_lcid_from_hex(hex);
    if (INFO(0x4cbf04, lcid, COUNTRY_NAME, is, 120) == 0) { FOUND = 0; return 1; }
    if (gc2(0x4cbf1c, 0x4cefe0u, COUNTRY, P(is)) == 0) {
        if (INFO(0x4cbf4a, lcid, LANGUAGE_NAME, is, 120) == 0) { FOUND = 0; return 1; }
        if (gc2(0x4cbf62, 0x4cefe0u, LANGUAGE, P(is)) == 0) {
            FOUND |= 0x304;
            COUNTRY_LCID = lcid;
            LANGUAGE_LCID = lcid;
        } else if ((FOUND & 2) == 0) {
            if (PRIMARY != 0 && gc3(0x4cbfa1, 0x4cf070u, LANGUAGE, P(is), PRIMARY) == 0) {    /* __strnicmp */
                FOUND |= 2;
                COUNTRY_LCID = lcid;
                if (crt_strlen(AT(LANGUAGE)) == PRIMARY) LANGUAGE_LCID = lcid;
            } else if ((FOUND & 1) == 0 && crt_default_country(lcid) != 0) {
                FOUND |= 1;
                COUNTRY_LCID = lcid;
            }
        }
    }
    if ((FOUND & 0x300) != 0x300) {
        if (INFO(0x4cc01b, lcid, LANGUAGE_NAME, is, 120) == 0) { FOUND = 0; return 1; }
        int whole;
        if (gc2(0x4cc03e, 0x4cefe0u, LANGUAGE, P(is)) == 0) {
            FOUND |= 0x200;
            whole = LANGUAGE_SHORT == 0 && PRIMARY != 0 && crt_strlen(AT(LANGUAGE)) == PRIMARY ? 1 : 2;
        } else {
            if (LANGUAGE_SHORT != 0 || PRIMARY == 0 || gc3(0x4cc098, 0x4cf070u, LANGUAGE, P(is), PRIMARY) != 0) return GO_ON;
            whole = 0;
        }
        if (whole == 2 || gc2(0x4cc0a6, 0x4cc349u, lcid, (uint32_t)whole) != 0) {             /* _TestDefaultLanguage */
            FOUND |= 0x100;
            if (LANGUAGE_LCID == 0) LANGUAGE_LCID = lcid;
        }
    }
    return GO_ON;
}
/* FUN_004cc130: .. when only the language is */
uint32_t crt_language_proc(const uint8_t *hex)
{
    uint8_t is[120];
    const uint32_t lcid = crt_lcid_from_hex(hex);
    if (INFO(0x4cc15c, lcid, LANGUAGE_NAME, is, 120) == 0) { FOUND = 0; return 1; }
    int whole = 1;
    if (gc2(0x4cc17b, 0x4cefe0u, LANGUAGE, P(is)) == 0) {
        if (LANGUAGE_SHORT != 0) whole = 2;
    } else {
        if (LANGUAGE_SHORT != 0 || PRIMARY == 0 || gc3(0x4cc1af, 0x4cf070u, LANGUAGE, P(is), PRIMARY) != 0) return GO_ON;
        whole = 0;
    }
    if (whole == 2 || gc2(0x4cc1bd, 0x4cc349u, lcid, (uint32_t)whole) != 0) {
        FOUND |= 4;
        COUNTRY_LCID = lcid;
        LANGUAGE_LCID = lcid;
    }
    return GO_ON;
}
/* FUN_004cc224: .. when only the country is */
uint32_t crt_country_proc(const uint8_t *hex)
{
    uint8_t is[120];
    const uint32_t lcid = crt_lcid_from_hex(hex);
    if (INFO(0x4cc250, lcid, COUNTRY_NAME, is, 120) == 0) { FOUND = 0; return 1; }
    if (gc2(0x4cc26f, 0x4cefe0u, COUNTRY, P(is)) == 0 && crt_default_country(lcid) != 0) {
        FOUND |= 4;
        COUNTRY_LCID = lcid;
        LANGUAGE_LCID = lcid;
    }
    return GO_ON;
}
#define LIST(site, proc) gc2(site, W(0x4d1098u), proc, 1)    /* EnumSystemLocalesA, the installed ones; retail's callback */
#define PRIMARY_OF_IT() (LANGUAGE_SHORT != 0 ? 2 : (uint32_t)crt_primary_len(AT(LANGUAGE)))
/* FUN_004cbe4f */
void crt_lcid_lang_country(void)
{
    LANGUAGE_SHORT = crt_strlen(AT(LANGUAGE)) == 3;
    LANGUAGE_LCID = 0;
    COUNTRY_SHORT = crt_strlen(AT(COUNTRY)) == 3;
    PRIMARY = PRIMARY_OF_IT();
    LIST(0x4cbeb5, 0x4cbed6u);
    const uint32_t f = FOUND;
    if ((f & 0x100) == 0 || (f & 0x200) == 0 || (f & 7) == 0) FOUND = 0;
}
/* FUN_004cc0da */
void crt_lcid_language(void)
{
    LANGUAGE_SHORT = crt_strlen(AT(LANGUAGE)) == 3;
    PRIMARY = PRIMARY_OF_IT();
    LIST(0x4cc119, 0x4cc130u);
    if ((FOUND & 4) == 0) FOUND = 0;
}
/* FUN_004cc1ed */
void crt_lcid_country(void)
{
    COUNTRY_SHORT = crt_strlen(AT(COUNTRY)) == 3;
    LIST(0x4cc20d, 0x4cc224u);
    if ((FOUND & 4) == 0) FOUND = 0;
}
/* FUN_004cc2aa */
void crt_lcid_default(void)
{
    FOUND |= 0x104;
    COUNTRY_LCID = gc0(0x4cc2b3, W(0x4d1114u));              /* GetUserDefaultLCID */
    LANGUAGE_LCID = COUNTRY_LCID;
}
/* FUN_004cc2c4: a code page's number: as it is written, or the locale's own ("ACP", or none given; "OCP") */
int32_t crt_process_code_page(const uint8_t *s)
{
    uint8_t number[8];
    const int ansi = s == 0 || *s == 0 || crt_strcmp(s, AT(0x4dbc60u)) == 0;
    if (ansi || crt_strcmp(s, AT(0x4dbc5cu)) == 0) {
        if (INFO(0x4cc313, COUNTRY_LCID, ansi ? 0x1004 : 0xb, number, 8) == 0) return 0;
        s = number;
    }
    return crt_atol(s);
}
/* FUN_004cc3ab */
int32_t crt_is_nt(void)
{
    uint32_t v[37];                                  /* OSVERSIONINFOA: [0] its size, [4] the platform */
    v[0] = 0x94;
    return gc1(0x4cc3c5, W(0x4d1188u), P(v)) != 0 && v[4] == 2;                               /* GetVersionExA */
}
/* FUN_004cc3e1: GetLocaleInfoA for Windows 95, which does not know some locales: the library has a table of them (0x2c bytes each, sorted) */
int32_t crt_locale_info(uint32_t lcid, uint32_t what, uint8_t *to, int32_t room)
{
    uint32_t text = 0;
    for (int32_t first = 0, last = 26; first <= last;) {
        const int32_t k = (first + last) / 2;
        const uint32_t e = 0x537840u + 0x2cu * (uint32_t)k;
        if (lcid == W(e)) {
            switch (what) {
            case 1: text = e + 4; break;             /* its number */
            case 3: text = e + 0x10; break;          /* the language, three letters */
            case 7: text = e + 0x18; break;          /* the country */
            case 0xb: text = e + 0x1c; break;        /* the OEM code page */
            case 0x1001: text = W(e + 0xc); break;   /* the language in English */
            case 0x1002: text = W(e + 0x14); break;
            case 0x1004: text = e + 0x24; break;     /* the ANSI code page */
            }
            break;
        }
        if (lcid < W(e)) last = k - 1;
        else first = k + 1;
    }
    if (text == 0 || room < 1) return (int32_t)gc4(0x4cc422, W(0x4d109cu), lcid, what, P(to), (uint32_t)room);
    crt_strncpy(to, AT(text), (uint32_t)room - 1);
    to[room - 1] = 0;
    return 1;
}
/* FUN_004cbc7a: a name's three parts (0: the user's own) → id: language, country, code page; out: the full names. 0: the system has no such locale */
int32_t crt_qualified_locale(uint32_t parts, uint16_t *id, uint8_t *out)
{
    if (W(0x9ea0114u) == 0) W(0x9ea0114u) = gc0(0x4cbc87, 0x4cc3abu) != 0 ? W(0x4d109cu) : 0x4cc3e1u;
    int asked = 0;                                   /* 1 a language, 2 a country */
    if (parts != 0) {
        LANGUAGE = parts;
        if (*AT(parts) != 0) gc3(0x4cbcc8, 0x4cbdf7u, 0x537db0u, 0x40, 0x9ea0104u);           /* _TranslateName */
        COUNTRY = parts + 0x40;
        if (*AT(parts + 0x40) != 0) gc3(0x4cbcec, 0x4cbdf7u, 0x537cf8u, 0x16, 0x9ea0108u);
        FOUND = 0;
        asked = (LANGUAGE != 0 && *AT(LANGUAGE) != 0) | (COUNTRY != 0 && *AT(COUNTRY) != 0) << 1;
    }
    if (asked == 3) gc0(0x4cbd15, 0x4cbe4fu);
    else if (asked == 1) gc0(0x4cbd1c, 0x4cc0dau);
    else if (asked == 2) gc0(0x4cbd2b, 0x4cc1edu);
    else gc0(0x4cbd32, 0x4cc2aau);
    if (FOUND == 0) return 0;
    const uint32_t cp = gc1(0x4cbd4a, 0x4cc2c4u, parts + 0x80);                               /* _ProcessCodePage */
    if (cp == 0) return 0;
    if (gc1(0x4cbd5e, W(0x4d10a0u), (uint16_t)cp) == 0) return 0;                             /* IsValidCodePage */
    if (gc2(0x4cbd74, W(0x4d1148u), LANGUAGE_LCID, 1) == 0) return 0;                         /* IsValidLocale: installed */
    if (id != 0) {
        id[0] = (uint16_t)LANGUAGE_LCID;
        id[1] = (uint16_t)COUNTRY_LCID;
        id[2] = (uint16_t)cp;
    }
    if (out != 0) {
        if (INFO(0x4cbdb5, LANGUAGE_LCID, 0x1001, out, 0x40) == 0) return 0;
        if (INFO(0x4cbdd0, COUNTRY_LCID, 0x1002, out + 0x40, 0x40) == 0) return 0;
        crt_itoa((int32_t)cp, out + 0x80, 10);
    }
    return 1;
}
