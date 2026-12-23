# PORT-DEBT registry

Every `PORT-DEBT(tag, …)` in `src/` / `tools/rhost/` has a row here (derived by the ledger generator
once it exists).

| tag | where | what is missing | unblocks |
|---|---|---|---|
| `rhost-anchors` | `tools/rhost/rh_trace.c` | title / scene / prologue (`title-flow.md`) + event / dialogue / bubble (`dialogue.md`) anchors done; field, load, pause state not RE'd | traces past the first dialogue |
| `rhost-play` | `tools/rhost/rh_play.c` | free-play capture (cuts, title preamble) is a stub | human recordings (optional) |
| `crt-text-stack` | `src/crt_text.c` (`crt_string_type`, `crt_lcmap`, `crt_compare`) | retail makes its wide copies on the stack in a `__try`: a text larger than the stack's rest (1 MB) gives 0; the port overflows. Callers pass at most 256 characters | nothing: no caller can reach it |
| `d3dx-simd` | `tools/rhost/rh_product.c` (`rh_product_cpuid`, `my_IsProcessorFeaturePresent`) | D3DX's SSE, SSE2 and 3DNow! routines (138 functions, 36 KB). The product hides those features, so D3DX takes the x87 routines, which are ported and compared. The original on today's processors takes SSE ones: last bits of some matrices and normals can differ | bit-equal maths with the original on a modern PC |
| `product-windows` | `tools/rhost/rh_product.c` | the product was run under wine only: never yet on Windows, in full screen, with a pad, with the opening movie or for longer than a few minutes. Known from rhost there: the first start of a new exe sometimes faults in `CreateDevice` (`docs/FRONT.md` "Open questions") | a release |
