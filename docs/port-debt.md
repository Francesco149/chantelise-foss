# PORT-DEBT registry

Every `PORT-DEBT(tag, …)` in `src/` / `tools/rhost/` has a row here (derived by the ledger generator
once it exists).

| tag | where | what is missing | unblocks |
|---|---|---|---|
| `rhost-anchors` | `tools/rhost/rh_trace.c` | title / scene / prologue (`title-flow.md`) + event / dialogue / bubble (`dialogue.md`) anchors done; field, load, pause state not RE'd | traces past the first dialogue |
| `rhost-play` | `tools/rhost/rh_play.c` | free-play capture (cuts, title preamble) is a stub | human recordings (optional) |
| `crt-text-stack` | `src/crt_text.c` (`crt_string_type`, `crt_lcmap`, `crt_compare`) | retail makes its wide copies on the stack in a `__try`: a text larger than the stack's rest (1 MB) gives 0; the port overflows. Callers pass at most 256 characters | nothing: no caller can reach it |
| `d3dx-simd` | `tools/rhost/rh_product.c` (`rh_product_cpuid`, `my_IsProcessorFeaturePresent`) | D3DX's SSE and 3DNow! routines (the SSE2 set is ported: `src/d3dx_sse2.c`). The product hides 3DNow!, and SSE where there is no SSE2. So it takes the original's path on every processor with SSE2 and no 3DNow! (all of the last ten years); on an AMD processor with 3DNow! the original takes that set and the product SSE2, on one with SSE and no SSE2 (before 2004) the original takes SSE and the product x87: last bits of some matrices can differ there | bit-equal maths on a processor of before 2011 |
| `product-windows` | `tools/rhost/rh_product.c` | tested on one Windows 11 PC and under wine (`docs/findings/product-windows.md`, `product-tests.md`); played by the owner in a window, sound fine (2026-12-23); never yet with a pad, on more than one monitor or on another PC. Known from rhost there: the first start of a new exe sometimes faults in `CreateDevice` (`docs/FRONT.md` "Open questions") | a release |
