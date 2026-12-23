/* rh_product.c — chantelise-standalone.exe only (build.sh: the host files -DRH_PRODUCT). The game on our C port alone, on the real platform: real clock,
 * window, Direct3D, DirectInput, DirectMusic / DirectShow, files, threads. From the user's own chantelise.exe the data sections are mapped (retail_map.h
 * has no other way in this build), the code range is INT3 but for the jumps into the port; sealed and audited before the first instruction (rh_sa.c).
 * Design and sha256 from DioramaEngine's rh_product.c. For players: tools/standalone/RELEASE-README.txt; for us: tools/standalone/README.md.
 *
 * What stands between the game and the system here, and why:
 *   GetModuleHandleA / GetModuleFileNameA / GetCommandLineA   the game is chantelise.exe at 0x400000, not this exe
 *   DirectInput8Create   wants a module the loader knows: this exe's handle
 *   FindResourceA .., DialogBoxParamA   the sounds and the about box are resources of "this exe" (0): the game's image
 *   cpuid, IsProcessorFeaturePresent   no 3DNow!, and no SSE where there is no SSE2: D3DX's maths then takes its SSE2 routines (src/d3dx_sse2.c), as the
 *                                      original does on a PC of today, or the x87 ones; the other two sets are not ported (PORT-DEBT d3dx-simd)
 *   CreateThread, Sleep, WaitMessage, PeekMessageA, DefWindowProcA, MessageBoxA, RegisterClassExA   the two threads' turns, below
 *   ExitProcess, UnhandledExceptionFilter   the log's last line, a message instead of a silent end
 *   SetUnhandledExceptionFilter   Windows never gets the address of the game's own filter ("errors", below)
 *   DirectXFileCreate   the turn is lent while an .x file is read ("the two threads' turns")
 *   Direct3DCreate8   full screen is a window over the whole monitor ("the device") */
#include "rhost.h"
#include <d3d8.h>
#include <shlobj.h>
#include <ctype.h>

#define RH_EXE_NAME "chantelise.exe"
#define TITLE "chantelise-foss"
#define FOLDER "chantelise-foss"                     /* log and audit: <game>\, else %LOCALAPPDATA%\ */
/* docs/reference/vendor-exe.md: the same data sections in both; the entry point is not read from the file (SteamStub's own in the first) */
static const struct { const char *sha, *what; } KNOWN[] = {
    { "25df5de0927667eaebd6e6ce6d28fadddd8207e42eed11ca08f08cec3c7ca202", "as Steam installs it" },
    { "4f531e11c80efbe6bf6b65b74e9ba4e8149aad339350bdf8d23383c903437634", "unpacked" },
};
#define VA_START 0x4c2ec9u                           /* the C runtime's entry: src/crt_start.c */
#define VA_WNDPROC 0x4653c0u

extern FILE *g_logf;
extern char g_gamedir_abs[RH_PATH];
extern const char g_sa_spec[];                       /* build.sh: rhost.py standalone-spec */
static DWORD g_main_tid;
static LARGE_INTEGER g_t0, g_qf;
static double now_ms(void) { LARGE_INTEGER t; QueryPerformanceCounter(&t); return (double)(t.QuadPart - g_t0.QuadPart) * 1000.0 / (double)g_qf.QuadPart; }

/* ---- sha256 (FIPS 180-4) ---- */
typedef struct { uint32_t h[8]; uint64_t n; uint8_t b[64]; uint32_t k; } sha256_t;
static const uint32_t K256[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01,
    0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
    0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147,
    0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08,
    0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
    0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2 };
