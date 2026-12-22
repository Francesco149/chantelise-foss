/* rh_mutants.h — part of rh_hooks.c (included once, at the probe loop: it uses the hook table, the gates and probe_set / probe_undo there) */
/* ---- --mutants LIST: the port was built from a source holding every planted change, each active while chf_mut is its number (tools/port/mutate.py,
 * MUTATE.md). LIST = lines "NUMBER VA,VA..": the probes of those functions, one after the other until the first difference. A probe's retail half runs once
 * (then chf_mut = 0 against it: the baseline), after that the port alone. A mutant that faults or uses 0.5 s of processor is put back here and
 * counts as caught (one that exits comes back by probe_half: a difference unless retail exits with the same code); after each catch the baseline runs again: if it no longer holds, the process ends and the driver starts another. Several processes
 * share the list through files made in LIST.claims: a mutant claimed without a result line took its process down. ---- */
volatile int32_t chf_mut;
void (*rh_mutant_out)(const char *why);
typedef struct { char *line, *args; uint32_t va; int state; void *kept; hframe fr; } mprobe;   /* state: 0 not run yet, 1 good, 2 of no use */
static mprobe *g_mp; static int g_nmp; static uint32_t g_mpframe;
typedef struct { uint32_t va; int n, *ix; } mfn;      /* a function's probes, what caught last in front */
static mfn g_mfn[1024]; static int g_nmfn;
static struct { void *jb[5]; uint32_t esp, tid; volatile uint32_t on, seq, beat; char why[160], claim[MAX_PATH]; HANDLE thread; } g_mg;
static void __attribute__((noreturn, noinline)) mutant_back(void) { __asm__ volatile("cld\n\tfninit"); __builtin_longjmp(g_mg.jb, 1); }
static void mutant_out(const char *why)
{
    if (!g_mg.on || GetCurrentThreadId() != g_mg.tid) return;
    g_mg.on = 0; rh_mutant_out = 0; snprintf(g_mg.why, sizeof g_mg.why, "%s", why);
    mutant_back();
}
static void mutant_divert(CONTEXT *c) { g_mg.on = 0; rh_mutant_out = 0; c->Eip = A(mutant_back); c->Esp = ((g_mg.esp - 4096u) & ~15u) - 4u; c->EFlags &= ~0x500u; }
int rh_probe_in_copy(uint32_t va);
static LONG CALLBACK mutant_veh(EXCEPTION_POINTERS *e)
{
    const DWORD c = e->ExceptionRecord->ExceptionCode;
    if (!g_mg.on || GetCurrentThreadId() != g_mg.tid || c < 0xc0000000u || c == 0xe06d7363u) return EXCEPTION_CONTINUE_SEARCH;
    const uint32_t at = c == 0xc0000005u ? (uint32_t)e->ExceptionRecord->ExceptionInformation[1] : 0;
    snprintf(g_mg.why, sizeof g_mg.why, "exception %08lx at %08lx%s", c, e->ContextRecord->Eip, at && rh_probe_in_copy(at) ? ", in the copy of the state" : "");
    mutant_divert(e->ContextRecord);
    return EXCEPTION_CONTINUE_EXECUTION;
}
static uint64_t mutant_cpu(void) { FILETIME a, b, k, u; if (!GetThreadTimes(g_mg.thread, &a, &b, &k, &u)) return 0; return (((uint64_t)u.dwHighDateTime << 32) + u.dwLowDateTime + ((uint64_t)k.dwHighDateTime << 32) + k.dwLowDateTime) / 10000; }
static DWORD WINAPI mutant_watch(void *u)
{
    uint32_t seq = 0; uint64_t cpu = 0; DWORD t0 = 0;
    uint32_t beat = 0; DWORD b0 = GetTickCount();
    for (;; Sleep(50)) {
        if (g_mg.beat != beat) { beat = g_mg.beat; b0 = GetTickCount(); }
        if (GetTickCount() - b0 > 30000) {           /* stuck outside the guard (a lock or the C library's memory overwritten): the process goes, its claim says where */
            CONTEXT c; memset(&c, 0, sizeof c); c.ContextFlags = CONTEXT_CONTROL; SuspendThread(g_mg.thread); GetThreadContext(g_mg.thread, &c);
            char b[96]; DWORD n = (DWORD)wsprintfA(b, "stuck at %08lx after: ", c.Eip);
            HANDLE h = CreateFileA(g_mg.claim, GENERIC_WRITE, 7, 0, OPEN_EXISTING, 0, 0);
            WriteFile(h, b, n, &n, 0); WriteFile(h, g_mg.why, (DWORD)lstrlenA(g_mg.why), &n, 0); CloseHandle(h);
            TerminateProcess(GetCurrentProcess(), 5);
        }
        if (!g_mg.on) continue;
        if (g_mg.seq != seq) { seq = g_mg.seq; cpu = mutant_cpu(); t0 = GetTickCount(); continue; }
        if (mutant_cpu() - cpu < 500 && GetTickCount() - t0 < 20000) continue;
        if (SuspendThread(g_mg.thread) == (DWORD)-1) continue;
        CONTEXT c; memset(&c, 0, sizeof c); c.ContextFlags = CONTEXT_CONTROL;
        if (g_mg.on && g_mg.seq == seq && GetThreadContext(g_mg.thread, &c)) {
            snprintf(g_mg.why, sizeof g_mg.why, "no return, at %08lx", c.Eip);
            mutant_divert(&c); SetThreadContext(g_mg.thread, &c);
        }
        ResumeThread(g_mg.thread);
    }
    return 0;
}
/* probe m with change mut (0: none) → 1 a difference, 0 none */
static int __attribute__((noinline)) mutant_probe(mprobe *m, int32_t mut, char *why, size_t whyn)
{
    static void *base, *limit;
    static hframe fr; static uint32_t top, wtop; static int gcs; static void *seh; static int d, hd; static long sk, dv;
    g_mg.beat++;
    probe_set(m->args, m->va, &fr, m->line);
    if (m->kept) {
        fr = m->fr;
        for (int i = 0; i < g_probing - 1; i++) G32(fr.esp + 4 + 4 * (uint32_t)i) = fr.a[i];      /* where retail's half had them: a variadic function's port reads them there */
    }
    fr.aux[1] = (uint32_t)g_threads_created; fr.aux[2] = rh_handles_next(); fr.aux[3] = rh_dev_events();
    top = g_hook_top; wtop = g_whook_top; gcs = g_gc_n; hd = g_hd; seh = ((NT_TIB *)NtCurrentTeb())->ExceptionList; base = ((NT_TIB *)NtCurrentTeb())->StackBase; limit = ((NT_TIB *)NtCurrentTeb())->StackLimit;
    __asm__ volatile("mov %%esp, %0" : "=m"(g_mg.esp));
    if (__builtin_setjmp(g_mg.jb) == 0) {
        chf_mut = mut; g_mg.seq++; g_mg.on = 1; rh_mutant_out = mutant_out;
        if (!m->kept) {                              /* its first run: retail and port */
            sk = fr.h->skipped; dv = fr.h->diverge;
            probe_retail(&fr);
            m->fr = fr;
            post_gen(&fr);
            g_mg.on = 0; rh_mutant_out = 0;
            d = fr.h->skipped != sk || fr.h->diverge != dv; snprintf(why, whyn, "%s", fr.h->skipped != sk ? "skipped" : "retail and port differ");
            if (rh_probe_unseen()) { d = 1; snprintf(why, whyn, "a page written unseen"); fr.h->diverge = dv; fr.h->skipped = sk; }      /* the caller tries again */
            else if (!d) m->kept = rh_probe_keep();
            goto out;
        }
        const uint32_t r = fr.r_eax, exited = fr.exited, code = fr.code; const double st = fr.r_st0;
        d = rh_probe_again(m->kept, run_half, &fr, why, whyn);
        if (!same_end(&fr, exited, code, why, whyn)) d = 1;
        if (!d && host_effects(&fr)) { d = 1; snprintf(why, whyn, "threads, handles or devices made"); }
        else if (exited) ;
        else if (!d && !fr.h->noeax && fr.r_eax != r) { d = 1; snprintf(why, whyn, "eax retail %08x port %08x", r, fr.r_eax); }
        else if (!d && fr.h->fret && memcmp(&fr.r_st0, &st, 8)) { d = 1; snprintf(why, whyn, "st0 retail %.17g port %.17g", st, fr.r_st0); }
        g_mg.on = 0; rh_mutant_out = 0;
    } else {
        ((NT_TIB *)NtCurrentTeb())->ExceptionList = seh; ((NT_TIB *)NtCurrentTeb())->StackBase = base; ((NT_TIB *)NtCurrentTeb())->StackLimit = limit;
        g_hook_top = top; g_whook_top = wtop; g_gc_n = gcs; g_hd = hd; rh_probe_exit = 0;
        rh_probe_broken();
        d = 1; snprintf(why, whyn, "%s", g_mg.why);
    }
out:
    chf_mut = 0;
    probe_undo();
    return d;
}
static int mutant_claim(const char *what, int k)
{
    char p[MAX_PATH]; snprintf(p, sizeof p, "%s.claims\\%s%d", O.mutants, what, k);
    HANDLE h = CreateFileA(p, GENERIC_WRITE, 0, 0, CREATE_NEW, 0, 0);
    if (h == INVALID_HANDLE_VALUE) { if (GetLastError() != ERROR_FILE_EXISTS) rh_fatal("--mutants: cannot make %s (%lu)", p, GetLastError()); return 0; }
    CloseHandle(h); if (*what == 'm') memcpy(g_mg.claim, p, sizeof p);
    return 1;
}
static void claim_note(int k)                        /* a probe that kills the process unmutated must not be taken for the mutant's doing */
{
    char b[32]; DWORD n = k < 0 ? 0 : (DWORD)wsprintfA(b, "probe %d itself", k);
    if (!g_mg.claim[0]) return;
    HANDLE h = CreateFileA(g_mg.claim, GENERIC_WRITE, 7, 0, TRUNCATE_EXISTING, 0, 0);
    if (h != INVALID_HANDLE_VALUE) { if (n) WriteFile(h, b, n, &n, 0); CloseHandle(h); }
}
static void mutant_base(int k, int log)                       /* a probe's first run: retail and port, then the port again without retail */
{
    mprobe *m = &g_mp[k]; char why[160] = "";
    claim_note(k);
    for (int again = 0; !m->kept && again < 4; again++) if (mutant_probe(m, 0, why, sizeof why) && strcmp(why, "a page written unseen")) break;
    m->state = !m->kept || mutant_probe(m, 0, why, sizeof why) ? 2 : 1;
    claim_note(-1);
    if (m->state == 2) rh_log("mutant-base BAD probe %d: %s: %s", k, why, m->line);
    if (log) rh_log("mutant-base %d %s\n", k, m->state == 1 ? "ok" : "bad");
}
static mfn *mutant_fn(uint32_t va)
{
    for (int i = 0; i < g_nmfn; i++) if (g_mfn[i].va == va) return &g_mfn[i];
    if (g_nmfn == 1024) rh_fatal("--mutants: more than 1024 functions");
    mfn *f = &g_mfn[g_nmfn++]; f->va = va; f->ix = malloc((size_t)(g_nmp + 1) * 4);
    for (int i = 0; i < g_nmp; i++) if (g_mp[i].va == va) f->ix[f->n++] = i;
    return f;
}
static void mutant_run(int number, char *vas)
{
    int tried = 0; char why[160] = "";
    for (char *p = vas; *p && *p != '\n'; p += *p == ',') {
        mfn *f = mutant_fn(strtoul(p, &p, 16));
        for (int i = 0; i < f->n; i++) {
            const int k = f->ix[i]; mprobe *m = &g_mp[k];
            if (!m->state) mutant_base(k, mutant_claim("p", k));
            if (m->state == 2) continue;
            tried++;
            if (!mutant_probe(m, number, why, sizeof why)) continue;
            memmove(f->ix + 1, f->ix, (size_t)i * 4); f->ix[0] = k;
            rh_log("mutant %d caught probe=%d tried=%d fn=%08x %s\n", number, k, tried, f->va, why); rh_log_flush();
            char w2[160];
            if (mutant_probe(m, 0, w2, sizeof w2)) { rh_log("mutants: the process is damaged after %d (%s)\nRESULT status=damaged frame=%u\n", number, w2, g_frame); rh_log_flush(); TerminateProcess(GetCurrentProcess(), 4); }
            return;
        }
    }
    rh_log("mutant %d %s tried=%d\n", number, tried ? "survived" : "noprobe", tried);
}
static void probe_mutants(void)
{
    static char line[32768]; static char **list; int n = 0, cap = 0;
    if (!g_nmp) {
        FILE *f = fopen(O.probe, "r"); if (!f) rh_fatal("--probe: cannot read %s", O.probe);
        while (fgets(line, sizeof line, f)) {
            if (g_nmp == cap && !(g_mp = realloc(g_mp, (size_t)(cap = cap ? 2 * cap : 1024) * sizeof *g_mp))) rh_fatal("--mutants: no memory");
            mprobe *m = &g_mp[g_nmp++]; memset(m, 0, sizeof *m); m->line = m->args = strdup(line);
            const uint32_t at = strtoul(m->args, &m->args, 10); m->va = strtoul(m->args, &m->args, 16);
            if (!g_mpframe) g_mpframe = at;
            if (at != g_mpframe) rh_fatal("--mutants: probes at more than one frame (%u, %u)", g_mpframe, at);
        }
        fclose(f); if (!g_nmp) rh_fatal("--mutants: no probes");
        /* the lines go into pages of their own, read-only: a planted change that writes wild faults there (= caught) and does not leave a line that a
         * later probe cannot be read from ("bad line", which ended the process) */
        size_t bytes = 0; for (int i = 0; i < g_nmp; i++) bytes += strlen(g_mp[i].line) + 1;
        char *block = VirtualAlloc(0, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE), *to = block;
        if (!block) rh_fatal("--mutants: no memory");
        for (int i = 0; i < g_nmp; i++) {
            mprobe *m = &g_mp[i]; const size_t len = strlen(m->line) + 1, args = (size_t)(m->args - m->line);
            memcpy(to, m->line, len); free(m->line); m->line = to; m->args = to + args; to += len;
        }
        DWORD was; if (!VirtualProtect(block, bytes, PAGE_READONLY, &was)) rh_fatal("--mutants: cannot protect the lines (%lu)", GetLastError());
    }
    if (g_frame < g_mpframe) return;
    if (g_frame > g_mpframe) rh_fatal("--mutants: the probes' frame has passed");
    FILE *f = fopen(O.mutants, "r"); if (!f) rh_fatal("--mutants: cannot read %s", O.mutants);
    for (cap = 0; fgets(line, sizeof line, f); list[n++] = strdup(line)) if (n == cap && !(list = realloc(list, (size_t)(cap = cap ? 2 * cap : 1024) * sizeof *list))) rh_fatal("--mutants: no memory");
    fclose(f);
    g_mg.tid = GetCurrentThreadId();
    DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &g_mg.thread, 0, FALSE, DUPLICATE_SAME_ACCESS);
    AddVectoredExceptionHandler(1, mutant_veh);
    DWORD old;                                       /* a loop that writes on and on must fault before it reaches rhost's own data, which lies behind retail's image */
    if (!VirtualProtect((void *)0x9ea3000, 0x1fe8000, PAGE_READONLY, &old) || !VirtualProtect((void *)0x401000, 0x4de000 - 0x401000, PAGE_EXECUTE_READ, &old)) rh_fatal("--mutants: cannot protect retail's image (%lu)", GetLastError());
    CloseHandle(CreateThread(0, 0, mutant_watch, 0, 0, 0));
    const int from = O.mutant_parts ? (int)((uint64_t)n * O.mutant_part / O.mutant_parts) : 0;   /* each process at another function: fewer retail halves run twice */
    for (int i = 0; i < n; i++) {
        char *p; const int number = strtol(list[(from + i) % n], &p, 10);
        if (!mutant_claim("m", number)) continue;
        while (*p == ' ') p++;
        mutant_run(number, p);
        rh_log_flush();
    }
    for (int k = 0; k < g_nmp; k++) if (!g_mp[k].state && mutant_claim("p", k)) mutant_base(k, 1);   /* the baseline of what no mutant needed */
    rh_log("mutants-done\n");
    rh_finish("mutants");
}
