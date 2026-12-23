/* rhost — in-process retail host (forked from openrecet tools/rhost 2026-12-05; docs/plans/phase0-foundation.md 0.6).
 * Runs the user's own chantelise.unpacked.exe inside this process, deterministically:
 * virtual time, deferred loader threads, fixed-address heap arena, pinned seed,
 * scripted input, hermetic file overlay. See tools/rhost/README.md. */
#pragma once
/* our own paths: the harness names files in the system's code page; the product in UTF-8 (a player's folder can have any name), so there every file of ours is
 * opened through rh_product.c. The game's calls are not touched: it asks for names relative to its folder */
#include <stdio.h>
#ifdef RH_PRODUCT
#define RH_PATH (3 * 260)
FILE *rh_fopen(const char *path, const char *mode);
void rh_remove(const char *path);
#define fopen rh_fopen
#else
#define RH_PATH 260                                         /* MAX_PATH */
#define rh_remove DeleteFileA
#endif
#include "retail_map.h"
#include <stdarg.h>

#define RH_MAX_WATCH 64   /* --watch VAs (portstate --va) */
#define RH_MAX_TH_SCAL 256   /* --tick-hash-vas dwords (the scalars block) */
#define RH_MAX_TH 16      /* --tick-hash blocks */

#define G32(va) (*(volatile uint32_t *)(uintptr_t)(va))
#define G16(va) (*(volatile uint16_t *)(uintptr_t)(va))
#define GF(va)  (*(volatile float *)(uintptr_t)(va))

/* retail image layout (chantelise.unpacked.exe, ImageBase 0x400000, no relocs; docs/reference/vendor-exe.md) */
#define RT_TEXT_LO 0x401000u
#define RT_TEXT_SZ 0xcfbb7u
#define RT_LIB_LO 0x47f000u   /* the CRT, D3DX8, libpng, zlib; the game's last function ends at 0x47e120 */
#define RT_DATA_LO 0x4de000u                 /* .data (+bss) .. .data1 end */
#define RT_DATA_HI (0x9ea2000u + 0x8e0u)
#define RT_IMG_LO  0x400000u
#define RT_IMG_HI  0xbe8b000u                /* .rsrc ends 0xbe8a4c8 (the unpacker dropped .bind) */

/* retail VAs used by the host (Chantelise's own; recet twins are leads only) */
#define VA_CLOCK   0x465f30u   /* ms clock (QPC, else timeGetTime) — 3 call sites: the pacer's 465fb0 + 2 load-meter reads in 4661a0 */
#define VA_TICK    0x4661a0u   /* frame pacer: clock → fps-mode+1 logic steps (VA_STEP) + render (466040) — 1 call site (WinMain 4662a0) */
#define VA_STEP    0x466030u   /* one logic step: pad poll (VA_INPUT) + 459170 + 47b790 */
#define VA_INPUT   0x465850u   /* DInput pads + keyboard → masks word_9E6D7F8 / word_9E6D802 — 1 call site (VA_STEP) */
#define VA_RAND    0x4c2900u   /* CRT rand(); callers 45d540 (thunk j__rand) + 45d550 */
#define VA_RAND_THUNK 0x45d540u
#define DAT_RNG    0x536f60u   /* CRT holdrand */
#define DAT_MASK   0x9e6d7f8u  /* pad slot 0 (11 bits); slot 1 at +0xa (0x9e6d802) */
#define DAT_MASK2_OFF 0xau
#define DAT_TICKGATE 0x9e6f680u /* WinMain ticks while != 0, else WaitMessage (WM_ACTIVATE sets it to !minimized) */
#define DAT_HWND   0x9e6f65cu  /* hWndParent (CreateWindowExA in 464a40) */
#define DAT_D3D    0x9e6f698u  /* IDirect3D8* */
#define DAT_D3D_DEVICE 0x9e6f69cu /* IDirect3DDevice8* */
#define DAT_PP     0x9e6dc48u  /* D3DPRESENT_PARAMETERS passed to CreateDevice */
#define VA_SBH_ALLOC 0x4c5febu /* CRT __sbh_alloc_block (recet:0x5085ca, tier B) — --log-sbh */
#define VA_SBH_FREE  0x4c5cc0u /* CRT __sbh_free_block (recet:0x50829f, tier B) */
#define DAT_SCENE  0x9b27284u  /* scene/mode dword read by the step + render dispatchers (name: lead, to RE) */

