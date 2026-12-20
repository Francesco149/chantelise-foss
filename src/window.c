/* window.c — src/window.h. Every system call goes through a retail call gate: most of them can call the window procedure,
 * which needs the game's own stack under it. */
#include "window.h"
#include "gate.h"
#include <string.h>

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define ARGS(...) (int)(sizeof((uint32_t[]){ __VA_ARGS__ }) / 4), (const uint32_t[]){ __VA_ARGS__ }
#define SYS(site, slot, ...) gcn(site, W(slot), ARGS(__VA_ARGS__))             /* through the exe's import table */
#define SYS0(site, slot) gc0(site, W(slot))
#define VT(o, off) W(W(o) + (off))
#define CO(site, o, off, ...) gcn(site, VT(o, off), ARGS(o, __VA_ARGS__))      /* a COM method */
#define CO1(site, o, off) gc1(site, VT(o, off), o)
#define OK(r) ((int32_t)(r) >= 0)
#define WND W(0x9e6f65cu)
#define INI 0x9e567f8u
#define WIDTH I(0x52bda0u)
#define HEIGHT I(0x52bda4u)
#define D3D W(0x9e6f698u)
#define DEVICE W(0x9e6f69cu)
#define DINPUT W(0x9e6f6a0u)
#define KEYS W(0x9e6f6a4u)
#define PADS 0x9e6f6a8u
#define PAD_COUNT I(0x9e6f6b8u)

static void dropped(uint32_t site, uint32_t at) { if (W(at) != 0) { CO1(site, W(at), 8); W(at) = 0; } }

/* FUN_00401000: 48 bytes a window: the handle, a WINDOWPLACEMENT */
uint32_t window_noted(uint32_t wnd)
{
    char cls[500], title[500];
    SYS(0x401019, 0x4d11c0u, wnd, P(title), 500);
    SYS(0x40102d, 0x4d11bcu, wnd, P(cls), 500);
    if (SYS(0x401034, 0x4d11b8u, wnd) == 0 || SYS(0x401041, 0x4d11b4u, wnd, 4) != 0) return 1;      /* visible, not owned */
    if ((int32_t)SYS(0x401050, 0x4d1144u, P(title)) <= 0 || SYS(0x401067, 0x4d1150u, P(cls), 0x4de180u) == 0) return 1;   /* "Progman" */
    if (I(0x539c00u) >= 100) return 1;
    const uint32_t r = 0x538944u + 48 * W(0x539c00u);
    W(r) = 44;
    SYS(0x40108f, 0x4d11b0u, wnd, r);
    W(0x538940u + 48 * W(0x539c00u)) = wnd;
    I(0x539c00u)++;
    return 1;
}
/* FUN_004010c0 */
uint32_t window_put_back(uint32_t wnd)
{
    char title[500];
    int32_t i = 0;
    SYS(0x4010d9, 0x4d11c0u, wnd, P(title), 500);
    const int32_t n = I(0x539c00u);
    while (i < n && W(0x538940u + 48 * (uint32_t)i) != wnd) i++;
    if (i != n) SYS(0x40110e, 0x4d1240u, wnd, 0x538944u + 48 * (uint32_t)i);
    return 1;
}
/* FUN_00401130 */
uint32_t windows_note(void) { I(0x539c00u) = 0; return SYS(0x401141, 0x4d11acu, 0x401000u, 0) != 0; }
/* FUN_00401150 */
uint32_t windows_back(void) { return SYS(0x401157, 0x4d11acu, 0x4010c0u, 0) != 0; }

/* FUN_004643b0 */
void setting_save(uint32_t section, uint32_t key, int32_t value, uint32_t file)
{
    char b[52];
    SYS(0x4643c2, 0x4d1234u, P(b), 0x4df5c4u, (uint32_t)value);                  /* "%d" */
    SYS(0x4643df, 0x4d1118u, section, key, P(b), file);
}
/* FUN_00464730 */
void settings_save(void)
{
    gc4(0x464745, 0x4643b0u, 0x52bc9cu, 0x52bca4u, W(0x9b277a8u), INI);          /* config: se, mu */
    gc4(0x464760, 0x4643b0u, 0x52bc9cu, 0x52bc98u, W(0x9b277acu), INI);
    if (I(0x9b277d0u) == 0) return;
    gc4(0x464787, 0x4643b0u, 0x52bd60u, 0x52bcb8u, W(0x9b277d4u), INI);          /* setup: winx, winy */
    gc4(0x4647a1, 0x4643b0u, 0x52bd60u, 0x52bcb0u, W(0x9b277d8u), INI);
}

