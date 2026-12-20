/* crt_pure.h — the C runtime's functions without system calls: strings, characters, sorting, time arithmetic (MSVC 6, single byte table at 0x5372e0) */
#pragma once
#include <stdint.h>

int32_t crt_atol(const uint8_t *s);                          /* FUN_004c2860 */
int32_t crt_atoi(const uint8_t *s);                          /* FUN_004c28eb */
uint32_t crt_srand(uint32_t seed);                           /* FUN_004c28f6 */
void crt_qsort(uint8_t *base, uint32_t n, uint32_t width, uint32_t compare);              /* FUN_004c3577 */
void crt_shortsort(uint8_t *lo, uint8_t *hi, uint32_t width, uint32_t compare);           /* FUN_004c36cb */
void crt_swap(uint8_t *a, uint8_t *b, uint32_t width);       /* FUN_004c3719 */
uint8_t *crt_strdup(const uint8_t *s);                       /* FUN_004c397a */
void crt_splitpath(const uint8_t *path, uint8_t *drive, uint8_t *dir, uint8_t *name, uint8_t *ext);   /* FUN_004c2ba4 */
uint8_t *crt_mbsnbcpy(uint8_t *to, const uint8_t *from, uint32_t n);                      /* FUN_004c918e */
uint32_t crt_isalpha(int32_t c);                             /* FUN_004c407f */
uint32_t crt_isdigit(int32_t c);                             /* FUN_004c40ad */
uint32_t crt_isspace(int32_t c);                             /* FUN_004c40d5 */
uint32_t crt_isalnum(int32_t c);                             /* FUN_004c40fd */
uint32_t crt_finite(uint32_t lo, uint32_t hi);               /* FUN_004c30db: a double's two halves */
int32_t crt_loctotime(int32_t year, int32_t month, int32_t day, int32_t hour, int32_t minute, int32_t second, int32_t dst);   /* FUN_004c9218 */
uint32_t crt_ismbblead(uint32_t c);                          /* FUN_004ceadb */
uint32_t crt_ismbbtype(uint32_t c, uint32_t ctype, uint32_t mbtype);                      /* FUN_004ceaec */
uint32_t crt_strncnt(const uint8_t *s, uint32_t n);          /* FUN_004ce551 */
void crt_initterm(const uint32_t *at, const uint32_t *end);  /* FUN_004c2dd3 */
uint32_t crt_strlen(const uint8_t *s);                       /* FUN_004c8060 */
uint8_t *crt_strcpy(uint8_t *to, const uint8_t *from);       /* FUN_004cad40 */
uint8_t *crt_strncpy(uint8_t *to, const uint8_t *from, uint32_t n);                       /* FUN_004cbac0 */
uint8_t *crt_memset(uint8_t *to, uint32_t c, uint32_t n);    /* FUN_004cc530 */
uint8_t *crt_memcpy(uint8_t *to, const uint8_t *from, uint32_t n);                        /* FUN_004c6c50: overlapping too */
uint8_t *crt_memmove(uint8_t *to, const uint8_t *from, uint32_t n);                       /* FUN_004ccfe0: the same code linked again */
