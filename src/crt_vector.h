/* crt_vector.h — what the compiler calls to make and unmake an array of C++ objects: D3DX's bones, bone maps, target rows */
#pragma once
#include <stdint.h>

void crt_vector_make(uint32_t at, uint32_t size, int32_t count, uint32_t make, uint32_t unmake);   /* FUN_004c25ef: the first one first */
void crt_vector_unmake(uint32_t at, uint32_t size, int32_t count, uint32_t unmake);                /* FUN_004c271f: the last one first */
