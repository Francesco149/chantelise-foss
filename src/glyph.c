/* glyph.c — src/glyph.h */
#include "glyph.h"
#include "com.h"
#include "gate.h"
#include "sysapi.h"
#include <string.h>

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define REC(i) (0x9e6e038u + 28 * (i))
#define TEX(i) (0x9e6d824u + 4 * (i))
#define NO_LOCK W(0x9e6f6e4u)                        /* a texture could not be made or locked once: through a TGA in memory from then on */
typedef uint32_t (COM_STDCALL *fn8)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);

static int32_t ftol(long double v) { return (int32_t)(int64_t)v; }
static int32_t padded(int32_t n) { return (-(n & 3) & 3) + n; }
/* 8 bits a pixel: the high half the colour, the low half the alpha; the advance grows to the last pixel with both */
static void pixel(uint32_t rec, uint8_t v, int32_t x, uint8_t *hi, uint8_t *lo)
{
    *hi = (uint8_t)(v >> 4 << 4); *lo = (uint8_t)((v & 15) << 4);
    if (*lo != 0 && *hi != 0 && I(rec + 4) < x + 1) I(rec + 4) = x + 1;
}

/* FUN_00467330 */
uint32_t glyph_tga(uint32_t rec, int32_t h, int32_t ascent, int32_t row, int32_t rows, int32_t top, int32_t w, uint32_t bits, uint32_t i)
{
    static const uint8_t head[18] = { 0, 0, 2 };
    NO_LOCK = 1;
    const int32_t stride = padded(row), pw = w + (4 - w % 4) % 4, size = 4 * h * pw + 44;
    const uint32_t t = gc1(0x4673a0, 0x4c22adu, (uint32_t)size);
    memset((void *)(uintptr_t)t, 0, (uint32_t)size);
    memcpy((void *)(uintptr_t)t, head, 12);
    B(t + 12) = (uint8_t)pw; B(t + 13) = (uint8_t)(pw >> 8); B(t + 14) = (uint8_t)h; B(t + 15) = (uint8_t)(h >> 8); B(t + 16) = 32; B(t + 17) = 8;
    for (uint32_t k = 0; k != 26; k++) B(t + 18 + (uint32_t)(4 * h * pw) + k) = B(0x52c050u + k);   /* the TGA 2.0 footer */
    for (int32_t r = 0; r < rows; r++) {             /* bottom up */
        const uint32_t to = t + 18 + (uint32_t)(4 * pw * (h - (ascent - top) - (r + 1)));
        for (int32_t x = 0; x < stride; x++) {
            uint8_t hi, lo;
            pixel(rec, B(bits + (uint32_t)(stride * r + x)), x, &hi, &lo);
            const uint32_t p = to + 4 * (uint32_t)x;
            B(p) = hi; B(p + 1) = hi; B(p + 2) = hi; B(p + 3) = lo;
        }
    }
    I(rec)++;
    const uint32_t a[15] = { W(0x9e6f69cu), t, (uint32_t)size, (uint32_t)w, (uint32_t)h, 1, 0, 0, 1, ~0u, ~0u, 0xff00, 0, 0, TEX(i) };
    gcn(0x467536, 0x49459bu, 15, a);                 /* D3DXCreateTextureFromFileInMemoryEx */
    gc1(0x46753c, 0x4c2140u, t);
    return rec;
}

