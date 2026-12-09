/* rh_hooks.c — port functions (src/) vs retail on IDENTICAL state, inside the running game.
 * Trampoline + gates forked from DioramaEngine's rh_hooks.c (2026-12-08); its README "Hooks" is the long-form reference.
 *
 *   --hook shadow:NAME[@N]   retail runs (authoritative); the port re-runs on the pre-state, every Nth call is compared
 *   --hook replace:NAME      the port runs INSTEAD of retail (hybrid)
 * Hooks rewrite every direct E8 call to the row's VA (a name may own several rows: copies / thunks). A port function never
 * calls its own retail VA. Add a function = pre / post / rep + one row (+ rhost.py VERIFY_HOOKS / HYBRID_HOOKS).
 * Report lines (rhost.py verify / corpus parse them):
 *   hook-result shadow NAME calls=C diverge=D skipped=S compared=K [first: ...]
 *   hook-result replace NAME calls=C
 *
 * STACK-NEUTRAL TRAMPOLINE (DE): retail reads uninitialized stack, so a hook leaves retail's stack as a direct call would.
 * The call site jumps to a per-row entry stub that writes nothing below ESP; the common stub saves the registers, switches
 * to the hook stack [.., HOOK_TOP) (inside the main stack reservation, below retail's live range) for hook_enter (snapshots,
 * or the port itself in replace mode), then enters retail AT THE CALLER'S ESP with only the return slot swapped for the
 * post stub. Post: back to the hook stack, the caller's return address put back into the (now dead) slot, hook_leave (the
 * port on the pre-state + compare, retail's outcome restored), return with retail's EAX / ECX / EDX. Nesting: a stub
 * entered with ESP outside retail's range [RETAIL_STACK_LO, MAIN_STACK_HI) (the hook stack, a worker's) stays there.
 * Replace returns EAX (+ st0 for `fret`), EDX only if the port sets r_edx, else the caller's ECX / EDX.
 *
 * RETAIL CALL GATES (DE): a port function reaches unported retail code through one pointer per retail call site
 * (src/app.h g_app_calls …), bound here to a gate: the callee runs on retail's stack at the ESP retail's own call would
 * have (from the replaced function's entry ESP, pushed as a context, and retail's frame layout at that site: spdelta).
 * The gate calls what a retail call to the callee reaches now (gate_to: rhost's own redirects — the scripted pad poll —
 * and other hooks' stubs honoured). Hooks entered from gated code switch to just below the port's live frames. */
#include "rhost.h"
#include "sysapi.h"
extern uint32_t g_va_tick;   /* rhost.c: rh_call_tick's target */
#include "crt.h"
#include "rng.h"
#include "app.h"
#include "pacer.h"
#include "scene.h"
#include "audio.h"
#include "loader.h"
#include "gate.h"
#include "fade.h"
#include "field.h"
#include "font.h"
#include "title.h"
#include "event.h"
#include "ending.h"
#include "assets.h"

typedef struct hframe hframe;
typedef struct {
    const char *name; uint32_t va;
    uint8_t pops;                        /* bytes the retail function pops (stdcall / thiscall args) */
    void (*pre)(hframe *);               /* shadow: before retail runs (snapshots) */
    void (*post)(hframe *);              /* shadow: after — the port on the pre-state, compare (NULL: replace only) */
    void (*rep)(hframe *);               /* replace: the port instead of retail (NULL: shadow only) */
    uint8_t fret;                        /* returns a double in st0 */
    uint32_t jsite;                      /* a tail `jmp` (E9) to va redirected too (redirect_calls patches E8 calls only) */
    uint8_t entry;                       /* reached through a pointer (no E8 sites): replace writes a jmp at va */
    int mode;                            /* 0 off, 1 shadow, 2 replace */
    uint32_t every;
    long calls, compared, diverge, skipped; char first[256];
} hook_t;
struct hframe {
    hook_t *h;
    uint32_t esp, ret;                   /* ESP at entry (→ the return address), the return address */
    uint32_t eax, ecx, edx;              /* registers at entry */
    uint32_t a[16];                      /* stack arguments at entry */
    uint32_t r_eax, r_edx;               /* results */
    double r_st0;                        /* … and st0 (fret) */
    int cmp;                             /* this call is compared */
    uint32_t aux[8];                     /* per-hook scratch (pre → post) */
};

enum { H_RAND, H_RAND_THUNK, H_RAND01, H_STEP, H_PACER, H_PACE_ACC, H_PACE_MARK, H_LOAD_METER, H_DBG_TEXT, H_SCENE, H_AUDIO, H_LOADER_SCENE, H_LOADER_EVENT, H_LOADER_MAP,
       H_FADE_TICK, H_FADE_DONE, H_FADE_CLOSE, H_FADE_OPEN, H_SCENE_BUSY, H_SCENE_TIMERS, H_LOAD_SCENE, H_LOAD_MAP,
       H_FIELD_TICK, H_BUBBLE_TICK, H_EVT_447490, H_TEX_FREE8, H_FONT_STATS, H_TITLE_BGM,
       H_TIMER_57CE0C, H_EVT_START, H_EVT_45AB70, H_STAFF_START, H_STAFF_DONE, H_FIELD_KIND, H_SLOT_RESET, H_PLAYER_SET, H_TITLE_MENU,
       H_BGM_VOLUME, H_TEX_FREE_GROUP, H_LOAD_TITLE, H_LOAD_OP, H_LOAD_WORLDMAP, H_LOAD_SHOP, H_LOAD_STATUS, H_LOAD_EVENT, H_TEX_RELEASE_ALL,
       H_LOAD_ENDING, H_CHR_SWAP, H_N };
static hook_t H[H_N];

static void diverged(hook_t *h, const char *fmt, ...)
{
    h->diverge++;
    if (h->diverge == 1) {
        va_list ap; va_start(ap, fmt); vsnprintf(h->first, sizeof h->first, fmt, ap); va_end(ap);
        rh_log("DIVERGE %s f%u: %s\n", h->name, g_frame, h->first);
    }
}

/* ---- the trampoline ---- */
#define HOOK_TOP 0x587f0000u             /* the main thread's hook stack grows down from here */
#define RETAIL_STACK_LO 0x58800000u      /* retail's main-thread stack in use: [RETAIL_STACK_LO, MAIN_STACK_HI) */
#define MAIN_STACK_HI 0x59000000u
#define WHOOK_TOP 0x593f0000u            /* the loader workers' (serialized: DEFER) hook stack */
#define WRETAIL_LO 0x59400000u           /* the workers' retail stack in use: [WRETAIL_LO, WORK_HI) */
#define WORK_HI 0x59800000u
#define A(x) ((uint32_t)(uintptr_t)(x))
static hframe g_hf[64]; static int g_hd;
static uint8_t g_dbg_save[80];
static volatile uint32_t g_hook_top = HOOK_TOP;   /* lowered while a port function on the hook stack calls into retail */
static volatile uint32_t g_whook_top = WHOOK_TOP; /* … the workers' */
static volatile uint32_t g_e_idx, g_e_eax, g_e_ecx, g_e_edx, g_e_esp, g_e_pops, g_p_eax, g_p_ecx, g_p_edx, g_p_esp, g_jmp, g_r_ret;
static volatile uint32_t g_post_sel;
static volatile uint8_t g_e_fret, g_l_fret;
static volatile double g_p_st0;
#define TCODE_SZ 0x10000u
static uint8_t *g_tcode, *g_tcode_lo, *g_common, *g_post, *g_post_fp;

