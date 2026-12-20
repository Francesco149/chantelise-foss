/* inputpoll.c — src/inputpoll.h */
#include "inputpoll.h"
#include "com.h"
#include "gate.h"
#include "sysapi.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
typedef long double ld;

/* ---- 0x465850 ---- */
#define LOST 0x8007001eu                             /* DIERR_INPUTLOST */
#define KEEN (W(0x52bdbcu) != 0)                     /* keep the devices (lead) */
#define BOUND(row, k) (*(const int16_t *)(uintptr_t)(0x9b27630u + 22 * (uint32_t)(row) + 2 * (uint32_t)(k)))   /* four rows of eleven: 1 .. 40 a key, then 22 for each pad */
#define PRESS(player, bits) (*(uint16_t *)(uintptr_t)(0x9e6d7f8u + 10 * (uint32_t)(player)) |= (uint16_t)(bits))
static const uint16_t k_bit[11] = { 4, 1, 8, 2, 0x10, 0x20, 0x40, 0x80, 0x100, 0x200, 0x400 };   /* up right down left, the buttons */
static uint32_t acquire(void *d) { return COM_FN(com_fn1, d, 0x1c)(d); }
static uint32_t state_of(void *d, uint32_t size, void *to) { return COM_FN(com_fn3, d, 0x24)(d, size, P(to)); }

/* one pad: its hat, stick, triggers and sixteen buttons as 22 switches */
static void pad(int row, int n)
{
    void *d = (void *)(uintptr_t)W(0x9e6f6a8u + 4 * (uint32_t)n);
    if (W(0x9e6f6a0u) == 0 || d == 0) return;
    if ((int32_t)COM_FN(com_fn1, d, 0x64)(d) < 0) {
        uint32_t r = acquire(d);
        while (KEEN && r == LOST) r = acquire(d);
    }
    int32_t s[0x110 / 4];                            /* DIJOYSTATE2: x y z, rx ry rz, two sliders, four hats, the buttons from 0x30 */
    if ((int32_t)state_of(d, 0x110, s) < 0) return;
    int on[22] = { 0 };
    const int32_t hat = s[8], x = s[0], y = s[1], z = s[2];
    if (hat == 31500 || hat == 0 || hat == 4500) on[0] = 1;
    if (hat == 4500 || hat == 9000 || hat == 13500) on[1] = 1;
    if (hat == 13500 || hat == 18000 || hat == 22500) on[2] = 1;
    if (hat == 22500 || hat == 27000 || hat == 31500) on[3] = 1;
    if (y < -500) on[0] = 1;
    if (x > 500) on[1] = 1;
    if (y > 500) on[2] = 1;
    if (x < -500) on[3] = 1;
    if (z < -900) on[20] = 1;
    if (z > 900) on[21] = 1;
    for (int i = 0; i != 16; i++) if ((((const uint8_t *)s)[0x30 + i] & 0x80) != 0) on[4 + i] = 1;
    for (int i = 0; i != 22; i++) {
        if (on[i] == 0) continue;
        for (int k = 0; k != 11; k++) if (BOUND(row, k) - 1 == 39 + 22 * n + i) PRESS(row / 2, k_bit[k]);
    }
    for (int k = 3; k != 7; k += 2) {                /* rx, rz: the last two buttons whatever is bound */
        if (s[k] > 900) PRESS(row / 2, 0x400);
        if (s[k] < -900) PRESS(row / 2, 0x200);
    }
}
static void keys(const uint8_t *down)
{
    for (int key = 0; key != 256; key++) {
        if (key == 28 && (down[28] & 0x80) != 0) { PRESS(0, 0x10); I(0x9e6f6dcu) = 28; }   /* Enter and Backspace always */
        if (key == 14 && (down[14] & 0x80) != 0) PRESS(0, 0x20);
        if ((down[key] & 0x80) == 0) continue;
        for (int row = 0; row != 2; row++) for (int k = 0; k != 11; k++) {
            const int b = BOUND(row, k), most = k > 8 ? BOUND(row, 8) : b;   /* quirk: the last two are measured by the ninth */
            if (b >= 1 && most < 41 && B(0x52bdc7u + (uint32_t)b) == key) PRESS(row / 2, k_bit[k]);
        }
    }
}
/* FUN_00465850 */
void input_poll(void)
{
    W(0x9e6d7f8u) &= 0xffff0000u;
    *(uint16_t *)(uintptr_t)0x9e6d802u = 0;
    for (int row = 0; row != 4; row++) if (I(0x9e6f6b8u) != 0) {
        int n = 0;
        do pad(row, n); while (++n != I(0x9e6f6b8u));
    }
#define BOARD ((void *)(uintptr_t)W(0x9e6f6a4u))
    if (BOARD == 0) return;
    uint8_t down[256];
    uint32_t r = state_of(BOARD, 256, down);
    if ((int32_t)r >= 0) keys(down);
    else {
        if (!KEEN) return;
        if (r == LOST) acquire(BOARD);
    }
    while (KEEN) {                                   /* what it has buffered is thrown away */
        uint32_t event[5], n = 1;
        r = COM_FN(com_fn5, BOARD, 0x28)(BOARD, 20, P(event), P(&n), 0);
        if (r == LOST) acquire(BOARD);
        else if ((int32_t)r < 0 || n == 0) return;
    }
}

