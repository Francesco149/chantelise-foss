# FRONT — open work only

Finished arcs: `PROGRESS.md`. Method: `plans/phase0-foundation.md`; the present stage: `plans/libraries.md`.

## State (2026-12-22)
- The game is played to the credits inside rhost: 34 scenarios, all blessed.
- **The game's own code is ported** but for the clock `0x465f30` (rhost's) and compiler leftovers (`tools/port/no_row.tsv`: 52 halves of static destructors that only `exit()` runs, ..).
  `tools/port/check_all_ported.py` (in `pb check`) looks for code IDA made no function of (`tools/ida/missed.tsv`): that hid 14 map scripts until 2026-12-22 (now `src/rooms.c`).
- **`--standalone-lib`**: the game's range all INT3, the libraries too but for `tools/rhost/still_retail.tsv` (`check_all_ported.py` counts what is left: 79 functions, 20,760 bytes): **34/34 as pure retail
  on one tree** (`f020664`, 2026-12-22 21:53, 1,083 drawing samples equal).
- **The C runtime: every C function that can run is ported** (batches 100 .. 107); the port's `start` takes retail's place in a replaced run. Not ported: what cannot run (`plans/libraries.md`
  "What of the C runtime cannot run") and the compiler's own helpers (747 bytes: `_ftol`, `_alloca_probe`, `_setjmp3`, ..), which go with their last D3DX caller.
- D3DX8 (`findings/d3dx-map.md`): **M1 `d3dx_core` ported and probed** (34 fns, 2026-12-22), `src/d3dx.h` = every class and struct. M2 `d3dx_mesh`, M4 `d3dx_optimize`, M5 `d3dx_vcache`, M8 `d3dx_xbuild`, M10 `d3dx_asmin`, M11 `d3dx_asmout`, M12 `d3dx_texture`, M13 `d3dx_image`, M14 `d3dx_jpeg`, M15 `d3dx_codec`, M16 `d3dx_blt`, M17 `d3dx_filter`, M19 `d3dx_sprite` too. In work: M3, M6. No standalone run
  yet: `corpus --check --standalone` and `prove_no_retail_code.py` do not exist here.
- Documentation: `docs/engine/` (10 files) and `docs/formats/` (8), written from `src/` and checked; open: the renames of `engine/NAMES.md`.
- `pb gate` = 14 runs, 18 .. 25 min, 6.6 GB (`--heads`); `pb pure` 11 .. 20 min. Last: 34/34 on `f020664`. `tools/port/gate.sh` does both and waits for a free machine; module agents are told to start no runs meanwhile.

## ★ Next
1. **Gate** what is merged since `f020664`, ALONE, every two or three modules (`pb pure` first when rhost's core changed); then `master` is fast-forwarded to `blank`.
   After a change of how rhost probes: `tools/port/sweep.sh`.
   Memory: all runs and `pb` itself share `chf.slice` (9 GB, `tools/job.py`); at most two module agents, none running beside a gate (the machine ran out on 2026-12-22, 08:51 and 11:03).
2. **D3DX8** in the map's order, each module one agent with `tools/port/BRIEF.md`: M3 (begun), then M6 M18 M9 M7. The bodies of the PNG,
   JPEG and inflate readers never run: a trap that names itself.
3. **The standalone's first frame** (step 6), then its gate record and the proof (models: `../DioramaEngine/tools/standalone/`, `../OpenSummoners/tools/standalone/`).
   With `--standalone-lib` most of the way is done: window procedure, threads, exit list, exception filter, the loop's tick run on the port's code already. When `still_retail.tsv` has nothing left:
   CPUID answers and the blank image are there (`--standalone`, `rh_pin_cpuid`). The proof: `tools/standalone/prove_no_retail_code.py` (2026-12-22: code passes, longest shared stretch 53 bytes; data: 19 spans, 558 bytes).
   Of those, ours to fix in `src/` (`RETAIL_STATIC`, or a `switch` where retail has one): `airare.c` `k_yaw` and its neighbours, `window.c` `k_how`, `framedraw.c` `own` / `of`, `fieldhp.c` `odds` / `area`, `d3dx_image.c` `order`, retail's
   `0x4df8c4` `0x4df908` `0x531abc` in unnamed pools. The rest is the harness (`rh_dev.c`, `rh_d3dprobe.c`): public GUIDs and format numbers, not in a product.
4. The rename pass (`engine/NAMES.md`), when no module is in work.

## Ported, not verified (no run reaches them; each needs a scenario or a probe)
- Map scripts no run reaches, probes only: kinds 16 (Colliseum), 24 (Waterways), 41 (The Lonely Ship), 44, 45, 46 (Familiar Forest).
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
