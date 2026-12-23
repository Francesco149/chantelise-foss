/* rh_sa.c — the standalone (plan 0.10; forked from DioramaEngine's rh_sa.c 2026-12-08, OpenSummoners' recipe).
 *
 * --standalone: retail_map(…, data_only) copies the PE headers + the non-code sections only; the code range is INT3
 *   (0xCC) but for a 5-byte `jmp rel32` at the entry of every replace hook of the spec (rh_hooks.c → rh_sa_thunk): calls
 *   by address and the port's gates land on a port through them. Anything else in the code range = INT3 → sa_veh:
 *   "STANDALONE-HIT va=… ret=… caller=… frame=…", FATAL. Before the first instruction: the seal (image RW, never
 *   executable; the code range RX; DEP asked) and <run>\standalone_audit.txt (ranges copied / CODE-not-copied, every thunk,
 *   int3 vs other bytes, no 16-byte window of retail code present, exec outside the code range, verdict).
 *
 * --standalone-lib: the same with retail's static libraries (RT_LIB_LO .. the end of .text) put back: every byte of the GAME's code is INT3, so a run
 *   that passes proves the game part of the port on its own (start-up, window procedure, threads, pointers into code) before D3DX is ported.
 *   --funcs FILE with a "k" behind a line ("va size k") = still retail's; every other function of the libraries is INT3 too: the ported ones (their
 *   entries jump to the port) and those nobody is said to reach. rhost.py writes it from tools/rhost/still_retail.tsv. An empty list = --standalone.
 *
 * --standalone-survey --funcs FILE ("va size" lines: IDA's entries): the worklist in one pass. Retail's whole image runs
 *   (a hybrid run: the same hooks, replace mode, + the standalone's entry thunks) and EVERY other entry of FILE traps: a hit
 *   is counted (first frame, caller kind, return addresses), its byte put back for one single-stepped instruction, then
 *   re-armed, up to --survey-cap hits (default 1000), then left off. Caller kinds: gate (a port's retail call gate), port
 *   (host / port code calling a retail VA directly: rhost's own tick call into the pacer, the CRT entry), retail (reached
 *   under an unported retail caller), stub (rhost's thunk pages), sys (a system DLL calling back: WndProc). → survey.txt.
 *   The traps' exception frames land below ESP on retail's stack: a diagnostic run, not a parity one. */
#include "rhost.h"

int rh_sa_counting;
static volatile uint32_t g_gate_last;            /* the last gate's target: a hit there with a host return = "gate" */
void rh_sa_gate(uint32_t fn) { g_gate_last = fn; }

/* ---- IDA's function entries ---- */
typedef struct { uint32_t va, size; int kept; } sa_fn_t;   /* kept: still retail's (--standalone-lib) */
static sa_fn_t *g_fn; static int g_nfn;
static int fn_cmp(const void *a, const void *b) { uint32_t x = ((const sa_fn_t *)a)->va, y = ((const sa_fn_t *)b)->va; return x < y ? -1 : x > y; }
static void funcs_load(void)
{
    static int done;
    if (done || !O.funcs) return;
    done = 1;
    char path[RH_PATH + 64];   /* relative = in the run dir (rhost.py writes it there) */
    if (strchr(O.funcs, ':') || O.funcs[0] == '\\' || O.funcs[0] == '/') snprintf(path, sizeof path, "%s", O.funcs);
    else snprintf(path, sizeof path, "%s\\%s", O.rundir, O.funcs);
    FILE *f = fopen(path, "r");
    if (!f) rh_fatal("--funcs %s: cannot open", path);
    int cap = 8192; g_fn = malloc(cap * sizeof *g_fn);
    unsigned va, sz; char line[128], what;
    while (fgets(line, sizeof line, f)) {
        int k = sscanf(line, "%x %u %c", &va, &sz, &what);
        if (k < 1) continue;
        if (k < 2) sz = 0;
        if (g_nfn == cap) { cap *= 2; g_fn = realloc(g_fn, cap * sizeof *g_fn); }
        g_fn[g_nfn].va = va; g_fn[g_nfn].kept = k == 3 && what == 'k'; g_fn[g_nfn++].size = sz;
    }
    fclose(f);
    qsort(g_fn, (size_t)g_nfn, sizeof *g_fn, fn_cmp);
}
static int fn_find(uint32_t va)
{
    int lo = 0, hi = g_nfn - 1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (g_fn[m].va == va) return m; if (g_fn[m].va < va) lo = m + 1; else hi = m - 1; }
    return -1;
}

