# Images and fonts

## Images
The game's pictures are BMP and TGA, decoded by the copy of D3DX8 linked into the exe (`D3DXCreateTextureFromFileInMemoryEx`). D3DX goes by the
content, not the name: it tries BMP, PPM, DDS, JPEG, PNG, TGA and DIB in this order (`docs/findings/d3dx-map.md`), so a replacement in any of these
formats is accepted under the old name. PNG, JPEG, PPM, DDS and DIB are used by no shipped picture.

| what ships | count (archive) | variants |
|---|---|---|
| BMP | 652 | all 24-bit, uncompressed, bottom-up |
| TGA | 184 | 133 uncompressed 32-bit, 9 uncompressed 24-bit, 42 RLE 32-bit |

What D3DX 8.1 takes, for a replacement picture (read from `src/d3dx_image.c`; it checks little, so a wrong header can crash the game):

| | accepted | mind |
|---|---|---|
| BMP | 1, 4, 8, 16, 24, 32 bits; uncompressed, RLE8, RLE4, BITFIELDS; bottom-up, and top-down when uncompressed or BITFIELDS; headers of 40 bytes or more | the pixels are read **right behind the header and palette**: the file header's pixel offset is ignored. 16-bit is X1R5G5B5, other layouts need BITFIELDS with a header of 108 bytes or more (quirk 46). At most 256 palette entries |
| TGA | types 1, 2, 3 and RLE 9, 10, 11; true colour 15, 16, 24, 32 bits; grey and paletted 8 bits; palette entries 15, 16, 24, 32 bits; either origin; an ID field | a run must not cross a line's end; first palette index + length at most 256 |
| PPM | `P3` and `P6`, any maxval in text, up to 255 in binary, `#` comments | a comment needs its line break |
| DDS | the pixel formats in the exe's table (RGB, luminance, palette, bump, DXT1 to DXT5, UYVY, YUY2), mip levels, volumes, cube maps with all six faces | |
| DIB | a BMP without its 14-byte file header | tried last, so almost any file with a plausible first 16 bytes is one |

Two loaders, each trying a loose file and then the archive:

| | `read_asset()` `0x45e2e0` (2D pictures, sprite sheets, backgrounds) | `texture_load()` `0x45e4b0` (textures of models) |
|---|---|---|
| size | the size the **code** asks for; D3DX resamples a picture of another size | the file's own; with `texlevel` in `chante.ini`, a loose file's size divided by 2 or 4 |
| mip levels | 1 | `usemipmap` in `chante.ini`: 0, the default, is a full chain |
| transparency | **pure green (0,255,0) is transparent if the name contains `.b` or `.B`**; TGA uses its alpha | pure green is transparent in every file |
| failure | "Not File Found" box | the same |

So green is the colour key of the BMPs: 269 of the 652 contain at least a run of it. At most 160 `read_asset` textures are alive at once (the table at
`0x9e0cf38`); each carries a group number by which a scene frees its own.

The buffer for a `read_asset` file is w·h·8 bytes, w and h being the asked size; for a model's texture it is 8 MiB. Neither checks: a replacement file must not be larger.

`fishmap:` pictures are not textures: `map-files.md`.

### What D3DX makes of a picture

For a replacement of another size or format (read from `src/d3dx_texture.c`; both loaders take the managed pool and name no format):

- **Size.** `read_asset` loads into the size the code asks for, `texture_load` into the file's. A card with a limit (largest size, aspect ratio,
  square only, powers of two) gets the nearest size it can make, never a smaller one for the powers of two. Whatever then differs from the file's
  size is resampled with the triangle filter, dithered.
- **Format.** The file's, except: 24-bit becomes X8R8G8B8; a paletted picture becomes A8R8G8B8 if any colour is not opaque (a keyed one
  included), else X8R8G8B8. With the green key, a format without alpha becomes the nearest with alpha (24-bit: A8R8G8B8; 16-bit X1R5G5B5:
  A1R5G5B5, so it stays 16-bit). Then the nearest format the card has.
- **Mip levels.** Levels the file has (DDS) are loaded one by one; the missing ones are made by halving the one above with the box filter.
  `read_asset` asks for 1, `texture_load` for `usemipmap` (0: down to 1 x 1). A card without mipmaps gets 1, and so does a size that is no power
  of two on a card that takes those only on conditions.

