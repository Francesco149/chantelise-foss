/* crt_num.h — the C runtime's numbers: text to double (atof), double to text (%e %f %g), rounding (ceil, floor), the x87 control word (MSVC 6) */
#pragma once
#include <stdint.h>

/* an ld12: 12 bytes = a 16-bit extension, the 64-bit mantissa, sign | exponent */
uint32_t crt_addl(uint32_t a, uint32_t b, uint32_t *sum);    /* FUN_004cf11d: the carry */
uint32_t crt_add12(uint32_t *x, const uint32_t *y);          /* FUN_004cf13e */
void crt_shl12(uint32_t *x);                                 /* FUN_004cf19c */
void crt_shr12(uint32_t *x);                                 /* FUN_004cf1ca */
void crt_ld12mul(uint8_t *x, const uint8_t *y);              /* FUN_004cf861 */
void crt_multtenpow12(uint8_t *x, int32_t pow, int32_t mult12);                           /* FUN_004cfa81 */
void crt_mtold12(const int8_t *digits, int32_t n, uint8_t *x);                            /* FUN_004cf1f7 */
int32_t crt_strgtold12(uint8_t *x, const uint8_t **end, const uint8_t *s, int32_t mult12, int32_t scale, int32_t decpt, int32_t implicit_e);   /* FUN_004cdbbc */
/* a man: 3 dwords, the highest first; bit 0 = the top one */
int32_t crt_zero_tail(const uint32_t *man, int32_t bit);     /* FUN_004cca57 */
int32_t crt_inc_man(uint32_t *man, int32_t bit);             /* FUN_004ccaa0 */
int32_t crt_round_man(uint32_t *man, int32_t bits);          /* FUN_004ccaf6 */
void crt_copy_man(uint32_t *to, const uint32_t *from);       /* FUN_004ccb82 */
void crt_fill_zero_man(uint32_t *man);                       /* FUN_004ccb9d */
int32_t crt_is_zero_man(const uint32_t *man);                /* FUN_004ccba9 */
void crt_shr_man(uint32_t *man, int32_t n);                  /* FUN_004ccbc4 */
int32_t crt_ld12cvt(const uint8_t *x, uint32_t *out, const int32_t *format);              /* FUN_004ccc51 */
int32_t crt_ld12tod(const uint8_t *x, uint32_t *out);        /* FUN_004ccdbd */
uint32_t crt_fltin(const uint8_t *s);                        /* FUN_004c7fc1: 0x5372d8's record */
double crt_atof(const uint8_t *s);                           /* FUN_004c2813 */

uint32_t crt_dtold(uint32_t *x, const uint32_t *d);          /* FUN_004ccf1e */
int32_t crt_i10_output(uint32_t lo, uint32_t hi, uint32_t top, int32_t ndigits, uint32_t flags, uint8_t *fos);   /* FUN_004cf2be */
uint32_t crt_fltout(uint32_t lo, uint32_t hi);               /* FUN_004cceba: a double's 17 digits, the record at 0x9ea0138 */
void crt_fptostr(uint8_t *to, int32_t digits, uint32_t flt); /* FUN_004cce43 */
void crt_shift(uint8_t *s, int32_t n);                       /* FUN_004c4a4b */
uint8_t *crt_cftoe(const uint32_t *d, uint8_t *to, int32_t ndec, int32_t caps);           /* FUN_004c4733 */
uint8_t *crt_cftof(const uint32_t *d, uint8_t *to, int32_t ndec);                         /* FUN_004c4837 */
uint8_t *crt_cftog(const uint32_t *d, uint8_t *to, int32_t ndec, int32_t caps);           /* FUN_004c4915 */
uint8_t *crt_cftoe_g(const uint32_t *d, uint8_t *to, int32_t ndec, int32_t caps);         /* FUN_004c49b0 */
uint8_t *crt_cftof_g(const uint32_t *d, uint8_t *to, int32_t ndec);                       /* FUN_004c49d7 */
uint8_t *crt_cfltcvt(const uint32_t *d, uint8_t *to, int32_t what, int32_t ndec, int32_t caps);   /* FUN_004c49fa */
void crt_forcdecpt(uint8_t *s);                              /* FUN_004c4635 */
void crt_cropzeros(uint8_t *s);                              /* FUN_004c468f */
uint32_t crt_positive(const double *d);                      /* FUN_004c46dd */
void crt_cfltcvt_init(void);                                 /* FUN_004c20b4: printf's table of the above */

uint32_t crt_abstract_cw(uint32_t hw);                       /* FUN_004c3790 */
uint32_t crt_hw_cw(uint32_t abstract);                       /* FUN_004c3822 */
uint32_t crt_control87(uint32_t value, uint32_t mask);       /* FUN_004c3745 */
uint32_t crt_controlfp(uint32_t value, uint32_t mask);       /* FUN_004c377a */
void crt_setdefaultprecision(void);                          /* FUN_004c45bc */
int32_t crt_ctrlfp(uint32_t value, uint32_t mask);           /* FUN_004ca482 */
double crt_frnd(double x);                                   /* FUN_004cad2c */
double crt_ceil(double x);                                   /* FUN_004c38ab */
double crt_floor(double x);                                  /* FUN_004c444d */