static uint32_t __cdecl __attribute__((used)) hook_enter(void)
{
    hook_t *h = &H[g_e_idx];
    if (g_hd >= 64) rh_fatal("hooks: nesting deeper than 64");
    hframe *f = &g_hf[g_hd++];
    memset(f, 0, sizeof *f);
    f->h = h; f->esp = g_e_esp; f->ret = G32(g_e_esp);
    f->eax = g_e_eax; f->ecx = g_e_ecx; f->edx = g_e_edx;
    memcpy(f->a, (const void *)(uintptr_t)(g_e_esp + 4), sizeof f->a);
    h->calls++;
    if (h->mode == 2) {
        f->r_edx = f->edx;
        h->rep(f);                       /* may call retail through gates (nested hooks reuse the g_e_ / g_p_ slots) */
        G32(f->esp) = f->ret;            /* a gated tail call wrote its return address there */
        g_p_eax = f->r_eax; g_p_edx = f->r_edx; g_e_pops = h->pops; g_e_esp = f->esp; g_e_ecx = f->ecx;
        g_p_st0 = f->r_st0; g_e_fret = h->fret;
        g_hd--;
        return 1;
    }
    f->cmp = h->every <= 1 || h->calls % h->every == 0;
    if (f->cmp && h->pre) h->pre(f);
    g_post_sel = A(h->fret ? g_post_fp : g_post);
    g_jmp = h->va;
    return 0;
}
static uint32_t __cdecl __attribute__((used)) hook_leave(void)
{
    hframe fr = g_hf[--g_hd], *f = &fr;   /* a copy: a hook nested in the port's run (post) takes this slot again */
    uint32_t peax = g_p_eax, pecx = g_p_ecx, pedx = g_p_edx, pesp = g_p_esp;
    double pst0 = g_p_st0;
    f->r_eax = peax; f->r_edx = pedx; f->r_st0 = pst0;
    G32(f->esp) = f->ret;                /* the dead slot holds what a direct call leaves there */
    if (f->cmp) { f->h->compared++; f->h->post(f); }
    G32(f->esp) = f->ret;                /* (a port run's gated tail call) */
    g_p_eax = peax; g_p_ecx = pecx; g_p_edx = pedx; g_p_esp = pesp; g_p_st0 = pst0;
    g_l_fret = f->h->fret;
    return f->ret;
}
static uint8_t *e8(uint8_t *p, uint8_t b) { *p = b; return p + 1; }
static uint8_t *e32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); return p + 4; }
#define REL(p, t) e32(p, A(t) - (A(p) + 4))
/* ESP in retail's main range → the hook stack; in a worker's → the workers' hook stack; else (already on a hook stack, the
 * host's) stay, 0x40 below: the post stub's own call must not land on the dead return slot hook_leave writes */
