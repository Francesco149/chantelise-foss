/* assets.c — src/assets.h */
#include "assets.h"
#include "scene.h"
#include "gate.h"
#include "com.h"
#include "pacer.h"
#include "sysapi.h"
#include "retail_data.h"

#define A(p) ((uint32_t)(uintptr_t)(p))
#define READ_ASSET 0x45e2e0u   /* (group, record*, name, w, h) — recet lead read_asset 0x47193c */
#define SPRINTF 0x4c238fu

RETAIL_STATIC(0x9e0cf38, tex_rec *, s_tex_live, [160]);   /* every live texture record (0x9e0cf38..0x9e0d1b8) */

/* FUN_0045e2a0: EAX = the last slot's last load (the slot, its texture, or Release's return) */
uint32_t tex_free_group(int32_t group)
{
    uint32_t r = 0;
    for (int i = 0; i < 160; i++) {
        tex_rec *t = s_tex_live[i];
        r = A(t);
        if (t == 0 || t->group != group) continue;
        void *o = t->tex;
        r = A(o);
        if (o != 0) {
            r = com_release(o);
            s_tex_live[i]->tex = 0;
        }
        s_tex_live[i] = 0;
    }
    return r;
}

RETAIL_STATIC(0x52ac5c, const char, s_title_bg, [17]) = "bmp/title_bg.bmp";
RETAIL_STATIC(0x52ac44, const char, s_title_window, [21]) = "bmp/title_window.tga";
RETAIL_STATIC(0x52ac30, const char, s_title_efect, [20]) = "bmp/title_efect.bmp";
RETAIL_STATIC(0x52ac1c, const char, s_savewindow, [19]) = "bmp/savewindow.tga";

/* FUN_0045f950 (group 2) */
uint32_t load_title_assets(void)
{
    gc5(0x45f966, READ_ASSET, 2, 0x9e56938u, A(s_title_bg), 1024, 512);
    gc5(0x45f981, READ_ASSET, 2, 0x9e56948u, A(s_title_window), 512, 256);
    gc5(0x45f99c, READ_ASSET, 2, 0x9e56958u, A(s_title_efect), 1024, 256);
    return gc5(0x45f9b7, READ_ASSET, 2, 0x9e56968u, A(s_savewindow), 512, 128);
}

RETAIL_STATIC(0x52ad1c, const char, s_op_ex_lib, [21]) = "bmp/op/ex_op_lib.bmp";
RETAIL_STATIC(0x52ad04, const char, s_op_ex_book, [22]) = "bmp/op/ex_op_book.bmp";
RETAIL_STATIC(0x52acec, const char, s_op_ex_messe01, [22]) = "bmp/op/ex_messe01.tga";
RETAIL_STATIC(0x52acd4, const char, s_op_ex_messe02, [22]) = "bmp/op/ex_messe02.tga";
RETAIL_STATIC(0x52acc0, const char, s_op_akaituki, [20]) = "bmp/op/akaituki.bmp";
RETAIL_STATIC(0x52acac, const char, s_op_yorumori, [20]) = "bmp/op/yorumori.bmp";
RETAIL_STATIC(0x52ac98, const char, s_op_messe01, [19]) = "bmp/op/messe01.tga";
RETAIL_STATIC(0x52ac84, const char, s_op_messe02, [19]) = "bmp/op/messe02.tga";
RETAIL_STATIC(0x52ac70, const char, s_op_yousei, [18]) = "bmp/op/yousei.bmp";
RETAIL_STATIC(0x9b2741c, int32_t, s_op_kind, );   /* 2: the extra prologue (library / book) */

/* FUN_0045f9d0 (group 13) */
uint32_t load_op_assets(void)
{
    if (s_op_kind == 2) {
        gc5(0x45f9ef, READ_ASSET, 13, 0x9e56938u, A(s_op_ex_lib), 1024, 512);
        gc5(0x45fa0a, READ_ASSET, 13, 0x9e56948u, A(s_op_ex_book), 1024, 512);
        gc5(0x45fa25, READ_ASSET, 13, 0x9e56958u, A(s_op_ex_messe01), 1024, 1024);
        return gc5(0x45fa40, READ_ASSET, 13, 0x9e56968u, A(s_op_ex_messe02), 1024, 1024);
    }
    gc5(0x45fa5f, READ_ASSET, 13, 0x9e56938u, A(s_op_akaituki), 1024, 1024);
    gc5(0x45fa7a, READ_ASSET, 13, 0x9e56948u, A(s_op_yorumori), 1024, 512);
    gc5(0x45fa95, READ_ASSET, 13, 0x9e56958u, A(s_op_messe01), 1024, 1024);
    gc5(0x45fab0, READ_ASSET, 13, 0x9e56968u, A(s_op_messe02), 1024, 1024);
    return gc5(0x45face, READ_ASSET, 13, 0x9e56978u, A(s_op_yousei), 512, 512);
}

