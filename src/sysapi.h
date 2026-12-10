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
} sysapi_t;

extern sysapi_t g_sys;
