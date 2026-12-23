/* rh_pin.c — host pins: retail asks the machine things whose answers differ between the Windows box
 * (AMD Ryzen, Win11), maximus / bunker (Intel, wine) and a player's PC, and keeps the answers in its
 * memory or takes different code paths on them. Each gets ONE reference answer here
 * (docs/plans/phase0-foundation.md "Carried over" #10, DioramaEngine's host pins). `--no-pin` = the host's.
 *
 *   CPUID           the 11 `cpuid` sites (the static D3DX8's CPU probe 0x494637..0x4a4a85, libjpeg's 0x4b48a6) become
 *                   `int3; nop`; a VEH answers from CPUID_REF and steps over. Reference = an MMX-only
 *                   GenuineIntel part (no SSE / SSE2 / 3DNow!, no extended leaves): D3DX8 then runs its
 *                   x87 / MMX paths, which give the same bits on every host. Its SSE paths use
 *                   rcpps / rsqrtps, whose low bits are vendor-specific (openrecet README: the Recettear
 *                   goldens split AMD vs Intel on exactly this). Decision: docs/findings/engine-quirks.md.
 *                   `--pin-cpu sse2` = the same processor with FXSR, SSE and SSE2: D3DX takes the routines it takes on a modern PC
 *                   (src/d3dx_sse2.c). No blessed reference holds under it, and its runs compare only with runs on the same maker of
 *                   processor: pure against port, tools/rhost/streams.py --state.
 *   IsProcessorFeaturePresent  consistent with CPUID_REF (MMX yes; SSE / SSE2 / 3DNow! no; no FDIV bug).
 *   GetVersion / GetVersionExA  Windows XP SP3 (5.1.2600, VER_PLATFORM_WIN32_NT): the CRT copies it to
 *                   _osver/_winver/…; D3DX8 branches on it.
 *   GetUserDefaultLCID  0x409 (CRT locale init stores it).
 *   RegOpenKeyA     ERROR_FILE_NOT_FOUND: retail reads only HKLM\Software\Microsoft\Direct3D
 *                   (DisableMMX, LoadDebugRuntime, a D3DX value) — host configuration.
 *   GetSystemMetrics  a fixed table for the indices retail asks (window frame / caption / menu sizes).
 *   SetUnhandledExceptionFilter  the previous filter (kept by the CRT at 0x9ea0220) = a trampoline on that page.
 *   GetProcAddress  results become thunks on a fixed page (THUNK_VA), so a
 *                   saved function pointer is the same in every run on every host; names pinned here
 *                   (IsProcessorFeaturePresent) resolve to the pin.
 *   desktop mode    IDirect3D8::GetAdapterDisplayMode (retail keeps it at 0x9e6f670; its format is the
 *                   windowed back buffer's) reports rh_dev_ref.h's REF_MODE size (1920x1080 @60) with the real format (a windowed device
 *                   needs the desktop's). Real devices only: --headless (rh_dev.c) has its own reference. */
#include "rhost.h"
#include <d3d8.h>

/* ---- CPUID ---- */
static const uint32_t CPU_SITES[] = { 0x494643, 0x494706, 0x494714, 0x494757, 0x49478e,
                                      0x4a49d9, 0x4a49e4, 0x4a4a00, 0x4a4a1b, 0x4a4a2d,
                                      0x4b48c3 };            /* libjpeg's own MMX probe */
#define N_SITES (sizeof CPU_SITES / sizeof CPU_SITES[0])
/* leaf, eax, ebx, ecx, edx */
static const uint32_t CPUID_REF[][5] = {
    { 0x00000000u, 0x00000001u, 0x756e6547u /* Genu */, 0x6c65746eu /* ntel */, 0x49656e69u /* ineI */ },
    /* family 6 model 3 stepping 3 (a Pentium II signature); edx: FPU VME DE PSE TSC MSR PAE MCE CX8 APIC
     * SEP MTRR PGE MCA CMOV PAT, MMX (bit 23); no FXSR / SSE (25) / SSE2 (26) */
    { 0x00000001u, 0x00000633u, 0x00000000u, 0x00000000u, 0x0081fbffu },
    { 0x80000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },   /* no extended leaves */
};
static long g_cpuid_hits, g_cpuid_miss;
/* the answer to one question, retail's or the port's (g_sys.cpuid). A probe may bring its own processor (rhost.h RH_PROBE_CPU): magic, a hash of the
 * leaves asked for, then rows like CPUID_REF's up to a leaf of all ones; a leaf that has none is answered 0 */
