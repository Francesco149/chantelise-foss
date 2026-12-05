/* rh_trace.c — input for rhost: scenario trace replay, human recording, flattening.
 *
 * Replay: tests/scenarios/<s>/trace.jsonl through the port's own parser/state
 * machine (input_segtrace.c, copied from openrecet src/). Anchor-segmented traces resolve their {wait}s
 * against the anchor predicates below (Chantelise: BOOT only, see anchors_tick);
 * a FLAT trace (no {wait}) is plain frame-absolute input from boot. Because rhost
 * is deterministic, every anchor resolves to a fixed frame, so --flatten writes the
 * replay as a flat trace that needs no anchors and replays identically.
 * Honoured ops: frame/buttons, wait, esc, rngseed. Cross-process pins
 * ({phasepin} {gsimpin} {bgnpcpin} {playtimepin} {*loadpin}) are ignored: they
 * existed to align two processes and retail runs natural here.
 *
 * Recording (--record, realtime): the real DInput poll result (slot-0 mask) is
 * logged per change, ESC keydowns via a WndProc subclass → a flat trace. */
#include "rhost.h"
#include "input_segtrace.h"

static struct input_segtrace g_seg; static int g_seg_on;
static uint32_t g_done_at, g_last_seg_change, g_last_seg = 0xffffffffu;
static long g_anchor_count, g_esc_count;
static HWND g_hwnd;
static FILE *g_flat;                     /* --flatten / --record output */
static uint16_t g_flat_last = 0xffff;
static char g_status[256];

static void flat_open(const char *path, const char *why)
{
    g_flat = fopen(path, "w");
    if (!g_flat) { rh_log("cannot write %s\n", path); return; }
    fprintf(g_flat, "# rhost flat trace (%s): frame-absolute from boot; replays deterministically in rhost\n", why);
    if (O.has_seed) fprintf(g_flat, "{\"rngseed\": [0, %u]}\n", O.seed);
}

static BOOL CALLBACK find_wnd(HWND h, LPARAM lp)
{ DWORD pid; GetWindowThreadProcessId(h, &pid); if (pid == GetCurrentProcessId() && IsWindowVisible(h)) { *(HWND *)lp = h; return FALSE; } return TRUE; }
/* retail's own HWND global first: without a desktop (--headless under wine's null driver, session 0) the
 * window may not count as visible, and the ESC posts went nowhere */
static HWND game_hwnd(void)
{
    if (!g_hwnd) g_hwnd = (HWND)(uintptr_t)G32(DAT_HWND);
    if (!g_hwnd) EnumWindows(find_wnd, (LPARAM)&g_hwnd);
    return g_hwnd;
}

static void seg_esc(void *u)
{
    (void)u;
    HWND h = game_hwnd();
    if (h) { PostMessageA(h, WM_KEYDOWN, VK_ESCAPE, 0x00010001); PostMessageA(h, WM_KEYUP, VK_ESCAPE, 0xC0010001); }
    g_esc_count++;
    if (O.live) rh_live_note_esc(g_frame);
    if (g_flat) fprintf(g_flat, "{\"esc\": %u}\n", g_frame);
}
static void seg_rngseed(uint32_t v, void *u)
{
    (void)u; G32(DAT_RNG) = v;
    if (O.live) rh_live_note_rngseed(g_frame, v);
    if (g_flat) fprintf(g_flat, "{\"rngseed\": [%u, %u]}\n", g_frame, v);
}

/* ---- anchors ----
 * Chantelise predicates (docs/findings/title-flow.md): scene dword 0x9b27284 (dispatcher FUN_00459170),
 * the title state of FUN_0047c650 (submode 0x9e9f208, fade 0x9e9f204 0..10, menu-confirm counter 0x9e9f21c,
 * yes/no box 0x9e9f220, game-start countdown 0x9e9f200). Each name fires on the frame its predicate turns true.
 * Event script + message window + speech bubble (docs/findings/dialogue.md): event active 0x9b2728c == 1
 * (the dispatcher runs FUN_0045ada0 then), script table ptr 0x52a184 (12-byte {fn, a, b}) at index
 * 0x9e0c174, wait timer 0x9e0c310, message history count 0x9e0bfd0, shown row start 0x9e0bfd8 (-1 = none),
 * log cursor 0x9e0c16c (-1 = live), pause 0x9e0bb4c, input-ready counter 0x9e0bb40 (FUN_0045c1d0 accepts at
 * >= 15); bubble age 0x57cdd8 (0 = closed).
 * Not yet: field / load / pause state (PORT-DEBT(rhost-anchors, docs/port-debt.md)). */