RETAIL_STATIC(0x52adb8, const char, s_wm_nomal, [23]) = "bmp/worldmap_nomal.bmp";
RETAIL_STATIC(0x52ada0, const char, s_wm_window, [24]) = "bmp/worldmap_window.tga";
RETAIL_STATIC(0x52ad84, const char, s_wm_window2, [25]) = "bmp/worldmap_window2.tga";
RETAIL_STATIC(0x52ad70, const char, s_mappoint, [17]) = "bmp/mappoint.tga";
RETAIL_STATIC(0x52ad5c, const char, s_fuin_icon, [18]) = "bmp/fuin_icon.tga";
RETAIL_STATIC(0x52ad48, const char, s_m_practice, [19]) = "bmp/m_practice.bmp";

/* FUN_0045fb20 (group 10) */
uint32_t load_worldmap_assets(void)
{
    gc5(0x45fb36, READ_ASSET, 10, 0x9e0de78u, A(s_wm_nomal), 1024, 512);
    gc5(0x45fb65, READ_ASSET, 10, 0x9e56938u, A(g_scene == 8 ? s_wm_window : s_wm_window2), 256, 512);
    gc5(0x45fb83, READ_ASSET, 10, 0x9e56948u, A(s_mappoint), 256, 1024);
    gc5(0x45fb9e, READ_ASSET, 10, 0x9e56958u, A(s_fuin_icon), 128, 128);
    return gc5(0x45fbb6, READ_ASSET, 10, 0x9e56988u, A(s_m_practice), 256, 16);
}

RETAIL_STATIC(0x52aed0, const char, s_shop_bg, [22]) = "bmp/ivent/shop_bg.bmp";
RETAIL_STATIC(0x52aeb8, const char, s_aira_01, [22]) = "bmp/ivent/aira_01.tga";
RETAIL_STATIC(0x52aea8, const char, s_shopwin, [16]) = "bmp/shopwin.tga";
RETAIL_STATIC(0x52ae8c, const char, s_aira_shop_01, [27]) = "bmp/ivent/aira_shop_01.tga";

/* FUN_0045fd60 (group 7) */
uint32_t load_shop_assets(void)
{
    gc5(0x45fd76, READ_ASSET, 7, 0x9e56938u, A(s_shop_bg), 1024, 512);
    gc5(0x45fd91, READ_ASSET, 7, 0x9e56948u, A(s_aira_01), 512, 512);
    gc5(0x45fdac, READ_ASSET, 7, 0x9e56958u, A(s_shopwin), 1024, 512);
    gc5(0x45fdc7, READ_ASSET, 7, 0x9e56968u, A(s_aira_shop_01), 512, 512);
    return gc5(0x45fde5, READ_ASSET, 7, 0x9e567e8u, A(s_savewindow), 512, 128);
}

RETAIL_STATIC(0x52af80, const char, s_soubi_win, [18]) = "bmp/soubi_win.tga";
RETAIL_STATIC(0x52af6c, const char, s_statas_win, [19]) = "bmp/statas_win.tga";
RETAIL_STATIC(0x52af58, const char, s_status_up3, [19]) = "bmp/status_up3.tga";
RETAIL_STATIC(0x52af44, const char, s_status_up2, [19]) = "bmp/status_up2.tga";
RETAIL_STATIC(0x52af30, const char, s_status_up, [18]) = "bmp/status_up.tga";
RETAIL_STATIC(0x52ab74, const char, s_magicjem, [17]) = "bmp/magicjem.tga";

