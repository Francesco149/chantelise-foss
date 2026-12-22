/* crt_locale.h — locale names ("English_United States.1252") and what the C runtime makes of them (MSVC 6 libcmt) */
#pragma once
#include <stdint.h>

int32_t crt_stricmp(const uint8_t *a, const uint8_t *b);                                     /* FUN_004cefe0 */
int32_t crt_strnicmp(const uint8_t *a, const uint8_t *b, uint32_t n);                        /* FUN_004cf070 */
void crt_xtoa(uint32_t v, uint8_t *to, uint32_t radix, int32_t minus);                       /* FUN_004cef84 */
uint8_t *crt_itoa(int32_t v, uint8_t *to, uint32_t radix);                                   /* FUN_004cef57 */

void crt_strcats(uint8_t *to, int32_t n, const uint32_t *texts);                             /* FUN_004c3e9a (variadic) */
int32_t crt_lc_strtolc(uint8_t *parts, const uint8_t *name);                                 /* FUN_004c3ebf */
void crt_lc_lctostr(uint8_t *to, const uint8_t *parts);                                      /* FUN_004c3f8b */
int32_t crt_qualified_locale(uint32_t parts, uint16_t *id, uint8_t *out);                    /* FUN_004cbc7a */
int32_t crt_translate_name(uint32_t table, int32_t last, uint32_t *name);                    /* FUN_004cbdf7 */
void crt_lcid_lang_country(void);                            /* FUN_004cbe4f */
uint32_t crt_lang_country_proc(const uint8_t *hex);          /* FUN_004cbed6 (stdcall) */
void crt_lcid_language(void);                                /* FUN_004cc0da */
uint32_t crt_language_proc(const uint8_t *hex);              /* FUN_004cc130 (stdcall) */
void crt_lcid_country(void);                                 /* FUN_004cc1ed */
uint32_t crt_country_proc(const uint8_t *hex);               /* FUN_004cc224 (stdcall) */
void crt_lcid_default(void);                                 /* FUN_004cc2aa */
int32_t crt_process_code_page(const uint8_t *s);             /* FUN_004cc2c4 */
int32_t crt_default_country(uint32_t lcid);                  /* FUN_004cc32a */
int32_t crt_default_language(uint32_t lcid, int32_t whole);  /* FUN_004cc349 */
int32_t crt_is_nt(void);                                     /* FUN_004cc3ab */
int32_t crt_locale_info(uint32_t lcid, uint32_t what, uint8_t *to, int32_t room);            /* FUN_004cc3e1 (stdcall) */
uint32_t crt_lcid_from_hex(const uint8_t *s);                /* FUN_004cc4c7 */
int32_t crt_primary_len(const uint8_t *s);                   /* FUN_004cc500 */