#define ROR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))
static void sha_block(sha256_t *s, const uint8_t *p)
{
    uint32_t w[64], a[8];
    for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[4 * i] << 24 | (uint32_t)p[4 * i + 1] << 16 | (uint32_t)p[4 * i + 2] << 8 | p[4 * i + 3];
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = ROR(w[i - 15], 7) ^ ROR(w[i - 15], 18) ^ (w[i - 15] >> 3), s1 = ROR(w[i - 2], 17) ^ ROR(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    memcpy(a, s->h, sizeof a);
    for (int i = 0; i < 64; i++) {
        uint32_t t1 = a[7] + (ROR(a[4], 6) ^ ROR(a[4], 11) ^ ROR(a[4], 25)) + ((a[4] & a[5]) ^ (~a[4] & a[6])) + K256[i] + w[i];
        uint32_t t2 = (ROR(a[0], 2) ^ ROR(a[0], 13) ^ ROR(a[0], 22)) + ((a[0] & a[1]) ^ (a[0] & a[2]) ^ (a[1] & a[2]));
        memmove(a + 1, a, 7 * sizeof *a);
        a[4] += t1; a[0] = t1 + t2;
    }
    for (int i = 0; i < 8; i++) s->h[i] += a[i];
}
static void sha_init(sha256_t *s)
{
    static const uint32_t h0[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
    memcpy(s->h, h0, sizeof h0); s->n = 0; s->k = 0;
}
static void sha_add(sha256_t *s, const uint8_t *p, size_t n)
{
    s->n += n;
    while (n--) { s->b[s->k++] = *p++; if (s->k == 64) { sha_block(s, s->b); s->k = 0; } }
}
static void sha_hex(sha256_t *s, char out[65])
{
    uint64_t bits = s->n * 8;
    uint8_t pad = 0x80, z = 0;
    sha_add(s, &pad, 1);
    while (s->k != 56) sha_add(s, &z, 1);
    for (int i = 7; i >= 0; i--) { uint8_t c = (uint8_t)(bits >> (8 * i)); sha_add(s, &c, 1); }
    for (int i = 0; i < 8; i++) snprintf(out + 8 * i, 9, "%08x", s->h[i]);
}

/* ---- names of files: UTF-8 here, UTF-16 to the system. The *A calls lose every letter the system's code page has not, and in some (932) a letter's second byte
 * is a backslash ---- */
#undef fopen
typedef wchar_t wpath_t[2 * MAX_PATH];
static const wchar_t *wide(const char *u, wpath_t w) { if (!MultiByteToWideChar(CP_UTF8, 0, u, -1, w, sizeof(wpath_t) / 2)) *w = 0; return w; }
static void narrow(const wchar_t *w, char *u, size_t n) { if (!WideCharToMultiByte(CP_UTF8, 0, w, -1, u, (int)n, NULL, NULL)) *u = 0; }
FILE *rh_fopen(const char *path, const char *mode) { wpath_t p, m; return _wfopen(wide(path, p), wide(mode, m)); }
void rh_remove(const char *path) { wpath_t p; DeleteFileW(wide(path, p)); }

/* ---- messages ---- */
static char g_logpath[RH_PATH + 64];
static void box(const char *text, UINT kind)
{
    static wchar_t w[4096];
    if (!MultiByteToWideChar(CP_UTF8, 0, text, -1, w, sizeof w / 2)) w[sizeof w / 2 - 1] = 0;
    MessageBoxW(NULL, w, L"" TITLE, kind);
}
static void message(const char *text)
{
    char b[4096];
    HWND w = (HWND)(uintptr_t)(rh_stk ? G32(DAT_HWND) : 0);
    snprintf(b, sizeof b, "%s%s%s", text, *g_logpath ? "\n\nLog: " : "", g_logpath);
    if (w) {
        /* the box's own loop hands the game window its messages: no longer to the port. Full screen: back to the desktop, or nobody sees the box */
        if (GetCurrentThreadId() == g_main_tid) SetWindowLongA(w, GWL_WNDPROC, (LONG)(uintptr_t)DefWindowProcA);
        if (G32(0x9b2724cu) != 1) ChangeDisplaySettingsA(NULL, 0);
        ShowWindowAsync(w, SW_HIDE);
    }
    box(b, MB_OK | MB_ICONERROR | MB_SETFOREGROUND | MB_TOPMOST);
}
void rh_product_fatal(const char *text)
{
    static volatile LONG once;
    char where[640] = "";
    if (InterlockedExchange(&once, 1)) { rh_log("FATAL (while telling of the first) %s\n", text); ExitProcess(3); }
    if (rh_stk) rh_hooks_where(where, sizeof where);
    rh_log("in:%s\nFATAL %s\nRESULT status=fatal frame=%u\n", where, text, g_frame);
    message(text);
    ExitProcess(3);
}
static void refuse(const char *fmt, ...)
{
    char b[3072]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    if (g_logf) rh_log("%s\nRESULT status=refused frame=0\n", b);
    message(b);
    ExitProcess(2);
}

/* ---- where the game is ---- */
static char g_self_dir[RH_PATH], g_exe[RH_PATH], g_run[RH_PATH];
static DWORD attributes(const char *p) { wpath_t w; return GetFileAttributesW(wide(p, w)); }
static int is_dir(const char *p) { DWORD a = attributes(p); return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY); }
static int is_file(const char *p) { DWORD a = attributes(p); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }
static void dir_of(const char *path, char *out, size_t n)
{
    snprintf(out, n, "%s", path);
    char *s = strrchr(out, '\\'), *f = strrchr(out, '/');
    if (f > s) s = f;
    if (s) *s = 0; else snprintf(out, n, ".");
}
static void full(const char *in, char *out, size_t n)
{
    wpath_t w, f; const DWORD l = GetFullPathNameW(wide(in, w), sizeof f / 2, f, NULL);
    if (l && l < sizeof f / 2) narrow(f, out, n); else snprintf(out, n, "%s", in);
}
static void trim(char *s)
{
    size_t l = strlen(s);
    while (l && strchr("\r\n \t\"", s[l - 1])) s[--l] = 0;
    char *p = s; while (*p == ' ' || *p == '\t' || *p == '"') p++;
    memmove(s, p, strlen(p) + 1);
}
/* a line somebody typed into a file: UTF-8, as today's Notepad saves it, else the system's code page */
static void typed(char *s, size_t n)
{
    wchar_t w[RH_PATH];
    if (!memcmp(s, "\xef\xbb\xbf", 3)) memmove(s, s + 3, strlen(s + 3) + 1);
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, NULL, 0)) return;
    if (MultiByteToWideChar(CP_ACP, 0, s, -1, w, sizeof w / 2)) narrow(w, s, n);
}
/* chantelise-standalone.ini beside this exe: exe=PATH (relative: from there) */
static void read_ini(char *exe, size_t n)
{
    char p[RH_PATH + 64], line[RH_PATH + 64];
    snprintf(p, sizeof p, "%s\\chantelise-standalone.ini", g_self_dir);
    FILE *f = rh_fopen(p, "r");
    if (!f) return;
    while (fgets(line, sizeof line, f)) {
        typed(line, sizeof line);
        char *eq = strchr(line, '='), abs[2 * RH_PATH];
        if (!eq || strchr(";#[", line[0])) continue;
        *eq = 0; trim(line); trim(eq + 1);
        if (_stricmp(line, "exe") || !eq[1]) continue;
        if (eq[1] == '\\' || eq[2] == ':') snprintf(abs, sizeof abs, "%s", eq + 1); else snprintf(abs, sizeof abs, "%s\\%s", g_self_dir, eq + 1);
        full(abs, exe, n);
    }
    fclose(f);
}
static int writable_dir(const char *d)
{
    char p[RH_PATH + 16]; wpath_t w;
    CreateDirectoryW(wide(d, w), NULL);
    snprintf(p, sizeof p, "%s\\.write-test", d);
    HANDLE h = CreateFileW(wide(p, w), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    CloseHandle(h);
    return 1;
}
static const char USAGE[] =
    "chantelise-standalone.exe [PATH] [--run DIR] [--frames N] [--shot-at F,..] [--shot-every N] [--log-every N] [--fault main|loader|system|window]\n\n"
    "PATH: your chantelise.exe, or the folder that holds it (else: exe= in chantelise-standalone.ini beside this program, else the folder this program is in).\n"
    "--run: where the log goes. --frames / --shot-*: test runs (end after N frames; the picture of a frame as PNG beside the log). --fault: a fault on purpose, to see what becomes of it.";
static const char *g_fault = "";
static volatile int *volatile g_nowhere;            /* 0 */
static void paths(void)
{
    const char *pos = NULL, *run = NULL;
    char p[RH_PATH]; wpath_t w = { 0 };
    int argc = 0; wchar_t **wargv = CommandLineToArgvW(GetCommandLineW(), &argc);
    char (*argv)[2 * RH_PATH] = calloc((size_t)argc + 1, sizeof *argv);
    if (!wargv || !argv) refuse("The command line cannot be read.");
    for (int i = 0; i < argc; i++) narrow(wargv[i], argv[i], sizeof *argv);
    O.standalone = O.no_vtime = O.no_defer = O.no_arena = O.no_overlay = O.no_pin = 1;
    O.log_every = 3600; O.hooks = g_sa_spec;
    GetModuleFileNameW(NULL, w, sizeof w / 2 - 1);
    narrow(w, p, sizeof p);
    dir_of(p, g_self_dir, sizeof g_self_dir);
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i], *v = i + 1 < argc ? argv[i + 1] : NULL;
        if (a[0] != '-') { if (pos) refuse("More than one path given: %s, %s\n\n%s", pos, a, USAGE); pos = a; continue; }
        if (!strcmp(a, "--help") || !strcmp(a, "-h")) { box(USAGE, MB_OK); ExitProcess(0); }
        if (!v) refuse("%s: unknown, or its value is missing.\n\n%s", a, USAGE);
        i++;
        if (!strcmp(a, "--run")) run = v;
        else if (!strcmp(a, "--frames")) O.frames = strtoul(v, 0, 0);
        else if (!strcmp(a, "--fault")) g_fault = v;
        else if (!strcmp(a, "--shot-every")) O.shot_every = strtoul(v, 0, 0);
        else if (!strcmp(a, "--log-every")) O.log_every = strtoul(v, 0, 0);
        else if (!strcmp(a, "--shot-at")) for (const char *q = v; *q && O.n_shot < 4096; ) { char *e; O.shot_at[O.n_shot++] = strtoul(q, &e, 0); if (*e != ',') break; q = e + 1; }
        else refuse("Unknown option %s\n\n%s", a, USAGE);
    }
    if (pos) full(pos, g_exe, sizeof g_exe); else read_ini(g_exe, sizeof g_exe);
    if (!*g_exe) snprintf(g_exe, sizeof g_exe, "%s", g_self_dir);
    if (is_dir(g_exe)) { snprintf(p, sizeof p, "%s\\" RH_EXE_NAME, g_exe); memcpy(g_exe, p, sizeof p); }
    dir_of(g_exe, g_gamedir_abs, sizeof g_gamedir_abs);
    /* the log: in the game's folder; not where no game is (a wrong path must leave nothing behind), nor where nothing can be written */
    if (run) full(run, g_run, sizeof g_run);
    else snprintf(g_run, sizeof g_run, "%s\\" FOLDER, g_gamedir_abs);
    if ((!run && !is_file(g_exe)) || !writable_dir(g_run)) {
        if (SHGetFolderPathW(NULL, CSIDL_LOCAL_APPDATA | CSIDL_FLAG_CREATE, NULL, 0, w) != S_OK) GetTempPathW(sizeof w / 2, w);
        narrow(w, p, sizeof p);
        snprintf(g_run, sizeof g_run, "%s\\" FOLDER, p);
        CreateDirectoryW(wide(g_run, w), NULL);
    }
    snprintf(g_logpath, sizeof g_logpath, "%s\\chantelise-standalone.log", g_run);
    O.exe = g_exe; O.gamedir = g_gamedir_abs; O.rundir = g_run;
}
static void verify(void)
{
    static uint8_t buf[1 << 16];
    char hex[65]; DWORD n; uint64_t total = 0; sha256_t s; wpath_t w;
    if (!is_file(g_exe))
        refuse("The game is not here:\n%s\n\nPut chantelise-standalone.exe into the folder of your copy of Chantelise, beside " RH_EXE_NAME
               " (Steam: right-click the game, Manage, Browse local files), or start it with the path of that folder.", g_exe);
    HANDLE f = CreateFileW(wide(g_exe, w), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (f == INVALID_HANDLE_VALUE) refuse("%s cannot be read (error %lu).", g_exe, GetLastError());
    sha_init(&s);
    while (ReadFile(f, buf, sizeof buf, &n, NULL) && n) { sha_add(&s, buf, n); total += n; }
    CloseHandle(f);
    sha_hex(&s, hex);
    rh_log("exe: %s, %llu bytes, sha256 %s\n", g_exe, (unsigned long long)total, hex);
    for (size_t i = 0; i < sizeof KNOWN / sizeof *KNOWN; i++) if (!strcmp(hex, KNOWN[i].sha)) { rh_log("exe: Chantelise 1.16, %s\n", KNOWN[i].what); return; }
    refuse("%s is not the version of the game this program can use.\n\nFound: %llu bytes, sha256\n%s\n\nWanted: the " RH_EXE_NAME " of the Steam release "
           "(version 1.16), unchanged, 35105280 bytes, sha256\n%s", g_exe, (unsigned long long)total, hex, KNOWN[0].sha);
}

/* ---- the two threads' turns ----
 * The game loads on a second thread while the first goes on drawing, and has no lock (docs/engine/system.md): its C runtime is the single-threaded one (one heap
 * made with HEAP_NO_SERIALIZE, one list of files), the archive's decoder keeps all its state in globals, so the original can break when both threads come to one
 * of them at once. Our trampoline has state of its own that is one per process. So here only one of the two runs the game's code at a time:
 *   - the main thread gives its turn away where it waits anyway: Sleep, WaitMessage, a message box, the window's own loops, and between two frames;
 *   - the loader gives it back at the next port function it enters once the main thread wants it, unless a function of the C runtime, of the archive's decoder,
 *     of D3DX's shader assembler or of its letters' caches is under way (rh_hooks.c hook_enter): those are never interrupted;
 *   - while the system reads an .x file for the loader (up to 1.4 s for a big map) the turn is lent: the main thread may take it, and the loader waits for it
 *     when it comes back. Nobody took it: nothing happened.
 * What one of them sees of the other is always something the original's threads could show each other too; what is left out is the broken part.
 * One loader at a time, in the order they were started (they share the handle at 0x9dc0f80 and the loader's stack). */
volatile LONG rh_main_waits;
static struct { CRITICAL_SECTION cs; CONDITION_VARIABLE cv; volatile DWORD owner; int depth, loader_waits; uint32_t loader_turns; int lent; uint32_t lends; } T;      /* lent: 1 to be had, 2 taken */
static CRITICAL_SECTION g_one_loader;
static double g_last_drop;                           /* when the main thread took its turn last */
static rh_ctx g_ctx[2];                              /* the main thread's, the loader's */
static volatile LONG g_loaders;
static char g_held_by[200], g_wait_for[200];         /* where the loader was when it gave the turn back; that of the longest wait */
static double g_wait_most, g_wait_all;               /* the main thread's waits during the present load */
static void turn_take(void)
{
    const DWORD me = GetCurrentThreadId();
    if (T.owner == me) { T.depth++; return; }
    const int loader = me != g_main_tid;
    const double t = now_ms();
    EnterCriticalSection(&T.cs);
    if (loader) T.loader_waits++; else rh_main_waits = 1;
    while ((T.owner != 0 && (loader || T.lent != 1)) || (loader && rh_main_waits)) SleepConditionVariableCS(&T.cv, &T.cs, INFINITE);
    if (!loader && T.owner != 0) { T.lent = 2; T.lends++; }
    if (loader) { T.loader_waits--; T.loader_turns++; } else rh_main_waits = 0;
    T.owner = me; T.depth = 1;
    LeaveCriticalSection(&T.cs);
    WakeAllConditionVariable(&T.cv);
    rh_ctx_load(&g_ctx[loader]);
    if (!loader) { g_last_drop = now_ms(); const double d = g_last_drop - t; g_wait_all += d; if (d > g_wait_most) { g_wait_most = d; memcpy(g_wait_for, g_held_by, sizeof g_wait_for); } }
}
static int turn_drop(void)                           /* whatever its depth; → the depth, for turn_back */
{
    const int d = T.depth;
    if (T.owner != GetCurrentThreadId()) return 0;
    if (GetCurrentThreadId() != g_main_tid) rh_hooks_where(g_held_by, sizeof g_held_by);
    rh_ctx_save(&g_ctx[GetCurrentThreadId() != g_main_tid]);
    EnterCriticalSection(&T.cs);
    T.depth = 0; T.owner = 0;
    LeaveCriticalSection(&T.cs);
    WakeAllConditionVariable(&T.cv);
    return d;
}
static void turn_back(int d) { if (d) { turn_take(); T.depth = d; } }
static int turn_lend(void)                           /* → the depth, for turn_regain; 0: nothing lent */
{
    if (GetCurrentThreadId() == g_main_tid || T.owner != GetCurrentThreadId() || rh_whole()) return 0;
    const int d = T.depth;
    rh_hooks_where(g_held_by, sizeof g_held_by);
    rh_ctx_save(&g_ctx[1]);
    EnterCriticalSection(&T.cs);
    T.lent = 1;
    LeaveCriticalSection(&T.cs);
    WakeAllConditionVariable(&T.cv);
    return d;
}
static void turn_regain(int d)
{
    if (!d) return;
    EnterCriticalSection(&T.cs);
    const int taken = T.lent == 2;
    T.lent = 0;
    LeaveCriticalSection(&T.cs);
    if (taken) { turn_take(); T.depth = d; }
}
static void turn_give(void) { if (T.depth > 1) T.depth--; else turn_drop(); }
int rh_my_turn(void) { return T.owner == GetCurrentThreadId(); }
void rh_loader_yield(void) { if (GetCurrentThreadId() != g_main_tid) turn_back(turn_drop()); }
/* once a turn of the main loop, while something is being loaded. No frame due: a millisecond is the loader's (the last 3 ms before a frame the pacer only looks at
 * the clock). A machine too slow for 60 frames a second has a frame due always and never sleeps (seen: 60 ms of work took 5.5 s): half as long as the main
 * thread has had it without a break is the loader's */
static void turn_offer(int idle)
{
    const double held = now_ms() - g_last_drop;
    if (!g_loaders || (!idle && held < 12)) return;
    const int d = turn_drop();
    Sleep(idle ? 1 : held > 50 ? 25 : (DWORD)(held / 2));
    turn_back(d);
}

/* the system's reader of .x files (d3dxof.dll): opening one and fetching its next object are its long calls. It has a heap of its own and calls nothing of the game's */
static void slot_patch(void **slot, void *fn, void **was);
static HRESULT (WINAPI *r_DirectXFileCreate)(void **);
static HRESULT (WINAPI *r_x_open)(void *, void *, DWORD, void **), (WINAPI *r_x_next)(void *, void **);
static HRESULT WINAPI my_x_next(void *e, void **data) { const int d = turn_lend(); const HRESULT r = r_x_next(e, data); turn_regain(d); return r; }
static HRESULT WINAPI my_x_open(void *x, void *source, DWORD how, void **e)
{
    const int d = turn_lend();
    const HRESULT r = r_x_open(x, source, how, e);
    turn_regain(d);
    if (r >= 0 && *e) slot_patch(&(*(void ***)*e)[3], (void *)my_x_next, (void **)&r_x_next);       /* IDirectXFileEnumObject::GetNextDataObject */
    return r;
}
static HRESULT WINAPI my_DirectXFileCreate(void **x)
{
    const HRESULT r = r_DirectXFileCreate(x);
    if (r >= 0 && *x) slot_patch(&(*(void ***)*x)[3], (void *)my_x_open, (void **)&r_x_open);       /* IDirectXFile::CreateEnumObject */
    return r;
}
typedef struct { LPTHREAD_START_ROUTINE fn; LPVOID arg; } job_t;
static LONG WINAPI crashed(EXCEPTION_POINTERS *e);
static int __cdecl loader_fault(EXCEPTION_RECORD *r, void *frame, CONTEXT *c, void *unused)
{
    (void)frame; (void)unused;
    if (!(r->ExceptionFlags & 6)) crashed(&(EXCEPTION_POINTERS){ r, c });      /* not while frames are being left */
    return 1;                                        /* ExceptionContinueSearch */
}
static uint32_t loader_body(void *p)                 /* on the loader's stack: the lowest frame of its chain, then the game's function */
{
    const job_t *j = p;
    volatile struct { void *before, *handler; } last = { (void *)-1, (void *)loader_fault };
    NT_TIB *tib = (NT_TIB *)NtCurrentTeb();
    tib->ExceptionList = (void *)&last;
    if (!strcmp(g_fault, "loader")) *g_nowhere = 1;
    const uint32_t r = ((uint32_t (__cdecl *)(void *))(void *)j->fn)(j->arg);
    tib->ExceptionList = (void *)-1;
    return r;
}
static DWORD WINAPI loader_thread(LPVOID p)
{
    const job_t j = *(job_t *)p;
    free(p);
    __asm__ volatile("fninit\n\tfldcw %0" : : "m"(*(const uint16_t[]){ 0x27f }));   /* what Windows starts a thread with */
    EnterCriticalSection(&g_one_loader);
    turn_take();
    const uint32_t f0 = g_frame; const double t = now_ms();
    g_wait_most = g_wait_all = 0;
    const DWORD r = rh_on_work_stack((void *)loader_body, (void *)&j);
    FILETIME ft[4] = { { 0 } };
    GetThreadTimes(GetCurrentThread(), &ft[0], &ft[1], &ft[2], &ft[3]);
    rh_log("loader %08x: %.0f ms (%lu of the processor), %u frames drawn meanwhile, the main thread waited %.0f ms for it, %.1f at most (before%s) (frame %u)\n",
           (uint32_t)(uintptr_t)j.fn, now_ms() - t, (ft[2].dwLowDateTime + ft[3].dwLowDateTime) / 10000, g_frame - f0, g_wait_all, g_wait_most, g_wait_for, g_frame);
    InterlockedDecrement(&g_loaders);
    turn_give();
    LeaveCriticalSection(&g_one_loader);
    return r;
}
static HANDLE WINAPI my_CreateThread(LPSECURITY_ATTRIBUTES sa, SIZE_T st, LPTHREAD_START_ROUTINE fn, LPVOID arg, DWORD fl, LPDWORD tid)
{
    job_t *j = malloc(sizeof *j);
    if (!j) return NULL;
    j->fn = fn; j->arg = arg;
    InterlockedIncrement(&g_loaders);
    HANDLE h = CreateThread(sa, st, loader_thread, j, fl, tid);
    if (!h) { rh_log("CreateThread failed (%lu)\n", GetLastError()); InterlockedDecrement(&g_loaders); free(j); }
    return h;
}
static VOID WINAPI my_Sleep(DWORD ms) { const int d = turn_drop(); Sleep(ms); turn_back(d); }
static BOOL WINAPI my_WaitMessage(void) { const int d = turn_drop(); const BOOL r = WaitMessage(); turn_back(d); return r; }
static int WINAPI my_MessageBoxA(HWND w, LPCSTR text, LPCSTR cap, UINT type)
{
    rh_log("the game says: [%s] %s (frame %u)\n", cap ? cap : "", text ? text : "", g_frame);
    const int d = turn_drop();
    const int r = MessageBoxA(w, text, cap, type);
    turn_back(d);
    return r;
}
static HWND g_cover;                                 /* full screen: the window over the monitor ("the device") */
static void cover_monitor(HWND w);
static void paint_bars(HDC dc);
/* the window procedure is called by the system, also from inside the calls above: it takes the turn first */
static LRESULT CALLBACK wndproc(HWND w, UINT m, WPARAM a, LPARAM b)
{
    if (w == g_cover && w) {
        if (m == WM_SETCURSOR && LOWORD(b) == HTCLIENT) { SetCursor(NULL); return TRUE; }
        if (m == WM_ERASEBKGND) { paint_bars((HDC)a); return 1; }
        if (m == WM_DISPLAYCHANGE) cover_monitor(w);
    }
    turn_take();
    const LRESULT r = ((WNDPROC)(uintptr_t)VA_WNDPROC)(w, m, a, b);
    turn_give();
    return r;
}
static ATOM WINAPI my_RegisterClassExA(const WNDCLASSEXA *c)
{
    WNDCLASSEXA k = *c;
    if ((uint32_t)(uintptr_t)k.lpfnWndProc == VA_WNDPROC) k.lpfnWndProc = wndproc;
    return RegisterClassExA(&k);
}
static LRESULT WINAPI my_DefWindowProcA(HWND w, UINT m, WPARAM a, LPARAM b)
{
    if (m != WM_SYSCOMMAND && m != WM_NCLBUTTONDOWN) return DefWindowProcA(w, m, a, b);
    const int d = turn_drop();                       /* moving, sizing, a menu: the system's own loop until the button is let go */
    const LRESULT r = DefWindowProcA(w, m, a, b);
    turn_back(d);
    return r;
}

/* ---- the rest of the system ---- */
static void quit(const char *why, UINT code)
{
    static int done;
    if (!done++) rh_log("RESULT status=ok reason=%s code=%u frame=%u wall_ms=%.0f\n", why, code, g_frame, now_ms());
    ExitProcess(code);
}
/* --fault: as the main thread's own, or one of the system's threads asking the filter it knows (what Direct3D's did) */
static DWORD WINAPI system_thread(LPVOID p)
{
    (void)p;
    for (int i = 0; i < 2000; i++) {
        EXCEPTION_RECORD r = { .ExceptionCode = 0xc0000005u }; CONTEXT c = { .ContextFlags = CONTEXT_FULL }; EXCEPTION_POINTERS e = { &r, &c };
        LPTOP_LEVEL_EXCEPTION_FILTER f = SetUnhandledExceptionFilter(NULL);
        SetUnhandledExceptionFilter(f);
        if (f) f(&e);
        if (i % 16 == 0) Sleep(1);
    }
    return 0;
}
static void *g_back[5];
static int __cdecl swallow(EXCEPTION_RECORD *r, void *frame, CONTEXT *c, void *unused) { (void)r; (void)frame; (void)c; (void)unused; __builtin_longjmp(g_back, 1); }
static __attribute__((noinline)) void swallowed(void)      /* a function of the game's faults, called by something of the system's that takes the fault and goes on */
{
    NT_TIB *tib = (NT_TIB *)NtCurrentTeb();
    void *was = tib->ExceptionList;
    volatile struct { void *before, *handler; } here = { was, (void *)swallow };
    if (!__builtin_setjmp(g_back)) { tib->ExceptionList = (void *)&here; ((LONG (WINAPI *)(void *))0x4ceba6u)(NULL); }
    ((NT_TIB *)NtCurrentTeb())->ExceptionList = here.before;
}
static void fault_now(void)
{
    if (!strcmp(g_fault, "main")) *g_nowhere = 1;
    if (!strcmp(g_fault, "window")) swallowed();
    if (!strcmp(g_fault, "system")) CloseHandle(CreateThread(NULL, 0, system_thread, NULL, 0, NULL));
}
static VOID WINAPI my_ExitProcess(UINT code) { quit("game-exit", code); }
static HMODULE WINAPI my_GetModuleHandleA(LPCSTR n) { return n ? GetModuleHandleA(n) : (HMODULE)(uintptr_t)RT_IMG_LO; }
/* what the system would tell the game: its path in the system's code page, with ? for a letter that has none */
static char g_exe_ansi[2 * MAX_PATH], g_cmdline[2 * MAX_PATH + 8];
static DWORD WINAPI my_GetModuleFileNameA(HMODULE h, LPSTR buf, DWORD n)
{
    if (h && h != (HMODULE)(uintptr_t)RT_IMG_LO) return GetModuleFileNameA(h, buf, n);
    snprintf(buf, n, "%s", g_exe_ansi);
    return (DWORD)strlen(buf);
}
static LPSTR WINAPI my_GetCommandLineA(void) { return g_cmdline; }
static HRESULT (WINAPI *r_DirectInput8Create)(HINSTANCE, DWORD, REFIID, LPVOID *, LPUNKNOWN);
static HRESULT WINAPI my_DirectInput8Create(HINSTANCE h, DWORD v, REFIID i, LPVOID *o, LPUNKNOWN u)
{
    (void)h;
    const HRESULT r = r_DirectInput8Create(GetModuleHandleA(NULL), v, i, o, u);
    if (r < 0) rh_log("DirectInput8Create = %08lx: no keyboard, no pad\n", (unsigned long)r);
    return r;
}
/* module 0 = the game's image, which the loader does not know: its resource directory is read here (type, name, first language) */
static const IMAGE_RESOURCE_DIRECTORY_ENTRY *res_entry(const uint8_t *root, uint32_t at, LPCSTR want)
{
    const IMAGE_RESOURCE_DIRECTORY *d = (const void *)(root + at);
    const IMAGE_RESOURCE_DIRECTORY_ENTRY *e = (const void *)(d + 1);
    const int named = d->NumberOfNamedEntries, n = named + d->NumberOfIdEntries, id = (uintptr_t)want < 0x10000;
    if (!want) return n ? e : NULL;
    for (int i = id ? named : 0; i < (id ? n : named); i++) {
        if (id) { if (e[i].Id == (WORD)(uintptr_t)want) return &e[i]; continue; }
        const IMAGE_RESOURCE_DIR_STRING_U *s = (const void *)(root + e[i].NameOffset);
        int k = 0;
        while (k < s->Length && want[k] && s->NameString[k] == (WCHAR)toupper((unsigned char)want[k])) k++;
        if (k == s->Length && !want[k]) return &e[i];
    }
    return NULL;
}
#define GAMES(m) (!(m) || (m) == (HMODULE)(uintptr_t)RT_IMG_LO)
static HRSRC WINAPI my_FindResourceA(HMODULE m, LPCSTR name, LPCSTR type)
{
    if (!GAMES(m)) return FindResourceA(m, name, type);
    const IMAGE_NT_HEADERS32 *nt = (const void *)(uintptr_t)(RT_IMG_LO + (uint32_t)((const IMAGE_DOS_HEADER *)(uintptr_t)RT_IMG_LO)->e_lfanew);
    const uint8_t *root = (const uint8_t *)(uintptr_t)(RT_IMG_LO + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_RESOURCE].VirtualAddress);
    const IMAGE_RESOURCE_DIRECTORY_ENTRY *e = res_entry(root, 0, type);
    if (e && (e = res_entry(root, e->OffsetToDirectory, name)) && (e = res_entry(root, e->OffsetToDirectory, NULL))) return (HRSRC)(root + e->OffsetToData);
    SetLastError(ERROR_RESOURCE_NAME_NOT_FOUND);
    return NULL;
}
static HGLOBAL WINAPI my_LoadResource(HMODULE m, HRSRC r) { return GAMES(m) && r ? (HGLOBAL)(uintptr_t)(RT_IMG_LO + ((const IMAGE_RESOURCE_DATA_ENTRY *)r)->OffsetToData) : LoadResource(m, r); }
static DWORD WINAPI my_SizeofResource(HMODULE m, HRSRC r) { return GAMES(m) && r ? ((const IMAGE_RESOURCE_DATA_ENTRY *)r)->Size : SizeofResource(m, r); }
static INT_PTR WINAPI my_DialogBoxParamA(HINSTANCE h, LPCSTR t, HWND p, DLGPROC f, LPARAM a) { return DialogBoxParamA(h ? h : (HINSTANCE)(uintptr_t)RT_IMG_LO, t, p, f, a); }
void rh_product_cpuid(uint32_t leaf, uint32_t r[4])
{
    __asm__ volatile("cpuid" : "=a"(r[0]), "=b"(r[1]), "=c"(r[2]), "=d"(r[3]) : "a"(leaf), "c"(0));
    if (leaf == 1 && !(r[3] & 0x04000000u)) r[3] &= ~0x02000000u;   /* SSE without SSE2 */
    if (leaf == 0x80000001u) r[3] &= ~0xc0000000u;   /* 3DNow! */
}
static BOOL WINAPI my_IsProcessorFeaturePresent(DWORD f) { return f == 6 || f == 7 ? FALSE : IsProcessorFeaturePresent(f); }   /* SSE (asked only without SSE2), 3DNow! */

