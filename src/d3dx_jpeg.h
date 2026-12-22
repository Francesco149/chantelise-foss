/* d3dx_jpeg.h — the part of the static D3DX8's libjpeg 6a that runs when D3DX offers a file that is no JPEG (module M14 of
 * docs/findings/d3dx-map.md). The game's pictures are BMP and TGA, and the loader tries JPEG before TGA: the decompressor is made, its
 * marker reader finds no SOI, the error exit jumps back and everything is freed. What decodes a JPEG is not ported: every call into it
 * stays a gate to retail's address. Objects are retail's, addressed by their offsets: cinfo is the decompress struct (0x1a8 bytes), and
 * the method tables hold retail's addresses. */
#pragma once
#include <stdint.h>

/* _setjmp3's buffer filled so that retail's _longjmp and the port's jump both come back here; `own` keeps the port's registers
 * until then. d3dx_image.c's PNG reader uses it too: libpng leaves through the same kind of buffer. */
typedef struct { uint32_t ebp, ebx, esi, edi, eip; } dx_jmp_regs;
__attribute__((returns_twice)) int dx_setjmp(uint32_t *buffer, dx_jmp_regs *own);

typedef struct dx_jpeg_image dx_jpeg_image;        /* CImage as far as this reader writes it: dwords at the offsets in the source */

uint32_t dx_jpeg_load(dx_jpeg_image *self, uint32_t data, uint32_t size);      /* 0x499e70: 0, E_FAIL, E_OUTOFMEMORY */
void dx_jpeg_error_exit(uint32_t cinfo);                                       /* 0x499e2e: does not return */
uint32_t dx_jpeg_fill_buffer(uint32_t cinfo);
void dx_jpeg_nothing(void);
void dx_jpeg_create_decompress(uint32_t cinfo, int32_t version, uint32_t structsize);
void dx_jpeg_destroy_decompress(uint32_t cinfo);
void dx_jpeg_destroy(uint32_t cinfo);
uint32_t dx_jpeg_consume_input(uint32_t cinfo);
uint32_t dx_jpeg_read_header(uint32_t cinfo, uint32_t require_image);
uint32_t dx_jpeg_first_marker(uint32_t cinfo);
uint32_t dx_jpeg_read_markers(uint32_t cinfo);                                 /* 0 suspended, 1 a scan starts, 2 the end */
void dx_jpeg_reset_marker_reader(uint32_t cinfo);
void dx_jpeg_marker_reader_init(uint32_t cinfo);
void dx_jpeg_reset_error_mgr(uint32_t cinfo);
uint32_t dx_jpeg_std_error(uint32_t err);
uint32_t dx_jpeg_mmx(void);
uint32_t dx_jpeg_consume_markers(uint32_t cinfo);
void dx_jpeg_reset_input_controller(uint32_t cinfo);
void dx_jpeg_input_controller_init(uint32_t cinfo);
uint32_t dx_jpeg_alloc_small(uint32_t cinfo, int32_t pool, uint32_t size);
void dx_jpeg_free_pool(uint32_t cinfo, int32_t pool);
void dx_jpeg_self_destruct(uint32_t cinfo);
void dx_jpeg_memory_mgr_init(uint32_t cinfo);
uint32_t dx_jpeg_get_small(uint32_t cinfo, uint32_t size);
void dx_jpeg_free_small(uint32_t cinfo, uint32_t p);
