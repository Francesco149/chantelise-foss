# Field state: what was measured with the driver (2026-12-06, cut 2026-12-22)

`rd` run `fld` (from `intro-event` @1973, wine headless), the legs, `rd look` frames. Names in `tools/drive/vars.json`. The state itself is now in the engine documents:

| was here | now |
|---|---|
| her position `0x9c48d90`, HP `0x9c48f44`, movement | [../engine/heroine.md](../engine/heroine.md) |
| the save slot `0x9c3c368` + 17068 · slot | [../formats/save-dat.md](../formats/save-dat.md#a-slot) |
| the field tick, its hold counters, the menus and events over the field | [../engine/README.md](../engine/README.md#scenes) |
| buttons | [../engine/system.md](../engine/system.md#input) |
| the pause menu | [../engine/ui.md](../engine/ui.md#the-pause-menu-scene-9) |

Measured: a held direction moves ~0.3 a tick, **relative to the camera** (default camera on the meadow: L = +x, R = −x, U = +z, D = −z); jump: height −3.02 (ground) → ~+0.8 → ground. Stats on the pause screen of a new game
24, 13, 5, 10; money 500, 570 after 70 picked up on The Plains (leg 1). Save → "Game Saved" (f18028 in `leg-01-plains`), back in the field f18039.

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

## Meadow tutorial sequence (new game, after `intro-event`)

Bubbles in order (paraphrased): a jump prompt (Button 2 / X) → lock-on prompt (Button 4 / V) →
"try moving around" → switch target (tap V again) → hold V = camera behind → right-stick camera note →
dash (move + attack + jump) → "enough talk" → slime fight (several green slimes; damage numbers, no HP
HUD drawn: `0x9b272a8` = 0). Frames in run `fld`: jump prompt ~f2500, lock-on f2926, dash f4842,
fight f5940.