static uint8_t *emit_switch(uint8_t *p)
{
    uint8_t *j1, *j2, *j3, *j4, *d1, *d2;
    p = e8(e8(p, 0x81), 0xFC); p = e32(p, RETAIL_STACK_LO); p = e8(p, 0x72); j1 = p++;   /* cmp esp,LO; jb W */
    p = e8(e8(p, 0x81), 0xFC); p = e32(p, MAIN_STACK_HI); p = e8(p, 0x73); j2 = p++;     /* cmp esp,HI; jae W */
    p = e8(e8(p, 0x8B), 0x25); p = e32(p, A(&g_hook_top)); p = e8(p, 0xEB); d1 = p++;    /* mov esp,[g_hook_top]; jmp done */
    *j1 = *j2 = 0; *j1 = (uint8_t)(p - (j1 + 1)); *j2 = (uint8_t)(p - (j2 + 1));        /* W: */
    p = e8(e8(p, 0x81), 0xFC); p = e32(p, WRETAIL_LO); p = e8(p, 0x72); j3 = p++;        /* cmp esp,WLO; jb stay */
    p = e8(e8(p, 0x81), 0xFC); p = e32(p, WORK_HI); p = e8(p, 0x73); j4 = p++;           /* cmp esp,WHI; jae stay */
    p = e8(e8(p, 0x8B), 0x25); p = e32(p, A(&g_whook_top)); p = e8(p, 0xEB); d2 = p++;   /* mov esp,[g_whook_top]; jmp done */
    *j3 = (uint8_t)(p - (j3 + 1)); *j4 = (uint8_t)(p - (j4 + 1));                       /* stay: */
    p = e8(e8(e8(p, 0x83), 0xEC), 0x40);                                                /* sub esp,40h */
    *d1 = (uint8_t)(p - (d1 + 1)); *d2 = (uint8_t)(p - (d2 + 1));                       /* done: */
    return p;
}
static void build_common(void)
{
    uint8_t *p = g_tcode = g_tcode_lo = VirtualAlloc(NULL, TCODE_SZ, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (!p) rh_fatal("hooks: no code page");
    g_common = p;                                                           /* entry: eax, idx saved by the stub */
    p = e8(e8(p, 0x89), 0x0D); p = e32(p, A(&g_e_ecx));                     /* mov [e_ecx],ecx */
    p = e8(e8(p, 0x89), 0x15); p = e32(p, A(&g_e_edx));                     /* mov [e_edx],edx */
    p = e8(e8(p, 0x89), 0x25); p = e32(p, A(&g_e_esp));                     /* mov [e_esp],esp */
    p = emit_switch(p);
    p = e8(p, 0xE8); p = REL(p, hook_enter);                                /* call hook_enter */
    p = e8(e8(p, 0x8B), 0x25); p = e32(p, A(&g_e_esp));                     /* mov esp,[e_esp] */
    p = e8(e8(p, 0x85), 0xC0);                                              /* test eax,eax */
    p = e8(p, 0x75); uint8_t *jrep = p++;                                   /* jnz replaced */
    p = e8(p, 0xA1); p = e32(p, A(&g_post_sel));                            /* mov eax,[post_sel] */
    p = e8(e8(e8(p, 0x89), 0x04), 0x24);                                    /* mov [esp],eax */
    p = e8(e8(p, 0x8B), 0x0D); p = e32(p, A(&g_e_ecx));                     /* mov ecx,[e_ecx] */
    p = e8(e8(p, 0x8B), 0x15); p = e32(p, A(&g_e_edx));                     /* mov edx,[e_edx] */
    p = e8(p, 0xA1); p = e32(p, A(&g_e_eax));                               /* mov eax,[e_eax] */
    p = e8(e8(p, 0xFF), 0x25); p = e32(p, A(&g_jmp));                       /* jmp [g_jmp] */
    *jrep = (uint8_t)(p - (jrep + 1));                                      /* replaced: */
    p = e8(e8(e8(p, 0x8B), 0x0C), 0x24);                                    /* mov ecx,[esp] (the caller's ret) */
    p = e8(e8(p, 0x89), 0x0D); p = e32(p, A(&g_r_ret));                     /* mov [r_ret],ecx */
    p = e8(e8(p, 0x03), 0x25); p = e32(p, A(&g_e_pops));                    /* add esp,[e_pops] */
    p = e8(e8(e8(p, 0x83), 0xC4), 0x04);                                    /* add esp,4 */
    p = e8(p, 0xA1); p = e32(p, A(&g_p_eax));                               /* mov eax,[p_eax] */
    p = e8(e8(p, 0x8B), 0x15); p = e32(p, A(&g_p_edx));                     /* mov edx,[p_edx] */
    p = e8(e8(p, 0x8B), 0x0D); p = e32(p, A(&g_e_ecx));                     /* mov ecx,[e_ecx] (the caller's) */
    p = e8(e8(p, 0x80), 0x3D); p = e32(p, A(&g_e_fret)); p = e8(p, 0);      /* cmp byte [e_fret],0 */
    p = e8(e8(p, 0x74), 0x06);                                              /* je +6 */
    p = e8(e8(p, 0xDD), 0x05); p = e32(p, A(&g_p_st0));                     /* fld qword [p_st0] */
    p = e8(e8(p, 0xFF), 0x25); p = e32(p, A(&g_r_ret));                     /* jmp [r_ret] */
    p = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
    g_post_fp = p;                                                          /* post, fret: pop retail's st0 first */
    p = e8(e8(p, 0xDD), 0x1D); p = e32(p, A(&g_p_st0));                     /* fstp qword [p_st0] */
    p = e8(e8(p, 0xEB), 0x08);                                              /* jmp post (the next 16-byte slot) */
    p = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
    g_post = p;                                                             /* post: retail returned */
    p = e8(p, 0xA3); p = e32(p, A(&g_p_eax));                               /* mov [p_eax],eax */
    p = e8(e8(p, 0x89), 0x0D); p = e32(p, A(&g_p_ecx));                     /* mov [p_ecx],ecx */
    p = e8(e8(p, 0x89), 0x15); p = e32(p, A(&g_p_edx));                     /* mov [p_edx],edx */
    p = e8(e8(p, 0x89), 0x25); p = e32(p, A(&g_p_esp));                     /* mov [p_esp],esp */
    p = emit_switch(p);
    p = e8(p, 0xE8); p = REL(p, hook_leave);                                /* call hook_leave → eax = ret */
    p = e8(e8(p, 0x8B), 0x25); p = e32(p, A(&g_p_esp));                     /* mov esp,[p_esp] */
    p = e8(p, 0xA3); p = e32(p, A(&g_jmp));                                 /* mov [g_jmp],eax */
    p = e8(p, 0xA1); p = e32(p, A(&g_p_eax));                               /* mov eax,[p_eax] */
    p = e8(e8(p, 0x8B), 0x0D); p = e32(p, A(&g_p_ecx));                     /* mov ecx,[p_ecx] */
    p = e8(e8(p, 0x8B), 0x15); p = e32(p, A(&g_p_edx));                     /* mov edx,[p_edx] */
    p = e8(e8(p, 0x80), 0x3D); p = e32(p, A(&g_l_fret)); p = e8(p, 0);      /* cmp byte [l_fret],0 */
    p = e8(e8(p, 0x74), 0x06);                                              /* je +6 */
    p = e8(e8(p, 0xDD), 0x05); p = e32(p, A(&g_p_st0));                     /* fld qword [p_st0] */
    p = e8(e8(p, 0xFF), 0x25); p = e32(p, A(&g_jmp));                       /* jmp [g_jmp] */
    if (g_post - g_post_fp != 16) rh_fatal("hooks: post stub layout");
    g_tcode = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
}
static void *entry_stub(int idx)
{
    uint8_t *s = g_tcode, *p = s;
    if (s + 32 > g_tcode_lo + TCODE_SZ) rh_fatal("hooks: the entry stubs' code page (%u KB) is full at hook %d", TCODE_SZ >> 10, idx);
    p = e8(p, 0xA3); p = e32(p, A(&g_e_eax));                               /* mov [e_eax],eax */
    p = e8(e8(p, 0xC7), 0x05); p = e32(p, A(&g_e_idx)); p = e32(p, (uint32_t)idx);   /* mov dword [e_idx],idx */
    p = e8(p, 0xE9); p = REL(p, g_common);                                  /* jmp common */
    g_tcode = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
    return s;
}

/* ---- retail call gates ---- */
enum { GC_STEP = 1, GC_PACER, GC_SCENE, GC_AUDIO, GC_LOADER };
static uint32_t g_gc_kind[32], g_gc_esp[32]; static int g_gc_n;
static void gc_push(int kind, uint32_t esp) { if (g_gc_n >= 32) rh_fatal("gates: contexts deeper than 32"); g_gc_kind[g_gc_n] = kind; g_gc_esp[g_gc_n++] = esp; }
static void gc_pop(void) { g_gc_n--; }
static uint32_t gc_ctx(int kind, const char *what)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != (uint32_t)kind) rh_fatal("gates: %s outside its function (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : 0);
    return g_gc_esp[g_gc_n - 1];
}
/* what a retail call to va reaches now: rhost's redirect (the scripted pad poll) or a hook's stub, else retail's entry (in the
 * standalone an INT3: the trap names the callee). Gates name their callee: the call-site bytes are gone in the standalone and
 * overwritten by entry thunks in the survey. */
static uint32_t gate_to(uint32_t va) { void *h = rh_redirect_target(va); return h ? A(h) : va; }
static long g_gate_calls;
/* call fn with ESP = sp − 4·n at the call (args copied there, ECX = ecx): the callee's entry ESP is sp − 4·n − 4 */
static uint32_t __attribute__((noinline)) gate_call(uint32_t fn, uint32_t sp, uint32_t ecx, const uint32_t *a, int n)
{
    g_gate_calls++;
    rh_sa_gate(fn);
    uint32_t top = sp - 4u * (uint32_t)n;
    for (int i = 0; i < n; i++) G32(top + 4u * (uint32_t)i) = a[i];
    uint32_t here, old = g_hook_top, wold = g_whook_top, r;
    __asm__ volatile("mov %%esp, %0" : "=r"(here));
    if (here <= HOOK_TOP && here > HOOK_TOP - 0x100000u) g_hook_top = (here - 512) & ~15u;
    else if (here <= WHOOK_TOP && here > WHOOK_TOP - 0x100000u) g_whook_top = (here - 512) & ~15u;
    __asm__ volatile(
        "mov %%esp, %%esi\n\t"
        "mov %[top], %%esp\n\t"
        "call *%[fn]\n\t"
        "mov %%esi, %%esp\n\t"
        : "=a"(r), "+c"(ecx) : [top] "r"(top), [fn] "r"(fn) : "esi", "edx", "memory", "cc");
    g_hook_top = old; g_whook_top = wold;
    return r;
}

/* ---- the port's OS / CRT bindings: what retail's imports would hand retail ---- */
static DWORD (WINAPI *r_tgt)(void);
static BOOL (WINAPI *r_qpc)(LARGE_INTEGER *);
static BOOL (WINAPI *r_qpf)(LARGE_INTEGER *);
static VOID (WINAPI *r_sleep)(DWORD);
static BOOL (WINAPI *r_close)(HANDLE);
static uint32_t b_tgt(void) { return r_tgt(); }
static int b_qpc(int64_t *o) { LARGE_INTEGER v; int r = r_qpc(&v); *o = v.QuadPart; return r; }
static int b_qpf(int64_t *o) { LARGE_INTEGER v; int r = r_qpf(&v); *o = v.QuadPart; return r; }
static void b_sleep(uint32_t ms) { r_sleep(ms); }
static int b_close(void *h) { return r_close(h); }

