/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#ifndef CGA_HI_BMP_ROTATE_H
#define CGA_HI_BMP_ROTATE_H

#include <stdint.h>

#include "cga_hi_bmp.h"

/**
 * rotate bitmap one pixel right, rightmost pixel wraps to leftmost
 * returns dst or NULL on error
 */
char* cga_hi_bmp_rotate_right(char* src, char* dst, uint16_t w, uint16_t h);

/**
 * fill blocks 1..block_count-1 with successive 1 pixel right rotations of block 0
 * returns bmp or NULL on error
 */
cga_hi_bmp_t* cga_hi_bmp_rotate_right_all(cga_hi_bmp_t* bmp);

#endif
