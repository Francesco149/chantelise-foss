# Retail binary identity

## Packed (Steam, what the user has)

| field | value |
|---|---|
| path | `C:\Program Files (x86)\Steam\steamapps\common\Chantelise\chantelise.exe` |
| size | 35,105,280 |
| sha256 | `25df5de0927667eaebd6e6ce6d28fadddd8207e42eed11ca08f08cec3c7ca202` |
| version | "Chantelise ver.1.16"; link stamp 2011-08-07 13:15:44 UTC; MSVC6 (linker 6.0) |
| sections | `.text 0x401000 (0xcfbb7) .rdata 0x4d1000 .data 0x4de000 (vsize 0x99c3614) .data1 0x9ea2000 (0x8e0) .rsrc 0x9ea3000 (0x1fe74c8, 33 MB) .bind 0xbe8b000` |
| DRM | SteamStub **2.1** (`.bind`, EP `0xbe8b2ee`); code section **not encrypted** |

Steamless v3.1.0.5 (`/opt/tools/Steamless…` on maximus, also on cutestation) identifies Variant21.x86
and crashes in Step5 (`ArgumentOutOfRangeException`, 2026-12-05). Our unpacker:
`tools/setup/unsteamstub21.py` (OEP from the unique MSVC6 CRT-entry prologue, drop `.bind`).

## Unpacked (what we disassemble and what rhost loads)

| field | value |
|---|---|
| path | `$CHF_EPHE/game/chantelise.unpacked.exe`; `C:\chf-ida\steam\` |
| size | 34,730,496 |
| sha256 | `4f531e11c80efbe6bf6b65b74e9ba4e8149aad339350bdf8d23383c903437634` |
| md5 | `3a7afa04e0efc7c2f25ff91101a86b5d` |
| OEP | `0x4c2ec9` (WinMainCRTStartup) |
| check | boots to the title under wine-11.23 (xvfb) with no Steam client (2026-12-05) |

The five sections, the import and the resource directory are byte for byte those of the wrapped exe (2026-12-22): only the entry point and `.bind` differ. So a product
that maps data sections only can take the user's `chantelise.exe` as Steam installed it.

## Imports (148)

`KERNEL32` 80, `USER32` 40, `GDI32` 15, `ADVAPI32` 3, `ole32` 3, `WINMM` 3, `SHELL32` 1,
`DINPUT8` 1 (`DirectInput8Create`), `d3d8` 1 (`Direct3DCreate8`), `d3dxof` 1 (`DirectXFileCreate`).
DirectSound / DirectShow come in through COM (`ole32`); wine loads `dsound.dll` at boot.
Same set as Recettear minus 17 (file mapping, temp files, display-mode enumeration, debug output),
plus `GetTextExtentPoint32A` (`docs/findings/engine-overlap.md`).

## Other files

`custom.exe` (454,718 B, sha256 `09f0a28c…`: config launcher, writes `chante.ini`), `chante.ini`,
`lnkdatas.bin` + `bin/data000..009.bin` + `bmpdata.bin` (archive), `locdatas.bin` (132,032 B:
index, 4-byte BE count + 128-byte names, e.g. `iv/iv0_18.ivt`; not yet read), `bgm/*.wav` (27),
`xfile/` (26 dirs, loose models), `chan_op.wmv` (opening movie), `chan_manual/`.

## The Recettear reference edition

`recet` in `tools/ida/ida.py` = openrecet's `recettear.unpacked.exe` (sha256 `ab7d1d95…`), exported by
the same exporter into `$CHF_EPHE/decompiled-ida/recet/` for the crosswalk only.