static const char *const k_scene_anchor[16] = {
    "SCENE0", "SCENE1", "SCENE2", "SCENE3", "SCENE4", "SCENE5", "SCENE6", "SCENE7",
    "SCENE8", "SCENE9", "SCENE10", "SCENE11", "SCENE12", "SCENE13", "SCENE14", "SCENE15" };
static struct { int init, scene, tmenu, tslots, evt, msgn, msgon, msgrdy, bub; } A;
/* the event script's current opcode fn (0 when the table pointer is not readable) */
static uint32_t evt_opcode(void)
{
    uint32_t tab = *(volatile uint32_t *)(uintptr_t)0x52a184, i = *(volatile uint32_t *)(uintptr_t)0x9e0c174;
    if (!tab || i > 0x100000u) return 0;
    uint32_t a = tab + i * 12u;
    MEMORY_BASIC_INFORMATION mi;
    if (!VirtualQuery((void *)(uintptr_t)a, &mi, sizeof mi) || mi.State != MEM_COMMIT || (mi.Protect & (PAGE_NOACCESS | PAGE_GUARD))
        || a + 4 > (uint32_t)(uintptr_t)mi.BaseAddress + (uint32_t)mi.RegionSize) return 0;
    return *(volatile uint32_t *)(uintptr_t)a;
}
static void anchor_fire(const char *name, uint32_t frame)
{
    g_anchor_count++;
    if (O.log_anchors) rh_log("anchor %s @%u rng=%08x\n", name, frame, G32(DAT_RNG));
    if (g_seg_on) input_segtrace_on_anchor(&g_seg, name, frame);
}
static void anchors_tick(uint32_t frame)
{
    #define R(va) (*(volatile int32_t *)(uintptr_t)(va))
    int scene = R(0x9b27284);
    /* title main menu / slot picker taking input: no fade, no confirm delay, no yes/no box, no start countdown */
    int tidle = scene == 0 && R(0x9e9f200) == 0 && R(0x9e9f220) == 0;
    int tmenu = tidle && R(0x9e9f208) == 0 && R(0x9e9f204) == 0 && R(0x9e9f21c) == 0;
    int tslots = tidle && R(0x9e9f208) == 1 && R(0x9e9f204) == 10;
    int evt = R(0x9b2728c) == 1, msgn = R(0x9e0bfd0), msgon = evt && R(0x9e0bfd8) >= 0;   /* 0x9e0bfd8 is 0 before the first event init */
    /* the next FUN_0045ada0 runs the script (timer done, log closed, not paused) and its opcode is the
     * wait-for-confirm FUN_0045c1d0 past its 15-tick guard: a confirm edge now advances the script */
    int msgrdy = evt && msgon && R(0x9e0c310) <= 0 && R(0x9e0c16c) == -1 && R(0x9e0bb4c) == 0 && R(0x9e0bb40) >= 15
                 && evt_opcode() == 0x45c1d0;
    int bub = R(0x57cdd8) != 0;
    if (!A.init) {
        A.init = 1; anchor_fire("BOOT", frame);
        A.scene = -1;
    }
    if (scene != A.scene && scene >= 0 && scene < 16) anchor_fire(k_scene_anchor[scene], frame);
    if (A.scene == 0 && scene != 0) anchor_fire("GAME_START", frame);
    if (A.scene > 0 && scene == 0) anchor_fire("TITLE_RETURN", frame);
    if (A.scene != 10 && scene == 10) anchor_fire("PROLOGUE_START", frame);
    if (A.scene == 10 && scene != 10) anchor_fire("PROLOGUE_END", frame);
    if (!A.tmenu && tmenu) anchor_fire("TITLE_MENU_READY", frame);
    if (!A.tslots && tslots) anchor_fire("TITLE_SLOTS_READY", frame);
    if (!A.evt && evt) anchor_fire("EVENT_START", frame);
    if (A.evt && !evt) anchor_fire("EVENT_END", frame);
    if (msgn > A.msgn && msgon) anchor_fire("DLG_SHOW", frame);
    if (!A.msgrdy && msgrdy) anchor_fire("DLG_READY", frame);
    if (A.msgon && !msgon) anchor_fire("DLG_CLEAR", frame);
    if (!A.bub && bub) anchor_fire("BUBBLE_OPEN", frame);
    if (A.bub && !bub) anchor_fire("BUBBLE_CLOSE", frame);
    A.scene = scene; A.tmenu = tmenu; A.tslots = tslots;
    A.evt = evt; A.msgn = msgn; A.msgon = msgon; A.msgrdy = msgrdy; A.bub = bub;
    #undef R
}

