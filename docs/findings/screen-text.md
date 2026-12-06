# Screen text: the draw sinks (2026-12-05)

Read from `$CHF_EPHE/decompiled-ida/steam/`, confirmed in rhost `--live` (`text` command,
`title-newgame` under wine headless). Feeds `rh_live.c` (`g_va_text_plain` / `g_va_text_row`).

## Glyph path

- Font atlas: `fontidx.bin` / `fontdata.bin` (in the archive). `FUN_00466670` (WinMain, a dev path) is the
  generator: `CreateFontIndirectA` (height 42, SHIFTJIS_CHARSET) → `GetGlyphOutlineA(GGO_GRAY8)` per char of
  a table → writes both files. Glyph lookup `FUN_00466ee0(str)` → record `{advance0, advance1, …, tex index +0xc,
  … +0x18}`; textures `dword_9E6D824[]`.
- **`FUN_00466d00(float x, float y, char *str, u32 argb, float scale)`** = recet `font_draw_text`
  (`recet:0x47ca05`, same body; crosswalk tier F, which is why the first pass missed it). Glyph quad width
  `adv0 · scale · 0.65 · 0.76`, height `42 · that`, pen `+= (adv1 − 3) · that`; skips spaces and SJIS
  `0x8140`. Returns the pen advance. 74 direct call sites in 14 fns.
- `FUN_00467550` = centred variant (`recet:0x47d14c` lead): measures, then calls `FUN_00466d00` at
  `x − w/2` with `scale · 0.65 · 0.76 · 2.0242915` (≈ the same scale back): captured through the inner call.
- **`FUN_0040a750(x, y, char *str, u32 argb, float scale, int budget)`** = dialogue row: copies the first
  `budget` chars (SJIS pairs count 1) into a 256-byte stack buffer and draws it with `FUN_004676e0`
  (glyph scale `· 0.85 · 0.65`, alpha ramp `min(1, budget · 0.2)` on the last glyph). Callers: the dialogue
  box `FUN_0040a800`, `FUN_0045b270`. x / y are float bits (IDA types them int). Budget keeps counting past
  the row's length (seen 142 on an 11-char row): the reveal counter, not clamped.
- `chante.ini [setup] fontmode1 / fontmode2` → `dword_9B277B0 = 2·fm1 | fm2` (`FUN_004643f0`). Bit 0 set:
  every sink above returns through `0x4060d0` (system-font path, `DrawText`-style) instead. rhost's ini
  has both 0 = glyph path only; a user env with fontmode2=1 would need `0x4060d0` as a third sink.

## Seen in `title-newgame` (`text` rows `x:y:argb:budget:str`)

- f2 title: `Start Game` (262,278) `ff9b9b00` (cursor) / `Delete Saved Game` / `Options` / `Quit Game` `ff7f7f7f`, 32 px apart.
- slot picker: `ＳＬＯＴ１　ＮＥＷ　ＧＡＭＥ` (full-width SJIS) at (184, 278 + 58·i).
- f1400 field: rows (32,344) / (32,374) `Mmmmmmph...` / `So... very... tired...`; confirm advances the box.
  The speaker name is not a text draw (sprite).
- Thunks write no retail memory: live session at f1400 `sem=3e5f287aad5e46fa` = plain headless replay's `state_sem`.

## Pictures (2026-12-06, `rd text` "pictures")

- Texture record `{IDirect3DTexture8*, w, h, mode}` (16 B) loaded from a file by `r_read_asset_45E2E0(mode, rec, name,
  w, h)` (14 callers; D3DX `sub_49459B` writes +0) or `r_make_easydisp_variant_45EFA0(rec, name)` (3 callers).
- 2D quads: **`r_render_quad_add_405980(float dst[4] x y w h, float src[4] u0 v0 u1 v1 texels, rec, argb)`**
  (`recet:0x404efc`); dst in 640×480 units, scaled in place by `dword_52BDA0 / 640`; `r_render_quad_flush_405E00` draws.
- `rh_live.c` notes `rec → name` at the loader call sites (a persistent list, head in each savestate) and every quad of a
  named record (glyph / render-target records have no name): `text` → `pics=x:y:w:h:argb:name;..`. Thunks write no
  retail memory (`rd verify` MATCH at f16404 on a run that used them).
- Chapter card (event script, leg01 f16112–16473): opcode `0x45c680(400, 8000)` sets `dword_9E0BB30 = 1` + sine-pulse
  params `flt_52A188 / 8C`; the event-picture layer draws `dword_9DC3E30[4·dword_9E0C324]` (= `bmp/ivent/title01_bg.bmp`,
  full screen) through `0x405980`. Its "Chapter One / The Fairy & the Swordsmaiden" lettering is not a text draw.
- Event opcodes read on that script (`{fn, a, b}`, `dialogue.md`): `0x45c190(n)` picture id `0x9e0c324` (+ `0x9e0c318 = 0`),
  `0x45c160(n)` `0x9e0c328`, `0x45c180(y)` window y `0x52a1e8`, `0x45c610(argb, n)` / `0x45c640(argb, n)` screen fade
  (`0x9e0c33c` = 2 / 1), `0x45c600(n)` wait, `0x45c670` end (3), `0x45c370`, `0x45c5e0`, `0x45c2c0` (not read).

