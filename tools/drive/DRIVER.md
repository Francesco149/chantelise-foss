# Driver card: a verified retail Chantelise trace with `rd`

For a coding agent with a shell. You turn a task (ordered state predicates, or "reach / exercise X")
into an input movie that a fresh retail process replays to the same state. Local and free; your turns
are the cost: one `play`, `tap` or `search` per sub-goal, not one per button.

`rd` = `./rd` at the repo root. Retail runs headless (no window): state is numbers and screen text;
a picture costs a real-device replay (the Windows runner when it answers: ~25 s for 18k frames; wine fallback: minutes),
ask for one when it answers something.
Driving on the Windows box (`RD_HOST=win`, whole session or one command) is allowed whenever it helps (owner
2026-12-06): faster real-device replays there; same disk guard and `C:\chf-*` rules.

## Call budget (mandatory)

No tool call blocks > ~4 min, no idle wait > ~4 min (prompt cache ~5 min). An `rd` command that may
run long (`verify` of a long movie, `look`, `search -j`, `scan` from boot): `tools/job run -- ./rd …`,
then `tools/job wait ID` (110 s cap; exit 75 = still running: call wait again). Never `sleep`,
`run_in_background`, `tail -F`, re-run a pending command, or end the turn to wait. Give a `search` a
`--time-limit` well under the budget (default 60 s + 6 s refine).

## The loop

1. **Read the task and what it points to** (`docs/findings/`, `docs/game/`, IDA names). Say in state
   terms what each step means before touching the controls.
2. **Create your run:** `rd new <run> --from <start>`. Never write into another run; `--force` replaces yours.
3. **Per sub-goal: act, then read state.** `rd play` / `rd tap` with `--until EXPR` stops on the tick
   the predicate turns true. For timing / positioning: `rd search … --apply` instead of steering.
4. **Something did not happen: find out why before repeating it.** `rd status`, `rd text`, `rd eval`,
   `rd look`, `rd ram R mark` → act → `rd ram R diff`. Never run the same failing thing twice.
5. **Checkpoint before anything you might redo:** `rd ck R save NAME`; `load NAME` restores in ms.
   **A load is a step back in time: the movie is cut there, later checkpoints dropped.** `rd undo`
   reverts the last state-changing command (a `ck load` / `rewind` too), 8 deep. To only READ an earlier
   state: `rd eval R EXPR --at NAME | --at-frame F`, `rd scan R --from F --to T --watch ..`, `rd text R --at-frame F`.
6. **Finish:** `rd check R TASK.md` → PASS (if there is a task), `rd verify R` → MATCH, and you have
   LOOKED at a picture of the moment the trace is about. Report: run name, frames, each step's frame,
   names you defined, game facts learned (state-backed vs read from code = lead), what the tool lacked.

One command at a time per run (a run is locked while a command works).

## Commands

