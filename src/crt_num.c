/* crt_num.c — src/crt_num.h. The ld12 arithmetic follows ../DioramaEngine's port of the 2008 library (src/crt_ld12.h, crt_fltin.c), re-read against
 * this library's code: rounding and the smallest numbers differ. */
#include "crt_num.h"
#include "crt_pure.h"
#include "gate.h"
#include <string.h>

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((uint8_t *)(uintptr_t)(a))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define POINT (*AT(0x5374f0u))                       /* the locale's decimal point */
static inline uint16_t g16(const uint8_t *p, int o) { uint16_t v; memcpy(&v, p + o, 2); return v; }
static inline uint32_t g32(const uint8_t *p, int o) { uint32_t v; memcpy(&v, p + o, 4); return v; }
static inline void s16(uint8_t *p, int o, uint32_t v) { const uint16_t w = (uint16_t)v; memcpy(p + o, &w, 2); }
static inline void s32(uint8_t *p, int o, uint32_t v) { memcpy(p + o, &v, 4); }
static int digit(uint32_t site, int32_t c)
{
    if (I(0x5374ecu) > 1) return gc2(site, 0x4c80dbu, (uint32_t)c, 4) != 0;   /* _isctype */
    return (*(const uint8_t *)(uintptr_t)(W(0x5372e0u) + 2u * (uint32_t)c) & 4) != 0;
}

