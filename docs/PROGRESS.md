# PROGRESS — append-only changelog

## 2026-12-05 — repo founded
- Exe identity; SteamStub 2.1 unpacked by `tools/setup/unsteamstub21.py` (Steamless crashes);
  unpacked exe boots to the title under wine without Steam.
- IDA 9.4 export via forked DE tooling (`C:\chf-ida`): Chantelise 2334 fns, Recettear reference
  3547 fns, 0 decompile failures.
- Crosswalk: 1,246 exact + 86 fuzzy/graph twins; static libraries ~100 % shared, game code 24 % of
  bytes with a Recettear twin (3 % byte-identical) (`docs/findings/engine-overlap.md`).
- Archive format = Recettear's (952 entries, openrecet extractor unchanged).
- Methodology carried over from openrecet / OpenSummoners / DioramaEngine (`docs/plans/phase0-foundation.md`).

## 2026-12-05 — KB pack + rhost fork (Phase 0 steps 0.5, 0.6)
- `tools/ida/gen_knowledge.py`: openrecet port names (provenance comments + tagged call sites +
  ENGINE-MAP) through the crosswalk → 55 named Chantelise fns, 1,332 lead comments; fresh `--kb` export.
- `tools/rhost/` forked from openrecet: Chantelise VAs (pacer `0x4661a0` as the tick hook, clock
  `0x465f30` ×3 sites, pad poll `0x465850`), image layout, `rh_pin.c` (CPUID / OS / registry / metrics /
  GetProcAddress / desktop mode), lean `rhost.py` (build / stage / install-runner / run / det / diff /
  prune). `det boot` PASS: Windows 8 runs → `7e0d39421fc615e9`, wine 4 runs → `fc456d1c01885336`.
- `--headless` boots Chantelise unchanged (fake D3D8 / DirectMusic / DirectShow / DInput); with the
  Windows path layout under wine (`drive_c/chf-rhost` links) and a fixed GetProcAddress thunk page,
  Windows ≡ wine headless `state_sem` (`690781ae68c11781` at f600). `--snap-test 200:500:3` PASS.

## 2026-12-05 — `rd` fork (Phase 0 step 0.7)
- `./rd` + `tools/drive/drive.py` forked from openrecet (hosts wine / win, `C:\chf-rhost\runs\drive`, mutex
  `Global\chf-rhost-admit`); Recettear-only features dropped (`tools/drive/README.md` "Not yet"); `rhost.py` gained
  the `RH.*` helpers (ini overrides, `@fresh`, admission, headless prefix, staging, `replay_args`).
- Fresh → title text → slot picker → prologue (C held) → field dialogue at f1401; `rd verify` MATCH (sem
  a91677c21fd30b8d, dev fa713e0afe6cccf0); filed as `title-newgame-rd`, `det` PASS (wine headless ×2).
