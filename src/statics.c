/* statics.c — src/statics.h. The compiler made a small function per object, called through the table 0x4de000 .. 0x4de128: an
 * initialiser, then atexit(its destructor). Here they are the rows below, in the table's order; 21 of the 73 do nothing or set
 * the few globals at the top. */
#include "statics.h"
#include "gate.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))

/* site = the atexit call, dtor = its argument; `n` texture records of 16 bytes at `at`, or model slots of 752 */
static const struct object { uint32_t site, dtor, at; uint8_t n, slots; } k_objects[52] = {
    { 0x45a945, 0x45a950u, 0x9dc3e30u, 30, 0 },
    { 0x45a9a5, 0x45a9b0u, 0x9dc1038u, 30, 0 },
    { 0x45a9f5, 0x45aa00u, 0x9dc5e10u, 1, 0 },
    { 0x45aa45, 0x45aa50u, 0x9dc5e20u, 20, 0 },
    { 0x45d595, 0x45d5a0u, 0x9e56708u, 1, 0 },
    { 0x45d5d5, 0x45d5e0u, 0x9e56d60u, 1, 0 },
    { 0x45d615, 0x45d620u, 0x9e0d828u, 1, 0 },
    { 0x45d655, 0x45d660u, 0x9e566e8u, 1, 0 },
    { 0x45d695, 0x45d6a0u, 0x9e0f188u, 1, 0 },
    { 0x45d6d5, 0x45d6e0u, 0x9e0de88u, 1, 0 },
    { 0x45d715, 0x45d720u, 0x9e55a28u, 1, 0 },
    { 0x45d755, 0x45d760u, 0x9e56678u, 1, 0 },
    { 0x45d795, 0x45d7a0u, 0x9e55a38u, 1, 0 },
    { 0x45d7d5, 0x45d7e0u, 0x9e56908u, 1, 0 },
    { 0x45d815, 0x45d820u, 0x9e0de78u, 1, 0 },
    { 0x45d855, 0x45d860u, 0x9e567d8u, 1, 0 },
    { 0x45d895, 0x45d8a0u, 0x9e0d818u, 1, 0 },
    { 0x45d8d5, 0x45d8e0u, 0x9e567b8u, 1, 0 },
    { 0x45d915, 0x45d920u, 0x9e55a18u, 1, 0 },
    { 0x45d955, 0x45d960u, 0x9e567c8u, 1, 0 },
    { 0x45d995, 0x45d9a0u, 0x9e566c8u, 1, 0 },
    { 0x45d9e5, 0x45d9f0u, 0x9e56608u, 5, 0 },
    { 0x45da45, 0x45da50u, 0x9e56938u, 25, 0 },
    { 0x45da95, 0x45daa0u, 0x9e567e8u, 1, 0 },
    { 0x45dae5, 0x45daf0u, 0x9e56718u, 10, 0 },
    { 0x45db45, 0x45db50u, 0x9e0f048u, 20, 0 },
    { 0x45dba5, 0x45dbb0u, 0x9e56d70u, 60, 0 },
    { 0x45dbf5, 0x45dc00u, 0x9e566f8u, 1, 0 },
    { 0x45dc35, 0x45dc40u, 0x9e56be8u, 1, 0 },
    { 0x45dc75, 0x45dc80u, 0x9e56bd8u, 1, 0 },
    { 0x45dcb5, 0x45dcc0u, 0x9e55a08u, 1, 0 },
    { 0x45dcf5, 0x45dd00u, 0x9e56688u, 1, 0 },
    { 0x45dd35, 0x45dd40u, 0x9e0f038u, 1, 0 },
    { 0x45dd75, 0x45dd80u, 0x9e0d7f8u, 1, 0 },
    { 0x45ddb5, 0x45ddc0u, 0x9e56918u, 1, 0 },
    { 0x45ddf5, 0x45de00u, 0x9e568f8u, 1, 0 },
    { 0x45de35, 0x45de40u, 0x9e56668u, 1, 0 },
    { 0x45de75, 0x45de80u, 0x9e56928u, 1, 0 },
    { 0x45deb5, 0x45dec0u, 0x9e56bc8u, 1, 0 },
    { 0x45def5, 0x45df00u, 0x9e56658u, 1, 0 },
    { 0x45df35, 0x45df40u, 0x9e0f198u, 1, 0 },
    { 0x45df75, 0x45df80u, 0x9e0d808u, 1, 0 },
    { 0x45dfb5, 0x45dfc0u, 0x9e566b8u, 1, 0 },
    { 0x45dff5, 0x45e000u, 0x9e566d8u, 1, 0 },
    { 0x45e035, 0x45e040u, 0x9e566a8u, 1, 0 },
    { 0x45e075, 0x45e080u, 0x9e4f1a8u, 1, 0 },
    { 0x45e0b5, 0x45e0c0u, 0x9e56698u, 1, 0 },
    { 0x45e105, 0x45e110u, 0x9e0d1b8u, 100, 0 },
    { 0x45e165, 0x45e170u, 0x9e0d838u, 100, 0 },
    { 0x45f525, 0x45f530u, 0x9e69d30u, 20, 1 },
    { 0x45f585, 0x45f590u, 0x9e0de98u, 6, 1 },
    { 0x45f5e5, 0x45f5f0u, 0x9e55a48u, 4, 1 },
};

static void slot_new(uint32_t s)                     /* FUN_004027e0 */
{
    W(s) = 0x4d52dcu;
    *(uint8_t *)(uintptr_t)(s + 4) = 0;
    I(s + 0x108) = 0; I(s + 0x200) = 0; I(s + 0x204) = 0;
    I(s + 0x20c) = 338; I(s + 0x210) = 3;
    I(s + 0x2e4) = 0; I(s + 0x208) = 0;
}

/* FUN_004c2ceb */
void statics_init(void)
{
    if (W(0x536f04u) != 0) gc0(0x4c2cf4, W(0x536f04u));                          /* the floating-point part, if it is linked in */
    gc2(0x4c2d00, 0x4c2dd3u, 0x4de12cu, 0x4de140u);                              /* the CRT's own */
    W(0x539d68u) = 0x4d52ecu; I(0x539d6cu) = 0;                                  /* FUN_00405880: the font object */
    F(0x57cdbcu) = (float)(320.0f - (long double)F(0x4df3b0u));                  /* FUN_00406990 */
    F(0x57cdc0u) = (float)(240.0f - (long double)F(0x4df3b4u));                  /* FUN_004069c0 */
    F(0x9c3c2f0u) = 0; F(0x9c3c2f4u) = 3.1415927410125732f; F(0x9c3c2f8u) = 0; F(0x9c3c2fcu) = 0;        /* FUN_00431220 */
    F(0x9dbe7b0u) = 0; F(0x9dbe7b4u) = 0; F(0x9dbe7b8u) = 555.0f;                /* FUN_00457c10: where the title is seen from */
    for (const struct object *o = k_objects; o != k_objects + 52; o++) {
        for (uint32_t i = 0; i != o->n; i++) {
            if (o->slots) slot_new(o->at + 752 * i);
            else { I(o->at + 16 * i + 12) = 0; I(o->at + 16 * i) = 0; }
        }
        gc1(o->site, 0x4c26deu, o->dtor);            /* atexit */
    }
}