/* FUN_00464a40 */
uint32_t window_make(uint32_t inst, uint32_t show)
{
    uint32_t cls[12] = { 48, 64, 0x4653c0u, 0, 0, inst, 0, 0, 0, 183, 0x52c06cu, 0 };     /* WNDCLASSEXA; "Azum Main Window" */
    W(0x9e6e008u) = inst;
    W(0x9e6f680u) = 0;
    W(0x52bdbcu) = 1;
    cls[6] = SYS(0x464a88, 0x4d11f4u, inst, 103);
    cls[7] = SYS(0x464a98, 0x4d1224u, 0, 0x7f00);
    if ((uint16_t)SYS(0x464abf, 0x4d11f8u, P(cls)) == 0) return 0;
    int32_t r[4] = { 0, 0, WIDTH, HEIGHT }, now[4];
    SYS(0x464afa, 0x4d11fcu, P(r), 0xcf0000u, 1);
    if (I(0x9b2724cu) == 1) {                        /* winmode */
        uint32_t x = 0x80000000u, y = 0x80000000u;
        if (I(0x9b277d0u) != 0) { x = W(0x9b277d4u); y = W(0x9b277d8u); }
        int32_t high = HEIGHT + (int32_t)SYS(0x464b50, 0x4d1200u, 4);            /* the caption */
        const int32_t frame = (int32_t)SYS(0x464b56, 0x4d1200u, 33);
        high += (int32_t)SYS(0x464b5c, 0x4d1200u, 55) + 2 * frame;               /* the menu */
        const int32_t wide = WIDTH + 2 * (int32_t)SYS(0x464b65, 0x4d1200u, 33);
        WND = SYS(0x464b93, 0x4d11c4u, 0, 0x52c06cu, 0x52bda8u, 0xcf0000u, x, y, (uint32_t)wide, (uint32_t)high, 0, 0, inst, 0);
        SYS(0x464ba4, 0x4d1204u, WND, P(now));
        SYS(0x464bbf, 0x4d1208u, WND, (uint32_t)now[0], (uint32_t)now[1], (uint32_t)wide, (uint32_t)high, 1);
    } else
        WND = SYS(0x464bf9, 0x4d11c4u, 0, 0x52c06cu, 0x52bda8u, 0x80000000u, 0x80000000u, 0x80000000u, (uint32_t)(r[2] - r[0]), (uint32_t)(r[3] - r[0]), 0, 0, inst, 0);
    SYS(0x464c0f, 0x4d120cu, WND, show);
    SYS(0x464c1c, 0x4d1210u, WND);
    return 1;
}