/* ---- --standalone-lib ---- */
static uint32_t code_hi(void) { return O.sa_lib ? RT_LIB_LO : RT_TEXT_LO + RT_TEXT_SZ; }   /* the end of the range that must hold no retail code */
/* is va in a function of the libraries that was taken out? */
static int taken_out(uint32_t va)
{
    if (!O.sa_lib || va < RT_LIB_LO) return 0;
    int lo = 0, hi = g_nfn - 1, at = -1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (g_fn[m].va <= va) { at = m; lo = m + 1; } else hi = m - 1; }
    return at >= 0 && va < g_fn[at].va + g_fn[at].size && !g_fn[at].kept;
}
static int in_thunk(uint32_t va);
static int g_nkept; static uint32_t g_kept, g_out;            /* the libraries: functions kept, their bytes, bytes taken out */
void rh_sa_lib(const char *exe_abs)
{
    FILE *f = fopen(exe_abs, "rb");
    if (!f) rh_fatal("--standalone-lib: cannot read %s", exe_abs);
    IMAGE_DOS_HEADER dos; IMAGE_NT_HEADERS32 nt; IMAGE_SECTION_HEADER s; int done = 0;
    if (fread(&dos, 1, sizeof dos, f) != sizeof dos || fseek(f, dos.e_lfanew, SEEK_SET) || fread(&nt, 1, sizeof nt, f) != sizeof nt) rh_fatal("--standalone-lib: bad exe");
    fseek(f, dos.e_lfanew + 24 + nt.FileHeader.SizeOfOptionalHeader, SEEK_SET);
    for (int i = 0; i < nt.FileHeader.NumberOfSections && !done; i++) {
        if (fread(&s, 1, sizeof s, f) != sizeof s) break;
        const uint32_t va = RT_IMG_LO + s.VirtualAddress;
        if (va > RT_LIB_LO || va + s.SizeOfRawData < RT_TEXT_LO + RT_TEXT_SZ) continue;
        const uint32_t n = RT_TEXT_LO + RT_TEXT_SZ - RT_LIB_LO;
        fseek(f, s.PointerToRawData + (RT_LIB_LO - va), SEEK_SET);
        done = fread((void *)(uintptr_t)RT_LIB_LO, 1, n, f) == n;
    }
    fclose(f);
    if (!done) rh_fatal("--standalone-lib: the libraries' code is not where it should be");
    funcs_load();
    for (int i = 0; i < g_nfn; i++) {
        const uint32_t va = g_fn[i].va, n = g_fn[i].size;
        if (va < RT_LIB_LO || va + n > RT_TEXT_LO + RT_TEXT_SZ) continue;
        if (g_fn[i].kept) { g_nkept++; g_kept += n; }
        else { memset((void *)(uintptr_t)va, 0xCC, n); g_out += n; }
    }
    rh_log("standalone: of the static libraries %08x..%08x %d functions, %u bytes, are retail's; %u bytes taken out\n", RT_LIB_LO, RT_TEXT_LO + RT_TEXT_SZ, g_nkept, g_kept, g_out);
}

/* ---- the entry thunks ---- */
#define SA_MAX 8192
typedef struct { uint32_t va; void *to; const char *name; } sa_thunk_t;
static sa_thunk_t g_sa[SA_MAX]; static int g_nsa;
void rh_sa_thunk(uint32_t va, void *to, const char *name)
{
    funcs_load();
    for (int i = 0; i < g_nsa; i++)
        if (g_sa[i].va == va) {
            if (g_sa[i].to != to) rh_fatal("standalone: hooks %s and %s share the entry %08x", g_sa[i].name, name, va);
            return;
        }
    if (va < RT_TEXT_LO || va + 5 > RT_TEXT_LO + RT_TEXT_SZ) rh_fatal("standalone: %s at %08x is outside the code range", name, va);
    if (g_nsa == SA_MAX) rh_fatal("standalone: more than %d thunks", SA_MAX);
    int k = fn_find(va);
    if (k >= 0 && g_fn[k].size && g_fn[k].size < 5) rh_log("standalone: WARNING the thunk of %s overruns its %u-byte function %08x\n", name, g_fn[k].size, va);
    uint8_t *e = (uint8_t *)(uintptr_t)va;
    e[0] = 0xE9; *(int32_t *)(e + 1) = (int32_t)((uint32_t)(uintptr_t)to - (va + 5));
    g_sa[g_nsa].va = va; g_sa[g_nsa].to = to; g_sa[g_nsa++].name = name;
}
/* functions with no room for a jump (another one starts within 5 bytes), reached through pointers: our own few bytes stand there. The port's C of them is what the
 * probes compare; a caller of ours that sees such a pointer may also skip the call */