/* FUN_00466ee0 */
uint32_t glyph_get(uint32_t letter)
{
    int tilde = 0;
    if (B(letter) == '~') { B(letter) = 0x81; B(letter + 1) = 0x60; tilde = 1; }   /* in the caller's string: the wide one, narrowed below */
    for (uint32_t i = 0; i != 200; i++) {
        const uint32_t r = REC(i);
        if (W(r + 0x14) == 1 && B(r + 0x10) == B(letter) && ((int8_t)B(letter) >= 0 || B(r + 0x11) == B(letter + 1))) return r;
    }
    uint32_t i = 0;
    while (i != 200 && W(REC(i) + 0x14) != 0) i++;
    if (i == 200) {                                  /* none free: the first one unused for 4 ticks */
        for (i = 0; i != 200 && I(REC(i) + 0x18) < 4; i++) { }
        if (i != 200 && W(TEX(i)) != 0) { com_release((void *)(uintptr_t)W(TEX(i))); W(TEX(i)) = 0; }
        if (i == 200) {
            g_sys.MessageBoxA(0, (const char *)(uintptr_t)0x4defe8u, (const char *)(uintptr_t)0x52c198u, 0);   /* "a", "error1" */
            return 0;
        }
    }
    const uint32_t rec = REC(i);
    const int wide = (int8_t)B(letter) < 0;
    const uint8_t c0 = B(letter), c1 = wide ? B(letter + 1) : 0;
    W(rec + 0x14) = 1; B(rec + 0x10) = c0; B(rec + 0x11) = c1;
    const int32_t code = c0 << 8 | c1;
    char b[256];
    const uint32_t s[5] = { P(b), 0x52c188u, (uint32_t)(int8_t)c0, (uint32_t)(int8_t)c1, (uint32_t)code };
    gcn(0x46703d, 0x4c238fu, 5, s);                  /* "%02x, %02x %04x": nobody reads it */
    uint32_t n;
    if (code >= 0x883f) {
        if (W(0x52be00u) == 0) return 0;
        n = (uint32_t)code - 0x861f;
    } else if (!wide) n = c0;
    else {
        uint32_t k = 0;
        while (B(0x52be0cu + 2 * k) != 0 && (B(0x52be0cu + 2 * k) != c0 || B(0x52be0cu + 2 * k + 1) != c1)) k++;
        if (B(0x52be0cu + 2 * k) == 0) return 0;
        n = k + 256;
    }
    const uint32_t g = W(0x9e6d810u) + 40 * n, bits = W(0x9e6d80cu) + W(g);
    const int32_t w = *(const int16_t *)(uintptr_t)(g + 8), h = I(g + 12), ascent = I(g + 20), top = I(g + 24), row = I(g + 28), rows = I(g + 32);
    I(rec) = ftol((long double)w * 0.85714287f);
    W(rec + 4) = c0 == ' ' ? 24 : 0;
    struct { int32_t pitch; uint32_t at; } lock;
    int ok = 0;
    if (NO_LOCK == 0) {
        void *d = DEV;
        if ((int32_t)COM_FN(fn8, d, 0x50)(d, (uint32_t)w, (uint32_t)h, 1, 0, 21, 1, TEX(i)) >= 0) {   /* CreateTexture: A8R8G8B8, managed */
            void *t = (void *)(uintptr_t)W(TEX(i));
            ok = (int32_t)COM_FN(com_fn5, t, 0x40)(t, 0, P(&lock), 0, 0x2000) >= 0;   /* LockRect: D3DLOCK_NOOVERWRITE's bit (lead) */
        }
        if (!ok) W(TEX(i)) = 0;
    }
    if (!ok) {                                       /* retail hands over its whole locals; these are the ones read */
        const uint32_t a[22] = { [0] = rec, [1] = (uint32_t)h, [2] = (uint32_t)ascent, [15] = (uint32_t)row, [16] = (uint32_t)rows, [17] = W(g + 16),
                                 [18] = (uint32_t)top, [19] = (uint32_t)w, [20] = bits, [21] = i };
        return gcn(0x4671c0, 0x467330u, 22, a);
    }
    const int32_t stride = padded(row);
    memset((void *)(uintptr_t)lock.at, 0, (uint32_t)(lock.pitch * h));
    for (int32_t r = 0; r < rows; r++)
        for (int32_t x = 0; x < stride; x++) {
            uint8_t hi, lo;
            pixel(rec, B(bits + (uint32_t)(stride * r + x)), x, &hi, &lo);
            W(lock.at + (uint32_t)(lock.pitch * (ascent - top + r)) + 4 * (uint32_t)x) = (uint32_t)lo << 24 | (uint32_t)hi << 16 | (uint32_t)hi << 8 | hi;
        }
    void *t = (void *)(uintptr_t)W(TEX(i));
    COM_FN(com_fn2, t, 0x44)(t, 0);                  /* UnlockRect */
    if (B(letter) == 0x81 && B(letter + 1) == 0x40) W(rec + 4) = 32;
    if ((int8_t)B(letter) < 0 && I(rec + 4) > 24) I(rec + 4) -= 4;
    if (tilde) { I(rec) -= 16; I(rec + 4) -= 12; }
    return rec;
}
