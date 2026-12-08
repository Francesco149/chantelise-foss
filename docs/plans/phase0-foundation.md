# Phase 0 — foundation (2026-12-05)

Goal of Phase 0: everything the siblings learned they needed, built **before** the first port
function, in the order that unblocks the most. Sources: openrecet (Recettear, same engine, origin of
rhost/`rd`), OpenSummoners (hybrid/render/standalone gates, decomp2c, undefined-data oracle, legs),
DioramaEngine (retail-layout globals, call gates, standalone-first product, whole game agent-played
in 11 days after `rd` existed). Survey date 2026-12-05.

## Carried over (ranked; each with the sibling lesson behind it)

1. **Agents play the whole game; human recordings optional** (DE owner policy 2026-11-18). DE's
   corpus stalled a month at boss 1 on 9 human recordings; `rd` + savestates + legs finished the game
   in 11 days. → headless devices, savestates (`rh_snap`), command server (`rh_serve`) and `rd` are
   **Phase 0**, not later (DE R1–R6 took one day once started).
2. **Retail globals as retail-layout structs bound to retail VAs from the first function**
   (DE `src/retail_data.h` `RETAIL_GLOBAL`/`RETAIL_STATIC`). DE's separate port app died because
   modules held private copies of one retail global (5 copies of `0x579628`). Plus
   `check_retail_tables.py` in CI: copied tables must sit at their VA too (no-retail-code proof).
3. **`src/sysapi.h`** (`g_sys`: OS time, CRT heap blocks retail also sees, `_control87`) so port code
   sees what retail's IAT would hand retail (DE).
4. **Retail call gates**: one pointer per retail call site; unported callees run at retail's own ESP
   with dead stack zeroed (DE `spdelta.py`, `rh_scrub.c`). Before gates, retail's uninitialized stack
   reads leaked into heap tables. The gate list later = the standalone worklist.
5. **Hybrid gate first-class** (OSS): ported fns REPLACE retail inside rhost; corpus end state, RNG,
   frame count equal pure retail. Evidence line carries shadow + replace. **Sem series** every 600
   frames (transients a room reload erases) + **`hookbisect`** (names the breaking hook; re-bisect
   after each fix: it follows only the first diverging group).
6. **Render gate** (OSS `--fb-hash`): hash of every Present's back buffer, pure ≡ hybrid in pixels.
   A shadow can't verify a render port. D3D8 here: hash the presented surface (openrecet's
   `--d3d --cap` stream capture is the base).
7. **Standalone = the product, skeleton as soon as rhost boots** (OSS/DE): data sections only, `.text`
   INT3, jmp stubs at hooks, "reached retail code at VA" trap, `standalone-survey` → `worklist.tsv`.
   Gate record `tools/ci/standalone_gate.json` keyed to a hash of `src/ tools/rhost/ tools/standalone/
   tests/scenarios/`; `standalone_ready` reads the **committed** record (`HEAD:`), never the work tree
   (DE `72db607`). `prove_no_retail_code.py` (no 16-byte window of retail `.text`).
8. **Undefined-data oracle, pillar 5** (OSS): `--undef-record` on pure bless → `UNDEF_READ(site, v)`
   seam fed on hybrid/standalone; closed every OSS KNOWN_GAP. MSVC6 EGS code has the same habit.
   `KNOWN_GAPS` stays `{}`; an entry only on an owner decision.
9. **User-environment scenarios before the first release** (DE): first nightly crashed on every real
   install (ini float keys never reached by the template ini). Here: `chante.ini` variants
   (winmode/fps/screen/texmode/pad map), command line, non-ASCII paths, missing `save.dat`, a pad.
10. **Pin the host before blessing** (DE): CPUID, `GetProcAddress` thunks, TLS index, display-mode
    list from a reference table (`rh_dev_ref.h`; the mode count flipped 140↔280 and moved frame 0).
    Size stub pages / image base guards generously (DE overflowed at ~2,040 hooks).
11. **Chain leaves** (OSS `rhost.py legs`): corpus/verify run only each chain's leaf (83 scenarios =
    13.66M frames, 2.87M distinct; gates 15 h → 3.5 h). Per-scenario volatile lists from day one (a
    global list forces whole-corpus re-blesses: OSS open item).