/* ---- ld12 ---- */
/* FUN_004cf11d */
uint32_t crt_addl(uint32_t a, uint32_t b, uint32_t *sum)
{
    const uint32_t s = a + b;
    *sum = s;
    return s < a || s < b;
}
/* FUN_004cf13e */
uint32_t crt_add12(uint32_t *x, const uint32_t *y)
{
    if (crt_addl(x[0], y[0], &x[0]) && crt_addl(x[1], 1, &x[1])) x[2]++;
    if (crt_addl(x[1], y[1], &x[1])) x[2]++;
    return crt_addl(x[2], y[2], &x[2]);
}
/* FUN_004cf19c */
void crt_shl12(uint32_t *x)
{
    x[2] = x[2] << 1 | x[1] >> 31;
    x[1] = x[1] << 1 | x[0] >> 31;
    x[0] <<= 1;
}
/* FUN_004cf1ca */
void crt_shr12(uint32_t *x)
{
    x[0] = x[0] >> 1 | x[1] << 31;
    x[1] = x[1] >> 1 | x[2] << 31;
    x[2] >>= 1;
}
static int zero12(const uint8_t *x) { return (g32(x, 8) & 0x7fffffffu) == 0 && g32(x, 4) == 0 && g32(x, 0) == 0; }
static void set12(uint8_t *x, uint32_t top) { s32(x, 8, top); s32(x, 4, 0); s32(x, 0, 0); }
/* FUN_004cf861: x *= y */
void crt_ld12mul(uint8_t *x, const uint8_t *y)
{
    union { uint32_t w[4]; uint8_t b[16]; } t = { { 0 } };
    uint16_t ex = g16(x, 10), ey = g16(y, 10);
    const uint16_t sign = (uint16_t)((ex ^ ey) & 0x8000u);
    ex &= 0x7fff;
    ey &= 0x7fff;
    uint16_t sum = (uint16_t)(ex + ey);
    if (ex == 0x7fff || ey == 0x7fff || sum > 0xbffd) { set12(x, sign != 0 ? 0xffff8000u : 0x7fff8000u); return; }
    if (sum <= 0x3fbf) { set12(x, 0); return; }
    if (ex == 0) { sum++; if (zero12(x)) { s16(x, 10, 0); return; } }
    if (ey == 0) { sum++; if (zero12(y)) { set12(x, 0); return; } }
    for (int row = 0; row < 5; row++)                /* the five words of each, the low halves of the product dropped */
        for (int k = 0; k < 5 - row; k++) {
            const uint32_t product = (uint32_t)g16(x, 2 * (row + k)) * g16(y, 8 - 2 * k);
            uint32_t s;
            if (crt_addl(g32(t.b, 2 * row), product, &s)) s16(t.b, 2 * row + 4, g16(t.b, 2 * row + 4) + 1u);
            s32(t.b, 2 * row, s);
        }
    int16_t e = (int16_t)(sum + 0xc002);
    while (e > 0 && (t.w[2] & 0x80000000u) == 0) { crt_shl12(t.w); e--; }
    if (e <= 0) {
        int lost = 0;
        e--;
        for (; e < 0; e++) { if ((t.w[0] & 1) != 0) lost++; crt_shr12(t.w); }
        if (lost != 0) t.b[0] |= 1;
    }
    if (g16(t.b, 0) > 0x8000 || (t.w[0] & 0x1ffff) == 0x18000) {   /* to nearest, a tie to even */
        if (g32(t.b, 2) != 0xffffffffu) s32(t.b, 2, g32(t.b, 2) + 1);
        else {
            s32(t.b, 2, 0);
            if (g32(t.b, 6) != 0xffffffffu) s32(t.b, 6, g32(t.b, 6) + 1);
            else {
                s32(t.b, 6, 0);
                if (g16(t.b, 10) != 0xffff) s16(t.b, 10, g16(t.b, 10) + 1u);
                else { s16(t.b, 10, 0x8000); e++; }
            }
        }
    }
    if ((uint16_t)e >= 0x7fff) { set12(x, sign != 0 ? 0xffff8000u : 0x7fff8000u); return; }
    s16(x, 0, g16(t.b, 2));
    s32(x, 2, t.w[1]);
    s32(x, 6, t.w[2]);
    s16(x, 10, sign | (uint16_t)e);
}
/* FUN_004cfa81: x *= 10 ^ pow, from the tables of 1 .. 7 times each power of 8 */
void crt_multtenpow12(uint8_t *x, int32_t pow, int32_t mult12)
{
    const uint8_t *row = AT(0x538670u - 96);
    if (pow == 0) return;
    if (pow < 0) { pow = -pow; row = AT(0x5387d0u - 96); }
    if (mult12 == 0) s16(x, 0, 0);
    while (pow != 0) {
        const int32_t k = pow & 7;
        row += 84;
        pow >>= 3;
        if (k == 0) continue;
        uint8_t by[12];
        memcpy(by, row + 12 * k, 12);
        if (g16(by, 0) >= 0x8000) s32(by, 2, g32(by, 2) - 1);   /* the table's entry was rounded up */
        crt_ld12mul(x, by);
    }
}
/* FUN_004cf1f7 */
void crt_mtold12(const int8_t *digits, int32_t n, uint8_t *x)
{
    uint16_t e = 0x404e;
    uint32_t v[3] = { 0, 0, 0 };
    for (; n != 0; n--) {
        uint32_t t[3] = { v[0], v[1], v[2] };
        crt_shl12(v);
        crt_shl12(v);
        crt_add12(v, t);
        crt_shl12(v);
        t[0] = (uint32_t)(int32_t)*digits++;
        t[1] = t[2] = 0;
        crt_add12(v, t);
    }
    while (v[2] == 0) {
        v[2] = v[1] >> 16;
        v[1] = v[1] << 16 | v[0] >> 16;
        v[0] <<= 16;
        e = (uint16_t)(e - 16);
    }
    while ((v[2] & 0x8000) == 0) { crt_shl12(v); e--; }
    memcpy(x, v, 12);
    s16(x, 10, e);
}
/* FUN_004cdbbc: a number's text. 0; 1: too small; 2: too big; 4: none there */
int32_t crt_strgtold12(uint8_t *x, const uint8_t **end, const uint8_t *s, int32_t mult12, int32_t scale, int32_t decpt, int32_t implicit_e)
{
#define TO9(c) ((c) >= '1' && (c) <= '9')
    int8_t man[25];
    int32_t state = 0, n = 0, moved = 0, e = 0, r = 0;
    int found = 0, point = 0, has_e = 0, minus_e = 0;
    uint32_t sign = 0;
    const uint8_t *p = s, *from = s;                 /* from: where reading stopped, if what follows is no number */
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    for (;;) {
        int8_t c = (int8_t)*p++;
        switch (state) {
        case 0:
            if (TO9(c)) { state = 3; p--; }
            else if (c == (int8_t)POINT) state = 5;
            else if (c == '+') { sign = 0; state = 2; }
            else if (c == '-') { sign = 0x8000; state = 2; }
            else if (c == '0') state = 1;
            else { p--; goto out; }
            continue;
        case 1:                                      /* zeros */
            found = 1;
            if (TO9(c)) { state = 3; p--; }
            else if (c == (int8_t)POINT) state = 4;
            else if (c == '+' || c == '-') { p--; state = 11; }
            else if (c != '0') goto letter;
            continue;
        case 2:                                      /* after the sign */
            if (TO9(c)) { state = 3; p--; }
            else if (c == (int8_t)POINT) state = 5;
            else if (c == '0') state = 1;
            else { p = from; goto out; }
            continue;
        case 3:
            found = 1;
            for (; digit(0x4cdd06, (uint8_t)c); c = (int8_t)*p++) { if (n < 25) man[n++] = (int8_t)(c - '0'); else moved++; }
            if (c == (int8_t)POINT) { state = 4; continue; }
            goto sign;
        case 4:                                      /* after the point */
            found = point = 1;
            if (n == 0) for (; c == '0'; c = (int8_t)*p++) moved--;
            for (; digit(0x4cdd77, (uint8_t)c); c = (int8_t)*p++) if (n < 25) { man[n++] = (int8_t)(c - '0'); moved--; }
        sign:
            if (c == '+' || c == '-') { p--; state = 11; continue; }
        letter:
            if (c == 'D' || c == 'E' || c == 'd' || c == 'e') { state = 6; continue; }
            p--;
            goto out;
        case 5:                                      /* a point first: a digit must follow */
            point = 1;
            if (!digit(0x4cddd8, (uint8_t)c)) { p = from; goto out; }
            state = 4;
            p--;
            continue;
        case 6:                                      /* after the letter */
            from = p - 2;
            if (TO9(c)) { state = 9; p--; }
            else if (c == '+') state = 7;
            else if (c == '-') { minus_e = 1; state = 7; }
            else if (c == '0') state = 8;
            else { p = from; goto out; }
            continue;
        case 7:
            if (TO9(c)) { state = 9; p--; }
            else if (c == '0') state = 8;
            else { p = from; goto out; }
            continue;
        case 8:
            has_e = 1;
            while (c == '0') c = (int8_t)*p++;
            p--;
            if (!TO9(c)) goto out;
            state = 9;
            continue;
        case 9:
            has_e = 1;
            for (; digit(0x4cdec4, (uint8_t)c); c = (int8_t)*p++) { e = 10 * e + c - '0'; if (e > 5200) { e = 5201; break; } }
            while (digit(0x4cdf0e, (uint8_t)c)) c = (int8_t)*p++;
            p--;
            goto out;
        case 11:                                     /* a sign right after the digits */
            p--;
            if (implicit_e == 0) goto out;
            from = p++;
            if (c == '+') state = 7;
            else if (c == '-') { minus_e = 1; state = 7; }
            else { p = from; goto out; }
            continue;
        }
    }
out:
    *end = p;
    uint8_t v[12] = { 0 };
    if (!found) r = 4;
    else {
        if (n > 24) {                                /* quirk: the 24th digit rounds itself, the 25th is dropped unread */
            if (man[23] >= 5) man[23]++;
            n = 24;
            moved++;
        }
        if (n != 0) {
            for (; man[n - 1] == 0; n--) moved++;
            crt_mtold12(man, n, v);
            int32_t pow = moved + (minus_e ? -e : e);
            if (!has_e) pow += scale;
            if (!point) pow -= decpt;
            if (pow > 5200) { r = 2; memset(v, 0, 12); s32(v, 6, 0x80000000u); s16(v, 10, 0x7fff); }
            else if (pow < -5200) { r = 1; memset(v, 0, 12); }
            else crt_multtenpow12(v, pow, mult12);
        }
    }
    memcpy(x, v, 10);
    s16(x, 10, g16(v, 10) | sign);
    return r;
#undef TO9
}
/* ---- a man ---- */
/* FUN_004cca57: no bit below `bit` */
int32_t crt_zero_tail(const uint32_t *man, int32_t bit)
{
    int32_t k = bit / 32;
    if ((man[k] & ~(0xffffffffu << (31 - bit % 32))) != 0) return 0;
    while (++k < 3) if (man[k] != 0) return 0;
    return 1;
}
/* FUN_004ccaa0: one more at `bit`; the carry out of the top */
int32_t crt_inc_man(uint32_t *man, int32_t bit)
{
    int32_t k = bit / 32;
    uint32_t carry = crt_addl(man[k], 1u << (31 - bit % 32), &man[k]);
    while (--k >= 0 && carry != 0) carry = crt_addl(man[k], 1, &man[k]);
    return (int32_t)carry;
}
/* FUN_004ccaf6: to `bits` bits. Quirk: the bit after the rounding bit is not looked at (0x4ccb39) */
int32_t crt_round_man(uint32_t *man, int32_t bits)
{
    const int32_t k = bits / 32, low = 31 - bits % 32;
    int32_t carry = 0;
    if ((man[k] & 1u << low) != 0 && crt_zero_tail(man, bits + 1) == 0) carry = crt_inc_man(man, bits - 1);
    man[k] &= 0xffffffffu << low;
    for (int32_t q = k + 1; q < 3; q++) man[q] = 0;
    return carry;
}
/* FUN_004ccb82 */
void crt_copy_man(uint32_t *to, const uint32_t *from) { for (int k = 0; k < 3; k++) to[k] = from[k]; }
/* FUN_004ccb9d */
void crt_fill_zero_man(uint32_t *man) { man[0] = man[1] = man[2] = 0; }
/* FUN_004ccba9 */
int32_t crt_is_zero_man(const uint32_t *man) { return man[0] == 0 && man[1] == 0 && man[2] == 0; }
/* FUN_004ccbc4 */
void crt_shr_man(uint32_t *man, int32_t n)
{
    const int32_t words = n / 32, bits = n % 32;
    uint32_t in = 0;
    for (int k = 0; k < 3; k++) {
        const uint32_t v = man[k];
        man[k] = in | v >> bits;
        in = bits != 0 ? v << (32 - bits) : 0;
    }
    for (int k = 2; k >= 0; k--) man[k] = k < words ? 0 : man[k - words];
}
/* FUN_004ccc51: format = biggest exponent, smallest, mantissa bits, exponent bits, width, bias. 0; 1: too big; 2: too small */
int32_t crt_ld12cvt(const uint8_t *x, uint32_t *out, const int32_t *format)
{
    const uint32_t sign = g16(x, 10) & 0x8000u;
    int32_t e = (g16(x, 10) & 0x7fff) - 0x3fff, top = 0, r = 2;
    uint32_t man[3] = { g32(x, 6), g32(x, 2), (uint32_t)g16(x, 0) << 16 };
    if (e == -0x3fff) {
        if (crt_is_zero_man(man)) r = 0;
        else crt_fill_zero_man(man);
    } else {
        uint32_t whole[3];
        crt_copy_man(whole, man);
        if (crt_round_man(man, format[2])) e++;
        if (e < format[1] - format[2]) crt_fill_zero_man(man);
        else if (e <= format[1]) {
            crt_copy_man(man, whole);
            crt_shr_man(man, format[1] - e);
            crt_round_man(man, format[2]);
            crt_shr_man(man, format[3] + 1);
        } else if (e >= format[0]) {
            crt_fill_zero_man(man);
            man[0] = 0x80000000u;
            crt_shr_man(man, format[3]);
            top = format[0] + format[5];
            r = 1;
        } else {
            man[0] &= 0x7fffffffu;
            top = e + format[5];
            crt_shr_man(man, format[3]);
            r = 0;
        }
    }
    const uint32_t high = man[0] | (sign != 0 ? 0x80000000u : 0) | (uint32_t)top << (31 - format[3]);
    if (format[4] == 64) { out[1] = high; out[0] = man[1]; }
    else if (format[4] == 32) out[0] = high;
    return r;
}
/* FUN_004ccdbd */
int32_t crt_ld12tod(const uint8_t *x, uint32_t *out) { return crt_ld12cvt(x, out, (const int32_t *)AT(0x538028u)); }
/* FUN_004c7fc1 */
uint32_t crt_fltin(const uint8_t *s)
{
    uint8_t x[12];
    const uint8_t *end;
    uint32_t d[2] = { 0, 0 }, flags = 0;
    const uint32_t a[7] = { P(x), P(&end), P(s), 0, 0, 0, 0 };
    const int32_t r = (int32_t)gcn(0x4c7fdd, 0x4cdbbcu, 7, a);   /* ___strgtold12 */
    if ((r & 4) != 0) flags = 0x200;
    else {
        const int32_t c = crt_ld12tod(x, d);
        if ((r & 2) != 0 || c == 1) flags = 0x80;
        if ((r & 1) != 0 || c == 2) flags |= 0x100;
    }
    uint32_t *const to = (uint32_t *)AT(W(0x5372d8u));
    to[0] = flags;
    to[1] = (uint32_t)(end - s);
    to[4] = d[0];
    to[5] = d[1];
    return P(to);
}
/* FUN_004c2813 */
double crt_atof(const uint8_t *s)
{
    for (;; s++) {
        if (I(0x5374ecu) > 1) { if (gc2(0x4c2827, 0x4c80dbu, *s, 8) == 0) break; }
        else if ((*AT(W(0x5372e0u) + 2u * *s) & 8) == 0) break;
    }
    return *(const double *)AT(gc4(0x4c2853, 0x4c7fc1u, P(s), crt_strlen(s), 0, 0) + 16);   /* _fltin: reads only the text */
}

