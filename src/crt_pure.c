/* crt_pure.c — src/crt_pure.h */
#include "crt_pure.h"
#include "gate.h"
#include <string.h>

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((uint8_t *)(uintptr_t)(a))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
/* the character table, by the characters' widest size (1: no multibyte locale) */
static uint32_t is(uint32_t site, int32_t c, uint32_t what)
{
    if (I(0x5374ecu) > 1) return gc2(site, 0x4c80dbu, (uint32_t)c, what);   /* _isctype */
    return *(const uint16_t *)(uintptr_t)(W(0x5372e0u) + 2u * (uint32_t)c) & what;
}
#define LEADS(c) ((*AT(0x9ea13c1u + (uint32_t)(c)) & 4) != 0)   /* the first of a two-byte character */

/* FUN_004c2860 */
int32_t crt_atol(const uint8_t *s)
{
    while (is(0x4c2877, *s, 8) != 0) s++;
    const uint32_t sign = *s++;
    uint32_t c = sign, n = 0;
    if (sign == '-' || sign == '+') c = *s++;
    while (is(0x4c28b8, (int32_t)c, 4) != 0) { n = 10 * n + c - '0'; c = *s++; }
    return (int32_t)(sign == '-' ? 0u - n : n);
}
/* FUN_004c28eb */
int32_t crt_atoi(const uint8_t *s) { return (int32_t)gc1(0x4c28ef, 0x4c2860u, P(s)); }
/* FUN_004c28f6 */
uint32_t crt_srand(uint32_t seed) { return W(0x536f60u) = seed; }
/* FUN_004c407f */
uint32_t crt_isalpha(int32_t c) { return is(0x4c4091, c, 0x103); }
/* FUN_004c40ad */
uint32_t crt_isdigit(int32_t c) { return is(0x4c40bc, c, 4); }
/* FUN_004c40d5 */
uint32_t crt_isspace(int32_t c) { return is(0x4c40e4, c, 8); }
/* FUN_004c40fd */
uint32_t crt_isalnum(int32_t c) { return is(0x4c410f, c, 0x107); }
/* FUN_004ceaec */
uint32_t crt_ismbbtype(uint32_t c, uint32_t ctype, uint32_t mbtype)
{
    c &= 0xff;
    if ((*AT(0x9ea13c1u + c) & mbtype & 0xff) != 0) return 1;
    return ctype != 0 && (*(const uint16_t *)(uintptr_t)(0x5372eau + 2 * c) & ctype) != 0;
}
/* FUN_004ceadb */
uint32_t crt_ismbblead(uint32_t c) { return crt_ismbbtype(c, 0, 4); }
/* FUN_004c30db */
uint32_t crt_finite(uint32_t lo, uint32_t hi) { (void)lo; return (hi >> 16 & 0x7ff0) != 0x7ff0; }

/* FUN_004c8060 */
uint32_t crt_strlen(const uint8_t *s) { uint32_t n = 0; while (s[n] != 0) n++; return n; }
/* FUN_004ce551 */
uint32_t crt_strncnt(const uint8_t *s, uint32_t n) { uint32_t i = 0; while (i != n && s[i] != 0) i++; return s[i] != 0 ? n : i; }
/* FUN_004cad40 */
uint8_t *crt_strcpy(uint8_t *to, const uint8_t *from) { uint32_t i = 0; while ((to[i] = from[i]) != 0) i++; return to; }
/* FUN_004cbac0 */
uint8_t *crt_strncpy(uint8_t *to, const uint8_t *from, uint32_t n)
{
    uint32_t i = 0;
    for (; i != n && from[i] != 0; i++) to[i] = from[i];
    for (; i != n; i++) to[i] = 0;
    return to;
}
/* FUN_004cc530 */
uint8_t *crt_memset(uint8_t *to, uint32_t c, uint32_t n) { return memset(to, (int)(c & 0xff), n); }
/* FUN_004c6c50 */
uint8_t *crt_memcpy(uint8_t *to, const uint8_t *from, uint32_t n) { return memmove(to, from, n); }
/* FUN_004ccfe0 */
uint8_t *crt_memmove(uint8_t *to, const uint8_t *from, uint32_t n) { return memmove(to, from, n); }
/* FUN_004c397a */
uint8_t *crt_strdup(const uint8_t *s)
{
    if (s == 0) return 0;
    uint8_t *to = AT(gc1(0x4c398b, 0x4c22adu, crt_strlen(s) + 1));
    return to != 0 ? crt_strcpy(to, s) : 0;
}
/* FUN_004c918e: a two-byte character is copied whole or not at all */
uint8_t *crt_mbsnbcpy(uint8_t *to, const uint8_t *from, uint32_t n)
{
    if (W(0x9ea12bcu) == 0) return crt_strncpy(to, from, n);
    uint8_t *d = to;
    while (n != 0) {
        const uint8_t c = *from++;
        n--;
        *d++ = c;
        if (!LEADS(c)) { if (c == 0) break; continue; }
        if (n == 0) { d[-1] = 0; break; }
        n--;
        if ((*d++ = *from++) == 0) { d[-2] = 0; break; }
    }
    for (; n != 0; n--) *d++ = 0;
    return to;
}
static void part(uint8_t *to, const uint8_t *from, const uint8_t *end)
{
    if (to == 0) return;
    const uint32_t n = (uint32_t)(end - from) < 255 ? (uint32_t)(end - from) : 255;
    crt_mbsnbcpy(to, from, n);
    to[n] = 0;
}
/* FUN_004c2ba4 */
void crt_splitpath(const uint8_t *path, uint8_t *drive, uint8_t *dir, uint8_t *name, uint8_t *ext)
{
    if (crt_strlen(path) >= 1 && path[1] == ':') {
        if (drive != 0) { crt_mbsnbcpy(drive, path, 2); drive[2] = 0; }
        path += 2;
    } else if (drive != 0) *drive = 0;
    const uint8_t *slash = 0, *dot = 0, *p = path;
    for (; *p != 0; p++) {
        if (LEADS(*p)) p++;                          /* quirk: past the end, if the text ends with half a character */
        else if (*p == '/' || *p == '\\') slash = p + 1;
        else if (*p == '.') dot = p;
    }
    if (slash != 0) { part(dir, path, slash); path = slash; }
    else if (dir != 0) *dir = 0;
    if (dot != 0 && dot >= path) { part(name, path, dot); part(ext, dot, p); }
    else { part(name, path, p); if (ext != 0) *ext = 0; }
}