static uint32_t metric(uint32_t site, uint32_t what) { return SYS(site, 0x4d1200u, what); }
/* WM_SIZING: 4 : 3 is kept (while the menu says so) by moving the edge that is not held */
static void resized(uint32_t edge, uint32_t rect)
{
    const int32_t wide = I(rect + 8) - 2 * (int32_t)metric(0x4655a4, 33) - I(rect);
    int32_t high;
    if (I(0x9e6f694u) != 0) { high = 2 * (int32_t)metric(0x4655c0, 33); high += (int32_t)metric(0x4655c6, 55) + 168; }
    else { high = 2 * (int32_t)metric(0x4655d1, 33); high += (int32_t)metric(0x4655d7, 55); }
    high += (int32_t)metric(0x4655de, 4) + 480 * wide / 640;
    if (I(0x9b2762cu) != 1) return;
    if (edge == 1 || edge == 2 || edge == 7 || edge == 8 || edge == 6) I(rect + 12) = I(rect + 4) + high;
    if (edge >= 3 && edge <= 5) {
        I(rect + 4) = I(rect + 12) - high;
        if (I(rect + 4) < 0) { I(rect + 4) = 0; I(rect + 12) = high; }
    }
}
static void menu_chosen(uint32_t wnd, uint32_t item)
{
    static const int32_t k_half[5] = { 1, 2, 3, 4, 6 };
    switch (item) {
    case 0x9c42u: SYS(0x4656a7, 0x4d11e4u, wnd, 16, 0, 0); return;               /* WM_CLOSE */
    case 0x9c43u: gc0(0x4656b9, 0x465390u); return;
    case 0x9c44u:
        W(0x9b2762cu) ^= 1;
        if (W(0x9b2762cu) == 1) SYS(0x465713, 0x4d11f0u, SYS(0x46570c, 0x4d11ecu, wnd), 0x9c44u, 8);
        else SYS(0x465738, 0x4d11f0u, SYS(0x465731, 0x4d11ecu, wnd), 0x9c44u, 0);
        return;
    case 0x9c45u: case 0x9c46u: case 0x9c47u: case 0x9c48u: case 0x9c49u: {      /* half the size, the size, .. three times */
        int32_t r[4], wide = k_half[item - 0x9c45u] * WIDTH / 2, high = k_half[item - 0x9c45u] * HEIGHT / 2;
        SYS(0x465793, 0x4d1204u, wnd, P(r));
        high += (int32_t)metric(0x4657a1, 4);
        const int32_t frame = (int32_t)metric(0x4657a7, 33);
        high += (int32_t)metric(0x4657ad, 55) + 2 * frame;
        wide += 2 * (int32_t)metric(0x4657b6, 33);
        if (I(0x9e6f694u) != 0) high += 168;
        SYS(0x4657dd, 0x4d1208u, wnd, (uint32_t)r[0], (uint32_t)r[1], (uint32_t)wide, (uint32_t)high, 1);
        return;
    }
    case 0x9c4au: SYS(0x4656dc, 0x4d11e8u, 0, 101, WND, 0x405650u, 0); return;
    default: return;
    }
}
/* FUN_004653c0 */
uint32_t window_proc(uint32_t wnd, uint32_t msg, uint32_t w, uint32_t l)
{
    switch (msg) {
    case 1: gc0(0x4654e2, 0x401130u); return 0;      /* WM_CREATE */
    case 2: {                                        /* WM_DESTROY */
        int32_t r[4];
        SYS(0x4654af, 0x4d1204u, WND, P(r));
        I(0x9b277d4u) = r[0]; I(0x9b277d8u) = r[1];
        gc0(0x4654c9, 0x401150u);
        SYS(0x4654d0, 0x4d11dcu, 0);
        return 0;
    }
    case 6: {                                        /* WM_ACTIVATE: the frames stop while it is an icon */
        const uint32_t off = w == 0 ? 0x20 : 0x1c;   /* Unacquire, Acquire */
        W(0x9e6f680u) = w >> 16 == 0;
        if (DINPUT == 0) return 0;
        if (KEYS != 0) { if (w == 0) CO1(0x465425, KEYS, off); else CO1(0x465468, KEYS, off); }
        for (int32_t i = 0; i != PAD_COUNT; i++) {
            const uint32_t pad = W(PADS + 4 * (uint32_t)i);
            if (pad != 0) { if (w == 0) CO1(0x465445, pad, off); else CO1(0x465488, pad, off); }
        }
        return 0;
    }
    case 16:                                         /* WM_CLOSE */
        if (I(0x9e9f230u) != 0) return SYS(0x46550d, 0x4d11e0u, wnd, 16, w, l);
        if (SYS(0x46552f, 0x4d1238u, WND, 0x52c080u, 0x52c0a8u, 4) != 6) return 0;
        return SYS(0x46554f, 0x4d11e0u, wnd, 16, w, l);
    case 0x100:                                      /* WM_KEYDOWN: ESC */
        if (w != 27 || gc0(0x4657f6, 0x458870u) != 0) return 0;
        if (I(0x9b27284u) == 0) SYS(0x4656a7, 0x4d11e4u, wnd, 16, 0, 0);
        else gc0(0x46580c, 0x458f20u);
        return 0;
    case 0x111: menu_chosen(wnd, w & 0xffff); return 0;
    case 0x214: resized(w, l); return 0;
    default: return SYS(0x46558c, 0x4d11e0u, wnd, msg, w, l);
    }
}

