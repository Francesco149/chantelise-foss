# PROGRESS — append-only changelog

## 2026-12-05 — repo founded
- Exe identity; SteamStub 2.1 unpacked by `tools/setup/unsteamstub21.py` (Steamless crashes);
  unpacked exe boots to the title under wine without Steam.
- IDA 9.4 export via forked DE tooling (`C:\chf-ida`): Chantelise 2334 fns, Recettear reference
  3547 fns, 0 decompile failures.
- Crosswalk: 1,246 exact + 86 fuzzy/graph twins; static libraries ~100 % shared, game code 24 % of
  bytes with a Recettear twin (3 % byte-identical) (`docs/findings/engine-overlap.md`).
- Archive format = Recettear's (952 entries, openrecet extractor unchanged).
- Methodology carried over from openrecet / OpenSummoners / DioramaEngine (`docs/plans/phase0-foundation.md`).