/* once a turn of the main loop */
static BOOL WINAPI my_PeekMessageA(LPMSG m, HWND w, UINT lo, UINT hi, UINT how)
{
    static uint32_t drawn, told; static int hooked;
    static double t;
    if (GetCurrentThreadId() == g_main_tid) {
        if (!hooked && (O.n_shot || O.shot_every)) hooked = rh_present_hook();
        turn_offer(g_frame == drawn);
        if (*g_fault && g_frame == 60) { fault_now(); if (strcmp(g_fault, "loader")) g_fault = ""; }
        drawn = g_frame;
        if (O.log_every && g_frame - told >= O.log_every) {
            uint16_t cw; __asm__ volatile("fnstcw %0" : "=m"(cw));
            const double n = now_ms();
            rh_log("frame %u scene=%d map=%d %.2f fps cw=%04x\n", g_frame, (int)G32(DAT_SCENE), (int)G32(0x9b272dcu), (g_frame - told) * 1000.0 / (n - t), cw);
            if (g_loaders) rh_log("  the loader, %u turns:%s\n", T.loader_turns, g_held_by);
            told = g_frame; t = n;
        }
        if (O.frames && g_frame >= O.frames) quit("frames", 0);
    }
    return PeekMessageA(m, w, lo, hi, how);
}
void rh_product_present(void)
{
    int now = O.shot_every && g_frame % O.shot_every == 0;
    for (int i = 0; i < O.n_shot; i++) now |= O.shot_at[i] == g_frame;
    char tag[32];
    snprintf(tag, sizeof tag, "f%06u", g_frame);
    if (now) rh_shot_arm(tag);
}