/* FUN_0045ff00 (group 12): the status window's level art by the slot's bytes +0x37ae / +0x37af */
uint32_t load_status_assets(void)
{
    const uint8_t *s = (const uint8_t *)&g_save_slot_dw[(uint32_t)g_slot * 4267u];
    gc5(0x45ff35, READ_ASSET, 12, 0x9e56718u, A(s_soubi_win), 1024, 512);
    gc5(0x45ff50, READ_ASSET, 12, 0x9e56728u, A(s_statas_win), 512, 512);
    const char *up = s[0x37ae] != 0 ? s_status_up3 : s[0x37af] != 0 ? s_status_up2 : s_status_up;
    gc5(0x45ff9a, READ_ASSET, 12, 0x9e56738u, A(up), 512, 512);
    gc5(0x45ffb8, READ_ASSET, 12, 0x9e56748u, A(s_magicjem), 512, 256);
    return gc5(0x45ffd3, READ_ASSET, 12, 0x9e56758u, A(s_savewindow), 512, 128);
}

RETAIL_STATIC(0x52a1a0, const char, s_ive_window, [25]) = "bmp/ivent/ive_window.tga";
RETAIL_STATIC(0x9e0bb38, int32_t, s_ev_n_easy, );      /* easydisp variants: names 0x9dc1218 + 256·i → records 0x9dc5f60 + 36·i */
RETAIL_STATIC(0x9e0bb2c, int32_t, s_ev_n_full, );      /* 1024 × 512: names 0x9dc2018 + 256·i → records 0x9dc3e30 + 16·i */
RETAIL_STATIC(0x9e0bb34, int32_t, s_ev_n_sized, );     /* sized (0x9e0ba38: w, h pairs): names 0x9dc4010 → records 0x9dc1038 */
RETAIL_STATIC(0x9e0ba38, int32_t, s_ev_wh, [64]);

/* FUN_0045aa90 (group 8; recet lead ensure_assets): EAX = 0x9e0bb34 */
uint32_t load_event_assets(void)
{
    gc5(0x45aaaa, READ_ASSET, 8, 0x9dc5e10u, A(s_ive_window), 1024, 512);
    for (int32_t i = 0; i != s_ev_n_easy; i++)
        gc3(0x45aacb, 0x45efa0u, 0x9dc5f60u + 36u * (uint32_t)i, 0x9dc1218u + 256u * (uint32_t)i, 0xffffffffu);
    for (int32_t i = 0; i != s_ev_n_full; i++)
        gc5(0x45ab09, READ_ASSET, 8, 0x9dc3e30u + 16u * (uint32_t)i, 0x9dc2018u + 256u * (uint32_t)i, 1024, 512);
    for (int32_t i = 0; i != s_ev_n_sized; i++)
        gc5(0x45ab49, READ_ASSET, 8, 0x9dc1038u + 16u * (uint32_t)i, 0x9dc4010u + 256u * (uint32_t)i,
            (uint32_t)s_ev_wh[2 * i], (uint32_t)s_ev_wh[2 * i + 1]);
    return (uint32_t)s_ev_n_sized;
}

#define TEX_RELEASE 0x45e690u   /* (record*): lead: releases one record's texture */

/* FUN_00461210: group 11, then every record below; EAX = the last 0x45e690's */
uint32_t tex_release_all(void)
{
    static const uint32_t tail[10] = { 0x9c5ac9cu, 0x9c5acc0u, 0x9c5ace4u, 0x9c5ad08u, 0x9c5ad2cu,
                                       0x9c5ad50u, 0x9c5ad74u, 0x9c5ad98u, 0x9e56bf8u, 0x9e56c1cu };
    static const uint32_t tail_site[10] = { 0x461253u, 0x46125du, 0x461267u, 0x461271u, 0x46127bu,
                                            0x461285u, 0x46128fu, 0x461299u, 0x4612a3u, 0x4612adu };
    gc1(0x461213, 0x45e2a0u, 11);
    for (uint32_t p = 0x9c5a960u; p != 0x9c5ac30u; p += 0x24u) gc1(0x461221, TEX_RELEASE, p);
    for (uint32_t p = 0x9e69d30u; p != 0x9e6d7f0u; p += 0x2f0u) gct0(0x46123b, 0x405530u, p);   /* thiscall */
    uint32_t r = 0;
    for (int i = 0; i < 10; i++) r = gc1(tail_site[i], TEX_RELEASE, tail[i]);
    return r;
}