static const struct { uint32_t va; uint8_t n, code[4]; const char *name; } SMALL[] = {
    { 0x483c8eu, 3, { 0x89, 0xc8, 0xc3 }, "dx_no_constructor" },     /* mov eax, ecx; ret */
    { 0x49a85cu, 1, { 0xc3 }, "dx_jpeg_nothing" },                   /* ret */
};
#define N_SMALL ((int)(sizeof SMALL / sizeof SMALL[0]))
/* only the way out of the program comes here (rhost ends its runs before): an empty function WinMain calls, and the destructors of static objects that exit() runs. They do
 * nothing, or put a vtable's address into slots nobody reads again (tools/port/no_row.tsv): a ret of ours */
static const uint32_t RETS[] = {
    0x4303e0u,
    0x45f530u, 0x45f590u, 0x45f5f0u, 0x45a950u, 0x45a9b0u, 0x45aa00u, 0x45aa50u, 0x45d5a0u, 0x45d5e0u, 0x45d620u, 0x45d660u, 0x45d6a0u, 0x45d6e0u,
    0x45d720u, 0x45d760u, 0x45d7a0u, 0x45d7e0u, 0x45d820u, 0x45d860u, 0x45d8a0u, 0x45d8e0u, 0x45d920u, 0x45d960u, 0x45d9a0u, 0x45d9f0u, 0x45da50u,
    0x45daa0u, 0x45daf0u, 0x45db50u, 0x45dbb0u, 0x45dc00u, 0x45dc40u, 0x45dc80u, 0x45dcc0u, 0x45dd00u, 0x45dd40u, 0x45dd80u, 0x45ddc0u, 0x45de00u,
    0x45de40u, 0x45de80u, 0x45dec0u, 0x45df00u, 0x45df40u, 0x45df80u, 0x45dfc0u, 0x45e000u, 0x45e040u, 0x45e080u, 0x45e0c0u, 0x45e110u, 0x45e170u,
};
#define N_RETS ((int)(sizeof RETS / sizeof RETS[0]))
static int in_small(uint32_t va)
{
    for (int i = 0; i < N_SMALL; i++) if (va >= SMALL[i].va && va < SMALL[i].va + SMALL[i].n) return 1;
    for (int i = 0; i < N_RETS; i++) if (va == RETS[i]) return 1;
    return 0;
}
static int sa_cmp(const void *a, const void *b) { uint32_t x = ((const sa_thunk_t *)a)->va, y = ((const sa_thunk_t *)b)->va; return x < y ? -1 : x > y; }
void rh_sa_thunks_done(void)
{
    qsort(g_sa, (size_t)g_nsa, sizeof *g_sa, sa_cmp);
    for (int i = 1; i < g_nsa; i++)
        if (g_sa[i].va - g_sa[i - 1].va < 5)
            rh_fatal("standalone: thunks %s %08x / %s %08x overlap", g_sa[i - 1].name, g_sa[i - 1].va, g_sa[i].name, g_sa[i].va);
    for (int k = 0; O.standalone && k < N_SMALL; k++) {
        for (int i = 0; i < g_nsa; i++)
            if (g_sa[i].va < SMALL[k].va + SMALL[k].n && SMALL[k].va < g_sa[i].va + 5) rh_fatal("standalone: %s has no room beside the thunk of %s", SMALL[k].name, g_sa[i].name);
        memcpy((void *)(uintptr_t)SMALL[k].va, SMALL[k].code, SMALL[k].n);
    }
    for (int k = 0; O.standalone && k < N_RETS; k++) {
        if (in_thunk(RETS[k])) rh_fatal("standalone: %08x is ported: take it out of RETS", RETS[k]);
        *(uint8_t *)(uintptr_t)RETS[k] = 0xC3;
    }
    rh_log("standalone: %d entry thunks into port code\n", g_nsa);
}
static int in_thunk(uint32_t va)
{
    int lo = 0, hi = g_nsa - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        if (va >= g_sa[m].va && va < g_sa[m].va + 5) return 1;
        if (g_sa[m].va < va) lo = m + 1; else hi = m - 1;
    }
    return 0;
}