typedef struct {
    const char *exe, *gamedir, *rundir;
    uint32_t frames;            /* stop after this many ticks (0 = trace end + tail) */
    uint32_t seed; int has_seed;
    const char *trace;          /* trace.jsonl (anchor-segmented or flat) */
    const char *masks;          /* legacy "<frame> <hexmask>" script */
    const char *record;         /* realtime human play: write a flat trace.jsonl */
    const char *flatten;        /* write the replayed trace as a flat (frame-absolute) trace */
    uint32_t dump_at[16]; int n_dump;
    uint32_t shot_at[4096]; int n_shot; uint32_t shot_every; int fb_hash; int audible;
    uint32_t hash_every;        /* log state hash every N frames (0 = only at end) */
    uint32_t log_every;         /* status line every N frames */
    uint32_t tail;              /* frames after the last trace entry (300) */
    uint32_t stall_frames;      /* end a trace run whose segment has not advanced for N frames */
    int realtime;               /* pace ticks at 60 Hz wall clock (human play) */
    int quiet;                  /* window off-screen, never activated, no taskbar button */
    int no_vtime, no_defer, no_arena, no_overlay, no_pin;
    int pin_sse2;               /* --pin-cpu sse2: the reference processor has SSE and SSE2 (rh_pin.c) */
    int log_anchors, log_files, log_heap, log_ext;
    const char *coverage, *coverage_out;
    const char *d3d_proxy;      /* path to the v3 proxy d3d8.dll (records the D3D stream) */
    uint32_t cap_from, cap_count; int has_cap;
    uint32_t stall_ms;
    const char *hooks;          /* hook spec, see rh_hooks.c */
    const char *log_sbh;        /* diagnostic: CRT small-block-heap call log */
    uint32_t watch[RH_MAX_WATCH]; int n_watch;   /* dwords appended to each status line */
    uint32_t th_va[RH_MAX_TH], th_len[RH_MAX_TH]; int n_th;   /* --tick-hash blocks (the port's --rng-golden state check) */
    uint32_t th_scal[RH_MAX_TH_SCAL]; int n_th_scal;            /* --tick-hash-vas: one more block, these dwords in order */
    int cut;                    /* free-play capture: end at a day-boundary save / a later game start (rh_play.c) */
    const char *preamble;       /* CODE[:BANK[:TOGGLE]]: drive the title to that game start (rh_play.c) */
    int turbo;                  /* --record without realtime pacing (headless tests of the record path) */
    uint32_t live_idle;         /* --live-idle S: a live session exits after S seconds without a command (1800) */
    uint32_t live_until;        /* --live with --trace: stop the replay at this frame (--frames) */
    int live, live_port;        /* --live PORT: serve commands on 127.0.0.1:PORT (0 = pick one → <run>\\live.port); implies --headless */
    const char *snap_test;      /* --snap-test A:B[:K]: savestate self-check (rh_live.c) */
    int profile;                /* --profile FROM: sample the main thread's EIP from tick FROM */
    int d3d_probe;              /* log the real Direct3D 8's adapter answers (rh_d3dprobe.c → rh_dev_ref.h) */
    int headless;               /* fake D3D8 / DirectMusic / DirectShow / DirectInput (rh_dev.c): no GPU, no desktop */
    int standalone;             /* --standalone: data sections only, .text INT3 + the replace hooks' entry thunks (rh_sa.c) */
    int sa_lib;                 /* --standalone-lib: … but what still_retail.tsv names of the static libraries (RT_LIB_LO ..) kept: the port proven while they are being ported */
    int survey;                 /* --standalone-survey: every unhooked --funcs entry traps, counted (rh_sa.c) */
    const char *funcs;          /* --funcs FILE: IDA's entries ("va size" lines) */
    const char *probe;          /* --probe FILE: functions called by hand on a live state, retail against port (rh_hooks.c) */
    const char *mutants; uint32_t mutant_part, mutant_parts;   /* --mutants LIST, --mutant-part K/N: the probes against each planted change (tools/port/MUTATE.md) */
    uint32_t hook_after;        /* --hook-after F: shadows only count calls before frame F (reach a late divergence / hang fast) */
    uint32_t survey_cap;        /* --survey-cap N: hits counted per entry before it is left off (1000) */
} rh_opts_t;

