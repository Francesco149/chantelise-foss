# chantelise-foss — agent entry point

C reimplementation of **Chantelise — A Tale of Two Sisters** (EasyGameStation 2009 / Carpe Fulgur
2011 EN, Steam) as a drop-in Win32 + DirectX8 replacement for **`chantelise.exe`**. Goal: **full
structural parity with the retail engine, frame for frame**, proven behaviorally against the
user's own exe, and documented. Not an MVP, not byte-identical. Same EGS engine family as
Recettear (`../openrecet`): engine facts shared by both games are recorded in
`docs/findings/engine-overlap.md`. Legal line: **never redistribute game assets or decompiled
code** (the user owns the game; we read their files at runtime; never commit game data,
decompiler output, crosswalk TSVs or saves).

Dense on purpose; auto-loads every session. **The repo is the source of truth**; `~/.claude`
memory holds pointers only. Next-gen preservation project: it starts from the best methodology of
its siblings (`docs/plans/phase0-foundation.md` "Carried over"); improve it, don't regress it.

## Session start
1. `git log -n 5 --oneline`
2. `docs/FRONT.md`: active front, ★ next task, human queue.
3. At session end: report pending human items (FRONT §Human queue), ranked by what they unblock.

## Hosts
- **maximus**: this Arch box, primary agent host. Native `python3`/`gcc`/`i686-w64-mingw32-gcc`/
  `wine`/`xvfb-run`; `nix develop --command …` = the pinned devshell.
