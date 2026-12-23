/* save.c — src/save.h */
#include "save.h"
#include "gate.h"
#include "retail_data.h"
#include <string.h>

#define A(p) ((uint32_t)(uintptr_t)(p))
#define SAVE_MAGIC 0x341843a9u
#define SLOT_DW 4267
#define SAVE_DW 0x3208        /* 0xc820 bytes */

RETAIL_STATIC(0x9c4e140, uint32_t, s_save_file, [SAVE_DW]);
RETAIL_STATIC(0x9c3c368, uint32_t, s_save_live, [SAVE_DW]);
/* the tail after the 3 slots, through the block itself (a second symbol there would let the compiler reorder it past the memset):
 * [0] the file's magic, [1] SE / [2] MUSIC / [3] voice volumes 0..9 (leads but MUSIC: audio.c), [4] the fairy's advice, 1 = off, [5] message speed 0..2 (event.c) */
#define s_tail (&s_save_file[3 * SLOT_DW])   /* 0x9c5a944 */
RETAIL_STATIC(0x4deff8, const char, s_rb, [3]) = "rb";
RETAIL_STATIC(0x52bd90, const char, s_save_dat, [9]) = "save.dat";

/* FUN_004647b0 */
uint32_t save_slot_fresh(uint32_t va)
{
    uint8_t *s = (uint8_t *)(uintptr_t)va;
    uint32_t *d = (uint32_t *)s;
    memset(s, 0, SLOT_DW * 4);
    *(uint16_t *)(s + 0x24) = 2;
    *(uint16_t *)(s + 0x26) = 2;
    memset(s + 0x2c, 0xff, 0x3200);
    d[1] = SAVE_MAGIC; d[2] = 0; d[3] = 30; d[8] = 500;
    d[0x362c / 4] = 0;
    for (int i = 0; i < 5; i++) { d[0x3634 / 4 + i] = 0xffffffffu; d[0x3648 / 4 + i] = 0xffffffffu; }   /* the 5 equip slots; 5 more */
    for (int i = 0; i < 20; i++) d[0x4248 / 4 + i] = 0;
    return va + 0x424cu + 80u;
}

/* FUN_00464830: EAX = the file magic, or the last call's */
uint32_t save_validate(void)
{
    uint32_t r = s_tail[0];
    if (r != SAVE_MAGIC) {
        memset(s_save_file, 0, SAVE_DW * 4);
        s_tail[0] = SAVE_MAGIC;
        s_tail[1] = 9; s_tail[3] = 9; s_tail[2] = 9;
        s_tail[5] = 1; s_tail[4] = 0;
        r = gc0(0x46487d, 0x47b720u);
    }
    for (int i = 0; i < 3; i++)
        if (s_save_file[i * SLOT_DW + 1] != SAVE_MAGIC) r = gc1(0x46488e, 0x4647b0u, A(&s_save_file[i * SLOT_DW]));
    return r;
}

/* rep movsd / movsb: a forward copy (a file longer than the block would overlap it) */
static void copy_fwd(uint8_t *d, const uint8_t *s, uint32_t n)
{
    for (uint32_t i = 0; i < n; i++) { d[i] = s[i]; __asm__ volatile("" ::: "memory"); }
}

/* FUN_004648b0: the malloc'd file image is never freed (retail leaks it) */
uint32_t save_load(void)
{
    uint32_t r, f = gc2(0x4648bc, 0x4c2341u, A(s_save_dat), A(s_rb));
    if (f == 0) {
        r = gc0(0x4648ca, 0x464830u);
        copy_fwd((uint8_t *)s_save_live, (const uint8_t *)s_save_file, SAVE_DW * 4);
        return r;
    }
    uint32_t n = gc1(0x4648e5, 0x42fd40u, f);
    uint32_t p = gc1(0x4648ed, 0x4c22adu, n);
    gc4(0x4648f9, 0x4c21c5u, p, 1, n, f);
    gc1(0x4648ff, 0x4c216fu, f);
    copy_fwd((uint8_t *)s_save_file, (const uint8_t *)(uintptr_t)p, n);
    gc0(0x46491c, 0x47b720u);
    r = gc0(0x464921, 0x464830u);
    copy_fwd((uint8_t *)s_save_live, (const uint8_t *)s_save_file, n);
    return r;
}

/* FUN_0042fd40 */
uint32_t file_size(uint32_t stream)
{
    gc3(0x42fd4b, 0x4c2563u, stream, 0, 2);
    uint32_t n = gc1(0x42fd51, 0x4c240bu, stream);
    gc3(0x42fd5d, 0x4c2563u, stream, 0, 0);
    return n;
}

RETAIL_STATIC(0x52bd9c, const char, s_wb, [3]) = "wb";

/* FUN_00464950 */
uint32_t save_commit(int32_t slot)
{
    if (slot != -1) memcpy(&s_save_file[slot * SLOT_DW], &s_save_live[slot * SLOT_DW], SLOT_DW * 4);
    uint32_t f = gc2(0x46498d, 0x4c2341u, A(s_save_dat), A(s_wb));
    if (f == 0) return 0;
    gc4(0x4649a8, 0x4c29a9u, A(s_save_file), 1, SAVE_DW * 4, f);
    return gc1(0x4649ae, 0x4c216fu, f);
}
