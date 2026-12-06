# tools/drive — agents drive retail Chantelise (`rd`)

An agent authors verified retail traces on its own: it steps the game live, reads state by name,
searches for inputs on in-process savestates, and files the result as a scenario. Forked 2026-12-05
from openrecet's `tools/drive/` (Recettear, same EGS engine; its README is the long-form reference:
measurements, campaign recipe, the hold search). Method = the Kirby playbook: a trace is a program; a
goal is ordered state predicates; the model names state and designs the search, a local search finds the
inputs; done = checked on a fresh replay + looked at. Agent-facing page: **`DRIVER.md`**.

## Pieces

| file | what |
|---|---|
| `../../rd` → `drive.py` | the stateless CLI: runs, movies, sessions, expressions, search, pictures, check / verify, filing |
| `DRIVER.md` | the one-page card a driving agent reads (call budget, input bits, Chantelise facts) |
| `vars.json` | named retail state shared by all runs (entries validated live only) |
| `exits.json` | per-map exits / doors (`rd exits`, `docs/findings/map-exits.md`) |
| `$CHF_EPHE/drive/nav/mapN.json` | learned walkable-cell graphs (`rd nav`: every nav adds what it walked; `--learn` adds a leg's trail); rebuildable from play, never committed |
| `../rhost/rh_live.c` | `--live`: the command server (programs, movie, screen text, savestates, `explore`) |
| `../rhost/rh_dev.c` / `rh_snap.c` | `--headless` fake devices / in-process savestates |
| `../rhost/rhost.py` | the helpers `drive.py` calls as `RH.*` (staging, ini, admission, wine prefix, batches) |

State on disk: `$CHF_EPHE/drive/runs/<run>/` (`RD_RUNS` overrides) — `movie.jsonl` (a flat rhost trace: the
run), `meta.json` (start, checkpoints as frames, undo stack), `vars.json` (the run's own names), `session.json`
(the live process: a cache — host, pid, port, rundir, binary sha), `view/*.png`. Live sessions' rhost dirs:
`$CHF_EPHE/rhost-wine/runs/drive/` (wine; = `C:\chf-rhost\runs\drive\` inside the prefix) or
`C:\chf-rhost\runs\drive\` on the Windows box. A session exits after 30 min without a command; the next
command replays the movie. A session of another rhost build (sha of `build/rhost/rhost.exe`) is rebuilt.

## Hosts (`RD_HOST`)

| host | what | admission |
|---|---|---|
| `wine` (default) | `wine rhost.exe --live 0` in `$CHF_EPHE/wineprefix-headless`, no X | `rhost.py admit_local`: ≤ `RHOST_MAX_PROCS` (10) rhost processes, ≥ `RHOST_MEM_FLOOR_GB` (8) available |
| `win` | natively on the Windows box (`ssh $RHOST_WIN`), WMI-started (outlives the ssh job), reached by an ssh forward that waits on the PID | mutex `Global\chf-rhost-admit`: our `rhost.exe` under `C:\chf-rhost` < cap (`queue\procs.txt`, 12), > 1.5 GB free, ≤ `RD_WIN_MAX_SESSIONS` (8) rd sessions |

A session keeps its host (`rd ls`). `rd verify` replays on the session's host; `--real` = the Windows
queue runner on real Direct3D 8. `rd look` / `strip` replay on real devices: wine + Xvfb by default
(~50 s for 1,400 frames), `--target win` / `RD_LOOK_TARGET=win` = the Windows runner. openrecet's
third host (bunker, a NixOS box) is not carried over. `rd stop R` / `rd stop --all` end sessions by PID
(wine: the process group; win: the PID after checking its command line is the session's).

## A run, end to end (measured 2026-12-05, wine)

```sh
./rd new t1 --from fresh                     # frame 0, rng 00004de1 (seed 19937), scene 0
./rd play t1 ".*2" ; ./rd text t1            # Start Game / Delete Saved Game / Options / Quit Game
./rd play t1 "A .*60" --until "tsub == 1 and tfade == 10"    # 20 ticks → f26
./rd text t1                                 # ＳＬＯＴ１　ＮＥＷ　ＧＡＭＥ ×3 at (184, 278 + 58·i)
./rd ck t1 save slots
./rd play t1 "A .*80" --until "scene == 10"  # newgame = 1, countdown, f77 scene 10 (rng 2d078ead)
./rd play t1 "C*400" --until "scene == 1"    # prologue +40/tick: 224 ticks → f301
./rd play t1 ".*1100" ; ./rd text t1         # f1401: Mmmmmmph... / So... very... tired...
./rd verify t1                               # fresh headless replay = live: frame / rng / scene / sem / dev → MATCH
./rd file t1 NAME                            # tests/scenarios/NAME/trace.jsonl (flat, {"savefile": "@fresh"})
python3 tools/rhost/rhost.py det NAME --target wine --headless -n 2    # the filed scenario is a plain rhost scenario
```
`rd new R --from title-newgame` replays the anchored scenario in the session (its waits resolved: the movie
is flat, frame-absolute); its state at f1419 = `rhost.py run title-newgame --frames 1419` (`state_sem`
36b81493f286aaf1 both). `--from SCEN@F` stops the replay at F.

## Reading earlier frames

`rd scan R --from F --to T --watch ..` replays R's movie (masks, ESC posts, rngseed ops) and prints one row
per tick; R does not change. From the nearest checkpoint savestate ≤ F of R's live session (restored, then the
head again), else a fresh side session from boot (stopped after). `rd eval R EXPR.. --at-frame F` / `--at CK`
= a one-row scan; `rd text R --at-frame F` = a side session's text rows. Windows are cut into `run` commands
that fit the server (`Movie.chunks`).

## Live protocol

`rh_live.c`'s header lists every command. One line in, one line out, on `127.0.0.1:<port>` (`live.port` =
"PORT PID" in the session dir). Limits the client respects: ≤ 600 tokens per line (a program ≤ 598; longer
ones are refused, the server would cut them silently), VM stack 64, 256 program ids (client wraps at 250),
`eval` ≤ 64 ids (batches of 48), `run s=` ≤ 32, `esc=` / `rng=` ≤ 16 each, a line < 64 KiB.
`compile_parts` splits an over-long top-level sum into programs that fit (read contexts sum them; a stop
condition must be one program). `Live` in `drive.py` is 40 lines; a script can talk to a session directly.

`text` rows: `x:y:argb:budget:hex(cp932)`; x / y are 640×480 units (the frame is 1024×768). The sinks:
`docs/findings/screen-text.md`.

## Changes vs openrecet's `rd`

- `play` events: the event names' values before the first tick are read too, so a change ON the first tick is
  reported (openrecet compared from the first sample on and missed it).
- `rd stop --all`. `rd search` needs `--cell` (or a run's `_cell` name): no Recettear default.
- `rd verify` compares scene and `state_dev` too (no render skip here); `--real` compares `state_sem` as well
  (headless ≡ Windows real devices: `rhost.py headless-check`).

## Not yet (Chantelise RE pending)

Removed from the fork, each to come back when its Chantelise state is RE'd (never with a Recettear VA):
- `actors(COND)` expressions, `aN<field>` per-slot names, `rd ram R actors` (Recettear actor table `0x76b970`).
- `rd ram R records` / `objects` / `particles` (Recettear hit records, stage objects, particle table A).
- Shop / customer helpers `elig(K)` `inq(K)` `close(K)`; `pad(dx, dz)` / `dpad(dx, dz)` (Recettear shop / dungeon axes).
- The default search cell `(scene, int(px), int(pz))` and position names `px pz` (player position not RE'd).
- The render skip `--skip-fn 414ee2` (+ its masks): no Chantelise function proven pure yet.
- `rd endsave`, `--from end:SCENARIO`, `--from save:SHA` (the `_saves` store, end-save cache, `trace_save`):
  `--from save:PATH` (a save.dat path) only. Chantelise save.dat layout not RE'd.
- `rd port` / `rd accept` (retail golden, port triage, probe reports): no port yet.
- `agent.py` / `agent.sh` (the API-billed driver), `tasks/*.md` (Recettear tasks), `macros/`, `SAVES.md`.
- The bunker host; `RD_HOST=auto` (win → wine fallback): hosts are chosen explicitly.
- ESC (`~`) is wired (rhost posts WM_KEYDOWN VK_ESCAPE) but what Chantelise does with it is not RE'd.
- The opening movie after 3,960 title-idle ticks has not run under a live session.
