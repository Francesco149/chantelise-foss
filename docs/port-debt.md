# PORT-DEBT registry

Every `PORT-DEBT(tag, …)` in `src/` / `tools/rhost/` has a row here (derived by the ledger generator
once it exists).

| tag | where | what is missing | unblocks |
|---|---|---|---|
| `rhost-anchors` | `tools/rhost/rh_trace.c` | only the BOOT anchor; Chantelise scene / menu / load state not RE'd | anchor-segmented traces |
| `rhost-text` | `tools/rhost/rh_live.c` | text-draw sinks (recet `0x47ca05` / `0x47d464`) not found in Chantelise | `rd text` (0.7) |
| `rhost-play` | `tools/rhost/rh_play.c` | free-play capture (cuts, title preamble) is a stub | human recordings (optional) |