/* ---- errors ----
 * A fault nobody takes ends in crashed(): on the main thread by the C runtime's frame around WinMain (src/crt_start.c), which asks UnhandledExceptionFilter; on the
 * loader's by the frame loader_body() puts under it. The original leaves both to Windows, which since Windows 8 ends the program without a word.
 * The filter the game registers (0x4ceba6) is another matter: the system calls it on any thread, its own too, and may go on afterwards. The original's says "not mine"
 * to all but its own C++ exceptions. Ours would run on a trampoline that belongs to the thread at work: on 2026-12-23 a fault on a thread of Direct3D's left its
 * frame in the main thread's list. So the system gets not_mine(), which touches nothing. What becomes of the fault is the system's affair, as in the original. */
static LPTOP_LEVEL_EXCEPTION_FILTER g_filter;
static LONG WINAPI not_mine(EXCEPTION_POINTERS *e)
{
    static volatile LONG n;
    if (InterlockedIncrement(&n) <= 8) rh_log("the system asks about exception %08lx at %08lx (thread %lu%s): left to it\n", e->ExceptionRecord->ExceptionCode, (unsigned long)e->ContextRecord->Eip,
                                              GetCurrentThreadId(), GetCurrentThreadId() == g_main_tid ? ", the main one" : "");
    return EXCEPTION_CONTINUE_SEARCH;
}
static LPTOP_LEVEL_EXCEPTION_FILTER WINAPI my_SetUnhandledExceptionFilter(LPTOP_LEVEL_EXCEPTION_FILTER f)
{
    LPTOP_LEVEL_EXCEPTION_FILTER was = g_filter;
    g_filter = f;
    return was;                                      /* none at the start, as in the original */
}

