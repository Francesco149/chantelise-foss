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

★ **Next: rest of 0.7.** Title / menu state RE (scene dword `0x9b27284`, dispatcher `FUN_00459170`,
`FUN_0047b790`) → anchors in `rh_trace.c` + a first input trace (title → New Game) → `headless-check`
(headless vs real devices on it); text-draw sinks (PORT-DEBT `rhost-text`) → `--live` + `rd` fork
(`rd new R --from fresh` → `rd text` shows the title menu).

Then 0.8 (gates skeleton), 0.9 (retail_data / sysapi / call gates / first replace hook), 0.10
(standalone skeleton), 0.11 (`docs/game/` + leg 1).

## Open questions
- Is `locdatas.bin` a second index (localisation overlay?) — read by which fn?
- Opening movie `chan_op.wmv`: did not play in a fresh rhost boot (title by f300). Title idle? DirectShow
  under rhost (openrecet has the pattern).
- Enter key also sets `dword_9E6F6DC = 28` in the pad poll: who reads it? (a mask-only replay skips it)
- Windows first det batch: 1 of 3 runs crashed inside `IDirect3D8::CreateDevice` (eip 0, E_FAIL) at
  f0; not reproduced in 4 later batches (16 runs). Watch for it; if it recurs, serialize device creation.

## Human queue (ranked by what it unblocks)
- Nothing yet: agents drive the game; no recording needed.

## Owner decisions
- 2026-12-05: CPUID pin stays the **unified MMX-only path** (D3DX8 x87 / MMX on every host,
  `tools/rhost/rh_pin.c`); an SSE-path reference can be added later as a second pin profile.
- 2026-12-05: the GitHub repo + Pages showcase go **public once at least a couple of legs are played**
  (then: create `Francesco149/chantelise-foss`, push, Pages source "GitHub Actions"; small JPEG frames
  from agent runs on the site, clips as release assets). Until then local only.
