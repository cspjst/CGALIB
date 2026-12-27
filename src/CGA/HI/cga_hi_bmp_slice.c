/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#include "cga_hi_bmp_slice.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "cga_hi_bmp.h"

cga_hi_bmp_slice_t* cga_hi_bmp_slice_new(const cga_hi_bmp_t* bmp, uint16_t y, uint16_t height) {
    uint16_t bytewidth;
    uint16_t size;
    uint16_t offset;
    cga_hi_bmp_slice_t* slice;

    if (!bmp || y >= bmp->height || height > bmp->height - y) { errno = EINVAL; goto error; }    // no y + height wrap
    bytewidth = (bmp->width + 7) >> 3;
    size = bytewidth * height;
    if (!size) { errno = EINVAL; goto error; }                  // height 0
    offset = y * bytewidth;                                     // < block_size, no overflow
    slice = malloc(sizeof(*slice));
    if (!slice) { errno = ENOMEM; goto error; }
    slice->width = bmp->width;
    slice->height = height;
    slice->block_size = size;
    slice->block_count = bmp->block_count;
    for (uint16_t i = 0; i < slice->block_count; ++i)
        slice->blocks[i] = bmp->blocks[i] + offset;
    return slice;

error:
    perror(__FUNCTION__);
    return NULL;
}

void cga_hi_bmp_slice_free(cga_hi_bmp_slice_t* slice) {
    if (!slice) return;
    free(slice);
}
