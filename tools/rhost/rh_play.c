/* rh_play.c — free-play capture (cuts + the title preamble). openrecet drives Recettear's title menu
 * here; Chantelise's title / save layout are not RE'd yet, so this is the inert interface.
 * PORT-DEBT(rhost-play, docs/port-debt.md): fork openrecet's once docs/game/ knows the title menu. */
#include "rhost.h"

void rh_play_install(void) { if (O.cut || O.preamble) rh_fatal("--cut / --preamble: not implemented for Chantelise yet (rh_play.c)"); }
int  rh_play_preamble_active(void) { return 0; }
uint16_t rh_play_preamble_mask(void) { return 0; }
void rh_play_after_tick(void) {}
int  rh_play_cut_pending(void) { return 0; }
const char *rh_play_cut_reason(void) { return ""; }
void rh_play_finish(const char *why) { (void)why; }
const char *rh_play_status(void) { return ""; }
