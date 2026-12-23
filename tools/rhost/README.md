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
python3 tools/rhost/rhost.py run SCEN --hook shadow:rand,replace:step   # port functions vs retail (rh_hooks.c, "Port hooks" below)
python3 tools/rhost/rhost.py corpus --check --hybrid --target wine --headless   # HYBRID_HOOKS replaced: must equal the pure blessing
python3 tools/rhost/rhost.py corpus --check --verify --target wine --headless   # VERIFY_HOOKS shadowed: 0 divergences, state = pure
python3 tools/rhost/rhost.py det boot -n 3 --headless       # fake devices: same state_sem on Windows and wine
python3 tools/rhost/rhost.py run boot --headless --frames 700 --extra "--snap-test 200:500:3"   # savestate self-test
python3 tools/rhost/rhost.py det boot -n 4 --calibrate      # learn system-pointer slots → volatile.txt (run on BOTH targets)
python3 tools/rhost/rhost.py headless-check title-newgame  # Windows: --headless state_sem == real devices
python3 tools/rhost/rhost.py corpus --bless|--check --target wine|win [--headless] [--only RE]   # the corpus gate
python3 tools/rhost/rhost.py corpus --check [--hybrid] --target wine --headless --only RE --extra="--pin-cpu sse2"   # D3DX's SSE2 maths: no blessing holds it,
    # so pure against replaced: tools/rhost/streams.py --state PURE_RUN_DIR PORT_RUN_DIR (the same maker of processor: rcpps, rsqrtss)
python3 tools/rhost/rhost.py diff A.rhs B.rhs               # classify two state dumps
python3 tools/rhost/rhost.py prune [--target wine]          # Windows run dirs older than 48 h, live rd sessions spared; wine: old dumps and inputs, logs kept (every wine batch does it itself)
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

## Port hooks (0.9, 2026-12-08; `rh_hooks.c`, trampoline + gates forked from DioramaEngine)

**A new module: `tools/port/README.md`** (`pb check | probe | gate | land`). Its rows, gate sites and hook names go into `tools/rhost/ports/<module>.json`, never into
`rh_hooks.c` / `rhost.py` (theirs: batches before 105). `build.sh` → `portreg.py` → `build/rhost/port_*.inc`.

Every `src/*.c` is linked into rhost.exe with `-DCHF_RHOST` (`build.sh`): `src/retail_data.h` globals are absolute symbols
at their retail VAs, so port and retail share one object. A row = name, VA, bytes popped, `pre` / `post` (shadow) / `rep`
(replace), `fret` (st0 return). One name may own several rows (a copy, a `jmp` thunk: `rand` = `0x4c2900` + `j__rand
0x45d540`); a row's `jsite` = one tail `jmp` (E9) to its VA, patched too (`redirect_calls` rewrites E8 calls only); `entry` = reached
through a pointer only (thread entries): replace writes a `jmp` at the VA. Shadow of such a row needs `steal` = the bytes of its first whole,
position-independent instructions (>= 5): they run from a copy, the entry becomes a jmp to the stub (2026-12-17, the script commands); `hook-row` log
lines say which rows of the name a run reached. `--hook shadow:NAME[@N]` (every Nth call compared) / `replace:NAME`; `rhost.py` `VERIFY_HOOKS` / `HYBRID_HOOKS`
feed `corpus --verify` / `--hybrid`.

- **A probe line's arguments** (hex, `,`): `@X` first = ECX, then `$X` = EDX (a register argument), then the stack arguments (up to 20).
- **`^VA` in a probe line** (`Probes.through`): in the port's half only, retail's VA jumps to that row's port. With a probed VA that has no row, both halves
  run retail's function: unported retail code (a parser, a driver) around ported callees.
