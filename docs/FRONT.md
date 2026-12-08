# FRONT — the active front

## Now: Phase 0 (`docs/plans/phase0-foundation.md`)

Done 2026-12-05: repo; exe identity + SteamStub 2.1 unpack (boots under wine); IDA export of
Chantelise + the Recettear reference; crosswalk + `docs/findings/engine-overlap.md`; archive read
with openrecet's extractor (952 entries).

Done 2026-12-05 (2): 0.5 KB pack (`tools/ida/gen_knowledge.py`: 55 Recettear names on Chantelise VAs
via the crosswalk, 513 on the reference; class recovery skipped: game code is plain C, the 62 thiscall fns
are D3DX8, no RTTI) + fresh export. 0.6 **rhost fork** (`tools/rhost/`, `C:\chf-rhost\`, task
`chf-rhost-runner`): `det boot -n 3` PASS on Windows and wine (one `state_sem` each), host pins
(`rh_pin.c`, CPUID → MMX-only reference), `docs/findings/rhost-boot.md`.

0.7 partial: `--headless` works and is **identical across hosts** (Windows ≡ wine `state_sem`, same
`C:\chf-rhost` paths under wine); adapter re-probed (caps = openrecet's reference); `--snap-test` PASS.

0.7 (2): title / scene / prologue RE (`docs/findings/title-flow.md`) → anchors in `rh_trace.c` → first
scenario `tests/scenarios/title-newgame` (title → slot 1 new game → prologue skipped → field, Chante's first
dialogue at f1400); `det` PASS on Windows + wine, real + headless; **`headless-check` PASS** (headless ≡
Windows real devices after 2 fake-device fixes); `volatile.txt` recalibrated on the field (590 slots).

0.7 (3): **screen text** (`docs/findings/screen-text.md`): sinks `0x466d00` (font_draw_text) + `0x40a750`
(dialogue row, reveal budget); `--live` `text` shows the title menu, slot picker and Chante's dialogue; thunks
leave `sem` equal to a plain replay.

0.7 (4): **dialogue** (`docs/findings/dialogue.md`): event script / message window / bubble RE'd → anchors
`EVENT_START/END`, `DLG_SHOW/READY/CLEAR`, `BUBBLE_OPEN/CLOSE`; scenario `tests/scenarios/intro-event`
(19 messages confirmed at DLG_READY → EVENT_END @1773 → first speech bubble): `det` PASS Windows real
(1 sem `a98dfd129dede6a4`), wine real + headless; `headless-check` PASS (glyph-texture table
`0x9e6d824[200]` added to `volatile.txt`); title-newgame headless-check still PASS.

0.7 (5): **`rd`** forked (`./rd`, `tools/drive/`, card `DRIVER.md`): `rd new R --from fresh` → `rd text` shows the
title menu → slot picker → prologue → Chante's first dialogue; savestates / undo / scan / search / check / verify /
file on wine (and one `RD_HOST=win` session: verify `--real` MATCH). Input bits re-measured: held `0x1` = right,
`0x2` = left (title-flow.md corrected). Scenario `title-newgame-rd` filed by `rd`.

0.7 (6) / 0.11 head (2026-12-06): **field state** (`docs/findings/field-state.md`): player `px/py/pz`, `hp` (float) /
`maxhp`, save-slot struct `0x9c3c368 + 17068·slot`, `ptime`, `map` → `vars.json`; field buttons (0x10 attack, 0x20
jump, 0x80 camera; dash) confirmed in the meadow tutorial (run `fld`); scene-1 overlay flags → handlers (leads).
**`docs/game/` written** (walkthrough, bosses, mechanics, side-content, exercise-checklist): full route from
guides + the game's manual / data; every fact a lead until `[RD]`.

0.8 partial (2026-12-06): **real-device runs silent by default** (fake DirectMusic / DirectShow + real D3D8; `--audible`
opts out; Windows `headless-check intro-event` PASS with it); **`--fb-hash`** render gate; **per-scenario volatile**;
**`corpus --bless/--check`** (`expected.TARGET[-headless].json`: end state + sem series / fb chain every 600 f) —
4/4 PASS on all four kinds incl. `leg-01-plains` (wine / win × real / headless; win real ≡ win headless ≡ wine headless
`state_sem`).
Hashes now **stable across rhost builds** (CRT `_acmdln` pointed into rhost's `.bss`: fixed page `0x5a010000`).
Left for 0.8: chain leaves (when legs chain), hookbisect + undef record / feed (with the first replace hooks, 0.9);
**device pointers in retail memory**: `leg-01-plains` showed real ≠ headless (39 slots: D3D object pointers stored as the
Plains / town load — real: driver memory 0x1c..; headless: rh_dev region 0x40..0x50) and Windows real flaking run to run
in town. Fixed **by structure** where RE'd: texture records `{IDirect3DTexture8*, w, h, mode}` (ctor `sub_45C120`, D3DX
`sub_49459B` writes +0): every record the loaders are handed (`rhost-boot.md`) → +0 in the global `volatile.txt`; left
per scenario (real vs headless only, not run to run): `0x9e4f204..0x9e4f23c` (a dword array), records in the VirtualAlloc
region `0x5004xxxx`, arena `0x200955e8` → RE those types the same way (xfile models / renderer). Value masking (OSS semv) is the fallback, but rh_dev's region 0x40..0x50
overlaps common floats (2.0..1e10): move the region to a float-rare range first if it comes to that. **wine real `--fb-hash`**
runs ~45 fps (a 1024×768 readback per Present: 18k frames ≈ 7 min): hash on the GPU side or sample if it bites.

**Leg 1 accepted** (2026-12-06): `tests/scenarios/leg-01-plains` (from `intro-event`, 18,069 f: Tutorials 1–3 → town,
control f17877, then pause › Save f18028). `rd check` PASS 11 steps, `rd verify` MATCH (orchestrator re-run), end frame
looked at; corpus blessed. The hp-drop step moved to leg 2 (Plains slimes can't hurt Elise). Names → `vars.json`.

Leg-1 tool gaps (2026-12-06): (1) **`rd walk X Z [X Z ..]`** + expression `walk(X, Z)` (camera-relative 8-way mask
re-read per tick; stops on arrival / stall with position + held mask / map change / event start; tested in town:
37 units in 125 ticks, stall at a shop-sign stand confirmed by a picture); (2) **pools** in the live VM (`each.K.L` folds +
`slot`: `count / total / minof / maxof / argmin / argmax / nearest / nearest_dist / at(actor, ..)`, all 128 slots in
10–34 tokens; `actors` / `greens` redefined: 9 live in town vs per-slot reads); (3) the silent town event was the chapter
card (a picture): **`rd text` lists pictures** (file-backed quads `0x405980`, names from the loaders,
`screen-text.md`), `tap --text` shows full-screen ones; (4) `rd look` 199 s on wine (software GL, box load 10) vs
24 s on the Windows runner → **look / strip default to Windows** when it answers. Found on the way: the CRT keeps the
previous exception filter (rhost's image) at `0x9ea0220` → build-dependent f0 `state_sem` (the corpus had silently gone
stale) → trampoline on the fixed thunk page (`rhost-boot.md`); corpus re-blessed ×4 (fb chains unchanged).

Leg-1 tool gap (5) done (2026-12-06): **`rd exits R`** (`tools/drive/exits.json`, `docs/findings/map-exits.md`): no exit
table in the game — per-map scripts (`0x4406b0` switch on map record +0) hardcode thresholds / door points; map index =
`stage.idx` order; names `warp warp_to leaving clear practice mapscript sbase`; town south edge → world map (scene 8) and
shop door → scene 6 confirmed; Terran exits code-read (leg 2 confirms). `rd walk` also stops on a scene change.

**Leg 2 accepted** (2026-12-06): `tests/scenarios/leg-02-town-terran1` (from `leg-01-plains`, 26,484 f): villager talks
(types 9 / 10 gate it: +14252 / +14253) → Aira's (bed → morning, +14268) → Elma's door "CURRENTLY OUT" (+14269) → world map →
Terran 1-1: **first `hp` drop** (30 → 24, f22306), clear f25976, forward exit → `map` 3 f26453. Driver `rd check` PASS 9
steps, orchestrator re-ran `check` PASS + `verify` MATCH, frames f22306 / f26484 looked at. Corpus re-blessed ×4 (5 scenarios;
fb chains unchanged). **Device pointers by type** (`rh_state.c typed_vol`: D3DX8 mesh vtable `0x4d6320`) + map mesh array
`0x9e4f1b8[100]` global → Windows real det ×3 one sem = headless; 41 leftover slots in the scenario list (8-byte heap chunks
`{ptr, 0x200002a4}`: RE them, `rhost-boot.md`). Leg-2 tool gaps fixed: pools read the **live** actor position (+0x3e0; +0x410 was
the spawn), **`rd chase`** (nearest actor, host-side re-target), `search` stays on the map unless the goal names map / scene
(`--leave`); names (world map, story bytes, money, banner) → `vars.json`; `exits.json` corrected (Elma = (44.2, −4.2)).
Open from the driver: `rd tap --text` shows only a bubble's start.

**Leg 3a accepted** (2026-12-06): `tests/scenarios/leg-03a-terran` (from `leg-02-town-terran1`, 45,447 f; split at the Hall entry):
Ruined Main Gate cleared f36415 (gate prop opens the same tick) → heal pickup f36642 → Grand Staircase f37954 → cleared f45046
(last eyeball over the ledge: lock on + 1-stone green Thunderball, 178) → Hall (`map` 5) f45406. Driver `rd check` PASS 5 steps,
orchestrator re-ran check PASS + verify MATCH, f45046 / f45447 looked at. headless-check PASS after the scenario `volatile.txt`
(the same 41 heap-chunk slots as leg 2 + arena `0x200955e8`: still to RE by structure); corpus blessed ×4. Named: stone kinds
0 green 1 yellow 2 red 3 blue, field-object kinds 6 coin / 87 heal, cast timing (`C*12` / `C*50`), gate prop, damage numbers
(`mechanics.md` §4b). Tool gaps fixed: **`rd fight`** (chase + search loop, unreachable slots skipped), `rd chase` stall stop
(exit 3), `search --apply-best --settle N` (drops a best path with a hit on its way), pools **`obj`** (field objects) / **`prop`**
(map props, torches = kind 3), `rd ram` VA guard (a decimal VA crashed the session). Open: the live server still faults on an
in-range unmapped read (guard it server-side with SEH); `rd fight` has no magic finisher (skeletons revive).

**Leg 3b accepted** (2026-12-06): `tests/scenarios/leg-03b-terran` (from `leg-03a-terran`, 75,104 f): Hall cleared f53370 (2
skeletons finished by locked-on casts) → Cave f54775 → cleared f67996 → boss stage f69756 → Golem spawned f71976 (`bossclock` 970)
→ **Terran Golem defeated f73740** (body 1500 HP; green-then-red casts ≈ 490) → Elma event → **town f75044** (Ch1 done, 3rd equip
slot). Driver `rd check` PASS 7 steps, orchestrator re-ran check PASS + verify MATCH, f73700 / f75104 looked at; headless-check PASS
(scenario volatile: 3a's list + 38 heap-chunk device pointers + **one det-ptr `0x2003463c`**: D3DX8 blit codec field (ctor
`sub_49FBD5`, vtable `0x4d7e6c`) pointing at table `0x534238` (flat 0.5 = round, real) vs `0x5342b8` (4×4 ordered dither, headless):
descriptor +0x40 = filter & `D3DX_FILTER_DITHER` (`sub_49EAF4`); the D3DXLoadSurface pair (`0x4934ae` / `0x49358d`) default to
0x80004 (triangle | dither) → real devices' last blit there used an explicit no-dither filter, headless the default: lead = rh_dev
answers a texture query (mip levels / pow2 / format → which loader path) unlike the reference adapter. RE it, then unmask); corpus blessed ×4. Named: skeleton
downed state (+2700 / +2720, `FUN_0042a210`), `lock`, boss slot / clock / hp / live. Tool gaps: `rd chase --pool obj`, fight's
guarded re-approach + search time cap. Still lacking: navigation for winding maps (Cave: straight chase stalls), `rd eval --at-frame`
/ `scan --from` before the first checkpoint replay from boot (~135 s: call budget), no "lock onto slot N" helper, `rd walk` needs
`--` before a negative first waypoint (not reproduced: `rd nav R -18 112` / `rd walk R -26 110` parse).

**Driver navigation done** (2026-12-06, owner: before leg 4): **`rd nav R X Z`** = A* on in-process savestates (4×4 cells, 8 world-direction
14-tick moves, best first; cost = ticks + 30/hp lost) over a **learned per-map cell graph** (`$CHF_EPHE/drive/nav/mapN.json`: every nav adds
what it walked; `--learn RUN|SCENARIO` adds a leg's trail; maps 0–7 seeded from legs 1–3b). `walk` / `chase` (→ `fight`) nav on a stall, or at
once when the straight line crosses a cell the graph never saw walkable. Cave (`leg-03b-terran@54900` → north corridor, 850-tick route):
from scratch ~55 s, learned 4.5 s; chase to the north skeleton 776 ticks hp 25 → 25 (straight line before: 1037 ticks, 21 hp lost).
Measured: Cave sim ~1,200 ticks/s wine headless (the title's 47k/s does not carry). `exits.json` Cave walk point was in rock: (−26, 119).
`rd nav --show` draws the learned map. Left: `fight` still has no magic finisher (skeletons revive).

 **Device pointers by structure** (2026-12-06, closes the 0.8 leftover): the `0x5000xxxx` heap chunks = xfile **model
texture arrays** (`--watch-write` → `sub_45E4B0` ← mesh container `FUN_00402ED0` +0x08[+0x10]) → `rh_state.c model_tex_slots`
walks model record +0x204 → frame tree → containers by MSVC6 SBH headers; the last arena slots = **freed** D3DX8 blit-codec
blocks → `state_sem` leaves out freed heap payloads (`rh_heap_free_payloads`; dumps: `FREE` section). **Every scenario
`volatile.txt` is empty**; headless-check PASS ×5 (legs 1–4); corpus re-blessed ×4; sem series now equal across win real / win
headless / wine headless (committed blesses had differed mid-run; wine real keeps its own sem: caps not pinned). The "stride 0x2f0
D3D records" = model records (`rhost-boot.md`).

**Leg 4a accepted** (2026-12-06): `tests/scenarios/leg-04-town-ignan` (from `leg-03b-terran`, 101,900 f): Elma Ch2 (`iv1_9` →
`iv2_1`) f76985 → Aira Ch2 + 2 Wooden Shields equipped f81269 → Ignan 2-1 f81690 → hives f85979 → clear f100921 → Volcano Path
(`map` 10) f101859. Driver check PASS 6 steps, orchestrator re-ran check PASS + verify MATCH; headless-check PASS (no volatile list).
Names → `vars.json` (story bytes, equip / inventory, `vy`); `exits.json` maps 9 / 10. Tool: `rd fight --avoid`, no rewind past a kept
success. **Retail event-file over-read** (`engine-quirks.md` #6): rhost crashed on `iv1_9`; driver worked round it (world-map trip); fixed
since by zeroing every heap allocation (owner policy (a)): legs 1–4 `rd check` PASS, same end rng; corpus re-blessed ×4.
Still lacking (driver): height in `nav` / `walk` goals; grounded arrival (`vy == 0`); ramp / ledge knowledge (the stage `.x` models
are not in our extract); `rd fight` slow (30–90 s per kill, overruns `--time`; one inner search hung 6.5 min); a pre-event `.ivt`
check; a `P` press ignored once after the shop.

**Leg 4b accepted** (2026-12-07): `tests/scenarios/leg-04b-ignan` (from `leg-04-town-ignan`, 133,180 f): two heal drops (hp 8 → 28) →
Volcano Path clear f121302 (`clear` = 3) → Lava Pools f122060 → clear f132885 (`lava_left`: type-40 slimes excluded) → Entrance to the
Ruins (`map` 12) f133140; hp 25 / 30, money 1710, stones 0. Driver check PASS + verify MATCH; orchestrator re-ran check PASS + verify
MATCH, f133180 looked at. Named: hazard pool `haz` (0x9cb0008, boulders kind 38: not actors), `lava_left`, `chest_open_map` → `vars.json`;
`exits.json` map 11 + chests. Tool before the leg: `rd nav --y Y [--grounded]` (height goal). Open: Volcano Path cave chest (prop 7)
did not open to sword / jump attack / cast — Focus Staff not taken (what opens a kind-7 chest?).
Leg-4b tool gaps fixed (2026-12-07): `rd fight --time` a hard cap + `--hp-budget N`; `rd nav --leave` (map change = arrival),
nearest node standing only, "not controllable" message; `chase --pool obj` presses `A` (stone 0 → 1 tested). Still lacking: `--apply-best`
accepts a goal hit on the tick of an hp loss (death blasts: use `--hold`); `rd ram define` can't make pools; `exits.json` lacks map 12.
[RD] map 12 on arrival (f133133): 37 actors + `boss_live` 1 at once; idle Elise took 16 in one hit (f133314) and died at f133565.

**Leg 5a accepted** (2026-12-07): `tests/scenarios/leg-05-ignan` (from `leg-04b-ignan`, 155,816 f): Entrance to the Ruins (`map` 12)
cleared f154038 (16 skeletons by sword + 1-stone finisher, 9 eyeballs, 2 fireballs, giant fireball type 46 by a red+green cast) →
Halls of Flame (`map` 13) f155776; hp 30 / 30, money 2280, 6 stones, Wooden Shield ×2. Driver check PASS + verify MATCH;
orchestrator re-ran check PASS + verify MATCH. Split at map 13 (full clear of 35 actors there ≈ another 20k+ f). Named `fb_phase`,
`fb_t0`, `gate12`, `chest_reveal` → `vars.json`; `exits.json` maps 12 / 13 (+ map-12 hidden chest, Winged Boots checkpoints);
`[RD leg05]` lines in `walkthrough.md`. Leg-5a tool gaps (driver): (1) `search --apply` played a path ending on another map (back
exit) — stay-on-map avoid didn't stop it; (2) `fight --time 140` ran 265 s (still not a hard cap); (3) a search path can end on a
lone partial action (trailing `C`) → the release casts, wastes a stone; (4) search `--hold` 10–30 accepted states with a hit already
unavoidable (needed 50); (5) `chase --pool obj` "max ticks" at 2.49 from a stone, stones at y 0.4–2 "not picked up" (stepping on works);
(6) `eval --at CK` on an old checkpoint > 2 min; (7) no stay-out radius in nav / fight (script triggers), fight's chase gives up when
the approach costs contact hp; (8) lock-on does not turn Elise to face the target (short spells miss) — a `face` helper.
Open: what opens kind-7 / 8 chests (map-12 hidden chest revealed at (−35.8, −67.2), y −8.25); map-13 type 44.

Leg-5a tool gaps fixed (2026-12-07): (1) `search --apply` undoes a path whose end has `--avoid` true; (2) `fight --time` margin =
refine + measured search overrun, `chase --time` (fight --time 70 → 64 s wall incl. startup); (3) a path ending with buttons held warns
(⚠); (4) `fight --hold` 50; (5) `chase --pool obj` steps onto the object before `A`, reports "within at the tick limit". Open: (6) `eval
--at` slow, (7) stay-out radius, (8) `face` helper — lead `face` 0x9c48ee4 (f32 rad, one turn seen: −0 → π/2), confirm convention first.
[orchestrator scratch run `t5gap`, map 13 from f156382 at (24, 42)] 8 ticks of `U`, a few turns, then hp 30 → 0 within ~250 ticks
(py jumped to 1.95: knocked up) — Halls of Flame kills fast; what hit is unknown (the scan hit the call budget).

**Leg 5b accepted** (2026-12-07): `tests/scenarios/leg-05b-ignan` (from `leg-05-ignan`, 181,396 f): Halls of Flame (35 actors; knight
knocked into a lava pit) cleared f177806 → Winged Boots lap → chest **revealed** f180281 (not opened: platform h 32.3, opener = a magic
object, code-read lead) → **Mural Room** (`map` 14, mapscript 15) f181356; hp 17 / 30, money 2950, 2 stones (blue, green), Wooden Shield ×2.
Driver check PASS + verify MATCH; orchestrator re-ran check PASS + verify MATCH (sem d66210cb). `[RD leg05b]` lines in `walkthrough.md`.
Leg-5b tool gaps (driver): (1) `fight --time` still overran (90 → 222 s, 120 → 291 s: the overrun is in a chase of an unreachable slot,
not the searches; `fight` now prints per-rd-call wall — next overrun names it); what worked: a loop of `search --apply` "this slot's hp
−12, no hp loss, --hold" ≈ 10 s per round; plus a skeleton mode (sword to 45, then locked-on cast); (2) `ck load` after a long command
replays the whole prefix (~3 min) each time; (3) `search` "found: false, 1 cell" when the start can't avoid a hit — say why; (4) a
stones-used cap for finisher searches; (5) no `rd actors` / `rd objs` list; (6) `nav --show` flattens heights; (7) `scan` / `eval --at`
far back slow. Open: opener of kind 7 / 8 chests (which spells are magic types 2 / 3 / 4 / 22 / 25 / 27?), map 14 script + crab spawn.

**Leg 5c accepted — Ch2 done** (2026-12-07): `tests/scenarios/leg-05c-crab` (from `leg-05b-ignan`, 215,649 f): Volcanic Crab spawned
f182914 (type 34, 3750 hp, slot `0x9dbe694`) → **4-pit riddle** f192367 (hidden-chest reveal; chest not found) → **crab defeated** f211965 →
town, **Ch3** (Elma) f215552. End: hp 30 / 30, money 2950, 0 stones, inventory Wooden Shield ×2 + item 40 (source not traced). Driver
check PASS + verify MATCH; orchestrator re-ran check PASS + verify MATCH (sem 3eb94ca7). Weak-spot CONFLICT settled: **face only**
(±54° front cone, FUN_00438480); crab numbers → `bosses.md` Gaps; names `crabslot crab_* pits st_ch3 sarmor` → `vars.json`; `face` confirmed.
Leg-5c tool gaps (driver): (1) `search -j N` replays from boot per worker (3–4 min at 185k frames before searching); (2) a `search
--time-limit 50` hung > 10 min (rhost 66 % CPU) and left a bad movie tail (driver killed its client, `rd stop`, `rewind`); (3) checkpoints
don't survive a session restart → `eval --at` / `--at-frame` / `rewind` replay from boot (~230 s); (4) expression limit 598 tokens blocks
compound goals over long named vars; (5) `chase --pool obj` has no hit avoidance; dash + A (`DAB`) picks stones up silently (reorders the
stack); (6) no `round()`. Open: the Mural Room chest (prop pool still shows map 13's chest: not reset per map?), item 40's source,
Strongarm Band reward.

Leg-5c gaps (2) / (3) fixed (2026-12-07): **search hang** chain (driver's account: `--avoid "hp < 9"`, a path applied ending at hp 4,
movie written 10 min before the kill, rhost busy): (a) explore tested the goal **before** the avoid on each tick → a goal met on the tick
a hit lands was accepted (`rh_live.c`: avoid first now); (b) a search whose `--avoid` already holds at the start now refuses at once;
(c) the 10 min itself = the revert / undo after a re-anchor: an explore re-anchors when D > 12000 pages, which **dropped every savestate**
(undo, checkpoints) → replays from boot. Now **savestates survive a re-anchor** (`rh_snap.c snaps_rebase`: sparse form relative to the
new base; epoch only moves if one had to be dropped): tested on wine headless across a map load (4423 pages) and the boss → town teardown
(10262 pages, 40 decommits): restore sem equal, same inputs → same end sem, over 2 re-anchors; `--snap-test` PASS. Still open: (1) `-j N`
workers replay from boot; (4) expression limit; (5) chase hit avoidance; (6) `round()`.

**Leg 6 accepted** (2026-12-07): `tests/scenarios/leg-06-town-aquan` (from `leg-05c-crab`, 242,028 f): Ch3 town as Elma — Aira's Ch3 event
f215859, Ferromin (max hp 40) f216685, church scene f217189 (the (23, 42) "map-info" door = church), item 40 = **Strongarm Band** (the crab
4-pit reward: confirmed) equipped f218311 → Wetlands (`map` 16) f218919 → clear f241273 (68 actors) → Bridge (`map` 17) f241988. End hp 33 / 40,
money 3230, 2 stones. Driver check PASS + verify MATCH; orchestrator re-ran check PASS + verify MATCH (sem 01c8bbd3), frames f217494 /
f242028 looked at. Equip rows corrected: row 1 = save slot +13876 (`eq_s1..3`; leg 4's `equip0..2` = rows 2–4). Driver's tool fix taken:
`rd rewind` from the nearest earlier savestate of the same movie (not from boot).
Leg-6 tool gaps (driver): (1) **`rd fight` is sword-only** — a stone pickup + locked-on 1-stone cast loop was ~3× faster (`fight --magic`);
(2) fight can't leave a state where every action costs hp (its rewind floor = the call's start); (3) `tools/job run` blocks 150 s > the
Bash default 120 s (callers need an explicit timeout: lower the job default budget to ~110 s); (4) no enemy element in `rd pool` (same-
element casts do 0). Open: when `stone_cap` 2 → 3 (crab kill?), obj kind 88, Elma's Heal amount, type 1 identity.

Leg-6 gaps (1) / (3) fixed: `rd fight --magic [KIND ..]` (Wetlands test 5 kills / 80 s, no hp lost, vs sword 1 / 87 s); `tools/job` budget 110 s.

**Leg 7 accepted** (2026-12-07): `tests/scenarios/leg-07-aquan` (from `leg-06-town-aquan`, 273,191 f): Bridge (`map` 17, 20 actors; knights:
attacks into their front half do 0) cleared f256326 → Spiral Corridor f256999 → **Music Box chest opened by one spear swing** f258359 (the
"magic object only" lead was wrong; box auto-collected f258480, Sound Test flag `0x9c5a95e |= 1`) → clear f272342 → Underwater City (`map`
19) f273151. End hp 18 / 40, money 3490, 1 stone. Driver check PASS + verify MATCH; orchestrator re-ran check PASS + verify MATCH (sem
69f94994), f258420 looked at. **Prop pool position fixed**: x/y/z = state −612/−608/−604 (code: the prop update moves 0x9ce3728 + 668·i);
the old +56/+64 read the NEXT slot → prop positions recorded in legs 3–6 (map-12 / map-13 chests, Volcano Path cave) are suspect.
Leg-7 tool gaps: (1) fixed: `fight` progress / kills counted over all actors (a height COND counted an enemy sinking out of the band);
open: (2) no fall guard — fight / search push Elma off ledges, `search --apply` kept a falling state (a `--grounded` arrival like nav's),
`walk` cuts the spiral's inner corner; (3) `search -j N` / `scan --at-run` / `rd check` replay from boot (~5 min at 270k frames: the
workers should fork from a savestate file); (4) `fight --magic` vs flyers over a void, no fallback kinds; (5) no enemy element readout.
Open: elements of types 1 / 36 / 42 / 74; hidden chests maps 17 / 18 not tried.

Plan for gap (3) (2026-12-07): **chain legs by `save:DIGEST`** (phase0 plan; a save resumes in town only): leg 8b (Electrojelly → Ch4 town)
ends with an in-game save → `rd save R` keeps the session's `save.dat` as `$CHF_EPHE/saves/DIGEST.dat` (never committed), traces name it
`{"savefile": "save:DIGEST"}` (rhost.py / drive.py resolve it), leg 9 = `rd new --from save:DIGEST` (title → Load: ~1k frames instead of
~300k). **Built** (2026-12-07): `rd save R` → `save:DIGEST`; `rd new --from save:DIGEST`; traces `{"savefile": "save:DIGEST"}` resolved by
rhost.py (`save_ref_path`) and drive.py. Tested: leg-1 end save → title `.*150 A .*80 A` → town at f278 (632 f); filed + `rhost.py run`
wine headless ≡ win headless (sem 582e46dd). Saves live only in `$CHF_EPHE/saves` (park to cold with the rest; never in git).

**Leg 8 accepted** (2026-12-07): `tests/scenarios/leg-08-aquan` (from `leg-07-aquan`, 295,070 f): Underwater City clear f287064 → Silent
Church f287385 → **riddle**: 6 lamp stands broken f289017 → fish 54 killed, chest revealed f289490 → clear f294332 → **Silver Gauntlet** (item 2)
f294613 → boss stage (`map` 21) f295030. End hp 32 / 40, money 4270, 0 stones. Driver check PASS + verify MATCH; orchestrator re-ran check
PASS + verify MATCH (sem d6572fea), f294560 looked at. Elma's Heal (3 blue): ≥ 24, capped at max. Eyeball (type 74) projectile rows killed
Elma from 18 in one tick (branches undone). Leg-8 tool gaps: `fight` stalls when every approach costs hp, can't finish reviving skeletons
(sword to < 30 without downing, then cast); `--hp-budget` is per kill, not cumulative (a branch died); `chase --pool obj` misses stones at
+4.4 height; `search --apply` found:false where the same search without it found (random; not investigated); no damage readout when hp
clamps at 0. Open: enemy elements (51, 55, 74, 83), exact Heal / eyeball damage.

**Leg 8b accepted — Ch3 done** (2026-12-07): `tests/scenarios/leg-08b-jelly` (from `leg-08-aquan`, 330,941 f): Electrojelly (type 35, 3000 hp,
slot 0) intro done f296044 → **beam riddle** (3 jumped beams) f298527 → chest → **Ferromin G** (max hp 52) f299222 → **Electrojelly defeated**
f324848 → Ch4 town f329681 (`eq_slots` 4) → **in-game save** f330901 → `rd save` = **`save:da9f18de51aec3d2`** (the first chain point). Driver
check PASS + verify MATCH; orchestrator re-ran check PASS + verify MATCH (sem ef348ad4), kill frame f324849 looked at. Boss numbers →
`bosses.md` Gaps; names `jelly_* arm0 arm1 kairou saved_msg st_ch4` → `vars.json`. Leg-8b tool gaps: `search --apply` ends where a homing
bubble already must hit (`--hold` 12–30 missed some); `nav` refused the sloped ring ("not controllable"); walk / nav paths cross pits;
`chase` stops on `--avoid` but keeps the hit; no "camera behind + lock the boss" helper; `fight` can't do "break both arms then cast";
the driver drove the fight with ad-hoc /tmp loops (a proper scripted loop tool is missing). Open: Fire Wall damage, closed-body damage
(lead: needs the matching arm broken), beam damage, 3 green casts that read 0.

**Leg 9 accepted — first save-chained leg** (2026-12-07): `tests/scenarios/leg-09-town-zephyr` (from `save:da9f18de51aec3d2`, 14,007 f): town
f277 → Elma's letter (`st_elma4`, `st_zephyr`) f910 → Silver Gauntlet in slot 4 (Attack 64) f2841 → Forest of Miasma (`map` 23) f3250 → hives f9610
→ clear f13476 → Emperor-Bug's Tomb (`map` 24) f13967. **Speed**: `rd new` 0.7 s, check ~5 s, verify 17 s (was ~5 min each at 331k frames).
Ch4 playable = Elise + Chante. ⚠ End **hp 4 / 52** (per-search `--hp-budget` added up) → `fight --hp-floor N` added. Driver check PASS + verify
MATCH; orchestrator re-ran both (sem f77d53ec), f14007 looked at. Gaps: no Attack readout as named state; `walk` to an edge exit stalls at
the wall (fall back to `nav --leave`); pause ignored ~30 ticks after the shop; fight can't see a hit already in flight.

**Leg 10 accepted** (2026-12-07): `tests/scenarios/leg-10-zephyr` (from `leg-09-town-zephyr`, 32,739 f): world map refills hp (4 → 52) f15052
→ town → save f15248 = **`save:eda1a47743de6867`** (newest chain point) → Story Mode (restarts Forest of Miasma, exit open) → Emperor-Bug's
Tomb f16589 → clear f32127 (exit = the fossil's north tip) → The Windmill Bridge (`map` 25) f32699; hp 46 / 52, money 5790. Driver + orchestrator
check PASS, verify MATCH (sem 2cb1d8e8), end frame looked at. `rd save` now refuses a save.dat that is still the run's start save (the
file commits 14 ticks after 'Game Saved'). Gaps: `nav --leave` takes any map change (went forward instead of to the world map) and ignores
`--avoid`; `fight` with no COND walks to unreachable slots (~4k frames wasted); `--magic` fetch misses on the water floor; no height map /
3D view for `nav` (~10 calls to find the fossil exit).

**Leg 11 accepted, split** (2026-12-07): `tests/scenarios/leg-11-zephyr` (from `leg-10-zephyr`, 54,749 f): The Windmill Bridge east lower
route → clear f52272 (`clear` 2, windmill door `door25`) → Engine Room (`map` 26) f54709; split past 50k. End **hp 23 / 52**, money 5990, 0
stones. Hidden chest voided (`bridge_under`). Driver + orchestrator check PASS, verify MATCH (sem 53eb36ac), f54749 looked at. Gaps: `nav --y`
can't find stair climbs between levels (60–100 s timeouts; `search --score py` found them in ~20 s); `fight` chase walks off ledges into pits
(−3 hp each); `fight` reports found on searches that kill nothing (~25–30 s per 120–210 hp kill); `pool obj` lists stones fallen into the void
(y ≈ −2000) and `chase` goes for them; obj kinds 88 / 107 / 116 unknown.

**Leg 12 accepted, split** (2026-12-08): `tests/scenarios/leg-12-zephyr` (from `leg-11-zephyr`, 83,420 f): Engine Room → type 25 → hidden
chest → **Hallowed Charm** equipped (row 2, M-Def 10 → 55; eyeball hit 30 → 16) → clear f82751 → The Tempest (`map` 27) f83380. End **hp 43 /
52**, money 6280, 0 stones. Split early: The Tempest clear counts all 41 actors (13 skeletons = 13 magic finishes, giant bomb type 84 1000 hp).
Driver + orchestrator check PASS, verify MATCH (sem 0fb14a7a), f83420 looked at. Gaps: no height / level map (`nav --y` always timed out;
`search --score py` 20–40 s per climb); search / fight paths end mid-air or walk off ledges (--max-drop guards the chase only) — ~3k f lost
to falls; fight's stone fetch retries unreachable stones; `undo` after fight walks its internal rewinds; `scan --at-run` replays from boot
without warning.

**Leg 13 accepted** (2026-12-08): `tests/scenarios/leg-13-tempest` (from `leg-12-zephyr`, 119,196 f): The Tempest cleared (41 actors: 14
skeletons by sword-to-≤45 + 1-stone cast, giant bomb by a red cast from > 25) f118663 → Mountain Summit (`map` 28) f119156. End **hp 47 / 52**,
money 7010, 0 stones. Driver + orchestrator check PASS, verify MATCH (sem 9aed9c82), f119196 looked at. Map 28 code-read (bosses.md). Gaps:
**no height map** (`nav` / `chase` / `fight` can't tell walkway levels apart; 300–1,400 f wasted ×5; the driver rendered floors from the map
mesh `xfile/wind_iseki/4-5maiz.x` in scratch scripts: world = (−x, y, z) after its frame transform, floors = faces with n_y < −0.6); `fight`
doesn't model reviving skeletons (hp refill counts as negative progress, sword downs low-hp skeletons) or bomb death blasts (result read
before the blast); `search --hold` rejects magic kills (slot leaves the pool); `pool obj` lists stones on the void floor at y −157.7 (stage
deathheight −50: use it, not −500); `walk` default tol 1 stalls by rails.

**Mesh floors + mesh-guided nav done** (2026-12-08): `tools/drive/mesh.py` = retail's own `.x` reader + floor query (`docs/findings/map-collision.md`;
357,777 standing ticks / 26 maps, 0 misses; maps 8, 15, 22, 29–44 not yet visited); `rd floor`, `rd heightmap [--level] [--png]`; `rd nav`
plans on a level-aware walk graph (1-unit cells × standable levels; walk / drop / jump edges from measured motion: jump vy0 0.63, apex +3.9)
and follows it (steer, search per failed segment, block + replan). Map 27 entry → x 20..30 column 1180 t / 3.5 s (old: 100 s time-out on the
wrong level; orchestrator re-ran it: identical); map 25 lower → north deck 25 s (old time-out). Open: walls / side collision unported
(play teaches them: 10–30 s of replans on a first run); fight / chase still start with a straight `walk(x, z)` — next: plan with
`to_y = a_y`, `Walk(max_drop=…)`, "no route" = unreachable.

**Leg 14 accepted — Chapter 4 done** (2026-12-08): `tests/scenarios/leg-14-wyvern` (from `leg-13-tempest`, 149,900 f): Wyvern intro f122143 →
horns dead by 2 Meteor Impacts f135690 → reveal → **Soul Pendant** f136284 → body f140918 (`stone_cap` 4) → Ch5 story → town → saved f149860
= **`save:2fd5b0f0cbd3f725`** (newest chain point; orchestrator loaded it: town, control, hp 52). Driver + orchestrator check PASS (6 steps),
verify MATCH (sem b8142a76), f149900 / f135700 looked at. Boss numbers: bosses.md [RD leg14]. Gaps: `fight` / `chase` / `walk --avoid` stop
with a hit already in flight (chase kept a 31-hp hit on `--avoid`); `fight` can't spare a non-target actor (body hit while swording horns);
no "where will actor X be at tick T" helper; `boss_hp` is wired to 0x9dbe618 (map 28 uses 0x9dbe72c: `wy_hp`); `rd walk -5 3` needs `--`.

**Leg 15 accepted** (2026-12-08): `tests/scenarios/leg-15-town-ch5` (from `save:2fd5b0f0cbd3f725`, 1,562 f): Ch5 town prep — max hp only from
Ferromin, shop prices double per buy → sold Music Box, FX + R + FX (52 → 96), Popular Charm; equipped Soul Pendant (one full revival per
dungeon trip) / Hallowed / Popular / Silver Gauntlet (Def 13, M-Def 90) → saved = **`save:17667fb639ba7290`** (newest chain point). Driver +
orchestrator check PASS, verify MATCH (sem 73004541), f1562 looked at. Code facts → mechanics.md [RD leg15]. Gaps: no "wait until the menu
takes input" helper (A dropped during slides); `save_step` also counts on the Equipment menu; `def` can't be a var name; shop exits not in
exits.json. Tools since leg 14: look-ahead `--look 30`, mesh chase / fight, `fight --spare`, events per map (96 sampled); full corpus
--check wine headless 22/22 PASS after the rhost change.

**Leg 16 accepted, split** (2026-12-08): `tests/scenarios/leg-16-palace` (from `save:17667fb639ba7290`, 40,275 f): Path to the Palace (map 31)
clear f13483 → Crystal Hall (32): crystals by unlocked Fire Ball → barrel → **Darkness Crystal** f27552 → clear f39289 → Sealed Door (33)
f40235; hp 92 / 96, money 1730. Split at 40k (no new save). Driver + orchestrator check PASS, verify MATCH (sem 90eb9dbf), f27560 / f40275
looked at. Gaps: savestate pool exhausted mid-fight → `fight` looped ~300 zero-second searches silently; `nav` failed on a flat floor where
`walk --no-nav` worked; no "kill from ≥ R" for death-blast enemies (`--magic` only casts 1 stone); no aim helper for unlocked shots at props.

**Leg 17 accepted** (2026-12-08): `tests/scenarios/leg-17-door` (from `leg-16-palace`, 73,699 f): Sealed Door cleared (3 crown slimes 2500 hp)
f64908 → door event (harmless) → revisit → **Rocket Glove** f69923 → town, equipped (Atk 124, Def 13, M-Def 55) → saved = **`save:f831ca37a6967151`**
(newest chain point, before the final run). Driver + orchestrator check PASS (7 steps), verify MATCH (sem 3100e375), f69923 / f73699 looked
at. `fight --stones 3` (Meteor Impact) worked first try. Gaps: cast lines print no damage; `--keep-away` cast failed where a plain lock-on
search found the kill; fight never picks up sword-hit stones outside --magic; default --chunk 12 poor vs 2500 hp; "N killed of M" counts
non-target kills; chase to a stone backs off on look-ahead before A; no stat-row decoder (`dword_524A00`).

**Leg 18 accepted** (2026-12-08): `tests/scenarios/leg-18-silhouette` (from `save:f831ca37a6967151`, 17,658 f): final run → map 37 story →
**Shadow Elise beaten** f16398 (riddle: hit by her 3 spell kinds → **Ferromin R**, max hp 112) → The Showdown (map 35) f17618, hp 112 / 112,
**Soul Pendant revival unspent**. Driver + orchestrator check PASS (6 steps), verify MATCH (sem 6f211f3c), f9580 / f17658 looked at. Gaps:
`fight` counts shared-hp actors' damage twice (breaks --chunk); no "skip an armored target" option; no post-kill check through an
input-locked phase (lingering trails); `chase --pool obj` mid-jump says "no standable node"; `--hp-floor N` stops at once when hp == N.

★ **Next: leg 19 — The Showdown + The Last Battle + ending** (from `leg-18-silhouette`, map 35 intro, hp 112 / 112, stones red + yellow held,
revival unspent): read `sub_455F70` (phases 0–7, hands, summon, enrage, rod chest) and the last form; ⚠ the scripted Attack prompt at the end.

(Leg 1 task as briefed, for history:) task `tools/drive/tasks/leg-01-plains.md` (`docs/game/walkthrough.md` §0 + Ch1 town): file the meadow tutorial → Tutorials 1–3 → first
town as a scenario chain. Still open for it: a default `rd search` cell for the field (`(int(px//4), int(pz//4),
map)` worked as a probe); see `hp` drop (first hit) to validate it; name the overlay flags as legs open them;
stat offsets +0x10..+0x20 (leads); dialogue names (`dialogue.md`) into `vars.json`.

Then 0.8 (gates skeleton), 0.9 (retail_data / sysapi / call gates / first replace hook), 0.10
(standalone skeleton), 0.11 (`docs/game/` + leg 1).

## Open questions
- Is `locdatas.bin` a second index (localisation overlay?) — read by which fn?
- Opening movie `chan_op.wmv` plays after 3960 ticks of title idle (`title-flow.md`): not yet run under
  rhost (DirectShow; openrecet has the pattern). A scenario that idles there will exercise it.
- Enter key also sets `dword_9E6F6DC = 28` in the pad poll: who reads it? (a mask-only replay skips it)
- Windows: the real `IDirect3D8::CreateDevice` faults inside d3d8 (eip 0, E_FAIL) at f0, so far only in r0 of
  the first batch after staging a new binary (5 of ~60 runs); serializing CreateDevice did not stop it.
  `rhost.py` now reruns such runs (`[infra: …]`). Root cause open (first launch of a new exe: AV scan /
  shader cache?); a warm-up run after `stage` would test it.
- Windows real **fb ±1 LSB flake**: leg-03a f45050 (spell flash after the Grand Staircase clear), 17 px on the HUD stone icon / corner
  differ run to run with identical `state_sem` → the cumulative fb chain splits (corpus `--check --target win` fails intermittently,
  old build too). GPU/driver rasterisation, not retail state. Owner 2026-12-06: the Windows GPU was locked to the 2nd-lowest point of its
  clock curve, now unlocked — watch the next `corpus --check --target win` runs before changing the fb gate (options then: sample-only
  fb, per-frame tolerance).
- D3DX blit filter real vs headless (freed codec +0x2c: real no-dither table `0x534238`, headless dither `0x5342b8`): rh_dev answers a
  texture query differently from the reference adapter (behaviour lead; no longer in state).

## Human queue (ranked by what it unblocks)
- (none)

## Owner decisions
- 2026-12-06: rhost heap **zeroes every allocation** (policy (a): undefined reads see 0; `engine-quirks.md` #6).
- 2026-12-06: drivers (and the orchestrator) may drive the game on the Windows box as needed (`RD_HOST=win`).
- 2026-12-05: CPUID pin stays the **unified MMX-only path** (D3DX8 x87 / MMX on every host,
  `tools/rhost/rh_pin.c`); an SSE-path reference can be added later as a second pin profile.
- 2026-12-06: navigation in the driver is fixed **before** leg 4.
- 2026-12-06: repo public (`Francesco149/chantelise-foss`) + Pages showcase live (old-school, information-dense design; owner).
- 2026-12-05: the GitHub repo + Pages showcase go **public once at least a couple of legs are played**
  (then: create `Francesco149/chantelise-foss`, push, Pages source "GitHub Actions"; small JPEG frames
  from agent runs on the site, clips as release assets). Until then local only.
