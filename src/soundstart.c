/* soundstart.c — src/soundstart.h. The system calls go through retail call gates (src/window.c says why). */
#include "soundstart.h"
#include "gate.h"
#include <string.h>

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define ARGS(...) (int)(sizeof((uint32_t[]){ __VA_ARGS__ }) / 4), (const uint32_t[]){ __VA_ARGS__ }
#define SYS(site, slot, ...) gcn(site, W(slot), ARGS(__VA_ARGS__))
#define VT(o, off) W(W(o) + (off))
#define CO(site, o, off, ...) gcn(site, VT(o, off), ARGS(o, __VA_ARGS__))
#define CO1(site, o, off) gc1(site, VT(o, off), o)
#define OK(r) ((int32_t)(r) >= 0)
#define ALL 0xffffffffu
#define PERFORMANCE W(0x9e9f1acu)                    /* IDirectMusicPerformance8 */
#define LOADER W(0x9e9f1b0u)
#define MUSIC 0x9e9f018u                             /* 27 segments, their states 0x9e9eb28 */
#define SOUNDS 0x9e9eb94u                            /* 289 segments, their states 0x9e9e6a4 */
#define IID_SEGMENT 0x4d5b94u

/* FUN_0047b2d0 */
uint32_t sound_make(void)
{
    uint16_t dir_w[260], name_w[424];
    char dir[260];
    memset((void *)(uintptr_t)0x9e9f084u, 0, 289);
    if (!OK(SYS(0x47b2eb, 0x4d126cu, 0))) return 0;                              /* CoInitialize */
    if (!OK(SYS(0x47b312, 0x4d1270u, 0x4d5c04u, 0, 3, 0x4d5ba4u, 0x9e9f1acu))) return 0;
    if (!OK(CO(0x47b337, PERFORMANCE, 0xb0, 0, 0, W(0x9e6f65cu), 8, 64, 63, 0))) return 0;                /* InitAudio: 64 channels */
    CO(0x47b35c, PERFORMANCE, 0xc4, 8, 64, 1, 0x9e9f1b4u);                       /* an audio path each for music, sounds, voices */
    CO(0x47b374, PERFORMANCE, 0xc4, 8, 64, 1, 0x9e9f1b8u);
    if (!OK(CO(0x47b38c, PERFORMANCE, 0xc4, 8, 64, 1, 0x9e9f1bcu))) return 0;
    if (!OK(SYS(0x47b3ad, 0x4d1270u, 0x4d5be4u, 0, 3, 0x4d5bb4u, 0x9e9f1b0u))) return 0;
    const uint32_t n = SYS(0x47b3c4, 0x4d10ecu, 260, P(dir));
    if (n == 0 || n > 260) return 0;
    SYS(0x47b3fe, 0x4d10a4u, 0, 0, P(dir), ALL, P(dir_w), 260);
    if (!OK(CO(0x47b417, LOADER, 0x14, 0x4d5bd4u, P(dir_w), 0))) return 0;       /* SetSearchDirectory */
    for (uint32_t i = 0; i != 27; i++) {
        const uint32_t at = MUSIC + 4 * i;
        if (I(0x9b27258u) == 0) SYS(0x47b444, 0x4d10a4u, 0, 0, W(0x5316c8u + 4 * i), ALL, P(name_w), 260);
        if (!OK(CO(0x47b464, LOADER, 0x38, 0x4d5bf4u, IID_SEGMENT, P(name_w), at))) continue;
        if (I(0x9b27258u) == 1 && !OK(CO(0x47b485, W(at), 0x4c, 0x4d5bc4u, ALL, 0, 0, 0))) continue;
        if (!OK(i == 21 || i == 4 ? CO(0x47b4a9, W(at), 0x18, 0) : CO(0x47b49d, W(at), 0x18, ALL))) continue;    /* repeats: never, or for ever */
        CO(0x47b4bb, W(at), 0x74, PERFORMANCE);      /* Download */
    }
    for (uint32_t i = 0; i != 289; i++) {
        const uint32_t at = SOUNDS + 4 * i, res = SYS(0x47b4e2, 0x4d10f0u, 0, *(uint16_t *)(uintptr_t)(0x530da8u + 8 * i), 0x5318f4u);    /* "WAVE" */
        if (res == 0) continue;
        const uint32_t h = SYS(0x47b4f5, 0x4d10f4u, 0, res);
        uint32_t d[212] = { 848, 0x402 };            /* DMUS_OBJECTDESC: a segment in memory */
        memcpy(d + 6, (const void *)(uintptr_t)0x4d5bf4u, 16);
        d[210] = SYS(0x47b541, 0x4d10f8u, h);
        d[208] = SYS(0x47b551, 0x4d10fcu, 0, res);
        if (OK(CO(0x47b57c, LOADER, 0xc, P(d), IID_SEGMENT, at))) CO(0x47b58f, W(at), 0x74, PERFORMANCE);
    }
    I(0x9e9f1a8u) = 1;
    return 1;
}

static void dropped(uint32_t site, uint32_t at) { if (W(at) != 0) { CO1(site, W(at), 8); W(at) = 0; } }
/* FUN_0047c390 */
uint32_t sound_unload(void)
{
    uint32_t r = 0;
    if (PERFORMANCE != 0) r = CO(0x47c3a7, PERFORMANCE, 0x14, 0, 0, 0, 0);       /* Stop */
    for (uint32_t i = 0; i != 27; i++) {
        if (W(MUSIC + 4 * i) != 0) r = CO(0x47c3c2, W(MUSIC + 4 * i), 0x78, PERFORMANCE);                /* Unload */
        dropped(0x47c3d4, 0x9e9eb28u + 4 * i);
        dropped(0x47c3ea, MUSIC + 4 * i);
    }
    for (uint32_t i = 0; i != 289; i++) {
        if (W(SOUNDS + 4 * i) != 0) r = CO(0x47c411, W(SOUNDS + 4 * i), 0x78, PERFORMANCE);
        if (i > 1) dropped(0x47c428, 0x9e9e6a4u + 4 * i);
        dropped(0x47c43e, SOUNDS + 4 * i);
    }
    return OK(r);
}
/* FUN_0047c460 */
uint32_t sound_drop(void)
{
    dropped(0x47c46f, 0x9e9f1b0u);
    dropped(0x47c484, 0x9e9f1b4u); dropped(0x47c499, 0x9e9f1b8u); dropped(0x47c4ae, 0x9e9f1bcu);
    if (PERFORMANCE != 0) { CO1(0x47c4c3, PERFORMANCE, 0x98); dropped(0x47c4d5, 0x9e9f1acu); }           /* CloseDown */
    gc0(0x47c4de, W(0x4d1268u));                     /* CoUninitialize */
    return 1;
}