/* ---- FUN_004c2900 rand (+ its thunk j__rand 0x45d540: jmp) vs src/crt.c crt_rand ---- */
static void pre_rand(hframe *f) { f->aux[0] = g_crt_holdrand; }
static void post_rand(hframe *f)
{
    uint32_t r = f->r_eax, hr = g_crt_holdrand;
    g_crt_holdrand = f->aux[0];
    uint32_t p = (uint32_t)crt_rand();
    if (p != r || g_crt_holdrand != hr) diverged(f->h, "seed %08x: retail %u (seed %08x) port %u (seed %08x)", f->aux[0], r, hr, p, g_crt_holdrand);
    g_crt_holdrand = hr;
}
static void rep_rand(hframe *f) { f->r_eax = (uint32_t)crt_rand(); }

/* ---- FUN_0045d550 rand01 (st0) vs src/rng.c ---- */
static void post_rand01(hframe *f)
{
    double r = f->r_st0; uint32_t hr = g_crt_holdrand;
    g_crt_holdrand = f->aux[0];
    double p = rand01();
    if (memcmp(&p, &r, 8) || g_crt_holdrand != hr) diverged(f->h, "seed %08x: retail %.17g port %.17g", f->aux[0], r, p);
    g_crt_holdrand = hr;
}
static void rep_rand01(hframe *f) { f->r_st0 = rand01(); }

/* ---- FUN_00466030 the logic step vs src/app.c app_step: no frame — its two calls run at the entry ESP, the tail jmp at
 * entry + 4 (the callee's return slot = the step's) ---- */
/* the step's entry ESP: a replaced step's own, or the port pacer's call at 0x4661f9 (depth 8: entry − 0xc) */
static uint32_t step_entry(const char *what)
{
    if (g_gc_n && g_gc_kind[g_gc_n - 1] == GC_STEP) return g_gc_esp[g_gc_n - 1];
    return gc_ctx(GC_PACER, what) - 0xcu;
}
static void b_pad_poll(void) { gate_call(gate_to(0x465850u), step_entry("0x466030"), 0, NULL, 0); }
static void b_scene_update(void) { gate_call(gate_to(0x459170u), step_entry("0x466035"), 0, NULL, 0); }
static uint32_t b_audio_update(void) { return gate_call(gate_to(0x47b790u), step_entry("0x46603a") + 4, 0, NULL, 0); }
static void run_step(void *u) { hframe *f = u; gc_push(GC_STEP, f->esp); f->r_eax = app_step(); gc_pop(); }
/* a full-state shadow cannot roll back host-side effects: a call during which retail created a thread (a loader: rhost's
 * deterministic thread ids and the deferred worker are host state) is not re-run (2026-12-08: title-newgame-rd f1200, the
 * port's re-run made a second loader thread — ThreadId 0x9dc0dd0 0x1003 → 0x1004 — and the extra worker changed the end) */
extern volatile LONG g_threads_created;
/* a full-state shadow cannot roll back host-side effects: threads (rhost runs them), handles (fopen → CreateFile: the port's re-run
 * would take the next fake index, shifting every later one). A call that made either drops its snapshot and counts as skipped
 * (batch 3: evt_45ab70 / title_menu split state that way with 0 divergences reported). Not seen: GDI objects (CreateFont). */
static void pre_fs(hframe *f) { f->aux[0] = (uint32_t)rh_fs_pre(); f->aux[1] = (uint32_t)g_threads_created; f->aux[2] = rh_handles_next(); }
static int host_effects(const hframe *f) { return (uint32_t)g_threads_created != f->aux[1] || rh_handles_next() != f->aux[2]; }
static void post_step(hframe *f)
{
    if (f->aux[0] && host_effects(f)) { char why[64]; rh_fs_post(NULL, NULL, why, sizeof why); f->aux[0] = 0; }
    if (!f->aux[0]) { f->h->skipped++; return; }
    uint32_t r = f->r_eax;
    char why[256];
    int d = rh_fs_post(run_step, f, why, sizeof why);
    if (d < 0) { f->h->skipped++; return; }
    if (d) diverged(f->h, "%s", why);
    else if (f->r_eax != r) diverged(f->h, "eax retail %08x port %08x", r, f->r_eax);
    f->r_eax = r;
}
static void rep_step(hframe *f) { run_step(f); }

/* ---- FUN_00459170 the scene update vs src/scene.c scene_update: push ebx / esi / edi, every call site at depth 0xc + its
 * arguments (spdelta), so one gate: the callee at entry − 0xc − 4·n. Full-state shadow (sampled) + replace. ---- */
static uint32_t b_scene_call(uint32_t site, uint32_t callee, int n, const uint32_t *a)
{
    char what[16]; snprintf(what, sizeof what, "0x%06x", site);
    return gate_call(gate_to(callee), gc_ctx(GC_SCENE, what) - 0xcu, 0, a, n);
}
static void run_scene(void *u) { hframe *f = u; gc_push(GC_SCENE, f->esp); f->r_eax = (uint32_t)scene_update(); gc_pop(); }
static void post_scene(hframe *f)
{
    if (f->aux[0] && host_effects(f)) { char why[64]; rh_fs_post(NULL, NULL, why, sizeof why); f->aux[0] = 0; }
    if (!f->aux[0]) { f->h->skipped++; return; }
    uint32_t r = f->r_eax;
    char why[256];
    int d = rh_fs_post(run_scene, f, why, sizeof why);
    if (d < 0) { f->h->skipped++; return; }
    if (d) diverged(f->h, "%s", why);
    else if (f->r_eax != r) diverged(f->h, "eax retail %08x port %08x", r, f->r_eax);
    f->r_eax = r;
}
static void rep_scene(hframe *f) { run_scene(f); }

/* ---- FUN_0047b790 the audio update vs src/audio.c audio_update: sub esp,104h + 3 pushes → every call site at depth 0x110
 * + its arguments, but the third sprintf (0x47ba8d: depth 0x138, 3 arguments); the buffer at entry − 0x100. The step
 * reaches it by a tail jmp (0x46603a: jsite). EAX is dead (the pacer's loop drops the step's), so not compared. ---- */
static uint32_t b_audio_call(uint32_t site, uint32_t callee, int n, const uint32_t *a)
{
    char what[16]; snprintf(what, sizeof what, "0x%06x", site);
    uint32_t sp = gc_ctx(GC_AUDIO, what) - (site == 0x47ba8du ? 0x12cu : 0x110u);
    return gate_call(gate_to(callee), sp, 0, a, n);
}
static char *b_audio_buf(void) { return (char *)(uintptr_t)(gc_ctx(GC_AUDIO, "audio buf") - 0x100u); }
static void run_audio(void *u) { hframe *f = u; gc_push(GC_AUDIO, f->esp); f->r_eax = audio_update(); gc_pop(); }
static void post_audio(hframe *f)
{
    if (f->aux[0] && host_effects(f)) { char why[64]; rh_fs_post(NULL, NULL, why, sizeof why); f->aux[0] = 0; }
    if (!f->aux[0]) { f->h->skipped++; return; }
    uint32_t r = f->r_eax;
    char why[256];
    int d = rh_fs_post(run_audio, f, why, sizeof why);
    if (d < 0) { f->h->skipped++; return; }
    if (d) diverged(f->h, "%s", why);
    f->r_eax = r;
}
static void rep_audio(hframe *f) { run_audio(f); }

