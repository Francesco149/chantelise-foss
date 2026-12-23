/* pauseblur.c — src/pauseblur.h. Names: leads. */
#include "pauseblur.h"
#include "com.h"
#include "gate.h"
#include <string.h>

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define TARGET 0x9e6f6c0u                            /* the surfaces taken from the device while another is drawn to */
#define DEPTH 0x9e6f6c4u
#define STEP I(0x9dc1014u)
#define CROSS_FADE I(0x9dc100cu)
#define FRAME 0x9e55a28u                             /* texture records */
#define SMALL 0x9e566e8u
#define PLAIN 0x9e0d828u
typedef uint32_t (COM_STDCALL *com_fn7)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);

static void texture(uint32_t t) { void *d = DEV; COM_FN(com_fn3, d, 0xf4)(d, 0, t); }
static void stage(uint32_t t, uint32_t v) { void *d = DEV; COM_FN(com_fn4, d, 0xfc)(d, 0, t, v); }
static void depth_taken(void) { void *d = DEV; COM_FN(com_fn2, d, 0x84)(d, DEPTH); }
static void target_set(uint32_t target, uint32_t depth) { void *d = DEV; COM_FN(com_fn3, d, 0x7c)(d, target, depth); }
static void drop(uint32_t at) { if (W(at) != 0) { com_release((void *)(uintptr_t)W(at)); W(at) = 0; } }
static void target_back(void) { target_set(W(TARGET), W(DEPTH)); drop(TARGET); drop(DEPTH); }
static void target_other(uint32_t target, uint32_t clear)
{
    void *d;
    depth_taken();
    d = DEV; COM_FN(com_fn2, d, 0x80)(d, TARGET);
    target_set(W(target), 0);
    d = DEV; COM_FN(com_fn7, d, 0x90)(d, 0, 0, 1, clear, 0x3f800000u, 0);   /* Clear */
    d = DEV; COM_FN(com_fn3, d, 0x94)(d, 3, 0x9e6dcbcu);
}
static void set4(float *r, float a, float b, float c, float d) { r[0] = a; r[1] = b; r[2] = c; r[3] = d; }
static void quad(uint32_t site, const float *from, float y, float h, uint32_t tex, uint32_t colour)
{
    float to[4] = { 0.0f, y, 640.0f, h };            /* scaled in place */
    gc4(site, 0x405980u, P(to), P(from), tex, colour);
}

/* the frame, smaller, then twelve faint copies of it drawn closer and closer */
static void blurred(float *from)
{
    float to[4] = { 0.0f, 0.0f, 640.0f, 256.0f };
    target_other(0x9e6e014u, 0xff0000c8u);
    texture(W(0x9e6e028u));
    set4(from, 0.0f, 0.0f, 640.0f, 480.0f);
    gc4(0x459cbc, 0x405910u, P(to), P(from), FRAME, ~0u);
    gc0(0x459cc4, 0x405e00u);
    target_back();
    target_other(0x9e6e010u, 0xff173c8cu);
    texture(W(0x9e6e02cu));
    const int wide = I(0x9dc101cu) != 0;             /* from above and below only */
    for (int32_t i = 0; i != 48; i += 4) {
        const float in = (float)i + 4.0f, half = in * 0.5f;
        set4(from, wide ? 0.0f : in, half, wide ? 640.0f : 640.0f - in, 256.0f - half);
        quad(wide ? 0x459e05 : 0x459e92, from, 0.0f, 480.0f, SMALL, 0x14dcdcdcu);
    }
    gc0(0x459eaa, 0x405e00u);
    target_back();
}

/* FUN_00459a90 */
void pause_blur(void)
{
    float *from = (float *)(void *)g_gate.buf(0x459a90u);   /* at step 2 retail draws the bars (0 high) from whatever its frame holds */
    if (STEP >= 2) {
        if (STEP == 2 && I(0x9b277b4u) == 0) { depth_taken(); target_back(); }
        gc0(0x459b05, 0x47d2e0u);
        stage(16, 2); stage(17, 2);
        if (I(0x9b277b4u) == 1) {
            const int32_t a = STEP * 16 > 255 ? 255 : STEP * 16;
            texture(W(PLAIN));
            set4(from, 1.0f, 1.0f, 7.0f, 7.0f);
            quad(0x459bc0, from, 0.0f, 480.0f, PLAIN, (uint32_t)a << 24 | 0x5fu);
            gc0(0x45a075, 0x405e00u);
        } else if (I(0x9b277b4u) == 0) {
            if (STEP == 3) blurred(from);
            if (STEP >= 3) {
                int32_t a = 22 * STEP > 255 ? 255 : 22 * STEP;
                if (STEP > 12) a += 32 * (12 - STEP);
                texture(W(0x9e6e028u));
                set4(from, 0.0f, 0.0f, 640.0f, 480.0f);
                quad(0x459f8d, from, 0.0f, 480.0f, FRAME, (uint32_t)a << 24 | 0xffffffu);
                gc0(0x459f95, 0x405e00u);
            }
            const int32_t n = STEP;
            float h = 0.0f;
            if (n > 12) h = (float)(32.0f - (long double)(8 * n - 96));
            else if (n >= 4) { h = (float)((long double)(n - 4) * 12.0f); if (h > 32.0f) h = 32.0f; }
            quad(0x45a02e, from, 0.0f, h, FRAME, 0xff000000u);
            quad(0x45a06d, from, (float)(480.0f - (long double)h), h, FRAME, 0xff000000u);
            gc0(0x45a075, 0x405e00u);
        }
    }
    if (CROSS_FADE < 2) return;
    if (CROSS_FADE == 2) { depth_taken(); target_back(); }
    gc0(0x45a0e0, 0x47d2e0u);
    texture(W(0x9e6e028u));
    set4(from, 0.0f, 0.0f, 640.0f, 480.0f);
    quad(0x45a169, from, 0.0f, 480.0f, FRAME, CROSS_FADE == 2 ? ~0u : (0xff000000u - ((uint32_t)CROSS_FADE << 27)) | 0xffffffu);
    gc0(0x45a171, 0x405e00u);
}
