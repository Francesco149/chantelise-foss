# The archive: `lnkdatas.bin`, `bin/data*.bin`, `bmpdata.bin`

Readers: `src/archive.c` (`data_stream_read()`, `0x430070`), `src/boot.c` (`storage_open()` `0x42fd70`, `storage_size()` `0x42ff30`).

## Where a file is looked for
The game asks for a relative path such as `bmp/title_bg.bmp`.

1. A **loose file** at that path. Each loader does this itself with `fopen`, before it touches the archive.
2. The **overlay** `bmpdata.bin`.
3. The **archive**, `lnkdatas.bin` + `bin/data*.bin`.

So any file of the archive can be replaced by putting a loose one at the same path. That is the simplest way to mod the game.

Some readers stop after step 1, so these files must be loose: the models (`.x`, all three ways of reading them, see `models.md`), a map's camera
tracks (`mapcamera:`, see `map-files.md`), `serif.txt` (see `tables.md`) and `save.dat`.

Both indices are read whole into memory at start-up and kept.

## `lnkdatas.bin`
| offset (file) | size | meaning |
|---|---|---|
| 0 | 4 | number of entries, big-endian |
| 4 + 140·i | 128 | name, NUL-padded |
| + 128 | 4 | unpacked size |
| + 132 | 4 | offset of the packed data in the data stream |
| + 136 | 4 | packed size |

The **data stream** is `bin/data000.bin`, `data001.bin`, ... placed one after another, 10 MiB (`0xa00000`) each. An entry may cross from one file into
the next; the reader follows.

This release: 952 entries, 100,731,799 packed bytes, 348,580,551 unpacked, without gaps or overlaps; 9 entries cross a file boundary. The ten data files
are all exactly 10 MiB, so the last one has unused bytes behind the last entry. Three names occur twice (identical contents); the first one wins.

### Name matching
The index is searched from the front, and a row matches when its bytes equal the asked name **up to the end of the asked name**. A name that is only the
start of a row's name therefore matches that row. The comparison is case-sensitive (one name in the index has a capital letter).

### Compression (`lz_decode()`, `0x4303f0`)
LZ77 with a 4 KB window. A control byte is followed by eight items, its bits taken from the highest down: bit 0 = one literal byte, bit 1 = a copy.

| copy bytes | meaning |
|---|---|
| `b0 b1` | distance = `(b0 & 0xf0) << 4 \| b1`; distance 0 ends the stream |
| `b0 & 0x0f` = n ≠ 0 | copy n + 1 bytes |
| n = 0 | a third byte `b2` follows: copy `b2 + 17` bytes |

A copy may overlap its own output (that is how runs are coded). All 952 entries decode to their declared size with no byte of the packed data left over.

## `bmpdata.bin`: the patch overlay
| offset (file) | size | meaning |
|---|---|---|
| 0 | 4 | number of entries n, big-endian |
| 4 + 32·i | 20 | name, NUL-padded |
| + 20 | 4 | unpacked size |
| + 24 | 4 | offset of the packed data, counted from the end of the index (4 + 32·n) |
| + 28 | 4 | packed size |

Differences from the main index:
- A name is compared over 24 bytes (so a name must end within the 20 of its field to be safe), and capitals in the **asked** name also match small letters
  in the row.
- The data is compressed differently (`lzw_decode()`, `0x430550`): 12-bit LZW, codes packed from the high bit of each byte down. Codes 0..255 are
  bytes; new strings get the codes 257 to 4095, after which the table is frozen. The decoder ends when the input ends. Code 256 as the very first code also
  ends it. Each of the shipped entries ends with a code 256, which the loop does not treat specially: it expands a table row that was never written and
  appends two bytes past the unpacked size.

This release: 4 entries, all newer versions of files that are also in the archive: `fish.txt`, `iv/iv2_5.ivt`, `iv/iv3_3.ivt` and `iv/iv6_4.ivt`.
**A tool that reads only the main archive gets the unpatched versions** (the patched `fish.txt` repairs a typo that made one gauge speed read as 0).

## `locdatas.bin`: not read
It has the layout of `lnkdatas.bin` (943 entries) plus 8 bytes at the end. No string in the exe names it and no code opens it. All its names are in
`lnkdatas.bin` (which has 9 textures more); 931 of the 940 common names have identical size, offset and packed size, and 934 of its 943 entries still
decode from today's data files. It is evidently a leftover of an earlier build of the archive.

## Quirks worth knowing
- If a `bin/dataNNN.bin` cannot be opened, the game waits 500 ms and tries again. The failure count is never cleared: after one failure, a retry that
  succeeds is not decompressed and is repeated for ever; after two failures the entry's size is returned with nothing decompressed
  (`docs/findings/engine-quirks.md` 11; read from the code, never provoked).
- A name found nowhere returns size 0. The texture loaders then show a "Not File Found" box.
