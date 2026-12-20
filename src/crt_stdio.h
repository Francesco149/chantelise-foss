/* crt_stdio.h — the C runtime's files: fopen .. fclose over a buffer, the table of open handles below them, the clock (MSVC 6) */
#pragma once
#include "crt_fmt.h"

uint32_t crt_fopen(const uint8_t *name, const uint8_t *mode);                /* FUN_004c2341 */
uint32_t crt_fsopen(const uint8_t *name, const uint8_t *mode, int32_t share);                  /* FUN_004c2321 */
uint32_t crt_openfile(const uint8_t *name, const uint8_t *mode, int32_t share, crt_file *f);   /* FUN_004c6fa0 */
uint32_t crt_getstream(void);                                /* FUN_004c7110 */
int32_t crt_fclose(crt_file *f);                             /* FUN_004c216f */
uint32_t crt_fread(uint8_t *to, uint32_t size, uint32_t n, crt_file *f);     /* FUN_004c21c5 */
uint32_t crt_fwrite(const uint8_t *from, uint32_t size, uint32_t n, crt_file *f);              /* FUN_004c29a9 */
int32_t crt_ftell(crt_file *f);                              /* FUN_004c240b */
int32_t crt_fseek(crt_file *f, int32_t offset, uint32_t origin);             /* FUN_004c2563 */
uint32_t crt_fgets(uint8_t *to, int32_t most, crt_file *f);  /* FUN_004c291e */
void crt_freebuf(crt_file *f);                               /* FUN_004c6849 */
int32_t crt_flush(crt_file *f);                              /* FUN_004c68af */
int32_t crt_filbuf(crt_file *f);                             /* FUN_004c6981 */
int32_t crt_flsbuf(int32_t c, crt_file *f);                  /* FUN_004c7188 */
void crt_getbuf(crt_file *f);                                /* FUN_004cd728 */

int32_t crt_sopen(const uint8_t *name, uint32_t how, int32_t share, uint32_t mode);            /* FUN_004cd76c */
int32_t crt_close(int32_t fd);                               /* FUN_004c6796 */
int32_t crt_read(int32_t fd, uint8_t *to, uint32_t n);       /* FUN_004c6a5a */
int32_t crt_write(int32_t fd, const uint8_t *from, uint32_t n);              /* FUN_004c8c01 */
int32_t crt_lseek(int32_t fd, int32_t offset, uint32_t origin);              /* FUN_004c7c52 */
int32_t crt_isatty(int32_t fd);                              /* FUN_004cda25 */
int32_t crt_alloc_osfhnd(void);                              /* FUN_004cd455 */
int32_t crt_set_osfhnd(int32_t fd, uint32_t handle);         /* FUN_004cd4ea */
int32_t crt_free_osfhnd(int32_t fd);                         /* FUN_004cd561 */
uint32_t crt_get_osfhandle(int32_t fd);                      /* FUN_004cd5db */
void crt_dosmaperr(uint32_t error);                          /* FUN_004cd3ee */
int32_t crt_time(int32_t *to);                               /* FUN_004c2ded */
