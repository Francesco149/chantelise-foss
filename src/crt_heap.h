/* crt_heap.h — the C runtime's heap: MSVC 6's small blocks over HeapAlloc. Every block must lie where retail's lies */
#pragma once
#include <stdint.h>

void *crt_malloc(uint32_t n);                                /* FUN_004c22ad */
void crt_free(void *p);                                      /* FUN_004c2140 */
void *crt_calloc(uint32_t count, uint32_t size);             /* FUN_004c453f */
void *crt_realloc(void *p, uint32_t n);                      /* FUN_004c7dcc */
uint32_t crt_msize(void *p);                                 /* FUN_004c7eec */
void *crt_new(uint32_t n);                                   /* FUN_004c2132: operator new */
void crt_delete(void *p);                                    /* FUN_004c20ec: operator delete */
void *crt_nh_malloc(uint32_t n, uint32_t again);             /* FUN_004c22bf */
void *crt_heap_alloc(uint32_t n);                            /* FUN_004c22eb */
uint32_t crt_heap_init(int32_t mt);                          /* FUN_004c5c1b: _heap_init */
uint32_t crt_sbh_heap_init(void);                            /* FUN_004c5c57 */
uint8_t *crt_sbh_find_block(const void *p);                  /* FUN_004c5c95: the region header p lies in, 0: HeapAlloc's */
void crt_sbh_free_block(uint8_t *hdr, uint8_t *p);           /* FUN_004c5cc0 */
void *crt_sbh_alloc_block(int32_t n);                        /* FUN_004c5feb */
uint8_t *crt_sbh_alloc_new_region(void);                     /* FUN_004c62f4 */
int32_t crt_sbh_alloc_new_group(uint8_t *hdr);               /* FUN_004c63a5 */
int32_t crt_sbh_resize_block(uint8_t *hdr, uint8_t *p, int32_t n);   /* FUN_004c64a0: in place: 1, else 0 */
