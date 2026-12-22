/* d3dx_codec.c — src/d3dx_codec.h */
#include "d3dx_codec.h"
#include "gate.h"
#include <string.h>

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((uint8_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define NEW(site, n) gc1(site, 0x4c2132u, n)                 /* operator new, delete */
#define DELETE(site, p) gc1(site, 0x4c20ecu, p)
#define SLOT(self, off) W((self)->vtable + (off))

#define BYTE_TO_UNIT 0.00392156886f                          /* 1 / 255, as a float */

/* ---- life ---- */
/* FUN_0049f40b: the row to convert in goes; the vtable is the base's again before that */
void dx_codec_dtor(dx_codec *self)
{
    const uint32_t row = self->other_row;
    self->vtable = VT_CODEC;
    DELETE(0x49f417, row);
}
/* FUN_004a3b10: the destructor of the two made here adds nothing: a jmp to the base's */
void dx_codec_dtor_thunk(dx_codec *self)
{
    gct0(0x4a3b10, 0x49f40bu, P(self));
}
/* FUN_004a3e9e: slot 0 */
dx_codec *dx_codec_delete(dx_codec *self, uint32_t flag)
{
    gct0(0x4a3ea1, 0x4a3b10u, P(self));
    if ((flag & 1) != 0) DELETE(0x4a3eae, P(self));
    return self;
}
/* FUN_0049fbb2: the x87 rounds toward zero from here on. Kept is a whole dword: the control word below and, above it, the upper half of
 * whatever ECX held (retail stores a slot it pushed ECX into): the encoders, its only callers, have the dither table there */
void dx_x87_truncate(uint32_t ecx)
{
    uint16_t cw;
    __asm__ volatile("fnstcw %0" : "=m"(cw));
    const uint16_t truncating = cw | 0x0c00;
    __asm__ volatile("fldcw %0" : : "m"(truncating));
    W(DX_FPU_CONTROL) = (ecx & 0xffff0000u) | cw;
}
/* FUN_0049fbd5: the base. A palette is written for the palettised formats only, the key's floats only with a key: the rest of the object
 * stays as new left it. With whole bytes a pixel, pixels moves to the box's corner and the box to the origin */
dx_codec *dx_codec_ctor(dx_codec *self, const dx_side *side, uint32_t bits, uint32_t kind)
{
    self->vtable = VT_CODEC;
    gc4(0x49fbf6, 0x483be3u, P(self->palette), sizeof self->palette[0], 256, 0x483c8eu);
    self->pixels = side->pixels;
    self->format = side->format;
    self->pitch = side->pitch;
    self->slice_pitch = side->slice_pitch;
    self->box = side->box;
    self->dither = side->dither != 0 ? DX_DITHER_ORDERED : DX_DITHER_FLAT;
    self->pixel_bytes = bits >> 3;
    self->other_kind = 0;
    self->other_row = 0;
    self->packed = bits != 0;
    self->kind = kind;
    self->key = side->key;
    if (self->key != 0) {
        const uint32_t c = side->key;                        /* A8R8G8B8 */
        float rgba[4];
        rgba[0] = (float)((long double)(int32_t)(c >> 16 & 0xff) * BYTE_TO_UNIT);
        rgba[1] = (float)((long double)(int32_t)(c >> 8 & 0xff) * BYTE_TO_UNIT);
        rgba[2] = (float)((long double)(int32_t)(c & 0xff) * BYTE_TO_UNIT);
        rgba[3] = (float)((long double)(int32_t)(c >> 24) * BYTE_TO_UNIT);
        memcpy(self->key_colour, rgba, sizeof rgba);
    }
    if (self->format == DX_FMT_P8 || self->format == DX_FMT_A8P8) {
        self->palettised = 1;
        if (side->palette != 0) {
            for (uint32_t i = 0; i < 256; i++)
                for (uint32_t c = 0; c < 4; c++) self->palette[i][c] = (float)((long double)(int32_t)AT(side->palette)[4 * i + c] * BYTE_TO_UNIT);
        } else {
            for (uint32_t i = 0; i < 256; i++)
                for (uint32_t c = 0; c < 4; c++) self->palette[i][c] = 1;
        }
    } else
        self->palettised = 0;
    const uint32_t left = self->box.left;
    self->height = self->box.bottom - self->box.top;
    self->depth = self->box.back - self->box.front;
    self->width = self->box.right - left;
    self->row_bytes = self->pixel_bytes * self->width;
    if (self->packed != 0) {
        self->pixels += self->pixel_bytes * left + self->pitch * self->box.top + self->slice_pitch * self->box.front;
        self->box.right = self->width;
        self->box.bottom = self->height;
        self->box.left = 0;
        self->box.top = 0;
        self->box.front = 0;
        self->box.back = self->depth;
    }
    return self;
}
/* FUN_004a2f04: 24 bits a pixel, kind 1 (RGB) */
dx_codec *dx_r8g8b8_ctor(dx_codec *self, const dx_side *side)
{
    gct3(0x4a2f0f, 0x49fbd5u, P(self), P(side), 24, 1);
    self->vtable = VT_CODEC_R8G8B8;
    return self;
}
/* FUN_004a3018: 32 bits, the same kind */
dx_codec *dx_a8r8g8b8_ctor(dx_codec *self, const dx_side *side)
{
    gct3(0x4a3023, 0x49fbd5u, P(self), P(side), 32, 1);
    self->vtable = VT_CODEC_A8R8G8B8;
    return self;
}

/* ---- the other side ---- */
/* FUN_0049fe3d: when the two sides' colours are of different kinds, a row of float[4] to convert in */
uint32_t dx_codec_conversion(dx_codec *self, const dx_codec *other)
{
    if (self->kind == other->kind) return 0;
    const uint32_t width = self->width;
    const uint32_t row = NEW(0x49fe64, width << 4);
    if (row != 0) gc4(0x49fe81, 0x483be3u, row, 16, width, 0x483c8eu);
    self->other_row = row;
    if (row == 0) return DX_E_OUTOFMEMORY;
    self->other_kind = other->kind;
    return 0;
}

/* ---- the colour key ---- */
/* FUN_0049feb8: slot 3. The key goes through the format and back, as a row of one pixel without dithering, so that it compares equal to
 * what decode reads. A codec of another kind than RGB converts it first, in place */
void dx_codec_quantise_key(dx_codec *self)
{
    const uint32_t width = self->width, row_bytes = self->row_bytes, pixels = self->pixels, dither = self->dither, key = self->key;
    const int converts = self->kind != 1;
    self->row_bytes = self->pixel_bytes;
    self->width = 1;
    self->pixels = P(g_gate.buf(0x49feb8u));                 /* one pixel, on the stack */
    self->dither = DX_DITHER_FLAT;
    self->key = 0;
    if (converts) {
        const uint32_t kind = self->other_kind, row = self->other_row;
        self->other_kind = 1;
        self->other_row = P(self->key_colour);
        gct1(0x49ff33, 0x49f421u, P(self), P(self->key_colour));
        self->other_kind = kind;
        self->other_row = row;
    }
    gct3(0x49ff4e, SLOT(self, CODEC_ENCODE), P(self), 0, 0, P(self->key_colour));
    gct3(0x49ff58, SLOT(self, CODEC_DECODE), P(self), 0, 0, P(self->key_colour));
    self->width = width;
    self->row_bytes = row_bytes;
    self->pixels = pixels;
    self->dither = dither;
    self->key = key;
}
/* FUN_0049ff84: pixels of exactly the key's colour, all four channels as floats, become transparent black */
void dx_codec_apply_key(const dx_codec *self, float *row)
{
    const uint32_t start = P(row), end = start + (self->width << 4);
    if (start >= end) return;
    float *p = row;
    for (uint32_t n = ((end - start - 1) >> 4) + 1; n != 0; n--, p += 4)
        if (p[0] == self->key_colour[0] && p[1] == self->key_colour[1] && p[2] == self->key_colour[2] && p[3] == self->key_colour[3]) {
            p[3] = 0;
            p[2] = 0;
            p[1] = 0;
            p[0] = 0;
        }
}

/* ---- rows ---- */
/* One channel as retail computes it, under the control word dx_x87_truncate set: times 255, plus the dither value, rounded to float, and that to
 * an integer by fistp (a NaN or what does not fit: 0x80000000) */
static int32_t channel(const float *value, const float *dither)
{
    static const float scale = 255.0f;
    float sum;
    int32_t out;
    __asm__ volatile("flds %2\n\tfmuls %3\n\tfadds %4\n\tfstps %1\n\tflds %1\n\tfistpl %0"
                     : "=m"(out), "=m"(sum) : "m"(*value), "m"(scale), "m"(*dither));
    return out;
}
/* the dither value of a row's first pixel: float[4][8], by y & 3 and z & 3 */
static const float *dither_row(uint32_t table, uint32_t y, uint32_t z)
{
    return (const float *)AT(table) + 8 * (y & 3) + (z & 3);
}
static void restore_control_word(void)
{
    const uint32_t kept = W(DX_FPU_CONTROL);
    __asm__ volatile("fldcw %0" : : "m"(*(const uint16_t *)&kept));
}
/* FUN_0049fff4: slot 2 of R8G8B8. A channel keeps the low byte of its integer: nothing is clamped */
void dx_encode_r8g8b8(const dx_codec *self, uint32_t y, uint32_t z, const float *row)
{
    if (self->other_kind != 0) row = (const float *)AT(gct1(0x4a0009, 0x49f421u, P(self), P(row)));
    uint8_t *out = AT(self->pitch * y + self->slice_pitch * z + self->pixels);
    const uint32_t table = self->dither;
    const float *dither = dither_row(table, y, z);
    gct0(0x4a0042, 0x49fbb2u, table);
    for (uint32_t i = 0; i < self->width; i++, out += 3) {
        const float d = dither[i & 3];
        out[0] = (uint8_t)channel(&row[4 * i + 2], &d);
        out[1] = (uint8_t)channel(&row[4 * i + 1], &d);
        out[2] = (uint8_t)channel(&row[4 * i], &d);
    }
    restore_control_word();
}
/* FUN_004a00e0: slot 2 of A8R8G8B8. The four integers are shifted and or-ed whole: a channel outside 0 .. 1 spills into those above it */
void dx_encode_a8r8g8b8(const dx_codec *self, uint32_t y, uint32_t z, const float *row)
{
    if (self->other_kind != 0) row = (const float *)AT(gct1(0x4a00f5, 0x49f421u, P(self), P(row)));
    uint32_t *out = (uint32_t *)AT(self->pitch * y + self->slice_pitch * z + self->pixels);
    const uint32_t table = self->dither;
    const float *dither = dither_row(table, y, z);
    gct0(0x4a012e, 0x49fbb2u, table);
    for (uint32_t i = 0; i < self->width; i++, out++) {
        const float d = dither[i & 3];
        const uint32_t r = (uint32_t)channel(&row[4 * i], &d);
        const uint32_t g = (uint32_t)channel(&row[4 * i + 1], &d);
        const uint32_t b = (uint32_t)channel(&row[4 * i + 2], &d);
        const uint32_t a = (uint32_t)channel(&row[4 * i + 3], &d);
        *out = ((a << 8 | r) << 8 | g) << 8 | b;
    }
    restore_control_word();
}
static float unit(uint8_t byte)
{
    return (float)((long double)(int32_t)byte * BYTE_TO_UNIT);
}
/* FUN_004a1d83: slot 1 of R8G8B8. The row ends after row_bytes: one that is no multiple of 3 is read and written past. Alpha is 1 */
void dx_decode_r8g8b8(const dx_codec *self, uint32_t y, uint32_t z, float *row)
{
    uint32_t p = self->pitch * y + self->slice_pitch * z + self->pixels;
    const uint32_t end = p + self->row_bytes;
    float *out = row;
    if (p < end)
        do {
            out[0] = unit(AT(p)[2]);
            out[1] = unit(AT(p)[1]);
            out[2] = unit(AT(p)[0]);
            out[3] = 1;
            out += 4;
            p += 3;
        } while (p < end);
    if (self->key != 0) gct1(0x4a1e06, 0x49ff84u, P(self), P(out) - (self->width << 4));
}
/* FUN_004a1e0f: slot 1 of A8R8G8B8. The row ends after width pixels */
void dx_decode_a8r8g8b8(const dx_codec *self, uint32_t y, uint32_t z, float *row)
{
    uint32_t p = self->pitch * y + self->slice_pitch * z + self->pixels;
    const uint32_t end = p + self->width * 4;
    float *out = row;
    if (p < end)
        do {
            out[0] = unit(AT(p)[2]);
            out[1] = unit(AT(p)[1]);
            out[2] = unit(AT(p)[0]);
            out[3] = unit(AT(p)[3]);
            out += 4;
            p += 4;
        } while (p < end);
    if (self->key != 0) gct1(0x4a1eac, 0x49ff84u, P(self), P(out) - (self->width << 4));
}

/* ---- by format ---- */
/* new, the constructor when there is memory, and on to the key */
#define MAKE(new_site, ctor_site, ctor, size)                                  \
    {                                                                          \
        const uint32_t block = NEW(new_site, size);                            \
        if (block != 0) codec = gct1(ctor_site, ctor, block, P(side));         \
    }                                                                          \
    break
/* FUN_004a3fe8: the codec of a side's format, 0 for a format that has none (or without memory); a colour key is put through it at once */
dx_codec *dx_codec_create(const dx_side *side)
{
    uint32_t codec = 0;
    switch (side->format) {
    case 20:            MAKE(0x4a4036, 0x4a404e, 0x4a2f04u, sizeof(dx_codec));   /* R8G8B8 */
    case 21:            MAKE(0x4a405d, 0x4a4078, 0x4a3018u, sizeof(dx_codec));   /* A8R8G8B8 */
    case 22:            MAKE(0x4a4087, 0x4a40a2, 0x4a3034u, sizeof(dx_codec));   /* X8R8G8B8 */
    case 23:            MAKE(0x4a40b1, 0x4a40cc, 0x4a3050u, sizeof(dx_codec));   /* R5G6B5 */
    case 24:            MAKE(0x4a40db, 0x4a40f6, 0x4a3258u, sizeof(dx_codec));   /* X1R5G5B5 */
    case 25:            MAKE(0x4a4105, 0x4a4120, 0x4a3274u, sizeof(dx_codec));   /* A1R5G5B5 */
    case 26:            MAKE(0x4a412f, 0x4a414a, 0x4a3561u, sizeof(dx_codec));   /* A4R4G4B4 */
    case 27:            MAKE(0x4a4159, 0x4a4174, 0x4a357du, sizeof(dx_codec));   /* R3G3B2 */
    case 28:            MAKE(0x4a4183, 0x4a419e, 0x4a3599u, sizeof(dx_codec));   /* A8 */
    case 29:            MAKE(0x4a41ad, 0x4a41c8, 0x4a35b5u, sizeof(dx_codec));   /* A8R3G3B2 */
    case 30:            MAKE(0x4a41d7, 0x4a41f2, 0x4a35d1u, sizeof(dx_codec));   /* X4R4G4B4 */
    case 31:            MAKE(0x4a4201, 0x4a421c, 0x4a367au, sizeof(dx_codec));   /* A2B10G10R10 */
    case 34:            MAKE(0x4a422b, 0x4a4246, 0x4a3705u, sizeof(dx_codec));   /* G16R16 */
    case 40:            MAKE(0x4a4255, 0x4a4270, 0x4a3913u, sizeof(dx_codec));   /* A8P8 */
    case 41:            MAKE(0x4a4388, 0x4a43a3, 0x4a392fu, sizeof(dx_codec));   /* P8 */
    case 50:            MAKE(0x4a435e, 0x4a4379, 0x4a394bu, sizeof(dx_codec));   /* L8 */
    case 51:            MAKE(0x4a4334, 0x4a434f, 0x4a3967u, sizeof(dx_codec));   /* A8L8 */
    case 52:            MAKE(0x4a430a, 0x4a4325, 0x4a399fu, sizeof(dx_codec));   /* A4L4 */
    case 60:            MAKE(0x4a42e0, 0x4a42fb, 0x4a3abcu, sizeof(dx_codec));   /* V8U8 */
    case 61:            MAKE(0x4a42b6, 0x4a42d1, 0x4a3ad8u, sizeof(dx_codec));   /* L6V5U5 */
    case 62:            MAKE(0x4a43b2, 0x4a43cd, 0x4a3af4u, sizeof(dx_codec));   /* X8L8V8U8 */
    case 63:            MAKE(0x4a44a4, 0x4a44bf, 0x4a3b15u, sizeof(dx_codec));   /* Q8W8V8U8 */
    case 64:            MAKE(0x4a447a, 0x4a4495, 0x4a3b31u, sizeof(dx_codec));   /* V16U16 */
    case 65:            MAKE(0x4a4450, 0x4a446b, 0x4a3b4du, sizeof(dx_codec));   /* W11V11U10 */
    case 67:            MAKE(0x4a4426, 0x4a4441, 0x4a3b69u, sizeof(dx_codec));   /* A2W10V10U10 */
    case 70:            MAKE(0x4a43fc, 0x4a4417, 0x4a3b85u, sizeof(dx_codec));   /* D16_LOCKABLE */
    case 0x31545844u:   MAKE(0x4a44ce, 0x4a44e9, 0x4a3ed6u, DX_CODEC_DXT_SIZE);   /* "DXT1" */
    case 0x32545844u:   MAKE(0x4a45e2, 0x4a45fd, 0x4a3eeeu, DX_CODEC_DXT_SIZE);   /* "DXT2" */
    case 0x32595559u:   MAKE(0x4a45b8, 0x4a45d3, 0x4a3fd0u, DX_CODEC_YUV_SIZE);   /* "YUY2" */
    case 0x33545844u:   MAKE(0x4a458e, 0x4a45a9, 0x4a3f06u, DX_CODEC_DXT_SIZE);   /* "DXT3" */
    case 0x34545844u:   MAKE(0x4a4564, 0x4a457f, 0x4a3f1eu, DX_CODEC_DXT_SIZE);   /* "DXT4" */
    case 0x35545844u:   MAKE(0x4a453a, 0x4a4555, 0x4a3f36u, DX_CODEC_DXT_SIZE);   /* "DXT5" */
    case 0x36314c20u:   MAKE(0x4a460c, 0x4a4627, 0x4a3ba1u, sizeof(dx_codec));   /* " L16" */
    case 0x36314c41u:   MAKE(0x4a46c1, 0x4a46d8, 0x4a3e66u, sizeof(dx_codec));   /* "AL16" */
    case 0x36315220u:   MAKE(0x4a469e, 0x4a46b5, 0x4a3e82u, sizeof(dx_codec));   /* " R16" */
    case 0x36315241u:   MAKE(0x4a467b, 0x4a4692, 0x4a3ebau, sizeof(dx_codec));   /* "AR16" */
    case 0x59565955u:   MAKE(0x4a4658, 0x4a466f, 0x4a3fb8u, DX_CODEC_YUV_SIZE);   /* "UYVY" */
    }
    dx_codec *made = (dx_codec *)AT(codec);
    if (made != 0 && made->key != 0) gct0(0x4a46f5, SLOT(made, CODEC_QUANTISE_KEY), codec);
    return made;
}
