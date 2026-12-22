/* imports.c — src/imports.h */
#include "imports.h"
#include "gate.h"

#define SLOT(a) (*(uint32_t *)(uintptr_t)(a))
/* FUN_0047fb60 */
uint32_t import_directinput8_create(uint32_t instance, uint32_t version, uint32_t iid, uint32_t out, uint32_t outer)
{
    return gc5(0x47fb60, SLOT(0x4d1010u), instance, version, iid, out, outer);
}
/* FUN_004c2090 */
uint32_t import_direct3d_create8(uint32_t version) { return gc1(0x4c2090, SLOT(0x4d1258u), version); }
/* FUN_004c2096 */
uint32_t import_directxfile_create(uint32_t out) { return gc1(0x4c2096, SLOT(0x4d1260u), out); }