/* ---- legacy "<frame> <hexmask>" script ---- */
static struct { uint32_t frame; uint16_t mask; } *g_m; static int g_nm, g_im; static uint16_t g_msticky;

/* ---- recording: WndProc subclass logs ESC ---- */
static WNDPROC g_orig_wp;
static LRESULT CALLBACK rec_wndproc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    static int n_keys;
    if (m == WM_KEYDOWN && w == VK_ESCAPE && !(l & 0x40000000)) rh_trace_record_esc(g_frame);
    if (m == WM_ACTIVATE) rh_log("rec: WM_ACTIVATE %u minimized=%u (frame %u)\n", LOWORD(w), HIWORD(w), g_frame);
    if (m == WM_KEYDOWN && n_keys < 8) { n_keys++; rh_log("rec: WM_KEYDOWN vk=%02x (frame %u) — the window has keyboard focus\n", (unsigned)w, g_frame); }
    /* closing the window ends the recording at THIS frame, before retail's exit
     * prompt/shutdown mutate state, so a replay to the same frame compares equal */
    if (m == WM_CLOSE) rh_finish("window-closed");
    return CallWindowProcA(g_orig_wp, h, m, w, l);
}

void rh_trace_post_esc(void) { seg_esc(NULL); }

/* savestates: g_seg's cursor is a plain block (rh_trace_init registers it), but each ESC /
 * rngseed op carries its own `fired` flag in the segment arrays — a restore that goes back
 * over one must re-arm it (--snap-test; a live session only restores past its replay) */
void *rh_trace_snap(void)
{
    if (!g_seg_on) return NULL;
    size_t n = 0;
    for (size_t i = 0; i < g_seg.n_segs; i++) n += g_seg.segs[i].n_escs + g_seg.segs[i].n_setrngs;
    uint8_t *b = malloc(n + 1), *p = b;
    for (size_t i = 0; i < g_seg.n_segs; i++) {
        struct seg_segment *sg = &g_seg.segs[i];
        for (size_t k = 0; k < sg->n_escs; k++) *p++ = (uint8_t)sg->escs[k].fired;
        for (size_t k = 0; k < sg->n_setrngs; k++) *p++ = (uint8_t)sg->setrngs[k].fired;
    }
    return b;
}
void rh_trace_unsnap(void *blob)
{
    if (!g_seg_on || !blob) return;
    const uint8_t *p = blob;
    for (size_t i = 0; i < g_seg.n_segs; i++) {
        struct seg_segment *sg = &g_seg.segs[i];
        for (size_t k = 0; k < sg->n_escs; k++) sg->escs[k].fired = *p++;
        for (size_t k = 0; k < sg->n_setrngs; k++) sg->setrngs[k].fired = *p++;
    }
}

void rh_trace_init(void)
{
    rh_snap_register("trace.seg", &g_seg, sizeof g_seg); rh_snap_register("trace.A", &A, sizeof A);
    rh_snap_register("trace.done", &g_done_at, sizeof g_done_at); rh_snap_register("trace.lsc", &g_last_seg_change, sizeof g_last_seg_change);
    rh_snap_register("trace.ls", &g_last_seg, sizeof g_last_seg); rh_snap_register("trace.ac", &g_anchor_count, sizeof g_anchor_count);
    rh_snap_register("trace.ec", &g_esc_count, sizeof g_esc_count); rh_snap_register("trace.fl", &g_flat_last, sizeof g_flat_last);
    if (O.trace) {
        if (!input_segtrace_load(O.trace, &g_seg)) rh_fatal("trace parse failed: %s", O.trace);
        input_segtrace_set_rngseed_cb(&g_seg, seg_rngseed, NULL);
        input_segtrace_set_esc_cb(&g_seg, seg_esc, NULL);
        g_seg_on = 1;
        rh_log("trace %s: %u segments\n", O.trace, (unsigned)g_seg.n_segs);
    } else if (O.masks) {
        FILE *f = fopen(O.masks, "r"); unsigned fr, m; int cap = 0;
        while (f && fscanf(f, "%u %x", &fr, &m) == 2) {
            if (g_nm == cap) { cap = cap ? cap * 2 : 256; g_m = realloc(g_m, cap * sizeof *g_m); }
            g_m[g_nm].frame = fr; g_m[g_nm].mask = (uint16_t)m; g_nm++;
        }
        if (f) fclose(f); else rh_fatal("cannot read %s", O.masks);
    }
    if (O.record) flat_open(O.record, "human recording");
    else if (O.flatten) flat_open(O.flatten, O.trace ? O.trace : "mask script");
}