/* FUN_00464c30 */
void camera_reset(void)
{
    F(0x9e6dcfcu) = 0; F(0x9e6dd00u) = 180.0f; F(0x9e6dd04u) = -45.0f;
    F(0x9e6dd08u) = 0; F(0x9e6dd0cu) = 0; F(0x9e6dd10u) = 0;
    F(0x9e6dd7cu) = 0; F(0x9e6dd80u) = 45.0f;
}
/* FUN_00464c90 */
uint32_t device_make(void)
{
    static const uint32_t k_how[4] = { 0x44, 0x80, 0x20, 0 };      /* hardware (multithreaded), mixed, software vertices */
    uint32_t caps[53];
    D3D = gc1(0x464c9b, 0x4c2090u, 220);
    if (D3D == 0) return 0;
    if (!OK(CO(0x464cba, D3D, 0x20, 0, 0x9e6f670u))) return 0;     /* the desktop's mode */
    memset((void *)(uintptr_t)0x9e6dc48u, 0, 52);                  /* D3DPRESENT_PARAMETERS */
    if (I(0x9b2724cu) == 1) { W(0x9e6dc64u) = 1; W(0x9e6dc50u) = W(0x9e6f67cu); W(0x9e6dc5cu) = 1; }
    else { W(0x9e6dc64u) = 0; W(0x9e6dc50u) = 23; W(0x9e6dc5cu) = 3; W(0x9e6dc78u) = 0x80000000u; }
    I(0x9e6dc4cu) = HEIGHT; I(0x9e6dc48u) = WIDTH;
    W(0x9e6dc58u) = 0; W(0x9e6dc54u) = 1; W(0x9e6dc68u) = 1; W(0x9e6dc6cu) = 80;
    CO(0x464d71, D3D, 0x34, 0, 1, P(caps));
    for (uint32_t i = caps[49] < 0xfffe0101u ? 1 : 0; k_how[i] != 0; i++)                 /* vertex shaders 1.1 or not */
        if (OK(CO(0x464dd0, D3D, 0x3c, 0, 1, WND, k_how[i], 0x9e6dc48u, 0x9e6f69cu))) break;
    camera_reset();
    memset((void *)(uintptr_t)0x9e6dd14u, 0, 104);                 /* the light, the material */
    W(0x9e6dda4u) = 0; W(0x9e6dda8u) = 0; W(0x9e6ddacu) = 0; W(0x9e6ddb4u) = 0; W(0x9e6ddb8u) = 0; W(0x9e6ddbcu) = 0;
    W(0x9e6dd14u) = 3;
    F(0x9e6dd18u) = 1.0f; F(0x9e6dd1cu) = 1.0f; F(0x9e6dd20u) = 1.0f;
    F(0x9e6dd28u) = 0.5f; F(0x9e6dd2cu) = 0.5f; F(0x9e6dd30u) = 0.5f;
    F(0x9e6dd38u) = 0.4f; F(0x9e6dd3cu) = 0.4f; F(0x9e6dd40u) = 0.4f;
    F(0x9e6dd84u) = 1.0f; F(0x9e6dd88u) = 1.0f; F(0x9e6dd8cu) = 1.0f;
    F(0x9e6dd94u) = 1.0f; F(0x9e6dd98u) = 1.0f; F(0x9e6dd9cu) = 1.0f;
    return 1;
}

/* FUN_00404030 */
uint32_t model_slot_init(uint32_t slot, uint32_t f200, uint32_t dev, uint32_t caps)
{
    uint32_t screen;
    W(slot + 0x200) = f200;
    W(slot + 0x108) = dev;
    if (dev == 0) return 0;
    CO(0x404058, dev, 0x40, 0, 0, P(&screen));                     /* the back buffer: its description */
    CO(0x404069, screen, 0x20, slot + 0x10c);
    CO1(0x404073, screen, 8);
    memcpy((void *)(uintptr_t)(slot + 0x12c), (const void *)(uintptr_t)caps, 212);
    return 0;
}
/* FUN_00431280 */
uint32_t model_slots_init(uint32_t d3d, uint32_t dev)
{
    uint32_t caps[53];
    CO(0x431298, d3d, 0x34, 0, 1, P(caps));
    for (uint32_t s = 0x9e69d30u; s != 0x9e6d7f0u; s += 752) gct3(0x4312b1, 0x404030u, s, 0, dev, P(caps));
    for (uint32_t s = 0x9e0de98u; s != 0x9e0f038u; s += 752) gct3(0x4312d3, 0x404030u, s, 0, dev, P(caps));
    gct3(0x4312f3, 0x404030u, 0x9e55a48u, 0, dev, P(caps));
    gct3(0x431305, 0x404030u, 0x9e55d38u, 0, dev, P(caps));
    gct3(0x431317, 0x404030u, 0x9e56028u, 0, dev, P(caps));
    gct3(0x431329, 0x404030u, 0x9e56318u, 0, dev, P(caps));
    return 0;
}