/* ---- the caller of a trapped entry ---- */
static uint32_t g_host_lo, g_host_hi;            /* rhost.exe's own .text (port + host code) */
static void host_range(void)
{
    if (g_host_hi) return;
    uint8_t *b = (uint8_t *)GetModuleHandleA(NULL);
    IMAGE_NT_HEADERS32 *nt = (void *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++)
        if (!memcmp(s[i].Name, ".text", 6)) { g_host_lo = (uint32_t)(uintptr_t)b + s[i].VirtualAddress; g_host_hi = g_host_lo + s[i].Misc.VirtualSize; }
}
enum { K_GATE = 1, K_PORT = 2, K_RETAIL = 4, K_STUB = 8, K_SYS = 16 };
static const char *const KNAME[] = { "gate", "port", "retail", "stub", "sys" };
#define NKIND 5
static int caller_kind(uint32_t at, uint32_t ret)
{
    if (ret >= RT_TEXT_LO && ret < RT_TEXT_LO + RT_TEXT_SZ) return K_RETAIL;
    if (ret >= g_host_lo && ret < g_host_hi) return at == g_gate_last ? K_GATE : K_PORT;
    MEMORY_BASIC_INFORMATION mi;
    if (VirtualQuery((void *)(uintptr_t)ret, &mi, sizeof mi) && mi.Type == MEM_PRIVATE && (mi.Protect & 0xf0)) return K_STUB;   /* rhost's code pages */
    return K_SYS;
}
static const char *kind_name(int k) { for (int i = 0; i < NKIND; i++) if (k == 1 << i) return KNAME[i]; return "?"; }

/* ---- --standalone: the trap, the seal, the audit ---- */
static LONG CALLBACK sa_veh(EXCEPTION_POINTERS *e)
{
    uint32_t code = e->ExceptionRecord->ExceptionCode, at = (uint32_t)(uintptr_t)e->ExceptionRecord->ExceptionAddress;
    if (code == EXCEPTION_BREAKPOINT && ((at >= RT_TEXT_LO && at < code_hi()) || taken_out(at))) {   /* any other INT3 of the libraries (--standalone-lib): the cpuid pin's */
        uint32_t ret = *(uint32_t *)(uintptr_t)e->ContextRecord->Esp;
        rh_log("STANDALONE-HIT va=%08x ret=%08x caller=%s frame=%u\n", at, ret, kind_name(caller_kind(at, ret)), g_frame);
        rh_fatal("standalone: the game reached retail code at %08x (no port for it yet; return address %08x, %s) frame %u",
                 at, ret, kind_name(caller_kind(at, ret)), g_frame);
    }
    if (code == EXCEPTION_ACCESS_VIOLATION && e->ExceptionRecord->ExceptionInformation[0] == 8 && at >= RT_IMG_LO && at < RT_IMG_HI)
        rh_fatal("standalone: execution of mapped game DATA at %08x (DEP) frame %u", at, g_frame);
    return EXCEPTION_CONTINUE_SEARCH;
}
/* DirectInput's library put two tables of data into the code section: the objects of its keyboard and its joystick format (c_dfDIKeyboard 0x4d61bc, c_dfDIJoystick2
 * 0x4d5fb4 point at them). They are read from the file into memory of their own and the formats are pointed there; every row must be one ({GUID in .rdata or 0,
 * offset, type, flags}), so nothing else can come this way. The headless devices never look at them. */