static LONG WINAPI crashed(EXCEPTION_POINTERS *e)
{
    char b[256], st[320] = ""; size_t so = 0;
    const CONTEXT *c = e->ContextRecord;
    const uint32_t lo = 0x101000u, hi = RT_IMG_LO, *sp = (const uint32_t *)(uintptr_t)c->Esp, *top = (const uint32_t *)((NT_TIB *)NtCurrentTeb())->StackBase;
    for (int i = 0, k = 0; i < 2000 && k < 24 && sp + i < top; i++) if (sp[i] >= lo && sp[i] < hi) { so += (size_t)snprintf(st + so, sizeof st - so, " %x", sp[i]); k++; }
    rh_log("crash: ours on the stack:%s\n", st);
    snprintf(b, sizeof b, "The game crashed: exception %08lx at %08lx, frame %u. What was not saved is lost.", e->ExceptionRecord->ExceptionCode, (unsigned long)c->Eip, g_frame);
    rh_product_fatal(b);
    return EXCEPTION_EXECUTE_HANDLER;
}

/* ---- the device ----
 * Full screen the game asks for R5G6B5 and nothing else (0x464c90), goes on without a device when that is refused, and crashes at its first texture: every card of today
 * refuses. In 32 bits Direct3D 8 on Windows 11 sometimes jumps to 0 on a thread of its own while it takes the screen, and the program is gone (2026-12-23, cutestation;
 * docs/findings/product-windows.md). So full screen here is a window without a frame over the whole monitor: the display's mode stays, no device is lost by Alt+Tab,
 * nothing of that runs. The picture keeps the size chosen in chante.ini and is stretched to 4 : 3 by Present. The change is made in the game's own
 * D3DPRESENT_PARAMETERS (0x9e6dc48), which Reset takes again. */
