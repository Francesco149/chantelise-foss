/* hostbits.c — src/hostbits.h */
#include "hostbits.h"
#include "com.h"
#include "gate.h"
#include "x87.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define OBJ(a) ((void *)(uintptr_t)(a))
#define ARGS(...) (int)(sizeof((uint32_t[]){ __VA_ARGS__ }) / 4), (const uint32_t[]){ __VA_ARGS__ }
#define SYS(site, slot, ...) gcn(site, W(slot), ARGS(__VA_ARGS__))   /* through the exe's import table */
typedef uint32_t (COM_STDCALL *com_fn6)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);

#define SELECT 0x4d1038u
#define DELETE 0x4d103cu
#define HDC W(0x57c994u)
/* FUN_00405fc0 */
uint32_t text_drawn(uint32_t self, uint32_t text, uint32_t x, uint32_t y, uint32_t color, uint32_t width)
{
    uint32_t size[2] = { width, 60 };
    if (width == 0) {
        const uint32_t font = SYS(0x40600c, 0x4d1024u, W(0x4df2a8u), 0, 0, 0, W(0x4df2acu), 0, 0, 0, 0x80, 0, 0, 2, 0x41, W(0x4df288u + 4 * W(0x4df2a4u)));
        W(0x57c998u) = font;
        W(0x57c99cu) = SYS(0x406025, SELECT, HDC, font);
        uint32_t n = 0;
        while (B(text + n) != 0) n++;
        SYS(0x406045, 0x4d101cu, HDC, text, n, P(size));   /* GetTextExtentPoint32A */
        SYS(0x406059, SELECT, HDC, W(0x57c99cu));
        SYS(0x406061, DELETE, W(0x57c998u));
    }
    const uint32_t rect[4] = { x, y, size[0] + x, size[1] + y };
    if (W(0x57c990u) == 0) { void *f = OBJ(W(self + 4)); COM_FN(com_fn6, f, 0x18)(f, text, ~0u, P(rect), 0x40, color); }   /* ID3DXFont::DrawText */
    return size[0];
}

/* ---- DirectShow: the graph, its control, window, event and audio ---- */
#define GRAPH 0x57cf20u
#define CONTROL 0x57cf24u
#define WINDOW 0x57cf28u
#define AREA 0x57ce10u
static int32_t give(uint32_t iid, uint32_t to) { void *g = OBJ(W(GRAPH)); return (int32_t)COM_FN(com_fn3, g, 0)(g, iid, to); }
typedef struct sites { uint32_t create, folder, join, wide, hwnd, hwnd2, area, fail; } sites;
static int begun(const sites *s, uint32_t name)
{
    if ((int32_t)SYS(s->create, 0x4d1270u, 0x4dafe0u, 0, 1, 0x4daf90u, GRAPH) < 0) return 0;
    if (give(0x4dafd0u, CONTROL) < 0 || give(0x4dafa0u, WINDOW) < 0 || give(0x4dafc0u, 0x57cf2cu) < 0) return 0;
    char path[512];
    uint16_t wide[260];
    const uint32_t folder = gc0(s->folder, 0x4649e0u);
    gc4(s->join, 0x4c238fu, P(path), 0x4deffcu, folder, name);   /* "%s%s" */
    SYS(s->wide, 0x4d10a4u, 0, 0, P(path), ~0u, P(wide), 260);
    void *o = OBJ(W(GRAPH));
    if ((int32_t)COM_FN(com_fn3, o, 0x34)(o, P(wide), 0) < 0) return 0;   /* RenderFile */
    const uint32_t owner = gc0(s->hwnd, 0x40b3a0u);
    o = OBJ(W(WINDOW)); COM_FN(com_fn2, o, 0x74)(o, owner);
    o = OBJ(W(WINDOW)); COM_FN(com_fn2, o, 0x24)(o, 0x46000000u);   /* a child, clipped */
    SYS(s->area, 0x4d1214u, gc0(s->hwnd2, 0x40b3a0u), AREA);
    o = OBJ(W(WINDOW)); COM_FN(com_fn5, o, 0x9c)(o, W(AREA), W(AREA + 4), W(AREA + 8), W(AREA + 12));
    give(0x4dafb0u, 0x57cf30u);
    o = OBJ(W(0x57cf30u)); COM_FN(com_fn2, o, 0x1c)(o, 0);   /* full volume */
    o = OBJ(W(CONTROL));
    return (int32_t)COM_FN(com_fn1, o, 0x1c)(o) >= 0;   /* Run */
}
/* FUN_0040b3b0 */
uint32_t movie_begin(uint32_t name)
{
    static const sites s = { 0x40b3d8, 0x40b442, 0x40b452, 0x40b472, 0x40b49d, 0x40b4c2, 0x40b4c8, 0x40b529 };
    gc0(0x40b3b6, 0x40b550u);
    W(0x57cf34u) = 1;
    if (begun(&s, name)) return 1;
    gc0(s.fail, 0x40b550u);
    return 0;
}
/* FUN_0040b6d0 */
uint32_t wma_begin(uint32_t name)
{
    static const sites s = { 0x40b713, 0x40b776, 0x40b786, 0x40b7a6, 0x40b7d1, 0x40b7f5, 0x40b7fb, 0x40b85b };
    W(0x57cf34u) = 0;
    gc3(0x40b6f3, 0x4c238fu, 0x57ce20u, 0x4df5c8u, name);   /* "%s": to begin again when it is over */
    gc0(0x40b6fb, 0x40b550u);
    if (begun(&s, name)) return 1;
    gc0(s.fail, 0x40b550u);
    return 0;
}