```
rd new R --from fresh | SCENARIO[@F] | RUN[:CK|@F] | save:PATH  [--force] [--ini sec.key=v,..]
rd play R "SPEC" [--until EXPR] [--avoid EXPR] [--watch EXPR,EXPR] [--every N] [--rows N] [--changes]
rd tap R "A" [--n 40] [--gap 8] [--until EXPR] [--text]     # (A .*gap) x n; --text = transcript (+ full-screen pictures)
rd walk R X Z [X Z ..] [--tol 1] [--max 1800] [--stall 0.5] [--until E] [--avoid E] [--add MASK] [--no-nav]   # steer, waypoints
                 # a stall, or a straight line the learned map says is not walkable → `rd nav` to the waypoint
                 # walk / nav / floor coordinates may start with "-" anywhere (`rd walk R -51.3 3 --tol 2`, "-(x)", "−5"): no `--` needed
rd nav R X Z [--tol 1.5] [--avoid E] [--time-limit 60] [--hp-cost 30] [--jump]   # route around walls (A* on savestates)
rd nav R X Z --y Y [--ytol 1] [--grounded] [--jump]   # also arrive at height Y (ledge / upper floor), standing (vy == 0)
rd nav R X Z --plan-only [--png P [--scale 4]]   # the mesh route only (waypoints, levels, drops / jumps; PNG over the heightmap)
rd nav R X Z ... --no-mesh  # plain savestate search (the pre-mesh behaviour); --plan-time S caps the planner
rd nav R X Z --leave       # a map change = arrival (goal past an exit edge); best-effort "nearest node" is always a standing one
rd nav R X Z --leave-to EXPR   # only a map / scene change where EXPR holds arrives (scene == 8 = world map, map == 23), other changes pruned
                 # [RD leg10 fix] map 23 far end → world map: 1004 ticks, hp 4 → 52 (plain --leave went forward to map 24)
rd nav R --show [X Z]      rd nav R --learn RUN|SCENARIO [--lo F --hi F]          # the learned map (ASCII) / learn from play
rd chase R [COND] [--within 2.5] [--every 10] [--max 1200] [--stall 1 --stall-ticks 120] [--add MASK] [--until E] [--avoid E] [--no-nav] [--time S]
                 # to the nearest live actor. Per slot first a mesh plan to the target's LEVEL (highest standable floor ≤ its y + 1.5
                 # within 2 cells; --max-drop D caps the planner's drops): no route → "unreachable slot I" at once (exit 3: lock on +
                 # magic); a route that is not one straight walk (levels, drops, jumps) → followed like `rd nav` (plan follower);
                 # else the straight steer. No mesh / planner out of time: learned map / stall → one `rd nav` per slot;
                 # still no progress → "stalled on slot I" (unreachable), exit 3
                 # [RD 2026-12-08] map 27 entry → type 76 slot 34 (x 25 column, y −16): old max ticks at (0, −100) on the wrong level;
                 # now 14 waypoints (1 drop, 1 jump) to y −17.4 in 1,183 t / 6 s; with --max-drop 6: unreachable in 4 s, 0 ticks
                 # --pool obj: to the nearest field object instead (`rd chase R "o_kind <= 3" --pool obj`); presses `A .*8` on
                 # arrival and reports the count before / after (stones need A; --no-pick skips it); steps onto the object first
                 # (≤ 20 ticks: stones on stair steps missed A at 2.5); --time S = wall cap (nav fallbacks shrink to fit)
                 # --look 30 (walk + chase) [RD leg14]: the end state (or the stop on --avoid) must survive 30 neutral ticks with
                 # --avoid false, else it backs off to the latest safe point on the way (`look-ahead: … backed off to fN`; chase exit 4);
                 # no --avoid: only a ⚠ when standing still there gets hit. 30 = thunderball (45-tick flight) / breath (37) / head swing
                 # (state-4 tick 50) in their last 30 ticks; a "safe" point can still be hit later (dodging = the next search's job).
                 # [RD 2026-12-08] Wyvern f139960 chase --avoid "hp < 52": old stopped on avoid with hp 30 kept, now back to f139970 hp 52
rd fight R [COND] [--time 140] [--reach 6] [--chunk 12] [--hold 50] [--tl 30] [--tries 4] [--actions SPEC ..] [--hp-budget N] [--avoid E]
                 # every search + chase gets --look (default 30); a chase that backed off → approach by search, else skip the slot
                 # --time = hard wall cap (margin = refine 6 s + the worst measured search overrun, ≥ 12 s; chase gets --time too);
                 # --hp-budget N = hp each kill search may lose (adds up!); --hp-floor N = never below N over the whole call
                 # --magic [KIND ..] (0 green 1 yellow 2 red 3 blue): keep a stone of those kinds on top (fetch one within
                 # --stone-range 60), then lock-on + 1-stone cast searches; sword when none is around. [RD leg06 test] Wetlands:
                 # 5 kills / 80 s, no hp lost (sword only: 1 / 87 s). Pick kinds the enemy is not (same element = 0 damage)
                 # --stones N (1..4): N-stone casts (charge C*14 / 50 / 90 / 125, code-read); --keep-away R: casts only, never nearer
                 # than R (backs off first; stops when no castable stone is in --stone-range) — death-blast bombs [RD leg16].
                 # Cast searches key the locked slot: X cycles to a COND target (X alone locks the NEAREST actor)
                 # kill COND actors without hp loss: chase + search loop (unreachable slots skipped); loop it
                 # --spare EXPR [RD leg14]: actors matching EXPR must not lose hp (every chase / search avoids total(actor, a_hp, EXPR)
                 # dropping below its value at the step's start). [RD 2026-12-08] leg-14-wyvern@131330 (grounded), 100 s on the horns:
                 # plain: body 1688 → 1528, horns 1872 unchanged; --spare "a_type == 47": body 1688 kept, horns 1872 → 1684, hp 45 kept
                 # --max-drop 6: chase plans with it (a level only reached by a bigger drop = unreachable, skipped at once), stops on a
                 # bigger fall (undo, slot skipped) and every search / stone fetch prunes a fall > 6 below min(Elise, target) height;
                 # [RD leg11] void pits); progress lines say `damage N` — "found" = a death OR >= --chunk damage, not a kill
rd exits R [-v]  # this map's exits / doors: open or locked now, distance, where to walk (tools/drive/exits.json)
rd floor R [X Z] # floor heights over Elise (or X Z) from the map's collision mesh, high → low: ◀ the one she stands on
                 # (or retail's floor from her height), void (≤ deathh), `slides` (normal y < 0.5 or gake / dame / wall faces)
rd heightmap R [--x0 --x1 --z0 --z1] [--cell 2] [--level Y±T] [--png PATH [--scale 4]]   # top-down: colour / digit = highest
                 # floor above deathh (--level: only floors within T of Y = one walkway level); +x LEFT, +z up; @ you, a actors
                 # mesh = tools/drive/mesh.py (retail's own .x collision reader + floor query FUN_0042ebd0, world x = −mesh x);
                 # [RD 2026-12-08] exact: 357,777 standing ticks on 26 maps (0–7, 9–14, 16–21, 23–28), 0 misses (≤ 4e-5)
                 # (docs/findings/map-collision.md: who slides, walls that are floors while 0x9b27418 is set)
rd status R      rd text R [--at-frame F]      rd eval R EXPR [EXPR..] [--at CK | --at-frame F] [--raw]
rd scan R --from F [--to T] --watch "EXPR,EXPR" [--every N] [--changes] [--where EXPR] [--at-run RUN] [--fresh]
rd ram R list | read VA [NBYTES] | dwords VA [N] | str VA [N] | define NAME --addr HEX --type s32 | --expr ".." [--status] [--event]
rd ram R mark ; (act) ; rd ram R diff [--lo VA --hi VA] [--save NAME] [--minus NAME] [--show N]
rd pool R [actor|obj|prop|haz] [--kind K ..] [--max N]
rd typestat R TYPE [TYPE..]   # an actor type's stat row (dword_524A00): hp (× stage mult) Atk Def Magic M-Def element stone% drop
                 # every live slot in one memory read: slot, type / kind, hp, x y z, down, face; dist / dy to Elise, nearest first
                 # obj below the map death height `deathh` (void floor) is left out here, by `chase --pool obj` and by fight's stone fetch
rd ck R save NAME | load NAME | list      rd undo R      rd rewind R --to F
rd search R --goal EXPR --cell "(a, b)" [--avoid EXPR] [--actions SPEC ..] [--time-limit S] [--apply] [-j N]
                 # --apply: a path whose end state has --avoid true (left the map, a hit landed) is undone (exit 1); a path that
                 # ends with buttons held prints ⚠ (a held C casts on the next release: release on purpose)
            [--score EXPR [--apply-best [--settle N]]] [--hold N [--hold-actions SPEC ..]] [--leave] [--look 30]
                 # --look N [RD leg14]: a path's end (after --hold) counts only if N neutral ticks from it keep --avoid false
                 # (a hit on its way = an avoid; not part of the path; `look N: K rejected`); --apply-best's path too; 0 = off
rd look R [--at F,F]      rd strip R --from F --to F [--every N]       # PNGs: Read them (a map-change frame is black: +40 ticks)
rd verify R [--real]      rd check R TASK.md      rd lint TASK.md --on RUN..
rd file R NAME      rd stop R | --all      rd ls
rd save R           # keep the session's save.dat (the game's last in-game save: pause > Save in town, or an auto-save) as
                 # $CHF_EPHE/saves/DIGEST.dat → prints save:DIGEST (never committed); the next leg: rd new R2 --from save:DIGEST,
                 # then title: `.*150 A .*80 A` (Start Game → slot 1 = the save) → field ~f278. Its trace names save:DIGEST.
```

