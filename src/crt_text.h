/* crt_text.h — the C runtime's locale, code page conversions, and the environment as it is changed (MSVC 6 libcmt) */
#pragma once
#include <stdint.h>

int32_t crt_strcmp(const uint8_t *a, const uint8_t *b);      /* FUN_004cba30: -1, 0, 1 */
uint8_t *crt_strcat(uint8_t *to, const uint8_t *from);       /* FUN_004cad50 */
int32_t crt_strncmp(const uint8_t *a, const uint8_t *b, uint32_t n);                         /* FUN_004cbc00 */
uint32_t crt_strcspn(const uint8_t *s, const uint8_t *set);  /* FUN_004cbbc0 */
uint32_t crt_strpbrk(const uint8_t *s, const uint8_t *set);  /* FUN_004cbc40 */
uint32_t crt_strchr(const uint8_t *s, uint32_t c);           /* FUN_004d0420 */
uint32_t crt_mbschr(const uint8_t *s, uint32_t c);           /* FUN_004d0391 */

uint32_t crt_setlocale(int32_t category, const uint8_t *name);                               /* FUN_004c39a5 */
uint32_t crt_setlocale_set_cat(uint32_t category, const uint8_t *name);                      /* FUN_004c3bab */
uint32_t crt_setlocale_get_all(void);                        /* FUN_004c3cc6 */
uint32_t crt_expandlocale(const uint8_t *name, uint8_t *out, uint8_t *id, uint32_t *cp);     /* FUN_004c3d7f */

int32_t crt_string_type(uint32_t info, const uint8_t *s, int32_t n, uint16_t *to, uint32_t cp, uint32_t lcid, uint32_t strict);   /* FUN_004ce08d */
int32_t crt_lcmap(uint32_t lcid, uint32_t flags, const uint8_t *s, int32_t n, uint8_t *to, int32_t room, uint32_t cp, uint32_t strict);   /* FUN_004ce32d */
int32_t crt_compare(uint32_t lcid, uint32_t flags, const uint8_t *a, int32_t na, const uint8_t *b, int32_t nb, uint32_t cp);      /* FUN_004cfece */
int32_t crt_mbsnbicoll(const uint8_t *a, const uint8_t *b, uint32_t n);                      /* FUN_004cfe21 */
int32_t crt_tolower(int32_t c);                              /* FUN_004cc98c */
int32_t crt_wctomb(uint8_t *to, uint32_t c);                 /* FUN_004cda4b */
int32_t crt_mbtowc(uint16_t *to, const uint8_t *s, uint32_t n);                              /* FUN_004ce1d6 */

int32_t crt_setmode(int32_t fd, int32_t mode);               /* FUN_004cfdab */
int32_t crt_chsize(int32_t fd, int32_t size);                /* FUN_004cf5a9 */

int32_t crt_findenv(const uint8_t *name, uint32_t n);        /* FUN_004d02d2: its place, or -(how many) */
uint32_t crt_copy_environ(uint32_t from);                    /* FUN_004d032a */
int32_t crt_setenv(const uint8_t *text, int32_t tell_system);                                /* FUN_004d014b */
int32_t crt_wtomb_environ(void);                             /* FUN_004cfe60 */
