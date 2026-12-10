/* archive.h — the packed assets (docs/formats/): an index in memory, then bin/dataNNN.bin */
#pragma once
#include <stdint.h>

/* FUN_00430070 (recet lead data_stream_read 0x4346bf): name's data, decoded into out; → its unpacked size, 0 = not found.
 * Replace only under rhost: file I/O. */
uint32_t data_stream_read(const char *name, uint32_t out);
