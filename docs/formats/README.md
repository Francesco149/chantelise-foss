# File formats

What the game reads and writes, one file a format. Everything here was read from the ported readers in `src/` (which are compared with the original) and
checked against the game's own files. Where a field's *meaning* is only a reading of what the code does with it, the text says so.

| file | covers |
|---|---|
| `archive.md` | `lnkdatas.bin`, `bin/data000..009.bin`, the `bmpdata.bin` patch overlay, the unused `locdatas.bin`, and the order in which a file is looked for |
| `tables.md` | the text tables: `idx/stage.idx`, `item.txt`, `fish.txt` and `fish/`, the sprite clip lists `idx/*.idx`, `config.idx` |
| `event-scripts.md` | `iv/*.ivt`: cutscenes and dialogue |
| `map-files.md` | what a place consists of, and how its collision is built |
| `models.md` | the `.x` files: collision, drawing, skinning, animation, textures |
| `images-fonts.md` | BMP, TGA, the sprite tile lists `formdata.bin`, `fontdata.bin` / `fontidx.bin` |
| `save-dat.md` | `save.dat`: settings and the three slots |
| `chante-ini.md` | `chante.ini` |

## Common to all of them
- Paths are relative to the game's folder and use `/`.
- The game's text is Shift-JIS; the English release's strings are mostly plain ASCII.
- Binary numbers are **big-endian** in the archive's indices and in `formdata.bin`; in `fontidx.bin`, `save.dat`, BMP and TGA they are little-endian.
- A tick is 1/60 s of game logic.

## Where the files are
- **In the archive** (952 entries): `bmp/` 334, `xfile/` 472 (textures only, no models), `iv/` 76, `idx/` 30, `fish/` 32, `config.idx`, `item.txt`, `fish.txt`,
  `fontdata.bin`, `fontidx.bin`. By extension: bmp 652, tga 184, ivt 76, idx 31, bin 3, txt 2, db 1 (a leftover `Thumbs.db`), counting the 949 distinct names.
- **Loose in the game's folder:** all 221 models (`xfile/**/*.x`), the music (`bgm/`), the opening movie `chan_op.wmv`, `chante.ini`, the manual
  (`chan_manual/`), and `save.dat` once it has been written.

The archive is the one Recettear uses (`../openrecet/docs/formats/`); the readers were nevertheless checked here against this game's exe.
