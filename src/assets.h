/* assets.h — texture records and the per-scene asset loaders (findings: rhost-boot.md "texture records"; names: leads).
 * Loaders call read_asset 0x45e2e0(group, record*, name, w, h) per texture; the group tags the record (+0xc) for
 * tex_free_group. Replace only under rhost: a shadow re-run would create / release device textures twice. */
#pragma once
#include <stdint.h>

typedef struct tex_rec {
    void *tex;          /* IDirect3DTexture8* */
    int32_t w, h;
    int32_t group;      /* the loader's group (2 title, 6 ending, 7 shop, 8 event, 10 world map, 12 status, 13 prologue …) */
} tex_rec;

uint32_t tex_free_group(int32_t group);  /* FUN_0045e2a0: Release + unlink every live record of the group */
uint32_t load_title_assets(void);        /* FUN_0045f950 */
uint32_t load_op_assets(void);           /* FUN_0045f9d0 (by 0x9b2741c: 2 = the extra prologue) */
uint32_t load_worldmap_assets(void);     /* FUN_0045fb20 (window art by scene == 8) */
uint32_t load_shop_assets(void);         /* FUN_0045fd60 */
uint32_t load_status_assets(void);       /* FUN_0045ff00 */
uint32_t load_event_assets(void);        /* FUN_0045aa90 */
uint32_t tex_release_all(void);          /* FUN_00461210 */
uint32_t load_ending_assets(void);       /* FUN_0045fc30 */
uint32_t chr_swap_460690(void);          /* FUN_00460690 */