void rh_pin_cpuid(uint32_t leaf, uint32_t r[4])
{
    volatile uint32_t *t = (volatile uint32_t *)(uintptr_t)RH_PROBE_CPU;
    memset(r, 0, 16);
    if (O.probe && t[0] == RH_PROBE_CPU_MAGIC) {
        t[1] = (t[1] << 5 | t[1] >> 27) + leaf;
        for (t += 2; t[0] != ~0u; t += 5) if (t[0] == leaf) { for (int i = 0; i < 4; i++) r[i] = t[1 + i]; return; }
        return;
    }
    for (size_t k = 0; k < sizeof CPUID_REF / sizeof CPUID_REF[0]; k++) if (CPUID_REF[k][0] == leaf) {
        memcpy(r, &CPUID_REF[k][1], 16);
        if (O.pin_sse2 && leaf == 1) r[3] |= 0x07000000u;            /* FXSR, SSE, SSE2 */
        g_cpuid_hits++;
        return;
    }
    g_cpuid_miss++;
    rh_log("pin: cpuid leaf %08x not in the reference (answered 0)\n", leaf);
}
static LONG CALLBACK cpuid_veh(EXCEPTION_POINTERS *e)
{
    if (e->ExceptionRecord->ExceptionCode != EXCEPTION_BREAKPOINT) return EXCEPTION_CONTINUE_SEARCH;
    uint32_t a = (uint32_t)(uintptr_t)e->ExceptionRecord->ExceptionAddress;
    size_t i;
    for (i = 0; i < N_SITES && CPU_SITES[i] != a; i++) {}
    if (i == N_SITES) return EXCEPTION_CONTINUE_SEARCH;
    CONTEXT *c = e->ContextRecord;
    uint32_t r[4];
    rh_pin_cpuid((uint32_t)c->Eax, r);
    c->Eax = r[0]; c->Ebx = r[1]; c->Ecx = r[2]; c->Edx = r[3];
    c->Eip = a + 2;
    return EXCEPTION_CONTINUE_EXECUTION;
}
static void cpuid_install(void)
{
    for (size_t i = 0; i < N_SITES; i++) {
        uint8_t *p = (uint8_t *)(uintptr_t)CPU_SITES[i];
        if (O.sa_lib && p[0] == 0xcc && p[1] == 0xcc) continue;          /* taken out with its function (rh_sa_lib) */
        if (p[0] != 0x0f || p[1] != 0xa2) rh_fatal("pin: no cpuid at %08x (%02x %02x)", CPU_SITES[i], p[0], p[1]);
        p[0] = 0xcc; p[1] = 0x90;
    }
    AddVectoredExceptionHandler(1, cpuid_veh);
}

/* ---- OS answers ---- */
#define PF_FLOATING_POINT_PRECISION_ERRATA_ 0
#define PF_MMX_INSTRUCTIONS_AVAILABLE_ 3
#define PF_SSE_INSTRUCTIONS_AVAILABLE_ 6
#define PF_SSE2_INSTRUCTIONS_AVAILABLE_ 10
static BOOL WINAPI my_IsProcessorFeaturePresent(DWORD f) { return f == PF_MMX_INSTRUCTIONS_AVAILABLE_ || (O.pin_sse2 && (f == PF_SSE_INSTRUCTIONS_AVAILABLE_ || f == PF_SSE2_INSTRUCTIONS_AVAILABLE_)); }
static DWORD WINAPI my_GetVersion(void) { return (2600u << 16) | (1u << 8) | 5u; }
static BOOL WINAPI my_GetVersionExA(OSVERSIONINFOA *v)
{
    if (!v || v->dwOSVersionInfoSize < sizeof(OSVERSIONINFOA)) { SetLastError(ERROR_INSUFFICIENT_BUFFER); return FALSE; }
    DWORD sz = v->dwOSVersionInfoSize;
    memset(v, 0, sz);
    v->dwOSVersionInfoSize = sz; v->dwMajorVersion = 5; v->dwMinorVersion = 1; v->dwBuildNumber = 2600;
    v->dwPlatformId = VER_PLATFORM_WIN32_NT;
    strcpy(v->szCSDVersion, "Service Pack 3");
    if (sz >= sizeof(OSVERSIONINFOEXA)) { OSVERSIONINFOEXA *x = (OSVERSIONINFOEXA *)v; x->wServicePackMajor = 3; x->wProductType = VER_NT_WORKSTATION; }
    return TRUE;
}
static LCID WINAPI my_GetUserDefaultLCID(void) { return 0x409; }
static LONG WINAPI my_RegOpenKeyA(HKEY k, LPCSTR sub, PHKEY out)
{
    (void)k; (void)sub;
    if (out) *out = NULL;
    return ERROR_FILE_NOT_FOUND;
}
/* the Windows 10/11 defaults at 96 dpi for what retail asks (SM_CYCAPTION 4, SM_CXFRAME 32, SM_CYFRAME 33,
 * SM_CYMENUSIZE 55; the rest pinned too, in case a later path asks) */