**Input spec:** tokens separated by spaces; a token = buttons + optional `*N`. Mask bits (held word
`0x9e6d7f8`, `docs/findings/title-flow.md` "Input edges"):

| letter | bit | Chantelise |
|---|---|---|
| `R` `L` | 0x1 0x2 | right / left (autorepeat 0x10000 / 0x20000; Options page: R raises, L lowers a value) |
| `U` `D` | 0x4 0x8 | up / down (autorepeat 0x40000 / 0x80000: menu cursors) |
| `A` | 0x10 | confirm (edge; advances dialogue); field: attack (Button 1, key Z) |
| `B` | 0x20 | cancel (edge); held: prologue crawl +10/tick; field: jump (Button 2, key X) |
| `C` | 0x40 | held: prologue crawl +40/tick; field: magic (Button 3, key C): hold loads stones, release casts: `C*12` = 1 stone, `C*50` = 2 [RD leg03]; lock on (`X`) first |
| `X` | 0x80 | field: camera (Button 4, key V): tap = lock on / next target, hold = behind the player |
| `P` | 0x100 | pause (edge, scene ≠ 0; not driven yet) |

`.` = nothing, `0x200*4` = raw mask, `~` = an ESC keypress (posted to the window; Chantelise's ESC
handling not RE'd). Combine (`UA`), repeat `*N`, group `( … )xN`: `A . (D .)x3 A .*30`. A press is an
edge: release (`.`) between two presses of the same button. `{EXPR}*N` holds the mask EXPR evaluates
to (re-read before every tick; the movie records the masks given).

**Expressions** (goals, `--until`, `--watch`, `eval`, task steps): Python syntax over named state
(`rd ram R list`), `frame`, `rng` (CRT holdrand `0x536f60`), raw reads `u8(va) s8 u16 s16 u32 s32 f32
f64` (nestable), `+ - * / // % ** & | ^ << >> ~`, comparisons, `and or not`, `x in (1, 2)`,
`a if c else b`, `min max abs int sqrt sin cos atan2 hypot pow`, `pi`, `sum(e1, e2, ..)`, button
letters as masks (`A`, `UR`). `--watch` splits on top-level commas. State is read AFTER the tick.

**Pools** (`actor` = the 128-slot actor array; the server loops, no slot cap): `count(actor[, COND])`,
`total(actor, EXPR[, COND])`, `minof / maxof / argmin / argmax(actor, KEY[, COND])`, `nearest(actor[, COND])` (slot index,
−1 none; xz distance to the player), `nearest_dist(actor[, COND])` (inf none), `at(actor, I, EXPR)` (one slot; check
`I >= 0` first). COND / KEY / EXPR read the slot through `a_type a_x a_z` or `s32(slot + 0x..)`. Example: the nearest
green slime's x = `at(actor, nearest(actor, a_type == 11), a_x)`. Fields: `a_type`, live `a_x a_y a_z` (+0x3e0..; nearest uses
these), home `a_hx a_hz` (+0x410 / +0x418: the spawn point), `a_hp` (+0x428).
Pool `obj` = field objects (512: stones / coins / heals; `o_kind o_x o_y o_z`, kinds 0–3 stones green / yellow / red / blue,
6 coin, 87 heal): the nearest stone = `nearest(obj, o_kind <= 3)`. Pool `prop` = map props (100: gates, torches; `p_kind p_state
p_x p_z`; kind 3 = torch on Grand Staircase). Skeletons (Hall / Cave) revive unless the killing blow is magic: `rd fight` alone
does not finish them (find their downed state, then lock on + cast).
**`walk(X, Z)`** = the U/D/L/R mask toward (X, Z) relative to the camera (re-read every tick): `{walk(10, -4)}*200`. `rd walk`
wraps it (never nest `nearest()` inside `walk()`: the program overflows; `rd chase` re-targets on the host): stops on arrival, a stall (blocked: it prints where and the mask held), a map change, a scene change or an event start.

