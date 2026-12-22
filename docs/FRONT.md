# FRONT — open work only

Finished arcs: `PROGRESS.md`. Method: `plans/phase0-foundation.md`; the present stage: `plans/libraries.md`.

## State (2026-12-22)
- The game is played to the credits inside rhost: 34 scenarios, all blessed.
- **The game's own code is ported** but for the clock `0x465f30` (rhost's) and compiler leftovers (`tools/port/no_row.tsv`: 52 halves of static destructors that only `exit()` runs, ..).
  `tools/port/check_all_ported.py` (in `pb check`) looks for code IDA made no function of (`tools/ida/missed.tsv`): that hid 14 map scripts until 2026-12-22 (now `src/rooms.c`).
- **`--standalone-lib`**: the game's range all INT3, the libraries retail's: every one of the 14 runs of the corpus has ended as pure retail (12 on 2026-12-22 morning, leg-08b-jelly and
  leg-14-wyvern after `rooms`); one gate over all of them on one tree: due with the next landing.
- The C runtime: batches 100 .. 106 merged; the port's `start` takes retail's place in a replaced run. Left, in no module yet: the locale's set-up functions (`__init_ctype`, `_numeric`,
  `_monetary`, `_time`, `___getlocaleinfo`, `___crtGetStringTypeW`, `___crtGetLocaleInfoA/W`), `terminate` `_abort` `_raise`, `_flsall` `_fcloseall` `__endstdio`, `_snprintf` `_vsnprintf` `_fassign`,
  pow / acos / fmod with their error handling; not C: `_ftol`, `_alloca_probe`, setjmp / longjmp, EH helpers, vector iterators.
- D3DX8 (`findings/d3dx-map.md`): **M1 `d3dx_core` ported and probed** (34 fns, 2026-12-22), `src/d3dx.h` = every class and struct. In work, one worktree each: M2 M5 M15 M17. No standalone run
  yet: `corpus --check --standalone` and `prove_no_retail_code.py` do not exist here.
- Documentation: `docs/engine/` (10 files) and `docs/formats/` (8), written from `src/` and checked; open: the renames of `engine/NAMES.md`.
- `pb gate` = 14 runs, ~25 min, 6.6 GB (`--heads`). Last: 34/34 on `03b83bf` + `_isctype`.

## ★ Next
1. **Gate** what is merged since the last one: `rooms`, `crt_text`, `crt_start`, `d3dx_core`: `pb pure` (rhost's core changed), then `pb gate` (now with the game's code blanked), ALONE.
   Then batch 107: what the C runtime still lacks (above); 8 reasons "ends in __amsg_exit" in `tests/probes/crt_init/mutants.py` can be probes now (`Fakes` `noreturn`).
   Memory: all runs share `chf.slice` (9 GB, `tools/job.py`); at most two module agents, none beside a gate (the machine ran out on 2026-12-22, 08:51).
2. **D3DX8** in the map's order, each module one agent with `tools/port/BRIEF.md`: M2 M5 M15 M17 (running) M10 M11 M13 M14 M19, then M3 M4 M8 M12 M16, then M6 M7 M9 M18. The bodies of the PNG,
   JPEG and inflate readers never run: a trap that names itself.
3. **The standalone's first frame** (step 6), then its gate record and the proof (models: `../DioramaEngine/tools/standalone/`, `../OpenSummoners/tools/standalone/`).
   On the way: the message loop's tick on the port's own call, the clock over `g_sys`, code addresses handed to the system (window procedure, threads, exit list, exception
   filter), CPUID answers from `rh_pin.c` `CPUID_REF`; `0x483c8e` (3 bytes) is too short for the standalone's entry jump.
4. The rename pass (`engine/NAMES.md`), when no module is in work.

## Ported, not verified (no run reaches them; each needs a scenario or a probe)
- Map scripts no run reaches, probes only: kinds 16 (Colliseum), 24 (Waterways), 41 (The Lonely Ship), 44, 45, 46 (Familiar Forest).
- `boss_end_47` `0x43f620`; `exchange_draw` (a Familiar Forest leg); `dbg_draw` (dead code, quirk 12); `lasting_start` (four spells that stay with her).
- Branches: the extra prologue and its crawl (a new game from the cleared save `save:f110433238e75ecb`), pause rows 3 / 6 / 7, world-map place 8, the field's shop (kinds 1, 2), the
  practice rounds with their banner and clock, the fishing gauge, the debug view of the collision triangles.
- Checked on made-up inputs only: the input poll with a pad, `key_file` on one of the game's files, a movie, the about box, the glyph maker's real fonts, three forms of skinned mesh.
- `actors_draw`: retail leaves the white material's alphas and power unset; does a real device show a difference? The whole list: `PROGRESS.md` (10).

## Tool gaps
- `rh_state.c`: a mutant process once died with "`004de000` changed, unseen by the kernel's page map" (a runaway backward `memmove` in a mutant?). It stops, it does not pass; cause not found.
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