RETAIL_STATIC(0x52ae74, const char, s_ending_bg, [22]) = "bmp/end/ending_bg.bmp";
RETAIL_STATIC(0x52ae58, const char, s_fmt_end_screen, [27]) = "bmp/end/end_screen%02d.tga";
RETAIL_STATIC(0x52ae40, const char, s_fmt_kasi, [21]) = "bmp/end/kasi%02d.tga";
RETAIL_STATIC(0x52ae28, const char, s_kasi_base, [22]) = "bmp/end/kasi_base.tga";
RETAIL_STATIC(0x52ae10, const char, s_fmt_staff, [22]) = "bmp/end/staff%02d.tga";

/* FUN_0045fc30 (group 6): the ending's screens 1..11, lyric rows (kasi) 1..13, staff 1..6 */
uint32_t load_ending_assets(void)
{
    char *b = g_gate.buf(0x45fc30u);
    uint32_t r;
    gc5(0x45fc4e, READ_ASSET, 6, 0x9e0de78u, A(s_ending_bg), 1024, 512);
    gc5(0x45fc69, READ_ASSET, 6, 0x9e567e8u, A(s_savewindow), 512, 128);
    for (uint32_t i = 1, p = 0x9e56938u; p != 0x9e569e8u; i++, p += 0x10u) {
        gc3(0x45fc84, SPRINTF, A(b), A(s_fmt_end_screen), i);
        gc5(0x45fc9b, READ_ASSET, 6, p, A(b), 512, 512);
    }
    for (uint32_t i = 1, p = 0x9e0f048u; p != 0x9e0f118u; i++, p += 0x10u) {
        gc3(0x45fcc1, SPRINTF, A(b), A(s_fmt_kasi), i);
        gc5(0x45fcd5, READ_ASSET, 6, p, A(b), 1024, 64);
    }
    gc5(0x45fcfb, READ_ASSET, 6, 0x9e0f178u, A(s_kasi_base), 1024, 64);
    for (uint32_t i = 1, p = 0x9e56a28u; ; i++) {
        gc3(0x45fd16, SPRINTF, A(b), A(s_fmt_staff), i);
        r = gc5(0x45fd2d, READ_ASSET, 6, p, A(b), 512, 512);
        if ((p += 0x10u) == 0x9e56a88u) break;
    }
    return r;
}

RETAIL_STATIC(0x52abc4, const char, s_fmt_chr, [20]) = "bmp/chr/chr%02d.bmp";
RETAIL_STATIC(0x52abbc, const char, s_fmt_dd, [6]) = "%d %d";
RETAIL_STATIC(0x9e0d1b8, uint32_t, s_chr_rec, [4]);   /* the player's character texture record */
RETAIL_STATIC(0x9b2734c, uint32_t, s_chr_alt, );      /* toggled: chr41 (1) / chr00 (0) */
RETAIL_STATIC(0x9b27350, int32_t, s_9b27350, );
RETAIL_STATIC(0x9b27820, int32_t, s_chr_w, );
RETAIL_STATIC(0x9b27824, int32_t, s_chr_h, );

/* FUN_00460690 (group 1): swap the player's texture chr00 ↔ chr41; EAX = the dead "%d %d" sprintf's */
uint32_t chr_swap_460690(void)
{
    const uint8_t *s = (const uint8_t *)&g_save_slot_dw[(uint32_t)g_slot * 4267u];
    char *b = g_gate.buf(0x460690u);
    gc1(0x4606bc, 0x45e260u, s_chr_rec[0]);
    uint32_t alt = s_chr_alt ^ 1u;
    s_chr_alt = alt;
    s_9b27350 = s[0x37ae];
    gc3(0x4606fe, SPRINTF, A(b), A(s_fmt_chr), alt != 0 ? 41u : 0u);
    gc5(0x460720, READ_ASSET, 1, A(s_chr_rec), A(b), (uint32_t)s_chr_w, (uint32_t)s_chr_h);
    return gc4(0x46073d, SPRINTF, A(b), A(s_fmt_dd), (uint32_t)s_chr_w, (uint32_t)s_chr_h);
}

/* FUN_0045e260: unlink every live record holding this texture (Release once per record); tex = 0 unlinks the empty ones.
 * EAX = the last slot's last load, as tex_free_group */