/* the game's two stacks (main thread 16 MB, loader thread 8 MB): fixed for the harness, anywhere for the product */
#ifdef RH_PRODUCT
extern uint32_t rh_stk;
#define RH_STK rh_stk
#else
#define RH_STK 0x58000000u
#endif

extern rh_opts_t O;
extern volatile uint32_t g_frame;
extern FILE *g_log;
void rh_log(const char *fmt, ...);
void rh_fatal(const char *fmt, ...);
void rh_log_flush(void);        /* rhost.log is buffered: flush (each 1000 frames, exceptions, exit) */
void rh_finish(const char *why);   /* end the run now: hash, dumps, RESULT, ExitProcess */
void iat_override(const char *name, void *fn);
int  iat_try(const char *name, void *fn);        /* 0 = retail does not import it */
void *iat_lookup(const char *name);
int  redirect_calls(uint32_t va, void *hook);
void *rh_redirect_target(uint32_t va);           /* the last redirect_calls(va, hook)'s hook, else NULL */

/* rh_heap.c */
int  rh_heap_init(void);
void rh_heap_install(void);
int  rh_heap_ranges(uint32_t (*out)[2], int max);
int  rh_heap_free_payloads(uint32_t (**out)[2]);
void rh_heap_stats(char *buf, size_t n);
int  rh_is_det_addr(uint32_t v);   /* image / host / arena: deterministic address space */
void *rh_heap_meta_save(void);
void rh_heap_meta_restore(void *m);
void rh_heap_meta_free(void *m);

/* rh_files.c */
void rh_files_install(void);
void *rh_files_snap(void);
void rh_files_unsnap(void *s);
void rh_files_snap_free(void *s);

/* rh_handles.c */
void rh_handles_install(void);
long rh_handles_live(void);
uint32_t rh_handles_next(void);
uint32_t rh_dev_events(void);
void *rh_handles_snap(void);
void rh_handles_unsnap(void *s);

/* rh_state.c */
typedef struct { uint64_t full, semantic; uint32_t masked, freed, ranges, bytes; } rh_hash_t;
void rh_state_hash(rh_hash_t *h);
int  rh_state_dump(const char *path);
void rh_state_volatile_add(uint32_t va);
void rh_state_ext_report(void);
uint64_t rh_state_dev_hash(void);                   /* the DEV region in use (--headless), 0 otherwise */
int  rh_fs_pre(void);                               /* full-state shadow: snapshot before retail's call (0 = one is live) */
int  rh_fs_post(void (*port)(void *), void *u, char *why, size_t whyn);   /* → port on the pre-state, compare; 1 diverge, -1 skipped */

/* rh_trace.c */
void rh_trace_init(void);
uint16_t rh_trace_mask(uint32_t frame, int *have);
void rh_trace_after_tick(uint32_t frame);
int  rh_trace_done(uint32_t frame);
int  rh_trace_stalled(uint32_t frame);
void rh_trace_record(uint32_t frame, uint16_t mask);
void rh_trace_record_esc(uint32_t frame);
void rh_trace_finish(void);
const char *rh_trace_status(void);

/* rh_dinput.c */
void rh_dinput_install(void);

/* rh_shot.c */
void rh_shot(const char *tag);
void rh_shot_warm(void);   /* first PrintWindow is blank: warm the DWM surface */
int  rh_shot_on_present(void);        /* wine: shots come from a Present hook */
void rh_shot_arm(const char *tag);   /* shoot the next Present as `tag` */
int  rh_present_hook(void);           /* patch Present once the device exists */
void rh_fb_status(char *out, size_t n);   /* --fb-hash: "fb=… fb_frames=N" */
uint64_t rh_fb_chain(void);
uint64_t rh_fb_last(void);

