/* crt_vector.c — src/crt_vector.h. Both of retail's stand in a __try whose end unmakes what was made when a constructor or destructor throws a C++ exception;
 * nothing in the exe throws one (docs/plans/libraries.md "What of the C runtime cannot run"), so that half is not here. */
#include "crt_vector.h"
#include "gate.h"

/* FUN_004c25ef */
void crt_vector_make(uint32_t at, uint32_t size, int32_t count, uint32_t make, uint32_t unmake)
{
    (void)unmake;
    for (int32_t i = 0; i < count; i++) gct0(0x4c262a, make, at + size * (uint32_t)i);
}
/* FUN_004c271f */
void crt_vector_unmake(uint32_t at, uint32_t size, int32_t count, uint32_t unmake)
{
    uint32_t left = (uint32_t)count;
    while ((int32_t)--left >= 0) gct0(0x4c2761, unmake, at + size * left);
}
