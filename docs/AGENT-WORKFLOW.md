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