- `vars.json`: 14 title / input / prologue names, each read live at its documented value.
- Held bits 0x1 / 0x2 = right / left (Options page live + the poll's joystick map), not left / right.

## 2026-12-06..08 — campaign legs 1–19 (agents played the game to the credits)
Archived verbatim from FRONT (acceptance paragraphs in order; leg 19 stays in FRONT's summary).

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

(Leg 1 task as briefed, for history:) task `tools/drive/tasks/leg-01-plains.md` (`docs/game/walkthrough.md` §0 + Ch1 town): file the meadow tutorial → Tutorials 1–3 → first
town as a scenario chain. Still open for it: a default `rd search` cell for the field (`(int(px//4), int(pz//4),
map)` worked as a probe); see `hp` drop (first hit) to validate it; name the overlay flags as legs open them;
stat offsets +0x10..+0x20 (leads); dialogue names (`dialogue.md`) into `vars.json`.

## 2026-12-08 — Phase 0.9: the port starts (first replace hooks, call gates) + 0.10 standalone skeleton / survey
- `src/` (built into rhost with `-DCHF_RHOST`): `retail_data.h` (DE's `RETAIL_GLOBAL` / `RETAIL_STATIC`: the name IS the retail VA under
  rhost; `build.sh` defines the `__rva_` symbols), `sysapi.h`; ports `crt.c` (`FUN_004c2900` rand), `rng.c` (`FUN_0045d550` rand01, st0),
  `app.c` (`FUN_00466030` the logic step), `pacer.c` (`FUN_004661a0` the frame pacer + `0x465fb0` `0x465fc0` `0x465ff0` `0x466020`
  `0x466040` `0x466070` `0x4660a0` `0x466120` `0x457d20`). Host tests `tests/host` (rand = retail's logged sequence from seed 1).
- `tools/rhost/rh_hooks.c` rewritten on DE's stack-neutral trampoline (pre / post / rep, pops, `fret`) + retail call gates (one pointer per
  call site; the callee at retail's ESP; `gate_to(va)` = rhost's own redirect or a hook stub, recorded by `redirect_calls`, so the gates
  work in the survey / standalone too); full-state shadow split into `rh_fs_pre` / `rh_fs_post`. Two trampoline bugs found on the way:
  a hook on a loader worker's stack (the 8-slot shuffle `0x41b760` draws `j__rand` in a loader) stayed on that stack and the post stub's
  call landed on the dead return slot → EAX = the return address (fix: workers get their own hook stack, stays move 0x40 down);
  `hook_leave` popped its frame before `post`, so a hook nested in the port's re-run clobbered it (fix: post on a copy).
- `rhost.py corpus --check --verify` (VERIFY_HOOKS shadowed) / `--hybrid` (HYBRID_HOOKS replaced) vs the pure blessing;
  `tools/ida/spdelta.py` (forked from DE: ESP depth at each call site).
- Evidence (wine headless, all 27 scenarios = the whole game, 2,757,314 frames):
  `rhost shadow: rand 12,943,333 calls / rand01 8,949,333 / 27 scenarios, 0 divergences; replace: corpus --check --hybrid 27/27 PASS`
  (rand + rand01 + step + pacer + leaves replaced: pacer 2,757,314 ticks, rand 3,988,464, rand01 8,936,783, dbg_text_put 58,902,866).
  Step full-state shadow: a re-run that recreated a loader thread split title-newgame-rd (`0x9dc0dd0` = ThreadId 0x1003 → 0x1004: host
  state no snapshot rolls back) → such calls are skipped now. Final build, `corpus --check --verify` 27/27 PASS: rand 12,943,332,
  rand01 8,949,333, pace_acc / pace_mark / load_meter 2,757,314 each, dbg_text_put 75,517,389, step 4,581 full-state compares (1 skipped),
  0 divergences; `--hybrid` 27/27 PASS on wine headless and on the Windows box headless (`--target win --headless`).
- 0.10: `--standalone` (data-only map: `.text` INT3 + the replace hooks' entry `jmp`s; sealed + `standalone_audit.txt`): audit OK,
  first hit = the CRT entry `0x4c2ec9` at f0. `--standalone-survey` + `rhost.py standalone-survey` → `$CHF_EPHE/standalone/worklist.tsv`
  (title-newgame + intro-event: 838 retail fns reached, frontier `0x47b790` / `0x459170` (the step's gates), `start`, the pacer, the
  loader entry `0x458880`); survey runs end = pure.
- Whole-corpus survey (27 scenarios, wine headless, hybrid set replaced): **1,148 / 2,330 retail functions reached** (552,065 bytes; game
  code < 0x478c50: 666). Frontier (7): `0x47b790` audio + `0x459170` scene update (the step's gates), `0x45a180` render (the pacer's
  gate), CRT `start` 0x4c2ec9, the loader thread entries `0x458880` / `0x4589b0` / `0x458960` (rhost's thread wrapper calls them).
- `tools/ida/spdelta.py` now takes imports' real stdcall pops (`gen_import_pops.sh` → `import_pops.tsv` from the mingw import libs):
  the inference had read CRT start's register saves as GetVersion's arguments and WinMain's 4 pushes as GetModuleHandleA's.

## 2026-12-08 (2) — standalone loop, batch 1: the step's callees + the loader thread entries
- Ported (`src/scene.c` `FUN_00459170` scene update: input edges, debug cell editor, restart / pause / title / warp requests, the scene
  dispatcher; `src/audio.c` `FUN_0047b790` audio update: SE requests, bgm fade-out (inline `fcos`: `src/x87.h`), volume ramp, debug rows
  14..16, the per-scene / per-map / event / boss bgm pick; `src/loader.c` thread entries `FUN_00458880` / `FUN_004589b0` / `FUN_00458960`).
  `sysapi` + `CloseHandle`. Gates: one per function (scene: every site at depth 0xc; audio 0x110, the third sprintf 0x12c, buffer entry
  − 0x100; loaders on the worker's stack). rhost rows: `jsite` (the step's tail `jmp` 0x46603a → audio) and `entry` (thread entries:
  no call sites → a `jmp` at the VA). Host test `test_scene` (edges / autorepeat).
- Finding (port vs doc): autorepeat fires 13 ticks after the press, then every 5 (timer 12 → 0 fires, reloads 4), not "every 4 after 12"
  (`title-flow.md` corrected).
- Evidence (wine headless, 27 scenarios, 2,757,314 frames): `rhost shadow: scene 4,586 / audio 4,586 full-state compares (@600; 27 skipped:
  nested / thread-creating) / 27 scenarios, 0 divergences; replace: corpus --check --hybrid 27/27 PASS` (13 hooks replaced: scene + audio
  2,757,314 calls each, loader_scene 255, loader_event 260, loader_map 169); `--verify` 27/27 PASS.
- Re-survey after batch 1 (27 scenarios, wine headless, 13 hooks replaced): 1,143 retail fns reached (547,773 bytes; game code 662),
  **frontier 50** (the new gates' callees; top by size: title `0x47c650`, field tick `0x440890`, `0x460750`, `0x437740`, render
  `0x45a180`, `0x4064a0`, `0x4612c0`, SE play `0x47c1e0`, …; CRT `start`). Two entries list a `port` caller kind (`0x437690`,
  `0x4405d0`) though no port code calls them directly: check the survey's caller classification before trusting the kind.

## 2026-12-08 (3) — standalone loop, batch 2: the scene update's small callees
- Ported (14 retail fns): fade `FUN_00458630` tick / `FUN_00458830` done / `FUN_00458680` close / `FUN_00458790` open (`src/fade.c`: phase,
  counter, the 10 × 10 grid; close's 30 back-steps round through a float store each, as retail's fld / fsub / fstp); `FUN_00458870` busy +
  `FUN_00458e80` timers (`src/scene.c`); loader starts `FUN_00458b10` / `FUN_00458c40` (`src/loader.c`, `sysapi` + `CreateThread`, start =
  the entry's VA); `FUN_00440690` field tick, `FUN_004076a0` bubble timers, `FUN_00447490`, `FUN_0045fff0` (`src/field.c`); `FUN_004664c0`
  glyph-cache ageing + debug rows (`src/font.c`); `FUN_0047c610` title bgm pick (`src/title.c`). One shared gate `src/gate.h` (rhost:
  `G_SITES` site → fn VA + ESP offset, a context per fn VA) and one generic row (`run_gen` / `post_gen`). Host test `test_fade`.
- Replace only: `load_start` (CreateThread) and `tex_free8` (`0x45e2a0(8)` Releases COM textures: its first shadow re-run released twice →
  game exit at intro-event f1773).
- **rhost fix** (`rh_state.c`): a full-state shadow could start inside an outer shadow's *port re-run* (`g_fs_live` already 0 there) and
  overwrite the shared `g_pre` / `g_ret` / heap meta: the outer then compared against the inner's mid-call state (verify: scene f29352,
  step f183600, the scene tick `0x9b273ac` off by one). Latent since batch 1 (step and scene both @600 never coincided). Now refused
  (`g_fs_inport`: the inner call is skipped).
- Survey note: the `port` caller kind on `0x437690` / `0x4405d0` = retail tail `jmp`s (0x476fa9, 0x4406a4) inside functions a port gate
  called: the return address is the gate's.
- Evidence (wine headless, 27 scenarios): `rhost shadow: fade_close 552 / fade_open 634 / scene_busy 873 / evt_447490 255 (19 skipped: nested)
  / fade_done 1,128 (@20) / title_bgm 247 (@20) / field_tick 2,656 (@60) / fade_tick, scene_timers, font_stats ~4,590 + bubble_tick 4,247 (@600)
  full-state compares, 0 divergences; replace: corpus --check --hybrid 27/27 PASS` (27 hooks; fade_tick 2,757,145 calls, font_stats / scene
  2,757,314, bubble_tick 2,547,754, load_start 424, tex_free8 255); `--verify` 27/27 PASS.
- Re-survey after batch 2: 1,129 retail fns reached (546,542 bytes; game code 649), **frontier 44** (new: the field tick's callees
  `0x40d2e0` `0x43a990` `0x42d050` `0x46dee0` `0x4405d0`, bubble `0x40b0b0`, `0x447400` / `0x46e4a0`, `0x45e2a0`).

## 2026-12-09 — standalone loop, batch 3: the frontier's small functions
- Ported (20 retail fns): `FUN_0040b0b0` timer 0x57ce0c, `FUN_004405d0` the map kind's tick (field_tick's tail jmp: row `jsite`),
  `FUN_00437690` slot reset (tail jmp 0x476fa9), `FUN_0046e4a0` player set (3 floats copied raw) (`src/field.c`); `FUN_00447400` event start,
  `FUN_0045ab70` (`src/event.c`); `FUN_0041b070` / `FUN_0041b0a0` staff roll start / done at 6240 (`src/ending.c`); `FUN_0047c4f0` title menu
  rows by the unlocks (`src/title.c`); `FUN_0047b720` bgm volume (inline `fcos`, COM SetVolume direct; `src/audio.c`); `FUN_0045e2a0` texture
  group free, loaders `FUN_0045f950` title / `FUN_0045f9d0` prologue / `FUN_0045fb20` world map / `FUN_0045fd60` shop / `FUN_0045ff00` status /
  `FUN_0045aa90` event / `FUN_0045fc30` ending (sprintf into retail's frame), `FUN_00461210` release all (thiscall `0x405530`),
  `FUN_00460690` chr swap (`src/assets.c`). Shared gate grows ECX (thiscall) and 2 / 4 / 5-arg forms; loaders' late arg pops = deeper
  `G_SITES` offsets (spdelta depth − 0x14).
- Replace only: `tex_free_group` + the `src/assets.c` loaders (device textures), **`evt_45ab70`** and **`title_menu`**. The first verify
  run shadowed both: state split in 24/27 scenarios with 0 divergences reported (leg-01 first sem split f4800; legs 09+ at f600; 8 runs
  timed out off their script). Bisect (one run per new shadow hook, leg-01 to f4800, then leg-09 to f600) named `evt_45ab70`, then
  `title_menu`. Cause: host handles a full-state snapshot cannot roll back (the port's re-run takes the next one): `0x45ad60` →
  `0x405e60` CreateFont + `0x45c6e0` fopen of the event script; `0x47c4f0` → `0x4648b0` fopen("save.dat"). Rule: a shadowed fn must
  not reach CreateFont / fopen / CreateThread / COM creation. **rhost fix**: `pre_fs` also records `rh_handles_next()` (+1 per CreateFile);
  a shadowed call that opened a handle drops its snapshot as skipped, like a thread (`host_effects`). Checked: a scratch build with
  `title_menu` shadowed again → `skipped=1`, leg-09 f600 sem = pure `934ed5a605915e13`. GDI objects (CreateFont) are still not seen.
- Evidence (wine headless, 27 scenarios): `rhost shadow: timer_57ce0c 4,202 / field_kind 17,899 / bgm_volume 305 / player_set 148 / slot_reset
  113 / staff_done 603 / staff_start 1 full-state compares (skipped excluded) / 27 scenarios, 0 divergences; replace: corpus --check
  --hybrid 27/27 PASS` (47 hooks; field_kind 2,706,640 calls, timer_57ce0c 2,547,754, bgm_volume 6,384, tex_free_group 749, load_event /
  evt_45ab70 260, tex_release_all 243, the loaders 1..55 each); `--verify` 27/27 PASS = 19 in one run + the 8 long legs (04b..08b)
  re-run: the default 1800 s wine cap had cut them at ~115k f with no sem split (`field_kind` @60 doubled the compares: now @600; re-run
  with `--wine-timeout 5400`, final build). `evt_start`: all 260 calls create the event loader thread → skipped (replace-verified only).
- Re-survey after batch 3: 1,109 retail fns reached (543,848 bytes; game code 631), **frontier 40** (new: the boss ticks `0x43f270`
  `0x43f8d0` `0x43fe70` `0x4401f0` `0x43fc60`, `0x46e070`, `0x45e2e0` read_asset, `0x45ad60`, `0x458b40`, `0x479030`, `0x430740`,
  `0x4648b0`, `0x45e690`, `0x45e260`, `0x405530`, `0x406310`).

## 2026-12-10 — standalone loop, batches 4 + 5: the frontier's leads and the boss-end ticks
- Ported (46 retail fns; per-row list: `tools/rhost/README.md` "batch 4" / "batch 5"). 4: save.dat load / validate / fresh slot (`src/save.c`),
  the D3DX font makers (`src/font.c`), `read_asset` + the live texture table (`src/assets.c`), model free (`src/xfile.c`), event open / reset
  (`src/event.c`), equip effects + item bonus (`src/field.c`), bgm play (`src/audio.c`), the .wma / movie poll (`src/movie.c`), the status-window
  request (`src/scene.c`). 5: the six boss-end ticks behind `field_kind_tick` + their leaves (`src/boss.c`), SE request / play, map warp,
  speech bubble close, spent stones back, field unload. COM calls through `src/com.h`.
- **`boss_end_47` (`FUN_0043f620`) is ported but unverified**: 0 calls in every scenario (no leg ends a boss on a kind-47 map).
- **Coverage hole closed:** `font_make` (`0x405e60`) had 0 calls in the corpus (canonical ini: `fontmode1 = fontmode2 = 0`), so its 27/27 meant
  nothing. New scenarios `intro-event-font1` / `-font2` (trace `ini` op): 1,095 calls in font1. Their first split = two things outside the
  port: the DIB pointers of the font objects (they move with any hook, `replace:rand` alone) and the `lfFaceName` tail (`UNDEF_READ`,
  quirk 8), masked per scenario. wine real: hybrid fb chain = pure in both, but `state_sem` differs: 5 device pointers inside the font objects
  (`0x50000c14` `c20` `c40` `d1c` `e38`, font1 dumps f0 / f1), moved by `replace:rand` alone too; not masked, so `--hybrid --target wine`
  (real) FAILs on these two. Windows blessings: not done.
- **rhost fixes:** (1) `compared` counted skipped calls: nested rows (`equip_update` in `slot_reset`, `save_slot_fresh` in `save_validate`)
  read as verified with 0 real compares; now excluded. (2) `item_bonus` writes through a pointer to its caller's stack, outside a full-state
  shadow: the re-run added the bonus twice (leg-04 / 04b split at f81600, 0 divergences reported; found by one run per new hook + a
  `replace:rand` control). It has its own pre / post now. (3) a full-state row thins to every 600th call after 400 compares
  (`bubble_set_750` @1 = a call per frame: ~3 fps).
- Evidence (wine headless): `rhost shadow: item_bonus 99,945 / movie_poll 9,172 / se_request 7,779 / se_request2 8,031 / boss_end_15 2,096, _8
  1,010, _23 424, _31 411, _38 286 / bubble_close 1,227 / bubble_set_750 366 / cam_shake 285 / evt_reset 262 / flash 252 / menu_hand_set 224 /
  map_warp 169 / stones_back 156 / tex_link 91 / save_validate 59 / map_by_kind 58 / pause_begin 53 / pause_release 49 / equip_update 49 /
  bubble_set_730 18 real compares / 29 scenarios, 0 divergences; save_slot_fresh 12 (shadowed alone, 4 scenarios); replace: corpus --check
  --hybrid 27/27 PASS + the font scenarios 2/2`; `--verify` 29/29 PASS (~95 min at `-j 10`).
- **Survey fixes:** (1) `model_release_meshes`' only call site (0x405533) lies inside `0x405530`'s 5-byte entry thunk → "no call sites" FATAL in
  all 29 runs, and the tool re-ranked batch 3's kept data with exit 0: the thunk now counts as the way in, and any failed run stops the
  survey without touching `worklist.tsv`. (2) a trap stops recording callers at the cap (1000 a run), so a hot callee could miss its gate
  caller (`sprintf`, `operator delete`, `0x42d220`, `0x46c7d0`): the gates' callees in `src/` are merged in statically (kind `src`).
  Earlier frontier counts (50 / 44 / 40) were made without (2): not directly comparable.
- Re-survey after batch 5 (29 scenarios, all runs clean): 1,102 retail fns reached (541,328 bytes; game code 596, was 631), **frontier 43**
  (35 by the old count; now includes CRT stdio / heap, `0x430070` data_stream_read, D3DX `0x49459b` `0x489e66` `0x4949ab`). Gate callees no
  scenario reaches: `0x40b550` `0x40b6d0` `0x430df0` `0x430e20` `0x45ab90` `0x45fb00` `0x45fbd0` `0x45fdf0` `0x47de90` `0x47dec0`.

## 2026-12-10 (2) — standalone loop, batches 6 + 7: the actor / player ticks, field load, archive read, pause menu, world map
- Ported (19 retail fns; per-row list: `tools/rhost/README.md` "batch 6" / "batch 7"). 6: the 128-actor loop, the player's tail (gravity, Chante
  follows), animation set / step (`src/actor.c`), bubble open, pause-menu init + shop list (`src/menu.c`), the staff-roll tick, the field's full
  load, the archive read (`src/archive.c`), `font_create`, the frame-tree free, two map tables' resets. 7: world-map init / tick (`src/worldmap.c`),
  the pause-menu tick, the prologue tick, the debug font menu.
- **`font_create` split both font scenarios** (f0, then f600): the `lfFaceName` tail in the font object (quirk 8, `UNDEF_READ`) is what GDI and the
  old font's Release leave below ESP on the game's stack; the port called them on the hook stack. Both now run at retail's ESP (GDI through
  gated IAT slots, Release through its own gate site): = the pure blessing, no mask added.
- **rhost:** a shadowed call that makes / frees a fake-device block is dropped as `skipped` (`rh_dev_events`, `--headless`): a re-run would
  Release the object twice. `corpus` flags a shadow row with calls but 0 compares `[NOT VERIFIED]`: the full gate had passed `prologue_tick`
  with 0 compares (`@600`, ≤ 233 calls a run); now `@20`.
- Evidence (wine headless): `rhost shadow: anim_set 683,292 / anim_step 191,669 / bubble_open 1,978 / staff_roll_tick 392 / actors_tick 255 /
  player_tail 255 / pause_menu_tick 157 / worldmap_tick 89 / map_tables_reset 82 / _reset2 82 / worldmap_init 55 / pause_menu_init 53 /
  shop_list_refresh 29 real compares / 29 scenarios, 0 divergences; prologue_tick 66 (shadowed alone, 6 scenarios); replace: corpus --check
  --hybrid 29/29 PASS` (data_stream_read 20,409 calls, font_create 1,095, tree_free 812, field_load 102); `--verify` 29/29 PASS.
- **Ported but unverified:** the extra prologue's half of `prologue_tick` (`0x9b2741c` = 2: a cleared game's new game); `font_debug_menu` past its
  early-out (unreachable in retail, quirk 12); the pause menu's rows 3 / 6 / 7 and the world map's place 8 (their callees `0x468b30` `0x468fd0`
  `0x468e10` / `0x477430` `0x477510` `0x479060` are reached by no scenario).
- Re-survey (29 scenarios): 1,083 retail fns reached (532,989 bytes; game code 578, was 596), **frontier 55** (was 43: the larger fns' callees).

## 2026-12-17 — standalone loop, batch 8: menu pages, event tick, archive decoders, actor bodies; two port-wide x87 / aliasing fixes
- Ported (34 retail fns; per-row list: `tools/rhost/README.md` "batch 8"): small timers / resets / texture frees, the yes / no prompt, the menu
  hands, the pause menu's rows + equip page, item stacks, shop stock, world-map input, the event scene's tick, `save_commit`, model load / free,
  the two archive decoders (LZ77, 12-bit LZW), and the actors: move, think (AI dispatch), die, clip clocks, the map's ambient effects.
- **Build flags, all port code** (`build.sh`): (1) `-fno-strict-aliasing`: gcc moved a float load over the int 0 just stored in the same field
  (`actor_move`, landing: vy stayed -0.049). (2) `-ffloat-store`: after storing a float gcc went on with the unrounded st0, retail reloads it
  (1 ulp in x, leg-02). `-fexcess-precision=standard` was tried first and is wrong here: it keeps float literals unrounded as well
  (`0.98f` became an 80-bit constant), 26 of 29 scenarios split.
- rhost: hook / context nesting limits 64 / 32 → 1024 (`frame_free` recurses per model frame; boss models passed 64: FATAL in 7 legs).
- Evidence (wine headless, final build): `replace: corpus --check --hybrid 29/29 PASS` (actor_move 10,359,461 calls, frame_free 35,501,
  lz_decode 20,369, model_load 1,101, shuffle 116, save_commit 26); `rhost shadow: corpus --check --verify 29/29 PASS, 0 divergences`:
  real compares actors_clips 4,273 / player_map_effects 4,273 / actor_think 3,433 / actor_move 3,413 / evt_tick 2,737 / actor_die 2,317 /
  ask_tick 536 / lz_decode 392 / menu_hand_tick 367 / pause_rows_tick 67 / equip_page_tick 58 / worldmap_place_input 51 / worldmap_door_input
  42 / lzw_decode 40. Nested rows shadowed alone (6 scenarios, 0 divergences): lzw_bits 240, lzw_expand 240, worldmap_is_open 14, ask_reset 6,
  shop_stock 6.
- **Not measured:** which actor kinds the compared `actor_think` / `actor_die` calls cover (both are per-kind tables: a kind the corpus never
  meets is ported, unverified). Pause rows 3 / 6 / 7 still have no scenario.
- Re-survey (29 scenarios): 1,049 retail fns reached (515,076 bytes; game code 550, was 578), **frontier 106** (was 55: the event script's
  ~25 command handlers `0x45c1xx`..`0x45c6xx` and the per-kind AIs are gate callees now).

## 2026-12-17 (2) — standalone loop, batch 9: the event script (commands + parser), the ground query, the first enemy AIs
- Ported (48 retail fns; per-row list: `tools/rhost/README.md` "batch 9"): the 29 script commands `0x45c140`..`0x45c6b0`, the script parser, its prefix
  compare, the ground query + mesh select (`src/ground.c`), five AIs, turn-to-player and the model clip cross-fade (`src/ai.c`), drops, pickups, kill
  counters, the freeze counter, a model's render state + projection. Script language -> `docs/findings/dialogue.md`; quirks 13, 14.
- IDA made no functions of three commands (`0x45c300` `0x45c350` `0x45c560`): the survey cannot count such code.
- rhost: shadow of functions reached through pointers only (`steal`: an entry detour), `hook-row` coverage lines, float-returning gates, `--hook-after F`.
- Evidence (wine headless): `replace: corpus --check --hybrid 29/29 PASS` (ground_at 22,676,637 calls, ai_hopper 1,878,787, evt_cmds 98,846, evt_parse 262);
  `rhost shadow: corpus --verify`, 0 divergences in all 29: 24 in full, 5 (leg-05c .. leg-08b) with `--hook-after 181000`: the full run cut them at the
  5400 s limit near f211900 (denser sampling + a survey on the same CPU); leg-05b verified the same recording up to there (traces equal to f181357).
  Compares so far over both runs: ground_at 709,023, evt_cmds 25,975, turn_to_player 9,270, ai_hopper 5,777, ai_426f60 2,918, ai_41c5f0 2,777, model_clip 2,293,
  ai_427190 1,906, ai_427130 911, scene_freeze 896, kill_401540 75, kill_4011a0 6.
- **Not verified:** `0x45c170` (`windowset:`, in no scenario); `evt_parse`, `model_render_state`, `model_projection` are replace only.
- Re-survey: 1,005 retail fns reached (504,671 bytes; game code 506, was 550), **frontier 71** (was 106).

## 2026-12-19 — standalone loop, batch 10: the wall rays, ten enemy AIs
- Ported (12 retail fns; per-row list: `tools/rhost/README.md` "batch 10"): the two wall rays (`src/ground.c`) and the AIs of 22 actor kinds (`src/ai.c`);
  quirks 15, 16.
- Evidence (wine headless): `replace: corpus --check --hybrid 29/29 PASS` (wall_ray 109,274,732 calls, wall_ray_tiled 21,987,013, the ten AIs 4,099,710).
  `rhost shadow`, 0 divergences so far: 8 legs complete (intro-event x3, leg-01 .. leg-04): wall_ray 92,553 compares, wall_ray_tiled 107,755, ai_426a50 1,071,
  ai_41c470 1,011, ai_425da0 888, ai_41e840 782, ai_41f650 70, ai_427600 19; leg-18 on a build that differed only in how sound calls are gated:
  ai_425fb0 42, ai_41cc80 24, ai_426450 8, ai_41ec20 7.
- **Pending:** the shadow on the other legs (those last four AIs are compared thinly until then); no re-survey yet.
- Tools: `check_gates.py` (gate offsets against the disassembly, in seconds), `tools/job stop`, a stopped corpus takes its wine runs along, `corpus -j N` is
  honoured, two `rhost.py` can stage one new binary at once (they raced on a shared temporary name).

## 2026-12-19 (2) — standalone loop, batches 11 .. 15: effects, shots, spawning, 15 more AIs, the model loader
- Ported (44 retail fns; per-row lists: `tools/rhost/README.md`). 11: the effect spawner (147 kinds), the enemy shots (48 patterns), actor spawning, eleven AIs.
  12: the bosses that run on the stage clock, the golem. 13 .. 15: a model from its .x file to the finished frame tree (shaders, objects, animations, bounds,
  meshes, skinning, textures): what is left of it in retail code is D3DX, d3dxof's thunk and the CRT. Quirks 17, 18.
- Evidence (wine headless): `replace: corpus --check --hybrid 29/29 PASS` (effect_spawn 1,454,115 calls, shots_spawn 93,741, turn_towards 2,507,824, frame_find
  1,155,972,965, xobj_parse 67,635, mesh_load 4,254, texture_load 7,742). `rhost shadow`: 0 divergences on the short legs; **the full pass is done, see (10)** (batches
  10 .. 14 in one run).
- Checked before any run, in seconds: every float literal of a draft against the constants of the retail functions (caught one literal a rounding step off), the
  effect kinds' random draws against a walk of retail's branches (119 kinds, same sequence), gate offsets (`check_gates.py`).
- A function reached only from ported code shows 0 calls in a replace run (its hook sits on retail's call sites): `mesh_init`, `frame_init`, `golem_brood`, ..

## 2026-12-19 (3) — standalone loop, batches 16 .. 21: a map from its files to its tick
- Ported (28 retail fns; per-row list: `tools/rhost/README.md` "batch 16" .. "batch 21"): starting a map and the resets (`src/mapstart.c`), its files, floor mask and
  objects (`src/mapload.c`, `src/mapobj.c`), map meshes (`src/xfile.c`), the collision build (`src/ground.c`), the field's tick (`src/fieldstep.c`) and eight of the
  parts it calls (`src/fieldsys.c`; the per-map-kind jump table checked entry by entry against the exe's).
- replace: `corpus --check --hybrid` 29/29 PASS (wine headless), one run over all six. shadow: 0 divergences on the short legs; the full corpus pass (39 rows, batches
  15 .. 25) is done, see (10). Replace only: `map_mesh_load`, `map_load`, `chars_used`, `floor_mask`, `collision_load`.
- rhost: the redirect table held 256 VAs, batch 16 passed it ("more than 256 redirected VAs"): 2048. Quirks 19 .. 21.

## 2026-12-19 (4) — standalone loop, batches 22 .. 25: the actors' tick, the bosses
- Ported (12 retail fns; per-row list: `tools/rhost/README.md` "batch 22" .. "batch 25"): the tick over the 128 actors (`src/actorrun.c`: wake range, clips, held parts,
  pushes, falls) and the AIs of the last kinds the corpus reaches (`src/ai.c`: crab, jelly, flying bosses, the pair 63 / 64 and its leader 62, the two-armed 69, the wyvern).
- replace: `corpus --check --hybrid` 29/29 PASS (wine headless; one tree, 26 + 3 scenarios). shadow: 0 divergences on the legs that reach them (4,857 compares);
  the full corpus pass is done, see (10). Quirks 22, 23.
- Parked, no scenario reaches them: the AIs `0x426150` `0x4273a0` `0x425920` `0x41c900`.

## 2026-12-19 (5) — standalone loop, batches 26 .. 29: the title menu, the frame's drawing, hits and drops, overlays, map scripts
- Ported (50 retail fns; `tools/rhost/README.md` "batch 26" .. "batch 29").
- replace: `corpus --check --hybrid` 29/29 PASS (wine headless), one run over all four. shadow: 0 divergences on the short legs (3 for batch 26, 4 each for 27 .. 29).
  **Not compared yet** (0 calls there): 19 of the 22 map kinds, `item_add`, `load_scene_7`, `value_57cde8`, `down_notice`; `load_scene_2` is called but always
  skipped. The full shadow pass is done, see (10). Replace only: `frame_draw`, `shared_textures_load`.
- Found by the shadow: the quad routines (`0x405980`, `0x4058d0`) scale the target rectangle **in place**; a port that reuses its rectangle for a second quad
  draws the second one scaled twice (`staff_draw`, fixed before the gate).
- The full shadow pass over batches 10 .. 14 is done: 29/29 scenarios, 0 divergences.

## 2026-12-19 (6) — standalone loop, batches 30 .. 38: the last map scripts, the quad batch, text, screens
- Ported (68 retail fns; `tools/rhost/README.md` "batch 30" .. "batch 38"). Every map kind's start script is ours now.
- replace: `corpus --check --hybrid` 29/29 PASS (wine headless), one run over all nine. shadow: 0 divergences; the full pass is done, see (10).
- **Batches 36 .. 38 were committed without evidence**: the old 29 scenarios never call their five functions, so the commit messages' "0 divergences" says nothing.
  Made up for by the new scenario `pause-pages` (every page of the story pause menu): shadow, 0 divergences: `window_frame` 148 compares, `menu_page_1` 400,
  `menu_page_2` 163, `menu_page_3` 246. `map_teller_draw` 400
  (scenario `map-teller`: maps, hints, declined, bought, left). **Still unverified** (static checks only): `exchange_draw` (opens at the actor of type 32 in the
  Familiar Forest, `0x4494b0`: needs a side-content leg) and `dbg_draw` (dead in the shipped game: nothing writes its switch `0x9dc0fc8`, quirk 12).
- A drawer called only from inside functions that are compared at every call is never compared itself (nested: skipped): `window_frame` needed a run of its own.
- `worldmap_draw` after the fix: 1,226 compares over the corpus, 0 divergences.
- Port bug found by the shadow alone: `worldmap_draw` read the plates' places with the 136-byte stride of the table beside it (they are 8 apart). The headless
  replaced runs passed: what is drawn does not reach the compared state there. A drawing fn needs its shadow (or `--fb-hash`) before it counts.
- Two hook rows were wrong, not the port: `text_at` and `worldmap_music` return a value retail's callers read, their rows said "ignored". The shadow was silent by
  construction; the first full hybrid split at the end of `intro-event-font2` (a text width kept at `0x57cdac`). Now `check_eax.py`.
- Shadowing the D3DX font path is unsound (GDI state is not rolled back; replaying the font calls did not cure it): such calls are skipped.
  **`text_at` is therefore never compared by a shadow** (it always makes a font): its evidence is the replaced font scenarios (end state = pure, widths included).
- Plain gates to `0x466d00` / `0x4676e0` would have left their st0 on the x87 stack (four calls, caught before a run counted): `check_gates.py` refuses them.

## 2026-12-19 (7) — standalone loop, batches 39 .. 41: the glyph cache, the pause menu and its pages
- Ported (6 retail fns; `tools/rhost/README.md` "batch 39 .. 41").
- replace: `corpus --check --hybrid` 30/30 PASS (wine headless), one run over the three; the glyph cache also alone (ported callers reach it through a gate, so a
  full replaced run still runs retail's copy). shadow, 0 divergences, compares so far: `glyph_get` 3232, `glyph_tga` **never compared**, `pause_menu_draw` 563, `magic_page_draw` 180, `options_page_draw` 262, `fish_page_draw` 241.
- The shadow passes over batches 20 .. 35 lost legs at 16:34 (wine dropped the prefix's `c:` link on a disk event; fixed in `rhost.py`). One thinner pass over all 31
  scenarios with the 152 hooks of batches 15 .. 41 replaces what was left of them: done, see (10).

## 2026-12-19 (8) — standalone loop, batches 42, 43: the last pause menu pages, the map teller's input
- Ported (4 retail fns). The pause menu is ours whole: input, picture, every page.
- replace: `corpus --check --hybrid` 31/31 PASS (wine headless). shadow, 0 divergences, compares: `item_page_draw` 400, `equip_page_draw` 107, `equip_box_draw` 588, `map_teller_tick` 400.
- Re-survey (6 short scenarios): 409 of 888 game functions ported (205 of 494 KB); reached there and still retail: 271 functions, 220 KB, half of it in `0x410f10` (41 KB),
  `0x471280`, `0x43b020`, `0x4079f0`, `0x40d2e0`, `0x4619a0`.

## 2026-12-19 (9) — standalone loop, batches 44, 45: the lists over the world map, the title screen
- Ported (2 retail fns); new scenario `title-pages` (every page of the cleared game's title menu).
- replace: `corpus --check --hybrid` 32/32 PASS (wine headless). shadow, 0 divergences, compares: `map_list_draw` 319, `title_screen_draw` 443.
  Not reached by any scenario: the survival dungeon's records and the other text mode's small pictures in `map_list_draw`.
- Found by the shadow: two format strings swapped between the "no time yet" and "best time" calls. The drafts' static check now compares which string goes to which call.

## 2026-12-19 (10) — the full shadow pass over batches 15 .. 41, and what no run verifies
- `corpus --check` with 152 shadow hooks (frequent ones sampled ten times thinner): 31/31 scenarios PASS, 0 divergences. With the day's other finished shadow runs:
  2,634,918 compares, 202 functions (batches 10 .. 46), 0 divergences.
- **Never called in any scenario (19):** `counter_draw` `dbg_draw` `exchange_draw` `leave_menu_draw` `map_kind_16` `map_kind_24` `map_kind_32` `map_kind_41` `map_kind_42` `map_kind_43` `map_kind_44` `map_kind_45` `map_kind_46` `map_kind_47` `map_kind_9` `slot_336c_clear` `value_5319d4` `worldmap_music` `worldmap_shuffle`.
- **Called, never compared (7; a call that makes a file handle, a thread, a device object or a font is not run twice):** `load_scene_2` `load_scene_7` `map_kind_33` `scene_arrival` `text_at` `timer_57ce0c_reset` `value_57cde8`. Only the replaced runs stand
  behind these.
- Compared fewer than five times: `map_kind_18` `map_kind_1_reset` `map_kind_21` `map_kind_22` `map_kind_23` `map_kind_29` `map_kind_31` `map_kind_35` `map_kind_37` `map_kind_38` `map_kind_39` `map_kind_40` `path_start` `save_place` `speech_reset`.
- What would reach the never-called ones: the practice mode's and the side dungeons' maps (the map kinds), the Familiar Forest (`exchange_draw`), practice mode (`leave_menu_draw`);
  `dbg_draw` is dead code (quirk 12).
- Batch 46, `prologue_draw` `0x467be0` (`src/crawl.c`): shadow 0 divergences over the whole opening (`opening-crawl`, early and late part sampled apart), replaced corpus 33/33
  PASS. Its other branch, the second scenario's crawl (`title-flow.md`), is reached by nothing we have: unverified.
- Batches 47, 48, the shop (`src/shopdraw.c`, `src/shoptick.c`): new scenario `shop` (a whole visit to Aira's: refused, too dear, sold twice, bought, talked, left). shadow, 0 divergences, compares: `shop_draw` 401, `shop_tick` 402,
  `shop_restock` 3, `shop_say` 11, `item_room` 4; replaced corpus 34/34 PASS. The field's shop (kinds 1, 2: goods sold there, things made of them) is reached by no scenario: unverified.
- Batches 49 .. 51, the field frame's drawing (`src/fielddraw.c`, `src/fieldpass.c`, `src/actordraw.c`; 19 fns): shadow, 0 divergences, compares: `field_draw` 32, `map_draw` 451, `map_draw_clear` 451, `light_set` 513,
  `map_material` 2509, `mesh_draw` 425, `sort_pairs` 132, `flat_actors_draw` 451, `sheet_draw` 658, `party_draw` 32, `objects_draw` 777, `actor_model_draw` 34, `in_sight` 3224;
  replaced corpus 34/34 PASS. Unverified: the debug view of the collision triangles (`0x9e6f6cc`), the only caller of `map_parts`.
- Batches 52 .. 56, the rest of the field's passes and model posing (21 fns): shadow, 0 divergences, compares: `water_draw` 840, `sun_draw` 995, `flare_draw` 995, `on_screen` 1008, `shadows_draw` 1011, `actors_draw` 97,
  `drops_draw` 97, `bound_texture` 382, `model_pose` 149, `model_place` 149, `model_show` 149, `parts_show` 614, `frame_matrices` 480; replaced corpus 34/34 PASS. `view_scale` was not compared on its own.
  `actors_draw`: retail leaves the white material's alphas and power unset (stack); the port passes 0, and nothing compares the device's copy. Open: whether a real device shows a difference.
- Batches 57 .. 59, keyframes and meshes, the camera, the pause blur (7 fns): shadow, 0 divergences, compares: `part_pose` 502, `mesh_show` 62, `mesh_plain` 55, `mesh_skinned` 0, `camera_tick` 816, `pause_blur` 1210, `view_made` 63;
  replaced corpus 34/34 PASS.
  Found on the way: retail's `_CIfmod` keeps its last result (`0x9e9ff40`, `0x9e9ff48`) and sets `errno` (`0x9e9feb0`) to EDOM when a track's only key is at tick 0. The first showed in 1 of 173 compares, the second only in the replaced run's sem series
  (frame 2400; the end state agreed). A thinned shadow and an equal end state are not enough for a function that calls the CRT.
- Batches 60 .. 62, event pictures, shader-skinned meshes, small field functions (13 fns): shadow, 0 divergences, compares: `event_draw` 265, `quad_add_whole` 121, `mesh_shaded` 51, `map_talk_tick` 365, `gauge_frame_draw` 51,
  `actor_sighted` 19, `spell_line` 88, `segments_cross` 15, `kept_outside` 481, `aimed_at` 49, `both_sides` 50, `side_of` 40, `shot_thrown` 2; replaced corpus 34/34 PASS.
  Skinned meshes always take the shader path here (`mesh_shaded`): `mesh_skinned` is called by no scenario.
- Batches 63 .. 65, her step, the spells and their shots (5 fns): shadow, 0 divergences, compares: `her_walk` 840, `footing` 409, `spell_cast` 10, `shot_spawn` 640 (every call in three legs; not broken down by kind);
  replaced corpus 34/34 PASS. `lasting_start` (the four spells that stay with her) is called by no leg tried: unverified.
  Retail slip kept in `her_walk`: the second ledge check takes the angle of (x, x) instead of (x, z).
- Batches 66 .. 68, the first map's lessons, the plains, the first ruin's rooms (5 fns): shadow, 0 divergences, compares: `meadow_tick` 668, `meadow_stock` 806, `plains_tick` 825, `ruin_hall_tick` 406, `ruin_gate_tick` 331; replaced corpus 34/34 PASS.
  A first draft had one condition inverted (when the ending starts); 420 thinned compares missed it and the replaced leg split at frame 3600. For a script that acts once, the replaced run is the test; `"--extra=--hook-after N"` then aims the shadow at the spot.
- Batches 69 .. 72, twelve rooms of the later ruins: shadow, 0 divergences, compares: `nest_hall_tick` 864, `nine_marks_tick` 336, `nest_bridge_tick` 416, `far_shore_tick` 436, `garden_tick` 265, `crates_tick` 442, `worm_hall_tick` 417, `ambush_tick` 336, `cloister_tick` 421, `spirit_room_tick` 411, `terraces_tick` 334, `ascent_tick` 400.
- Batches 73 .. 76, the lords' rooms and the palace (13 fns): shadow, 0 divergences, compares: `ledge_path_tick` 762, `stone_lord_tick` 447, `golem_tick` 810, `lord_brood` 446, `lord_beaten` 442, `lord_room_set` 3, `crab_tick` 447, `storm_brood` 430, `tempest_tick` 773, `wyvern_tick` 401, `palace_gate_tick` 741, `shades_tick` 414, `last_stair_tick` 1025; batches 69 .. 79 replaced together: corpus 34/34 PASS.
  The practice rounds (fights against lords from the menu) are read from the code only: no scenario plays one.
  `last_stair_tick`: a `jnz` past the tick-130 block was first read as a return (her height and the view angle are set on every tick): leg 18's shadow (120 calls) could not see it, leg 19 replaced split at f22200. Found by replacing one function at a time up to the split, then `--hook-after`.
- Batch 77, the last fight (1 fn): `showdown_tick` 422 compares, 0 divergences. Batch 78, the field's small parts (41 fns): 0 divergences, compares: `lesson_next` 36, `lesson_talked` 560, `lesson_cleared` 321, `lesson_0` 125, `lesson_1` 151, `lesson_2` 547, `lesson_3` 4658, `lesson_4` 24, `lesson_5` 10, `lesson_6` 667, `lying_taken` 774, `pair_clip` 366, `light_hit` 6, `thrown_tick` 366, `marks_stood` 283, `name_show` 22, `bubble_at` 3404, `bubble_read` 248, `field_9dbe614` 5044, `summon_count` 85, `clear_9e6f6e8` 9, `hidden_4` 1, `hidden_23` 3, `hidden_14_15` 136, `hidden_12` 16, `hidden_44` 168, `clip_to` 188, `jelly_arm` 46, `jelly_struck` 25, `wyvern_struck` 29, `crab_struck` 567, `held_by` 2400, `still_struck` 72, `chest_holds` 7, `lying_put` 4, `found_before` 3, `found_hidden` 1, `warp_arm` 11, `shade_fell` 282, `shop_open` 13, `chest_opened` 10. Batch 79, the town's script: `town_tick` 2640 compares, 0 divergences.
  A corpus job that ends with rc 1 but prints no DIVERGE line (a replaced run's end state) is a failure: the queue's check counts the rc too.
- Batches 80 .. 83 (4 fns): shadow, 0 divergences, compares: `shot_hits` 968, `effect_quads_fill` 1 (no input: one compare is all of it), `effects_tick` 1246, `shots_tick` 1129; replaced corpus 34/34 PASS.
  Retail slip kept in `shot_hits`: the struck crab's push divides x by the blow's length and multiplies z by it.
  And in `shots_tick`: the boulder is pushed off a wall away in x, towards it in z.
- Batch 84, what is drawn over the field: `hud_draw` 1244 compares, 0 divergences; replaced corpus 34/34 PASS; the device hash of a replaced run equals a shadowed one of the same build at all 129 samples of three legs (between builds it differs from frame 0: compare within one build). Not reached by those legs: the practice round's banner and clock, the fishing gauge.
- Batch 85, she herself: `her_tick` 1129 compares, 0 divergences; replaced corpus 34/34 PASS.
- Batch 86, the effects' drawing: `effects_draw` 1244 compares, 0 divergences; replaced corpus 34/34 PASS.
- Batch 87, start-up: the text tables (4 fns, 96 + 190 line compares) and the first 10 start-up functions, 0 divergences; same gate.
- Batch 88, the spine: `WinMain` and its loop, window, device, input, sound start, the 73 constructors (23 fns), replaced; same gate.
- Batch 89, D3DX's matrices: 20 fns, e.g. `mat_mul` 26555851, `mat_inverse` 183627, `vec_normalize` 1364247 compares, 0 divergences; same gate.
- Batch 90: `rhost --probe` (code no scenario reaches) + 5 rare actors, 816 probes, 0 divergences (5 planted bugs: 5 caught). The hash line's `stream=`: every device call, hashed over the run; the first look found one difference in 1.8 M calls, what retail itself leaves unset (`SetMaterial` in `0x4360f0`).
- Batches 91, 92: the draw hash compared over the whole corpus, a pure run against the replaced one: 4646 samples / 34 scenarios, all equal. First look at eight legs: leg 17 differed from f66799: `drops_draw` gave the kind 96 disc alpha 4 t for 4 (t - 32) (48 device calls a frame for 95 frames), committed since batch 52 .. 56 with every state gate passing. **State hashes do not see drawing: a drawing function is verified by the draw hash only.** Left out of the hash because retail takes them from its stack: `SetMaterial`'s alphas and power (`0x4360f0`), the UVs of two bars without height (`0x459a90`).
- Batch 93: 6 fns by `--probe`, 598 probes on leg 1 + 240 fish on leg 7 (where there is water), 0 divergences; 8 planted bugs, 8 caught.
- Batch 94: 13 fns by `--probe`, 850 probes, 0 divergences; 27 planted bugs (three for each of the nine scripts), all caught: the first round caught 12 of 18, because only 12 of the live actors had been switched off and no 'room cleared' branch ran. **Plant bugs per branch: 0 divergences alone does not say the branch ran.** With stubs in place of thread starts, texture frees, map changes: what those do after the call is not covered here.
- Batch 95: kind 29 (4.9 KB) and its five small companions by `--probe`, 702 probes, 0 divergences; 27 planted bugs, each looked for at the state and tick it fires at: 27 caught.
- Batch 96: 15 fns by `--probe`, 670 probes (312 of them on leg 7, by the water), 0 divergences; 26 planted bugs, 26 seen. Not covered: what the stubbed callees do after the call.
- Batch 97: 11 fns, 240 probes, 0 divergences; 26 planted bugs, each switched on alone by a dword of the probe line: 26 caught. **A replay never runs the input poll** (rhost writes the script's masks): made-up devices are its only check; not tried with a real pad. `key_file` is reached by no scenario: checked on made-up files, not yet on one of the game's.
  Retail slips kept: the poll measures the last two key bindings' upper limit by the ninth; `key_file` ends its text one byte past the block.
- Batch 98: 10 fns, 312 probes, 0 divergences; 25 planted bugs, each switched on alone: 25 caught. The fixed pins give one card, so one form of skinned mesh: the other three are checked on made-up objects only, never on a real mesh.
- Batch 99: 5 fns, 87 probes, 0 divergences; 26 planted bugs, each switched on alone: 26 caught. With it the game's own code is ported but for the clock `0x465f30` (rhost's) and compiler leftovers. Never seen on the real thing: a movie, the about box, a pad, the glyph maker's real fonts.
- Batch 100, the library stage's first (`docs/plans/libraries.md`): the MSVC 6 heap, 17 fns, 722 probes on a live heap (1303 blocks, every kind of neighbour; the rare roads, new group, new region, a region let go, by pokes and stand-ins), 0 divergences; 26 planted bugs, each switched on alone: 26 caught. Replaced: every address as retail's.
  rhost bug found by it: a port function entered from library code on a hook stack had its callees put over its handler's own frames (crash in a loader thread).
- Batch 101: the CRT's pure functions (strings, characters, sorting, `splitpath`, time arithmetic), 25 fns: 2,529 probes, 0 divergences; 28 planted bugs, 28 caught. One full gate on both batches: replaced 34/34 PASS, drawing streams equal (4646 samples / 34 scenarios).
- Survey of the whole corpus on batch 99: 432 retail functions still reached (109,967 bytes), **game code 0**; frontier 54, all CRT / D3DX entry points.
- Batch 102: the CRT's numbers (text to double and back, rounding, the control word), 43 fns: 3,989 probes, 0 divergences; 65 planted bugs, 65 caught. Found on the way: retail's rounding does not look at the bit after the rounding bit; a signalling NaN is quieted on the way into `%e`; -0.0 loses its sign.
- Batch 103: `printf`'s and `scanf`'s cores, 17 fns: 1,984 probes, 0 divergences; 67 planted bugs, 66 caught (the last one changes nothing). One full gate on both: replaced 34/34 PASS, drawing streams equal (4646 samples / 34 scenarios).
- rhost: a probe costs two compare passes over the state instead of eight copies; a function that returns in st0 can be probed.
- Batch 104: the CRT's files, from `fopen` down to `ReadFile`, and `time`, 27 fns: 5,357 probes over a made-up system, 0 divergences; 69 planted bugs, 69 caught. Replaced 34/34 PASS, drawing streams equal (4646 samples / 34 scenarios).
- Batch 105: what the CRT sets up before `WinMain` (code page tables, arguments, environment, handles, exit list, time zone), 22 fns: 1,343 probes over a made-up system, 0 divergences; 64 planted bugs, 64 caught. Not probed: the roads into `__amsg_exit`. Replaced 34/34 PASS, drawing streams equal (4646 samples / 34 scenarios).
- Survey after batch 105: 299 retail functions reached (83,115 bytes; was 432), game code 0, frontier 38: the CRT's last 20 (2.5 KB) and D3DX, png, zlib (80 KB).

## 2026-12-22 — what stood in FRONT until now: Phase 0 (12-05 .. 12-08) and batches 1 .. 105, moved whole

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

**Campaign done — the game is finished** (2026-12-06..08): 19 legs (+ splits) played by driver agents inside rhost, from the meadow
tutorial to the credits and the post-game save, every leg `rd check` PASS + `rd verify` MATCH re-run by the orchestrator and blessed ×4
in the corpus (`tests/scenarios/leg-*`; chain saves `save:DIGEST` in `$CHF_EPHE/saves/`, never committed). Leg-by-leg record → `PROGRESS.md`
"campaign legs 1–19". Game knowledge → `docs/game/*` `[RD legNN]` lines; tools grown along the way → `tools/drive/DRIVER.md`.

**Leg 19 accepted — the ending** (2026-12-08): `tests/scenarios/leg-19-showdown` (from `leg-18-silhouette`, 62,941 f): The Showdown
(Archdevil body immune outside a 600-tick window per 4-stone summon; 6 windows) f31617 → The Last Battle (3 Chante shots on Elma's light,
last form by 84 Chante shots) f46413 → scripted final throw (no input read) f47288 → credits f50331 → 'Save your victory data?' Yes → title
with Credits / Event Player / Jukebox unlocked f62430; save = **`save:f110433238e75ecb`** (cleared game). Soul Pendant never spent. Driver +
orchestrator check PASS (9 steps), verify MATCH (sem 473f5da1), f47495 / f56331 / f62941 looked at. Hidden chests left (code-read): The
Showdown = a Darkness Crystal charged hit (stage 38), The Last Battle = all 3 magic circles.

**Open driver-tool gaps** (from legs 11–19, not yet fixed): walls / side collision not in the mesh (first-run replans); `fight` counts
shared-hp actors twice, can't skip armored targets, can't judge a kill through an input-locked phase, misses flying hands at y 6;
`chase --pool obj` can't demand "newest stone = kind K"; no "cast exactly N" action (a partial release once); 598-token expression limit;
trap states (every path hit inside the look-ahead) need manual rewinds; no wait-for-menu-input helper; `scan --at-run` replays from boot.

**0.9 + 0.10 skeleton** (2026-12-08): `src/` port (`retail_data.h` `RETAIL_GLOBAL` / `RETAIL_STATIC` at retail VAs, `sysapi.h`,
first ports: CRT `rand`, `rand01`, the logic step, the frame pacer + its leaves), rhost hooks = DE's stack-neutral trampoline + retail
call gates (`tools/rhost/README.md` "Port hooks"), `rhost.py corpus --check --verify|--hybrid`, `tools/ida/spdelta.py`, host tests
(`tests/host`); `--standalone` (data-only map, INT3 `.text`, audit OK, first hit = CRT `start` 0x4c2ec9) and `standalone-survey` →
`$CHF_EPHE/standalone/worklist.tsv`. Evidence → `PROGRESS.md` 2026-12-08.

**Standalone loop batch 1** (2026-12-08 (2)): scene update `0x459170`, audio update `0x47b790`, loader entries `0x458880` / `0x4589b0` /
`0x458960` ported; hybrid 27/27 + verify 27/27 (0 divergences) → `PROGRESS.md`. The logic step now runs no retail code of its own: its
frontier moves to the scene / audio gates' callees: re-survey → 1,143 reached, **frontier 50** (worklist.tsv; `port` caller kind on
`0x437690` / `0x4405d0` looks misclassified: check).

**Standalone loop batch 2** (2026-12-08 (3)): the scene update's small callees (fade ×4, busy / timers, loader starts, field tick,
bubble timers, `0x447490`, `tex_free8`, glyph-cache stats, title bgm pick: 14 fns, shared gate `src/gate.h`); hybrid 27/27, verify 27/27;
rhost `rh_fs` nesting fix → `PROGRESS.md`. Re-survey: 1,129 reached, **frontier 44** (`port` kind on `0x437690` / `0x4405d0` explained:
retail tail jmps inside gated callees). Batch 3 leads (small, read): `0x40b0b0` `0x447400` `0x45ab70` `0x41b070` `0x41b0a0`;
`0x45e2a0` (Releases COM textures: replace only).

**Standalone loop batch 3** (2026-12-09): 20 small frontier fns (timers, map-kind tick, slot reset, player set, event start, staff roll,
title menu, bgm volume, texture-group free, 7 asset loaders, release all, chr swap; `src/event.c` `src/ending.c` `src/assets.c`); hybrid
27/27, verify 27/27. Two shadows split state silently through host handles (fopen / CreateFont): now replace only, and rhost skips a
shadowed call that opens a handle → `PROGRESS.md`. Re-survey: 1,109 reached, **frontier 40**. Batch 4 leads (small): `0x405530`
`0x430740` `0x479030` `0x458b40` `0x45e260` `0x45ad60` `0x45e690` `0x4648b0` `0x406310`; then the boss ticks `0x43f270` …, `0x46e070`,
read_asset `0x45e2e0`. The verify gate takes ~85 min on wine; corpus wine timeout floor raised to 5400 s (owner 2026-12-09).

**Standalone loop batches 4 + 5** (2026-12-10): 46 fns (save.dat, fonts, read_asset, event reset, equip, bgm / SE play, movie poll, pause
request, the boss-end ticks `src/boss.c`, field unload); verify 29/29, hybrid 27/27 + the 2 new font scenarios 2/2 → `PROGRESS.md`.
Re-survey: 1,102 reached, **frontier 43** (gate callees now merged in statically). Open: `boss_end_47` `0x43f620` unverified (no scenario ends a
boss on a kind-47 map); Windows blessings for `intro-event-font1` / `-font2`. CRT stdio / heap: decide the port's CRT (over `g_sys`) once, not fn by fn.

**Standalone loop batches 6 + 7** (2026-12-10 (2)): 19 fns (actor / player ticks, animation, field load, archive read, pause menu, world map,
prologue, staff roll); hybrid 29/29, verify 29/29 → `PROGRESS.md`. Re-survey: 1,083 reached, **frontier 55**. Unverified paths: the extra prologue
(a new game from the cleared save `save:f110433238e75ecb` would cover it), pause rows 3 / 6 / 7, world-map place 8: one short `rd` scenario each.

**Standalone loop batch 8** (2026-12-17): 34 fns (menu pages, event tick, archive decoders, model load / free, actor move / think / die / clips);
hybrid 29/29, verify 29/29 → `PROGRESS.md`; port code now built with `-ffloat-store -fno-strict-aliasing`. Re-survey: 1,049 reached, **frontier 106**.
Open: count which actor kinds the corpus covers in `actor_think` / `actor_die`. Batch 9 leads: the event script's command handlers
`0x45c160`..`0x45c6b0` (tiny, ~25; reached through the command table) + the parser `0x45c6e0`; small: `0x42c830` `0x458e40` `0x4383c0` `0x446880`
`0x404480`; mid: `0x42ebd0` (ground), `0x427190` `0x426f60` `0x41e260` `0x41c5f0` (AIs), `0x402820` `0x4040a0`; then the big shared ones `0x443b50`
(effects) and `0x4426c0`.

**Standalone loop batch 9** (2026-12-17 (2)): 48 fns (the event script's commands + parser, the ground query, 5 AIs, drops / pickups); hybrid 29/29, verify
29 scenarios 0 divergences → `PROGRESS.md`. Re-survey: 1,005 reached, **frontier 71**. `corpus --verify` now needs more than the 5400 s floor on leg-05c .. 08b:
pass `--wine-timeout 14400`, or `--extra=--hook-after 181000` for those five. Batch 10 leads: the wall ray `0x42f110` + its sibling `0x42f5d0` (`src/ground.c` has the
mesh structs), AIs by coverage `0x41e840` `0x426a50` `0x41cc80` `0x425fb0` `0x41f650` `0x426450` `0x427600` `0x425da0` `0x41c470` `0x41ec20`; then the model loader
`0x4040a0` `0x402820` and the shared `0x4426c0` (shots), `0x443b50` (effects).

**Standalone loop batches 10 .. 15** (2026-12-19): 56 fns (wall rays, 25 AIs, the golem, effects, shots, spawning, the whole model loader); hybrid 29/29, shadow
0 divergences, full pass done → `PROGRESS.md` (10). Before a corpus gate: `python3 tools/rhost/check_gates.py`. No re-survey yet. Drafted and parked: AIs
no scenario reaches (`0x426150` `0x4273a0`, `b16/parked/`); not drafted for the same reason: `0x425920` `0x41c900`.

**Standalone loop batches 16 .. 21** (2026-12-19 (3)): 28 fns (a map's start, files, objects, collision build; the field's tick and its small parts); hybrid 29/29, shadow
0 divergences, full pass done → `PROGRESS.md` (10). **Batches 22 .. 25** (2026-12-19 (4)): 12 fns
(the actors' tick, the boss AIs); hybrid 29/29, shadow 0 divergences. **Batches 26 .. 29** (2026-12-19 (5)): 50 fns (the title menu,
the frame's drawing, hits / drops / spawns, the overlays, 22 map start scripts); hybrid 29/29, shadow 0 divergences. **Batches 30 .. 38**
(2026-12-19 (6)): 68 fns (the last map scripts, the quad batch, text, small screens); hybrid 29/29, shadow 0 divergences; functions no run verifies: `PROGRESS.md` (10); **unverified: `exchange_draw`** (needs a
Familiar Forest leg) and `dbg_draw` (dead code). **Batches 39 .. 41** (2026-12-19 (7)): 6 fns (glyph cache, pause menu and its pages); replaced 30/30. **42, 43** (2026-12-19 (8)): 4 fns (item and
equipment pages, the map teller's input). **44, 45** ((9)): 2 fns (the lists over the world map, the title screen). **46**: the opening crawl `0x467be0`. **47, 48**: the shop (5 fns). **49 .. 51**: the field frame's drawing (19 fns). **52 .. 56**: water, sun, shadows, the lit pass, drops, model posing (21 fns). **57 .. 59**: keyframes and meshes, the camera, the pause blur (7 fns). **60 .. 62**: event pictures, shader skinning, small field functions (13 fns). **63 .. 65**: her step, the spells and their shots (5 fns). **66 .. 68**: the first map scripts (5 fns). **69 .. 79**: the later ruins' rooms, the lords' rooms, the palace, the last fight, the field's small parts, the town (68 fns): every map script the corpus reaches. **80 .. 83**: what a shot meets, the effects' shapes and tick, the shots' tick (4 fns). **84**: what is drawn over the field. **85**: the player's tick. **86**: the effects' drawing. **87 .. 89**: start-up: the text tables, `WinMain`, window, devices, constructors; D3DX's matrix functions (57 fns). **90**: five rare actors, by `--probe`. **91, 92**: the draw hash over the whole corpus (one drawing bug found and fixed). **93 .. 95**: her helpers, the last map scripts, kind 29 (25 fns, `--probe`). **96**: her line on the water, the last menus and loaders (15 fns). **97**: the input poll, the camera's key file, the last loader threads (11 fns). **98**: the skinned mesh in its three other forms, the movie let go (10 fns). **99**: text, a movie begun, the about box, the glyph files (5 fns): **the game's own code is done** but for the clock `0x465f30` (rhost's) and compiler leftovers. **100 .. 105**: the C runtime's heap, pure functions, numbers, formatted text, files, start-up (151 fns). Survey after 99: 432 library functions left, no game code. Next (`docs/plans/libraries.md`): the CRT's rest (`start`, exit, `setlocale`, `__crtGetStringTypeA`, `__crtLCMapStringA`, setjmp / longjmp, the EH helpers, `_ftol`, `_alloca_probe`); then D3DX, png, zlib.

★ **Next: the standalone port loop** (plan "Then the loop"): port down `$CHF_EPHE/standalone/worklist.tsv` (whole corpus 2026-12-08:
1,148 retail fns reached, 666 game code; frontier 7 before batch 1: `0x47b790` `0x459170` `0x45a180` `start` + 3 loader thread entries; batch 1 took 5 of them),
re-survey after each batch. Spine first: CRT `start` 0x4c2ec9 → `WinMain` 0x4662a0 (message loop: rhost's tick hook moves onto the
port's loop call) → init; the step's callees (done, batch 1) → their gates' callees (the survey's new frontier); the
render `0x45a180` (D3D8 device calls + COM; IDA reads a `__usercall` ebx / ebp: check what the caller's EBP feeds); the clock `0x465f30` (rhost-owned: port it over `g_sys`). Each: shadow + hybrid corpus, evidence line.
Then: `corpus --check --standalone` + gate record + `prove_no_retail_code.py` once the standalone runs a frame; hookbisect; undef
record / feed; dead-stack scrub at gate sites if a divergence is attributed to it (DE `rh_scrub.c`); CPUID: the port's D3DX /
CRT CPU detection must answer `rh_pin.c` `CPUID_REF` (the standalone patches no retail `cpuid`).
Backlog (coverage, not blocking): side content legs (hidden chests skipped: Winged Boots (Ch2) → Miracle Charm, Showdown / Last
Battle chests; Survival Dungeon; Familiar Forest; fishing).

### Resume notes of 2026-12-20, evening
Landed: batches 100 .. 105 (the CRT but for its last corner), each with a full replaced gate 34/34 and equal drawing streams. Nothing half done.
Working files: `/tmp/chf-b10/` (copy: `$CHF_EPHE/drafts/2026-12-20/`; the scripts name `/tmp/chf-b10`: copy it back there if it is gone). Helpers: `source queue.sh` in bash (`state`, `rc`, `bad`, `start`).
A batch = `bNNN/` (port, `fns.json`, `gen.json` → `b101/gen.py`, `mkprobe.py`, a made-up system in `fakeos.c`), `apply_bNNN.py`, `mutNNN.py`, `goNNN.sh` (probes, planted bugs, short replaced run), `stNNN.sh` (full gate, ~40 min), `landNNN.json` (`land2.py`). Model: 105.
1. The CRT's rest: list in `docs/plans/libraries.md` step 4.
2. Survey after 105 (`$CHF_EPHE/standalone/worklist.tsv`, kept as `worklist-batch105.tsv`): **299 retail functions reached (83,115 bytes), game code 0**, 38 on the frontier.
   Gate callees no scenario reaches: `0x4303e0` `0x4661a0` and the CRT's `__amsg_exit`, `__sptype`, `tolower`, `wctomb`, `mbtowc`, `_chsize`, `__mbsnbicoll`, `__wtomb_environ`, `0x4c6f85`.
3. D3DX: textures first (read, convert, filter, mips), then png / zlib, fonts, the X file reader, meshes and skins (~84 KB).

## 2026-12-22 — tools for the library stage, game code that had been overlooked
- `tools/port/pb` (2026-12-22): one tool for a port module (check, probe, gate, land), modules in a registry (`tools/rhost/ports/`), batch 105's `crt_init` the first: `rhost.exe` byte-identical before and
  after the move. Again with it: 1,343 probes, 0 divergences, 64 of 64 planted bugs, replaced 34/34, 4646 drawing samples equal. Batch 105's "64 caught" was added up over two runs with other probe lists; its
  final list, run whole, caught 63 (the sample of 110 left out the one probe on `crt_cvtdate`'s midnight): samples are 300 now.
- **"Game code 0" of batches 99 and 105 was wrong**: 14 map scripts (7 KB) that `map_tick()` jumps to are no functions to IDA, and the survey and the ledger only count those. Found by the first
  long runs with `--standalone-lib`.
- `0x478c50` (41 bytes, `depth_in_view`): a game function taken for library code until `--standalone-lib` (the game's range all INT3) stopped at it. The libraries begin at `0x47f000`.
- `tools/port/mutate.py`, since today the bug step of `pb probe`: every small change of a module must be noticed by its probes. On batch 105: 125 of 1,699 were not.
  A probe written for one of them found the first difference in the CRT since it was ported: `_isctype`'s answer overwrites its own mask with a two-byte character (`6fc7020`).
- `corpus --heads`: 20 of the 34 scenarios are the beginning of a longer one and are checked inside it: 14 runs, 620,000 frames instead of 2.66 million.
- Gate rows and redirects by hash instead of a search through 5,423 rows: that search was half the time of a replaced run.
- `--verify`: 10 functions reached only through a pointer left out of `VERIFY_HOOKS` (no shadow can enter them; the run stopped at its start).
- Gate of the merged tree (`pb gate`: pb, mutants, `_isctype`, hashed lookups, `--heads`): replaced corpus 34/34 PASS, drawing streams equal (1083 samples / 14 runs), **24.5 min instead of 67**, 6.6 GB instead of 12.5.
- `docs/engine/` (10 documents) and `docs/formats/` (8): the engine and its files, from the ported source.
- `rooms` (`src/rooms.c`): the 14 map tick scripts IDA had no function of, 7,248 bytes: 7,789 probes, 0 divergences; 914 of 917 changes caught, 3 without effect; shadow on leg-08b-jelly and
  leg-14-wyvern: 3,363 of 129,225 calls compared, 0 divergences; both legs with the game's code blanked: PASS to their last frame. Six of the maps are reached by no run.
- `d3dx_core` (M1 of `findings/d3dx-map.md`): 34 fns, 4,010 bytes, 7,435 probes, 0 divergences; 996 of 1,008 changes caught, 12 without effect; `src/d3dx.h`.
- Batch 106: `crt_text` (with `crt_locale.c`: setlocale and the locale names, string types, case, wide characters; 47 fns, 8,310 bytes, 11,151 probes, 2,346 of 2,374 changes caught, 28 without
  effect) and `crt_start` (`start`, `exit`, the exit lists, message box, exception filter; 19 fns, 1,777 bytes, 938 probes, 555 of 565, 10 without effect), 0 divergences. A probe may now end in
  `ExitProcess`: how it ended is compared like the rest. rhost calls the exe's entry, where the hook stands: the port's `start` runs the whole program in a replaced run.
- **Gate of the merged tree** (`a653556`: `rooms`, `d3dx_core`, batch 106, the game's code blanked with `--standalone-lib`): replaced corpus **34/34 PASS on one tree**, drawing streams equal
  (1,083 samples / 14 runs), 25.5 min, at most 4.2 GB.
- Batch 107: `crt_end` (what `exit()` does to the open files, `_snprintf`, `_vsnprintf`, scanf's float and double; 13 fns, 720 bytes; 464 probes, 0 divergences, 181 of 181 changes caught; no run
  reaches them: rhost ends a run itself) and `imports` (the linker's jumps to `Direct3DCreate8`, `DirectInput8Create`, `DirectXFileCreate`; 15 probes). **With it every C function of the C runtime
  that can run is ported**; what cannot is listed with the reason from the exe in `plans/libraries.md`.
- `--standalone-lib` blanks the libraries too, but for `tools/rhost/still_retail.tsv`: 258 functions, 77,510 bytes, all but 747 of them D3DX's. Tried on `title-newgame`, `pause-pages`, `shop`,
  `leg-01-plains`: = pure; with `_ftol` taken off the list the run stops at `0x4c23e4` and names it.
- `crt_init` again: two probes whose exit does not return in place of 8 reasons: 1,514 probes, 0 divergences; 1,688 of 1,700 changes caught, 12 without effect.
- `d3dx_mesh` (M2): 28 fns, 4,501 bytes: 3,439 probes, 0 divergences; 917 of 918 changes caught, 1 without effect; shadow on `intro-event` and `leg-01-plains`: 17 functions, 1,391 calls compared, 0 divergences.
- `d3dx_codec` (M15): 15 fns, 3,827 bytes: 1,492 probes, 0 divergences; 500 of 501 changes caught, 1 without effect; shadow on `intro-event`, `title-pages`, `leg-01-plains`: 0 divergences.
- `d3dx_filter` (M17): 8 fns, 5,738 bytes: 3,153 probes, 0 divergences; 795 of 814 changes caught, 19 without effect; shadow on the same three: every call, 0 divergences.
- The bug step's "`004de000` changed, unseen by the kernel's page map" (4 times on 4 pages): stray writes of mutants into rhost's copy of the state, a 20th of all addresses. The copy is read-only now: in the next
  run 2 of 109 faults were such writes, and it ended by itself.
- A mutant's run did not find a function's variable arguments on the stack (the first run left them there, later ones did not): `crt_snprintf`, the first that looks, showed it.
- `d3dx_vcache` (M5): 18 fns, 2,690 bytes: 2,552 probes, 0 divergences; 498 of 504 changes caught, 6 without effect; shadow on `intro-event`, `leg-01-plains`: 0 divergences.
- An unwritten local passed the probes (a leftover 0 on the stack): the port's half starts on junk now. All 11 modules with probes run again that way: 0 divergences.
- `d3dx_jpeg` (M14): 25 fns, 3,120 bytes: 2,483 probes, 0 divergences (again on the junk stack); 1,356 of 1,371 changes caught, 15 without effect; shadow on `leg-01-plains`: 0 divergences. A `longjmp` leaves
  gates and hooks behind: `g_gate.mark` / `unwind` / `leave`. Never run: `leave` (the port's error exit back into retail's reader).
- `d3dx_asmout` (M11): 14 fns, 4,483 bytes: 4,194 probes, 0 divergences; 758 of 776 changes caught, 18 without effect; shadow on `leg-01-plains`: the destructors, 0 divergences. `Probes.through` / `^VA`: retail
  code that is not ported runs around ported callees (whole shaders through retail's parser).
- `d3dx_image` (M13): 11 fns, 6,645 bytes: 4,673 probes, 0 divergences; 2,994 of 3,035 changes caught, 41 without effect; shadow on `intro-event`, `leg-01-plains`: 0 divergences. What a modder's picture file may be:
  `formats/images-fonts.md`, quirks 46, 47.
- The junk under a probe's port half covers the game's stack too: 7 changes of `d3dx_image` had gone unnoticed because retail's half leaves the same words in the frame the port's buffer lies in.
- **Gate of the merged tree** (`2ddc7be`: M2 M5 M11 M13 M14 M15 M17, batch 107, `gate_call` with ESI as an argument, the libraries blanked but for `still_retail.tsv`: 140 functions, 46,534 bytes): replaced corpus
  **34/34 PASS on one tree**, drawing streams equal (1,083 samples / 14 runs), 17.8 min; pure run of the new rhost core 34/34, 10.6 min. All 14 modules with probes again on the wider junk (`tools/port/sweep.sh`): 0 divergences.
- `d3dx_asmin` (M10): 10 fns, 6,474 bytes (with `def` and the error list, which the game never reaches): 7,362 probes, 0 divergences; 1,059 of 1,094 changes caught, 35 without effect; shadow on `intro-event`,
  `leg-01-plains`: 0 divergences. What a shader text may hold: `engine/rendering.md` "Writing a shader text", quirk 48. Never run: a `#line` name over 531 bytes (retail writes over its caller's frame).
- `d3dx_sprite` (M19): 15 fns, 2,880 bytes (with the five slots the game never calls; `0x49499e` is AddRef for buffer, font and sprite): 1,998 probes, 0 divergences; 581 of 592 changes caught, 11 without
  effect; shadow on `intro-event-font1`: 0 divergences; replaced there: 8,352 draws, drawing streams equal. Only the two font scenarios reach it (`pb probe` says so now).
- `d3dx_blt` (M16): 12 fns, 3,609 bytes: 3,167 probes, 0 divergences; 785 of 795 changes caught, 10 without effect; shadow on `intro-event`, `leg-01-plains`: 0 divergences. The MMX box filter in plain C, same bytes.
- **The kernel loses a written page** once in some 4 million while it moves memory (Linux 7.3.6; `tools/rhost/softdirty.c` shows it without wine or rhost): a page on its way when `clear_refs` runs comes back writable
  and unmarked. That was "changed, unseen by the kernel's page map" (8 runs on 2026-12-22, one of them before any planted change was on: the stray writes named above explain at most a part) and now and then a
  divergence that did not come again. `rh_state.c` looks at every page ever seen written, clears twice, and runs a probe again when the whole compare finds one. Tested with every 500th mark dropped on purpose:
  `d3dx_vcache` the same 0 divergences and 498 of 504. The gate and the corpus shadows never used the marks.
  **Cause, proven with a patched kernel** (`findings/kernel-soft-dirty/`: reproducer and patch): `clear_soft_dirty()` (`fs/proc/task_mmu.c`) takes the write permission from a present page, but from a page being moved (a migration entry) only the mark. The entry
  stays a writable one, so `remove_migration_pte()` (`mm/migrate.c`) maps the page writable and unmarked: no fault at the next write, no mark, until the next clearing. `clear_soft_dirty_pmd()` has the same gap, hidden on x86: `pmd_mkdirty()` sets the mark again.
  `change_protection()` does it right (makes the entry readable). Until 055267feaecc (2024-02, "preserve exact soft-dirty state") a moved dirty page came back marked in any case, which hid it. Linux master of 2026-12-22 (204d9a62039b) still
  has it; 0bd74db2c585 (2026-12-10) fixed the same mistake in `PAGEMAP_SCAN` only.
  In a VM with two memory nodes, pages moved all the time: 1,038,076 of 23.5 million writes lost on that master, 0 with `fix.diff`. Reported by the owner 2026-12-23:
  <https://lore.kernel.org/linux-mm/CAKUCg-YXscUjKwuYsn53ue4ZYEvWAaS5yhDYdu5NUOp0NGLZYw@mail.gmail.com/> (answers appear there).
- `d3dx_optimize` (M4): 13 fns: 5,405 probes, 0 divergences; 1,539 of 1,561 changes caught, 22 without effect; shadow on `intro-event`, `leg-01-plains`: compaction, sort, vertex order, callback, 0 divergences.
- `d3dx_texture` (M12): 15 fns, 5,633 bytes: 11,106 probes; 1,643 of 1,688 changes caught, 45 without effect; shadow on `intro-event`, `leg-01-plains`: 0 divergences. The dither field `0x4934ae` never writes explains
  the codec table that differed between the real device and the headless one (`findings/d3dx-map.md`). What happens to a replacement picture: `formats/images-fonts.md`.
- `d3dx_xbuild` (M8): 6 fns, 3,204 bytes: 3,966 probes, 0 divergences; 810 of 827 changes caught, 17 without effect; shadow on `intro-event`, `leg-01-plains`: 0 divergences.
- **Gate of the merged tree** (`f020664`: M4 M8 M10 M12 M16 M19 besides the last one's, gates with EDX as an argument; retail's left: 79 functions, 20,760 bytes): replaced corpus **34/34 PASS on one tree**, drawing
  streams equal (1,083 samples / 14 runs), 16.3 min; pure run of the new rhost core 34/34, 12.6 min.
- The made-up heap of `d3dx_mesh`, `d3dx_optimize`, `d3dx_xbuild` left the room behind a block as it was, which could hide a row too many copied from gap to gap; filled with bytes that differ at every address, all three
  gave the same: 0 divergences, 917 of 918, 1,539 of 1,561, 810 of 827.
- All 16 other modules' probes again with the lost-page fix, on the merged tree (`950b031`): 0 divergences.
- `d3dx_adjacency` (M3): 6 fns, 3,062 bytes: 6,310 probes, 0 divergences; 761 of 765 changes caught, 4 without effect; shadow on `intro-event`, `leg-01-plains`: 0 divergences. Of two faces that fit an edge equally well
  the later one can win: the best cosine so far is kept as a float, the next is not rounded.
- **`tools/standalone/prove_no_retail_code.py`** (from DioramaEngine's): what is copied from the exe is data, and our build holds none of its bytes: PROVEN 5/5. The first run found 19 spans, 558 bytes: three tables of the
  crab's (`ai_425920`: now read from the user's exe; 84 probes, 0 divergences, 48 with one table 4 bytes off), three constants of `d3dx_image`, two `switch`es written as tables; the rest numbers like 1, 3, 2 and the harness' GUIDs.
- `d3dx_font` (M18): 28 fns (19 the game reaches and the rest of the class): 4,385 probes, 0 divergences; 804 of 807 changes caught, 3 without effect; replaced on `intro-event-font1`, `-font2`, `title-newgame` = pure,
  drawing streams equal. GDI is a stand-in in the probes: import slots pointed at functions of ours. What the second text mode does: `engine/ui.md` "How the Windows font draws", quirk 49.
- `d3dx_skin` (M6): 40 fns, 5,348 bytes: 3,171 probes, 0 divergences; 1,381 of 1,396 changes caught, 15 without effect; shadow on `intro-event`, `leg-01-plains`: 0 divergences. Its conversion and the optimised clone it
  asks for run together in replaced runs only. Not ported, a gate that names itself: the other forms of skinning (`0x48fd7a`, `0x48f982`, `0x4859e7`; every model asks for the shader's form).
- A run with no code of retail's at all (`--extra=--standalone`) goes through 85 frames of `title-newgame` and names `0x492e98`. Two functions have no room for a jump (1 and 3 bytes): our own bytes stand there (`rh_sa.c` `SMALL`).
- A probe that never comes back is named after 120 s and ends the run (`rh_hooks.c` `probe_watch`): one had held a run without a word.
- **Gate of the merged tree** (`9243977`: M3 M6 M18, the four tables, our own bytes where a jump has no room; retail's left: 32 functions, 10,394 bytes): replaced corpus **34/34 PASS on one tree**, drawing streams
  equal (1,083 samples / 14 runs), 21.2 min; pure run of the new rhost core 34/34, 12.6 min.
- rhost is linked at `0x100000`, not `0x200000`: with 25 modules its last sections had reached `0x400000`, where the game is mapped over them (found by M9's agent; in the gated build `9243977` only `.eh_frame`, which nothing
  reads, was hit). `build.sh` refuses such a build now.
- `d3dx_xtop` (M9): 6 fns, 3,759 bytes: 1,533 probes, 0 divergences; 764 of 772 changes caught, 8 without effect; shadow on `intro-event`, `leg-01-plains`: the two material functions, 893 calls, 0 divergences; replaced on
  `title-newgame`: 23 files, 754 objects walked, 101 joins. How a file's frames, meshes and materials become one mesh, and what fails a load: `formats/models.md`, quirk 50.
- `spdelta.py` did not know what D3DX's math jumps (`0x47fdd7` ..) pop: 2 of 2,553 gate rows it can judge lay 8 bytes too deep (`0x481665`, `0x486e7f`): only where dead stack comes to lie.
- `d3dx_xread` (M7): 15 fns, 5,888 bytes, the reader of a mesh (`0x49179c`, 4,634 bytes) in one function a template: 821 probes, 0 divergences; 1,584 of 1,631 changes caught, 47 without effect; shadow on `intro-event`,
  `leg-01-plains`: the buffers, the name table and the arrays, 0 divergences; replaced on `title-newgame`: 163 meshes. **The last D3DX module.** Quirk 51, `formats/models.md`.
- `crt_vector` (`0x4c25ef`, `0x4c271f`, what makes and unmakes an array of objects): 69 probes, 0 divergences; 15 of 15 changes caught.
- **2026-12-23, 01:22: `title-newgame` with no code of retail's in memory** (`--standalone`: 1,266 jumps into the port, the rest of the code range INT3, 0 of 1,391 windows of retail's code present): 1,719 frames, end state and series =
  pure retail. `intro-event`, `leg-01-plains` (18,369 frames), `shop`, `pause-pages` too.
- **2026-12-23, 02:13: the whole corpus with no code of retail's in memory**, on `f1c9018` (product merged): 34 of 34 scenarios (14 runs, 1,025 s) = pure retail in end state and series, 1,083 drawing samples of 14 scenarios equal;
  `prove_no_retail_code.py` over both exes and the 14 audits: **PROVEN 111/111**. The first try stopped in the static checks: one gate row of `d3dx_sprite` 28 bytes too deep (the matrix function pops its seven arguments).
- `chantelise-standalone.exe` (`tools/rhost/rh_product.c`, `src/clock.c`): the port on the real clock, window, sound and input. Under wine: title, New Game, first event, walking, fighting; a save loaded, written, read by the original.
- One compiler: `pb` had built with the system's gcc, `rhost.py build` with Nix's hardening flags. `build.sh` now enters the pinned shell itself, without them: code and data of all 157 objects = those of the gate above, so gates and
  probes until now count for it; the exe is the same file from any caller. `tools/ci/`: the gate record with the product's sha256, `build_all.sh`, the daily build (off until the owner switches it on), `nightly.yml`.
- The rename pass: 115 names and comments in `src/` that misled (`engine/NAMES.md`, gone); code, data and 17,829 relocations of the 134 port objects unchanged. Probes on the merged tree: `d3dx_xread` 821, `crt_vector` 69, `clock` 246, clean.
- **2026-12-23, 02:57: the gate on the pinned build**, `d854553`: 34/34 without retail's code, 1,083 drawing samples equal, PROVEN 111/111; the first gate record (`tools/ci/standalone_gate.json`), product sha256 `8a7f692c..`.
- 2026-12-23, 03:07: `chantelise-standalone.exe` on Windows for the first time (cutestation, the untouched Steam exe as data): title to the first map with real keys, exit code 0; the title picture like the original's beside it; the window comes 1.0 s later (the sha256 of 35 MB).
- D3DX's SSE2 maths (`src/d3dx_sse2.c`, 34 routines and the installer): 19,131 probes, 0 divergences; 704 of 706 planted changes caught, 408 of 460 shuffle immediates planted by hand (the rest move lanes nobody reads). With `--pin-cpu sse2` pure = replaced on `title-newgame`, `intro-event`, `leg-01-plains`, `leg-19-showdown` (144 samples of state and drawing), also with `--standalone`.
- With SSE2 the original itself plays another course than with x87 (`leg-01-plains`: the random generator ends at `5de034df`, plain `719ffddf`): the blessed references stay on the plain profile, `--pin-cpu sse2` compares pure against port.
- Windows, first night: the product's full screen is a window over the monitor (the original's own crashes on a card without 16-bit modes, quirk 52; taking the screen can kill a Direct3D 8 program on Windows 11); Windows never enters the
  game on a thread of its own; a fault on the loader's thread is told. `--fault` makes each kind.
- The long test under wine (`findings/product-tests.md`): 407 loads, 47 minutes, 49 closes without a crash; two faults of ours found and fixed: the loading picture stood still up to 1.4 s (the loader kept its turn while the system
  read an `.x` file; now 19..22 ms on five heavy maps, the original the same) and 150 MB too much memory (the game's empty range was wiped page by page; now 670 MB, the original 660).
- **2026-12-23, 05:22: the gate with both fixes**, `deb3189`: 34/34 without retail's code, 1,083 drawing samples equal, PROVEN 111/111, product sha256 `9e55fb7b..`.
- After it: the game's folder can have any name (found on Windows: `ゲーム` on code page 1252; the original starts there). `tools/standalone/play/folders.sh`, 10 of 10 cases under wine.
- Full screen: the picture is enlarged with a linear filter (`rh_enlarge.c`), not by Present, which takes the nearest pixel on Windows. The start: Windows' own SHA-256 and one opening of the audit file instead of 1,300: the game's
  first instruction after 0.5 .. 0.7 s instead of 1.1 under wine. `--fault reset`: the game's way through a lost device, run for the first time, 3 resets in each mode, pictures whole.
- The opening movie in our full screen filled the whole 16:9 monitor (found on Windows: the game gives the movie its window's client area). It gets the 4 : 3 picture's place now (`my_GetClientRect`); pictures of both builds under wine.
- What another window left on the black bars stayed there (found under wine without a compositor: 6,184 pixels after Alt+Tab): the smooth picture's swap chain has the monitor's size now, bars drawn with every frame: 0 pixels; the frame
  rate is the same as without it (two runs each).
- **2026-12-23, 06:46: the gate on the tested product**, `ffd87ce`: 34/34 without retail's code, 1,083 drawing samples equal, PROVEN 111/111, product sha256 `4201f163..` = the exe the last tests ran on Windows and under wine.
- **2026-12-23, 15:12: the first release** (`nightly`, that same file). The workflow's first try refused itself: the order the objects are linked in followed the caller's locale (`*.c` in `build.sh`), so CI made another exe. The order is pinned now, the one of the tested
  exe; two more gates, 34/34 each: the pinned build, and the build with an icon (`tools/standalone/icon`; code and data sections byte for byte the tested ones). Cut content (`findings/cut-content.md`), quirks and nine clips on the site: `tools/showcase/clips.py` renders them from
  the recordings on cutestation's card (5 minutes for 325,000 frames; wine draws in software, 50 frames a second).
