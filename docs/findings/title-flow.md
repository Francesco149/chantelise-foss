# Title → New Game: what was seen, the trace's anchors, headless ≡ real (2026-12-05, cut 2026-12-22)

The scenes (`0x9b27284`): [../engine/README.md](../engine/README.md#scenes). The title menu, its pages and variables: [../engine/ui.md](../engine/ui.md#the-title-scene-0). Confirmed in rhost with `tests/scenarios/title-newgame`:

- Fresh install: rows `[0, 1, 2, 5]` of the id table `0x9e9f1d8[]` = Start Game / Delete Saved Game / Options / Quit Game.
- A new game sets scene 1 at the start countdown's end, then 1 → 10 on the next tick (f85 → f86); the prologue sets 1 again at its end. The first `rand()` draw is on that 0 → 1 → 10 step (holdrand leaves the seed at f86).
- **Opening movie:** `chan_op.wmv` plays after 3960 ticks (~66 s) of title idle, never on boot.
- Recettear names on these functions are crosswalk leads only.

## Prologue (`FUN_004678c0`, scene 10)

[../engine/events.md](../engine/events.md#the-text-crawl). For scenarios: counter `0x9e6f6e8`, +10 a tick while 0x20 is held, +40 while 0x40 (held mask, not an edge): 233 ticks instead of 8360; at natural speed: `opening-crawl`.
The second scenario's crawl (`0x9b2741c` = 2, 5760 ticks, then map kind 42) is not reached: the box that offers it ([../engine/ui.md](../engine/ui.md#the-title-scene-0)) never opens.

## Input edges (`FUN_00459170` head)

[../engine/system.md](../engine/system.md#input). Game code tests the dword `0x9e6d7fc` = edge (low word) | autorepeat (high word): `0x10` confirm, `0x20` cancel, `0x100` pause, `0x40000` / `0x80000` up / down, `0x10000` /
`0x20000` right / left. Held bits `0x1` right, `0x2` left: `rd` on the title's Options page, held `0x2` lowers MUSIC 9 → 7, `0x1` raises it to 8. Same bits as Recettear.

## Anchors (`tools/rhost/rh_trace.c`)

`BOOT`, `SCENE<n>` (every scene change), `GAME_START` (0 → ≠0), `TITLE_RETURN`, `PROLOGUE_START` /
`PROLOGUE_END`, `TITLE_MENU_READY` (scene 0, submode 0, fade 0, no confirm delay / box / countdown),
`TITLE_SLOTS_READY` (submode 1, fade 10). In `title-newgame`: BOOT / TITLE_MENU_READY @1,
TITLE_SLOTS_READY @30, GAME_START @85, PROLOGUE_START @86, PROLOGUE_END @319.

## Real devices vs `--headless` (rhost, same day)

- `title-newgame` (1719 frames, field + first dialogue): `det` PASS on Windows real, wine real, and
  `--headless` on both; headless `state_sem` equal across hosts **and equal to Windows real devices**
  (`headless-check` PASS) after two fake-device fixes measured on this scenario: vertex shader handles are
  `(index << 1) | 1` = 3, 5, 7… on Windows d3d8 (the fake said 0x10003…; wine says 0xf0000000 + n), and
  a D3DPOOL_DEFAULT render target's `GetDesc` reports `Size` 0 (the fake said 0x300000).
- Wine real devices differ from Windows real only in what wined3d answers (caps, shader handles): the
  reference stays the Windows box.
- wined3d maps its objects inside rhost's DEV quarter `0x40000000..0x50000000` when not headless; that
  range is ours only under `--headless` (`rh_is_det_addr`), else real-device pointers there read as
  deterministic and `det` failed on them.
- Windows: the real `IDirect3D8::CreateDevice` faults (eip 0, E_FAIL in ebx) before tick 1, so far always
  in r0 of the first batch after staging a new binary (4 times). `rhost.py` reruns such a run (logged
  `[infra: …]`); `rh_pin.c` also serializes CreateDevice across rhost processes (did not prevent it).
