/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#ifndef CGA_TYPES_H
#define CGA_TYPES_H

#include <stdint.h>

/**
 * screen position in pixels
 */
typedef union {
    uint32_t u;         // packed: 0xYYYYXXXX, y in the high word, x in the low
    struct {
        uint16_t x;     // 0    W   column, mode 6 = 0..639, mode 4 = 0..319
        uint16_t y;     // 2    W   row, modes 4 and 6 = 0..199
    };
} cga_point_t;

/**
 * size in pixels
 */
typedef union {
    uint32_t u;         // packed: 0xHHHHWWWW, height in the high word, width in the low
    struct {
        uint16_t w;     // 0    W   width
        uint16_t h;     // 2    W   height
    };
} cga_dim_t;

/**
 * rectangle as a size and a top left position
 */
typedef union {
    uint64_t u;         // packed: 0xYYYYXXXXHHHHWWWW, point in the high dword, dim in the low
    struct {
        cga_dim_t   dim;    // 0    DW  width and height
        cga_point_t point;  // 4    DW  top left corner
    };
} cga_rect_t;

#endif
