#ifndef CGA_HI_BMP_H
#define CGA_HI_BMP_H

#include <stdint.h>

#define CGA_BMP_HI_MAX_DATA_BLOCKS  8

#define CGA_BMP_HI_OFFSET_WIDTH     0
#define CGA_BMP_HI_OFFSET_HEIGHT    2
#define CGA_BMP_HI_OFFSET_SIZE      4
#define CGA_BMP_HI_OFFSET_NBLOCKS   6
#define CGA_BMP_HI_OFFSET_DATA      8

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

void cga_hi_bmp_invert(char* src, char* dst, uint16_t size);

void cga_hi_bmp_rotate_right(char* src, char* dst, uint16_t w, uint16_t h);

void cga_hi_bmp_top(const cga_hi_bmp_t* bmp);

uint32_t cga_hi_bmp_save_raw(const char* file_path, const cga_hi_bmp_t* bmp);

uint32_t cga_hi_bmp_load_raw(const char* file_path, cga_hi_bmp_t* bmp);

#endif