/* ---- double to text ---- */
/* FUN_004ccf1e */
uint32_t crt_dtold(uint32_t *x, const uint32_t *d)
{
    const uint32_t sign = d[1] >> 16 & 0x8000, exp = d[1] >> 20 & 0x7ff;
    uint32_t hi = d[1] & 0xfffff, lo = d[0], e;
    if (exp == 0 && hi == 0 && lo == 0) { x[1] = x[0] = 0; s16((uint8_t *)x, 8, 0); return P(x); }   /* quirk: minus zero loses its sign */
    e = exp == 0 ? 0x3c01 : exp == 0x7ff ? 0x7fff : exp + 0x3c00;
    hi = (exp != 0 ? 0x80000000u : 0) | hi << 11 | lo >> 21;
    lo <<= 11;
    for (; (hi & 0x80000000u) == 0; e--) { hi = hi << 1 | lo >> 31; lo <<= 1; }
    x[1] = hi;
    x[0] = lo;
    s16((uint8_t *)x, 8, e | sign);
    return P(x);
}
static int32_t no_digits(uint8_t *fos) { s16(fos, 0, 0); fos[2] = ' '; fos[3] = 1; fos[4] = '0'; fos[5] = 0; return 1; }
/* FUN_004cf2be: an 80-bit number's digits, rounded; flags 1: ndigits counts from the point. fos = exponent (16 bits), sign, length, text. 0: no number */
int32_t crt_i10_output(uint32_t lo, uint32_t hi, uint32_t top, int32_t ndigits, uint32_t flags, uint8_t *fos)
{
    static const uint8_t tenth[12] = { 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xfb, 0x3f };
    const uint32_t sign = top & 0x8000, e = top & 0x7fff;
    fos[2] = sign != 0 ? '-' : ' ';
    if (e == 0 && hi == 0 && lo == 0) return no_digits(fos);
    if (e == 0x7fff) {
        uint32_t text = 0x4dbe70u;                   /* "1#QNAN" */
        s16(fos, 0, 1);
        if ((hi != 0x80000000u || lo != 0) && (hi & 0x40000000u) == 0) text = 0x4dbe88u;   /* "1#SNAN" */
        else if (sign != 0 && hi == 0xc0000000u && lo == 0) text = 0x4dbe80u;              /* "1#IND" */
        else if (hi == 0x80000000u && lo == 0) text = 0x4dbe78u;                           /* "1#INF" */
        crt_strcpy(fos + 4, AT(text));
        fos[3] = text == 0x4dbe70u || text == 0x4dbe88u ? 6 : 5;
        return 0;
    }
    union { uint32_t w[3]; uint8_t b[12]; } v;
    int16_t pow = (int16_t)((int32_t)(77u * ((e >> 8) + 2u * (hi >> 24)) + 19728u * e - 323162868u) >> 16);   /* its decimal exponent, near enough */
    s16(v.b, 0, 0);
    s32(v.b, 2, lo);
    s32(v.b, 6, hi);
    s16(v.b, 10, e);
    crt_multtenpow12(v.b, -pow, 1);
    if (g16(v.b, 10) >= 0x3fff) { pow++; crt_ld12mul(v.b, tenth); }
    s16(fos, 0, (uint16_t)pow);
    if ((flags & 1) != 0 && (ndigits += pow) <= 0) return no_digits(fos);
    if (ndigits > 21) ndigits = 21;
    const int32_t shift = g16(v.b, 10) - 0x3ffe;
    s16(v.b, 10, 0);
    for (int k = 0; k < 8; k++) crt_shl12(v.w);
    if (shift < 0) for (uint8_t k = (uint8_t)-shift; k != 0; k--) crt_shr12(v.w);
    uint8_t *const first = fos + 4, *p = first;
    for (int32_t k = ndigits + 1; k > 0; k--) {      /* times ten: the digit comes out on top */
        const uint32_t t[3] = { v.w[0], v.w[1], v.w[2] };
        crt_shl12(v.w);
        crt_shl12(v.w);
        crt_add12(v.w, t);
        crt_shl12(v.w);
        *p++ = (uint8_t)(v.b[11] + '0');
        v.b[11] = 0;
    }
    const int8_t last = (int8_t)p[-1];
    p -= 2;
    if (last >= '5') {
        while (p >= first && *p == '9') *p-- = '0';
        if (p < first) { p++; s16(fos, 0, g16(fos, 0) + 1u); }
        ++*p;
    } else {
        while (p >= first && *p == '0') p--;
        if (p < first) return no_digits(fos);
    }
    fos[3] = (uint8_t)(p - fos - 3);
    fos[4 + (int8_t)fos[3]] = 0;
    return 1;
}
/* FUN_004cceba */
uint32_t crt_fltout(uint32_t lo, uint32_t hi)
{
    uint32_t x[3];
    const uint32_t d[2] = { lo, hi };
    crt_dtold(x, d);
    W(0x9ea0140u) = (uint32_t)crt_i10_output(x[0], x[1], (uint16_t)x[2], 17, 0, AT(0x9ea0118u));
    I(0x9ea0138u) = *(int8_t *)AT(0x9ea011au);       /* the record: sign, where the point goes, a number?, the digits */
    I(0x9ea013cu) = *(int16_t *)(uintptr_t)0x9ea0118u;
    W(0x9ea0144u) = 0x9ea011cu;
    return 0x9ea0138u;
}
/* FUN_004cce43: so many of the record's digits, rounded */
void crt_fptostr(uint8_t *to, int32_t digits, uint32_t flt)
{
    const uint8_t *from = AT(W(flt + 12));
    uint8_t *p = to;
    *p++ = '0';
    for (; digits > 0; digits--) *p++ = *from != 0 ? *from++ : '0';
    *p = 0;
    if (digits >= 0 && (int8_t)*from >= '5') {
        while (*--p == '9') *p = '0';
        ++*p;
    }
    if (*to == '1') I(flt + 4)++;
    else crt_memmove(to, to + 1, crt_strlen(to + 1) + 1);
}
/* FUN_004c4a4b */
void crt_shift(uint8_t *s, int32_t n) { if (n != 0) crt_memmove(s + n, s, crt_strlen(s) + 1); }
static uint32_t digits_of(const uint32_t *d)
{
    uint32_t q[2];
    __asm__ volatile("fldl %1\n\tfstpl %0" : "=m"(*(double *)q) : "m"(*(const double *)d) : "st");   /* handed on through the x87: a signalling NaN comes out quiet */
    return crt_fltout(q[0], q[1]);
}
#define FLT W(0x9e9ff30u)                            /* %g: the record the form was chosen by */
#define IN_G (*AT(0x9e9ff34u))                       /* %g: the digits are at `to` already */
#define MAGNITUDE I(0x9e9ff38u)
/* FUN_004c4733 */
uint8_t *crt_cftoe(const uint32_t *d, uint8_t *to, int32_t ndec, int32_t caps)
{
    uint32_t flt = FLT;
    if (IN_G != 0) crt_shift(to + (W(flt) == '-'), ndec > 0);
    else {
        flt = digits_of(d);
        crt_fptostr(to + (W(flt) == '-') + (ndec > 0), ndec + 1, flt);
    }
    uint8_t *p = to;
    if (W(flt) == '-') *p++ = '-';
    if (ndec > 0) { *p = p[1]; *++p = POINT; }
    p = crt_strcpy(p + ndec + (IN_G == 0), AT(0x4db0c0u));   /* "e+000" */
    if (caps != 0) *p = 'E';
    if (*AT(W(flt + 12)) != '0') {
        int32_t e = I(flt + 4) - 1;
        if (e < 0) { e = -e; p[1] = '-'; }
        if (e >= 100) { p[2] = (uint8_t)(p[2] + e / 100); e %= 100; }
        if (e >= 10) { p[3] = (uint8_t)(p[3] + e / 10); e %= 10; }
        p[4] = (uint8_t)(p[4] + e);
    }
    return to;
}
/* FUN_004c4837 */
uint8_t *crt_cftof(const uint32_t *d, uint8_t *to, int32_t ndec)
{
    uint32_t flt = FLT;
    if (IN_G != 0) {
        if (MAGNITUDE == ndec) { uint8_t *p = to + MAGNITUDE + (W(flt) == '-'); p[0] = '0'; p[1] = 0; }
    } else {
        flt = digits_of(d);
        crt_fptostr(to + (W(flt) == '-'), ndec + I(flt + 4), flt);
    }
    uint8_t *p = to;
    if (W(flt) == '-') *p++ = '-';
    if (I(flt + 4) > 0) p += I(flt + 4);
    else { crt_shift(p, 1); *p++ = '0'; }
    if (ndec > 0) {
        crt_shift(p, 1);
        *p++ = POINT;
        const int32_t zeros = -I(flt + 4);
        if (zeros > 0) {
            const int32_t n = IN_G != 0 || ndec >= zeros ? zeros : ndec;
            crt_shift(p, n);
            crt_memset(p, '0', (uint32_t)n);
        }
    }
    return to;
}
/* FUN_004c49b0 */
uint8_t *crt_cftoe_g(const uint32_t *d, uint8_t *to, int32_t ndec, int32_t caps) { IN_G = 1; crt_cftoe(d, to, ndec, caps); IN_G = 0; return to; }
/* FUN_004c49d7 */
uint8_t *crt_cftof_g(const uint32_t *d, uint8_t *to, int32_t ndec) { IN_G = 1; crt_cftof(d, to, ndec); IN_G = 0; return to; }
/* FUN_004c4915 */
uint8_t *crt_cftog(const uint32_t *d, uint8_t *to, int32_t ndec, int32_t caps)
{
    FLT = digits_of(d);
    MAGNITUDE = I(FLT + 4) - 1;
    uint8_t *const digits = to + (W(FLT) == '-');
    crt_fptostr(digits, ndec, FLT);
    const int rounded_up = MAGNITUDE < I(FLT + 4) - 1;
    *AT(0x9e9ff3cu) = (uint8_t)rounded_up;
    MAGNITUDE = I(FLT + 4) - 1;
    if (MAGNITUDE < -4 || MAGNITUDE >= ndec) return crt_cftoe_g(d, to, ndec, caps);
    if (rounded_up) digits[crt_strlen(digits) - 1] = 0;
    return crt_cftof_g(d, to, ndec);
}
/* FUN_004c49fa */
uint8_t *crt_cfltcvt(const uint32_t *d, uint8_t *to, int32_t what, int32_t ndec, int32_t caps)
{
    if (what == 'e' || what == 'E') return crt_cftoe(d, to, ndec, caps);
    return what == 'f' ? crt_cftof(d, to, ndec) : crt_cftog(d, to, ndec, caps);
}
/* FUN_004c4635: the point put in after the digits */
void crt_forcdecpt(uint8_t *s)
{
    if (gc1(0x4c463e, 0x4cc98cu, (uint32_t)(int32_t)(int8_t)*s) != 'e') do s++; while (digit(0x4c4659, (int8_t)*s));   /* _tolower */
    uint8_t in = POINT;
    do { const uint8_t was = *s; *s++ = in; in = was; } while (in != 0);
    *s = 0;
}
/* FUN_004c468f: %g: the zeros after the point's last digit taken out, the point too if nothing is left */
void crt_cropzeros(uint8_t *s)
{
    while (*s != 0 && *s != POINT) s++;
    if (*s++ == 0) return;
    while (*s != 0 && *s != 'e' && *s != 'E') s++;
    const uint8_t *rest = s;
    do s--; while (*s == '0');
    if (*s == POINT) s--;
    do *++s = *rest; while (*rest++ != 0);
}
/* FUN_004c46dd */
uint32_t crt_positive(const double *d) { return *d >= 0.0; }
/* FUN_004c20b4 */
void crt_cfltcvt_init(void)
{
    W(0x537104u) = 0x4c468fu;                        /* _cropzeros */
    W(0x537100u) = 0x4c49fau;                        /* _cfltcvt */
    W(0x537108u) = 0x4c46f5u;                        /* _fassign */
    W(0x53710cu) = 0x4c4635u;                        /* _forcdecpt */
    W(0x537110u) = 0x4c46ddu;                        /* _positive */
    W(0x537114u) = 0x4c49fau;
}