uint32_t tex_free_one(void *tex)
{
    uint32_t r = 0;
    for (int i = 0; i < 160; i++) {
        tex_rec *t = s_tex_live[i];
        r = A(t);
        if (t == 0) continue;
        void *o = t->tex;
        r = A(o);
        if (o != tex) continue;
        if (o != 0) {
            r = com_release(o);
            s_tex_live[i]->tex = 0;
        }
        s_tex_live[i] = 0;
    }
    return r;
}

/* FUN_0045ffe0 */
uint32_t tex_free12(void) { return gc1(0x45ffe2, 0x45e2a0u, 12); }

#define OP_DELETE 0x4c20ecu

/* FUN_0045e690: EAX dead (an empty record leaves the caller's) */
void model_rec_free(model_rec *m)
{
    if (m->obj == 0) return;
    gc1(0x45e69e, OP_DELETE, A(m->buf));
    if (m->obj != 0) {
        com_release(m->obj);
        m->obj = 0;
    }
    if (m->obj2 != 0) {
        com_release(m->obj2);
        m->obj2 = 0;
    }
}

RETAIL_STATIC(0x9e6f65c, uint32_t, s_hwnd, );
RETAIL_STATIC(0x9e6f69c, uint32_t, s_device, );      /* IDirect3DDevice8* */
RETAIL_STATIC(0x52a930, const char, s_fmt_tex, [10]) = "TEX:%3d  ";
RETAIL_STATIC(0x52a91c, const char, s_settexture, [11]) = "setTexture";
RETAIL_STATIC(0x4df020, const char, s_error, [6]) = "error";

/* FUN_0045e1b0: the debug row (free slots), then the record into the first free slot; EAX = that slot (or the message box's) */
uint32_t tex_link(tex_rec *t)
{
    char *b = g_gate.buf(0x45e1b0u);   /* [0x200]: the row, +0x100 the error */
    int32_t n = 0;
    for (int i = 0; i < 160; i++) n += s_tex_live[i] == 0;
    gc3(0x45e1d8, SPRINTF, A(b), A(s_fmt_tex), (uint32_t)n);
    dbg_text_put(45, 0, b);
    for (int i = 0; i < 160; i++)
        if (s_tex_live[i] == 0) {
            s_tex_live[i] = t;
            return A(&s_tex_live[i]);
        }
    gc2(0x45e212, SPRINTF, A(b + 0x100), A(s_settexture));
    return (uint32_t)g_sys.MessageBoxA(s_hwnd, b + 0x100, s_error, 0);
}

RETAIL_STATIC(0x52a964, const char, s_fmt_nomem, [30]) =
    "\x83\x81\x83\x82\x83\x8a\x82\xaa\x91\xab\x82\xe8\x82\xdc\x82\xb9\x82\xf1\x81" "Bw:%d h:%d";   /* Shift-JIS: out of memory */
RETAIL_STATIC(0x52a950, const char, s_fmt_nf2, [19]) = "Not File Found2 %s";
RETAIL_STATIC(0x52a93c, const char, s_fmt_nf, [18]) = "Not File Found %s";
RETAIL_STATIC(0x50fd50, const char, s_error2, [6]) = "Error";
RETAIL_STATIC(0x4deff8, const char, s_rb, [3]) = "rb";
#define FREE 0x4c2140u

/* FUN_0045e2e0 (recet lead read_asset 0x47193c): a texture from a loose file, else from the archive (data_stream_read 0x430070),
 * through D3DXCreateTextureFromFileInMemoryEx 0x49459b; .b* files get the colour key 0xff00ff00. EAX dead. */
