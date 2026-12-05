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

## 2026-12-05 — KB pack + rhost fork (Phase 0 steps 0.5, 0.6)
- `tools/ida/gen_knowledge.py`: openrecet port names (provenance comments + tagged call sites +
  ENGINE-MAP) through the crosswalk → 55 named Chantelise fns, 1,332 lead comments; fresh `--kb` export.
- `tools/rhost/` forked from openrecet: Chantelise VAs (pacer `0x4661a0` as the tick hook, clock
  `0x465f30` ×3 sites, pad poll `0x465850`), image layout, `rh_pin.c` (CPUID / OS / registry / metrics /
  GetProcAddress / desktop mode), lean `rhost.py` (build / stage / install-runner / run / det / diff /
  prune). `det boot` PASS: Windows 8 runs → `7e0d39421fc615e9`, wine 4 runs → `fc456d1c01885336`.
- `--headless` boots Chantelise unchanged (fake D3D8 / DirectMusic / DirectShow / DInput); with the
  Windows path layout under wine (`drive_c/chf-rhost` links) and a fixed GetProcAddress thunk page,
  Windows ≡ wine headless `state_sem` (`690781ae68c11781` at f600). `--snap-test 200:500:3` PASS.

## 2026-12-05 — `rd` fork (Phase 0 step 0.7)
- `./rd` + `tools/drive/drive.py` forked from openrecet (hosts wine / win, `C:\chf-rhost\runs\drive`, mutex
  `Global\chf-rhost-admit`); Recettear-only features dropped (`tools/drive/README.md` "Not yet"); `rhost.py` gained
  the `RH.*` helpers (ini overrides, `@fresh`, admission, headless prefix, staging, `replay_args`).
- Fresh → title text → slot picker → prologue (C held) → field dialogue at f1401; `rd verify` MATCH (sem
  a91677c21fd30b8d, dev fa713e0afe6cccf0); filed as `title-newgame-rd`, `det` PASS (wine headless ×2).
- `vars.json`: 14 title / input / prologue names, each read live at its documented value.
- Held bits 0x1 / 0x2 = right / left (Options page live + the poll's joystick map), not left / right.
