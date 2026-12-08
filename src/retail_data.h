/* retail_data.h — a retail global or table the port uses, bound to its retail VA (forked from DioramaEngine's, 2026-12-08).
 *
 *   RETAIL_GLOBAL(0x536f60, uint32_t, g_crt_holdrand, ) = 1;              a scalar / struct global (dims empty)
 *   RETAIL_GLOBAL(0x52bdf0, const uint32_t, g_pace_ms, [4]) = { … };      a table a header declares extern
 *   RETAIL_STATIC(0x4d5a80, const float, s_k, [1]) = { … };               a file-scope static
 *   RETAIL_STATIC_DECL(va, T, name, dims);                                a static's forward declaration
 * File scope only (the host form declares the name twice around its registry entry).
 *
 * Why (plan item 2, DE's lesson): a module holding a private copy of a retail global splits the state the moment retail
 * code and port code both touch it. Every port object is built for the in-process host (CHF_RHOST: tools/rhost/build.sh —
 * rhost pure / hybrid / standalone, and the product, which maps the user's exe's data sections at 0x400000 before the first
 * port instruction): there the name is an absolute symbol AT the VA, so port and retail share one object, and the
 * initializer is a dead `static … __rd` the compiler drops at -O2 (the product carries no retail bytes:
 * tools/standalone/prove_no_retail_code.py, once it exists).
 *
 * Host builds (unit tests: no retail image) get the literal definition. Its bytes must be retail's at the VA (a future
 * check_retail_tables.py compares the `.rtab` registry with the user's exe). */
#ifndef CHF_RETAIL_DATA_H
#define CHF_RETAIL_DATA_H
#include <stdint.h>

#define RD_STR_(x) #x
#define RD_STR(x) RD_STR_(x)

#ifdef CHF_RHOST
#define RETAIL_STATIC_DECL(va, T, name, dims) extern T name dims __asm__("__rva_" #va)
#define RETAIL_STATIC(va, T, name, dims) \
    extern T name dims __asm__("__rva_" #va); \
    static T name##__rd dims __attribute__((unused))
#define RETAIL_GLOBAL(va, T, name, dims) \
    __asm__(".globl " RD_STR(__USER_LABEL_PREFIX__) #name "\n\t.set " RD_STR(__USER_LABEL_PREFIX__) #name ", " #va); \
    extern T name dims; \
    static T name##__rd dims __attribute__((unused))
#else
#if defined(_WIN32)
typedef struct { uint32_t va; const void *p; uint32_t n; } retail_tab_entry;
#define RD_REG_(va, name) \
    static const retail_tab_entry name##__rtab __attribute__((used, section(".rtab"))) = { (va), (const void *)&name, sizeof name }
#else
#define RD_REG_(va, name) struct rd_unused_
#endif
#define RETAIL_STATIC_DECL(va, T, name, dims) static T name dims
#define RETAIL_STATIC(va, T, name, dims) static T name dims; RD_REG_(va, name); static T name dims
#define RETAIL_GLOBAL(va, T, name, dims) extern T name dims; RD_REG_(va, name); T name dims
#endif

#endif