/* ---- 0x460000 ---- */
static const char *past(const char *p, char mark) { while (*p != mark) p++; return p + 1; }
static int says(uint32_t site, const char *line, uint32_t what, uint32_t n) { return gc3(site, 0x463ef0u, P(line), what, n) != 0; }
#define KEY(site) says(site, line, 0x52af98u, 16)    /* "  AnimationKey {" */
#define OVER(site) says(site, line, 0x52af94u, 3)    /* "  }" */
/* "frame;n;a,b,c..": n numbers */
static void numbers(const char *line, uint32_t to, int n, const uint32_t *site)
{
    const char *p = past(past(line, ';'), ';');
    for (int i = 0; i != n; i++) { F(to + 4 * (uint32_t)i) = (float)gcf1(site[i], 0x4c2813u, P(p)); if (i != 3) p = past(p, ','); }
}
/* FUN_00460000 */
void key_file(uint32_t name, int32_t which)
{
    static const uint32_t k_turn[4] = { 0x460186, 0x4601a4, 0x4601c2, 0x4601e0 }, k_look[3] = { 0x4602dd, 0x4602fb, 0x460319 }, k_place[3] = { 0x46045e, 0x46047c, 0x46049a };
    const uint32_t f = gc2(0x460015, 0x4c2341u, name, 0x4deff8u);   /* "rb" */
    if (f == 0) { const uint32_t a[4] = { W(0x9e6f65cu), name, 0x52afacu, 0 }; gcn(0x460030, W(0x4d1238u), 4, a); return; }
    const int32_t size = (int32_t)gc1(0x460042, 0x42fd40u, f);
    const uint32_t text = gc1(0x460051, 0x4c22adu, (uint32_t)size + 1);
    gc4(0x460061, 0x4c21c5u, text, 1, (uint32_t)size, f);
    gc1(0x460067, 0x4c216fu, f);
    B(text + (uint32_t)size + 1) = 0;                /* quirk: one past the block */
    W(0x9c5af0cu) = 0;
    int32_t at = 0, n = 0, step = 0;
    char line[512];
    while (at < size && B(text + (uint32_t)at) != 0) {
        int32_t i = 0;
        for (;;) {
            const char c = (char)B(text + (uint32_t)at++);
            line[i] = c;
            if (c == 0 || c == 13 || c == 10) break;
            i++;
            if (at >= size) break;
        }
        line[i + 1] = 0;
        if (line[0] == 13 || line[0] == 10 || line[0] == '/') continue;
        switch (step) {
        case 0: if (KEY(0x4600e9)) step = 1; break;
        case 3:
            if (OVER(0x46012e)) { step = 4; break; }
            numbers(line, 0x9cf3c18u + 16 * (uint32_t)(7500 * which + n), 4, k_turn);
            n++;
            break;
        case 4: if (KEY(0x46020d)) step = 5; break;
        case 5: if (KEY(0x460238)) step = 6; break;
        case 7: case 13: step++; n = 0; W(0x9c5af04u) = 0; break;
        case 8:
            if (OVER(0x46028c)) { step = 9; break; }
            numbers(line, 0x9aec8c8u + 12 * (uint32_t)(10000 * which + n), 3, k_look);
            n++;
            I(0x9c5af04u)++;
            break;
        case 9: if (KEY(0x46035f)) { W(0x9c5af0cu) = 1; step = 10; } break;
        case 10: if (KEY(0x460394)) step = 11; break;
        case 11: if (KEY(0x4603bf)) step = 12; break;
        case 14:
            if (OVER(0x460413)) goto over;
            numbers(line, 0x9ab1f48u + 12 * (uint32_t)(10000 * which + n), 3, k_place);
            n++;
            I(0x9c5af04u)++;
            break;
        default: step++; break;                      /* 1 2 6 12: a line that says nothing here */
        }
    }
over:
    gc1(0x4604d4, 0x4c2140u, text);
}