/* called from the input hook (pre-sim) — returns the scripted mask */
uint16_t rh_trace_mask(uint32_t frame, int *have)
{
    uint16_t m = 0;
    *have = 1;
    if (g_seg_on) m = input_segtrace_tick(&g_seg, frame, NULL, NULL);
    else if (g_nm) { while (g_im < g_nm && g_m[g_im].frame <= frame) g_msticky = g_m[g_im++].mask; m = g_msticky; }
    else *have = 0;
    /* also without a script (m = 0): after a --preamble's last tap the flat trace must release it */
    if (g_flat && !O.record && m != g_flat_last) { fprintf(g_flat, "{\"frame\": %u, \"buttons\": \"0x%04x\"}\n", frame, m); g_flat_last = m; }
    return m;
}

/* --record (real input or the --preamble's taps) / --flatten of a --preamble: one line per change */
void rh_trace_record(uint32_t frame, uint16_t mask)
{
    if (!g_flat) return;
    if (O.record && !g_orig_wp && game_hwnd()) g_orig_wp = (WNDPROC)(LONG_PTR)SetWindowLongA(g_hwnd, GWL_WNDPROC, (LONG)(LONG_PTR)rec_wndproc);
    if (mask != g_flat_last) {
        fprintf(g_flat, "{\"frame\": %u, \"buttons\": \"0x%04x\"}\n", frame, mask);
        if (O.record) fflush(g_flat);          /* a crash keeps every input */
        g_flat_last = mask;
    }
}
void rh_trace_record_esc(uint32_t frame) { if (g_flat) { fprintf(g_flat, "{\"esc\": %u}\n", frame); fflush(g_flat); } }

void rh_trace_after_tick(uint32_t frame)
{
    anchors_tick(frame);
    if (g_seg_on && g_seg.cur_seg != g_last_seg) { g_last_seg = g_seg.cur_seg; g_last_seg_change = frame; }
    if (g_seg_on && !g_done_at && g_seg.n_segs && g_seg.cur_seg + 1 >= g_seg.n_segs &&
        g_seg.cur_entry >= g_seg.segs[g_seg.cur_seg].n_entries)
        g_done_at = frame + O.tail;
    if (!g_seg_on && g_nm && !g_done_at && g_im >= g_nm) g_done_at = frame + O.tail;
}
int rh_trace_done(uint32_t frame) { return g_done_at && frame >= g_done_at; }
/* an anchor-segmented trace whose current {wait} never resolves would spin forever */
int rh_trace_stalled(uint32_t frame)
{
    return g_seg_on && !g_done_at && O.stall_frames && g_seg.cur_seg < g_seg.n_segs &&
           g_seg.segs[g_seg.cur_seg].has_wait && frame - g_last_seg_change > O.stall_frames;
}

void rh_trace_finish(void)
{
    if (g_flat) { fprintf(g_flat, "{\"frame\": %u, \"buttons\": \"0x%04x\"}\n", g_frame, g_flat_last == 0xffff ? 0 : g_flat_last); fclose(g_flat); g_flat = NULL; }
}

const char *rh_trace_status(void)
{
    if (g_seg_on)
        snprintf(g_status, sizeof g_status, "seg %u/%u last_anchor=%s complete=%d anchors=%ld esc=%ld",
                 (unsigned)g_seg.cur_seg, (unsigned)g_seg.n_segs, g_seg.base_anchor[0] ? g_seg.base_anchor : "-",
                 g_done_at != 0, g_anchor_count, g_esc_count);
    else
        snprintf(g_status, sizeof g_status, "masks %d/%d complete=%d anchors=%ld", g_im, g_nm, g_done_at != 0, g_anchor_count);
    return g_status;
}