## Navigation (`rd nav`)

**Mesh-guided first** [owner 2026-12-08] (`walk` / `chase` / `fight` reach it through their nav fallback too): `mesh.py` `Walk`
plans on the map's collision mesh — node = (1-unit cell, standable level), walk edges by retail's floor rule (≤ 1.5 up,
≤ 0.5 down, no slide face, no void, a step at a surface boundary ≥ 1.5 = blocked: curbs), drop / jump edges by a tick
simulation (walk 0.3 / tick, jump vy0 0.63, gravity: map-collision.md "Player motion"), kept only when ±12° off the line
lands on the same level and a standing start lands on a floor. It prints the plan (`N kind (x, y, z)  DROP / JUMP from y ..
needs B`), then follows it: a straight `walk(x, z)` steer per waypoint (B on a jump), the savestate search (Y = the
waypoint's level, ≤ 10 s) when the steer fails, the full search (all options) for the last stretch. Walls are NOT in the
mesh (no side-collision port): a steer that stalls on one, or a jump / drop that misses, blocks those edges in
`$CHF_EPHE/drive/nav/mapN.blocked.json` (learned, shared) and replans (≤ 4); then plain search. Graph cache:
`$CHF_EPHE/drive/mesh/walkN_*.json` (first plan on a map 3–20 s, then ~1–4 s). The planner aims at the nearest standable
cell within 8 when X Z is off the floor; `--y` still needs |py − Y| < --ytol at the end (read the goal's level off the plan).
[RD 2026-12-08] map 27 entry → x −25 column y 17: 1,050 ticks / 5 s (old: 1,699 / 75 s); → x 20..30 column y −17 (curb jump +
57 drop): 1,180 / 3 s (old: 100 s time-out on the wrong level); map 25 south deck → lower level 908 / 13 s, → north deck
(−19, 26.3, 99) 1,016 / 25 s (old: 100 s time-out). Weak spot: map 25's plank bridge (x 0..20, z 70..92) has gaps finer than
the lattice: plans there fail and get blocked before one holds.

A* on in-process savestates: a node = a savestate in a 4×4-unit cell (6 on height); expanding one restores it and walks
14 ticks in each of 8 **world** directions (`walk(px + dx, pz + dz)`), best direction first (partial expansion). Cost = ticks +
`--hp-cost` (30) per hp lost: routes without hits win; `--avoid "hp < N"` forbids them. Every edge it walks is saved to
`$CHF_EPHE/drive/nav/mapN.json` (the learned graph, shared by all runs); the next nav on that map is guided by it.
Measured on the Cave (`leg-03b-terran@54900` → north corridor, 850-tick route, wine ~1,200 ticks/s): from scratch ~55 s,
learned ~4–7 s. Arrival leaves the state there (the movie holds the path); a miss goes to the node nearest the goal
(exit 3). A goal inside rock: it stops after `--patience` expansions without getting closer near it: `rd nav R --show X Z`
draws what is walkable (`@` you, `G` goal; +x is LEFT). `walk` / `chase` / `fight` use it on their own; `--learn` adds
a filed leg's trail to the graphs (map knowledge, not inputs). Ledges / gaps: `--jump`.

## Search

`rd search` = exploration on in-process savestates: one savestate per **cell**, rarely-visited cells
expanded with random macro-actions until the **goal** holds, then `--refine` s shortening the path.
- **Cell** (required: no Chantelise default yet; or define `_cell` in the run's `vars.json`): what
  counts as a different situation. Put the mechanic's state in it (a cursor, a fade, a counter).
- **Stays on the map:** a goal that names neither `map` nor `scene` gets `--avoid map != M or scene != S` added (a back exit
  → world map → town reloads the map and "reaches" kill goals) — `--leave` lifts it.
- **Avoid** every constraint that must survive. **On the title, always `--avoid "titem == 5 and
  tconfirm > 0"`**: confirming Quit Game ends the process (the session dies; the run is kept).
- **Actions:** ~4–8-tick macros for the sub-goal: a menu = `--actions "U ." "D ." "A .*3" ".*4"`.
  `~` cannot be in an action. Nothing is kept unless `--apply` / `--apply-best` / `--save FILE`.
- `found: false` lists the newest cells = how far it got; one cell = your actions change nothing the cell sees.
- `--score EXPR` (higher = closer) gives a direction; `--hold N`: an arrival counts only if it survives N
  more ticks (fights). `-j N` = N sessions. Wall-time bounded ⇒ not reproducible: apply or save.
- Measured: title → Options page, 30 cells, ~47,000 ticks/s, 3 s (wine).

## Finding state

- `rd ram R mark`, act, `rd ram R diff`: every dword that changed. Noise: mark, `rd play R ".*30"`,
  `diff --save noise`; then mark, act, `diff --minus noise`. Narrow with `--lo/--hi`.
- Name it: `rd ram R define NAME --addr HEX --type s32 --event` (the run's `vars.json`). Report names
  worth sharing; do not edit `tools/drive/vars.json` yourself (validated entries only).
- The game's own names: `$CHF_EPHE/decompiled-ida/steam/all_ida.c` (`dword_9E9F218` = VA 0x9e9f218),
  `python3 tools/ida/show.py VA`. Recettear names there are crosswalk leads, never facts.

## Chantelise facts (this workbench, 2026-12-05)

- Named state: `scene` (0 title, 1 field, 10 prologue crawl), title `tsub` (0 main menu, 1 slot picker,
  3 options, 4 / 5 extras), `tcur` / `titem` (cursor / item id: 0 Start Game, 1 Delete Saved Game,
  2 Options, 5 Quit Game), `tfade` (0..10: main menu takes input at 0, a submenu at 10), `tconfirm`,
  `tidle`, `tslot`, `tstart`, `newgame`, `prologue`, `held`, `edge`. `rd ram R list` has the notes.
- Fresh title (no save): `rd play R ".*2"` → `rd text` shows `Start Game` / `Delete Saved Game` /
  `Options` / `Quit Game` (cursor row colour `ff9b9b00`). `A` → slot picker after ~20 ticks
  (`--until "tsub == 1 and tfade == 10"`): `ＳＬＯＴ１　ＮＥＷ　ＧＡＭＥ` ×3 (full-width SJIS). `A` on a slot →
  `newgame == 1`, countdown, scene 0 → 1 → 10 (the first `rand()` draw is on that step).
- Prologue (scene 10): hold `C` (`"C*400" --until "scene == 1"`): ~224 ticks. Then the field: Chante's
  first dialogue box ~1,100 ticks later (`Mmmmmmph...` / `So... very... tired...` at (32, 344/374)).
  `A` advances; a row types out first (its `budget` = characters revealed: `rd text` marks the cut with ▏).
- `rd text` = the strings drawn this tick through `FUN_00466d00` (font_draw_text) and `FUN_0040a750`
  (dialogue row): x, y in 640×480 units (the frame is 1024×768: ×1.6). The speaker name is a sprite.
  Then **pictures**: file-backed 2D quads this tick (file, count, bbox): e.g. the chapter card
  `bmp/ivent/title01_bg.bmp` (its title text is in the picture, no text draws), `bmp/map/minimap_town.bmp` (HUD).
- The title idle counter starts the opening movie (`chan_op.wmv`) at `tidle` 3960: not exercised under
  rhost yet — keep title idles shorter or expect the unknown.
- Loads take one tick (deferred loader threads run at the tick boundary): wait for state, never wall time.
- Field (`docs/findings/field-state.md`): `map`, `px`/`py`/`pz` (camera-relative movement ~0.3/tick), `hp`
  (float) / `maxhp`, `ptime`. Move + `A` + `B` together = dash. The meadow tutorial bubbles wait for the
  action they teach (jump `B`, lock-on `X`, hold `X`, dash): an `A` tap does not pass them.
- A run that was poked (`w` on the live socket) is flagged POKED and cannot be filed.
- leg01 (2026-12-06, `tests/scenarios/leg-01-plains`, 18,069 f): The Plains = `map` 1 (Tutorials 1–3, no reload), town =
  `map` 0; pause menu = `scene` 9 (Save works in town). Names: `event`, `stones`, `stone0`, `hud`, `actors` / `greens`
  (= `count(actor)` / `count(actor, a_type == 11)` over all 128 slots: `docs/findings/field-state.md`), `nobj`. Plains
  slimes never damage Elise. Camera `camx camz lookx lookz` (U = toward the look-at). Town: a shop-sign stand near
  (−31, −12) blocks a straight walk from the arrival (`rd walk` reports the stall).
- Task files: a bare `start: SCENARIO` is judged after the prefix your run replayed (`rd new` records it); a
  **forbid** expression is the BAD condition (`scene == 1 and hp <= 0`), never the invariant.

- Exits (`docs/findings/map-exits.md`, `rd exits R`): no exit table; each map's script hardcodes them. Ruins: forward
  exit = a `pz` threshold, open once `clear` (no live actor; else z is clamped there); back exit = `map − 1` / world map.
  Town: south edge `pz < −50` → world map (`scene` 8); doors = a point + `A` (shop (−34, −14.2) → `scene` 6). Map index =
  `stage.idx` order (2..8 = Terran 1-1..1-7, EX). Names: `warp` / `warp_to` (map change pending), `leaving` (world-map
  exit), `clear`, `practice`, `mapscript`, `sbase` (save slot base: story bytes `u8(sbase + 14271)` ..). A door you find
  that `rd exits` lacks: report it (the orchestrator adds it to `exits.json`).

- leg02 (2026-12-06, `tests/scenarios/leg-02-town-terran1`, 26,484 f): villager talks = speech bubbles (`event` 0); story bytes
  `st_talk9 st_talk10 st_aira1 st_elma_out` (`u8(sbase + 1425x / 1426x)`); world map `wm_point wm_menu wm_sub wm_go`
  (L from town → Terran Ruins, A → submenu, A on Story Mode → `map` 2); `money`; `banner` (clear banner, Elise frozen).
  Enemy hits land (6 dmg in Terran 1-1). `rd tap --text` shows a bubble's start only (typed out later): read it a few
  ticks on with `rd text`.

## What not to do

- Do not take your task's inputs from other runs' movies or `tests/scenarios/*/trace.jsonl`; reading
  findings and the decompile is the point.
- Do not kill processes by name; `rd stop R` ends your session (`rd stop --all`: every run's). Do not
  touch `C:\orc-*`, `C:\oss-*`, `C:\de-*` or other projects' runners.
- Do not commit; report instead (the orchestrator files and commits).
- **`WINDOWS DISK GUARD — refusing …`** (only with `RD_HOST=win`) = the Windows box is low on disk:
  stop and make that your report. Do not retry, prune, delete or switch hosts to get around it.
