/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#ifndef CGA_HI_BMP_TRANSFORM_H
#define CGA_HI_BMP_TRANSFORM_H

#include <stdint.h>

/**
 * invert bitmap data, src and dst may be the same
 * returns dst or NULL on error
 */
char* cga_hi_bmp_invert(char* src, char* dst, uint16_t size);

#endif