static const struct { uint32_t format, at, rows, size; } TABLES[] = { { 0x4d61bcu, 0x47eb60u, 256, 256 }, { 0x4d5fb4u, 0x47e120u, 164, 272 } };
#define N_TABLES ((int)(sizeof TABLES / sizeof TABLES[0]))
static uint32_t *g_table[N_TABLES];
static void tables_load(const char *exe_abs)
{
    uint8_t head[4096];
    FILE *f = fopen(exe_abs, "rb");
    if (!f || fread(head, 1, sizeof head, f) != sizeof head) rh_fatal("standalone: cannot read %s", exe_abs);
    const IMAGE_NT_HEADERS32 *nt = (void *)(head + ((IMAGE_DOS_HEADER *)head)->e_lfanew);
    const IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);      /* .text */
    for (int k = 0; k < N_TABLES; k++) {
        uint32_t *t = g_table[k] = malloc(16 * TABLES[k].rows), *format = (uint32_t *)(uintptr_t)TABLES[k].format;
        fseek(f, (long)(s->PointerToRawData + TABLES[k].at - RT_IMG_LO - s->VirtualAddress), SEEK_SET);
        if (!t || fread(t, 16, TABLES[k].rows, f) != TABLES[k].rows || format[4] != TABLES[k].rows || format[5] != TABLES[k].at) rh_fatal("standalone: no DirectInput format at %08x", TABLES[k].format);
        for (uint32_t i = 0; i < TABLES[k].rows; i++)
            if ((t[4 * i] != 0 && (t[4 * i] < 0x4d1000u || t[4 * i] >= RT_DATA_LO)) || t[4 * i + 1] >= TABLES[k].size || (t[4 * i + 2] & 0x7f000000u) != 0 || t[4 * i + 3] > 0x800u)
                rh_fatal("standalone: row %u of the table at %08x is none", i, TABLES[k].at);
        format[5] = (uint32_t)(uintptr_t)t;
    }
    fclose(f);
}
static char g_audit[RH_PATH + 64];
static FILE *g_auditf;                               /* open while the seal writes its 1,300 lines: opening the file for each took the product 0.2 s */
static void sa_audit(const char *fmt, ...)
{
    FILE *f = g_auditf ? g_auditf : fopen(g_audit, "a");
    if (!f) return;
    va_list ap; va_start(ap, fmt); vfprintf(f, fmt, ap); va_end(ap);
    if (!g_auditf) fclose(f);
}
static void sa_seal(const char *exe_abs, const retail_image_t *img)
{
    DWORD old;
    if (!VirtualProtect((void *)(uintptr_t)RT_IMG_LO, img->size, PAGE_READWRITE, &old) ||
        !VirtualProtect((void *)(uintptr_t)RT_TEXT_LO, RT_TEXT_SZ, PAGE_EXECUTE_READ, &old))
        rh_fatal("standalone: cannot seal the image (%lu)", GetLastError());
    typedef BOOL (WINAPI *sdep_t)(DWORD);
    typedef BOOL (WINAPI *gdep_t)(HANDLE, LPDWORD, PBOOL);
    HMODULE k32 = GetModuleHandleA("kernel32.dll");
    sdep_t sdep = (sdep_t)(void *)GetProcAddress(k32, "SetProcessDEPPolicy");
    gdep_t gdep = (gdep_t)(void *)GetProcAddress(k32, "GetProcessDEPPolicy");
    BOOL set = sdep ? sdep(1 /* PROCESS_DEP_ENABLE */) : FALSE;
    DWORD depf = 0; BOOL perm = FALSE;
    if (gdep) gdep(GetCurrentProcess(), &depf, &perm);
    snprintf(g_audit, sizeof g_audit, "%s\\standalone_audit.txt", O.rundir);
    rh_remove(g_audit);
    g_auditf = fopen(g_audit, "w");
    sa_audit("# chantelise-foss standalone audit: every byte taken from the game's files, and the code range\n");
    sa_audit("exe %s image %08x..%08x\n", exe_abs, RT_IMG_LO, RT_IMG_LO + img->size);
    int bad = 0;
    for (int i = 0; i < img->nr; i++) {
        const retail_range_t *r = &img->r[i];
        sa_audit("range %-8s %08x..%08x chars %08x %s\n", r->name, r->va, r->va + r->len, r->ch, r->copied ? "copied" : "CODE-not-copied");
        if (r->copied && RETAIL_SEC_CODE(r->ch)) { sa_audit("FAIL copied a code section %s\n", r->name); bad++; }
    }
    for (int k = 0; k < N_TABLES; k++)
        sa_audit("table %08x..%08x DirectInput's rows for the format at %08x, kept at %08x\n", TABLES[k].at, TABLES[k].at + 16 * TABLES[k].rows, TABLES[k].format, (uint32_t)(uintptr_t)g_table[k]);
    uint8_t *mark = calloc(1, RT_TEXT_SZ);
    for (int i = 0; i < g_nsa; i++) {
        const uint8_t *p = (const uint8_t *)(uintptr_t)g_sa[i].va;
        int32_t rel = (int32_t)((uint32_t)(uintptr_t)g_sa[i].to - (g_sa[i].va + 5));
        if (p[0] != 0xE9 || *(const int32_t *)(p + 1) != rel) { sa_audit("FAIL thunk %08x %s altered\n", g_sa[i].va, g_sa[i].name); bad++; }
        for (int k = 0; k < 5; k++) mark[g_sa[i].va - RT_TEXT_LO + k] = 1;
        sa_audit("thunk %08x -> %08x %s\n", g_sa[i].va, (uint32_t)(uintptr_t)g_sa[i].to, g_sa[i].name);
    }
    for (int k = 0; k < N_SMALL; k++) {
        if (memcmp((const void *)(uintptr_t)SMALL[k].va, SMALL[k].code, SMALL[k].n)) { sa_audit("FAIL small %08x %s altered\n", SMALL[k].va, SMALL[k].name); bad++; }
        sa_audit("small %08x %d bytes of ours %s\n", SMALL[k].va, SMALL[k].n, SMALL[k].name);
    }
    for (int k = 0; k < N_RETS; k++) if (*(const uint8_t *)(uintptr_t)RETS[k] != 0xC3) { sa_audit("FAIL ret %08x altered\n", RETS[k]); bad++; }
    sa_audit("rets %d: one byte of ours each, for what only the end of the program calls\n", N_RETS);
    uint32_t int3 = 0, other = 0, notcopied = 0;
    for (int r = 0; r < img->nr; r++) {
        if (img->r[r].copied) continue;
        const uint8_t *c = (const uint8_t *)(uintptr_t)img->r[r].va;
        notcopied += img->r[r].len;
        for (uint32_t i = 0; i < img->r[r].len; i++) {
            uint32_t va = img->r[r].va + i;
            if (va >= code_hi() && va < RT_TEXT_LO + RT_TEXT_SZ) continue;
            if (va >= RT_TEXT_LO && va < RT_TEXT_LO + RT_TEXT_SZ && (mark[va - RT_TEXT_LO] || in_small(va))) continue;
            if (c[i] == 0xCC) int3++;
            else if (other++ < 16) sa_audit("FAIL code byte %08x = %02x\n", va, c[i]);
        }
    }
    free(mark);
    bad += other != 0;
    /* against the file: no 16-byte window of retail's code (all-INT3 windows aside) is present */
    uint32_t windows = 0, same = 0;
    FILE *ef = fopen(exe_abs, "rb");
    uint8_t *v = NULL; long vn = 0;
    if (ef) { fseek(ef, 0, SEEK_END); vn = ftell(ef); fseek(ef, 0, SEEK_SET); v = malloc(vn); if (fread(v, 1, vn, ef) != (size_t)vn) { free(v); v = NULL; } fclose(ef); }
    if (v) {
        IMAGE_NT_HEADERS32 *fn = (void *)(v + ((IMAGE_DOS_HEADER *)v)->e_lfanew);
        IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(fn);
        for (int i = 0; i < fn->FileHeader.NumberOfSections; i++) {
            if (!RETAIL_SEC_CODE(sec[i].Characteristics)) continue;
            const uint8_t *ft = v + sec[i].PointerToRawData, *mt = (const uint8_t *)(uintptr_t)(RT_IMG_LO + sec[i].VirtualAddress);
            uint32_t n = sec[i].SizeOfRawData < sec[i].Misc.VirtualSize ? sec[i].SizeOfRawData : sec[i].Misc.VirtualSize;
            for (uint32_t o = 0; o + 16 <= n; o += 16) {
                if ((uint32_t)(uintptr_t)mt + o >= code_hi() && (uint32_t)(uintptr_t)mt + o < RT_TEXT_LO + RT_TEXT_SZ) break;
                int all_cc = 1;
                for (int k = 0; k < 16; k++) if (mt[o + k] != 0xCC) { all_cc = 0; break; }
                if (all_cc) continue;
                windows++;
                if (!memcmp(mt + o, ft + o, 16)) same++;
            }
        }
        free(v);
    } else { sa_audit("FAIL cannot re-read %s\n", exe_abs); bad++; }
    bad += same != 0;
    sa_audit("code_range %08x..%08x bytes %u (sections not copied: %u) thunks %d (%d bytes) int3 %u other %u\n",
             RT_TEXT_LO, RT_TEXT_LO + RT_TEXT_SZ, RT_TEXT_SZ, notcopied, g_nsa, 5 * g_nsa, int3, other);
    if (O.sa_lib) {
        uint32_t left = 0;
        for (int i = 0; i < g_nfn; i++)
            for (uint32_t va = g_fn[i].va; va >= RT_LIB_LO && !g_fn[i].kept && va < g_fn[i].va + g_fn[i].size; va++)
                if (*(const uint8_t *)(uintptr_t)va != 0xCC && !in_thunk(va) && !in_small(va) && left++ < 16) sa_audit("FAIL library code byte %08x\n", va);
        bad += left != 0;
        sa_audit("libraries %08x..%08x: %d functions, %u bytes, still retail's; %u bytes taken out\n", RT_LIB_LO, RT_TEXT_LO + RT_TEXT_SZ, g_nkept, g_kept, g_out);
    }
    sa_audit("retail_text_windows_compared %u identical %u\n", windows, same);
    uint32_t a = RT_IMG_LO, xout = 0, hi = RT_IMG_LO + img->size;
    while (a < hi) {
        MEMORY_BASIC_INFORMATION mi;
        if (!VirtualQuery((void *)(uintptr_t)a, &mi, sizeof mi)) break;
        uint32_t lo = (uint32_t)(uintptr_t)mi.BaseAddress, rhi = lo + (uint32_t)mi.RegionSize;
        if (rhi > hi) rhi = hi;
        int x = (mi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;
        sa_audit("protect %08x..%08x %04lx%s\n", lo, rhi, (unsigned long)mi.Protect, x ? " exec" : "");
        if (x && (lo < (RT_TEXT_LO & ~0xfffu) || rhi > ((RT_TEXT_LO + RT_TEXT_SZ + 0xfffu) & ~0xfffu))) xout++;
        a = rhi;
    }
    bad += xout != 0;
    sa_audit("exec_outside_code_range %u\n", xout);
    sa_audit("dep set=%d flags=%lx permanent=%d\n", set, (unsigned long)depf, perm);
    sa_audit("verdict %s\n", bad ? "FAIL" : "OK");
    if (g_auditf) { fclose(g_auditf); g_auditf = NULL; }
    rh_log("standalone: %d thunks, code range %u bytes (%u INT3, %u other), retail code windows identical %u/%u, "
           "exec outside the code range %u, DEP %s — audit %s (%s)\n", g_nsa, RT_TEXT_SZ, int3, other, same, windows, xout,
           depf & 1 ? "on" : "off", bad ? "FAIL" : "OK", g_audit);
    if (bad) rh_fatal("standalone: the audit failed (%s)", g_audit);
}

/* ---- --standalone-survey: every unhooked entry traps (counted up to the cap) ---- */
typedef struct { uint32_t va; uint8_t orig, kinds; uint32_t n, first, ret, ret_retail, ret_port; } sv_t;
static sv_t *g_sv; static int g_nsv;
static struct { DWORD tid; int idx; } g_rearm[64];   /* per thread: the entry to re-arm after its single step */
static int sv_find(uint32_t va)
{
    int lo = 0, hi = g_nsv - 1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (g_sv[m].va == va) return m; if (g_sv[m].va < va) lo = m + 1; else hi = m - 1; }
    return -1;
}
static LONG CALLBACK sv_veh(EXCEPTION_POINTERS *e)
{
    CONTEXT *c = e->ContextRecord;
    uint32_t code = e->ExceptionRecord->ExceptionCode, at = (uint32_t)(uintptr_t)e->ExceptionRecord->ExceptionAddress;
    DWORD tid = GetCurrentThreadId();
    if (code == EXCEPTION_BREAKPOINT) {
        int i = sv_find(at);
        if (i < 0) return EXCEPTION_CONTINUE_SEARCH;
        sv_t *s = &g_sv[i];
        uint32_t ret = *(uint32_t *)(uintptr_t)c->Esp;
        int k = caller_kind(at, ret);
        if (!s->n) { s->first = g_frame; s->ret = ret; }
        if (k == K_RETAIL && !s->ret_retail) s->ret_retail = ret;
        if ((k == K_PORT || k == K_GATE) && !s->ret_port) s->ret_port = ret;
        s->kinds |= (uint8_t)k;
        s->n++;
        *(volatile uint8_t *)(uintptr_t)at = s->orig;
        c->Eip = at;
        if (s->n < O.survey_cap) {
            int t = 0;
            while (t < 64 && g_rearm[t].tid && g_rearm[t].tid != tid) t++;
            if (t < 64) { g_rearm[t].tid = tid; g_rearm[t].idx = i; c->EFlags |= 0x100; }
        }
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (code == EXCEPTION_SINGLE_STEP)
        for (int t = 0; t < 64 && g_rearm[t].tid; t++)
            if (g_rearm[t].tid == tid && g_rearm[t].idx >= 0) {
                *(volatile uint8_t *)(uintptr_t)g_sv[g_rearm[t].idx].va = 0xCC;
                g_rearm[t].idx = -1;
                c->EFlags &= ~0x100u;
                return EXCEPTION_CONTINUE_EXECUTION;
            }
    return EXCEPTION_CONTINUE_SEARCH;
}
static void sv_arm(void)
{
    funcs_load();
    if (!g_nfn) rh_fatal("--standalone-survey needs --funcs FILE (IDA's function entries)");
    g_sv = calloc((size_t)g_nfn, sizeof *g_sv);
    int skipped = 0;
    for (int i = 0; i < g_nfn; i++) {
        uint32_t va = g_fn[i].va;
        if (va < RT_TEXT_LO || va >= RT_TEXT_LO + RT_TEXT_SZ) continue;
        if (in_thunk(va)) { skipped++; continue; }   /* a hooked entry (its thunk: the port) */
        g_sv[g_nsv++].va = va;
    }
    AddVectoredExceptionHandler(1, sv_veh);
    for (int i = 0; i < g_nsv; i++) { g_sv[i].orig = *(uint8_t *)(uintptr_t)g_sv[i].va; *(uint8_t *)(uintptr_t)g_sv[i].va = 0xCC; }
    rh_log("standalone-survey: %d unhooked entries armed (%d hooked entries carry thunks), cap %u hits each\n", g_nsv, skipped, O.survey_cap);
}

void rh_sa_install(const char *exe_abs, const void *img)
{
    host_range();
    rh_sa_counting = 1;
    if (O.standalone) {
        AddVectoredExceptionHandler(1, sa_veh);
        tables_load(exe_abs);
        sa_seal(exe_abs, (const retail_image_t *)img);
    } else if (O.survey) sv_arm();
}

void rh_sa_report(void)
{
    static int done;
    if (done || !rh_sa_counting || !O.survey) return;
    done = 1;
    char p[RH_PATH + 64];
    snprintf(p, sizeof p, "%s\\survey.txt", O.rundir);
    FILE *f = fopen(p, "w");
    int hit = 0;
    if (f) {
        fprintf(f, "# va entries first_frame kinds ret ret_retail ret_port (cap %u)\n", O.survey_cap);
        for (int i = 0; i < g_nsv; i++) {
            const sv_t *s = &g_sv[i];
            if (!s->n) continue;
            char kb[48] = ""; size_t o = 0;
            for (int k = 0; k < NKIND; k++) if (s->kinds & (1 << k)) o += (size_t)snprintf(kb + o, sizeof kb - o, "%s%s", o ? "," : "", KNAME[k]);
            fprintf(f, "%08x %u %u %s %08x %08x %08x\n", s->va, s->n, s->first, kb, s->ret, s->ret_retail, s->ret_port);
            hit++;
        }
        fclose(f);
    }
    rh_log("standalone-survey: %d/%d unhooked entries reached → %s\n", hit, g_nsv, p);
}
