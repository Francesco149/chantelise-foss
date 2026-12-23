/* boot.c — src/boot.h */
#include "boot.h"
#include "gate.h"
#include "rng.h"
#include "sysapi.h"
#include <string.h>

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define S(a) ((const char *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define INI S(0x9e567f8u)                            /* the path WinMain made of the exe's */
#define SETUP S(0x52bd60u)

/* FUN_0045d530 */
void rng_seed(uint32_t seed) { gc1(0x45d535, 0x4c28f6u, seed); }

/* FUN_00457d00 */
uint32_t dbg_text_clear(void) { memset((void *)(uintptr_t)0x9dbf1b0u, 0, 0x12c0); return 0; }

/* FUN_004584f0 */
void title_bits_reset(void)
{
    I(0x9b27430u) = 0; I(0x9b27434u) = 0;
    for (uint32_t i = 0; i != 100; i++) {
        const uint32_t at = 0x9dbed00u + 12 * i, turn = 0x9dbe840u + 12 * i;
        F(at) = (float)((rand01() - 0.5f) * 20.0f);
        F(at + 4) = (float)((rand01() - 0.5f) * 20.0f);
        F(at + 8) = (float)((rand01() + 2.5f) * -10.0f);
        F(turn) = (float)((rand01() - 0.5f) * 0.31415927410125732f);
        F(turn + 4) = (float)((rand01() - 0.5f) * 0.31415927410125732f);
        F(turn + 8) = (float)((rand01() - 0.5f) * 0.31415927410125732f);
        I(0x9dc0df0u + 4 * i) = 1;
        for (uint32_t k = 0; k != 12; k += 4) F(turn + k) = F(turn + k) * 0.5f;
        for (uint32_t k = 0; k != 12; k += 4) F(at + k) = F(at + k) * 0.5f;
    }
}

/* FUN_004058b0 */
void quads_reset(void)
{
    for (uint32_t v = 0x539d90u; v != 0x57c990u; v += 32) { I(v) = 0; F(v + 4) = 1.0f; I(v + 12) = 0; }
}

/* FUN_00457c40 */
void world_reset(void)
{
    const float to[3] = { 0, 0, 0 }, up[3] = { 0, 1.0f, 0 };
    I(0x9b27288u) = 0; I(0x9b27284u) = 1; I(0x9b273acu) = 0;
    F(0x9b27694u) = 10.0f; F(0x9b27698u) = 61.0f; F(0x9b2769cu) = -203.0f;
    quads_reset();
    title_bits_reset();
    gc4(0x457cb4, 0x4815ebu, 0x9dbe770u, 0x9dbe7b0u, P(to), P(up));
    gc5(0x457cd2, 0x481733u, 0x9dc0f88u, 0x3f490fdbu, 0x3faaaaabu, 0x41200000u, 0x44fa0000u);   /* pi / 4, 4 : 3, from 10 to 2000 */
    gc3(0x457ce6, 0x4806e0u, 0x9dbe770u, 0x9dbe770u, 0x9dc0f88u);
    I(0x9b2743cu) = 0; I(0x9b27440u) = 0;
}

static int32_t setting(uint32_t section, uint32_t key, int32_t other) { return g_sys.GetPrivateProfileIntA(S(section), S(key), other, INI); }
/* FUN_004643f0 */
void settings_load(void)
{
    static const struct { uint32_t key, to; int32_t other; } k_setup[] = {
        { 0x52bd68u, 0x9b2724cu, 1 }, { 0x52bd5cu, 0x9b27624u, 0 }, { 0x52bd54u, 0x9b27628u, 1 }, { 0x52bd4cu, 0x9b2725cu, 0 },   /* winmode fps dispfps texmode */
        { 0x52bd44u, 0x9b27264u, 0 }, { 0x52bd38u, 0x9b27268u, 0 }, { 0x52bd2cu, 0x9b27260u, 0 }, { 0x52bd20u, 0x9b277bcu, 0 },   /* mapmode demomode usemipmap easydisp */
        { 0x52bd18u, 0x9b27690u, 0 }, { 0x52bd0cu, 0x9b277ccu, 0 }, { 0x52bd04u, 0x9b277b8u, 0 }, { 0x52bcfcu, 0x9b277b4u, 0 },   /* usefog texlevel sfnouse pfnouse */
        { 0x52bcf0u, 0x9b277c0u, 0 }, { 0x52bce4u, 0x9b277c8u, 0 } };                                                              /* bgnodisp demoskip */
    static const int32_t k_screen[4][2] = { { 640, 480 }, { 800, 600 }, { 1024, 768 }, { 1280, 960 } };
    char key[256];
    for (int32_t p = 0; p != 4; p++)                 /* option: pad00 .. pad310, from the table at 0x52a554 */
        for (int32_t b = 0; b != 11; b++) {
            char *to = key;
            memcpy(to, "pad", 3); to += 3;
            *to++ = (char)('0' + p);
            if (b == 10) *to++ = '1';
            *to++ = (char)('0' + b % 10);
            *to = 0;
            *(uint16_t *)(uintptr_t)(0x9b27630u + 22 * (uint32_t)p + 2 * (uint32_t)b) =
                (uint16_t)g_sys.GetPrivateProfileIntA(S(0x52bd80u), key, *(int8_t *)(uintptr_t)(0x52a554u + 11 * (uint32_t)p + (uint32_t)b) + 1, INI);
        }
    I(0x9b2768cu) = setting(0x52bd70u, 0x52bd78u, 0);   /* debug: camfree */
    for (uint32_t i = 0; i != sizeof k_setup / sizeof k_setup[0]; i++) I(k_setup[i].to) = setting(0x52bd60u, k_setup[i].key, k_setup[i].other);
    const int32_t mode = setting(0x52bd60u, 0x52bcd8u, 0);                               /* fontmode1, fontmode2 */
    I(0x9b277b0u) = setting(0x52bd60u, 0x52bcccu, 0) | 2 * mode;
    I(0x9b277d0u) = setting(0x52bd60u, 0x52bcc0u, 0);                                    /* windowpos */
    I(0x9b277d4u) = setting(0x52bd60u, 0x52bcb8u, 0);                                    /* winx, winy */
    I(0x9b277d8u) = setting(0x52bd60u, 0x52bcb0u, 0);
    const int32_t size = setting(0x52bd60u, 0x52bca8u, 2), *wh = k_screen[size >= 0 && size <= 2 ? size : 3];   /* screen */
    I(0x52bda0u) = wh[0]; I(0x52bda4u) = wh[1];
    const int32_t se = setting(0x52bc9cu, 0x52bca4u, 9);                                 /* config: se, mu */
    const int32_t mu = setting(0x52bc9cu, 0x52bc98u, 9);
    I(0x9b277a8u) = se > 9 ? 9 : se < 0 ? 0 : se;
    I(0x9b277acu) = mu > 9 ? 9 : mu < 0 ? 0 : mu;
}

/* FUN_00466470 */
void glyphs_reset(void)
{
    I(0x9e0f18cu) = 42; I(0x9e0f190u) = 42;
    memset((void *)(uintptr_t)0x9e6d824u, 0, 800);
    int32_t n = 0;
    for (uint32_t r = 0x9e6e044u; r != 0x9e6f624u; r += 28, n++) { I(r + 8) = 0; I(r) = n; I(r + 12) = 0; }
}

static uint32_t big_endian(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
/* FUN_0042ff30: bmpdata.bin's index (32 a name, 24 long, its capitals small), else lnkdatas.bin's (140, 128 long) */
uint32_t storage_size(const char *name)
{
    const uint8_t *bmp = (const uint8_t *)(uintptr_t)W(0x9ab1ef8u), *lnk = (const uint8_t *)(uintptr_t)W(0x9ab1ef4u);
    if (bmp != 0)
        for (uint32_t i = 0; i != W(0x9ab1ee4u); i++) {
            const uint8_t *r = bmp + 4 + 32 * i;
            int32_t k = 0;
            for (; k != 24 && name[k] != 0; k++) {
                const int32_t c = name[k];
                if (c != r[k] && !(c >= 'A' && c <= 'Z' && c + 32 == r[k])) break;
            }
            if (k == 24 || name[k] == 0) return big_endian(r + 20);
        }
    if (lnk != 0)
        for (uint32_t i = 0; i != W(0x9aa2f70u); i++) {
            const uint8_t *r = lnk + 4 + 140 * i;
            int32_t k = 0;
            while (k != 128 && name[k] != 0 && name[k] == r[k]) k++;
            if (k == 128 || name[k] == 0) return big_endian(r + 128);
        }
    return 0;
}

/* a whole file into memory that stays. s = the sites: size, malloc, read */
static void kept(const uint32_t s[3], uint32_t stream, uint32_t to)
{
    const uint32_t n = gc1(s[0], 0x42fd40u, W(stream));
    W(to) = gc1(s[1], 0x4c22adu, n);
    if (W(to) == 0) g_sys.MessageBoxA(W(0x9e6f65cu), S(0x50fd38u), S(0x50fd50u), 0);     /* "Not enough memory." */
    gc4(s[2], 0x4c21c5u, W(to), 1, n, W(stream));
}
/* FUN_0042fd70 */
void storage_open(void)
{
    W(0x9ab1eecu) = gc2(0x42fd7c, 0x4c2341u, 0x50fd58u, 0x4deff8u);                      /* lnkdatas.bin */
    if (W(0x9ab1eecu) != 0) {
        kept((const uint32_t[]){ 0x42fd94, 0x42fd9c, 0x42fdd0 }, 0x9ab1eecu, 0x9ab1ef4u);
        W(0x9aa2f70u) = big_endian((const uint8_t *)(uintptr_t)W(0x9ab1ef4u));
    }
    W(0x9ab1ef0u) = gc2(0x42fe08, 0x4c2341u, 0x50fd2cu, 0x4deff8u);                      /* bmpdata.bin */
    if (W(0x9ab1ef0u) != 0) {
        kept((const uint32_t[]){ 0x42fe1a, 0x42fe22, 0x42fe57 }, 0x9ab1ef0u, 0x9ab1ef8u);
        W(0x9ab1ee4u) = big_endian((const uint8_t *)(uintptr_t)W(0x9ab1ef8u));
    }
    W(0x9ab1ee8u) = gc2(0x42fe8f, 0x4c2341u, 0x50fd14u, 0x4deff8u);                      /* bmp/chr/formdata.bin, formdata.bin */
    if (W(0x9ab1ee8u) == 0) W(0x9ab1ee8u) = gc2(0x42feaa, 0x4c2341u, 0x50fd04u, 0x4deff8u);
    if (W(0x9ab1ee8u) != 0) { kept((const uint32_t[]){ 0x42febc, 0x42fec4, 0x42fef9 }, 0x9ab1ee8u, 0x9ab1efcu); return; }
    W(0x9ab1efcu) = gc1(0x42ff0f, 0x4c22adu, gc1(0x42ff09, 0x42ff30u, 0x50fd14u));
    gc2(0x42ff1f, 0x430070u, 0x50fd14u, W(0x9ab1efcu));
}

/* FUN_00466590 */
void font_files_load(void)
{
    static const struct { uint32_t name, to, s[8]; } k_file[2] = {
        { 0x52c170u, 0x9e6d80cu, { 0x46659c, 0x4665ab, 0x4665b3, 0x4665c2, 0x4665c8, 0x4665d7, 0x4665e0, 0x4665f0 } },
        { 0x52c164u, 0x9e6d810u, { 0x466602, 0x466611, 0x466619, 0x466628, 0x46662e, 0x46663e, 0x466647, 0x466657 } } };
    for (uint32_t i = 0; i != 2; i++) {
        const uint32_t *s = k_file[i].s, f = gc2(s[0], 0x4c2341u, k_file[i].name, 0x4deff8u);
        if (f != 0) {
            const uint32_t n = gc1(s[1], 0x42fd40u, f);
            W(k_file[i].to) = gc1(s[2], 0x4c22adu, n);
            gc4(s[3], 0x4c21c5u, W(k_file[i].to), 1, n, f);
            gc1(s[4], 0x4c216fu, f);
        } else {
            W(k_file[i].to) = gc1(s[6], 0x4c22adu, gc1(s[5], 0x42ff30u, k_file[i].name) + 10);
            gc2(s[7], 0x430070u, k_file[i].name, W(k_file[i].to));
        }
    }
}
