# tools/rhost — in-process retail host

Runs the user's own `chantelise.unpacked.exe` **inside our process**, deterministically: the retail
side of every comparison is a function of (save, input). Forked 2026-12-05 from openrecet's
`tools/rhost` (Recettear, same EGS engine); its README is the long-form reference for every layer
below. Chantelise facts behind the VAs: `docs/findings/rhost-boot.md`.

## Quick use (from maximus)

```sh
python3 tools/rhost/rhost.py install-runner                 # once: stage + scheduled task chf-rhost-runner (Windows)
python3 tools/rhost/rhost.py det boot -n 3                  # determinism gate, Windows (default target)
python3 tools/rhost/rhost.py det boot -n 3 --target wine    # … under wine + Xvfb on maximus
python3 tools/rhost/rhost.py run boot --frames 600 --shot-at 300,600   # PNGs → $CHF_EPHE/rhost-runs/<batch>/boot/
python3 tools/rhost/rhost.py run boot --hook shadow:step    # retail-vs-retail rh_shadow self-check per logic step
python3 tools/rhost/rhost.py det boot -n 3 --headless       # fake devices: same state_sem on Windows and wine
python3 tools/rhost/rhost.py run boot --headless --frames 700 --extra "--snap-test 200:500:3"   # savestate self-test
python3 tools/rhost/rhost.py det boot -n 4 --calibrate      # learn system-pointer slots → volatile.txt (run on BOTH targets)
python3 tools/rhost/rhost.py headless-check title-newgame  # Windows: --headless state_sem == real devices
python3 tools/rhost/rhost.py corpus --bless|--check --target wine|win [--headless] [--only RE]   # the corpus gate
python3 tools/rhost/rhost.py diff A.rhs B.rhs               # classify two state dumps
python3 tools/rhost/rhost.py prune                          # drop Windows run dirs older than 12 h
```
`boot` = fresh start, no input. `SCEN` = `tests/scenarios/<SCEN>/trace.jsonl` (+ its `savefile`): `title-newgame`
(Start Game → slot 1 → prologue skipped with 0x40 held → field, first dialogue; anchor-segmented, 1719 frames),
`title-newgame-rd` (the same path authored with `rd`: a flat trace from boot, 1401 frames). The agent driver on
top of `--live`: `./rd`, `tools/drive/DRIVER.md`.
Long runs from a subagent: `tools/job run -- python3 tools/rhost/rhost.py …` (call budget, CLAUDE.md).

## Status (2026-12-05)

`title-newgame`: `det` PASS on Windows real, wine real, `--headless` on both; **headless ≡ Windows real**
(`headless-check` PASS, `state_sem` edb496082f630951) and headless identical across hosts. Anchors:
`docs/findings/title-flow.md`. A real `CreateDevice` that faults at f0 (Windows, first batch after staging) is
rerun by `rhost.py` (`[infra: …]`).


`det boot` (600 frames, title screen) **PASS on both targets**, real devices and `--headless`; 0
non-pointer differing dwords. **`--headless` is identical across hosts**: Windows and wine give the
same `state_sem` (dumps differ only in the HWND slot). Real devices differ between hosts in the
D3DCAPS8 copies retail keeps (stride 0x2f0 records at `0x9e0dfb4..`: GPU caps). `shadow:step`
120/120 calls, 0 divergences; `--snap-test 200:500:3` PASS, end state = the plain replay's.
Windows: 600 frames ≈ 1 s real / 0.6 s headless. **Hashes compare across rhost builds** (2026-12-06): the one
host-image pointer retail kept (the CRT's `_acmdln` `0x9ea1600` → rhost's `.bss` command line) moved to the fixed
page `0x5a010000` (command line + environment blocks); a 64 KB `.bss` + `.data` shift leaves `intro-event`'s
f1 / f2273 `state_sem` unchanged.

## Gates (0.8, 2026-12-06)

- **Silent by default:** real-device runs (`rd look` / `strip`, real det / corpus, Windows queue runs) get the
  fake DirectMusic / DirectShow objects of `rh_dev.c` with the real D3D8 (`dev: silent audio` in the log);
  `--audible` = the system's. `headless-check intro-event` (Windows) PASS with it: real silent ≡ headless
  (`5395cc34ae39dd64`). The opening movie does not play on real devices either (fake graph, as headless).
- **`--fb-hash`** (render gate, OSS): each `Present` hashes the composed back buffer (visible width, B,G,R; FNV-1a
  64 through one reused sysmem surface) and chains it: RESULT `fb=` `fb_frames=`, ` fb=` on `--hash-every` lines.
  Real devices only. Leaves retail state alone (`state_sem` equal with / without); wine: 2 runs equal fb chains.
