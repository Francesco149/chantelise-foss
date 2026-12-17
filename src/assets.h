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

/* 16 bytes: a buffer + two COM objects (index / vertex data of a model part? lead) */
typedef struct model_rec {
    void *obj;
    uint32_t f4;
    void *buf;          /* operator new'd */
    void *obj2;
} model_rec;

uint32_t read_asset(int32_t group, tex_rec *t, const char *name, int32_t w, int32_t h);   /* FUN_0045e2e0 */
uint32_t tex_link(tex_rec *t);           /* FUN_0045e1b0 (recet lead sprite_drop 0x47183b): into the live table */
uint32_t tex_free_one(void *tex);        /* FUN_0045e260: Release + unlink every live record holding tex */
uint32_t tex_free12(void);               /* FUN_0045ffe0 (recet lead d3d_pool_release_type): group 12 */
void model_rec_free(model_rec *m);       /* FUN_0045e690 */
uint32_t tex_free_worldmap(void);        /* FUN_0045fbc0: group 10 */
uint32_t tex_free_prologue(void);        /* FUN_0045fae0: group 13 */
uint32_t tex_free_ending(void);          /* FUN_0045fd50: group 6 */
uint32_t tex_free_group(int32_t group);  /* FUN_0045e2a0: Release + unlink every live record of the group */
uint32_t load_title_assets(void);        /* FUN_0045f950 */
uint32_t load_op_assets(void);           /* FUN_0045f9d0 (by 0x9b2741c: 2 = the extra prologue) */
uint32_t load_worldmap_assets(void);     /* FUN_0045fb20 (window art by scene == 8) */
uint32_t load_shop_assets(void);         /* FUN_0045fd60 */
uint32_t load_status_assets(void);       /* FUN_0045ff00 */
uint32_t load_event_assets(void);        /* FUN_0045aa90 */
uint32_t tex_release_all(void);          /* FUN_00461210 */
uint32_t field_unload(void);             /* FUN_00461640: tex_release_all, group 3, the field models + records, 100 device objects */
uint32_t load_ending_assets(void);       /* FUN_0045fc30 */
uint32_t chr_swap_460690(void);          /* FUN_00460690 */
uint32_t field_load(void);               /* FUN_004612c0: the field's full load: 0x45ef80, the map 0x460750, the shared models, its sky / effect art */
uint32_t dev_objects_reset(void);        /* FUN_0045ef80: the 100 device objects field_unload Releases: the table cleared; -> 0 */