/* rh_play.c — free-play capture: cuts + the title preamble */
void rh_play_install(void);
int  rh_play_preamble_active(void);
uint16_t rh_play_preamble_mask(void);
void rh_play_after_tick(void);
int  rh_play_cut_pending(void);          /* 0, or the exit code of the pending cut (10 save / 11 start) */
const char *rh_play_cut_reason(void);
void rh_play_finish(const char *why);    /* <run>\cut.json */
const char *rh_play_status(void);
void rh_play_handover(void);             /* rhost.c: the preamble is done — realtime + real input from here */

/* rh_dev.c — --headless devices; their memory is the DEV region (carved from the arena's
 * address range: retail's large-block heap peaks at 50 MB of the 256 MB left to it) */
#define RH_DEV_LO 0x40000000u
#define RH_DEV_HI 0x50000000u
void rh_dev_install(void);
void rh_dev_install_silent(void);   /* real devices, fake audio COM */
void rh_dev_report(void);
int  rh_dev_range(uint32_t *lo, uint32_t *hi);   /* [DEV_LO, top) in use, page-rounded; 0 = not headless */
uint32_t rh_dev_committed(void);

/* rh_snap.c — in-process savestates (rh_dev.c's DEV region makes the state complete) */
void rh_snap_install(void);
void rh_snap_register(const char *name, void *p, size_t n);   /* a plain host-state block saved with every savestate */
void rh_snap_committed(uint32_t lo, uint32_t hi);   /* a deterministic region committed fresh pages */
void rh_snap_decommitted(uint32_t lo, uint32_t hi); /* after a VirtualFree there: tracked pages left uncommitted → gone */
int  rh_snap_fault(EXCEPTION_POINTERS *e);          /* 1 = a write-track fault, handled: continue */
void rh_snap_touch(const void *p, size_t n);        /* before the system writes [p, p+n) of retail memory */
int  rh_snap_anchor(void);                          /* base copy + write tracking; live savestates rebased (sparse) */
int  rh_snap_dropped(void);                         /* savestates the last anchor had to drop (slab pool full) */
int  rh_snap_take(void);                            /* → id >= 1, 0 = not anchored / pool exhausted */
int  rh_snap_restore(int id);
void rh_snap_free(int id);
int  rh_snap_frame(int id);
long rh_snap_diff(int id, uint32_t lo, uint32_t hi, void (*cb)(uint32_t va, uint32_t was, uint32_t now, void *u), void *u);
int  rh_snap_anchored(void);
uint32_t rh_snap_dirty(void);
void rh_snap_pool(int *snaps, int *max_snaps, unsigned *mb, unsigned *cap_mb);
void rh_snap_stats(char *buf, size_t n);

/* rhost.c: the tick hook's coroutine */
void rh_step(void);                                 /* host stack: run one whole tick, boundary to boundary */
void rh_game_stack(uint32_t *lo, uint32_t *n);      /* retail's live main-stack bytes at a boundary */

/* rh_live.c — --live PORT: the command server (step / read / savestate / search) + --snap-test */
void rh_live_install(void);
void rh_live_main(void);
uint16_t rh_live_mask(uint32_t frame, int *have);
void rh_live_note_esc(uint32_t frame);
void rh_text_begin(void);
void *rh_text_snap(void);
void rh_text_unsnap(void *blob);
void rh_live_note_rngseed(uint32_t frame, uint32_t v);
void rh_snap_selftest(void);
const char *rh_snap_test_status(void);
void *rh_trace_snap(void);
void rh_trace_unsnap(void *blob);
void rh_trace_post_esc(void);                       /* rh_trace.c: the ESC key press, as a trace's {"esc"} op posts it */

/* rh_d3dprobe.c */
void rh_d3dprobe_install(void);
void rh_d3dprobe_device(void);

