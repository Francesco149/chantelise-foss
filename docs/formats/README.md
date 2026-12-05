# Formats

The archive is Recettear's, unchanged: `lnkdatas.bin` (BE count + 140-byte entries: 128-byte name,
decompressed size, offset, compressed size) + `bin/data000..009.bin` (one logical stream in 10 MiB
files, LZSS per entry) + `bmpdata.bin` (overlay checked first). Spec:
`../openrecet/docs/formats/data-bin.md`; reader: `../openrecet/tools/extract/data-bin.py <game> <out>`
(2026-12-05: 952 entries, 336 MB extracted, no errors).

Contents by top dir: `bmp/` 334, `xfile/` 472 (`.x` models + textures), `iv/` 76 (`.ivt` event
scripts), `idx/` 30 + `config.idx`, `fish/` 32 + `fish.txt`, `item.txt`, `fontdata.bin`/`fontidx.bin`.
Extensions: bmp 652, tga 184, ivt 76, idx 31, bin 3, txt 2.

Each format gets its own file here once Chantelise's reader fn is identified and checked against
openrecet's spec (`bmpdata.md`, `xfile.md`, `data-text.md`): the spec is a lead, the exe is truth.
Unread: `locdatas.bin` (same 4-byte BE count + 128-byte-name shape as `lnkdatas.bin`).