uint32_t read_asset(int32_t group, tex_rec *t, const char *name, int32_t w, int32_t h)
{
    char *b = g_gate.buf(0x45e2e0u);   /* [0x200]: the messages, +0x100 the "found2" one (never shown) */
    t->w = w; t->h = h; t->group = group;
    gc1(0x45e310, 0x45e1b0u, A(t));
    uint32_t p = gc1(0x45e31e, 0x4c22adu, (uint32_t)w * (uint32_t)h * 8u);
    uint32_t key = 0;
    for (int i = 0; i != 256 && name[i] != 0; i++)
        if (name[i] == '.' && (name[i + 1] == 'b' || name[i + 1] == 'B')) key = 0xff00ff00u;
    if (p == 0) {
        gc4(0x45e37a, SPRINTF, A(b), A(s_fmt_nomem), (uint32_t)w, (uint32_t)h);
        return (uint32_t)g_sys.MessageBoxA(s_hwnd, b, name, 0);
    }
    uint32_t n, f = gc2(0x45e3a7, 0x4c2341u, A(name), A(s_rb));
    if (f != 0) {
        n = gc1(0x45e44b, 0x42fd40u, f);
        gc4(0x45e457, 0x4c21c5u, p, 1, n, f);
        gc1(0x45e45d, 0x4c216fu, f);
    } else {
        g_sys.wsprintfA(b + 0x100, s_fmt_nf2, name);
        n = gc2(0x45e3d1, 0x430070u, A(name), p);
        if (n == 0) {
            g_sys.wsprintfA(b, s_fmt_nf, name);
            g_sys.MessageBoxA(s_hwnd, b, s_error2, 0);
            return gc1(0x45e406, FREE, p);
        }
    }
    uint32_t a[15] = { s_device, p, n, (uint32_t)w, (uint32_t)h, 1, 0, 0, 1, 0xffffffffu, 0xffffffffu, key, 0, 0, A(t) };
    g_gate.call(0x45e493, 0x49459bu, 0, 15, a);
    return gc1(0x45e499, FREE, p);
}

RETAIL_STATIC(0x9e4f1b8, void *, s_9e4f1b8, [100]);   /* device objects (lead: vertex / index buffers) */

/* FUN_00461640: the field's unload; EAX = the last slot's load / Release */
uint32_t field_unload(void)
{
    static const uint32_t m_site[4] = { 0x46166fu, 0x461679u, 0x461683u, 0x46168du };
    static const uint32_t m_rec[4] = { 0x9e55a48u, 0x9e55d38u, 0x9e56028u, 0x9e56318u };
    static const uint32_t r_site[5] = { 0x461697u, 0x4616a1u, 0x4616abu, 0x4616b5u, 0x4616bfu };
    static const uint32_t r_rec[5] = { 0x9c5ac30u, 0x9c5ac54u, 0x9c5ac78u, 0x9e0cdd0u, 0x9e0cdf4u };
    gc0(0x461641, 0x461210u);
    gc1(0x461648, 0x45e2a0u, 3);
    for (uint32_t p = 0x9e0de98u; p != 0x9e0f038u; p += 0x2f0u) gct0(0x461657, 0x405530u, p);
    for (int i = 0; i < 4; i++) gct0(m_site[i], 0x405530u, m_rec[i]);
    for (int i = 0; i < 5; i++) gc1(r_site[i], TEX_RELEASE, r_rec[i]);
    uint32_t r = 0;
    for (int i = 0; i < 100; i++) {
        r = A(s_9e4f1b8[i]);
        if (r != 0) { r = com_release(s_9e4f1b8[i]); s_9e4f1b8[i] = 0; }
    }
    return r;
}

