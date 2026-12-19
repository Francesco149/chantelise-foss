/* dbgdraw.c — src/dbgdraw.h */
#include "dbgdraw.h"
#include "com.h"
#include "gate.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define FONT 0x9e0d828u                              /* 16 x n letters, 8 px each */
#define GRID 0x9dbf1b0u                              /* 80 letters a row (dbg_text_put) */
#define FLAG I(0x9dc0fd8u)                           /* the flag the page's cursor is on (lead) */

static void state(uint32_t s, uint32_t v) { void *d = DEV; COM_FN(com_fn3, d, 0xc8)(d, s, v); }
static void quad(uint32_t site, float x, float y, float w, float h, float u0, float v0, float u1, float v1, uint32_t colour)
{
    float to[4] = { x, y, w, h }, from[4] = { u0, v0, u1, v1 };
    gc4(site, 0x405980u, P(to), P(from), FONT, colour);
}
static void letter(uint32_t site, int32_t c, int32_t x, int32_t y)
{
    const int32_t u = c % 16 * 8, v = c / 16 * 8;
    if (c != 0) quad(site, (float)x, (float)y, 8.0f, 8.0f, (float)u, (float)v, (float)(u + 8), (float)(v + 8), ~0u);
}

/* FUN_00457d60 */
void dbg_draw(void)
{
    void *d = DEV;
    COM_FN(com_fn3, d, 0xf4)(d, 0, W(FONT));
    state(27, 1); state(19, 5); state(20, 6);
    d = DEV;
    COM_FN(com_fn4, d, 0xfc)(d, 0, 1, 4);
    if (W(0x9dc0fccu) != 0) {                        /* 32 rows of 16 save flags */
        const uint32_t slot = SLOT;
        char b[256], cell[256];
        gc0(0x457df9, 0x457d00u);
        for (int32_t r = 0; r != 32; r++) {
            const int32_t page = FLAG / 32;
            const uint32_t at = slot + 0x3670 + (uint32_t)(16 * r + page + 300);
            gc3(0x457e2e, 0x4c238fu, P(b), 0x52a16cu, (uint32_t)(r + 32 * page));
            gc3(0x457e41, 0x457d20u, 2, (uint32_t)(r + 5), P(b));
            for (uint32_t k = 0; k != 16; k++) {
                gc3(0x457e68, 0x4c238fu, P(cell), 0x4df5c4u, B(at + k));
                gc3(0x457e74, 0x457d20u, 6 + 3 * k, (uint32_t)(r + 5), P(cell));
            }
        }
        for (uint32_t k = 0; k != 16; k++) {
            gc3(0x457eae, 0x4c238fu, P(cell), 0x52a16cu, k);
            gc3(0x457ebb, 0x457d20u, 5 + 3 * k, 4, P(cell));
        }
        quad(0x457f20, 0.0f, 0.0f, 640.0f, 480.0f, 2.0f, 2.0f, 6.0f, 6.0f, 0xff37379bu);
        for (int32_t r = 0; r != 40; r++)
            for (int32_t c = 0; c != 60; c++) letter(0x457fe2, (int8_t)B(GRID + 80u * (uint32_t)r + (uint32_t)c), 10 * c, 10 * r);
        quad(0x458083, 16.0f, (float)(10 * (FLAG % 32) + 58), 560.0f, 1.0f, 33.0f, 2.0f, 37.0f, 6.0f, ~0u);
        quad(0x4580e8, (float)(30 * I(0x9dc0fd4u) + 68), 32.0f, 1.0f, 400.0f, 33.0f, 2.0f, 37.0f, 6.0f, ~0u);
    } else {
        for (int32_t r = 0; r != 60; r++)
            for (int32_t c = 0; c != 80; c++) letter(0x4581a9, (int8_t)B(GRID + 80u * (uint32_t)r + (uint32_t)c), 8 * c, 8 * r);
    }
    /* the load meter: its bar, a mark every 50, the load */
    quad(0x45822e, 24.0f, 464.0f, 400.0f, 8.0f, 0.0f, 0.0f, 7.0f, 7.0f, 0x7fffffffu);
    for (int32_t x = 74; x != 474; x += 50) quad(0x458293, (float)x, 464.0f, 2.0f, 8.0f, 8.0f, 0.0f, 15.0f, 7.0f, 0x7fffffffu);
    quad(0x458300, 24.0f, 466.0f, (float)I(0x9dc0fd0u), 4.0f, 16.0f, 0.0f, 23.0f, 7.0f, 0x7fffffffu);
    gc0(0x458308, 0x405e00u);
}