typedef HRESULT (WINAPI *create_device_t)(IDirect3D8 *, UINT, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS *, IDirect3DDevice8 **);
typedef HRESULT (WINAPI *present_t)(IDirect3DDevice8 *, const RECT *, const RECT *, HWND, const RGNDATA *);
static create_device_t r_create_device;
static present_t r_present;
static void slot_patch(void **slot, void *fn, void **was)
{
    DWORD old;
    if (*slot == fn) return;
    VirtualProtect(slot, sizeof *slot, PAGE_READWRITE, &old);
    *was = *slot; *slot = fn;
    VirtualProtect(slot, sizeof *slot, old, &old);
}
static void cover_monitor(HWND w)
{
    MONITORINFO m = { .cbSize = sizeof m };
    if (!GetMonitorInfoA(MonitorFromWindow(w, MONITOR_DEFAULTTOPRIMARY), &m)) return;
    SetWindowPos(w, HWND_TOP, m.rcMonitor.left, m.rcMonitor.top, m.rcMonitor.right - m.rcMonitor.left, m.rcMonitor.bottom - m.rcMonitor.top, SWP_FRAMECHANGED | SWP_NOACTIVATE);
    InvalidateRect(w, NULL, TRUE);
}
static int picture_at(RECT *c)                       /* 4 : 3, as large as fits, in the middle */
{
    if (!GetClientRect(g_cover, c) || c->right <= 0 || c->bottom <= 0) return 0;
    const LONG wide = c->right * 3 > c->bottom * 4 ? c->bottom * 4 / 3 : c->right, high = c->right * 3 > c->bottom * 4 ? c->bottom : c->right * 3 / 4;
    c->left = (c->right - wide) / 2; c->top = (c->bottom - high) / 2; c->right = c->left + wide; c->bottom = c->top + high;
    return 1;
}
static void paint_bars(HDC dc)                       /* black beside the picture, never over it: that would be a black flash until the next frame */
{
    RECT all, p;
    GetClientRect(g_cover, &all);
    const int kept = SaveDC(dc);
    if (r_present && picture_at(&p)) ExcludeClipRect(dc, p.left, p.top, p.right, p.bottom);
    FillRect(dc, &all, GetStockObject(BLACK_BRUSH));
    RestoreDC(dc, kept);
}
static HRESULT WINAPI my_present(IDirect3DDevice8 *d, const RECT *from, const RECT *to, HWND w, const RGNDATA *r)
{
    RECT c;
    if (g_cover && !to && picture_at(&c)) to = &c;
    return r_present(d, from, to, w, r);
}
static HRESULT WINAPI my_create_device(IDirect3D8 *d, UINT adapter, D3DDEVTYPE type, HWND w, DWORD how, D3DPRESENT_PARAMETERS *pp, IDirect3DDevice8 **out)
{
    D3DDISPLAYMODE m;
    if (!pp->Windowed && d->lpVtbl->GetAdapterDisplayMode(d, adapter, &m) >= 0) {
        pp->Windowed = TRUE; pp->BackBufferFormat = m.Format; pp->SwapEffect = D3DSWAPEFFECT_COPY;      /* the one that takes a rectangle to stretch to */
        pp->FullScreen_RefreshRateInHz = 0; pp->FullScreen_PresentationInterval = 0;
        g_cover = w;
        SetMenu(w, NULL);                            /* the picture lay over it */
        cover_monitor(w);
        rh_log("full screen: a window over the monitor (%ux%u, format %d), the picture %ux%u\n", m.Width, m.Height, (int)m.Format, pp->BackBufferWidth, pp->BackBufferHeight);
    }
    const HRESULT r = r_create_device(d, adapter, type, w, how, pp, out);
    if (r >= 0 && g_cover) slot_patch(&(*(void ***)*out)[15], (void *)my_present, (void **)&r_present);
    if (r < 0) rh_log("CreateDevice(flags %02lx) = %08lx\n", (unsigned long)how, (unsigned long)r);
    if (r < 0 && how == D3DCREATE_SOFTWARE_VERTEXPROCESSING) {       /* the last the game tries */
        char b[256];
        snprintf(b, sizeof b, "Direct3D gives no picture (%ux%u, error %08lx).\n\nIn chante.ini, screen=0..3 chooses another size.", pp->BackBufferWidth, pp->BackBufferHeight, (unsigned long)r);
        rh_product_fatal(b);
    }
    return r;
}
static IDirect3D8 *(WINAPI *r_Direct3DCreate8)(UINT);
static IDirect3D8 *WINAPI my_Direct3DCreate8(UINT v)
{
    IDirect3D8 *d = r_Direct3DCreate8(v);
    if (!d) { rh_log("Direct3DCreate8: none\n"); return d; }
    slot_patch(&(*(void ***)d)[15], (void *)my_create_device, (void **)&r_create_device);       /* IDirect3D8::CreateDevice */
    return d;
}