static int WINAPI my_GetSystemMetrics(int i)
{
    switch (i) {
    case SM_CXSCREEN: return 1920;   /* = REF_MODE */
    case SM_CYSCREEN: return 1080;
    case SM_CYCAPTION: return 23;
    case SM_CXBORDER: case SM_CYBORDER: return 1;
    case SM_CXDLGFRAME: case SM_CYDLGFRAME: return 3;
    case SM_CYMENU: return 20;
    case SM_CXFRAME: case SM_CYFRAME: return 4;
    case SM_CXMENUSIZE: case SM_CYMENUSIZE: return 19;
    case SM_CXSMSIZE: case SM_CYSMSIZE: return 22;
    case SM_CYSMCAPTION: return 22;
    case SM_CMONITORS: return 1;
    default:
        rh_log("pin: GetSystemMetrics(%d) not in the reference (answered 0)\n", i);
        return 0;
    }
}

/* ---- GetProcAddress: fixed-address thunks ---- */
#define N_THUNK 64
#define THUNK_VA 0x5a000000u      /* fixed: above the stacks (0x58000000..0x59800000), below DLLs; the same in every build */
static uint8_t (*g_thunk)[8];
static struct { HMODULE m; char name[64]; } g_tname[N_THUNK];
static int g_nthunk;
static FARPROC WINAPI my_GetProcAddress(HMODULE m, LPCSTR name)
{
    int ord = (uintptr_t)name < 0x10000;
    if (!ord && !strcmp(name, "IsProcessorFeaturePresent")) return (FARPROC)(void *)my_IsProcessorFeaturePresent;
    FARPROC f = GetProcAddress(m, name);
    if (!f) return NULL;
    char key[64];
    if (ord) snprintf(key, sizeof key, "#%u", (unsigned)(uintptr_t)name); else snprintf(key, sizeof key, "%s", name);
    for (int i = 0; i < g_nthunk; i++) if (g_tname[i].m == m && !strcmp(g_tname[i].name, key)) return (FARPROC)(void *)g_thunk[i];
    if (g_nthunk == N_THUNK) rh_fatal("pin: more than %d GetProcAddress names", N_THUNK);
    int i = g_nthunk++;
    g_tname[i].m = m; snprintf(g_tname[i].name, sizeof g_tname[i].name, "%s", key);
    uint8_t *t = g_thunk[i];
    t[0] = 0xe9; *(int32_t *)(t + 1) = (int32_t)((uint32_t)(uintptr_t)f - ((uint32_t)(uintptr_t)t + 5));
    rh_log("pin: GetProcAddress %s -> thunk %p\n", key, (void *)t);
    return (FARPROC)(void *)t;
}

/* ---- SetUnhandledExceptionFilter: the previous filter, at a fixed address ----
 * The CRT keeps the answer (the previous filter: mingw's handler in rhost's own image) at 0x9ea0220 (`lpfn`,
 * sub_4CEBEC, chained by __CxxUnhandledExceptionFilter). An rhost rebuild that moves its .text moved retail state at f1
 * (2026-12-06: one dword, 0x21f7e0 vs 0x21eaa0, corpus split at f0). Retail gets a trampoline on the thunk page that
 * jumps to the real previous filter: the same pointer in every build, crash handling unchanged. */
#define UEF_TRAMP_OFF 0xff8u
typedef LPTOP_LEVEL_EXCEPTION_FILTER (WINAPI *suef_t)(LPTOP_LEVEL_EXCEPTION_FILTER);
static suef_t real_suef;
static LPTOP_LEVEL_EXCEPTION_FILTER WINAPI my_SetUnhandledExceptionFilter(LPTOP_LEVEL_EXCEPTION_FILTER f)
{
    LPTOP_LEVEL_EXCEPTION_FILTER prev = real_suef(f);
    uint8_t *t = (uint8_t *)g_thunk + UEF_TRAMP_OFF;
    if (!prev || (uint8_t *)(void *)prev == t) return prev;
    t[0] = 0xe9; *(int32_t *)(t + 1) = (int32_t)((uint32_t)(uintptr_t)prev - ((uint32_t)(uintptr_t)t + 5));
    return (LPTOP_LEVEL_EXCEPTION_FILTER)(void *)t;
}

