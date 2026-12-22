/* crt_end.h — the C runtime's end of the program: every file written out and closed; and three texts-and-numbers functions only libraries call (MSVC 6 libcmt) */
#pragma once
#include "crt_fmt.h"

int32_t crt_endstdio(void);                                  /* FUN_004cd714: exit's list */
int32_t crt_flush_every(void);                               /* FUN_004c690b */
int32_t crt_flsall(int32_t which);                           /* FUN_004c6914: 1: every open file, how many went well; 0: those written to, -1 when one fails */
int32_t crt_fflush(crt_file *f);                             /* FUN_004c6874: 0: all that are written to */
int32_t crt_commit(int32_t fd);                              /* FUN_004cd618: onto the disk */
int32_t crt_fcloseall(void);                                 /* FUN_004cf551: all but the first three; how many */
void crt_restore_filter(void);                               /* FUN_004cebfd: exit's list: the exception filter there was before */

int32_t crt_snprintf(uint8_t *to, uint32_t room, const uint8_t *format, uint32_t args);        /* FUN_004c3fde (args: where its variable arguments begin) */
int32_t crt_vsnprintf(uint8_t *to, uint32_t room, const uint8_t *format, uint32_t args);       /* FUN_004c402f */
uint32_t crt_fassign(int32_t is_double, uint32_t *to, const uint8_t *s);                       /* FUN_004c46f5: scanf's number */
int32_t crt_atodbl(uint32_t *to, const uint8_t *s);          /* FUN_004ccde9 */
int32_t crt_atoflt(uint32_t *to, const uint8_t *s);          /* FUN_004cce16 */
int32_t crt_ld12tof(const uint8_t *x, uint32_t *out);        /* FUN_004ccdd3 */