/* ---- the loader thread entries FUN_00458880 / FUN_004589b0 / FUN_00458960 vs src/loader.c — replace only (they load
 * assets: host-side I/O). No call sites (CreateThread gets the pointer: rhost's thread wrapper calls them) → an entry jmp.
 * Gates on the worker's retail stack: 0x458880 / 0x458960 every site at depth 0 + args (entry), 0x4589b0 at 4 (push esi). */
static uint32_t b_loader_call(uint32_t site, uint32_t callee, int n, const uint32_t *a)
{
    char what[16]; snprintf(what, sizeof what, "0x%06x", site);
    return gate_call(gate_to(callee), gc_ctx(GC_LOADER, what), 0, a, n);
}
static void rep_loader(hframe *f)
{
    hook_t *h = f->h;
    gc_push(GC_LOADER, f->esp - (h == &H[H_LOADER_EVENT] ? 4u : 0u));
    f->r_eax = h == &H[H_LOADER_SCENE] ? loader_scene() : h == &H[H_LOADER_EVENT] ? loader_event() : loader_map();
    gc_pop();
}

/* ---- batch 2 (2026-12-08): small functions behind one shared gate (src/gate.h). A context per port function, keyed by its
 * VA (gc_push(va, entry ESP)); each site's offset = its spdelta depth − 4·n (the callee's args go below that). ---- */
typedef struct { uint32_t site, fn; int32_t off; } gsite;
static const gsite G_SITES[] = {
    { 0x440690u, 0x440690u, 0 }, { 0x440695u, 0x440690u, 0 }, { 0x44069au, 0x440690u, 0 }, { 0x44069fu, 0x440690u, 0 },
    { 0x4406a4u, 0x440690u, -4 },                                  /* the tail jmp: at entry + 4 */
    { 0x4076d3u, 0x4076a0u, 4 }, { 0x407720u, 0x4076a0u, 4 },      /* push esi */
    { 0x4474adu, 0x447490u, 0 }, { 0x4474c6u, 0x447490u, 0xc },    /* the first call's 3 args still pushed */
    { 0x45fff2u, 0x45fff0u, 0 },
    { 0x466536u, 0x4664c0u, 0x104 }, { 0x46654du, 0x4664c0u, 0x104 }, { 0x46656eu, 0x4664c0u, 0x104 },   /* sub esp,100h; push esi */
    /* batch 3 */
    { 0x44742eu, 0x447400u, 0 }, { 0x45ab80u, 0x45ab70u, 0 }, { 0x41b070u, 0x41b070u, 0 }, { 0x41b089u, 0x41b070u, 0 },
    { 0x440602u, 0x4405d0u, 0 }, { 0x440609u, 0x4405d0u, 0 }, { 0x440610u, 0x4405d0u, 0 }, { 0x440617u, 0x4405d0u, 0 },
    { 0x44061eu, 0x4405d0u, 0 }, { 0x440625u, 0x4405d0u, 0 },
    { 0x4376ccu, 0x437690u, 8 }, { 0x46e502u, 0x46e4a0u, 0 },
    { 0x47c541u, 0x47c4f0u, 4 }, { 0x47c546u, 0x47c4f0u, 4 }, { 0x47c600u, 0x47c4f0u, 0 },
    /* the asset loaders: retail pops their 5 arguments late, so later calls go deeper (spdelta depth − 0x14) */
    { 0x45f966u, 0x45f950u, 0 }, { 0x45f981u, 0x45f950u, 0x14 }, { 0x45f99cu, 0x45f950u, 0x28 }, { 0x45f9b7u, 0x45f950u, 0x3c },
    { 0x45f9efu, 0x45f9d0u, 0 }, { 0x45fa0au, 0x45f9d0u, 0x14 }, { 0x45fa25u, 0x45f9d0u, 0x28 }, { 0x45fa40u, 0x45f9d0u, 0x3c },
    { 0x45fa5fu, 0x45f9d0u, 0 }, { 0x45fa7au, 0x45f9d0u, 0x14 }, { 0x45fa95u, 0x45f9d0u, 0x28 }, { 0x45fab0u, 0x45f9d0u, 0x3c },
    { 0x45faceu, 0x45f9d0u, 0 },
    { 0x45fb36u, 0x45fb20u, 0 }, { 0x45fb65u, 0x45fb20u, 0 }, { 0x45fb83u, 0x45fb20u, 0 }, { 0x45fb9eu, 0x45fb20u, 0x14 },
    { 0x45fbb6u, 0x45fb20u, 0x28 },
    { 0x45fd76u, 0x45fd60u, 0 }, { 0x45fd91u, 0x45fd60u, 0x14 }, { 0x45fdacu, 0x45fd60u, 0x28 }, { 0x45fdc7u, 0x45fd60u, 0x3c },
    { 0x45fde5u, 0x45fd60u, 0 },
    { 0x45ff35u, 0x45ff00u, 4 }, { 0x45ff50u, 0x45ff00u, 0x18 }, { 0x45ff9au, 0x45ff00u, 4 }, { 0x45ffb8u, 0x45ff00u, 4 },
    { 0x45ffd3u, 0x45ff00u, 0x18 },
    { 0x45aaaau, 0x45aa90u, 0x10 }, { 0x45aacbu, 0x45aa90u, 0x10 }, { 0x45ab09u, 0x45aa90u, 0x10 }, { 0x45ab49u, 0x45aa90u, 0x10 },
    { 0x461213u, 0x461210u, 4 }, { 0x461221u, 0x461210u, 4 }, { 0x46123bu, 0x461210u, 4 }, { 0x461253u, 0x461210u, 4 },
    { 0x46125du, 0x461210u, 8 }, { 0x461267u, 0x461210u, 0xc }, { 0x461271u, 0x461210u, 0x10 }, { 0x46127bu, 0x461210u, 0x14 },
    { 0x461285u, 0x461210u, 0x18 }, { 0x46128fu, 0x461210u, 0x1c }, { 0x461299u, 0x461210u, 0x20 }, { 0x4612a3u, 0x461210u, 0x24 },
    { 0x4612adu, 0x461210u, 0x28 },
    { 0x45fc4eu, 0x45fc30u, 0x108 }, { 0x45fc69u, 0x45fc30u, 0x11c }, { 0x45fc84u, 0x45fc30u, 0x108 }, { 0x45fc9bu, 0x45fc30u, 0x114 },
    { 0x45fcc1u, 0x45fc30u, 0x108 }, { 0x45fcd5u, 0x45fc30u, 0x114 }, { 0x45fcfbu, 0x45fc30u, 0x108 }, { 0x45fd16u, 0x45fc30u, 0x108 },
    { 0x45fd2du, 0x45fc30u, 0x114 },
    { 0x4606bcu, 0x460690u, 0x104 }, { 0x4606feu, 0x460690u, 0x100 }, { 0x460720u, 0x460690u, 0x100 }, { 0x46073du, 0x460690u, 0x114 },
};
static uint32_t b_gate_call(uint32_t site, uint32_t callee, uint32_t ecx, int n, const uint32_t *a)
{
    char what[16]; snprintf(what, sizeof what, "0x%06x", site);
    for (size_t i = 0; i < sizeof G_SITES / sizeof *G_SITES; i++)
        if (G_SITES[i].site == site) return gate_call(gate_to(callee), gc_ctx((int)G_SITES[i].fn, what) - (uint32_t)G_SITES[i].off, ecx, a, n);
    rh_fatal("gate: site %s not in G_SITES", what);
    return 0;
}
static char *b_gate_buf(uint32_t fn)
{
    if (fn == 0x4664c0u || fn == 0x45fc30u || fn == 0x460690u) return (char *)(uintptr_t)(gc_ctx((int)fn, "buf") - 0x100u);   /* sub esp,100h first */
    rh_fatal("gate: no buffer for %08x", fn);
    return 0;
}
static void run_gen(void *u)
{
    hframe *f = u; hook_t *h = f->h; const uint32_t *a = f->a;
    gc_push((int)h->va, f->esp);
    uint32_t r;
    switch (h->va) {
    case 0x458630u: r = (uint32_t)fade_tick(); break;
    case 0x458830u: r = (uint32_t)fade_done(); break;
    case 0x458680u: r = (uint32_t)fade_close((int32_t)a[0], (int32_t)a[1]); break;
    case 0x458790u: r = (uint32_t)fade_open((int32_t)a[0], (int32_t)a[1]); break;
    case 0x458870u: r = (uint32_t)scene_busy(); break;
    case 0x458e80u: r = (uint32_t)scene_timers(); break;
    case 0x458b10u: r = A(loader_start_scene()); break;
    case 0x458c40u: r = A(loader_start_map()); break;
    case 0x440690u: r = field_tick(); break;
    case 0x4076a0u: r = bubble_tick(); break;
    case 0x447490u: r = evt_447490(); break;
    case 0x45fff0u: r = tex_free8(); break;
    case 0x4664c0u: r = (uint32_t)font_stats(); break;
    case 0x47c610u: r = (uint32_t)title_bgm_select(); break;
    case 0x40b0b0u: r = timer_57ce0c(); break;
    case 0x447400u: r = evt_start_447400((int32_t)a[0], (int32_t)a[1], a[2]); break;
    case 0x45ab70u: r = evt_45ab70(); break;
    case 0x41b070u: r = staff_roll_start(); break;
    case 0x41b0a0u: r = (uint32_t)staff_roll_done(); break;
    case 0x4405d0u: r = field_kind_tick(); break;
    case 0x437690u: r = slot_reset_437690(); break;
    case 0x46e4a0u: r = player_set_46e4a0(a[0], a[1], a[2]); break;
    case 0x47c4f0u: r = title_menu_init(); break;
    case 0x47b720u: r = audio_set_volume(); break;
    case 0x45e2a0u: r = tex_free_group((int32_t)a[0]); break;
    case 0x45f950u: r = load_title_assets(); break;
    case 0x45f9d0u: r = load_op_assets(); break;
    case 0x45fb20u: r = load_worldmap_assets(); break;
    case 0x45fd60u: r = load_shop_assets(); break;
    case 0x45ff00u: r = load_status_assets(); break;
    case 0x45aa90u: r = load_event_assets(); break;
    case 0x461210u: r = tex_release_all(); break;
    case 0x45fc30u: r = load_ending_assets(); break;
    case 0x460690u: r = chr_swap_460690(); break;
    default: rh_fatal("run_gen: %08x", h->va); r = 0;
    }
    gc_pop();
    f->r_eax = r;
}
static void post_gen(hframe *f)
{
    if (f->aux[0] && host_effects(f)) { char why[64]; rh_fs_post(NULL, NULL, why, sizeof why); f->aux[0] = 0; }
    if (!f->aux[0]) { f->h->skipped++; return; }
    uint32_t r = f->r_eax;
    char why[256];
    int d = rh_fs_post(run_gen, f, why, sizeof why);
    if (d < 0) { f->h->skipped++; return; }
    if (d) diverged(f->h, "%s", why);
    else if (f->r_eax != r) diverged(f->h, "eax retail %08x port %08x", r, f->r_eax);
    f->r_eax = r;
}
static void rep_gen(hframe *f) { run_gen(f); }
/* the loader starts' CreateThread: what retail's IAT slot holds now (rhost's handle wrapper) */
static void *b_create_thread(void *sa, uint32_t st, uint32_t start, void *arg, uint32_t fl, uint32_t *tid)
{
    HANDLE (WINAPI *ct)(LPSECURITY_ATTRIBUTES, SIZE_T, LPTHREAD_START_ROUTINE, LPVOID, DWORD, LPDWORD) =
        (void *)(uintptr_t)G32(0x4d10e8u);
    return ct(sa, st, (LPTHREAD_START_ROUTINE)(uintptr_t)start, arg, fl, (LPDWORD)tid);
}