- **Per-scenario volatile:** a run masks the global `volatile.txt` (host slots) + `tests/scenarios/S/volatile.txt`;
  `det S --calibrate` writes the scenario's (`--global` / `boot`: the global list).
- **`corpus --bless|--check`:** every scenario (`--only RE`) on one target / device kind; records
  `tests/scenarios/S/expected.TARGET[-headless].json`: end frame / rng / scene / `state_sem`, `sem_series` every
  600 frames, real devices also `fb` + `fb_series`, and `vol` (digest of the volatile list: a change says STALE →
  re-bless). Check prints PASS / FAIL with the first differing key / series frame. Not yet: chain leaves (OSS
  `legs`), `--hybrid` / `--standalone` (0.9 / 0.10), hookbisect + undef record / feed (need replace hooks: 0.9).

Same paths everywhere: retail keeps absolute paths (the ini path, the CRT's `_pgmptr`), so wine runs
see the Windows layout too (`drive_c/chf-rhost` → `$CHF_EPHE/rhost-wine`, its `game` → `$CHF_GAME`;
`rhost.py` makes the links).

## What makes a run deterministic

| source of difference | layer |
|---|---|
| wall clock (QPC / timeGetTime / GetLocalTime / time()) | virtual time `1000000 + 17·frame` ms; the clock fn `0x465f30` (3 call sites) returns the tick clock |
| frame pacing | the pacer `0x4661a0` (1 call site in WinMain) is the tick hook: host code on its own coroutine stack, retail's tick at its native stack depth. 3·17 ≥ the 50-unit period at fps=0 ⇒ exactly one logic step per tick |
| loader `CreateThread` races | DEFER: workers start suspended, run to completion at the next boundary |
| heap placement | `rh_heap.c` fixed-address arena `0x20000000..` |
| kernel handle numbers | `rh_handles.c` sequence-numbered fake handles |
| stack addresses in globals | fixed stacks: main `0x58000000`, workers `0x59000000` |
| command line / environment / startup info | fixed values; the strings on the fixed page `0x5a010000` (the CRT keeps the pointers) |
| audio (real devices) | fake DirectMusic / DirectShow (`rh_dev.c`), silent; `--audible` opts out |
| save.dat / chante.ini / game-dir writes | `rh_files.c` overlay: game dir read-only, copy-on-write into the run dir; `save.dat` absent unless supplied; canonical `chante.ini` copied into every run dir |
| real input | the pad poll `0x465850` is not called; masks come from the script (`word_9E6D7F8`, slot 1 `+0xa` zeroed) |
| focus / minimise pausing | `WaitMessage` → tick gate `0x9e6f680` = 1 |
| RNG seed | CRT holdrand `0x536f60` = 19937 at frame 0 |
| CPU / OS / registry / metrics / GetProcAddress / desktop mode | `rh_pin.c` reference answers (`--no-pin` disables); CPUID = MMX-only GenuineIntel so D3DX8 runs its x87 / MMX paths on every host |
| system-DLL pointers in retail memory, the HWND | `volatile.txt` (calibrated on both targets): masked in `state_sem`; `state_full` hashes every byte |

## Files

`rhost.c` core (IAT layer, tick coroutine, CLI), `rh_pin.c` host pins, `rh_heap.c` `rh_files.c`
`rh_handles.c` `rh_state.c` (hash / dumps / `rh_shadow`), `rh_trace.c` + `input_segtrace.c` (trace
replay / record / flatten; title / scene / prologue anchors), `rh_hooks.c` (hook registry: `step` only),
`rh_dinput.c`, `rh_shot.c` (back-buffer PNGs), `rh_dev.c` + `rh_dev_ref.h` + `gen_dev*.py`
(`--headless` fake D3D8 / DirectMusic / DirectShow / DInput; reference adapter = the Windows box,
probed by openrecet; a Chantelise re-probe 2026-12-05 gave the same caps, only the volatile mode list /
refresh / texture memory moved, so the table stays fixed), `rh_snap.c` (savestates), `rh_live.c` (`--live` command server), `rh_d3dprobe.c`,
`rh_play.c` (stub), `rhs.py` (dump reader), `win/` (queue runner), `chante.ini` (canonical settings).

Windows: `C:\chf-rhost\{bin\<sha12>,game,runs,queue}`, task `chf-rhost-runner` (interactive session:
sshd is session 0, no D3D), Defender exclusion on `C:\chf-rhost`. Disk guard refuses < 30 GB free.
Wine: prefix `$CHF_EPHE/wineprefix` (headless: `wineprefix-headless`), runs in `$CHF_EPHE/rhost-wine/runs/`.

## Not yet (FRONT 0.7+)

Field / dialogue / load anchors (`rh_trace.c`), free-play capture (`rh_play.c`),
hookbisect / undef record + feed / chain leaves (with the first replace hooks), user-environment scenarios.
