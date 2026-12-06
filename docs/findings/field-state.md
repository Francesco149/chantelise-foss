# Field state: player, save slot, overlays, the meadow tutorial (2026-12-06)

`rd` run `fld` (from `intro-event` @1973, wine headless), the decompile, `rd look` frames. Names in
`tools/drive/vars.json`. Confirmed = seen in retail state; code = read from the decompile only (lead).

## Player (field tick `0x440890`)

- Position: floats `0x9c48d90` x / `0x9c48d94` height / `0x9c48d98` z. `0x440890` writes them to the debug
  MCI channel as `X:%f` `Y:%f` `Z:%f` every tick (no-op in retail). Confirmed: held direction moves
  ~0.3 per tick, **camera-relative**; default camera on the meadow: L = +x, R = −x, U = +z, D = −z. Jump:
  height −3.02 (ground) → ~+0.8 → ground in ~24 ticks.
- Current HP: float `0x9c48f44` (code: `FUN_0046e5b0` max-HP item adds 18/20/25.. to max HP and to the
  current HP when it is > 0; `FUN_0046f950` tests `hp − dmg`; `FUN_004079f0` draws the bar from `hp·2`
  vs `maxhp·2`, capped at 200 px, when `0x9b272a8 ≥ 2`). Live: 30 = max HP. A drop not observed yet
  (the tutorial slimes died before hitting).
- Field-tick head: countdowns `0x9b273f8` / `0x9b273fc` / `0x9b27404` / `0x9b27420` each run one
  sub-screen (`0x446e40` / `0x4556b0` / `0x446ff0` / `0x41bb80`) while > 0 instead of the field.
  `0x9b273ec` counts 1 → 118 (confirm skips it to 120): a scripted intro on `map`. Leads.

## Save slot struct (`0x9c3c368 + 17068·slot`, slot `0x9b272ac`)

| off | VA (slot 0) | new game | what |
|---|---|---|---|
| +0x4 | `0x9c3c36c` | 0x341843a9 | unknown (seed / id?) |
| +0x8 | `0x9c3c370` | ticks | play time, +1 per field tick (confirmed) |
| +0xc | `0x9c3c374` | 30 | max HP (code: `FUN_0046e5b0` adds, cap 999; `FUN_00477800` upgrade grid spends it: `MAXHP%3d` prompt, cost table `0x52d4bc`, bought flags at +16872) |
| +0x10..+0x1c | | 24, 13, 5, 10 | Attack / Defense / Magic / M-Defense: the pause screen shows these values (leg01; offset↔stat order by the manual, not poked) |
| +0x20 | `0x9c3c388` | 500 | money (pix): pause screen 570 after 70 picked up on The Plains (leg01) |
| +0x24 | | 0x00020002 | unknown |

Map id `0x9b272dc` (`title-flow.md`): 1 on the new-game meadow. Per-map record `0x9c5b01c[1742·map]`
(6968 B, code).

## Pause menu (leg01)

Scene **9** (not a scene-1 overlay): `P` on the field. Items: Return to Game / Equipment / Items / Spell List /
Options / Save / Return to Title, stats above them. Save → "Game Saved" (f18028 in `leg-01-plains`), back to the
field f18039.

## Actors, stones (leg01; names in `tools/drive/vars.json`)