#define ITEM(site, id) SYS(site, 0x4d1218u, dlg, id)
/* FUN_00405650 */
uint32_t about_box(uint32_t dlg, uint32_t msg, uint32_t w, uint32_t l)
{
    switch (msg) {
    case 0x110:                                      /* WM_INITDIALOG: the picture */
        W(0x539d5cu) = ITEM(0x405686, 1002);
        W(0x539d60u) = SYS(0x4056a5, 0x4d121cu, W(0x9e6e008u), 0x29c, 0, 0, 0, 0);
        SYS(0x4056bf, 0x4d1220u, W(0x539d5cu), 0x172, 0, W(0x539d60u));
        return 0;
    case 0x20:                                       /* WM_SETCURSOR: a hand over the two links */
        if (w != ITEM(0x4056e1, 1000) && w != ITEM(0x4056f1, 1001)) return 0;
        SYS(0x405711, 0x4d1228u, SYS(0x40570a, 0x4d1224u, 0, 0x7f89));
        SYS(0x40571c, 0x4d122cu, dlg, 0, 1);
        return 1;
    case 0x111:                                      /* WM_COMMAND */
        switch (w & 0xffff) {
        case 1: case 2: SYS(0x405752, 0x4d1230u, dlg, w & 0xffff); return 1;
        case 1000: SYS(0x40577c, 0x4d119cu, dlg, 0x4df26cu, 0x4df274u, 0, 0, 1); return 1;
        case 1001: SYS(0x4057b9, 0x4d119cu, dlg, 0x4df26cu, 0x4df250u, 0, 0, 1); return 1;
        default: return 0;
        }
    case 0x138: {                                    /* WM_CTLCOLORSTATIC: the links blue and underlined */
        SYS(0x4057e8, 0x4d1028u, w, 1);
        if (l != ITEM(0x4057fe, 1000) && l != ITEM(0x40580e, 1001)) return 16;
        uint32_t look[15];                           /* LOGFONTA */
        SYS(0x405835, 0x4d1030u, SYS(0x405832, 0x4d102cu, 12), 60, P(look));
        ((uint8_t *)look)[21] = 1;
        const uint32_t font = SYS(0x405845, 0x4d1034u, P(look));
        SYS(0x40584f, SELECT, w, font);
        SYS(0x405856, DELETE, font);
        SYS(0x405862, 0x4d1040u, w, 0xff0000);
        return SYS(0x40586a, 0x4d102cu, 5);
    }
    default: return 0;
    }
}

