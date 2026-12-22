/* crt_start.h — the C runtime around WinMain: the entry point, its tables of functions, exit, and what it says when it fails (MSVC 6 libcmt) */
#pragma once
#include <stdint.h>

void crt_fpmath(void);                                       /* FUN_004c209c */
int32_t crt_p5_bug(void);                                    /* FUN_004c45ce */
int32_t crt_p5_mp_bug(void);                                 /* FUN_004c460c */
void crt_set_filter(void);                                   /* FUN_004cebec */
int32_t crt_unhandled(uint32_t info);                        /* FUN_004ceba6 (stdcall) */
int32_t crt_validate_execute(uint32_t fn);                   /* FUN_004cec42 */
int32_t crt_callnewh(uint32_t size);                         /* FUN_004c6f85 */
int32_t crt_sptype(uint32_t lo, uint32_t hi);                /* FUN_004c9c95: a double's kind: 1 inf, 2 -inf, 3 quiet, 4 signalling nan, 0 a number */

void crt_doexit(uint32_t code, int32_t quick, uint32_t stay);                                /* FUN_004c2d3a */
void crt_exit(uint32_t code);                                /* FUN_004c2d18 */
void crt_exit_quick(uint32_t code);                          /* FUN_004c2d29: _exit */
void crt_amsg_exit(uint32_t error);                          /* FUN_004c2fbf */
void crt_fast_error_exit(uint32_t error);                    /* FUN_004c2fe4 */
void crt_msg_banner(void);                                   /* FUN_004c98ee */
void crt_nmsg_write(uint32_t error);                         /* FUN_004c9927 */
int32_t crt_message_box(uint32_t text, uint32_t title, uint32_t type);                       /* FUN_004ceb1d */
uint32_t crt_xcptlookup(uint32_t code);                      /* FUN_004c941b */
int32_t crt_xcptfilter(uint32_t code, uint32_t info);        /* FUN_004c92da */
void crt_start(void);                                        /* FUN_004c2ec9 */
