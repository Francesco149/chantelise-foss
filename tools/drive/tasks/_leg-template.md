---
name: leg-NN-place
start: leg-(NN-1)-scenario          # a filed scenario (tests/scenarios/NAME[@F]); a bare name = the run's replayed prefix
steps:
  - the first goal in state terms: name_defined >= 1
  - the leg's end state: name_defined == 1
forbid:                             # each expression is the BAD condition (fails the check on any frame it holds)
  - dies: scene == 1 and hp <= 0
---
**Campaign leg NN** (owner policy: agents play the game, route from the guides). Start = leg NN−1's filed scenario
(`rd new legNN --from SCENARIO`). Route = `docs/game/walkthrough.md` §… (read every `[RD …]` note in
`docs/game/*.md` and `docs/findings/field-state.md` first).

1. **§…:** the route step, what it gives, the state it sets.
2. …

Exercise on the way when cheap (`docs/game/exercise-checklist.md`): rows …

Rules: `tools/drive/DRIVER.md` (call budget, the loop, input bits). Name every state a step uses (`rd ram legNN
define NAME …` in the run's vars; report address, meaning, how validated). Steps are ordered predicates over named
state: replace / add step lines here as you learn the state (labels stay human-readable). Split (`legNNb`) past
~50k frames at a natural boundary (file the first part, start the next from it).

Finish: `rd check legNN tools/drive/tasks/leg-NN-place.md` PASS → `rd verify legNN` MATCH → LOOK at a picture of
the end (the orchestrator files: `rd file legNN leg-NN-place`). Report: runs, frames, each step's frame, named state (address, meaning,
validation), end stats (hp / maxhp / money / items), looks, guide corrections (`[RD legNN]` lines for
`docs/game/`), what the tool lacked.
