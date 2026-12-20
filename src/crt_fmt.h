/* crt_fmt.h — the C runtime's formatted text: printf's and scanf's cores over a FILE, sprintf, sscanf, one character at a time (MSVC 6) */
#pragma once
#include <stdint.h>

typedef struct { uint32_t ptr; int32_t cnt; uint32_t base, flag; int32_t file; uint32_t charbuf, bufsiz, tmpfname; } crt_file;

int32_t crt_output(crt_file *f, const uint8_t *format, uint32_t args);       /* FUN_004c729d */
void crt_write_char(int32_t c, crt_file *f, int32_t *count);                 /* FUN_004c79de */
void crt_write_multi_char(int32_t c, int32_t n, crt_file *f, int32_t *count);                   /* FUN_004c7a13 */
void crt_write_string(const int8_t *s, int32_t n, crt_file *f, int32_t *count);                 /* FUN_004c7a44 */
uint32_t crt_int_arg(uint32_t *args);                        /* FUN_004c7a7c */
uint64_t crt_int64_arg(uint32_t *args);                      /* FUN_004c7a89 */
uint32_t crt_short_arg(uint32_t *args);                      /* FUN_004c7a99 */
int32_t crt_sprintf(uint8_t *to, const uint8_t *format, uint32_t args);      /* FUN_004c238f: args = where the rest lies */
int32_t crt_input(crt_file *f, const uint8_t *format, uint32_t args);        /* FUN_004c8150 */
int32_t crt_hextodec(int32_t c);                             /* FUN_004c8b75 */
int32_t crt_fgetc(crt_file *f);                              /* FUN_004c8bac */
void crt_un_inc(int32_t c, crt_file *f);                     /* FUN_004c8bc6 */
int32_t crt_whiteout(int32_t *count, crt_file *f);           /* FUN_004c8bdd */
int32_t crt_ungetc(int32_t c, crt_file *f);                  /* FUN_004ce2bf */
int32_t crt_sscanf(const uint8_t *text, const uint8_t *format, uint32_t args);                  /* FUN_004c2975 */
uint64_t crt_aulldiv(uint64_t a, uint64_t b);                /* FUN_004cdac0 */
uint64_t crt_aullrem(uint64_t a, uint64_t b);                /* FUN_004cdb30 */