- **`--probe FILE`** calls functions by hand on a live state, retail against port; **`--mutants LIST`** runs those probes against every planted change of a port file (`tools/port/MUTATE.md`).
  **A half may end in an exit:** `ExitProcess(code)` (the import, or a stand-in's jump to the address a line writes with `VA=exit`: stdcall, one argument) leaves that half back to the loop;
  x87 stack, SEH list, hook stacks, gate contexts put back. How a half ended (returned / exited with which code) is compared always, `.noeax` rows too, and the state as after a return; no EAX / st0
  after an exit. **The port's half starts on 64 KB of junk** (0xa5a5a5a5), on our stack and on the game's below the probe's frame (`g_gate.buf`): a local it reads unwritten shows. `probe-exits N` = probes in which retail did not return. A raised software exception (code < 0xc0000000) that no handler of the half takes is a third end (`raised`); a fault stays fatal. `probelib.py`: `Fakes(fail=(0x4c2fbf, noreturn()))`, `EXIT`.
- **Stack-neutral trampoline:** the call site jumps to a stub that writes nothing below ESP and switches to a hook stack:
  main thread `[.., 0x587f0000)` when ESP is in retail's `[0x58800000, 0x59000000)`; the loader workers (serialized, DEFER)
  `[.., 0x593f0000)` when in `[0x59400000, 0x59800000)`; elsewhere (already on a hook stack) it stays, 0x40 below ESP.
  2026-12-08: without the 0x40 the post stub's `call hook_leave` sat on the dead return slot hook_leave rewrites; hooks
  entered on a worker (the 8-slot shuffle `0x41b760` draws `j__rand` in a loader) returned the return address as EAX.
- **Full-state shadow** (`rh_fs_pre` / `rh_fs_post`, `rh_state.c`): .data + the arena saved before retail's call; after
  it retail's outcome saved, the pre-state restored, the port run, every dword compared (+ the x87 CW), retail's outcome
  restored. ~0.1 s a call: sample with `@N` (a row past 400 full-state compares drops to every 600th call by itself).
  `--extra=--hook-after F`: calls before frame F are counted, not compared (a late leg in minutes, when an earlier leg already verified the prefix).
- **Retail call gates:** a port function reaches unported code through one pointer per call site (`src/app.h`
  `g_app_calls`, defaults = the retail VAs). `bind_port()` points them at gate wrappers: the callee runs on retail's stack
  at the ESP retail's call has (the replaced fn's entry ESP, pushed as a context by its `rep`, minus the depth at the site:
  `python3 tools/ida/spdelta.py FN`); the gate calls what the site's E8 / E9 targets **now** (rhost's own redirects, e.g.
  the scripted pad poll, and other hooks' stubs honoured). A gated tail `jmp` runs at entry + 4 (its return slot is put
  back after). No dead-stack scrub yet (DE's `rh_scrub.c`): add it when a divergence is attributed to uninitialized stack.

- **Outputs on retail's stack** are outside a full-state shadow (`.data` + arena): a function that writes through a pointer to its caller's locals
  needs its own pre / post that saves, restores and compares the pointee (`item_bonus`), else the re-run applies twice, unreported.
- **Host-side effects** a full-state shadow cannot roll back (rhost's thread ids + deferred workers, fake-device objects,
  file positions): a call during which retail created a thread, opened a handle, or made / freed a fake-device block (`rh_dev_events`,
  `--headless` only) is not re-run (`skipped`). Functions that do I/O: replace only,
  gated by the hybrid corpus.
- **Ported callers of ported callees**: a gate inside a function the port called directly derives its ESP from the caller's
  context (the step's gates from a replaced step's entry, or from the port pacer's: its call at depth 8 → entry P − 0xc).
- **rhost's own retail calls**: the pacer row's stub becomes `g_va_tick` (rhost's tick calls it on the game stack).

| hook | retail | port | notes |
|---|---|---|---|
| `rand` | `FUN_004c2900` + thunk `0x45d540` (cdecl; holdrand `0x536f60`) | `src/crt.c crt_rand` | shadow + replace |
| `rand01` | `FUN_0045d550` (st0: `fret`) | `src/rng.c rand01` | shadow + replace |
| `step` | `FUN_00466030` (no frame; gates at entry / entry, tail jmp at entry + 4) | `src/app.c app_step` | full-state shadow `@600` + replace |
| `pacer` | `FUN_004661a0` (rhost's tick target) + `0x465fb0` `0x466020` `0x466040` `0x4660a0` `0x466120` inside it | `src/pacer.c pacer_tick` | replace only (steps + render); gates: clock ×3, render `0x45a180`, Sleep ×2, sprintf ×6 (the buffer on retail's frame) |
| `pace_acc` / `pace_mark` / `load_meter` | `FUN_00465fc0` / `FUN_00465ff0` / `FUN_00466070` | `src/pacer.c` | shadow (the 4 state words) + replace |
| `dbg_text_put` | `FUN_00457d20` (cdecl; grid `0x9dbf1b0`) | `src/pacer.c` | shadow (the 80-byte row + EAX) + replace |
| `scene` | `FUN_00459170` (push ebx / esi / edi: every site at depth 0xc + args → one gate) | `src/scene.c scene_update` | full-state shadow `@600` + replace |
| `audio` | `FUN_0047b790` (sub esp,104h + 3 pushes: sites at 0x110 + args, the third sprintf at 0x12c; buffer entry − 0x100); the step's tail `jmp` 0x46603a redirected too (row `jsite`) | `src/audio.c audio_update` | full-state shadow `@600` + replace; EAX dead (not compared) |
| `loader_scene` / `loader_event` / `loader_map` | `FUN_00458880` / `FUN_004589b0` / `FUN_00458960` (thread entries: no call sites, row `entry` → a jmp at the VA; gates on the worker's stack at entry / entry − 4 / entry) | `src/loader.c` | replace only (asset I/O) |
| batch 2 (shared gate `src/gate.h`: `G_SITES` = site → fn VA + offset) | `fade_tick` `0x458630`, `fade_done` `0x458830`, `fade_close` `0x458680`, `fade_open` `0x458790` (`src/fade.c`); `scene_busy` `0x458870`, `scene_timers` `0x458e80` (`src/scene.c`); `load_start` `0x458b10` + `0x458c40` (`src/loader.c`); `field_tick` `0x440690` (tail jmp at entry + 4), `bubble_tick` `0x4076a0`, `evt_447490`, `tex_free8` (`src/field.c`); `font_stats` `0x4664c0` (`src/font.c`: sprintf gated, buffer entry − 0x100); `title_bgm` `0x47c610` (`src/title.c`) | one generic row (`run_gen` / `post_gen`) | full-state shadow + replace; `load_start` (CreateThread through retail's IAT slot `0x4d10e8`) and `tex_free8` (`0x45e2a0` Releases COM textures: a re-run releases twice → game exit) replace only |
| batch 3 (same shared gate; `G_SITES` also carries ECX: thiscall `0x405530`) | `timer_57ce0c` `0x40b0b0`, `field_kind` `0x4405d0` (`jsite` field_tick's tail jmp 0x4406a4), `slot_reset` `0x437690` (`jsite` 0x476fa9), `player_set` `0x46e4a0` (`src/field.c`); `evt_start` `0x447400`, `evt_45ab70` (`src/event.c`); `staff_start` `0x41b070`, `staff_done` `0x41b0a0` (`src/ending.c`); `title_menu` `0x47c4f0` (`src/title.c`); `bgm_volume` `0x47b720` (`src/audio.c`: COM SetVolume called directly); `tex_free_group` `0x45e2a0`, loaders `0x45f950` `0x45f9d0` `0x45fb20` `0x45fd60` `0x45ff00` `0x45aa90` `0x45fc30` (sprintf buffer entry − 0x100), `tex_release_all` `0x461210`, `chr_swap` `0x460690` (`src/assets.c`) | `run_gen` / `post_gen` | full-state shadow + replace; `tex_free_group` and the `src/assets.c` loaders replace only (device textures created / Released) |
| batch 4 (shared gate; `gct3` = thiscall with args; COM through `src/com.h`; MessageBoxA / wsprintfA = retail's IAT slots) | `menu_hand_set` `0x430740`, `menu_reset` `0x479030` (`src/title.c`); `load_start` + `0x458b40` (`src/loader.c`); `evt_open` `0x45ad60`, `evt_reset` `0x45ac00` (`src/event.c`); `save_load` `0x4648b0`, `save_validate` `0x464830`, `save_slot_fresh` `0x4647b0`, `file_size` `0x42fd40` (`src/save.c`); `font_make` `0x405e60`, `font_menu` `0x406310` (`jsite` 0x47905b), `font_message` `0x406150` (`src/font.c`); `equip_update` `0x46e070`, `item_bonus` `0x469c90` (`src/field.c`); `read_asset` `0x45e2e0`, `tex_link` `0x45e1b0`, `tex_free_one` `0x45e260`, `tex_free12` `0x45ffe0`, `model_rec_free` `0x45e690` (`src/assets.c`); `model_free` `0x405530`, `model_release_meshes` `0x405550`, `model_free_tree` `0x405570`, `frame_release_meshes` `0x4055c0` (`src/xfile.c`); `bgm_play` `0x47b5e0` (`src/audio.c`); `movie_poll` `0x40b5f0` (`src/movie.c`); `pause_request` `0x458f20`, `pause_begin` `0x458f00`, `pause_release` `0x458f10` (`src/scene.c`) | `run_gen` / `post_gen` (`noeax` = retail's EAX is dead: not compared) | full-state shadow + replace for `VERIFY_HOOKS`' names; replace only: COM objects, fonts (GDI), files, threads. `compared` in the report = really compared (nested / host-effect calls only count as `skipped`): a row nested in another row's sampled shadow (`equip_update` in `slot_reset`, `save_slot_fresh` in `save_validate`) is compared by running it alone: `corpus --check --hook shadow:NAME` |
| batch 5 (shared gate) | `boss_end_8` `0x43f270`, `_47` `0x43f620`, `_15` `0x43f8d0`, `_38` `0x43fc60`, `_23` `0x43fe70`, `_31` `0x4401f0` (by map kind), `cam_shake` `0x446a90`, `flash` `0x458e20`, `bubble_set_750` `0x407750`, `bubble_set_730` `0x407730`, `map_by_kind` `0x468770` (`src/boss.c`); `se_request` `0x47b6e0`, `se_request2` `0x47b710`, `se_play` `0x47c1e0` (`src/audio.c`: the new state goes to its argument slot, entry + 4); `map_warp` `0x458c70`, `bubble_close` `0x407140`, `stones_back` `0x46ea50` (`src/field.c`); `field_unload` `0x461640` (`src/assets.c`) | `run_gen` / `post_gen` | full-state shadow + replace; `se_play` / `field_unload` replace only (COM). **`boss_end_47` is never reached by the corpus: ported, unverified** |
| batch 6 (shared gate) | `actors_tick` `0x42d050`, `player_tail` `0x46dee0`, `anim_set` `0x46c7d0`, `anim_step` `0x46c800` (`src/actor.c`); `bubble_open` `0x407070` (`src/field.c`); `map_tables_reset` `0x429d90` (tail jmp → `_reset2` `0x429df0`: `jsite` 0x429daf) (`src/loader.c`); `pause_menu_init` `0x468540`, `shop_list_refresh` `0x479480` (`src/menu.c`); `staff_roll_tick` `0x41b0c0` (`src/ending.c`); `font_create` `0x405ef0` (thiscall, pops 12), `tree_free` `0x402770` (`src/xfile.c`), `field_load` `0x4612c0` (`src/assets.c`), `data_stream_read` `0x430070` (`src/archive.c`) | `run_gen` / `post_gen`; `anim_*`: their own pre / post (the 24-byte record) | full-state shadow + replace; `font_create` / `tree_free` / `field_load` / `data_stream_read` replace only. `font_create`'s GDI calls and the old font's Release run on retail's stack too: what they leave below ESP is the `lfFaceName` tail (quirk 8) |
| batch 7 (shared gate) | `worldmap_init` `0x476da0` (tail jmp to `slot_reset`), `worldmap_tick` `0x477530` (`src/worldmap.c`); `pause_menu_tick` `0x4687a0` (`src/menu.c`); `prologue_tick` `0x4678c0` (`src/title.c`); `font_debug_menu` `0x4064a0` (`src/font.c`: **only its early-out is reachable**, quirk 12) | `run_gen` / `post_gen` | full-state shadow + replace. `prologue_tick`: only the normal prologue (`0x9b2741c` = 1) is reached by the corpus; **the extra one (2) is ported, unverified** |
| batch 8 (shared gate; `gcn` = any argument count) | `tex_free_worldmap` `0x45fbc0`, `_prologue` `0x45fae0`, `_ending` `0x45fd50`, `dev_objects_reset` `0x45ef80` (`src/assets.c`); `ask_reset` `0x4798d0`, `ask_open` `0x4798f0`, `ask_tick` `0x479930`, `menu_hand_move` `0x4307b0`, `menu_hand_tick` `0x430770` (`src/title.c`); `pause_hand_move` `0x468af0`, `pause_rows_tick` `0x469990`, `equip_page_tick` `0x469510`, `item_stacks` `0x478ee0`, `shop_stock` `0x479100`, `shuffle` `0x4790c0` (`src/menu.c`); `evt_flags_reset` `0x447d90`, `evt_tick` `0x45ada0` (`src/event.c`); `map_state_reset` `0x437710` (`src/loader.c`); `save_commit` `0x464950` (`src/save.c`); `model_load` `0x404330` (thiscall, pops 12), `frame_free` `0x401950`, `mesh_free` `0x401710` (`src/xfile.c`); `lzw_decode` `0x430550`, `lzw_bits` `0x430660`, `lzw_expand` `0x430700`, `lz_decode` `0x4303f0` (`src/archive.c`); `worldmap_door_input` `0x477030`, `_place_input` `0x477260`, `_is_open` `0x477230` (`src/worldmap.c`); `player_map_effects` `0x46dd40`, `actor_move` `0x42c860`, `actor_think` `0x42af80`, `actors_clips` `0x42a760`, `actor_die` `0x42b6c0` (`src/actor.c`) | `run_gen` / `post_gen` | full-state shadow + replace; `tex_free_*` / `save_commit` / `model_load` / `frame_free` / `mesh_free` / `shuffle` (its array is on the caller's stack) replace only. `actor_move`'s hit record and `shop_stock`'s index list sit in retail's frame. Rows nested in another sampled row (`lzw_bits`, `lzw_expand`, `ask_reset`, `worldmap_is_open`, `shop_stock`) are compared alone: `--hook shadow:NAME` |
| batch 9 (shared gate; `gcf1` = a callee returning in st0) | `evt_cmds` = the 29 script commands `0x45c140`..`0x45c6b0` (one name, 29 rows), `evt_parse` `0x45c6e0` (the line buffer = retail's frame, entry − 0x400), `str_prefix` `0x463ef0` (`src/event.c`); `ground_at` `0x42ebd0`, `mesh_select` `0x42e010` (`src/ground.c`); `model_clip` `0x41bae0`, `turn_to_player` `0x41bbd0`, AIs `ai_hopper` `0x41e260`, `0x41c5f0`, `0x426f60`, `0x427130`, `0x427190` (`src/ai.c`); `killed_add` `0x42c830`, `stone_colour` `0x4383c0`, `bits_spawn` `0x446880`, `kill_401540`, `kill_4011a0` (`src/actor.c`); `after_image` `0x458e40` (`src/scene.c`); `model_render_state` `0x404480` (thiscall, pops 4), `model_projection` `0x4043f0` (`src/xfile.c`) | `run_gen` / `post_gen`; `ground_at`: its own pre / post (the 64-byte record + `0x50fcf0`) | full-state shadow + replace; `evt_parse` / `model_*` state rows replace only. `mesh_select` is not in `VERIFY_HOOKS` (36M calls in 3 scenarios; `ground_at` compares its output). **`0x45c170` (`windowset:`) is never reached: ported, unverified** |
| batch 10 (shared gate) | `wall_ray` `0x42f110`, `wall_ray_tiled` `0x42f5d0` (`src/ground.c`); AIs by kind: `ai_41c470` (11 12), `ai_41cc80` (41 42 43), `ai_41e840` (0 39 45 74 75 86), `ai_41ec20` (44 76 77), `ai_41f650` (18), `ai_425da0` (14), `ai_425fb0` (22..25), `ai_426450` (36 78), `ai_426a50` (2), `ai_427600` (3, variant 0) (`src/ai.c`) | `run_gen` / `post_gen`; the rays: their own pre / post (t and the 64-byte record on the caller's stack, `0x50fcf0`, `0x5e1440`) | shadow + replace |
| batch 11 | `effect_spawn` `0x443b50` (`src/effects.c`), `shots_spawn` `0x4426c0`, `shot_serial` `0x441440` (`src/shots.c`), `actor_slot` `0x41b8b0`, `actor_spawn` `0x41de00`, `actor_hp_scale` `0x41b7e0` (st0) (`src/actor.c`), AIs `ai_41bce0` (kind 28) `ai_41bec0` (52) `ai_41c0c0` (50 54) `ai_41df10` (19) `ai_41e610` (51) `ai_41f380` (55) `ai_426800` (21 87 88 89) `ai_426c70` (53) `ai_426ef0` (73) `ai_428680` (3, other variants) `ai_428970` (38 85) (`src/ai.c`) | `run_gen` / `post_gen`; hp scale: st0 only | shadow + replace |
| batch 12 | `ai_428d60` (kind 8), `ai_429410` (7; variant 2 = `0x428e90` inside it: its gates derive from 0x429410's entry − 0xc), `ai_4290d0` (56), `ai_4295a0` (4, the golem), `golem_brood` `0x429d00`, `turn_towards` `0x46c890` (st0) (`src/ai.c`) | `run_gen` / `post_gen` | shadow + replace |
| batch 13 | `model_shaders` `0x4040a0`, `model_open` `0x402820`, `tree_init` `0x402750`, `frame_init` `0x401820`, `frame_bind_bones` `0x402b60`, `model_drop_tree` `0x405620`, `tree_bounds` `0x402580` (`src/xfile.c`; thiscall) | `run_gen` / `post_gen` | shadow + replace; `model_shaders` / `model_open` / `model_drop_tree` replace only (device, files, heap) |
| batch 14 | `xobj_parse` `0x402bf0`, `xobj_animset` `0x4033b0`, `xobj_anim` `0x403540`, `frame_add_child` `0x402230`, `tree_find` `0x4027c0`, `frame_sum` `0x402280`, `frame_farthest` `0x4023f0` (`src/xfile.c`) | the two walks: their own pre / post (the caller's sum, count, distance on its stack) | shadow + replace; the parsers replace only |
| batch 15 | `mesh_load` `0x402ed0`, `mesh_skin` `0x403ef0`, `texture_load` `0x45e4b0`, `mesh_init` `0x4016c0`, `frame_add_mesh` `0x402270`, `tree_add_anim` `0x4027a0`, `frame_find` `0x4021b0` (`src/xfile.c`) | `run_gen` / `post_gen` | shadow + replace; the first three replace only |
| batch 16 | `map_start` `0x437740`, `boss_end_reset` `0x43f250`, `kills_reset` `0x401170`, `records_reset` `0x40d250`, `bubble_reset` `0x407020`, `actors_reset` `0x41b760` (`src/mapstart.c`), `map_mesh_load` `0x45efa0` (`src/xfile.c`) | `run_gen` / `post_gen` | shadow + replace; `map_mesh_load` replace only |
| batch 17 | `objects_tick` `0x43a990` (`src/mapobj.c`), `map_markers` `0x42e060` (`src/ground.c`), `fish_reset` `0x40d2c0`, `timer_57ce0c_reset` `0x40b0a0` (`src/mapstart.c`) | `run_gen` / `post_gen` | shadow + replace |
| batch 18 | `map_load` `0x460750`, `meshes_reset` `0x42e040`, `chars_used` `0x42df80`, `floor_mask` `0x4604f0`, `object_place` `0x4465a0` (`src/mapload.c`) | `run_gen` / `post_gen` | shadow + replace; `map_load` / `chars_used` / `floor_mask` replace only |
| batch 19 | `tri_set` `0x42e900`, `tris_build` `0x42e380`, `collision_load` `0x45e6d0` (`src/ground.c`) | `run_gen` / `post_gen` | shadow + replace; `collision_load` replace only |
| batch 20 | `field_step` `0x440890` (`src/fieldstep.c`) | `run_gen` / `post_gen` | shadow + replace |
| batch 21 | `scene_lift` `0x446e40`, `scene_arrival` `0x4556b0`, `scene_map` `0x446ff0`, `actors_animate` `0x41bb80`, `map_tick` `0x4406b0`, `fall_check` `0x447bd0`, `hidden_taken` `0x446c10`, `pickup_take` `0x46e770` (`src/fieldsys.c`) | `run_gen` / `post_gen` | shadow + replace |
| batch 22 | `actors_run` `0x42d220`, `clips_fade` `0x420dd0`, `ai_422b00` `0x422b00` (kind 96), `notice` `0x46ec70` (`src/actorrun.c`) | `run_gen` / `post_gen` | shadow + replace |
| batch 23 | `ai_424c00` (kind 34, the crab), `ai_41d2e0` (46 83 84) (`src/ai.c`) | `run_gen` / `post_gen` | shadow + replace |
| batch 24 | `ai_421040` (35, the jelly), `ai_4278c0` (66, eats pickups), `ai_422db0` (63 64, the pair) (`src/ai.c`) | `run_gen` / `post_gen` | shadow + replace |
| batch 25 | `ai_423ff0` (62, the pair's leader; 65), `ai_423800` (69 and its arms 70 71; 72), `ai_4217e0` (47 90 93, the wyvern) (`src/ai.c`) | `run_gen` / `post_gen` | shadow + replace |
| batch 26 | `title_menu_tick` `0x47c650` (`src/titlemenu.c`), `frame_draw` `0x45a180` (`src/framedraw.c`) | `run_gen` / `post_gen` | shadow + replace; `frame_draw` replace only |
| batch 27 | 20 fns: hits, heals, drops (`src/fieldhp.c`), a map's actors, follower paths (`src/actorspawn.c`), small setters, title / scene 8 drawing (`src/fieldbits.c`); names: `rhost.py` `VERIFY_HOOKS` | `run_gen` / `post_gen` | shadow + replace |
| batch 28 | `loading_draw` `0x458cb0`, `magic_circle_draw` `0x40ade0`, `item_box_draw` `0x40b0d0`, `speech_draw` `0x40a800`, `staff_draw` `0x41b280`, `shared_textures_load` `0x45f650` (`src/overlay.c`) | `run_gen` / `post_gen` | shadow + replace; `shared_textures_load` replace only (loads files) |
| batch 29 | `map_kind_N`, 22 map kinds' start scripts (`src/mapscripts.c`) | `run_gen` / `post_gen` | shadow + replace |
| batch 30, 31 | the other 23 `map_kind_N`, `hidden_place` `0x446bd0`, `map_kind_1_reset` `0x44b4a0` (`src/mapscripts.c`) | `run_gen` / `post_gen` | shadow + replace |
| batch 32 | 22 small shared fns (`src/smallbits.c`; names: `rhost.py` `HYBRID_HOOKS`) | `run_gen` / `post_gen`; text: `post_font` | shadow + replace; `font_size` `target_back` `target_take` `pause_wash` `screen_textures` replace only (device objects) |
| batch 33 | `quad_add` `0x405980` + 2 variants, `quad_turned`, `text_centred`, `text_revealed`, 2 textures (`src/quads.c`) | `quad_add`(`_mirrored`): `pre_quad` / `post_quad` (the rectangle scaled in place on the caller's stack) | shadow + replace; the textures replace only |
| batch 34 | `text_draw` `0x466d00`, `text_shown` `0x4676e0` (`src/text.c`), width in st0: gates use `callf` | `run_gen` / `post_gen`, st0 compared | shadow + replace |
| batch 35 | `fade_over_draw` `0x459790`, `counter_draw`, `worldmap_draw`, `magic_page_tick`, `options_page_tick`, `screen_release` (`src/screens.c`) | `run_gen` / `post_gen` | shadow + replace; `screen_release` replace only |
| batch 36 .. 38 | `window_frame` `0x46b690`, `exchange_draw` `0x430af0`, `priest_draw` `0x430e30` (`src/shops.c`), `item_page_tick` `0x468fd0` (`src/screens.c`), `dbg_draw` `0x457d60` (`src/dbgdraw.c`) | `run_gen` / `post_gen`; the two screens: `post_font` | shadow (`pause-pages`, `map-teller`) + replace; **unverified: `exchange_draw` (needs the Familiar Forest), `dbg_draw` (dead code, quirk 12)** |
| batch 39 .. 41 | `glyph_get` `0x466ee0`, `glyph_tga` `0x467330` (22 stack arguments: read from the stack) (`src/glyph.c`), `pause_menu_draw` `0x46ba50` (`src/pausedraw.c`), `magic_page_draw` `0x46a9b0`, `options_page_draw` `0x46ac10`, `fish_page_draw` `0x46ae90` (`src/pausepages.c`) | `run_gen` / `post_gen`; the pictures: `post_font` | shadow + replace; `glyph_tga` unverified (only after a failed texture lock) |
| batch 42, 43 | `item_page_draw` `0x46b230`, `equip_page_draw` `0x469da0` (`src/pausepages.c`), `equip_box_draw` `0x4072a0`, `priest_tick` `0x477800` (`src/teller.c`) | `run_gen` / `post_gen`; the two pages: `post_font` | shadow + replace |
| batch 44, 45 | `map_list_draw` `0x477b60` (`src/maplists.c`), `title_screen_draw` `0x47d3e0` (`src/titledraw.c`) | `run_gen` / `post_font` | shadow + replace |
| batch 46 | `prologue_draw` `0x467be0` (`src/crawl.c`) | `run_gen` / `post_gen` | shadow (`opening-crawl`) + replace; the second scenario's crawl: unverified |
| batch 47, 48 | `shop_draw` `0x47a6d0` (`src/shopdraw.c`), `shop_tick` `0x479b50`, `shop_restock` `0x479570`, `shop_say` `0x4798a0`, `item_room` `0x46e6a0` (`src/shoptick.c`) | `run_gen` / `post_gen`; the drawing: `post_font` | shadow (`shop`) + replace; the field's shop (kinds 1, 2): unverified |
| batch 49 .. 51 | `field_draw` `0x434000` and its children: lights, the map's materials and meshes, flat actors (`src/fielddraw.c`); `sheet_draw` `0x4346d0`, `fairy_shine_draw` `0x432330`, `objects_draw` `0x433a60` (`src/fieldpass.c`); `actor_model_draw` `0x431ad0`, `in_sight` `0x478b10` (`src/actordraw.c`) | `run_gen` / `post_gen` | shadow + replace; the collision-triangle view (`0x9e6f6cc`) and `map_parts`: unverified |
| batch 52 .. 56 | `water_draw` `0x432780` (`src/fielddraw.c`); `sun_draw` `0x406ca0`, `flare_draw` `0x4069f0`, `on_screen` `0x478c80` and the view's helpers (`src/sundraw.c`); `shadows_draw` `0x434af0` (`src/shadows.c`); `actors_draw` `0x4360f0` (`src/actorpass.c`); `drops_draw` `0x40f850` (`src/effectpass.c`); `model_pose` `0x404570`, `model_place` `0x4052a0`, `parts_show` `0x4051f0` and their helpers (`src/posing.c`) | `run_gen` / `post_gen` | shadow + replace; `view_scale`: replace only |
| batch 57 .. 59 | `part_pose` `0x401a30`, `mesh_show` `0x405160`, `mesh_plain` `0x404720`, `mesh_skinned` `0x404790` (`src/skinning.c`); `camera_tick` `0x43e790`, `view_made` `0x401640` (`src/fieldcam.c`); `pause_blur` `0x459a90` (`src/pauseblur.c`) | `run_gen` / `post_gen` | shadow + replace; `mesh_skinned`: never compared |
| batch 60 .. 62 | `event_draw` `0x45b270` (`src/eventdraw.c`; hooked at its tail jump `0x45abf5`: `.jsite`), `quad_add_whole` `0x405bc0` (`src/quads.c`); `mesh_shaded` `0x404ae0`, `map_talk_tick` `0x4013d0`, `gauge_frame_draw` `0x407830`, `actor_sighted` `0x46eab0`, `spell_line` `0x46ecc0`, `segments_cross` `0x42fb10` (`src/fieldsmall.c`); `kept_outside` `0x46ca00`, `aimed_at` `0x470630`, `both_sides` `0x42fc80`, `side_of` `0x42fcf0`, `shot_thrown` `0x442580` (`src/herstep.c`) | `run_gen` / `post_gen`; the event: `post_font` | shadow + replace |
| batch 63 .. 65 | `her_walk` `0x46ce40` (a frame aligned to 8: its gate offsets count from `gate_base`), `footing` `0x46cdb0` (`src/herwalk.c`); `spell_cast` `0x46fbb0` (`src/spellcast.c`); `shot_spawn` `0x441450`, `lasting_start` `0x46fb50` (`src/shotspawn.c`) | `run_gen` / `post_gen` | shadow + replace; `lasting_start`: never called |
| batch 66 .. 68 | `meadow_tick` `0x44b7c0`, `meadow_stock` `0x44bd90` (`src/meadow.c`); `plains_tick` `0x4494b0` (`src/plains.c`); `ruin_hall_tick` `0x449b80`, `ruin_gate_tick` `0x44a010` (`src/ruins.c`); the map kinds' scripts are hooked at their tail jumps (table `0x4406d4`: `.jsite`) | `run_gen` / `post_gen` | shadow + replace |
| batch 69 .. 72 | the rooms of the later ruins (`src/caverns.c`, `.jsite`): `nest_hall_tick` `0x44ed30`, `nine_marks_tick` `0x4501a0`, `nest_bridge_tick` `0x4522d0`, `far_shore_tick` `0x4505f0`, `garden_tick` `0x453180`, `crates_tick` `0x454980`, `red_slime_hall_tick` `0x44f600`, `ambush_tick` `0x44fbe0`, `cloister_tick` `0x454480`, `spirit_room_tick` `0x451970`, `terraces_tick` `0x452bb0`, `ascent_tick` `0x457990` | `run_gen` / `post_gen` | shadow + replace |
| batch 73 .. 76 | the lords' rooms and the palace (`src/caverns.c`; the map scripts by `.jsite`): `ledge_path_tick` `0x4512f0`, `jelly_tick` `0x44e7c0`, `golem_tick` `0x447600`, `drisby_brood` `0x44de20`, `hidden_appears` `0x446dd0`, `boss_down` `0x43f260`, `crab_tick` `0x44e070`, `storm_brood` `0x453e30`, `wyvern_tick` `0x453840`, `red_moon_tick` `0x453f50`, `palace_gate_tick` `0x454db0`, `shades_tick` `0x4558b0`, `showdown_tick` `0x455f70` | `run_gen` / `post_gen` | shadow + replace |
| batch 77 | `last_battle_tick` `0x4567e0` (`src/caverns.c`, `.jsite`) | `run_gen` / `post_gen` | shadow + replace |
| batch 78 | the field's small parts (`src/fieldparts.c`): `lesson_next` `0x44b520`, `lesson_talked` `0x44b550`, `lesson_cleared` `0x44b5b0`, `lesson_0` `0x44b610`, `lesson_1` `0x44b640`, `lesson_2` `0x44b670`, `lesson_3` `0x44b6a0`, `lesson_4` `0x44b6e0`, `lesson_5` `0x44b710`, `lesson_6` `0x44b740`, `lying_taken` `0x46e9d0`, `pair_clip` `0x46fb00`, `light_hit` `0x471060`, `thrown_tick` `0x471170`, `marks_stood` `0x446ad0`, `name_show` `0x407670`, `bubble_at` `0x407770`, `bubble_read` `0x407790`, `field_9dbe614` `0x447d80`, `summon_count` `0x4566c0`, `clear_9e6f6e8` `0x4678b0`, `hidden_4` `0x4011f0`, `hidden_23` `0x401240`, `hidden_14_15` `0x4012e0`, `hidden_12` `0x401380`, `hidden_44` `0x4015a0`, `clip_to` `0x41bb30`, `jelly_arm` `0x420f00`, `jelly_struck` `0x420f70`, `wyvern_struck` `0x421740`, `crab_struck` `0x424b70`, `held_by` `0x429dc0`, `still_struck` `0x4237f0`, `barrel_holds` `0x438360`, `lying_put` `0x446760`, `found_before` `0x446d70`, `built_chest_opened` `0x446da0`, `warp_arm` `0x447440`, `shade_fell` `0x4554f0`, `shop_open` `0x479510`, `chest_opened` `0x437ef0` | `run_gen` / `post_gen` | shadow + replace |
| batch 79 | `town_tick` `0x447eb0` (`src/town.c`, `.jsite`) | `run_gen` / `post_gen` | shadow + replace |
| batch 80 .. 83 | `shot_hits` `0x438480` (`src/hits.c`; a frame aligned to 8: `gate_base`), `effect_quads_fill` `0x40b8a0` (`src/effectquads.c`), `effects_tick` `0x40d2e0` (`src/effecttick.c`), `shots_tick` `0x43b020` (`src/shottick.c`) | `run_gen` / `post_gen` | shadow + replace |
| batch 84 | `hud_draw` `0x4079f0` (`src/huddraw.c`) | `run_gen` / `post_gen` | shadow + replace |
| batch 85 | `her_tick` `0x471280` (`src/hertick.c`) | `run_gen` / `post_gen` | shadow + replace |
| batch 86 | `effects_draw` `0x410f10` (`src/effectdraw.c`) | `run_gen` / `post_gen` | shadow + replace |
| batch 87 | `tables_load` `0x4619a0`, `clips_load` `0x463f30`, `fish_line` `0x4617e0`, `item_line` `0x478dd0` (`src/tables.c`); `rng_seed` `0x45d530`, `dbg_text_clear` `0x457d00`, `title_bits_reset` `0x4584f0`, `quads_reset` `0x4058b0`, `world_reset` `0x457c40`, `settings_load` `0x4643f0`, `glyphs_reset` `0x466470`, `storage_size` `0x42ff30`, `storage_open` `0x42fd70`, `font_files_load` `0x466590` (`src/boot.c`) | `run_gen` / `post_gen` | shadow + replace; `tables_load`, `clips_load`, `storage_open`, `font_files_load` replace only (files). **The loose-file branches and `serif.txt` are not reached: ported, unverified** |
| batch 88 | `win_main`, `window_make`, `window_proc`, `windows_note`, `windows_back`, `window_noted`, `window_put_back`, `device_make`, `camera_reset`, `model_slot_init`, `model_slots_init`, `input_make`, `pad_found`, `pad_axis_found`, `input_drop`, `all_drop`, `setting_save`, `settings_save`, `restart`, `sound_make`, `sound_unload`, `sound_drop`, `statics_init` (`src/window.c`, `src/soundstart.c`, `src/statics.c`) | `run_gen` / `post_gen`; every system call goes through a gate (it can call the window procedure) | replace only but `camera_reset`. **Never reached: what runs at the game's end (`all_drop`, `settings_save`, ..), the pads' callbacks, `restart`: ported, unverified** |
| batch 89 | `mat_mul`, `mat_mul_transpose`, `mat_transpose`, `mat_inverse`, `mat_scaling`, `mat_translation`, `mat_rotation_x`, `mat_rotation_y`, `mat_rotation_z`, `mat_rotation_axis`, `mat_rotation_quat`, `mat_shadow`, `mat_look_at`, `mat_perspective`, `quat_slerp`, `plane_normalize`, `plane_from_point`, `vec_normalize`, `vec_transform`, `vec_transform_coord` (`src/d3dxmath.c`) | `pre_math` / `post_math`: their results lie on the caller's stack, which a full-state shadow neither compares nor rolls back (and out may be the input) | shadow of every call, every bit + replace |
| batch 90 | `ai_41c900`, `ai_41ef40`, `ai_425920`, `ai_426150`, `ai_4273a0` (`src/airare.c`) | `run_gen` / `post_gen` | no scenario reaches them: `--probe FILE` (line = `FRAME VA ARGS VA=DWORD ..`: at that frame's boundary pokes, retail's call, the port's on the same state, full-state compare, all undone) |
| batch 92 | `drops_draw` `0x40f850` (fix) | the hash line's `stream=` | **a drawing function changes no state: only the draw hash of a pure run against the replaced one verifies it** |
| batch 93 | `helper_3` `0x470750`, `helper_1` `0x470930`, `helper_0` `0x470b20`, `helper_2` `0x470db0`, `charge_voice` `0x471210`, `fish_put` `0x443960` (`src/helperfly.c`) | `run_gen` / `post_gen` | no scenario reaches them: `--probe` (`-` = no arguments) |
| batch 94 | `map_tick_9` `0x44ad80`, `foes_kept` `0x44ae80`, `map_tick_32` `0x44b150`, `map_tick_42` `0x44c000`, `map_tick_43` `0x44c750`, `keeper_tick` `0x44d540`, `lord_gone` `0x44d7d0`, `map_tick_47` `0x44d990`, `wraiths_kept` `0x451fc0`, `dungeon_choice` `0x476d60`, `dungeon_menu_reset` `0x476d70`, `list_menu_reset` `0x4308a0`, `keeper_stock` `0x479500` (`src/lastmaps.c`; the ticks `.jsite`) | `run_gen` / `post_gen` | `--probe`; callees that start threads, free textures or change the map stubbed on both sides |
| batch 95 | `ai_41faa0` `0x41faa0`, `drisby_struck` `0x41fa20`, `stone_taken` `0x4015f0`, `found_note` `0x429e10`, `found_is` `0x429e40`, `kind_38_float_hit` `0x446ba0` (`src/ailord.c`) | `run_gen` / `post_gen` | `--probe` |
| batch 96 | `line_thrown` `0x46f060`, `exchange_tick` `0x430900`, `dungeon_tick` `0x477180`, `leave_menu_start` `0x47de90`, `leave_menu_tick` `0x47dec0`, `scene_left` `0x459130`, `scene_5_tick` `0x45ab90`, `priest_assets` `0x45fdf0`, `result_assets` `0x45fbd0`, `scene_7_assets` `0x45fb00`, `tex_free4` `0x45faf0`, `title_assets_free` `0x45f940`, `priest_scene_tick` `0x430e20`, `dungeon_drawn` `0x477b50`, `never` `0x47b5d0` (`src/lastmenus.c`) | `run_gen` / `post_gen` | `--probe`; callees that read files, start threads, free textures or save stubbed on both sides (the stub hashes every argument) |
| batch 97 | `input_poll` `0x465850`, `key_file` `0x460000`, `font_name` `0x406230`, `font_gone` `0x405ee0`, `exe_folder` `0x4649e0`, `loader_shop` `0x458a10`, `loader_exchange` `0x458a60`, `loader_dungeon` `0x458ab0` (`.entry`), `loader_start_shop` `0x458b80`, `loader_start_exchange` `0x458bc0`, `loader_start_dungeon` `0x458c00` (`src/inputpoll.c`) | `run_gen` / `post_gen` | `--probe` with made-up devices (vtables and code in the probe line), a made-up file, a stand-in for `CreateThread`; `font_name` also shadow |
| batch 98 | `skin_blended` `0x403a80`, `skin_shader` `0x403bb0`, `skin_indexed` `0x403cf0`, `skin_software` `0x403e00`, `draw_indexed` `0x404e40`, `draw_software` `0x404fd0`, `reset_457c20` `0x457c20`, `game_window` `0x40b3a0`, `movie_free` `0x40b550`, `font_free` `0x406130` (`src/skinforms.c`) | `run_gen` / `post_gen` | `--probe` with made-up D3DX objects: every method call, in order, with its arguments, goes into a hash both sides must share |
| batch 99 | `text_drawn` `0x405fc0`, `movie_begin` `0x40b3b0`, `wma_begin` `0x40b6d0`, `about_box` `0x405650` (`.entry`), `glyph_files` `0x466670` (`src/hostbits.c`) | `run_gen` / `post_gen` | `--probe` with stand-ins for the system's calls, DirectShow's objects and the files: every argument, what pointers point at and every byte written go into the hash |
| batch 100 | `crt_malloc` `0x4c22ad`, `crt_free` `0x4c2140`, `crt_calloc` `0x4c453f`, `crt_realloc` `0x4c7dcc`, `crt_msize` `0x4c7eec`, `crt_new` `0x4c2132`, `crt_delete` `0x4c20ec`, `crt_nh_malloc` `0x4c22bf`, `crt_heap_alloc` `0x4c22eb`, `crt_heap_init` `0x4c5c1b`, `crt_sbh_*` `0x4c5c57` .. `0x4c64a0` (`src/crt_heap.c`) | `run_gen` / `post_gen` | `--probe` on the live heap's own blocks (from a dump) + replace: every block must lie where retail's lies |
| batch 101 | `crt_atol` `0x4c2860`, `crt_atoi` `0x4c28eb`, `crt_srand` `0x4c28f6`, `crt_qsort` `0x4c3577`, `crt_shortsort` `0x4c36cb`, `crt_swap` `0x4c3719`, `crt_strdup` `0x4c397a`, `crt_splitpath` `0x4c2ba4`, `crt_mbsnbcpy` `0x4c918e`, `crt_isalpha` `0x4c407f`, `crt_isdigit` `0x4c40ad`, `crt_isspace` `0x4c40d5`, `crt_isalnum` `0x4c40fd`, `crt_finite` `0x4c30db`, `crt_loctotime` `0x4c9218`, `crt_ismbblead` `0x4ceadb`, `crt_ismbbtype` `0x4ceaec`, `crt_strncnt` `0x4ce551`, `crt_initterm` `0x4c2dd3`, `crt_strlen` `0x4c8060`, `crt_strcpy` `0x4cad40`, `crt_strncpy` `0x4cbac0`, `crt_memset` `0x4cc530`, `crt_memcpy` `0x4c6c50`, `crt_memmove` `0x4ccfe0` (`src/crt_pure.c`) | `run_gen` / `post_gen` | `--probe`: made-up arguments, the characters' functions over the whole table; `qsort`'s comparator hashes the two places of every call, so the order of comparisons is compared too |
| batch 102 | `crt_atof` `0x4c2813`, `crt_abstract_cw` `0x4c3790`, `crt_hw_cw` `0x4c3822`, `crt_control87` `0x4c3745`, `crt_controlfp` `0x4c377a`, `crt_ceil` `0x4c38ab`, `crt_floor` `0x4c444d`, `crt_frnd` `0x4cad2c`, `crt_setdefaultprecision` `0x4c45bc`, `crt_ctrlfp` `0x4ca482`, `crt_forcdecpt` `0x4c4635`, `crt_cropzeros` `0x4c468f`, `crt_positive` `0x4c46dd`, `crt_cftoe` `0x4c4733`, `crt_cftof` `0x4c4837`, `crt_cftog` `0x4c4915`, `crt_cftoe_g` `0x4c49b0`, `crt_cftof_g` `0x4c49d7`, `crt_cfltcvt` `0x4c49fa`, `crt_shift` `0x4c4a4b`, `crt_cfltcvt_init` `0x4c20b4`, `crt_fltin` `0x4c7fc1`, `crt_zero_tail` `0x4cca57`, `crt_inc_man` `0x4ccaa0`, `crt_round_man` `0x4ccaf6`, `crt_copy_man` `0x4ccb82`, `crt_fill_zero_man` `0x4ccb9d`, `crt_is_zero_man` `0x4ccba9`, `crt_shr_man` `0x4ccbc4`, `crt_ld12cvt` `0x4ccc51`, `crt_ld12tod` `0x4ccdbd`, `crt_fptostr` `0x4cce43`, `crt_fltout` `0x4cceba`, `crt_dtold` `0x4ccf1e`, `crt_strgtold12` `0x4cdbbc`, `crt_addl` `0x4cf11d`, `crt_add12` `0x4cf13e`, `crt_shl12` `0x4cf19c`, `crt_shr12` `0x4cf1ca`, `crt_mtold12` `0x4cf1f7`, `crt_i10_output` `0x4cf2be`, `crt_ld12mul` `0x4cf861`, `crt_multtenpow12` `0x4cfa81` (`src/crt_num.c`) | `run_gen` / `post_gen` | `--probe`: made-up texts, doubles, 80-bit numbers (edges of every exponent limit) |
| batch 103 | `crt_output` `0x4c729d`, `crt_write_char` `0x4c79de`, `crt_write_multi_char` `0x4c7a13`, `crt_write_string` `0x4c7a44`, `crt_int_arg` `0x4c7a7c`, `crt_short_arg` `0x4c7a99`, `crt_int64_arg` `0x4c7a89`, `crt_aulldiv` `0x4cdac0`, `crt_aullrem` `0x4cdb30`, `crt_sprintf` `0x4c238f`, `crt_sscanf` `0x4c2975`, `crt_input` `0x4c8150`, `crt_hextodec` `0x4c8b75`, `crt_fgetc` `0x4c8bac`, `crt_un_inc` `0x4c8bc6`, `crt_whiteout` `0x4c8bdd`, `crt_ungetc` `0x4ce2bf` (`src/crt_fmt.c`) | `run_gen` / `post_gen` | `--probe` of the cores over a made-up `FILE`: **a shadowed caller's gates lead to retail**, so a probe of `sprintf` alone never runs the port's `crt_output` |
| batch 104 | `crt_fopen` `0x4c2341`, `crt_fsopen` `0x4c2321`, `crt_openfile` `0x4c6fa0`, `crt_getstream` `0x4c7110`, `crt_fclose` `0x4c216f`, `crt_fread` `0x4c21c5`, `crt_fwrite` `0x4c29a9`, `crt_ftell` `0x4c240b`, `crt_fseek` `0x4c2563`, `crt_fgets` `0x4c291e`, `crt_freebuf` `0x4c6849`, `crt_flush` `0x4c68af`, `crt_filbuf` `0x4c6981`, `crt_flsbuf` `0x4c7188`, `crt_getbuf` `0x4cd728`, `crt_sopen` `0x4cd76c`, `crt_close` `0x4c6796`, `crt_read` `0x4c6a5a`, `crt_write` `0x4c8c01`, `crt_lseek` `0x4c7c52`, `crt_isatty` `0x4cda25`, `crt_alloc_osfhnd` `0x4cd455`, `crt_set_osfhnd` `0x4cd4ea`, `crt_free_osfhnd` `0x4cd561`, `crt_get_osfhandle` `0x4cd5db`, `crt_dosmaperr` `0x4cd3ee`, `crt_time` `0x4c2ded` (`src/crt_stdio.c`) | `run_gen` / `post_gen` | `--probe` over a made-up system (a file, handles, a clock: C compiled to a flat blob, every argument hashed) behind retail's import slots |
| batch 105 | `crt_isctype` `0x4c80db`, `crt_setmbcp` `0x4c8dae`, `crt_system_cp` `0x4c8f47`, `crt_cp_lcid` `0x4c8f91`, `crt_set_sbcs` `0x4c8fc4`, `crt_set_sb_up_low` `0x4c8fed`, `crt_init_mbctable` `0x4c9172`, `crt_wincmdln` `0x4c945e`, `crt_setenvp` `0x4c94b6`, `crt_setargv` `0x4c956f`, `crt_parse_cmdline` `0x4c9608`, `crt_environment` `0x4c97bc`, `crt_ioinit` `0x4c7aa7`, `crt_initstdio` `0x4cd66f`, `crt_onexit` `0x4c2671`, `crt_atexit` `0x4c26de`, `crt_onexitinit` `0x4c26f0`, `crt_getenv` `0x4cfafd`, `crt_tzset_once` `0x4ce57c`, `crt_tzset` `0x4ce591`, `crt_isindst` `0x4ce7ef`, `crt_cvtdate` `0x4ce99b` (`src/crt_init.c`; `initstdio`, `onexitinit` `.entry`) | `run_gen` / `post_gen` | `--probe` over a made-up system (code pages, environment, start-up info); the roads into `__amsg_exit` are not probed (they never return) |

After one: `python3 tools/rhost/streams.py PURE_RUN PORT_RUN` (the drawing: every device call, retail against port; state hashes do not see it).
Before a corpus gate: `python3 tools/rhost/check_gates.py` (seconds: every `G_SITES` offset against `spdelta`; a site the port calls and the table lacks).
`corpus -j N` runs N at once (default up to 6); `tools/job stop ID` ends one with its wine runs.

Evidence per row: `docs/PROGRESS.md` (2026-12-08 entries).

## Standalone (0.10 skeleton, 2026-12-08; `rh_sa.c`, forked from DioramaEngine / OpenSummoners)

- **`--standalone`**: `retail_map(…, data_only)` copies the PE headers + `.rdata` `.data` `.data1` `.rsrc`; `.text` is INT3
  but for a 5-byte `jmp` at the entry of every replace hook of the spec. Any other code byte reached = `STANDALONE-HIT va=
  ret= caller= frame=` + FATAL. Sealed before the first instruction (image RW, `.text` RX, DEP asked) and audited:
  `<run>\standalone_audit.txt` (ranges copied / CODE-not-copied, thunks, INT3 vs other bytes, no 16-byte window of retail
  code present, exec outside the code range, verdict). The engine redirects rhost owns (clock / tick / pad poll call sites)
  have no call sites there, and the CPUID pin patches nothing (no retail `cpuid`). 2026-12-08: audit OK, first hit = the
  CRT entry `0x4c2ec9` (`start`, caller port: rhost's entry call) at f0.
- **`--standalone-lib`** (2026-12-22): the same, but of the static libraries (`RT_LIB_LO` `0x47f000` .. the end of `.text`) the functions of `still_retail.tsv` are kept as retail's, but for those with a
  port row by now. Everything else is INT3: the game's code, the bodies of ported library functions (their entries jump to the port), and every library function no run is known to reach. A hit names
  the function, the caller and the frame. `corpus --check --hybrid "--extra=--standalone-lib"` = `pb gate`; how much is left: `tools/port/check_all_ported.py`. What lies between functions
  (tables of jumps) stays until the end. An empty list = `--standalone`.
- **`rhost.py standalone-survey [SCEN..|--only RE]`** (`--standalone-survey --funcs F`): a hybrid run (`HYBRID_HOOKS`
  replaced + their entry thunks) where every other IDA entry (`funcs.txt`, from `functions_ida.tsv`) traps; a hit is counted
  (first frame, caller kind, return addresses), the byte put back for one single-stepped instruction, re-armed up to
  `--survey-cap` (1000). Caller kinds: `gate` (a port gate), `port` (host / port code calling a VA: rhost's tick call into
  the pacer, the CRT entry, the loader thread entry), `retail`, `stub`, `sys`. Kept per scenario in
  `$CHF_EPHE/standalone/runs/<scen>/survey.txt`, aggregated → `$CHF_EPHE/standalone/worklist.tsv` (va, name, size, FLIRT lib,
  cited by `src/`, kinds, entries, scenarios, first, a retail / a port return address), ranked frontier (port / gate
  callers) first, then scenarios, then bytes; `--aggregate-only` re-ranks. The traps' exception frames land below ESP on
  retail's stack: diagnostic, not parity (title-newgame still ended = pure).

- **Before a corpus gate** (seconds each): `check_gates.py` (gate offsets; plain gates to callees that return in st0) and `check_eax.py` (`.noeax` rows whose
  EAX a retail caller reads: the shadow does not compare it there, a replaced run hands back garbage).
- **A function with no room for a jump** (`"hybrid": false` in its registry; another one starts within 5 bytes): `rh_sa.c` `SMALL` puts a few bytes of our own there (`0x483c8e`, `0x49a85c`); the audit lists them.
- **`pre_font` / `post_font`**: rows that can reach `0x405fc0` (the other text mode, D3DX's font over GDI). A call in which retail made a font is never run twice:
  GDI objects are not rolled back, the end state splits. Covered by the replaced runs of `intro-event-font1` / `-font2`.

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
replay / record / flatten; title / scene / prologue anchors), `rh_hooks.c` (port hooks: trampoline, gates, rows), `rh_sa.c` (standalone + survey),
`rh_dinput.c`, `rh_shot.c` (back-buffer PNGs), `rh_dev.c` + `rh_dev_ref.h` + `gen_dev*.py`
(`--headless` fake D3D8 / DirectMusic / DirectShow / DInput; reference adapter = the Windows box,
probed by openrecet; a Chantelise re-probe 2026-12-05 gave the same caps, only the volatile mode list /
refresh / texture memory moved, so the table stays fixed), `rh_snap.c` (savestates), `rh_live.c` (`--live` command server), `rh_d3dprobe.c`,
`rh_play.c` (stub), `rhs.py` (dump reader), `win/` (queue runner), `chante.ini` (canonical settings).

Windows: `C:\chf-rhost\{bin\<sha12>,game,runs,queue}`, task `chf-rhost-runner` (interactive session:
sshd is session 0, no D3D), Defender exclusion on `C:\chf-rhost`. Disk guard refuses < 30 GB free.
Wine: prefix `$CHF_EPHE/wineprefix` (headless: `wineprefix-headless`), runs in `$CHF_EPHE/rhost-wine/runs/`.

## Not yet (FRONT)

Free-play capture (`rh_play.c`), hookbisect / undef record + feed / chain leaves, `corpus --standalone` + the gate record +
`prove_no_retail_code.py` (once the standalone runs a frame), dead-stack scrub at gate sites (`rh_scrub.c`, on the first
divergence attributed to uninitialized stack), user-environment scenarios.
