#ifndef CGA_HI_BMP_H
#define CGA_HI_BMP_H

#include <stdint.h>

#define CGA_BMP_HI_MAX_DATA_BLOCKS  8

#define CGA_BMP_HI_OFFSET_WIDTH     0
#define CGA_BMP_HI_OFFSET_HEIGHT    2
#define CGA_BMP_HI_OFFSET_SIZE      4
#define CGA_BMP_HI_OFFSET_NBLOCKS   6
#define CGA_BMP_HI_OFFSET_DATA      8

#define CGA_BMP_HI_TOP_BYTES        16

typedef struct {
    uint16_t width;     // 0    W   mode 6 = 0..639, mode 4 = 0..319
    uint16_t height;    // 2    W   modes 4 and 6 = 0..199
    uint16_t size;      // 4    W   data block size bytes max 64K
    uint16_t nblocks;   // 6    W   number of data blocks 1 or 8 shift optimised or other combination
    char* data[CGA_BMP_HI_MAX_DATA_BLOCKS]; // 8    DW x 4
} cga_hi_bmp_t;         // 40 bytes

/**
 * memory allocate a new bitmap with nblocks null data pointers
 */
cga_hi_bmp_t* cga_hi_bmp_new(uint16_t width, uint16_t height, uint16_t nblocks);

/**
 * free up all of the memory used by a bitmap
 */
void cga_hi_bmp_free(cga_hi_bmp_t* bmp);

/**
 * memory allocate nblocks of data
 * returns pointer to data array or NULL on error
 */
char** cga_hi_bmp_alloc_data(cga_hi_bmp_t* bmp, uint16_t nblocks);

/**
 * free up nblocks of data
 */
void cga_hi_bmp_free_data(cga_hi_bmp_t* bmp, uint16_t nblocks);

/**
 * memory allocate a block of data
 * returns pointer to block or NULL on error
 */
char* cga_hi_bmp_alloc_block(cga_hi_bmp_t* bmp, uint16_t i);

/**
 * free up a block of data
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
 * fill blocks 1..nblocks-1 with successive 1 pixel right rotations of block 0
 * returns bmp or NULL on error
 */
cga_hi_bmp_t* cga_hi_bmp_rotate_right_all(cga_hi_bmp_t* bmp);

/**
 * dump bitmap header and first CGA_BMP_HI_TOP_BYTES bytes of each block
 */
void cga_hi_bmp_top(const cga_hi_bmp_t* bmp);

/**
 * save bitmap as a raw file, a minimal header followed by the data blocks
 *
 * file layout (little endian):
 *   0  W   width     pixels
 *   2  W   height    pixels
 *   4  W   size      bytes per data block
 *   6  W   nblocks   number of data blocks
 *   8  ..  nblocks x size bytes of data, block 0 first
 *
 * returns bytes written or 0
 */
uint32_t cga_hi_bmp_save_raw(const char* file_path, const cga_hi_bmp_t* bmp);

/**
 * load a raw bitmap file written by cga_hi_bmp_save_raw
 *
 * file layout (little endian):
 *   0  W   width     pixels
 *   2  W   height    pixels
 *   4  W   size      bytes per data block
 *   6  W   nblocks   number of data blocks
 *   8  ..  nblocks x size bytes of data, block 0 first
 *
 * returns bitmap or NULL on error
 */
cga_hi_bmp_t* cga_hi_bmp_load_raw(const char* file_path);

#endif