(rd: pool `actor` + fields `a_type a_x a_z`: `count / nearest / at(actor, ..)`, DRIVER.md.) Actor array `0x57fd30`, stride 2848, 128 slots (`FUN_0042d050`): +0x424 live, +0x420 type (11 green slime, 12 purple
slime, 60 Aira's event actor), +0x410 / +0x418 x / z. Field objects `0x9cd2808` (stride 128, +0x28 kind, count
`0x57fd08`): magic stones. Held stones `0x9c48dc4[6]` (-1 empty; newest at [0]); a cast loads them into `0x9c48ddc` /
`0x9c48de0` one per ~20–35 ticks of held `C`. Stone kinds **0 green (wind), 1 yellow (earth), 2 red (fire), 3 blue (water)**
([RD leg03]: held array vs the HUD gem bar, newest left, f30734 / f27166). Pickup = stand on it + `A`. Other field-object
kinds [RD leg03]: 6 = coin (10 pix, walk over), 87 = heal (`A`: hp 21 → 30 = max, kind → −1, f36642). Cast [RD leg03]: lock on
`X`, hold `C`: stone 1 loads ~5 ticks in, stone 2 ~+40 (`C*12` = 1 stone, `C*50` = 2). Props `0x9ce398c` (stride 668): +0 state,
+56/+60/+64 position; Ruined Main Gate gate = prop `s32(0x9dbe63c)` (53), 0 → 1 the tick `clear` sets (f36415).
Actor +0x424 state 0 / 1 live / 2 dying-downed; +2700 downed flag, +2720 state counter: `FUN_0042a210` (damage) on a sword
(a4 == 0) killing blow to types 3 / 38 sets +2700 = 1, hp = max, +0x424 = 2; `FUN_0042b6c0` rises at counter 60, live at 100; magic
(`FUN_00438480`, a4 = 1, 2 with an elemental crystal) kills for good [RD leg03b: magic kills measured, sword-down code-read].
Lock-on target slot `0x9c48ee0` (−1 none; `X` tap cycles) [RD leg03b]. Boss: slot `0x9dbe618`, stage counter `0x9b27398`
(Golem spawns at 970), defeat = actor[slot] +0x424 1 → 2 [RD leg03b].
Camera position `0x9b27580` (x, y, z), look-at `0x9b27598`: held U moves toward the look-at point.

## Scene-1 overlays (dispatcher `FUN_00459170`, scene 1)

Checked in this order; the first nonzero one runs (with `0x440690`, the field drawn behind) instead of
the field tick; its handler returning 1 clears the flag:

| flag | handler | on close | lead |
|---|---|---|---|
| `0x9b27290` | `0x479b50` (2.9 KB, commits the save `0x464950`) | `0x45fef0` | shop / save menu (FRONT note: shop) |
| `0x9b27294` | `0x430900` (commits the save) | `0x45ffe0` | a small menu |
| `0x9b27298` | `0x430e20` → `0x477800` | `0x45fef0` | max-HP upgrade grid (`MAXHP%3d`) |
| `0x9b2729c` | `0x477180` | `0x45fbc0` | unknown |
| `0x9b2728c` | `0x45ada0` (debug text `TIME :%3d`, `SCRIPT:%d`, `H :%f`, `W :%f`) | `0x45fff0`, then by `0x9dc0ffc` | lead: map transition / event |

None was entered in run `fld`; legs name them when they open one.

## Buttons (confirmed in the tutorial, Chante's speech bubbles)

| bit | pad | keyboard | field action |
|---|---|---|---|
| 0x10 | Button 1 | Z | attack; also advances a bubble / dialogue |
| 0x20 | Button 2 | X | jump (the bubble asks for it; held-mask test confirmed: height rises) |
| 0x40 | Button 3 | C | magic (manual; not driven yet) |
| 0x80 | Button 4 | V | camera: tap = lock onto an enemy, tap again = next enemy, hold = camera behind the player |

Move + attack + jump together = dash (bubble text, then `Fwoooosh!`). The bubble waits for the
action it teaches: an `A` tap does not pass the jump / camera prompts.

## Meadow tutorial sequence (new game, after `intro-event`)

Bubbles in order (paraphrased): a jump prompt (Button 2 / X) → lock-on prompt (Button 4 / V) →
"try moving around" → switch target (tap V again) → hold V = camera behind → right-stick camera note →
dash (move + attack + jump) → "enough talk" → slime fight (several green slimes; damage numbers, no HP
HUD drawn: `0x9b272a8` = 0). Frames in run `fld`: jump prompt ~f2500, lock-on f2926, dash f4842,
fight f5940.