/* FUN_00465220 */
uint32_t pad_found(uint32_t what)
{
    if (!OK(CO(0x465240, DINPUT, 0xc, what + 4, PADS + 4 * W(0x9e6f6b8u), 0))) return 1;
    W(0x9e6ddc8u) = 44;                              /* DIDEVCAPS */
    if (!OK(CO(0x46526d, W(PADS + 4 * W(0x9e6f6b8u)), 0xc, 0x9e6ddc8u))) {
        dropped(0x465288, PADS + 4 * W(0x9e6f6b8u));
        return 1;
    }
    return ++PAD_COUNT < 4;
}
/* FUN_004652c0 */
uint32_t pad_axis_found(uint32_t what)
{
    const uint32_t range[6] = { 24, 16, W(what + 24), 2, (uint32_t)-1000, 1000 };         /* DIPROPRANGE, by the object's id */
    return OK(CO(0x46531b, W(PADS + 4 * W(0x9e6f6bcu)), 0x18, 4, P(range)));
}
/* FUN_00464fd0 */
uint32_t input_make(void)
{
    uint32_t prop[5] = { 20, 16, 0, 0, 100 };        /* DIPROPDWORD */
    if (!OK(gc5(0x464fec, 0x47fb60u, W(0x9e6e008u), 0x800, 0x4d5cb4u, 0x9e6f6a0u, 0))) return 0;
    if (!OK(CO(0x46500f, DINPUT, 0xc, 0x4d5c14u, 0x9e6f6a4u, 0))) return 0;
    if (OK(CO(0x46502a, KEYS, 0x2c, 0x4d61bcu)) && OK(CO(0x465042, KEYS, 0x34, WND, 6)) && OK(CO(0x465078, KEYS, 0x18, 1, P(prop))))
        CO1(0x465087, KEYS, 0x1c);
    uint32_t r = CO(0x46509e, DINPUT, 0x10, 4, 0x465220u, 0, 1);
    for (int32_t i = 0; i != PAD_COUNT; i++) {
        const uint32_t at = PADS + 4 * (uint32_t)i;
        W(0x9e6f6bcu) = (uint32_t)i;
        if (!OK(r) || W(at) == 0) continue;          /* once one fails, so do the rest */
        if (!OK(r = CO(0x4650d8, W(at), 0x2c, 0x4d5fb4u)) || !OK(r = CO(0x4650f3, W(at), 0x34, WND, 6)) || !OK(r = CO(0x465109, W(at), 0x10, 0x4652c0u, 0, 3))) continue;
        prop[0] = 20; prop[1] = 16; prop[2] = 0; prop[3] = 0; prop[4] = 0;
        if (!OK(r = CO(0x46513a, W(at), 0x18, 2, P(prop)))) continue;
        prop[4] = 100;
        if (OK(r = CO(0x465157, W(at), 0x18, 1, P(prop)))) CO1(0x465165, W(at), 0x1c);
    }
    return 1;
}
/* FUN_00465190 */
uint32_t input_drop(void)
{
    if (KEYS != 0) { CO1(0x46519c, KEYS, 0x20); dropped(0x4651ab, 0x9e6f6a4u); }
    for (int32_t i = 0; i != PAD_COUNT; i++) {
        const uint32_t at = PADS + 4 * (uint32_t)i;
        if (W(at) != 0) CO1(0x4651d3, W(at), 0x20);
        dropped(0x4651df, at);
    }
    dropped(0x465203, 0x9e6f6a0u);
    return 1;
}
/* FUN_00465330 */
uint32_t all_drop(void)
{
    gc0(0x465330, 0x4616f0u);
    gc0(0x465335, 0x45f940u);
    dropped(0x465346, 0x9e6f69cu);
    dropped(0x46535f, 0x9e6f698u);
    gc0(0x46536c, 0x465190u);
    gc0(0x465371, 0x47c390u);
    gc0(0x465376, 0x47c460u);
    return 1;
}
/* FUN_00465390 */
void restart(void)
{
    I(0x9b27284u) = 0; I(0x9b2728cu) = 0;
    gc0(0x46539c, 0x4616f0u);
    gc0(0x4653a1, 0x4584f0u);
    gc0(0x4653a6, 0x47c4f0u);
    gc0(0x4653ab, 0x479030u);
    gc0(0x4653b0, 0x405e60u);
    gc0(0x4653b5, 0x45f650u);
    gc0(0x4653ba, 0x45f950u);                        /* a tail jump */
}

