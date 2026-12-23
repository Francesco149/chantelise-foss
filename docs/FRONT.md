# FRONT — open work only

Finished arcs: `PROGRESS.md`. Method: `plans/phase0-foundation.md`; the present stage: `plans/libraries.md`.

## State (2026-12-23)
- **Every function a run reaches is ported**: the game's own code, the C runtime, D3DX8 (19 modules, `findings/d3dx-map.md`). Left out with a reason each: `tools/port/no_row.tsv`, `plans/libraries.md` "cannot run", the bodies of the PNG,
  JPEG and inflate readers and the other forms of skinning (traps that name themselves), 9 compiler helpers (489 bytes) that only retail's code called.
- **The standalone**: `corpus --check --hybrid --extra=--standalone` maps the data sections of the user's exe only, a jump into the port at every ported entry (`rh_sa.c`). **34/34 = pure retail** on
  `407611e` (2026-12-23 15:40; 1,083 drawing samples equal; PROVEN 111/111 over the 14 runs' audits; `tools/ci/standalone_gate.json`).
- **The proof**: `tools/standalone/prove_no_retail_code.py` (`tools/standalone/README.md`): no code and no data of retail's in our build.
- **The product** `build/rhost/chantelise-standalone.exe` (`tools/rhost/rh_product.c`): real clock, window, sound, input; reads `chantelise.exe` as Steam installed it. Plays under wine: title, New Game, first event, walking, fighting; loads a save, writes one the original loads.
  **Tested on Windows 11 and under wine** beside the original (`findings/product-windows.md`, `findings/product-tests.md`): saves both ways, hundreds of loads, sessions of 15 to 47 minutes, the movie, window sizes, 100 closes, folders of any
  name; no fault of ours open. Full screen is a window over the monitor with a smooth picture (`rh_enlarge.c`). Its maths is D3DX's SSE2 set, as the original's on a PC of today. PORT-DEBT `product-windows`: pad, other PCs.
- The game is played to the credits inside rhost: 34 scenarios, all blessed.
- `pb gate` = 34 scenarios, ~21 min, 6.6 GB (`--heads`); `pb pure` ~13 min. `tools/port/gate.sh` does both and waits for a free machine; agents start no runs meanwhile.
- Documentation: `docs/engine/` and `docs/formats/`, written from `src/` and checked.

## ★ Next
1. **Gate** after every change of rhost's core or a merge, ALONE; then `master` is fast-forwarded to `blank`. After a change of how rhost probes: `tools/port/sweep.sh`. Memory: all runs and `pb` share `chf.slice` (9 GB).
2. **The product: the owner's turn.** Gated, tested, published as the `nightly` pre-release: sha256 `d511f4e8..` (= `4201f163..`, what was tested, plus an icon of our own). He tests on cutestation (`C:\chf-play`, desktop shortcut). Played by him in a window, 10 minutes, sound fine (2026-12-23). Left: a pad, full screen seen by an eye (flicker, tearing, the filter).
   Seen once under wine, not repeated: map 9 took 9.5 s to load in a full-screen session on a busy machine (else 0.8 to 1.1 s).
3. **After each gate** `tools/ci/standalone_ready --record`, commit it (`tools/standalone/README.md` "The record and the release"). The daily build is on: `tools/ci/daily_build.py` at session start; `DUE` = gate now.
4. Not planned: D3DX's SSE and 3DNow! sets (PORT-DEBT `d3dx-simd`): processors older than SSE2, or AMD's before 2011. The product uses x87 or SSE2 there.

## Ported, not verified (no run reaches them; each needs a scenario or a probe)
- Map scripts no run reaches, probes only: kinds 16 (Colliseum), 24 (Waterways), 41 (The Lonely Ship), 44, 45, 46 (Familiar Forest).
- `boss_end_47` `0x43f620`; `exchange_draw` (a Familiar Forest leg); `dbg_draw` (dead code, quirk 12); `lasting_start` (four spells that stay with her).
- Branches: the second story's prologue and crawl (cut content: nothing can start it, `findings/cut-content.md` 1), pause rows 3 / 6 / 7, world-map place 8, the field's shop (kinds 1, 2), the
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
- Cutestation, desktop shortcut "Chantelise FOSS (standalone)": a pad, full screen (`winmode=0` in `C:\chf-play\chante.ini`).
- Send `$CHF_EPHE/kernel-report/mail.txt` with the two files of `findings/kernel-soft-dirty/` to linux-mm (plain text), or not.

## Owner decisions
- 2026-12-23: `master` pushed and the first release made on his word; the product may be tested on cutestation's desktop (silent, nobody at the machine). The daily build: on, as openrecet: over 24 h old and the program changed → a new release.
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