/* rh_pin.c — host pins (reference answers for CPUID, OS, registry, metrics, GetProcAddress, display mode) */
void rh_pin_install(void);
void rh_pin_report(char *buf, size_t n);
void rh_pin_cpuid(uint32_t leaf, uint32_t r[4]);
#define RH_PROBE_CPU 0x9c47fc0u                     /* a probe's own processor (tools/port/probelib.py cpu()): in retail's memory, so that the questions are compared */
#define RH_PROBE_CPU_MAGIC 0x55504321u

/* rh_hooks.c */
void rh_hooks_install(void);
void rh_probe_boundary(void);
extern const char *rh_probe_line;                  /* the probe being run, for a crash's log */
extern void (*rh_mutant_out)(const char *why);     /* set while a mutant runs: a fatal error ends the mutant, not the run (does not return then) */
extern void (WINAPI *rh_probe_exit)(uint32_t code); /* set while a probe's half runs: ExitProcess ends that half (does not return then) */
void rh_probe_save(void);
void rh_probe_poke(uint32_t va);                    /* a dword the probe is about to write */
void rh_probe_restore(void);
int rh_probe_unseen(void);                           /* pages of the probe just compared that changed and that the kernel did not name */
void *rh_probe_keep(void);                         /* retail's outcome of the probe just compared, for rh_probe_again */
int rh_probe_again(const void *kept, void (*port)(void *), void *u, char *why, size_t whyn);   /* the port alone against it: 0 equal, 1 not */
void rh_probe_broken(void);                        /* the port did not come back: before rh_probe_restore */
uint64_t rh_dev_stream_hash(void);                  /* --headless: every state and draw call the device got, with vertices and matrices */
void rh_hooks_report(void);

/* rh_sa.c — the standalone + its survey */
void rh_sa_lib(const char *exe_abs);              /* --standalone-lib: the libraries' code, right after the map */
extern int rh_sa_counting;
void rh_sa_gate(uint32_t fn);                               /* a retail call gate is about to call fn */
void rh_sa_thunk(uint32_t va, void *to, const char *name);  /* jmp rel32 at a replace hook's entry */
void rh_sa_thunks_done(void);
void rh_sa_install(const char *exe_abs, const void *img);   /* last patch: the seal + audit + trap / the survey's traps */
void rh_sa_report(void);                                    /* survey.txt */

/* ---- the product, chantelise-standalone.exe (every host file -DRH_PRODUCT; rh_product.c) ---- */
#ifdef RH_PRODUCT
void rh_product_fatal(const char *text);                    /* logged, a message box, the process ends */
void rh_product_cpuid(uint32_t leaf, uint32_t r[4]);
void rh_product_present(void);                              /* rh_shot.c: before each Present once rh_present_hook has run */
LONG CALLBACK flush_veh(EXCEPTION_POINTERS *e);
void rh_stacks_init(void);                                  /* rhost.c */
uint32_t rh_on_main_stack(void *fn, void *arg);
uint32_t rh_on_work_stack(void *fn, void *arg);
/* the trampoline's state of one thread (rh_hooks.c): one set is live, the two threads' turns exchange it (rh_product.c "turns") */
typedef struct { void *hf; uint32_t *gk, *ge; int hd, gn; uint32_t top, wtop; } rh_ctx;
void rh_ctx_new(rh_ctx *c);
void rh_ctx_save(rh_ctx *c);
void rh_ctx_load(const rh_ctx *c);
void rh_hooks_where(char *out, size_t n);                   /* the port functions being run, innermost first */
extern volatile LONG rh_main_waits;                         /* the main thread wants its turn: the loader gives it at the next function it enters .. */
void rh_loader_yield(void);                                 /* .. unless one is under way that a second thread must not enter */
int rh_whole(void);                                         /* such a one is under way in the thread whose turn it is (rh_hooks.c) */
struct IDirect3DDevice8;
int rh_enlarge(struct IDirect3DDevice8 *d, HWND w, const RECT *to, HRESULT *result);   /* rh_enlarge.c: full screen, the picture smoothly enlarged */
void rh_enlarge_forget(void);
int rh_my_turn(void);                                       /* the thread that asks is the one whose trampoline state is live */
#endif