RETAIL_STATIC(0x52b8a4, const char, s_m_taru_na, [24]) = "xfile/tree/taru_noani.x";
RETAIL_STATIC(0x52b888, const char, s_m_taimatu_na, [27]) = "xfile/tree/taimatu_noani.x";
RETAIL_STATIC(0x52b864, const char, s_m_shokudai_na, [35]) = "xfile/water_iseki/shokudai_noani.x";
RETAIL_STATIC(0x52b850, const char, s_m_taru, [18]) = "xfile/tree/taru.x";
RETAIL_STATIC(0x52b834, const char, s_m_taimatu, [25]) = "xfile/tree/taimatu_ani.x";
RETAIL_STATIC(0x52b814, const char, s_m_shokudai, [29]) = "xfile/water_iseki/shokudai.x";
RETAIL_STATIC(0x52b7f4, const char, s_m_takarabako, [31]) = "xfile/tuchi_iseki/takarabako.x";
RETAIL_STATIC(0x52b7dc, const char, s_m_tree1, [21]) = "xfile/tree/tree_01.x";
RETAIL_STATIC(0x52b7c4, const char, s_m_kusa1, [21]) = "xfile/tree/kusa_01.x";
RETAIL_STATIC(0x52b7ac, const char, s_m_kusa2, [21]) = "xfile/tree/kusa_02.x";
RETAIL_STATIC(0x52b7a0, const char, s_fmt_map_bmp, [11]) = "%s%02d.bmp";
RETAIL_STATIC(0x52b78c, const char, s_mahoujin1, [20]) = "bmp/mahoujin1_1.tga";
RETAIL_STATIC(0x52b778, const char, s_mahoujin2, [20]) = "bmp/mahoujin2_1.tga";
RETAIL_STATIC(0x52b764, const char, s_mahoujin3, [20]) = "bmp/mahoujin3_1.tga";
RETAIL_STATIC(0x52b750, const char, s_gameover, [17]) = "bmp/gameover.tga";
RETAIL_STATIC(0x52b740, const char, s_finish, [15]) = "bmp/finish.tga";
RETAIL_STATIC(0x52b72c, const char, s_fish_mess, [18]) = "bmp/fish_mess.bmp";
RETAIL_STATIC(0x52b718, const char, s_fish_chance, [20]) = "bmp/fish_chance.tga";
RETAIL_STATIC(0x52b704, const char, s_m_ice01, [20]) = "xfile/ice01/ice01.x";
RETAIL_STATIC(0x52b6ec, const char, s_m_iwa, [24]) = "xfile/ice01/train_iwa.x";
RETAIL_STATIC(0x52b6d4, const char, s_m_wind, [21]) = "xfile/syoukan/wind.x";
RETAIL_STATIC(0x52b6bc, const char, s_m_stone, [22]) = "xfile/syoukan/stone.x";
RETAIL_STATIC(0x52b6a4, const char, s_m_fire, [21]) = "xfile/syoukan/fire.x";
RETAIL_STATIC(0x52b68c, const char, s_m_aqua, [21]) = "xfile/syoukan/aqua.x";
RETAIL_STATIC(0x52b66c, const char, s_m_gyoei, [32]) = "xfile/fish_model/fish_gyoei01.x";
RETAIL_STATIC(0x52b64c, const char, s_m_board, [30]) = "xfile/fish_model/fish_board.x";
RETAIL_STATIC(0x9b277bc, int32_t, s_models_static, );   /* nonzero: the models without animation (lead: a low-spec setting) */
RETAIL_STATIC(0x527174, int32_t, s_527174, [2]);
RETAIL_STATIC(0x527198, int32_t, s_527198, [2]);
RETAIL_STATIC(0x527300, int32_t, s_527300, [2]);
typedef struct map_def {   /* 6968 bytes a map; only the fields used here (others: audio.c / boss.c's kind) */
    char tex_name[256];    /* 0x9c5c838: the map textures' name stem */
    int32_t tex_n, f104, tex_wh;
    uint8_t rest[6968 - 268];
} map_def;
RETAIL_STATIC(0x9c5c838, map_def, s_map_def, [64]);

#define EASYDISP 0x45efa0u      /* (record*, name, −1) — recet lead make_easydisp_variant */
#define MODEL_LOAD 0x404330u    /* thiscall (name, 0, anim) — recet lead model_render_loader_state */
#define NONE 0xffffffffu

