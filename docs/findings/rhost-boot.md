# rhost boot — Chantelise's main loop, input and host dependencies (2026-12-05)

What `tools/rhost` binds to, read from `$CHF_EPHE/decompiled-ida/steam/` and verified by running
retail inside rhost (`rhost.py det boot`, Windows + wine). Recettear twins cited as leads.

## Main loop

- `WinMain` `FUN_004662a0`: `timeBeginPeriod`, `srand(time())` via `0x45d530`, ini path
  `"%s%s/chante.ini"` from the exe's own path (`GetModuleFileNameA` → `_splitpath`), window + device
  `0x464a40` / `0x464c90`, then a `PeekMessageA` loop: while no message, tick gate `0x9e6f680` ≠ 0 ⇒
  pacer `FUN_004661a0`, else `WaitMessage`. WndProc sets the gate to `HIWORD(wParam) == 0` on
  WM_ACTIVATE.
- Pacer `FUN_004661a0` (recet: the pacer is `0x47be92` + its input poll; Chantelise splits them):
  mode `dword_9B27620 = dword_9B27624` (ini `fps`), clock `FUN_00465f30` (QPC ms, `timeGetTime`
  fallback). Accumulator `0x9e6e000 = rem + 3·now − 3·last` against the period table
  `dword_52BDF0[mode]` = {50, 100, 150} (60 / 30 / 20 fps in thirds of a ms). Not due ⇒ `Sleep` and
  return. Due ⇒ `FUN_00466030` (one logic step) `mode + 1` times, then `FUN_00466040` (render if the
  device exists: `FUN_0045a180`), then a load meter (`0x466070`: 3·(after − before) capped at 400,
  printed by `0x4660a0` / `0x466120` when `dispfps`).
- Logic step `FUN_00466030` = pad poll `FUN_00465850` + `FUN_00459170` (scene dispatcher, jump table
  on `dword_9B27284`) + `FUN_0047b790` (bgm / title-side logic).
- Under rhost's virtual clock (+17 ms per tick): 3·17 = 51 ≥ 50 ⇒ exactly one step per tick at
  fps=0 (`shadow:step` counted 120 calls in 120 ticks).

## Input

`FUN_00465850` clears and rebuilds `word_9E6D7F8` (slot 0) and `word_9E6D802` (slot 1, +0xa): 4 pad
configs × 22 buttons of 11 shorts at `0x9b27632..0x9b2768a` (from `chante.ini [option] padNM`)
OR-ed into 11 mask bits (low byte 0x01..0x80, high byte 0x01..0x04); keyboard through DIK codes
`byte_52BDC7[]`. Side effect: Enter (DIK 28) also sets `dword_9E6F6DC = 28` — a replay that writes
only the mask does not reproduce it (to check who reads `0x9e6f6dc` before the first recorded trace).

## Host dependencies retail reads (pinned in `tools/rhost/rh_pin.c`)

- **CPUID**: 10 sites, all in the static D3DX8 CPU probe (`0x494637` MMX, `0x4946f5` 3DNow!,
  `0x49472d` SSE/SSE2 + vendor "GenuineIntel", `0x4a49b0` "AuthenticAMD" + extended leaves).
  D3DX8 picks MMX / 3DNow! / SSE code paths from them. The SSE paths use `rcpps` / `rsqrtps`, whose
  low bits are vendor-specific (openrecet: its goldens split AMD vs Intel there). **Decision
  (2026-12-05):** the reference CPU is an MMX-only GenuineIntel part (family 6 model 3, no SSE / SSE2
  / 3DNow!, no extended leaves), so D3DX8 takes its x87 / MMX paths, which give the same bits on
  every host. Measured: 2 CPUID executions to the title. Owner confirmed 2026-12-05 (SSE profile possible later).
- **IsProcessorFeaturePresent** (D3DX8 wrapper `0x4947d2` on NT, CRT `_ms_p5_mp_test_fdiv`):
  consistent with the reference (MMX only).