/* ---- 0x466670 ---- */
#define GDC W(0x9e6d814u)
/* the glyph (17 greys, a 4 wide edge all round) into the high nibbles; whatever is near its body gets a halo */
static void halo(uint8_t *to, uint8_t *from, int32_t w, int32_t h)
{
    for (int32_t i = 0; i != w * h; i++) to[i] = 0;
    for (int32_t y = 0; y != h - 8; y++) for (int32_t x = 0; x != w - 8; x++) {
        uint8_t *s = from + (w - 8) * y + x, *d = to + w * (y + 4) + 4 + x;
        if (*s > 15) *s = 15;
        if (*s != 0) *d = 15;
        *d = (uint8_t)(*d + (*s << 4));
    }
    for (int32_t y = 0; y != h; y++) for (int32_t x = 0; x != w; x++) {
        if ((to[w * y + x] & 0xf0) < 0x20) continue;
        for (int32_t dy = -4; dy != 5; dy++) for (int32_t dx = -4; dx != 5; dx++) {
            if (y + dy >= h || y + dy < 0 || x + dx >= w || x + dx < 0 || (dy == 0 && dx == 0)) continue;
            const long double off = x87_fsqrt((long double)(dx * dx + dy * dy)), full = I(0x52be04u);
            int32_t grey = 15;
            if (!(off < full)) grey = 15 - (int32_t)(int64_t)((off - full) * I(0x52be08u));
            if (grey <= 0) continue;
            uint8_t *d = to + w * (y + dy) + x + dx;
            if ((*d & 0xf0) < 0x20 && (*d & 15) < grey) *d = (uint8_t)(grey | 16);
        }
    }
}
static uint32_t written(uint32_t site, uint32_t what, uint32_t n, uint32_t file) { return gc4(site, 0x4c29a9u, what, 1, n, file); }
/* one glyph into both files; -> its bytes */
static uint32_t glyph(uint32_t ch, uint32_t at, uint32_t data, uint32_t index)
{
    int32_t tm[14];                                  /* TEXTMETRICA: height, ascent */
    struct { int32_t w, h, x, y; int16_t step, down; } m;   /* GLYPHMETRICS */
    const uint32_t as_is[4] = { 0x10000, 0, 0, 0x10000 };
    SYS(0x466933, 0x4d1044u, GDC, P(tm));
    uint32_t n = SYS(0x466985, 0x4d1018u, GDC, ch, 5, P(&m), 0, 0, P(as_is));   /* GGO_GRAY4_BITMAP */
    const uint32_t bits = gc1(0x46698a, 0x4c2132u, n);
    SYS(0x4669ae, 0x4d1018u, GDC, ch, 5, P(&m), n, bits, P(as_is));
    const int32_t pad = -(m.w & 3) & 3, w = pad + m.w + 8, h = m.h + 8;
    if (n > 2) {
        n = (uint32_t)(w * h);
        const uint32_t to = gc1(0x4669e0, 0x4c2132u, n);
        halo((uint8_t *)OBJ(to), (uint8_t *)OBJ(bits), w, h);
        written(0x466bf0, to, n, data);
        gc1(0x466bf6, 0x4c20ecu, to);
    } else written(0x466c0d, bits, n, data);
    const uint32_t row[10] = { at, n, (uint32_t)(m.step + pad + 8), (uint32_t)(tm[0] + 8), (uint32_t)m.x, (uint32_t)tm[1], (uint32_t)m.y, (uint32_t)w, (uint32_t)h, 0 };
    written(0x466caf, P(row), 40, index);
    gc1(0x466cbb, 0x4c20ecu, bits);
    return n;
}
/* FUN_00466670 */
void glyph_files(void)
{
    uint8_t *c = (uint8_t *)(void *)g_gate.buf(0x466670u);   /* the character's two bytes: until a two-byte one comes the second is what retail's frame held */
    uint32_t look[15] = { 42, 0, 0, 0, 0, 0x80000000u, 0x31020007u };   /* LOGFONTA: shift-JIS, true type only */
    char *face = (char *)look + 28;
    for (int i = 0; i != 10; i++) face[i] = (char)B(0x4df328u + (uint32_t)i);
    for (uint32_t i = 0; (face[i] = (char)B(0x9e6db48u + i)) != 0; i++) {}
    if ((W(0x9e6e00cu) = SYS(0x466760, 0x4d1034u, P(look))) == 0) return;
    GDC = SYS(0x466774, 0x4d123cu, 0);
    W(0x9e6db44u) = SYS(0x466787, SELECT, GDC, W(0x9e6e00cu));
    if (I(0x9e6db44u) < 0) SYS(0x4667a7, 0x4d1238u, W(0x9e6f65cu), 0x52c180u, 0x4def8cu, 0);
    const uint32_t data = gc2(0x4667b7, 0x4c2341u, 0x52c170u, 0x52bd9cu), index = gc2(0x4667cc, 0x4c2341u, 0x52c164u, 0x52bd9cu);
    uint32_t at = 0, list = 0x52be0cu;
    int32_t code = 0x883f, n = 0;
    int kanji = 0;
    if (data != 0) for (;; n++) {                    /* 0 .. 255, a list of signs, then every two-byte code from 0x883f */
        if (kanji) {
            const int none = (code >= 0x9ffd && code < 0xe040) || (code >= 0xeeed && code < 0xfa57) || code >= 0xfbfd;
            c[1] = (uint8_t)code;
            c[0] = (uint8_t)(code >> 8);
            code++;
            if (I(0x52be00u) == 0 || code - 0x883f == 0x8000) break;
            if ((code - 0x883f) % 256 >= 0xc0 || none) { const uint32_t row[10] = { 0 }; written(0x4668a9, P(row), 40, index); continue; }
        } else if (n < 256) c[0] = (uint8_t)n;
        else if (B(list) == 0) { kanji = 1; continue; }
        else { c[0] = B(list); c[1] = B(list + 1); list += 2; }
        const uint32_t two = SYS(0x466904, 0x4d1100u, c[0]);
        at += glyph(two != 0 ? (uint32_t)(c[0] << 8 | c[1]) : (uint32_t)(int32_t)(int8_t)c[0], at, data, index);
    }
    gc1(0x466ce1, 0x4c216fu, data);
    gc1(0x466ceb, 0x4c216fu, index);
}