/* FUN_004662a0 */
uint32_t win_main(uint32_t inst, uint32_t prev, uint32_t cmd, uint32_t show)
{
    char ext[256], name[256], dir[256], drive[4];
    uint32_t timer[2], msg[7] = { 0 };
    uint16_t cw;
    (void)prev; (void)cmd;
    SYS(0x4662b2, 0x4d124cu, P(timer), 8);
    SYS(0x4662c2, 0x4d1248u, timer[0]);
    W(0x9e6e008u) = inst;
    gc0(0x4662cd, 0x457c40u);
    gc1(0x4662db, 0x45d530u, gc1(0x4662d5, 0x4c2dedu, 0));                                /* time() */
    SYS(0x4662e5, 0x4d1248u, 10);
    gc5(0x466306, 0x4c2ba4u, W(0x9e9fee8u), P(drive), P(dir), P(name), P(ext));           /* _splitpath of the exe's */
    SYS(0x466320, 0x4d1234u, INI, 0x52c130u, P(drive), P(dir));                           /* "%s%s/chante.ini" */
    gc0(0x466326, 0x4643f0u);
    if ((uint8_t)gc2(0x466330, 0x464a40u, inst, show) == 0) return 0;
    if (gc0(0x466347, 0x464c90u) == 0) SYS(0x466362, 0x4d1238u, WND, 0x52c0b8u, 0x4df020u, 0);
    else {
        __asm__ volatile("fnstcw %0" : "=m"(cw));    /* the device left the x87 at 24 bits: 53 from here on */
        cw = (uint16_t)((cw & 0xfcffu) | 0x200u);
        __asm__ volatile("fldcw %0" : : "m"(cw));
        gc0(0x46639b, 0x457d00u);
        gc0(0x4663a0, 0x464fd0u);
        gc0(0x4663a5, 0x466470u);
        gc2(0x4663b7, 0x431280u, D3D, DEVICE);
        gc0(0x4663bf, 0x42fd70u);
        if (I(0x9e6f6e0u) != 0) gc0(0x4663cc, 0x466670u);
        gc0(0x4663d1, 0x466590u);
        gc0(0x4663d6, 0x4619a0u);
        gc0(0x4663db, 0x47b2d0u);
        gc0(0x4663e0, 0x45f650u);
        I(0x9b272dcu) = 0;
        gc0(0x4663eb, 0x4648b0u);
        I(0x9b27284u) = 0;
        gc0(0x4663f6, 0x45f950u);
        gc0(0x4663fb, 0x47c4f0u);
        for (;;) {
            if (SYS(0x46641e, 0x4d11c8u, P(msg), 0, 0, 0, 0) != 0) {                      /* PeekMessage, then Get, Translate, Dispatch */
                if (SYS(0x46642e, 0x4d11ccu, P(msg), 0, 0, 0) == 0) break;
                SYS(0x46643c, 0x4d11d0u, P(msg));
                SYS(0x466442, 0x4d11d4u, P(msg));
            } else if (I(0x9e6f680u) != 0) gc0(0x466453, 0x4661a0u);                      /* a frame, if it is time */
            else SYS0(0x46645a, 0x4d11d8u);
        }
    }
    gc0(0x466368, 0x464730u);
    gc0(0x46636d, 0x4303e0u);
    gc0(0x466372, 0x465330u);
    return msg[2];
}
