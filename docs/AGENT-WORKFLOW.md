# Agent workflow (delegation)

Owner rules (global): subagents run **Opus, medium effort** (bare alias `opus`, never a pinned
version) unless the owner asks otherwise in the session. No API-billed agents (`agent.sh`) while
there is no API credit (2026-12): drivers are Claude Code subagents.

- **R1 delegate:** mechanical / search / measurement / build+test runs / driving `rd` legs.
- **R2 keep:** RE interpretation, parity adjudication, cross-subsystem decisions, wiring port drafts
  (subagents draft; the orchestrator reviews against the asm and wires by hand: DE).
- **R3 re-run the decisive gate yourself** before committing a subagent's claim.

## Every brief carries
1. Goal, scope, what's ruled out, paths to read (CLAUDE.md, the task file, `tools/drive/DRIVER.md`).
2. **Call budget:** no tool call blocks > ~4 min, no idle wait > ~4 min (subagent prompt cache
   ~5 min). Long jobs: `tools/job run -- …` then `tools/job wait ID` (150 s cap, exit 75 = pending).
   Never `sleep`, `run_in_background`, `tail -F`, re-running a pending command, or ending the turn to
   wait. Never put a timeout on / kill ssh to the Windows box mid-command (orphans sshd).
3. "EXACT OR FAIL": no approximations; report the divergence instead.
4. Report format: result, evidence, **what the tool lacked**, open questions.

## Parallelism
- Legs run one at a time (each starts from the previous leg's save); porting continues in the main
  session meanwhile. ≤ 3 drivers at once (openrecet), `search -j N` per driver within host admission.
- Independent port row sets can be drafted in parallel worktrees, each hybrid-pure alone, then merged (DE).

Update this file when a pattern helps or burns us.
