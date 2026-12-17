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

#endif