/* ---- desktop display mode (real devices) ---- */
typedef IDirect3D8 *(WINAPI *create8_t)(UINT);
static create8_t real_create8;
typedef HRESULT (WINAPI *gadm_t)(IDirect3D8 *, UINT, D3DDISPLAYMODE *);
static gadm_t real_gadm;
static void *g_vt[32];
static HRESULT WINAPI my_GetAdapterDisplayMode(IDirect3D8 *d, UINT ad, D3DDISPLAYMODE *m)
{
    HRESULT hr = real_gadm(d, ad, m);
    if (hr == D3D_OK && m) { m->Width = 1920; m->Height = 1080; m->RefreshRate = 60;   /* = rh_dev_ref.h REF_MODE (headless) */ }
    return hr;
}
/* Real CreateDevice, serialized across rhost processes + retried on a transient E_FAIL. `det` runs N
 * processes at once; on Windows 2 of ~30 runs (2026-12-05) got E_FAIL for all three behavior flags retail
 * tries (0x44 / 0x80 / 0x20, FUN_00464c90), then retail called through the null device at f0. Retrying the
 * SAME flags keeps retail's view to the one successful answer it gets on an idle machine. */
typedef HRESULT (WINAPI *cdev_t)(IDirect3D8 *, UINT, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS *, IDirect3DDevice8 **);
static cdev_t real_cdev;
static HRESULT WINAPI my_CreateDevice(IDirect3D8 *d, UINT ad, D3DDEVTYPE dt, HWND w, DWORD fl, D3DPRESENT_PARAMETERS *pp, IDirect3DDevice8 **out)
{
    static HANDLE mx;
    if (!mx) mx = CreateMutexA(NULL, FALSE, "Local\\chf-rhost-createdevice");
    D3DPRESENT_PARAMETERS keep = *pp;              /* CreateDevice may write back into pp */
    HRESULT hr = E_FAIL;
    for (int k = 0; k < 10; k++) {
        if (k) { *pp = keep; Sleep(300); }
        if (mx) WaitForSingleObject(mx, 30000);
        rh_log("pin: CreateDevice(flags %02lx) attempt %d\n", (unsigned long)fl, k + 1);
        rh_log_flush();
        hr = real_cdev(d, ad, dt, w, fl, pp, out);
        rh_log("pin: CreateDevice(flags %02lx) = %08lx\n", (unsigned long)fl, (unsigned long)hr);
        if (mx) ReleaseMutex(mx);
        if (hr != E_FAIL) break;
        rh_log("pin: CreateDevice(flags %02lx) = E_FAIL, retry %d\n", (unsigned long)fl, k + 1);
    }
    return hr;
}
static IDirect3D8 *WINAPI my_Direct3DCreate8(UINT ver)
{
    IDirect3D8 *d = real_create8(ver);
    if (!d) return d;
    void **vt = *(void ***)d;
    memcpy(g_vt, vt, 16 * sizeof(void *));          /* IDirect3D8 has 16 methods */
    real_gadm = (gadm_t)g_vt[8];
    g_vt[8] = (void *)my_GetAdapterDisplayMode;
    real_cdev = (cdev_t)g_vt[15];
    g_vt[15] = (void *)my_CreateDevice;
    *(void ***)d = g_vt;
    return d;
}

void rh_pin_install(void)
{
    if (!O.standalone || O.sa_lib) cpuid_install();   /* the standalone runs no retail cpuid (the port's own detection must answer CPUID_REF) */
    iat_override("IsProcessorFeaturePresent", my_IsProcessorFeaturePresent);
    iat_override("GetVersion", my_GetVersion);
    iat_override("GetVersionExA", my_GetVersionExA);
    iat_override("GetUserDefaultLCID", my_GetUserDefaultLCID);
    iat_override("RegOpenKeyA", my_RegOpenKeyA);
    iat_override("GetSystemMetrics", my_GetSystemMetrics);
    g_thunk = VirtualAlloc((void *)(uintptr_t)THUNK_VA, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (g_thunk != (void *)(uintptr_t)THUNK_VA) rh_fatal("pin: cannot map the GetProcAddress thunk page at %08x (err %lu)", THUNK_VA, GetLastError());
    iat_override("GetProcAddress", my_GetProcAddress);
    real_suef = (suef_t)iat_lookup("SetUnhandledExceptionFilter");
    iat_override("SetUnhandledExceptionFilter", my_SetUnhandledExceptionFilter);
    if (!O.headless && !O.d3d_probe) {            /* headless: rh_dev.c's reference adapter; --d3d-probe: the real answers */
        real_create8 = (create8_t)iat_lookup("Direct3DCreate8");
        iat_override("Direct3DCreate8", my_Direct3DCreate8);
    }
}

void rh_pin_report(char *buf, size_t n)
{
    snprintf(buf, n, "pin_cpuid=%ld pin_cpuid_miss=%ld pin_procs=%d", g_cpuid_hits, g_cpuid_miss, g_nthunk);
}
