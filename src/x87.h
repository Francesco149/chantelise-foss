/* x87.h — x87 instructions the port needs where C has no exact spelling (MSVC6 emits them inline: retail's `fcos` etc.).
 * Arithmetic stays C on long double (-mfpmath=387: every op rounds to the live CW's precision, as retail's in-register
 * chains do); a value retail rounds through memory (fst dword) is a float store in the port too. */
#pragma once

/* fcos: the hardware instruction (not the CRT's cos: retail inlines it); precision control does not apply to it */
static inline long double x87_fcos(long double x)
{
    long double r;
    __asm__("fcos" : "=t"(r) : "0"(x));
    return r;
}
static inline long double x87_fsin(long double x)
{
    long double r;
    __asm__("fsin" : "=t"(r) : "0"(x));
    return r;
}
static inline long double x87_fsqrt(long double x)
{
    long double r;
    __asm__("fsqrt" : "=t"(r) : "0"(x));
    return r;
}
/* fpatan: atan2(y, x) (retail: fld y; fld x; fpatan) */
static inline long double x87_fpatan(long double y, long double x)
{
    long double r;
    __asm__("fpatan" : "=t"(r) : "0"(x), "u"(y) : "st(1)");
    return r;
}
