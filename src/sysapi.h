/* sysapi.h — the OS / CRT services port code reaches that tools/rhost must be able to redirect (DE's pattern).
 * In a host build they point at the real APIs (sysapi.c); rhost rebinds them so a port function running inside retail
 * (shadow / replace) sees exactly what retail's import table hands retail (the virtual clock, retail's own CRT heap). */
#pragma once
#include <stdint.h>

typedef struct sysapi {
    uint32_t (*timeGetTime)(void);
    int (*QueryPerformanceCounter)(int64_t *out);      /* nonzero = success */
    int (*QueryPerformanceFrequency)(int64_t *out);
    void (*Sleep)(uint32_t ms);
    int (*CloseHandle)(void *h);                       /* nonzero = success */
    void *(*CreateThread)(void *sa, uint32_t stack, uint32_t start, void *arg, uint32_t flags, uint32_t *tid);   /* start: a VA */
    int (*MessageBoxA)(uint32_t hwnd, const char *text, const char *caption, uint32_t type);
    int (*wsprintfA)(char *out, const char *fmt, const char *s);   /* the one-%s form retail uses */
    /* GDI32 (font_create); CreateFontA: the arguments retail varies or sets, the other eight are 0 */
    uint32_t (*CreateCompatibleDC)(uint32_t dc);
    uint32_t (*CreateFontA)(int32_t height, int32_t weight, uint32_t charset, uint32_t quality, uint32_t pitch, const char *face);
    uint32_t (*SelectObject)(uint32_t dc, uint32_t obj);
    uint32_t (*DeleteObject)(uint32_t obj);
    int (*PostMessageA)(uint32_t hwnd, uint32_t msg, uint32_t w, uint32_t l);
    int (*GetPrivateProfileIntA)(const char *section, const char *key, int32_t other, const char *file);
    void (*cpuid)(uint32_t leaf, uint32_t r[4]);       /* the instruction: eax, ebx, ecx, edx (rhost answers for its reference processor: rh_pin.c) */
} sysapi_t;

extern sysapi_t g_sys;