## `bmp/chr/formdata.bin`: sprite tile lists
A character's sheet `bmp/chr/chrNN.bmp` is not a grid of frames: it is a packed atlas of 8×8 tiles. This file says which tiles make each picture and where
they go. Looked for as `bmp/chr/formdata.bin` loose, `formdata.bin` loose, then the archive (`storage_open()`). Used by `sheet_draw()` (`0x4346d0`,
`src/fieldpass.c`). All numbers big-endian.

| offset (file) | size | meaning |
|---|---|---|
| 0 | 4 × 55 | for character c an offset o |
| o + `0x100` | 2 × 256 | per picture p: number of tiles |
| o + `0x300` | 2 × 256 | per picture p: index of its first tile |
| o + `0x500` + 2·k | 2 | tile k: its **cell** in the frame |

- Tile number k of a character (first .. first + count - 1) is taken from the sheet at column k mod (sheet width / 8), row k / (sheet width / 8).
- It is drawn at cell `cell` of the frame: column = cell mod (frame width / 8), row = cell / (frame width / 8). The frame's left edge is half a frame width
  left of the actor, its top `h` pixels above (the fourth header line of the clip list, `tables.md`).
- Mirrored facings mirror the columns.

The shipped file (331,330 bytes) holds 55 blocks, each exactly filled; no block describes more than 252 tiles in one picture among those the clip lists
use. All 1726 (character, picture) pairs used by the clip lists stay inside their frame and their sheet.

## `fontdata.bin` and `fontidx.bin`: the glyph font
The game's own anti-aliased font with an outline, pre-rendered. Read by `font_files_load()` (`0x466590`, loose first) and drawn through a cache of 200
textures (`glyph_get()` `0x466ee0`, `src/glyph.c`; `text_draw()`, `text_shown()` in `src/text.c`). Little-endian.

`fontidx.bin`: 33311 records of 40 bytes (ten 32-bit ints). A record of zeros is a code without a glyph (24942 of them).

| off. | meaning | in the file |
|---|---|---|
| 0 | offset of the glyph in `fontdata.bin` | back to back, no gaps |
| 4 | its size in bytes | w × h, or 0 (20 glyphs) |
| 8 | width of the glyph's texture; 6/7 of it is the width it is drawn with | 29..53 |
| 12 | line height; the texture's height | 50 |
| 16 | left bearing; not used when drawing | |
| 20 | ascent of the font | 37 |
| 24 | top of the glyph above the baseline | 0..37 |
| 28 | bitmap width (a multiple of 4) | 12..52 |
| 32 | bitmap rows | 9..50 |
| 36 | 0 | |

`fontdata.bin` (15,660,640 bytes): one byte a pixel, top row first; high nibble = grey (the letter), low nibble = opacity (letter plus outline). The bitmap
is placed at row (ascent − top) of the texture.

How far the pen moves is not in the file: the cache measures it from the pixels (the last column with both grey and opacity; a space is 24, the
wide space 32).

**Which record is which character** (`glyph_get()`):

| character | record |
|---|---|
| a single byte c < `0x80` | c |
| one of 288 two-byte Shift-JIS signs in a list in the exe (`0x52be0c`) | 256 + its place in the list |
| a two-byte code from `0x883f` on (kanji) | code − `0x861f` |
| any other two-byte code | no glyph |

`~` in a string is replaced by the wide tilde and drawn narrower; this overwrites the byte behind it ([engine-quirks.md](../findings/engine-quirks.md) 30).

The exe still contains the generator of both files (`glyph_files()` `0x466670`, `src/hostbits.c`): it renders a system font with `GetGlyphOutlineA` and
draws the 4-pixel outline. It runs only if a flag at `0x9e6f6e0` is set.

With `fontmode2` in `chante.ini` the glyph font is replaced by a Windows font drawn through `ID3DXFont`; with `fontmode1` only the message words are
(`src/font.c`, `src/eventdraw.c`). How that draws and what limits it: [../engine/ui.md](../engine/ui.md#how-the-windows-font-draws).
