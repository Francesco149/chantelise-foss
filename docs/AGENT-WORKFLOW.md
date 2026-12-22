# Agent workflow (delegation)

What is specific to this project; which model at which effort, waiting and grading are the operator's own rules.

- **R1 delegate:** mechanical / search / measurement / build + test runs / driving `rd` legs; one port module per agent, drafted and probed in its own worktree (`tools/port/pb`).
- **R2 keep:** RE interpretation that crosses modules, parity adjudication, shared structs and the order of modules, landing on `master`.
- **R3 re-run the decisive gate yourself** before a subagent's claim is committed.

## Every brief carries
1. Goal, scope, what's ruled out, paths to read (CLAUDE.md, the task file, `tools/drive/DRIVER.md` or `tools/port/README.md`).
2. **Call budget:** no tool call and no idle wait > ~4 min. Long jobs: `tools/job run -- …`, then `tools/job wait ID` (110 s cap, exit 75 = pending).
   Never `sleep`, re-run a pending command, or end the turn to wait. Never put a timeout on / kill ssh to the Windows box mid-command (orphans sshd).
3. "EXACT OR FAIL": no approximations; report the divergence instead.
4. Report format: result, evidence, **what the tool lacked**, open questions.

A port module: point the agent at `tools/port/BRIEF.md` and add only what is particular (functions, structs, how to reach it).

## Parallelism
- Legs run one at a time (each starts from the previous leg's save); porting continues meanwhile. ≤ 3 drivers at once, `search -j N` per driver within host admission.
- **At most two module agents at once, and none beside a full gate** (2026-12-22: four and a gate on a shared machine that then ran out of memory). All runs share one 9 GB limit (`tools/job.py`).
- Port modules in parallel worktrees: each adds files only (registry `tools/rhost/ports/`, probes `tests/probes/`), so they merge without conflict. Probes and short runs side by
  side; the full corpus gate (6.6 GB, 14 runs that hold all 34 scenarios) over all modules that are ready.

Update this file when a pattern helps or burns us.

## Launching a module agent (D3DX and the like)
One agent a module, `sonnet`, effort `high`, `isolation: worktree`; at most two at once; the common brief is `tools/port/BRIEF.md`. The launching message holds, in this order:
1. What the module is, in one line; "port it from the user's exe inside `rhost`".
2. Its worktree: `pwd` first; `git merge --ff-only blank` (else `git reset --hard blank` in this fresh worktree only); the commit `git log` must contain; read `tools/port/BRIEF.md` completely; `CHF_AI_COAUTHOR`.
3. If a gate runs or is due: no `pb probe`, `pb shadow`, corpus run until a message says it is over; write, build and `pb check` meanwhile.
4. The module's row in `findings/d3dx-map.md` and what else to grep there; source and registry name; each function with its VA and what it does; `still_retail.tsv` rows that must be gone; ported siblings to call through
   `own`; what stays a gate that names itself; small neighbours that complete a class.
5. What is particular: where order or ties decide, x87 (assembly decides, `src/x87.h`), stand-in device / files / heap and which `tests/probes/*/system.c` to build on, every allocation and call refused in turn, inputs to cover.
6. Standing traps: the port's half starts on junk `0xa5a5a5a5`; nothing in `probes.py` sized from a made-up input without a bound; own scripts under `cap-run.sh -m 1500` in `chf.slice`, rc 137 = use less; `pb probe` of a big
   module through `tools/job run`, `pb wait M --budget 170`; no call and no idle wait over 3 minutes; never end the turn to wait; plain shell syntax (bash and zsh); no `pb gate`, no `pb land`.
7. Shadow on `^(intro-event|leg-01-plains)$` (`--fns` for what a driver hides; `"stride": 0` with the reason for what cannot run twice), once `title-newgame` with `--hybrid --extra=--standalone-lib`, the docs lines
   (map, `engine/README.md`, what a modder wants to know), a report of at most 40 lines.

When it reports: read its `mutants.py` reasons and the hardest function against the assembly, `usage grade`, `git merge --no-ff` into `blank`, probes once more on the merged tree (`tools/port/sweep.sh M`), PROGRESS and FRONT,
`git worktree remove`. A doubtful single divergence is run again on the whole list before anybody calls it the harness. Gate (`tools/port/gate.sh`) every two or three modules, then `master` = `blank`.