/* FUN_004c3719 */
void crt_swap(uint8_t *a, uint8_t *b, uint32_t width)
{
    if (a != b) for (uint32_t i = 0; i != width; i++) { const uint8_t t = a[i]; a[i] = b[i]; b[i] = t; }
}
#define ORDER(site, a, b) ((int32_t)gc2(site, compare, P(a), P(b)))
/* FUN_004c36cb: the largest to the end, again and again */
void crt_shortsort(uint8_t *lo, uint8_t *hi, uint32_t width, uint32_t compare)
{
    for (; hi > lo; hi -= width) {
        uint8_t *most = lo;
        for (uint8_t *p = lo + width; p <= hi; p += width) if (ORDER(0x4c36ef, p, most) > 0) most = p;
        crt_swap(most, hi, width);
    }
}
/* FUN_004c3577 */
void crt_qsort(uint8_t *base, uint32_t n, uint32_t width, uint32_t compare)
{
    uint8_t *from[30], *to[30], *lo = base, *hi = base + (n - 1) * width;
    int left = 0;
    if (n < 2 || width == 0) return;
    for (;;) {
        const uint32_t size = (uint32_t)(hi - lo) / width + 1;
        if (size > 8) {
            crt_swap(lo + size / 2 * width, lo, width);   /* the middle one parts them */
            uint8_t *a = lo, *b = hi + width;
            for (;;) {
                do a += width; while (a <= hi && ORDER(0x4c361c, a, lo) <= 0);
                do b -= width; while (b > lo && ORDER(0x4c362e, b, lo) >= 0);
                if (b < a) break;
                crt_swap(a, b, width);
            }
            crt_swap(lo, b, width);
            if (b - 1 - lo >= hi - a) {              /* the smaller part first, the other waits */
                if (lo + width < b) { from[left] = lo; to[left++] = b - width; }
                if (a < hi) { lo = a; continue; }
            } else {
                if (a < hi) { from[left] = a; to[left++] = hi; }
                if (lo + width < b) { hi = b - width; continue; }
            }
        } else gc4(0x4c35cd, 0x4c36cbu, P(lo), P(hi), width, compare);
        if (--left < 0) return;
        lo = from[left];
        hi = to[left];
    }
}
/* FUN_004c2dd3 */
void crt_initterm(const uint32_t *at, const uint32_t *end) { for (; at < end; at++) if (*at != 0) gc0(0x4c2de4, *at); }

/* FUN_004c9218: seconds since 1970 of a local time, 1970 .. 2038; -1: outside */
int32_t crt_loctotime(int32_t year, int32_t month, int32_t day, int32_t hour, int32_t minute, int32_t second, int32_t dst)
{
    const int32_t y = year - 1900;
    if (y < 70 || y > 138) return -1;
    int32_t days = I(0x538534u + 4 * (uint32_t)month) + day;
    if ((y & 3) == 0 && month > 2) days++;
    gc0(0x4c9257, 0x4ce57cu);                        /* __tzset */
    uint32_t t = (uint32_t)(y * 365 + ((y - 1) >> 2) + days);
    t = ((t * 24 + (uint32_t)hour) * 60 + (uint32_t)minute) * 60 + W(0x538450u) + (uint32_t)second + 0x7c558180u;
    int32_t tm[9] = { 0 };
    tm[2] = hour; tm[4] = month - 1; tm[5] = y; tm[7] = days;
    if (dst == 1 || (dst == -1 && W(0x538454u) != 0 && gc1(0x4c92bd, 0x4ce7efu, P(tm)) != 0)) t += W(0x538458u);   /* _isindst */
    return (int32_t)t;
}