/* ---- the host's odds and ends ---- */
#define FONT_H I(0x4df2a8u)
#define FONT_W I(0x4df2acu)
/* FUN_00406230 */
void font_name(void)
{
    const uint8_t mode = B(0x9b277b0u);
    if ((mode & 1) != 0) {
        const ld h = (ld)(int32_t)(W(0x52bda0u) * 22u) * 0.0015625f;
        if (FONT_H == h && FONT_W == 100) return;
        FONT_H = (int32_t)(int64_t)h;
        FONT_W = 100;
        if (gc0(0x406289, 0x405e60u) != 0) FONT_H = (int32_t)(int64_t)((ld)(int32_t)(W(0x52bda0u) * 22u) * 0.0015625f - 1.0f);
    } else if ((mode & 2) != 0 && (FONT_H != 44 || FONT_W != 200)) {
        FONT_H = 44;
        FONT_W = 200;
        if (gc0(0x4062ea, 0x405e60u) != 0) FONT_H = 43;
    }
}
/* FUN_00405ee0 */
void font_gone(void) { gct0(0x405ee5, 0x406130u, 0x539d68u); }   /* a tail jump */
/* FUN_004649e0 */
uint32_t exe_folder(void)
{
    const uint32_t name = 0x9e6ddf4u, a[3] = { W(0x9e6e008u), name, 0x200 };
    gcn(0x4649f1, W(0x4d110cu), 3, a);               /* GetModuleFileNameA */
    uint32_t n = 0;
    while (B(name + n) != 0) n++;
    W(0x9e6dff4u) = n;
    if (B(name + n) != '\\') do { B(name + n) = 0; W(0x9e6dff4u) = --n; } while (B(name + n) != '\\');
    return name;
}

/* three more of the loaders' threads: the flag is 2 while it loads, 1 when it is done */
static uint32_t loaded(uint32_t flag, uint32_t open)
{
    g_sys.CloseHandle((void *)(uintptr_t)W(0x9dc0f80u));
    W(0x9dc0fe4u) = 0;
    W(0x9dc0fe8u) = 0;
    W(flag) = 1;
    if (I(0x9dc0ffcu) == 1) gc2(open, 0x458790u, 0, 17);
    return 1;
}
/* FUN_00458a10 */
uint32_t loader_shop(void) { gc0(0x458a10, 0x45fd60u); return loaded(0x9b27290u, 0x458a45); }
/* FUN_00458a60 */
uint32_t loader_exchange(void) { gc0(0x458a60, 0x4308a0u); gc0(0x458a65, 0x45ff00u); return loaded(0x9b27294u, 0x458a9a); }
/* FUN_00458ab0 */
uint32_t loader_dungeon(void) { gc1(0x458ab2, 0x476da0u, 0); gc0(0x458aba, 0x476d70u); gc0(0x458abf, 0x45fb20u); return loaded(0x9b2729cu, 0x458afc); }
static uint32_t started(uint32_t entry, uint32_t flag, int32_t how)
{
    W(0x9dc0fe4u) = 1;
    W(0x9dc0fe8u) = 1;
    W(flag) = 2;
    I(0x9dc0ffcu) = how;
    return W(0x9dc0f80u) = P(g_sys.CreateThread(0, 0, entry, 0, 0, (uint32_t *)(uintptr_t)0x9dc0dd0u));
}
/* FUN_00458b80 */
uint32_t loader_start_shop(int32_t how) { return started(0x458a10u, 0x9b27290u, how); }
/* FUN_00458bc0 */
uint32_t loader_start_exchange(int32_t how) { return started(0x458a60u, 0x9b27294u, how); }
/* FUN_00458c00 */
uint32_t loader_start_dungeon(int32_t how) { return started(0x458ab0u, 0x9b2729cu, how); }