- **GetVersion** (CRT `_osver` / `_winver` at `0x9e9fec0..c8`), **GetVersionExA** (D3DX8), **LCID**
  (CRT `0x9ea0110`), **registry** (`HKLM\Software\Microsoft\Direct3D`: `DisableMMX`,
  `LoadDebugRuntime`, a D3DX value), **GetSystemMetrics** (window frame sizes), **GetProcAddress**
  (`DebugSetMute` from d3d8.dll, `DirectXFileCreate`, the CRT's `IsProcessorFeaturePresent`).
- **Desktop display mode**: `IDirect3D8::GetAdapterDisplayMode` → `0x9e6f670` (its format is the
  windowed back buffer's).
- **Absolute paths**: the ini path (`FileName`) and the CRT's `_pgmptr` hold the game dir; wine runs use
  the Windows layout `C:\chf-rhost\game` (a link) so they hash equal.
- **Command line pointer**: the CRT keeps `GetCommandLineA`'s pointer at `0x9ea1600` (`_acmdln`): rhost's buffer
  must sit at a fixed VA (`0x5a010000`), else any rhost rebuild that shifts its `.bss` splits `state_sem` at f0
  (measured 2026-12-06: one dword, +0x20 for a 28-byte struct change).
- **Previous exception filter**: the CRT stores `SetUnhandledExceptionFilter`'s answer (mingw's handler in rhost's image)
  at `0x9ea0220` (`lpfn`, `sub_4CEBEC`; chained by `__CxxUnhandledExceptionFilter`): retail gets a trampoline at
  `0x5a000ff8` (thunk page) → the real filter. Found 2026-12-06: corpus blessed with one build split at f0 under the next
  (one dword, 0x21f7e0 vs 0x21eaa0); after it a 70 KB `.bss` + code shift keeps f1 `state_sem`.
- **Device pointers retail keeps** (2026-12-06, `leg-01-plains`): texture records `{IDirect3DTexture8*, w, h, mode}`
  (16 B; ctor `sub_45C120`; `r_read_asset_45E2E0` → D3DX `sub_49459B` writes +0) in `0x9dc1038[30]`, `0x9dc3e30[30]`
  (event pictures, 1024×512), `0x9dc5e20[20]`, and every record the loaders are handed (43 globals `0x9dc5e10..0x9e56d60`;
  arrays chr `0x9e0d1b8..0x9e0d528`, fish models `0x9e56d70[48]`, end screens `0x9e56938[11]`, kasi `0x9e0f048[13]`,
  staff `0x9e56a28[6]`): +0 differs real vs headless and run to run on Windows real (town, pause menu) → masked in the
  global `volatile.txt` (908 slots). After it: Windows real `det leg-01-plains -n 3` to f18100 = one `state_sem`.
- **Device pointers by TYPE** (2026-12-06, `leg-02-town-terran1`, Terran 1-1/1-2): heap objects can't be listed by address
  (per-scenario allocation) → `rh_state.c typed_vol` (+ `rhs.py TYPED`): a dword equal to a retail vtable starts an object
  whose COM-pointer fields are masked. D3DX8 mesh (vtable `0x4d6320`, ctor `0x48a95e`, dtor `0x4839cd` releases dwords
  8 / 9 / 10 / 15 = +0x20 / +0x24 / +0x28 / +0x3c): 256 slots in leg 2. Static: map mesh COM array `0x9e4f1b8[100]`
  (released at map unload `0x461640`) → global `volatile.txt`. Left in the scenario's list (41): 8-byte heap chunks
  `{ptr, 0x200002a4}` in `0x5000xxxx` (second word = the allocator's bin table: stale data in freed chunks? not RE'd) and
  arena `0x201597b8`. After it: Windows real `det -n 3` one sem `aa678fdd3c5055ba` = headless (`headless-check` PASS).
- **Device pointers by WALK: xfile model texture arrays** (2026-12-06; the "8-byte heap chunks" above, 38 more in leg 3b).
  The arena at `0x20000000` is MSVC6's **V6 small-block heap** (region header = self-linked list-head pairs `{p-4, p-4}`;
  block header = size | 1 in use; `0x200002a4`.. were stale `pEntryPrev` links, not data). `--watch-write` on three slots
  (leg 3b, town load f75044): last writer D3DX `0x494509` ← `0x4945d4` ← `sub_45E4B0(IDirect3DTexture8 **out, file)` ←
  `FUN_00402ED0` = xfile **mesh container** loader (new 0x54, ctor `sub_4016C0`; `D3DXLoadMeshFromXof` `sub_4929B6`: mesh
  +0x20, material count +0x10, materials +0x04 (68 B each), **texture array +0x08 = new(4 · count)**; list next +0x18,
  `sub_402270`). Container lists hang off **frames** (new 0x140, ctor `sub_401820`: +0 container list, +0x130 sibling,
  +0x134 first child, `sub_402230`; +0x128 / +0x12c other links), frames off the **root object** (new 0x1AC, ctor
  `sub_402750`: +0 name, +4 / +8 frames; `FUN_00402820`), the root off the **model record** +0x204 (records stride 0x2f0:
  `0x9e0de98 + 0x2f0·k`, `0x9e55a48`.., `0x9e56028`; = the "stride 0x2f0 D3D records" open question, settled). 1–2
  materials → a 16-byte SBH block = the `{ptr, ptr}` / `{ptr, stale link}` pattern. → `rh_state.c model_tex_slots`:
  roots = `.data/.bss` dwords pointing at an SBH block with header 0x1c1 whose +4 / +8 is a 0x151 frame; DFS frames,
  containers (header 0x61), mask `+0x08[0 .. +0x10)`; dumps append these slots to their volatile list. leg 3b end: 10 roots,
  41 slots, every value 0 or a device pointer. All 0x5000xxxx lines left the scenario lists (legs 1–3b; leg 1's were mesh
  fields the vtable rule already covered, its `0x9e4f204..23c` lie inside `0x9e4f1b8[100]`); `headless-check` PASS ×4.
  **Then the last 3** (`0x200955e8`, `0x201597b8`, `0x2003463c`): **freed D3DX8 blit-codec blocks** (ctor `sub_49FBD5`,
  vtable `0x4d7e6c` overwritten = freed): +0x18 = source bits pointer (driver memory on real devices: run to run on
  Windows real, the leg-2 corpus split at f4800), +0x2c = dither table (real `0x534238` vs headless `0x5342b8`: rh_dev
  steers D3DX down another filter path — a behaviour lead, in freed memory). Freed memory can't be walked, and retail
  must not read it → **`state_sem` leaves out the payloads of freed heap blocks** (`rh_heap_free_payloads`: SMALL blocks
  with `MAGIC_FREE`, dword 0 = free-list link kept; LARGE free spans); dumps carry them (`FREE` section, `rhs.py` row kind
  `freed`). Retail memory untouched. After it: **every scenario `volatile.txt` is empty** (legs 1–3b), headless-check
  PASS ×4, Windows real `det leg-02 --frames 4800 -n 3` one sem.
- **Not pinned on real devices**: device caps (`GetDeviceCaps` → behaviour flags 0x44 / 0x80 / 0x20
  tried in order; the D3DCAPS8 copies at `0x9e0dfb4..`, stride 0x2f0, are the only cross-host
  difference left at the title). `--headless` gives them a reference (0.7).

## Globals

`hWndParent 0x9e6f65c`, IDirect3D8 `0x9e6f698`, device `0x9e6f69c`, present params `0x9e6dc48`,
CRT holdrand `0x536f60` (rand `0x4c2900`, thunk `0x45d540`), scene dword `0x9b27284` (lead).

## Measured

- In-game x87 control word **0x027F** on Windows and wine (= Recettear's): D3D8's CreateDevice without
  FPU_PRESERVE.
- Boot to the title menu by frame 300 under rhost; no `rand()` draw through frame 1500 (holdrand stays
  at the seed). The opening movie plays only after 3960 ticks of title idle (`title-flow.md`).