static void install(void)
{
    static const struct { const char *name; void *fn; } k[] = {
        { "GetModuleHandleA", my_GetModuleHandleA }, { "GetModuleFileNameA", my_GetModuleFileNameA }, { "GetCommandLineA", my_GetCommandLineA },
        { "FindResourceA", my_FindResourceA }, { "LoadResource", my_LoadResource }, { "SizeofResource", my_SizeofResource }, { "DialogBoxParamA", my_DialogBoxParamA }, { "IsProcessorFeaturePresent", my_IsProcessorFeaturePresent },
        { "CreateThread", my_CreateThread }, { "Sleep", my_Sleep }, { "WaitMessage", my_WaitMessage }, { "PeekMessageA", my_PeekMessageA },
        { "MessageBoxA", my_MessageBoxA }, { "RegisterClassExA", my_RegisterClassExA }, { "DefWindowProcA", my_DefWindowProcA },
        { "ExitProcess", my_ExitProcess }, { "UnhandledExceptionFilter", crashed },
        { "SetUnhandledExceptionFilter", my_SetUnhandledExceptionFilter } };
    for (size_t i = 0; i < sizeof k / sizeof *k; i++) iat_override(k[i].name, k[i].fn);
    r_DirectXFileCreate = iat_lookup("DirectXFileCreate");
    iat_override("DirectXFileCreate", my_DirectXFileCreate);
    r_Direct3DCreate8 = iat_lookup("Direct3DCreate8");
    iat_override("Direct3DCreate8", my_Direct3DCreate8);
    r_DirectInput8Create = iat_lookup("DirectInput8Create");
    iat_override("DirectInput8Create", my_DirectInput8Create);
    char p[RH_PATH + 32]; wpath_t w;
    snprintf(p, sizeof p, "%s\\" RH_EXE_NAME, g_gamedir_abs);
    if (!WideCharToMultiByte(CP_ACP, 0, wide(p, w), -1, g_exe_ansi, sizeof g_exe_ansi, NULL, NULL)) snprintf(g_exe_ansi, sizeof g_exe_ansi, "%s", RH_EXE_NAME);
    snprintf(g_cmdline, sizeof g_cmdline, "\"%s\"", g_exe_ansi);
}

