# FRONT — open work only

Finished arcs: `PROGRESS.md`. Method: `plans/phase0-foundation.md`; the present stage: `plans/libraries.md`.

## State (2026-12-22)
- The game is played to the credits inside rhost: 34 scenarios, all blessed.
- **The game's own code is ported but for 14 map scripts** (7 KB; in work) that `map_tick()` reaches by tail jumps: IDA made no function of them, the survey and the ledger count IDA's
  functions, so "game code 0" was wrong; `--standalone-lib` stopped at two of them (2026-12-22). Besides: the clock `0x465f30` (rhost's), compiler leftovers. The libraries begin at `0x47f000`.
- **`--standalone-lib`** (2026-12-22): the game's range all INT3, the libraries retail's, over the whole corpus (`corpus --check --hybrid --heads`): 12 of 14 runs end as pure retail (among them
  leg-17-door, leg-19-showdown); leg-08b-jelly and leg-14-wyvern stop at `0x44a440` / `0x452740`, two of the missing map scripts.
- The C runtime: batches 100 .. 105 landed; its last corner = batch 106, in work. Survey after 105: 299 library functions reached, 83,115 bytes.
- Not begun: D3DX8, libpng, zlib (~80 KB). No standalone run yet: `corpus --check --standalone` and `prove_no_retail_code.py` do not exist here.

## ★ Next
1. **Batch 106**: what is left of the C runtime (`plans/libraries.md` step 4): `src/crt_text.c`, `src/crt_start.c`, drafts in `$CHF_EPHE/drafts/b106/` (compile, not probed).
2. **D3DX8, png, zlib** (step 5): split into modules by `findings/d3dx-map.md`, ported in parallel worktrees with `tools/port/pb`.
3. **The standalone's first frame** (step 6), then its gate record and the proof (models: `../DioramaEngine/tools/standalone/`, `../OpenSummoners/tools/standalone/`).
   On the way: the message loop's tick on the port's own call, the clock over `g_sys`, code addresses handed to the system (window procedure, threads, exit list, exception
   filter), CPUID answers from `rh_pin.c` `CPUID_REF`.

## Ported, not verified (no run reaches them; each needs a scenario or a probe)
- `boss_end_47` `0x43f620`; `exchange_draw` (a Familiar Forest leg); `dbg_draw` (dead code, quirk 12); `lasting_start` (four spells that stay with her).
- Branches: the extra prologue and its crawl (a new game from the cleared save `save:f110433238e75ecb`), pause rows 3 / 6 / 7, world-map place 8, the field's shop (kinds 1, 2), the
  practice rounds with their banner and clock, the fishing gauge, the debug view of the collision triangles.
- Checked on made-up inputs only: the input poll with a pad, `key_file` on one of the game's files, a movie, the about box, the glyph maker's real fonts, three forms of skinned mesh.
- `actors_draw`: retail leaves the white material's alphas and power unset; does a real device show a difference? The whole list: `PROGRESS.md` (10).

## Tool gaps
- rhost: hookbisect; undefined-data record / feed; dead-stack scrub at gates (DE `rh_scrub.c`) if a divergence is attributed to it.
- Device pointers in retail memory: `0x9e4f204..0x9e4f23c`, records at `0x5004xxxx`, arena `0x200955e8` stay masked per scenario until their types are known.
- Wine real `--fb-hash`: ~45 fps (a readback per Present); sample or hash on the GPU if it bites. Windows blessings for `intro-event-font1` / `-font2`.
- Driver (from legs 11 .. 19): walls missing from the mesh (first-run replans); `fight` counts shared-hp actors twice, cannot skip armoured targets, cannot judge a kill through an
  input-locked phase, misses flying hands at y 6; `chase --pool obj` cannot demand "newest stone = kind K"; no "cast exactly N"; 598-token expression limit; trap states need manual
  rewinds; no wait-for-menu-input helper; `scan --at-run` replays from boot.

## Backlog (coverage, not blocking)
Side content legs: Winged Boots (Ch2) → Miracle Charm, the Showdown and Last Battle chests, the Survival Dungeon, the Familiar Forest, fishing.

## Open questions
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
