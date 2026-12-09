/* assets.c — src/assets.h */
#include "assets.h"
#include "scene.h"
#include "gate.h"
#include "retail_data.h"

#define A(p) ((uint32_t)(uintptr_t)(p))
#define READ_ASSET 0x45e2e0u   /* (group, record*, name, w, h) — recet lead read_asset 0x47193c */
#define SPRINTF 0x4c238fu

RETAIL_STATIC(0x9e0cf38, tex_rec *, s_tex_live, [160]);   /* every live texture record (0x9e0cf38..0x9e0d1b8) */

/* FUN_0045e2a0: EAX = the last slot's last load (the slot, its texture, or Release's return) */
uint32_t tex_free_group(int32_t group)
{
#ifdef __i386__
    typedef uint32_t (__attribute__((stdcall)) *release_fn)(void *);
#else
    typedef uint32_t (*release_fn)(void *);
#endif
    uint32_t r = 0;
    for (int i = 0; i < 160; i++) {
        tex_rec *t = s_tex_live[i];
        r = A(t);
        if (t == 0 || t->group != group) continue;
        void *o = t->tex;
        r = A(o);
        if (o != 0) {
            r = (*(release_fn *)(*(uintptr_t *)o + 8))(o);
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