- **`ssh win`**: cutestation (native OpenSSH :2222, PowerShell). Game:
  `C:\Program Files (x86)\Steam\steamapps\common\Chantelise\`. IDA Pro 9.4 headless. **Our dirs:
  `C:\chf-*` only** (`C:\chf-ida\`, later `C:\chf-rhost\` + task `chf-rhost-runner`, binary
  `chf-rhost.exe`). Siblings own `C:\orc-*` `C:\oss-*` `C:\de-*` and their tasks/processes: never
  touch them, never kill processes by name. sshd runs in session 0 (no D3D): GUI/D3D jobs go through
  the queue runner. Disk guard: refuse runs below 30 GB free on C:. Wifi: `RHOST_WIN=win-wifi`.
- **bunker** (`root@10.0.10.58`, openrecet `tools/bunker/README.md`): headless wine batches, only in
  its bounded pool, own `chf-` prefix.

## Paths
- **Ephemeral root** `/mnt/ephemeral/chantelise-foss/` (`$CHF_EPHE`): `game/` (copy of the Steam
  install + `chantelise.unpacked.exe`), `extract/` (unpacked archive), `decompiled-ida/{steam,recet}/`,
  `xgame/` (crosswalk TSVs), `jobs/`, later `rhost-runs/`, `drive/runs/`. Park run output on cold
  aggressively (`offload park --fast`); check cold before recreating anything.
- **Read-only references** (never commit to them): `../openrecet` (sibling engine: its port, rhost,
  `rd`, findings, `docs/formats/`), `../DioramaEngine` and `../OpenSummoners` (newest methodology:
  standalone, call gates, legs campaign), `../recettear-mod-loader` (`docs/ENGINE-MAP.md`).
  A Recettear fact is a **lead** for Chantelise until checked against Chantelise's own exe.

## Methodology (`docs/plans/phase0-foundation.md`)
**Verification foundation = rhost**: retail runs INSIDE our process deterministically (virtual
clock 1 tick per Present, scripted DInput8, silent DSound, fixed heap/handles/stack, hermetic files,
pinned CPUID/display modes). Same save + input ⇒ same retail state hash. Forked from openrecet's
D3D8/EGS rhost (same import set: `docs/reference/vendor-exe.md`).
**Porting loop (per function):**
1. **Read:** `$CHF_EPHE/decompiled-ida/steam/all_ida.c` (+ `all_ida.asm`, `functions_ida.tsv`,
   `data_xrefs.tsv`, `strings_ida.tsv`); `python3 tools/ida/show.py VA [--asm|--raw]`. Check the
   crosswalk (`tools/xgame/`) for a Recettear twin and openrecet's port of it: a head start, never proof.
2. **Write** the C port with retail semantics; retail globals as retail-layout structs bound to
   retail VAs (`RETAIL_GLOBAL`), OS time/heap/FPU through `src/sysapi.h`, unported callees through
   one retail-call gate per call site. A port fn never calls its own retail VA.
3. **Verify vs retail on identical state:** wrapper + row in `tools/rhost/rh_hooks.c`; shadow (per call)
   + replace (hybrid corpus end state, sem series, fb-hash pixels equal to pure retail).
4. **Commit with an evidence line:** `rhost shadow: N calls / K scenarios, 0 divergences; replace:
   corpus --check PASS` (or the divergence and why).
**The product = the standalone** (data sections of the user's exe only, `.text` = INT3, every
executed instruction ours), gated by `corpus --check --standalone` + `prove_no_retail_code`.
**Agents play the game** (`rd`, legs chained by `save:DIGEST`, `docs/game/` knowledge base); human
recordings are optional extras for feel, never a blocker.

## Parity rules
- **Attribute a divergence before suspecting logic:** upstream inputs → RNG → phase → logic →
  undefined data (pillar 5: `UNDEF_READ` record/feed).
- **x87:** MSVC6 code (linker 6.0, like Recettear: in-game CW 0x027F there; measure Chantelise's).
  Port with `-std=gnu11`; mind literal types (`0.9` ≠ `0.9f`).
  Built with `-ffloat-store -fno-strict-aliasing` (`tools/rhost/build.sh`): a float store rounds; what retail
  keeps in st0 past an `fst` is a `long double`.
- **D3DX8 is statically linked** (0x478c50.. with libpng/zlib/CRT): port or bind it explicitly,
  never assume system d3dx behaviour (`docs/findings/engine-overlap.md`).
- **Never ship an approximation** (curve fit, guessed order, "close enough"). If a probe can't show
  the truth, improve the probe. LOOK at frames yourself before reporting visual work done.
- **Full port, not MVP:** shortcuts tagged `PORT-DEBT(tag, …)` + row in `docs/port-debt.md`.
- Engine quirks (retail ground truth only) → `docs/findings/engine-quirks.md`; tag `[shared]` when
  Recettear behaves the same (cite openrecet's record), `[chantelise]` when it differs.

## Build / run / test
- **Unpack:** `python3 tools/setup/unsteamstub21.py <chantelise.exe> <out>` (SteamStub 2.1; Steamless
  3.1.0.5 crashes on it). Boots to the title under wine without Steam.
- **IDA:** `python3 tools/ida/ida.py export [steam|recet] [--fresh]` (via `tools/job`), `status`.
- **Crosswalk:** `python3 tools/xgame/crosswalk.py && python3 tools/xgame/fuzzy.py`.
- **Archive:** openrecet's `tools/extract/data-bin.py <game> <out>` reads Chantelise unchanged.
- **Subagent call budget:** no call blocks > ~4 min, no idle wait > ~4 min (prompt cache ~5):
  `tools/job run -- CMD…` / `tools/job wait ID` (detached, 110 s cap, exit 75 = PENDING). Never
  `sleep`, `run_in_background`, or end the turn to wait. Put this in every subagent brief.
- `rd` (agents drive retail): `tools/drive/DRIVER.md`.
- **Port** (`src/`, linked into rhost with `-DCHF_RHOST`; hooks / gates: `tools/rhost/README.md` "Port hooks"): add a row
  to `rh_hooks.c` + `rhost.py` `VERIFY_HOOKS` / `HYBRID_HOOKS`; gates: `corpus --check --verify` (shadow, 0 diverge) and
  `--hybrid` (replaced, = pure), both `--target wine --headless` (~15 min, `tools/job`). Host tests: `make -C tests/host run`.
  Gate ESPs: `python3 tools/ida/spdelta.py FN`. Worklist: `rhost.py standalone-survey` → `$CHF_EPHE/standalone/worklist.tsv`.

## Conventions
- **Terse prose** (owner policy, shared with siblings): telegraphic docs, commits, replies; code,
  hex, identifiers, paths, numbers verbatim. Reasoning depth stays.
- **Batch** independent tool calls. Subagents: Opus, medium effort, mechanical/search/driving;
  keep RE interpretation, parity adjudication and cross-subsystem decisions (`docs/AGENT-WORKFLOW.md`).
- **Commits:** logical units, without being asked; `master` only; push only when asked (or the daily
  build once it exists). Subject `area: summary` (area ∈ `repo docs ida xgame rhost port formats
  tools tests ci findings site drive`). Trailer: export `CHF_AI_COAUTHOR='<your exact model name>
  <noreply@anthropic.com>'`, the commit-msg hook adds it. Never write a model name you are not.
- **Provenance:** a port fn cites its retail fn as `FUN_00xxxxxx`; an unported callee as a bare VA
  (`0x4xxxxx`) so the ledger doesn't count it. A Recettear twin is cited as `recet:0x4xxxxx`.
- **Knowledge in `docs/`.** `FRONT.md` holds only open work; resolved arcs → `PROGRESS.md` or findings
  in the same edit. Archive, don't delete prose.
- **If a tool can't show you something, improve the tool.** Every driver report lists what the tool
  lacked; fix it before the next leg.
- **Human verification:** one-command setup + exactly what to look for.
- **Showcase = GitHub Pages** (`site/`, `.github/workflows/pages.yml`; no claude.ai artifacts):
  `python3 tools/showcase/build.py` renders it from committed numbers; frames are small JPEGs only.

## Where to read next
- Plan + what we carried over from the siblings: `docs/plans/phase0-foundation.md`.
- Engine overlap with Recettear: `docs/findings/engine-overlap.md`. Exe identity: `docs/reference/vendor-exe.md`.
- Formats: `docs/formats/README.md`. Game knowledge for drivers: `docs/game/README.md`.
- Delegation: `docs/AGENT-WORKFLOW.md`. Docs ownership: `docs/DOCUMENTATION.md`. History: `docs/PROGRESS.md`.
