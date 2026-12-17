/* archive.h — the packed assets (docs/formats/): an index in memory, then bin/dataNNN.bin */
#pragma once
#include <stdint.h>

/* FUN_00430070 (recet lead data_stream_read 0x4346bf): name's data, decoded into out; → its unpacked size, 0 = not found.
 * Replace only under rhost: file I/O. */
uint32_t data_stream_read(const char *name, uint32_t out);

uint8_t *lz_decode(const uint8_t *in, uint8_t *out);   /* FUN_004303f0: LZ77, 4 KB window (offset 0 = the end); -> out's end */
uint32_t lzw_decode(const uint8_t *in, uint8_t *out, int32_t size);   /* FUN_00430550 (recet lead 0x434b32): 12-bit LZW */
uint32_t lzw_bits(int32_t n);                          /* FUN_00430660: the next n bits, the top one first */
int32_t lzw_expand(int32_t at, uint32_t code);         /* FUN_00430700: code's string into 0x9aa1b7c from `at`; -> its end */