/* rh_hooks.c's shadow half is compiled in and never reached: every row is a replaced one here (rh_hooks_install refuses others) */
static void none(void) { rh_fatal("a comparison in the product"); }
int rh_fs_pre(void) { none(); return 0; }
int rh_fs_post(void (*port)(void *), void *u, char *why, size_t n) { (void)port; (void)u; (void)why; (void)n; none(); return 0; }
uint32_t rh_handles_next(void) { return 0; }
uint32_t rh_dev_events(void) { return 0; }
uint32_t g_va_input = VA_INPUT, g_va_tick = VA_TICK;
volatile int chf_mut;                                /* tools/port/mutate.py builds this exe too, with planted changes in src/: always 0, none is on */

int main(void)
{
    wpath_t w;
    QueryPerformanceFrequency(&g_qf); QueryPerformanceCounter(&g_t0);
    g_main_tid = GetCurrentThreadId();
    paths();
    g_log = stdout;
    g_logf = rh_fopen(g_logpath, "w");
    verify();
    if (!SetCurrentDirectoryW(wide(g_gamedir_abs, w))) refuse("The folder of the game cannot be entered:\n%s", g_gamedir_abs);
    InitializeCriticalSection(&T.cs); InitializeCriticalSection(&g_one_loader); InitializeConditionVariable(&T.cv);
    AddVectoredExceptionHandler(0, flush_veh);
    SetUnhandledExceptionFilter(not_mine);
    retail_image_t img;
    if (retail_map(g_exe, &img, 1, 1)) refuse("The data of %s cannot be mapped.", g_exe);
    if (img.n_imports_stubbed) refuse("%d of the system functions the game needs are missing (DirectX 8 / 9?).", img.n_imports_stubbed);
    rh_stacks_init();
    rh_ctx_new(&g_ctx[0]); rh_ctx_new(&g_ctx[1]);
    turn_take();
    install();
    rh_hooks_install();
    rh_sa_install(g_exe, &img);
    rh_log("game %s, log %s\n", g_gamedir_abs, g_run);
    __asm__ volatile("fninit\n\tfldcw %0" : : "m"(*(const uint16_t[]){ 0x27f }));
    rh_on_main_stack((void *)(uintptr_t)VA_START, NULL);
    quit("entry-returned", 0);
    return 0;
}