/* ---- FUN_004661a0 the frame pacer vs src/pacer.c pacer_tick — replace only (it runs the steps and the render: D3D).
 * rhost's own tick calls it (rh_call_tick → g_va_tick, set to this row's stub). Its gates, from the pacer's entry ESP P
 * (spdelta: push edi → depth 4, push esi → 8): the clock at 0x4661d1 / 0x466228 (depth 4: P − 4); 0x465fb0's clock (its
 * entry P − 8, depth 0); the render's 0x45a180 (0x466040 entered at depth 8: entry P − 0xc, depth 0); Sleep 0x46625d /
 * 0x466285 (depth 8, 1 argument: P − 4); the debug rows' sprintf (0x4660a0 / 0x466120 entered at depth 4: E = P − 8;
 * sub esp,100h; the k-th sprintf at depth 0x10c + 0x18·k with 3 arguments: E − 0x100 − 0x18·k; the buffer E − 0x100) ---- */
static uint32_t pacer_P(const char *what) { return gc_ctx(GC_PACER, what); }
static uint32_t b_clock_read(void) { return gate_call(gate_to(0x465f30u), pacer_P("0x465fb5") - 8, 0, NULL, 0); }
static uint32_t b_clock_before(void) { return gate_call(gate_to(0x465f30u), pacer_P("0x4661d1") - 4, 0, NULL, 0); }
static uint32_t b_clock_after(void) { return gate_call(gate_to(0x465f30u), pacer_P("0x466228") - 4, 0, NULL, 0); }
static void b_scene_draw(void) { gate_call(gate_to(0x45a180u), pacer_P("0x466058") - 0xc, 0, NULL, 0); }
static void b_pacer_sleep(int site, uint32_t ms) { (void)site; uint32_t a[1] = { ms }; gate_call(A(r_sleep), pacer_P("0x46625d") - 4, 0, a, 1); }
static char *b_dbg_buf(int fn) { (void)fn; return (char *)(uintptr_t)(pacer_P("0x4660a0") - 8 - 0x100); }
static int b_sprintf3(int site, char *buf, const char *fmt, int32_t v)
{
    uint32_t a[3] = { A(buf), A(fmt), (uint32_t)v };
    return (int)gate_call(gate_to(0x4c238fu), pacer_P("0x4660b6") - 8 - 0x100 - 0x18u * (uint32_t)(site % 3), 0, a, 3);
}
static void rep_pacer(hframe *f) { gc_push(GC_PACER, f->esp); f->r_eax = (uint32_t)pacer_tick(); gc_pop(); }

