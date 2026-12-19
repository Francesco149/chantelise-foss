/* crawl.c — src/crawl.h. The clock 0x9e6f6e8 runs 1 a tick, more while a button is held (title-flow.md "Prologue"). */
#include "crawl.h"
#include "com.h"
#include "gate.h"
#include <stdint.h>

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define T I(0x9e6f6e8u)
#define SCENE_A 0x9e56938u
#define SCENE_B 0x9e56948u
#define LINES_A 0x9e56958u                           /* a sheet of lines, 128 px each */
#define LINES_B 0x9e56968u

static void texture(uint32_t rec) { void *d = DEV; COM_FN(com_fn3, d, 0xf4)(d, 0, W(rec)); }
static void state(uint32_t s, uint32_t v) { void *d = DEV; COM_FN(com_fn3, d, 0xc8)(d, s, v); }
static int32_t most(int32_t a) { return a > 255 ? 255 : a; }
static uint32_t grey(int32_t g) { return (((uint32_t)g | 0xffffff00u) << 8 | (uint32_t)g) << 8 | (uint32_t)g; }
static uint32_t white(int32_t a) { return (uint32_t)a << 24 | 0xffffffu; }
static void show(uint32_t add, uint32_t flush, uint32_t tex, float x, float y, float w, float h, float u0, float v0, float u1, float v1, uint32_t colour)
{
    float to[4] = { x, y, w, h }, from[4] = { u0, v0, u1, v1 };
    gc4(add, 0x405980u, P(to), P(from), tex, colour);
    gc0(flush, 0x405e00u);
}
static void line(uint32_t add, uint32_t flush, uint32_t sheet, int32_t i, int32_t alpha)
{
    const float v = (float)((long double)i * 128.0f);
    texture(sheet);
    show(add, flush, sheet, 0.0f, 176.0f, 640.0f, 128.0f, 0.0f, v, 640.0f, (float)((long double)v + 128.0f), white(alpha));
}

/* 0x9b2741c = 1: every new game */
static void main_story(void)
{
    static const int32_t end_a[5] = { 516, 716, 719, 672, 404 }, end_b[5] = { 490, 475, 570, 609, 386 };   /* when a line fades; the sixth stays */
    char b[256];
    gc0(0x467c08, 0x47d2e0u);
    if (T < 4800) {
        const long double v = 320.0f - (long double)T * 0.06666667f;
        texture(SCENE_A);
        show(0x467d28, 0x467d30, SCENE_A, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, (float)v, 640.0f, (float)(v + 480.0f), ~0u);
    } else {
        const int32_t left = 16255 - 2 * T;
        texture(SCENE_B);
        show(0x467d28, 0x467d30, SCENE_B, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, 640.0f, 480.0f, grey(T <= 8000 ? 255 : left < 0 ? 0 : left));
    }
    state(19, 2); state(20, 2);                      /* both ONE */
    if (T > 7220) {
        const int32_t t = T - 7220, x = 128 - 96 * t / 256;
        texture(0x9e56978u);
        show(0x467e2f, 0x467e37, 0x9e56978u, (float)(x < 32 ? 32 : x), 0.0f, 480.0f, 480.0f, 0.0f, 0.0f, 480.0f, 480.0f, grey(most(t)));
    }
    state(19, 5); state(20, 6);
    if (T > 8000) {
        texture(SCENE_B);
        show(0x467eee, 0x467ef6, SCENE_B, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, 640.0f, 480.0f, (uint32_t)most(2 * T - 16000) << 24);
    }
    for (int32_t i = 0; i != 6; i++) {
        const int32_t t = T - 800 * i;
        if (t <= 50 || t >= 850) continue;
        int32_t a = most(2 * t - 100);
        if (i != 5) {
            if (t > end_a[i]) a += 2 * (end_a[i] - t);
            gc3(0x467fc3, 0x4c238fu, P(b), 0x52c1b0u, (uint32_t)t);   /* "COUNT:%4d" */
            gc3(0x467fd1, 0x457d20u, 10, 21, P(b));
            if (a < 0) continue;
        }
        line(0x468057, 0x46805f, LINES_A, i, a);
    }
    for (int32_t i = 0; i != 5; i++) {
        const int32_t t = T - 640 * i - 5000;
        if (t <= 120 || t >= 800) continue;
        int32_t a = most(2 * t - 240);
        if (t > end_b[i]) a += 2 * (end_b[i] - t);
        gc3(0x468138, 0x4c238fu, P(b), 0x52c1b0u, (uint32_t)t);
        gc3(0x468146, 0x457d20u, 10, 21, P(b));
        if (a >= 0) line(0x4681cc, 0x4681d4, LINES_B, i, a);
    }
}
/* 2: the other scenario the title can offer (title-flow.md); no scenario of ours gets there */
static void second_scenario(void)
{
    gc0(0x4681f3, 0x47d2e0u);
    if (T < 3600) {
        const long double u = 160.0f - (long double)T * 0.044444446f;
        texture(SCENE_A);
        show(0x468280, 0x468288, SCENE_A, 0.0f, 0.0f, 640.0f, 480.0f, (float)u, 0.0f, (float)(u + 640.0f), 480.0f, ~0u);
    }
    if (T > 3472) {
        texture(SCENE_B);
        show(0x468323, 0x46832b, SCENE_B, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, 640.0f, 480.0f, white(most(2 * T - 6944)));
    }
    for (int32_t i = 0; i != 7; i++) {
        const int32_t t = T - 450 * i - 200;
        if (t <= 50 || t >= 450) continue;
        int32_t a = most(4 * t - 200);
        if (i != 5) {
            if (t > 386) a += 4 * (386 - t);
            if (a < 0) continue;
        }
        line(0x468413, 0x46841b, LINES_A, i, a);
    }
    for (int32_t i = 0; i != 3; i++) {               /* retail also has a length for a fifth line; there are three */
        const int32_t t = T - 720 * i - 3960;
        if (t <= 0 || t >= 640) continue;
        int32_t a = most(4 * t);
        if (t > 576) a += 4 * (640 - t) - 256;
        line(0x46851d, 0x468525, LINES_B, i, a);
    }
}

/* FUN_00467be0 */
void prologue_draw(void)
{
    if (W(0x9b2741cu) == 1) main_story(); else second_scenario();
}