/* ---- the control word, rounding ---- */
/* FUN_004c3790 */
uint32_t crt_abstract_cw(uint32_t hw)
{
    uint32_t a = (hw & 1) << 4 | (hw & 4) << 1 | (hw & 8) >> 1 | (hw & 0x10) >> 3 | (hw & 0x20) >> 5 | (hw & 2) << 18;
    a |= (hw & 0xc00) >> 2;                          /* rounding */
    if ((hw & 0x300) == 0) a |= 0x20000;             /* precision: 24 bits, 53 */
    else if ((hw & 0x300) == 0x200) a |= 0x10000;
    return a | (hw & 0x1000) << 6;
}
/* FUN_004c3822 */
uint32_t crt_hw_cw(uint32_t a)
{
    uint32_t hw = (a & 0x10) >> 4 | (a & 8) >> 1 | (a & 4) << 1 | (a & 2) << 3 | (a & 1) << 5 | (a & 0x80000) >> 18;
    hw |= (a & 0x300) << 2;
    if ((a & 0x30000) == 0) hw |= 0x300;
    else if ((a & 0x30000) == 0x10000) hw |= 0x200;
    return hw | (a & 0x40000) >> 6;
}
static uint16_t cw_now(void) { uint16_t w; __asm__ volatile("fnstcw %0" : "=m"(w)); return w; }
static void cw_set(uint32_t v) { const uint16_t w = (uint16_t)v; __asm__ volatile("fldcw %0" : : "m"(w)); }
/* FUN_004c3745 */
uint32_t crt_control87(uint32_t value, uint32_t mask)
{
    const uint32_t a = (crt_abstract_cw(cw_now()) & ~mask) | (value & mask);
    cw_set(crt_hw_cw(a));
    return a;
}
/* FUN_004c377a */
uint32_t crt_controlfp(uint32_t value, uint32_t mask) { return crt_control87(value, mask & 0xfff7ffffu); }
/* FUN_004c45bc */
void crt_setdefaultprecision(void) { crt_controlfp(0x10000, 0x30000); }
/* FUN_004ca482: the word as it was */
int32_t crt_ctrlfp(uint32_t value, uint32_t mask)
{
    const uint16_t was = cw_now();
    cw_set((was & ~mask) | (value & mask));
    return (int16_t)was;
}
/* FUN_004cad2c: to a whole number, by the control word */
double crt_frnd(double x) { volatile double r; __asm__ volatile("fldl %1\n\tfrndint\n\tfstpl %0" : "=m"(r) : "m"(x) : "st"); return r; }
/* both: an infinity is its own answer; no number, or an inexact one while that is trapped: the error handlers */
static double whole(double x, uint32_t cw, uint32_t op, const uint32_t *site)
{
    const int32_t was = crt_ctrlfp(cw, 0xffff);
    union { double d; uint32_t w[2]; } v, r;
    __asm__ volatile("fldl %1\n\tfstpl %0" : "=m"(v.d) : "m"(x) : "st");   /* through the x87, as retail hands it on: a signalling NaN comes out quiet */
    r = v;
    uint32_t kind = 8;
    if ((v.w[1] >> 16 & 0x7ff0) == 0x7ff0) {
        const int32_t type = (int32_t)gc2(site[0], 0x4c9c95u, v.w[0], v.w[1]);   /* __sptype */
        if (type > 0 && type <= 2) { crt_ctrlfp((uint32_t)was, 0xffff); return x; }
        if (type == 3) { const uint32_t a[4] = { op, v.w[0], v.w[1], (uint32_t)was }; return g_gate.callf(site[1], 0x4c9db0u, 4, a); }   /* __handle_qnan1 */
        r.d = x + 1.0;
    } else {
        r.d = crt_frnd(x);
        if (r.d == x || (was & 0x20) != 0) { crt_ctrlfp((uint32_t)was, 0xffff); return r.d; }
        kind = 16;
    }
    const uint32_t a[7] = { kind, op, v.w[0], v.w[1], r.w[0], r.w[1], (uint32_t)was };
    return g_gate.callf(site[2], 0x4c9e03u, 7, a);   /* __except1 */
}
/* FUN_004c38ab */
double crt_ceil(double x) { static const uint32_t site[3] = { 0x4c38dc, 0x4c38fc, 0x4c396e }; return whole(x, W(0x536f98u), 12, site); }
/* FUN_004c444d */
double crt_floor(double x) { static const uint32_t site[3] = { 0x4c447e, 0x4c449e, 0x4c4510 }; return whole(x, W(0x5370fcu), 11, site); }