/* ---- the pacer's pure leaves (shadow: the state words they write; replace) ---- */
static void pre_pace(hframe *f) { f->aux[0] = g_pace_acc; f->aux[1] = g_pace_rem; f->aux[2] = g_pace_prev; f->aux[3] = (uint32_t)g_load_meter; }
static void pace_restore(hframe *f) { g_pace_acc = f->aux[0]; g_pace_rem = f->aux[1]; g_pace_prev = f->aux[2]; g_load_meter = (int32_t)f->aux[3]; }
static void post_pace(hframe *f)
{
    uint32_t r[4] = { g_pace_acc, g_pace_rem, g_pace_prev, (uint32_t)g_load_meter };
    pace_restore(f);
    if (f->h == &H[H_PACE_ACC]) pace_accumulate();
    else if (f->h == &H[H_PACE_MARK]) pace_mark();
    else load_meter_set(f->a[0], f->a[1]);
    uint32_t p[4] = { g_pace_acc, g_pace_rem, g_pace_prev, (uint32_t)g_load_meter };
    if (memcmp(r, p, sizeof r))
        diverged(f->h, "acc/rem/prev/meter retail %08x %08x %08x %08x port %08x %08x %08x %08x (now %08x mode %u)",
                 r[0], r[1], r[2], r[3], p[0], p[1], p[2], p[3], g_pace_now, g_pace_mode);
    g_pace_acc = r[0]; g_pace_rem = r[1]; g_pace_prev = r[2]; g_load_meter = (int32_t)r[3];
}
static void rep_pace_acc(hframe *f) { (void)f; pace_accumulate(); }
static void rep_pace_mark(hframe *f) { (void)f; pace_mark(); }
static void rep_load_meter(hframe *f) { load_meter_set(f->a[0], f->a[1]); }
/* FUN_00457d20: the row it writes (80 bytes at col) + EAX */
static void pre_dbg_text(hframe *f) { f->aux[0] = 80u * f->a[1] + f->a[0]; memcpy(g_dbg_save, g_dbg_text + f->aux[0], 80); }
static void post_dbg_text(hframe *f)
{
    uint8_t r[80]; memcpy(r, g_dbg_text + f->aux[0], 80);
    memcpy(g_dbg_text + f->aux[0], g_dbg_save, 80);
    uint32_t p = (uint32_t)dbg_text_put((int)f->a[0], (int)f->a[1], (const char *)(uintptr_t)f->a[2]);
    if (p != f->r_eax || memcmp(r, g_dbg_text + f->aux[0], 80)) diverged(f->h, "row %u col %u: eax retail %u port %u", f->a[1], f->a[0], f->r_eax, p);
    memcpy(g_dbg_text + f->aux[0], r, 80);
}
static void rep_dbg_text(hframe *f) { f->r_eax = (uint32_t)dbg_text_put((int)f->a[0], (int)f->a[1], (const char *)(uintptr_t)f->a[2]); }

static hook_t H[H_N] = {
    [H_RAND]       = { "rand", 0x4c2900u, 0, pre_rand, post_rand, rep_rand },
    [H_RAND_THUNK] = { "rand", 0x45d540u, 0, pre_rand, post_rand, rep_rand },
    [H_RAND01]     = { "rand01", 0x45d550u, 0, pre_rand, post_rand01, rep_rand01, .fret = 1 },
    [H_STEP]       = { "step", 0x466030u, 0, pre_fs, post_step, rep_step },
    [H_PACER]      = { "pacer", VA_TICK, 0, NULL, NULL, rep_pacer },
    [H_PACE_ACC]   = { "pace_acc", 0x465fc0u, 0, pre_pace, post_pace, rep_pace_acc },
    [H_PACE_MARK]  = { "pace_mark", 0x465ff0u, 0, pre_pace, post_pace, rep_pace_mark },
    [H_LOAD_METER] = { "load_meter", 0x466070u, 0, pre_pace, post_pace, rep_load_meter },
    [H_DBG_TEXT]   = { "dbg_text_put", 0x457d20u, 0, pre_dbg_text, post_dbg_text, rep_dbg_text },
    [H_SCENE]      = { "scene", 0x459170u, 0, pre_fs, post_scene, rep_scene },
    [H_AUDIO]      = { "audio", 0x47b790u, 0, pre_fs, post_audio, rep_audio, .jsite = 0x46603au },
    [H_LOADER_SCENE] = { "loader_scene", 0x458880u, 0, NULL, NULL, rep_loader, .entry = 1 },
    [H_LOADER_EVENT] = { "loader_event", 0x4589b0u, 0, NULL, NULL, rep_loader, .entry = 1 },
    [H_LOADER_MAP]   = { "loader_map", 0x458960u, 0, NULL, NULL, rep_loader, .entry = 1 },
    [H_FADE_TICK]    = { "fade_tick", 0x458630u, 0, pre_fs, post_gen, rep_gen },
    [H_FADE_DONE]    = { "fade_done", 0x458830u, 0, pre_fs, post_gen, rep_gen },
    [H_FADE_CLOSE]   = { "fade_close", 0x458680u, 0, pre_fs, post_gen, rep_gen },
    [H_FADE_OPEN]    = { "fade_open", 0x458790u, 0, pre_fs, post_gen, rep_gen },
    [H_SCENE_BUSY]   = { "scene_busy", 0x458870u, 0, pre_fs, post_gen, rep_gen },
    [H_SCENE_TIMERS] = { "scene_timers", 0x458e80u, 0, pre_fs, post_gen, rep_gen },
    [H_LOAD_SCENE]   = { "load_start", 0x458b10u, 0, NULL, NULL, rep_gen },   /* CreateThread: replace only */
    [H_LOAD_MAP]     = { "load_start", 0x458c40u, 0, NULL, NULL, rep_gen },
    [H_FIELD_TICK]   = { "field_tick", 0x440690u, 0, pre_fs, post_gen, rep_gen },
    [H_BUBBLE_TICK]  = { "bubble_tick", 0x4076a0u, 0, pre_fs, post_gen, rep_gen },
    [H_EVT_447490]   = { "evt_447490", 0x447490u, 0, pre_fs, post_gen, rep_gen },
    [H_TEX_FREE8]    = { "tex_free8", 0x45fff0u, 0, NULL, NULL, rep_gen },   /* COM Release: a shadow re-run releases twice (game exit) */
    [H_FONT_STATS]   = { "font_stats", 0x4664c0u, 0, pre_fs, post_gen, rep_gen },
    [H_TITLE_BGM]    = { "title_bgm", 0x47c610u, 0, pre_fs, post_gen, rep_gen },
    [H_TIMER_57CE0C] = { "timer_57ce0c", 0x40b0b0u, 0, pre_fs, post_gen, rep_gen },
    [H_EVT_START]    = { "evt_start", 0x447400u, 0, pre_fs, post_gen, rep_gen },
    [H_EVT_45AB70]   = { "evt_45ab70", 0x45ab70u, 0, NULL, NULL, rep_gen },   /* 0x45ad60: CreateFont (0x405e60) + fopen (0x45c6e0): host handles, replace only */
    [H_STAFF_START]  = { "staff_start", 0x41b070u, 0, pre_fs, post_gen, rep_gen },
    [H_STAFF_DONE]   = { "staff_done", 0x41b0a0u, 0, pre_fs, post_gen, rep_gen },
    [H_FIELD_KIND]   = { "field_kind", 0x4405d0u, 0, pre_fs, post_gen, rep_gen, .jsite = 0x4406a4u },   /* field_tick's tail jmp */
    [H_SLOT_RESET]   = { "slot_reset", 0x437690u, 0, pre_fs, post_gen, rep_gen, .jsite = 0x476fa9u },
    [H_PLAYER_SET]   = { "player_set", 0x46e4a0u, 0, pre_fs, post_gen, rep_gen },
    [H_TITLE_MENU]   = { "title_menu", 0x47c4f0u, 0, NULL, NULL, rep_gen },   /* 0x4648b0 fopen("save.dat"): host handle, replace only */
    [H_BGM_VOLUME]   = { "bgm_volume", 0x47b720u, 0, pre_fs, post_gen, rep_gen },
    /* replace only: device textures (a shadow re-run would create / Release them twice) */
    [H_TEX_FREE_GROUP] = { "tex_free_group", 0x45e2a0u, 0, NULL, NULL, rep_gen },
    [H_LOAD_TITLE]   = { "load_title", 0x45f950u, 0, NULL, NULL, rep_gen },
    [H_LOAD_OP]      = { "load_op", 0x45f9d0u, 0, NULL, NULL, rep_gen },
    [H_LOAD_WORLDMAP] = { "load_worldmap", 0x45fb20u, 0, NULL, NULL, rep_gen },
    [H_LOAD_SHOP]    = { "load_shop", 0x45fd60u, 0, NULL, NULL, rep_gen },
    [H_LOAD_STATUS]  = { "load_status", 0x45ff00u, 0, NULL, NULL, rep_gen },
    [H_LOAD_EVENT]   = { "load_event", 0x45aa90u, 0, NULL, NULL, rep_gen },
    [H_TEX_RELEASE_ALL] = { "tex_release_all", 0x461210u, 0, NULL, NULL, rep_gen },
    [H_LOAD_ENDING]  = { "load_ending", 0x45fc30u, 0, NULL, NULL, rep_gen },
    [H_CHR_SWAP]     = { "chr_swap", 0x460690u, 0, NULL, NULL, rep_gen },
};

