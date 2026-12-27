/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#ifndef CGA_HI_BMP_STRIP_H
#define CGA_HI_BMP_STRIP_H

#include <stdint.h>

#include "cga_hi_bmp.h"
#include "cga_hi_bmp_slice.h"

// file footer offsets, from the start of the footer after the bitmap data
#define CGA_HI_BMP_STRIP_FOOTER_CELL_HEIGHT     0
#define CGA_HI_BMP_STRIP_FOOTER_CELL_COUNT      2
#define CGA_HI_BMP_STRIP_FOOTER_SIZE            4

typedef struct {
    cga_hi_bmp_t* bmp;          // 0    DW   bitmap
    uint16_t cell_height;       // 4    W
    uint16_t cell_count;        // 6    W
} cga_hi_bmp_strip_t;

/**
 * wraps a loaded bitmap, takes ownership of bmp on success
 * cell_count = bmp->height / cell_height
 * NULL if bmp is NULL, cell_height is 0 or bmp->height % cell_height != 0
 */
cga_hi_bmp_strip_t* cga_hi_bmp_strip_new(cga_hi_bmp_t* bmp, uint16_t cell_height);

/**
 * frees the bitmap as well
 */
void cga_hi_bmp_strip_free(cga_hi_bmp_strip_t* strip);

/**
 * save bitmap strip as a raw file, a cga_hi_bmp_save_raw file followed by the cell fields
 *
 * file layout (little endian):
 *   0  W   width         pixels
 *   2  W   height        pixels, whole strip
 *   4  W   block_size    bytes per block
 *   6  W   block_count   number of blocks
 *   8  ..  block_count x block_size bytes, block 0 first
 *   then
 *   +0 W   cell_height   pixels, one cell
 *   +2 W   cell_count    number of cells in the strip
 *
 * on a failed write the partial file is removed
 * returns bytes written or 0
 */
uint32_t cga_hi_bmp_strip_save_raw(const char* file_path, const cga_hi_bmp_strip_t* strip);

/**
 * load a raw bitmap strip file written by cga_hi_bmp_strip_save_raw
 *
 * file layout (little endian): as cga_hi_bmp_strip_save_raw
 *
 * returns bitmap strip or NULL on error
 */
cga_hi_bmp_strip_t* cga_hi_bmp_strip_load_raw(const char* file_path);

/**
 * memory allocate a new slice, a view of cell n of the strip,
 * i.e. rows n * cell_height .. n * cell_height + cell_height - 1 of the strip's bitmap
 * @note 1. only the slice is allocated, its blocks point into the strip's blocks.
 * @note 2. valid only while the strip is extant
 * returns slice or NULL if strip is NULL or n >= cell_count
 */
cga_hi_bmp_slice_t* cga_hi_bmp_strip_slice(const cga_hi_bmp_strip_t* strip, uint16_t n);

#endif