12. **`rd` accept pipeline** ending in the product gates: check → verify → file → det → bless → hybrid →
    standalone (OSS/DE), fail-fast batch script, wait on its exit code (OSS lost ~11 h to an unscoped
    bless after a failed accept).
13. **Driver knowledge + feedback loop** (OSS/DE): `docs/game/` from community guides with source
    tags, `tools/drive/tasks/_leg-template.md`, `vars.json` named state with validation notes,
    `rd map`/`zones` early (OSS lost ~1500 s of searches to invisible walls), `save-slot`/`load-slot`,
    `search --settle`, `walk --stall`. Every leg report lists "what the tool lacked".
14. **`tools/job`** for every long command (done, copied from DE); budget 150 s (the Bash tool
    backgrounds a call past ~170 s).
15. **decomp2c + safety net** (OSS): IDA → C first pass with `/* 0xVA */` markers; `decomp2c_drift`,
    `regen`, `hook_abi.py` (`ret N` = retail `retn N`), `_Generic` guard against float operands in
    part-of-value macros, `#error` on reads of `.text` data. **Class recovery + fresh export before any
    port** (OSS: 19.7k lines of thiscall callers without `this`).
16. **Knowledge pack loop**: port names + `retail_fields.json` + **Recettear crosswalk names as leads**
    → `ida.py export --kb`. New here: `tools/xgame/` gives 1,246 + ~86 Recettear twins for free.
17. **Releases tied to the standalone** (DE): post-commit `daily_build.py` no-op until
    `standalone_ready`; dispatch-only `nightly.yml` (no cron: GitHub disables idle crons).
18. **Windows host robustness** (OSS): disk guard, runner liveness check, `RHOST_WIN_TIMEOUT`, never
    kill ssh mid-command (orphans sshd), a known-stable gate host.
19. **Showcase on GitHub Pages** (new, owner 2026-12-05): `site/` built from committed numbers and
    small frames; clips via `rhost.py --shot-from F --shot-every N` → one-command extraction (DE gap).

Removed in siblings, do NOT rebuild: from-scratch front end exe separate from rhost, Frida retail
drive, live-probe MCP, Ghidra export, phase pins/anchors, render/flow/tas diff lenses, Trace Studio
v1/v2 (OSS removal 2026-10-31, openrecet "Legacy"). `end:SCEN` starts (use `save:DIGEST`).

## Order

| # | step | done when |
|---|---|---|
| 0.1 | repo, devshell, hooks, asset gate | ✅ 2026-12-05 |
| 0.2 | exe identity + SteamStub 2.1 unpack | ✅ boots to title under wine, no Steam |
| 0.3 | IDA export steam + recet, crosswalk | ✅ `docs/findings/engine-overlap.md` |
| 0.4 | archive VFS verified vs the exe's reader | openrecet extractor reads all 952 entries ✅; port reader + exe check pending |
| 0.5 | class recovery + KB pack (crosswalk leads) + fresh export | `ida.py export --kb --fresh` |
| 0.6 | **rhost fork** from openrecet: boot → title deterministic | `det boot -n 3` one hash (volatile slots only), Windows + wine |
| 0.7 | headless devices + `rh_snap` + `rh_serve` + `rd` fork | `rd new R --from fresh` → `rd text` shows the title menu |
| 0.8 | gates skeleton: sem series, fb-hash, hookbisect, undef record/feed, per-scenario volatile | `corpus --check` on 2 rd-driven scenarios |
| 0.9 | retail_data.h / sysapi.h / call gates / spdelta + first replace hook | ✅ 2026-12-08 (rand, rand01, step, pacer: PROGRESS) |
| 0.10 | standalone skeleton + survey + gate record + prover | skeleton + survey ✅ 2026-12-08 (worklist printed); gate record + prover pending (need a standalone frame) |
| 0.11 | `docs/game/` + leg template; leg 1 driven | first chained leg accepted |
| 0.12 | CI (build_all, asset gate), Pages showcase | Pages live 2026-12-06 ✅ (repo public); CI pending |

Then the loop DE proved: leg → accept → survey worklist → port → hybrid → standalone, until the
ending; user-environment scenarios before the first nightly.