static void bind_port(void)
{
    r_tgt = iat_lookup("timeGetTime"); r_qpc = iat_lookup("QueryPerformanceCounter");
    r_qpf = iat_lookup("QueryPerformanceFrequency"); r_sleep = iat_lookup("Sleep"); r_close = iat_lookup("CloseHandle");
    g_sys.timeGetTime = b_tgt; g_sys.QueryPerformanceCounter = b_qpc; g_sys.QueryPerformanceFrequency = b_qpf; g_sys.Sleep = b_sleep; g_sys.CloseHandle = b_close;
    g_app_calls.pad_poll = b_pad_poll; g_app_calls.scene_update = b_scene_update; g_app_calls.audio_update = b_audio_update;
    g_pacer_calls.clock_read = b_clock_read; g_pacer_calls.clock_before = b_clock_before; g_pacer_calls.clock_after = b_clock_after;
    g_pacer_calls.scene_draw = b_scene_draw; g_pacer_calls.sprintf3 = b_sprintf3; g_pacer_calls.sleep = b_pacer_sleep;
    g_pacer_calls.dbg_buf = b_dbg_buf;
    g_scene_calls.call = b_scene_call;
    g_audio_calls.call = b_audio_call; g_audio_calls.buf = b_audio_buf;
    g_loader_calls.call = b_loader_call;
    g_gate.call = b_gate_call; g_gate.buf = b_gate_buf; g_sys.CreateThread = b_create_thread;
}

void rh_hooks_install(void)
{
    if (!O.hooks) return;
    bind_port();
    build_common();
    char *b = strdup(O.hooks);
    for (char *t = strtok(b, ","); t; t = strtok(NULL, ",")) {
        char *c = strchr(t, ':'); if (!c) rh_fatal("bad --hook item '%s' (want mode:name[@N])", t);
        *c = 0; const char *mode = t; char *name = c + 1;
        uint32_t every = 1; char *at = strchr(name, '@'); if (at) { *at = 0; every = strtoul(at + 1, 0, 0); }
        int m = !strcmp(mode, "shadow") ? 1 : !strcmp(mode, "replace") ? 2 : !strcmp(mode, "off") ? 0 : -1;
        if (m < 0) rh_fatal("bad hook mode '%s'", mode);
        int found = 0;
        for (int i = 0; i < H_N; i++) {
            hook_t *h = &H[i];
            if (strcmp(h->name, name)) continue;
            found++;
            h->mode = m; h->every = every;
            if (!m) continue;
            if (m == 2 && !h->rep) rh_fatal("hook %s: shadow only (no replace body)", name);
            if (m == 1 && !h->post) rh_fatal("hook %s: replace only", name);
            void *stub = entry_stub(i);
            if (O.standalone) {   /* no retail code: a jmp at the entry is the only way in (calls, pointers, gates) */
                if (m != 2) rh_fatal("hook %s: --standalone runs no retail code to shadow", name);
                rh_sa_thunk(h->va, stub, h->name);
                continue;
            }
            int n = redirect_calls(h->va, stub);
            if (h->jsite) {   /* the tail jmp: E9 rel32 to va */
                uint8_t *j = (uint8_t *)(uintptr_t)h->jsite;
                if (j[0] != 0xE9 || h->jsite + 5 + *(int32_t *)(j + 1) != h->va) rh_fatal("hook %s: no jmp %08x at %08x", name, h->va, h->jsite);
                *(int32_t *)(j + 1) = (int32_t)(A(stub) - (h->jsite + 5));
                n++;
            }
            if (h->va == VA_TICK) { g_va_tick = A(stub); n++; }   /* rhost's own tick calls the pacer (rh_call_tick) */
            if (O.survey && m == 2) rh_sa_thunk(h->va, stub, h->name);   /* the survey: the standalone's entry thunks too */
            else if (h->entry && m == 2) {   /* reached through a pointer: a jmp at the entry (replace runs none of the body) */
                uint8_t *j = (uint8_t *)(uintptr_t)h->va;
                j[0] = 0xE9; *(int32_t *)(j + 1) = (int32_t)(A(stub) - (h->va + 5));
                n++;
            }
            if (h->entry && O.survey && m == 2) n++;
            rh_log("hook %s:%s @%08x every=%u: %d call sites\n", mode, name, h->va, every, n);
            if (!n) rh_fatal("hook %s @%08x: no direct call sites", name, h->va);
        }
        if (!found) rh_fatal("unknown hook '%s'", name);
    }
    free(b);
    if (O.standalone || O.survey) rh_sa_thunks_done();
}

void rh_hooks_report(void)
{
    /* one line per name (rows of one name summed) */
    for (int i = 0; i < H_N; i++) {
        hook_t *h = &H[i];
        if (!h->mode) continue;
        int seen = 0;
        for (int k = 0; k < i; k++) if (!strcmp(H[k].name, h->name)) seen = 1;
        if (seen) continue;
        long calls = 0, cmp = 0, div = 0, sk = 0; const char *first = "";
        for (int k = i; k < H_N; k++) {
            if (strcmp(H[k].name, h->name)) continue;
            calls += H[k].calls; cmp += H[k].compared; div += H[k].diverge; sk += H[k].skipped;
            if (!*first && H[k].first[0]) first = H[k].first;
        }
        if (h->mode == 1)
            rh_log("hook-result shadow %s calls=%ld diverge=%ld skipped=%ld compared=%ld%s%s\n", h->name, calls, div, sk, cmp,
                   *first ? " first: " : "", first);
        else rh_log("hook-result replace %s calls=%ld\n", h->name, calls);
    }
    if (g_gate_calls) rh_log("hook-note gates calls=%ld\n", g_gate_calls);
}
