/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#ifndef CGA_HI_BMP_SLICE_H
#define CGA_HI_BMP_SLICE_H

#include <stdint.h>

#include "cga_hi_bmp.h"

typedef struct {
    uint16_t width;                             // 0    W   as the parent bitmap
    uint16_t height;                            // 2    W   rows in the slice
    uint16_t block_size;                        // 4    W   bytes per block in the slice
    uint16_t block_count;                       // 6    W   as the parent bitmap
    const char* blocks[CGA_HI_BMP_MAX_BLOCKS];  // 8    DW x 8   point into the parent's blocks
} cga_hi_bmp_slice_t;                           // 40 bytes, owns nothing

/**
 * initialise a slice in place, e.g. on the stack or in another struct, a view of rows y..y+height-1 of a bitmap
 * its blocks point into the blocks of the bitmap, valid only while the bitmap is extant
 * returns slice or NULL if slice or bmp is NULL, height is 0 or the rows run past bmp->height
 * @note a slice owns nothing, so one from init needs no release; never cga_hi_bmp_slice_free it
 */
cga_hi_bmp_slice_t* cga_hi_bmp_slice_init(cga_hi_bmp_slice_t* slice, const cga_hi_bmp_t* bmp, uint16_t y, uint16_t height);

/**
 * memory allocate a new slice, a view of rows y..y+height-1 of a bitmap
 * only the slice is allocated, its blocks point into the blocks of the bitmap
 * valid only while the bitmap is extant
 * returns slice or NULL if bmp is NULL, height is 0 or the rows run past bmp->height
 */
cga_hi_bmp_slice_t* cga_hi_bmp_slice_new(const cga_hi_bmp_t* bmp, uint16_t y, uint16_t height);

/**
 * free up the memory used by a slice
 * @note the parent bitmap is untouched
 */
void cga_hi_bmp_slice_free(cga_hi_bmp_slice_t* slice);

#endif
