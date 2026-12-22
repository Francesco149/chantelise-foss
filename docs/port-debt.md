# PORT-DEBT registry

Every `PORT-DEBT(tag, …)` in `src/` / `tools/rhost/` has a row here (derived by the ledger generator
once it exists).

| tag | where | what is missing | unblocks |
|---|---|---|---|
| `rhost-anchors` | `tools/rhost/rh_trace.c` | title / scene / prologue (`title-flow.md`) + event / dialogue / bubble (`dialogue.md`) anchors done; field, load, pause state not RE'd | traces past the first dialogue |
| `rhost-play` | `tools/rhost/rh_play.c` | free-play capture (cuts, title preamble) is a stub | human recordings (optional) |
| `crt-text-stack` | `src/crt_text.c` (`crt_string_type`, `crt_lcmap`, `crt_compare`) | retail makes its wide copies on the stack in a `__try`: a text larger than the stack's rest (1 MB) gives 0; the port overflows. Callers pass at most 256 characters | nothing: no caller can reach it |
