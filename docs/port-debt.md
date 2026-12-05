# PORT-DEBT registry

Every `PORT-DEBT(tag, …)` in `src/` / `tools/rhost/` has a row here (derived by the ledger generator
once it exists).

| tag | where | what is missing | unblocks |
|---|---|---|---|
| `rhost-anchors` | `tools/rhost/rh_trace.c` | title / scene / prologue (`title-flow.md`) + event / dialogue / bubble (`dialogue.md`) anchors done; field, load, pause state not RE'd | traces past the first dialogue |
| `rhost-play` | `tools/rhost/rh_play.c` | free-play capture (cuts, title preamble) is a stub | human recordings (optional) |
