/* d3dx_image.h — the image file readers of the linked D3DX 8.1 (module M13 of docs/findings/d3dx-map.md): CImage (src/d3dx.h: dx_image), one
 * reader for each of BMP, DIB, TGA, PPM, DDS and PNG, and the loader that tries them in turn. JPEG is d3dx_jpeg.c's.
 * data / size: the file in memory. A reader answers 0 or an HRESULT; what it wrote into the image before it gave up stays there. */
#pragma once
#include "d3dx.h"

dx_image *dx_image_ctor(dx_image *self);                                                /* FUN_0049968a */
void dx_image_dtor(dx_image *self);                                                     /* FUN_004996a3 */
dx_image *dx_image_delete(dx_image *self, uint32_t flags);                              /* FUN_004996fc: 1 = the object's memory too; pops 4 */
uint32_t dx_image_load_dib(dx_image *self, uint32_t data, uint32_t size);               /* FUN_00499718; pops 8 */
uint32_t dx_image_load_tga(dx_image *self, uint32_t data, uint32_t size);               /* FUN_0049a0e0; pops 8 */
uint32_t dx_image_load_ppm(dx_image *self, uint32_t data, uint32_t size);               /* FUN_0049a587; pops 8 */
uint32_t dx_image_load_png(dx_image *self, uint32_t data, uint32_t size);               /* FUN_0049a85d; pops 8 */
uint32_t dx_image_load_dds(dx_image *self, uint32_t data, uint32_t size);               /* FUN_0049adf3; pops 8 */
uint32_t dx_image_load_bmp(dx_image *self, uint32_t data, uint32_t size);               /* FUN_0049b134; pops 8 */
/* FUN_0049b164: info = a D3DXIMAGE_INFO of 28 bytes or 0; load_pixels 0 = the description only; pops 16 */
uint32_t dx_image_load(dx_image *self, uint32_t data, uint32_t size, uint32_t info, uint32_t load_pixels);
int32_t dx_png_sig_cmp(uint32_t sig, uint32_t start, uint32_t count);                   /* FUN_004aa0b2: libpng's png_sig_cmp */
