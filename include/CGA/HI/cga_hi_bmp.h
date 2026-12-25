/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#ifndef CGA_HI_BMP_H
#define CGA_HI_BMP_H

#include <stdint.h>

#define CGA_HI_BMP_MAX_BLOCKS           8

#define CGA_HI_BMP_OFFSET_WIDTH         0
#define CGA_HI_BMP_OFFSET_HEIGHT        2
#define CGA_HI_BMP_OFFSET_BLOCK_SIZE    4
#define CGA_HI_BMP_OFFSET_BLOCK_COUNT   6
#define CGA_HI_BMP_OFFSET_BLOCKS        8

#define CGA_HI_BMP_TOP_BYTES            16

typedef struct {
    uint16_t width;                         // 0    W   mode 6 = 0..639, mode 4 = 0..319
    uint16_t height;                        // 2    W   modes 4 and 6 = 0..199
    uint16_t block_size;                    // 4    W   bytes per block, max 64K
    uint16_t block_count;                   // 6    W   number of blocks, 1, 8 preshifts or other combination
    char* blocks[CGA_HI_BMP_MAX_BLOCKS];    // 8    DW x 8
} cga_hi_bmp_t;                             // 40 bytes

typedef struct {
    uint16_t width;                             // 0    W   as the parent bitmap
    uint16_t height;                            // 2    W   rows in the slice
    uint16_t block_size;                        // 4    W   bytes per block in the slice
    uint16_t block_count;                       // 6    W   as the parent bitmap
    const char* blocks[CGA_HI_BMP_MAX_BLOCKS];  // 8    DW x 8   point into the parent's blocks
} cga_hi_bmp_slice_t;                           // 40 bytes, owns nothing


/**
 * memory allocate a new bitmap with block_count null block pointers
 */
cga_hi_bmp_t* cga_hi_bmp_new(uint16_t width, uint16_t height, uint16_t block_count);

/**
 * free up all of the memory used by a bitmap
 */
void cga_hi_bmp_free(cga_hi_bmp_t* bmp);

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

/**
 * save bitmap as a raw file, a minimal header followed by the blocks
 *
 * file layout (little endian):
 *   0  W   width         pixels
 *   2  W   height        pixels
 *   4  W   block_size    bytes per block
 *   6  W   block_count   number of blocks
 *   8  ..  block_count x block_size bytes, block 0 first
 *
 * returns bytes written or 0
 */
uint32_t cga_hi_bmp_save_raw(const char* file_path, const cga_hi_bmp_t* bmp);

/**
 * load a raw bitmap file written by cga_hi_bmp_save_raw
 *
 * file layout (little endian):
 *   0  W   width         pixels
 *   2  W   height        pixels
 *   4  W   block_size    bytes per block
 *   6  W   block_count   number of blocks
 *   8  ..  block_count x block_size bytes, block 0 first
 *
 * returns bitmap or NULL on error
 */
cga_hi_bmp_t* cga_hi_bmp_load_raw(const char* file_path);

/**
 * memory allocate block_count blocks
 * returns pointer to the blocks array or NULL on error
 */
char** cga_hi_bmp_alloc_blocks(cga_hi_bmp_t* bmp, uint16_t block_count);

/**
 * free up block_count blocks
 */
void cga_hi_bmp_free_blocks(cga_hi_bmp_t* bmp, uint16_t block_count);

/**
 * memory allocate a block
 * returns pointer to block or NULL on error
 */
char* cga_hi_bmp_alloc_block(cga_hi_bmp_t* bmp, uint16_t i);

/**
 * free up a block
 */
void cga_hi_bmp_free_block(cga_hi_bmp_t* bmp, uint16_t i);

/**
 * invert bitmap data, src and dst may be the same
 * returns dst or NULL on error
 */
char* cga_hi_bmp_invert(char* src, char* dst, uint16_t size);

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

/**
 * dump bitmap header and first CGA_HI_BMP_TOP_BYTES bytes of each block
 */
void cga_hi_bmp_top(const cga_hi_bmp_t* bmp);

#endif
