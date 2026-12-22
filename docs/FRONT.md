# FRONT — the active front

## Now: Phase 0 (`docs/plans/phase0-foundation.md`)

Done 2026-12-05: repo; exe identity + SteamStub 2.1 unpack (boots under wine); IDA export of
Chantelise + the Recettear reference; crosswalk + `docs/findings/engine-overlap.md`; archive read
with openrecet's extractor (952 entries).

Done 2026-12-05 (2): 0.5 KB pack (`tools/ida/gen_knowledge.py`: 55 Recettear names on Chantelise VAs
via the crosswalk, 513 on the reference; class recovery skipped: game code is plain C, the 62 thiscall fns
are D3DX8, no RTTI) + fresh export. 0.6 **rhost fork** (`tools/rhost/`, `C:\chf-rhost\`, task
`chf-rhost-runner`): `det boot -n 3` PASS on Windows and wine (one `state_sem` each), host pins
(`rh_pin.c`, CPUID → MMX-only reference), `docs/findings/rhost-boot.md`.

0.7 partial: `--headless` works and is **identical across hosts** (Windows ≡ wine `state_sem`, same
`C:\chf-rhost` paths under wine); adapter re-probed (caps = openrecet's reference); `--snap-test` PASS.

0.7 (2): title / scene / prologue RE (`docs/findings/title-flow.md`) → anchors in `rh_trace.c` → first
scenario `tests/scenarios/title-newgame` (title → slot 1 new game → prologue skipped → field, Chante's first
dialogue at f1400); `det` PASS on Windows + wine, real + headless; **`headless-check` PASS** (headless ≡
Windows real devices after 2 fake-device fixes); `volatile.txt` recalibrated on the field (590 slots).

0.7 (3): **screen text** (`docs/findings/screen-text.md`): sinks `0x466d00` (font_draw_text) + `0x40a750`
(dialogue row, reveal budget); `--live` `text` shows the title menu, slot picker and Chante's dialogue; thunks
leave `sem` equal to a plain replay.

0.7 (4): **dialogue** (`docs/findings/dialogue.md`): event script / message window / bubble RE'd → anchors
`EVENT_START/END`, `DLG_SHOW/READY/CLEAR`, `BUBBLE_OPEN/CLOSE`; scenario `tests/scenarios/intro-event`
(19 messages confirmed at DLG_READY → EVENT_END @1773 → first speech bubble): `det` PASS Windows real
(1 sem `a98dfd129dede6a4`), wine real + headless; `headless-check` PASS (glyph-texture table
`0x9e6d824[200]` added to `volatile.txt`); title-newgame headless-check still PASS.

0.7 (5): **`rd`** forked (`./rd`, `tools/drive/`, card `DRIVER.md`): `rd new R --from fresh` → `rd text` shows the
title menu → slot picker → prologue → Chante's first dialogue; savestates / undo / scan / search / check / verify /
file on wine (and one `RD_HOST=win` session: verify `--real` MATCH). Input bits re-measured: held `0x1` = right,
`0x2` = left (title-flow.md corrected). Scenario `title-newgame-rd` filed by `rd`.

0.7 (6) / 0.11 head (2026-12-06): **field state** (`docs/findings/field-state.md`): player `px/py/pz`, `hp` (float) /
`maxhp`, save-slot struct `0x9c3c368 + 17068·slot`, `ptime`, `map` → `vars.json`; field buttons (0x10 attack, 0x20
jump, 0x80 camera; dash) confirmed in the meadow tutorial (run `fld`); scene-1 overlay flags → handlers (leads).
**`docs/game/` written** (walkthrough, bosses, mechanics, side-content, exercise-checklist): full route from
guides + the game's manual / data; every fact a lead until `[RD]`.

0.8 partial (2026-12-06): **real-device runs silent by default** (fake DirectMusic / DirectShow + real D3D8; `--audible`
opts out; Windows `headless-check intro-event` PASS with it); **`--fb-hash`** render gate; **per-scenario volatile**;
**`corpus --bless/--check`** (`expected.TARGET[-headless].json`: end state + sem series / fb chain every 600 f) —
4/4 PASS on all four kinds incl. `leg-01-plains` (wine / win × real / headless; win real ≡ win headless ≡ wine headless
`state_sem`).
Hashes now **stable across rhost builds** (CRT `_acmdln` pointed into rhost's `.bss`: fixed page `0x5a010000`).
Left for 0.8: chain leaves (when legs chain), hookbisect + undef record / feed (with the first replace hooks, 0.9);
**device pointers in retail memory**: `leg-01-plains` showed real ≠ headless (39 slots: D3D object pointers stored as the
Plains / town load — real: driver memory 0x1c..; headless: rh_dev region 0x40..0x50) and Windows real flaking run to run
in town. Fixed **by structure** where RE'd: texture records `{IDirect3DTexture8*, w, h, mode}` (ctor `sub_45C120`, D3DX
`sub_49459B` writes +0): every record the loaders are handed (`rhost-boot.md`) → +0 in the global `volatile.txt`; left
per scenario (real vs headless only, not run to run): `0x9e4f204..0x9e4f23c` (a dword array), records in the VirtualAlloc
region `0x5004xxxx`, arena `0x200955e8` → RE those types the same way (xfile models / renderer). Value masking (OSS semv) is the fallback, but rh_dev's region 0x40..0x50
overlaps common floats (2.0..1e10): move the region to a float-rare range first if it comes to that. **wine real `--fb-hash`**
runs ~45 fps (a 1024×768 readback per Present: 18k frames ≈ 7 min): hash on the GPU side or sample if it bites.

**Campaign done — the game is finished** (2026-12-06..08): 19 legs (+ splits) played by driver agents inside rhost, from the meadow
tutorial to the credits and the post-game save, every leg `rd check` PASS + `rd verify` MATCH re-run by the orchestrator and blessed ×4
in the corpus (`tests/scenarios/leg-*`; chain saves `save:DIGEST` in `$CHF_EPHE/saves/`, never committed). Leg-by-leg record → `PROGRESS.md`
"campaign legs 1–19". Game knowledge → `docs/game/*` `[RD legNN]` lines; tools grown along the way → `tools/drive/DRIVER.md`.

**Leg 19 accepted — the ending** (2026-12-08): `tests/scenarios/leg-19-showdown` (from `leg-18-silhouette`, 62,941 f): The Showdown
(Archdevil body immune outside a 600-tick window per 4-stone summon; 6 windows) f31617 → The Last Battle (3 Chante shots on Elma's light,
last form by 84 Chante shots) f46413 → scripted final throw (no input read) f47288 → credits f50331 → 'Save your victory data?' Yes → title
with Credits / Event Player / Jukebox unlocked f62430; save = **`save:f110433238e75ecb`** (cleared game). Soul Pendant never spent. Driver +
orchestrator check PASS (9 steps), verify MATCH (sem 473f5da1), f47495 / f56331 / f62941 looked at. Hidden chests left (code-read): The
Showdown = a Darkness Crystal charged hit (stage 38), The Last Battle = all 3 magic circles.

**Open driver-tool gaps** (from legs 11–19, not yet fixed): walls / side collision not in the mesh (first-run replans); `fight` counts
shared-hp actors twice, can't skip armored targets, can't judge a kill through an input-locked phase, misses flying hands at y 6;
`chase --pool obj` can't demand "newest stone = kind K"; no "cast exactly N" action (a partial release once); 598-token expression limit;
trap states (every path hit inside the look-ahead) need manual rewinds; no wait-for-menu-input helper; `scan --at-run` replays from boot.

**0.9 + 0.10 skeleton** (2026-12-08): `src/` port (`retail_data.h` `RETAIL_GLOBAL` / `RETAIL_STATIC` at retail VAs, `sysapi.h`,
first ports: CRT `rand`, `rand01`, the logic step, the frame pacer + its leaves), rhost hooks = DE's stack-neutral trampoline + retail
call gates (`tools/rhost/README.md` "Port hooks"), `rhost.py corpus --check --verify|--hybrid`, `tools/ida/spdelta.py`, host tests
(`tests/host`); `--standalone` (data-only map, INT3 `.text`, audit OK, first hit = CRT `start` 0x4c2ec9) and `standalone-survey` →
`$CHF_EPHE/standalone/worklist.tsv`. Evidence → `PROGRESS.md` 2026-12-08.

**Standalone loop batch 1** (2026-12-08 (2)): scene update `0x459170`, audio update `0x47b790`, loader entries `0x458880` / `0x4589b0` /
`0x458960` ported; hybrid 27/27 + verify 27/27 (0 divergences) → `PROGRESS.md`. The logic step now runs no retail code of its own: its
frontier moves to the scene / audio gates' callees: re-survey → 1,143 reached, **frontier 50** (worklist.tsv; `port` caller kind on
`0x437690` / `0x4405d0` looks misclassified: check).

**Standalone loop batch 2** (2026-12-08 (3)): the scene update's small callees (fade ×4, busy / timers, loader starts, field tick,
bubble timers, `0x447490`, `tex_free8`, glyph-cache stats, title bgm pick: 14 fns, shared gate `src/gate.h`); hybrid 27/27, verify 27/27;
rhost `rh_fs` nesting fix → `PROGRESS.md`. Re-survey: 1,129 reached, **frontier 44** (`port` kind on `0x437690` / `0x4405d0` explained:
retail tail jmps inside gated callees). Batch 3 leads (small, read): `0x40b0b0` `0x447400` `0x45ab70` `0x41b070` `0x41b0a0`;
`0x45e2a0` (Releases COM textures: replace only).

**Standalone loop batch 3** (2026-12-09): 20 small frontier fns (timers, map-kind tick, slot reset, player set, event start, staff roll,
title menu, bgm volume, texture-group free, 7 asset loaders, release all, chr swap; `src/event.c` `src/ending.c` `src/assets.c`); hybrid
27/27, verify 27/27. Two shadows split state silently through host handles (fopen / CreateFont): now replace only, and rhost skips a
shadowed call that opens a handle → `PROGRESS.md`. Re-survey: 1,109 reached, **frontier 40**. Batch 4 leads (small): `0x405530`
`0x430740` `0x479030` `0x458b40` `0x45e260` `0x45ad60` `0x45e690` `0x4648b0` `0x406310`; then the boss ticks `0x43f270` …, `0x46e070`,
read_asset `0x45e2e0`. The verify gate takes ~85 min on wine; corpus wine timeout floor raised to 5400 s (owner 2026-12-09).

**Standalone loop batches 4 + 5** (2026-12-10): 46 fns (save.dat, fonts, read_asset, event reset, equip, bgm / SE play, movie poll, pause
request, the boss-end ticks `src/boss.c`, field unload); verify 29/29, hybrid 27/27 + the 2 new font scenarios 2/2 → `PROGRESS.md`.
Re-survey: 1,102 reached, **frontier 43** (gate callees now merged in statically). Open: `boss_end_47` `0x43f620` unverified (no scenario ends a
boss on a kind-47 map); Windows blessings for `intro-event-font1` / `-font2`. CRT stdio / heap: decide the port's CRT (over `g_sys`) once, not fn by fn.

**Standalone loop batches 6 + 7** (2026-12-10 (2)): 19 fns (actor / player ticks, animation, field load, archive read, pause menu, world map,
prologue, staff roll); hybrid 29/29, verify 29/29 → `PROGRESS.md`. Re-survey: 1,083 reached, **frontier 55**. Unverified paths: the extra prologue
(a new game from the cleared save `save:f110433238e75ecb` would cover it), pause rows 3 / 6 / 7, world-map place 8: one short `rd` scenario each.

**Standalone loop batch 8** (2026-12-17): 34 fns (menu pages, event tick, archive decoders, model load / free, actor move / think / die / clips);
hybrid 29/29, verify 29/29 → `PROGRESS.md`; port code now built with `-ffloat-store -fno-strict-aliasing`. Re-survey: 1,049 reached, **frontier 106**.
Open: count which actor kinds the corpus covers in `actor_think` / `actor_die`. Batch 9 leads: the event script's command handlers
`0x45c160`..`0x45c6b0` (tiny, ~25; reached through the command table) + the parser `0x45c6e0`; small: `0x42c830` `0x458e40` `0x4383c0` `0x446880`
`0x404480`; mid: `0x42ebd0` (ground), `0x427190` `0x426f60` `0x41e260` `0x41c5f0` (AIs), `0x402820` `0x4040a0`; then the big shared ones `0x443b50`
(effects) and `0x4426c0`.

**Standalone loop batch 9** (2026-12-17 (2)): 48 fns (the event script's commands + parser, the ground query, 5 AIs, drops / pickups); hybrid 29/29, verify
29 scenarios 0 divergences → `PROGRESS.md`. Re-survey: 1,005 reached, **frontier 71**. `corpus --verify` now needs more than the 5400 s floor on leg-05c .. 08b:
pass `--wine-timeout 14400`, or `--extra=--hook-after 181000` for those five. Batch 10 leads: the wall ray `0x42f110` + its sibling `0x42f5d0` (`src/ground.c` has the
mesh structs), AIs by coverage `0x41e840` `0x426a50` `0x41cc80` `0x425fb0` `0x41f650` `0x426450` `0x427600` `0x425da0` `0x41c470` `0x41ec20`; then the model loader
`0x4040a0` `0x402820` and the shared `0x4426c0` (shots), `0x443b50` (effects).

**Standalone loop batches 10 .. 15** (2026-12-19): 56 fns (wall rays, 25 AIs, the golem, effects, shots, spawning, the whole model loader); hybrid 29/29, shadow
0 divergences, full pass done → `PROGRESS.md` (10). Before a corpus gate: `python3 tools/rhost/check_gates.py`. No re-survey yet. Drafted and parked: AIs
no scenario reaches (`0x426150` `0x4273a0`, `b16/parked/`); not drafted for the same reason: `0x425920` `0x41c900`.

**Standalone loop batches 16 .. 21** (2026-12-19 (3)): 28 fns (a map's start, files, objects, collision build; the field's tick and its small parts); hybrid 29/29, shadow
0 divergences, full pass done → `PROGRESS.md` (10). **Batches 22 .. 25** (2026-12-19 (4)): 12 fns
(the actors' tick, the boss AIs); hybrid 29/29, shadow 0 divergences. **Batches 26 .. 29** (2026-12-19 (5)): 50 fns (the title menu,
the frame's drawing, hits / drops / spawns, the overlays, 22 map start scripts); hybrid 29/29, shadow 0 divergences. **Batches 30 .. 38**
(2026-12-19 (6)): 68 fns (the last map scripts, the quad batch, text, small screens); hybrid 29/29, shadow 0 divergences; functions no run verifies: `PROGRESS.md` (10); **unverified: `exchange_draw`** (needs a
Familiar Forest leg) and `dbg_draw` (dead code). **Batches 39 .. 41** (2026-12-19 (7)): 6 fns (glyph cache, pause menu and its pages); replaced 30/30. **42, 43** (2026-12-19 (8)): 4 fns (item and
equipment pages, the map teller's input). **44, 45** ((9)): 2 fns (the lists over the world map, the title screen). **46**: the opening crawl `0x467be0`. **47, 48**: the shop (5 fns). **49 .. 51**: the field frame's drawing (19 fns). **52 .. 56**: water, sun, shadows, the lit pass, drops, model posing (21 fns). **57 .. 59**: keyframes and meshes, the camera, the pause blur (7 fns). **60 .. 62**: event pictures, shader skinning, small field functions (13 fns). **63 .. 65**: her step, the spells and their shots (5 fns). **66 .. 68**: the first map scripts (5 fns). **69 .. 79**: the later ruins' rooms, the lords' rooms, the palace, the last fight, the field's small parts, the town (68 fns): every map script the corpus reaches. **80 .. 83**: what a shot meets, the effects' shapes and tick, the shots' tick (4 fns). **84**: what is drawn over the field. **85**: the player's tick. **86**: the effects' drawing. **87 .. 89**: start-up: the text tables, `WinMain`, window, devices, constructors; D3DX's matrix functions (57 fns). **90**: five rare actors, by `--probe`. **91, 92**: the draw hash over the whole corpus (one drawing bug found and fixed). **93 .. 95**: her helpers, the last map scripts, kind 29 (25 fns, `--probe`). **96**: her line on the water, the last menus and loaders (15 fns). **97**: the input poll, the camera's key file, the last loader threads (11 fns). **98**: the skinned mesh in its three other forms, the movie let go (10 fns). **99**: text, a movie begun, the about box, the glyph files (5 fns): **the game's own code is done** but for the clock `0x465f30` (rhost's) and compiler leftovers. **100 .. 105**: the C runtime's heap, pure functions, numbers, formatted text, files, start-up (151 fns). Survey after 99: 432 library functions left, no game code. Next (`docs/plans/libraries.md`): the CRT's rest (`start`, exit, `setlocale`, `__crtGetStringTypeA`, `__crtLCMapStringA`, setjmp / longjmp, the EH helpers, `_ftol`, `_alloca_probe`); then D3DX, png, zlib.

★ **Next: the standalone port loop** (plan "Then the loop"): port down `$CHF_EPHE/standalone/worklist.tsv` (whole corpus 2026-12-08:
1,148 retail fns reached, 666 game code; frontier 7 before batch 1: `0x47b790` `0x459170` `0x45a180` `start` + 3 loader thread entries; batch 1 took 5 of them),
re-survey after each batch. Spine first: CRT `start` 0x4c2ec9 → `WinMain` 0x4662a0 (message loop: rhost's tick hook moves onto the
port's loop call) → init; the step's callees (done, batch 1) → their gates' callees (the survey's new frontier); the
render `0x45a180` (D3D8 device calls + COM; IDA reads a `__usercall` ebx / ebp: check what the caller's EBP feeds); the clock `0x465f30` (rhost-owned: port it over `g_sys`). Each: shadow + hybrid corpus, evidence line.
Then: `corpus --check --standalone` + gate record + `prove_no_retail_code.py` once the standalone runs a frame; hookbisect; undef
record / feed; dead-stack scrub at gate sites if a divergence is attributed to it (DE `rh_scrub.c`); CPUID: the port's D3DX /
CRT CPU detection must answer `rh_pin.c` `CPUID_REF` (the standalone patches no retail `cpuid`).
Backlog (coverage, not blocking): side content legs (hidden chests skipped: Winged Boots (Ch2) → Miracle Charm, Showdown / Last
Battle chests; Survival Dungeon; Familiar Forest; fishing).

## Resume here (2026-12-20, evening)
Landed: batches 100 .. 105 (the CRT but for its last corner), each with a full replaced gate 34/34 and equal drawing streams. Nothing half done.
Tool: **`tools/port/pb`** (`tools/port/README.md`): a module = new files only (`src/M.c`, `tools/rhost/ports/M.json`, `tests/probes/M/`), so several agents port in parallel worktrees.
Model: `crt_init`. The scripts of batches 30 .. 105 (`/tmp/chf-b10/`, copy: `$CHF_EPHE/drafts/2026-12-20/`): history, needed for nothing.
1. The CRT's rest: list in `docs/plans/libraries.md` step 4.
2. Survey after 105 (`$CHF_EPHE/standalone/worklist.tsv`, kept as `worklist-batch105.tsv`): **299 retail functions reached (83,115 bytes), game code 0**, 38 on the frontier.
   Gate callees no scenario reaches: `0x4303e0` `0x4661a0` and the CRT's `__amsg_exit`, `__sptype`, `tolower`, `wctomb`, `mbtowc`, `_chsize`, `__mbsnbicoll`, `__wtomb_environ`, `0x4c6f85`.
3. D3DX: textures first (read, convert, filter, mips), then png / zlib, fonts, the X file reader, meshes and skins (~84 KB).

## Open questions
- `corpus --check --verify` stops at its start (`FATAL hook crt_initstdio: no direct call sites`): `VERIFY_HOOKS` holds 10 `.entry` rows without `steal`, which no shadow can enter
  (`crt_forcdecpt` `crt_cropzeros` `crt_positive` `crt_cfltcvt` `about_box` `loader_shop` `loader_exchange` `loader_dungeon` `crt_initstdio` `crt_onexitinit`). Leave them out, or give them `steal`?
- Is `locdatas.bin` a second index (localisation overlay?) — read by which fn?
- Opening movie `chan_op.wmv` plays after 3960 ticks of title idle (`title-flow.md`): not yet run under
  rhost (DirectShow; openrecet has the pattern). A scenario that idles there will exercise it.
- Enter key also sets `dword_9E6F6DC = 28` in the pad poll: who reads it? (a mask-only replay skips it)
- Windows: the real `IDirect3D8::CreateDevice` faults inside d3d8 (eip 0, E_FAIL) at f0, so far only in r0 of
  the first batch after staging a new binary (5 of ~60 runs); serializing CreateDevice did not stop it.
  `rhost.py` now reruns such runs (`[infra: …]`). Root cause open (first launch of a new exe: AV scan /
  shader cache?); a warm-up run after `stage` would test it.
- Windows real **fb ±1 LSB flake**: leg-03a f45050 (spell flash after the Grand Staircase clear), 17 px on the HUD stone icon / corner
  differ run to run with identical `state_sem` → the cumulative fb chain splits (corpus `--check --target win` fails intermittently,
  old build too). GPU/driver rasterisation, not retail state. Owner 2026-12-06: the Windows GPU was locked to the 2nd-lowest point of its
  clock curve, now unlocked — watch the next `corpus --check --target win` runs before changing the fb gate (options then: sample-only
  fb, per-frame tolerance).
- D3DX blit filter real vs headless (freed codec +0x2c: real no-dither table `0x534238`, headless dither `0x5342b8`): rh_dev answers a
  texture query differently from the reference adapter (behaviour lead; no longer in state).

## Human queue (ranked by what it unblocks)
- (none)

## Owner decisions
- 2026-12-09: `corpus` wine timeout floor **5400 s** (`rhost.py cmd_corpus`; `--verify` on the long legs exceeded 1800 s).
- 2026-12-06: rhost heap **zeroes every allocation** (policy (a): undefined reads see 0; `engine-quirks.md` #6).
- 2026-12-06: drivers (and the orchestrator) may drive the game on the Windows box as needed (`RD_HOST=win`).
- 2026-12-05: CPUID pin stays the **unified MMX-only path** (D3DX8 x87 / MMX on every host,
  `tools/rhost/rh_pin.c`); an SSE-path reference can be added later as a second pin profile.
- 2026-12-06: navigation in the driver is fixed **before** leg 4.
- 2026-12-06: repo public (`Francesco149/chantelise-foss`) + Pages showcase live (old-school, information-dense design; owner).
- 2026-12-05: the GitHub repo + Pages showcase go **public once at least a couple of legs are played**
  (then: create `Francesco149/chantelise-foss`, push, Pages source "GitHub Actions"; small JPEG frames
  from agent runs on the site, clips as release assets). Until then local only.
