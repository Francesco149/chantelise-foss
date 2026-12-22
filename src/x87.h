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
/* a value in a register with a float in memory (fadd / fsub / fmul dword): gcc is free to load the memory first and use the other operand from there,
 * which shows when both are NaNs and one signals (loading makes it quiet, an operand in memory stays signalling and loses).
 * m is a pointer: a float argument would be copied, by loading it */
static inline long double x87_adds(long double x, const float *m) { long double r; __asm__("fadds %2" : "=t"(r) : "0"(x), "m"(*m)); return r; }
static inline long double x87_subs(long double x, const float *m) { long double r; __asm__("fsubs %2" : "=t"(r) : "0"(x), "m"(*m)); return r; }
static inline long double x87_muls(long double x, const float *m) { long double r; __asm__("fmuls %2" : "=t"(r) : "0"(x), "m"(*m)); return r; }
/* a float copied through a register (fld dword, fstp dword): a signalling NaN comes out quiet */
static inline float x87_moved(float x)
{
    float r;
    __asm__("flds %1\n\tfstps %0" : "=m"(r) : "m"(x));
    return r;
}
