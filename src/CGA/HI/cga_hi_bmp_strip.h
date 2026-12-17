#ifndef CGA_HI_BMP_STRIP_H
#define CGA_HI_BMP_STRIP_H

#include <stdint.h>

#include "cga_hi_bmp.h"

typedef struct{
    uint16_t block_count;
    uint16_t block_width;
    uint16_t block_height;
    cga_hi_bmp_t* strip;
} cga_hi_bmp_strip_t;

/**
 * wraps a loaded bitmap, takes ownership of bmp on success
 * block_width = bmp->width, block_count = bmp->height / block_height
 * NULL if bmp is NULL, block_height is 0 or bmp->height % block_height != 0
 */
cga_hi_bmp_strip_t* cga_hi_bmp_strip_new(cga_hi_bmp_t* bmp, uint16_t block_height);

/**
 * frees the bitmap as well
 */
void cga_hi_bmp_strip_free(cga_hi_bmp_strip_t* strip);

/**
 * save bitmap strip as a raw file, a cga_hi_bmp_save_raw file followed by the strip fields
 *
 * file layout (little endian):
 *   0  W   width         pixels
 *   2  W   height        pixels, whole strip
 *   4  W   size          bytes per data block
 *   6  W   nblocks       number of data blocks
 *   8  ..  nblocks x size bytes of data, block 0 first
 *   then
 *   +0 W   block_count   number of bitmaps in the strip
 *   +2 W   block_width   pixels
 *   +4 W   block_height  pixels, one bitmap
 *
 * on a failed write the partial file is removed
 * returns bytes written or 0
 */
uint32_t cga_hi_bmp_strip_save_raw(const char* file_path, const cga_hi_bmp_strip_t* strip);

/**
 * load a raw bitmap strip file written by cga_hi_bmp_strip_save_raw
 *
 * file layout (little endian):
 *   as cga_hi_bmp_strip_save_raw
 *
 * returns bitmap strip or NULL on error
 */
cga_hi_bmp_strip_t* cga_hi_bmp_strip_load_raw(const char* file_path);

#endif