/* FUN_004612c0 (group 3) */
uint32_t field_load(void)
{
    uint8_t *s = (uint8_t *)&g_save_slot_dw[(uint32_t)g_slot * 4267u];
    uint16_t *equip_n = (uint16_t *)(void *)(s + 0x24), *stone_n = (uint16_t *)(void *)(s + 0x26);
    gc0(0x4612e6, 0x45ef80u);
    gc0(0x4612eb, 0x460750u);
    if (s_models_static != 0) {
        s_527198[0] = 0; s_527198[1] = 11;
        gc3(0x461317, EASYDISP, 0x9c5adbcu, A(s_m_taru_na), NONE);
        s_527174[0] = 0; s_527174[1] = 12;
        gc3(0x461338, EASYDISP, 0x9c5ade0u, A(s_m_taimatu_na), NONE);
        s_527300[0] = 0; s_527300[1] = 13;
        gc3(0x461359, EASYDISP, 0x9c5ae04u, A(s_m_shokudai_na), NONE);
    } else {
        gct3(0x461370, MODEL_LOAD, 0x9e55d38u, A(s_m_taru), 0, 1);
        gct3(0x461382, MODEL_LOAD, 0x9e55a48u, A(s_m_taimatu), 0, 1);
        gct3(0x461394, MODEL_LOAD, 0x9e56318u, A(s_m_shokudai), 0, 1);
    }
    gct3(0x4613a6, MODEL_LOAD, 0x9e56028u, A(s_m_takarabako), 0, 1);
    gc3(0x4613b7, EASYDISP, 0x9c5ac30u, A(s_m_tree1), NONE);
    gc3(0x4613c8, EASYDISP, 0x9c5ac54u, A(s_m_kusa1), NONE);
    gc3(0x4613d9, EASYDISP, 0x9c5ac78u, A(s_m_kusa2), NONE);
    if (s_map_def[g_map].tex_n != 0) {
        char *b = g_gate.buf(0x4612c0u);
        int32_t i = 0;
        do {
            gc4(0x461418, SPRINTF, A(b), A(s_fmt_map_bmp), A(s_map_def[g_map].tex_name), (uint32_t)i);
            uint32_t wh = (uint32_t)s_map_def[g_map].tex_wh;
            gc5(0x461442, READ_ASSET, 3, 0x9e0d838u + 16u * (uint32_t)i, A(b), wh, wh);
        } while (++i != s_map_def[g_map].tex_n);
    }
    /* what the slot's flags say it must hold at least: stones 2..4, equipment slots 2..5 */
    for (int i = 0; i < 3; i++) if (s[0x37a0 + i] != 0) *stone_n = (uint16_t)(2 + i);
    for (int i = 0; i < 4; i++) if (s[0x37a3 + i] != 0) *equip_n = (uint16_t)(2 + i);
    if ((int16_t)*stone_n < 2) *stone_n = 2;
    const char *circle = *stone_n == 2 ? s_mahoujin1 : *stone_n == 3 ? s_mahoujin2 : s_mahoujin3;
    gc5(0x461529, READ_ASSET, 3, 0x9e0f198u, A(circle), 256, 256);
    gc5(0x461547, READ_ASSET, 3, 0x9e55a08u, A(s_gameover), 512, 128);
    gc5(0x461562, READ_ASSET, 3, 0x9e566f8u, A(s_finish), 512, 128);
    gc5(0x46157d, READ_ASSET, 3, 0x9e56be8u, A(s_fish_mess), 256, 128);
    gc5(0x461598, READ_ASSET, 3, 0x9e56bd8u, A(s_fish_chance), 256, 128);
    gc3(0x4615ac, EASYDISP, 0x9e0cdd0u, A(s_m_ice01), NONE);
    gc3(0x4615bd, EASYDISP, 0x9e0cdf4u, A(s_m_iwa), NONE);
    gct3(0x4615d1, MODEL_LOAD, 0x9e0de98u, A(s_m_wind), 0, 0);
    gct3(0x4615e2, MODEL_LOAD, 0x9e0e188u, A(s_m_stone), 0, 0);
    gct3(0x4615f3, MODEL_LOAD, 0x9e0e478u, A(s_m_fire), 0, 0);
    gct3(0x461604, MODEL_LOAD, 0x9e0e768u, A(s_m_aqua), 0, 0);
    gct3(0x461616, MODEL_LOAD, 0x9e0ea58u, A(s_m_gyoei), 0, 1);
    return gct3(0x461628, MODEL_LOAD, 0x9e0ed48u, A(s_m_board), 0, 1);
}

uint32_t tex_free_worldmap(void) { return gc1(0x45fbc2, 0x45e2a0u, 10); }   /* FUN_0045fbc0 */
uint32_t tex_free_prologue(void) { return gc1(0x45fae2, 0x45e2a0u, 13); }   /* FUN_0045fae0 */
uint32_t tex_free_ending(void) { return gc1(0x45fd52, 0x45e2a0u, 6); }      /* FUN_0045fd50 */

RETAIL_STATIC(0x9e55748, uint32_t, s_9e55748, );

/* FUN_0045ef80 */
uint32_t dev_objects_reset(void)
{
    s_9e55748 = 0;
    for (int i = 0; i < 100; i++) s_9e4f1b8[i] = 0;
    return 0;
}
