/* crt_init.h — what the C runtime sets up before WinMain: code page tables, arguments, environment, the handles, the exit list, the time zone (MSVC 6) */
#pragma once
#include <stdint.h>

int32_t crt_isctype(int32_t c, int32_t what);                /* FUN_004c80db */
int32_t crt_setmbcp(int32_t cp);                             /* FUN_004c8dae */
uint32_t crt_system_cp(uint32_t cp);                         /* FUN_004c8f47 */
uint32_t crt_cp_lcid(uint32_t cp);                           /* FUN_004c8f91 */
void crt_set_sbcs(void);                                     /* FUN_004c8fc4 */
void crt_set_sb_up_low(void);                                /* FUN_004c8fed */
void crt_init_mbctable(void);                                /* FUN_004c9172 */
uint32_t crt_wincmdln(void);                                 /* FUN_004c945e: the command line after the program's name */
void crt_setenvp(void);                                      /* FUN_004c94b6 */
void crt_setargv(void);                                      /* FUN_004c956f */
void crt_parse_cmdline(const uint8_t *p, uint32_t *argv, uint8_t *to, int32_t *n_args, int32_t *n_chars);      /* FUN_004c9608 */
uint32_t crt_environment(void);                              /* FUN_004c97bc */
uint32_t crt_ioinit(void);                                   /* FUN_004c7aa7 */
void crt_initstdio(void);                                    /* FUN_004cd66f */
uint32_t crt_onexit(uint32_t fn);                            /* FUN_004c2671 */
int32_t crt_atexit(uint32_t fn);                             /* FUN_004c26de */
void crt_onexitinit(void);                                   /* FUN_004c26f0 */
uint32_t crt_getenv(const uint8_t *name);                    /* FUN_004cfafd */
void crt_tzset_once(void);                                   /* FUN_004ce57c */
void crt_tzset(void);                                        /* FUN_004ce591 */
int32_t crt_isindst(const int32_t *tm);                      /* FUN_004ce7ef */
void crt_cvtdate(int32_t start, int32_t by_week, int32_t year, int32_t month, int32_t week, int32_t weekday, int32_t day, int32_t hour, int32_t minute, int32_t second, int32_t ms);   /* FUN_004ce99b */
