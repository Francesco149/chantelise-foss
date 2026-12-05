/* rh_hooks.c — hook table: retail function VA → OFF | SHADOW | REPLACE (port code).
 * Forked from openrecet's (Recettear port rows dropped; Chantelise has no port yet).
 *
 *   --hook shadow:step
 *
 * Kinds of registry entry:
 *   RET   pure-ish function: returns a value, reads globals, may write a few listed
 *         state words. SHADOW = run retail, roll back the words, run the port,
 *         compare return + words, keep retail's. REPLACE = run only the port.
 *   STATE void function with arbitrary side effects: SHADOW = rh_shadow() full-state
 *         compare (snapshot .data + heap arena); port NULL ⇒ retail vs retail
 *         (determinism self-check). Skipped while a retail worker thread is live.
 * Every hook is a direct-call-site rewrite (redirect_calls); retail stays callable
 * at its VA. A port function must never call its own retail VA.
 * Add a port function = one wrapper + one table row (CLAUDE.md porting loop step 3). */
#include "rhost.h"

extern volatile LONG g_live_threads;
typedef enum { OFF, SHADOW, REPLACE } mode_t_;
typedef struct {
    const char *name; uint32_t va; int is_state;
    void *hook;                    /* call-site target */
    mode_t_ mode; int sites;
    long calls, mism, skipped;
    char first[200];
} hook_t;

enum { H_STEP, NH };
static hook_t H[NH];
static void note(hook_t *h, const char *fmt, ...)
{
    h->mism++;
    char b[200]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    if (!h->first[0]) snprintf(h->first, sizeof h->first, "f%u %s", g_frame, b);
    if (h->mism <= 20) rh_log("  DIVERGE %s f%u: %s\n", h->name, g_frame, b);
}

static void state_hook(hook_t *h)
{
    h->calls++;
    if (g_live_threads) { h->skipped++; ((void (__cdecl *)(void))(uintptr_t)h->va)(); return; }
    char why[256];
    int r = rh_shadow(h->va, h->name, NULL, why, sizeof why);
    if (r > 0) note(h, "%s", why); else if (r < 0) h->skipped++;
}
static void __cdecl hook_step(void) { state_hook(&H[H_STEP]); }

static hook_t H[NH] = {
    /* FUN_00466030: one logic step (pad poll + scene update + bgm/menu), called fps-mode+1 times per
     * pacer tick — retail-vs-retail rh_shadow self-check of the snapshot machinery */
    [H_STEP] = { "step", VA_STEP, 1, (void *)hook_step },
};

void rh_hooks_install(void)
{
    if (!O.hooks) return;
    char spec[1024]; snprintf(spec, sizeof spec, "%s", O.hooks);
    for (char *tok = strtok(spec, ","); tok; tok = strtok(NULL, ",")) {
        char *c = strchr(tok, ':');
        if (!c) rh_fatal("bad --hook item '%s' (want mode:name)", tok);
        *c = 0;
        mode_t_ m = !strcmp(tok, "shadow") ? SHADOW : !strcmp(tok, "replace") ? REPLACE : !strcmp(tok, "off") ? OFF : (mode_t_)-1;
        if ((int)m < 0) rh_fatal("bad hook mode '%s'", tok);
        hook_t *h = NULL;
        for (int i = 0; i < NH; i++) if (!strcmp(H[i].name, c + 1)) h = &H[i];
        if (!h) rh_fatal("unknown hook '%s'", c + 1);
        if (h->is_state && m == REPLACE) rh_fatal("%s: STATE hooks have no port body yet (shadow only)", h->name);
        h->mode = m;
        if (m != OFF) h->sites = redirect_calls(h->va, h->hook);
        rh_log("hook %s %s @%08x: %d call sites\n", tok, h->name, h->va, h->sites);
    }
}

void rh_hooks_report(void)
{
    for (int i = 0; i < NH; i++) {
        hook_t *h = &H[i];
        if (h->mode == OFF) continue;
        rh_log("hook-result %s %s calls=%ld diverge=%ld skipped=%ld%s%s\n", h->mode == SHADOW ? "shadow" : "replace",
               h->name, h->calls, h->mism, h->skipped, h->first[0] ? " first: " : "", h->first);
    }
}
