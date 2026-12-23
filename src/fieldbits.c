/* fieldbits.c — src/fieldbits.h */
#include "fieldbits.h"
#include "com.h"
#include "gate.h"
#include "retail_data.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))
#define ONE 0x3f800000u
typedef uint32_t (COM_STDCALL *com_fn7)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }

/* FUN_0045b260 */
uint32_t event_pictures(void) { return W(0x9e0bb2cu); }
/* FUN_0045f9c0 */
uint32_t tex_free2(void) { return gc1(0x45f9c2, 0x45e2a0u, 2); }
/* FUN_0045fef0 */
uint32_t tex_free7(void) { return gc1(0x45fef2, 0x45e2a0u, 7); }
/* FUN_0045abf0 */
uint32_t event_scene_draw(void) { gc0(0x45abf0, 0x47d2e0u); return gc0(0x45abf5, 0x45b270u); }
/* FUN_00476d50 */
void pair_9e88928_reset(void) { W(0x9e88928u) = 0; W(0x9e8892cu) = 0; }
/* FUN_0040adc0 */
void player_overlay(int32_t v) { W(0x57ce00u) = 1; I(0x4df4f4u) = v; }
/* FUN_0040b080 */
void item_notice(int32_t item) { I(0x57ce08u) = item; W(0x57ce0cu) = 1; W(0x57cdd0u) = 1; }
/* FUN_00407760 */
void value_57cde8(uint32_t v) { W(0x57cde8u) = v; }

/* FUN_004788e0 */
void scene_8_draw(void)
{
    void *d = DEV;
    COM_FN(com_fn7, d, 0x90)(d, 0, 0, 3, 0xff00ffffu, ONE, 0);   /* Clear */
    gc1(0x478905, 0x478690u, ONE);
}

/* FUN_004413c0 */
void camera_set(void)
{
    if (W(0x9dc1014u) == 0 && W(0x9dbe5d4u) == 0) gc0(0x4413d2, 0x43e790u);
    void *d = DEV;
    COM_FN(com_fn3, d, 0x94)(d, 2, 0x9e6dc7cu);      /* SetTransform: the view */
    const uint32_t a[5] = { 0x9e6dcbcu, bits((long double)F(0x9e6dd80u) * 0.017453292f), 0x3faaaaabu, ONE, 0x43fa0000u };
    gcn(0x441410, 0x481733u, 5, a);                  /* D3DXMatrixPerspectiveFovRH: 4 : 3, 1 .. 500 */
    d = DEV;
    COM_FN(com_fn3, d, 0x94)(d, 3, 0x9e6dcbcu);
    gc1(0x441430, 0x434000u, W(0x9e6f69cu));
}

/* FUN_00401290 */
void down_notice(void)
{
    if (W(0x9c5b01cu + 6968u * W(0x9b272dcu)) == 23 && ++I(0x539c20u) == 1) gc2(0x4012c8, 0x46ec70u, 273, 180);
}
