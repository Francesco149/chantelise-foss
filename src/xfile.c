/* xfile.c — src/xfile.h */
#include "xfile.h"
#include "gate.h"
#include "com.h"

#define U32(a) (*(uint32_t *)(uintptr_t)(a))
#define U8(a) (*(uint8_t *)(uintptr_t)(a))
#define OP_DELETE 0x4c20ecu

/* FUN_00405530 */
uint32_t model_free(uint32_t m)
{
    gct0(0x405533, 0x405550u, m);
    gct0(0x40553a, 0x405570u, m);
    return 0;
}

/* FUN_00405550 */
uint32_t model_release_meshes(uint32_t m)
{
    uint32_t t = U32(m + 0x204);
    if (t != 0) gct0(0x40555d, 0x4055c0u, U32(t + 4));
    return 0;
}

/* FUN_00405570 */
uint32_t model_free_tree(uint32_t m)
{
    uint32_t t = U32(m + 0x204);
    if (t != 0) {
        gct0(0x405580, 0x402770u, t);
        gc1(0x405586, OP_DELETE, t);
    }
    U32(m + 0x204) = 0;
    uint32_t p = U32(m + 0x2e4);   /* not cleared after the delete */
    if (p != 0) gc1(0x4055aa, OP_DELETE, p - U8(p - 1));   /* the alignment shift is the byte before the block */
    return 0;
}

/* FUN_004055c0: the child by recursion, the sibling chain by looping */
uint32_t frame_release_meshes(uint32_t f)
{
    for (;;) {
        for (uint32_t i = U32(f); i != 0; i = U32(i + 0x18)) {
            if (U32(i + 0x20) == 0) continue;
            uint32_t o = U32(i);
            if (o != 0) {
                com_release((void *)(uintptr_t)o);
                U32(i) = 0;
            }
            U32(i + 0x48) = 4;
        }
        uint32_t child = U32(f + 0x134);
        if (child != 0) gct0(0x4055fd, 0x4055c0u, child);
        f = U32(f + 0x130);
        if (f == 0) return 0;
    }
}

/* FUN_00402770 */
uint32_t tree_free(uint32_t t)
{
    uint32_t root = U32(t + 4);
    if (root != 0) {
        gct0(0x40277d, 0x401950u, root);
        gc1(0x402783, OP_DELETE, root);
    }
    return gc1(0x40278e, OP_DELETE, U32(t));
}
