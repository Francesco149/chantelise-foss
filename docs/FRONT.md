# FRONT — the active front

## Now: Phase 0 (`docs/plans/phase0-foundation.md`)

Done 2026-12-05: repo; exe identity + SteamStub 2.1 unpack (boots under wine); IDA export of
Chantelise + the Recettear reference; crosswalk + `docs/findings/engine-overlap.md`; archive read
with openrecet's extractor (952 entries).

★ **Next: 0.5 + 0.6.** Class recovery + KB pack with the crosswalk's Recettear names as leads
(fork OSS `oss_ida_classes.py` / DE `gen_knowledge.py`), fresh export. Then fork openrecet's rhost
(`../openrecet/tools/rhost/`) to `tools/rhost/`: own Windows dir `C:\chf-rhost\`, task
`chf-rhost-runner`, binary `chf-rhost.exe`; target `det boot -n 3` = one hash to the title, Windows +
wine. Carry DE's host pins (CPUID, display modes, TLS, GetProcAddress) and generous stub/image limits
in the first cut.

Then 0.7 (headless + `rh_snap` + `rh_serve` + `rd`), 0.8 (gates skeleton), 0.9 (retail_data /
sysapi / call gates / first replace hook), 0.10 (standalone skeleton), 0.11 (`docs/game/` + leg 1).

## Open questions
- Is `locdatas.bin` a second index (localisation overlay?) — read by which fn?
- Chantelise in-game x87 control word (measure in rhost; Recettear 0x027F).
- Opening movie `chan_op.wmv` path: DirectShow under rhost (openrecet has the pattern).

## Human queue (ranked by what it unblocks)
- Nothing yet: agents drive the game; no recording needed.

## Owner decisions
- 2026-12-05: the GitHub repo + Pages showcase go **public once at least a couple of legs are played**
  (then: create `Francesco149/chantelise-foss`, push, Pages source "GitHub Actions"; small JPEG frames
  from agent runs on the site, clips as release assets). Until then local only.
