/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#include "cga_hi_bmp.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

cga_hi_bmp_t* cga_hi_bmp_init(cga_hi_bmp_t* bmp, uint16_t width, uint16_t height, uint16_t block_count) {
    uint16_t size;

    if (!bmp || block_count == 0 || block_count > CGA_HI_BMP_MAX_BLOCKS) { errno = EINVAL; goto error; }
    size = ((width + 7) >> 3) * height;
    if (!size) { errno = EINVAL; goto error; }
    bmp->width = width;
    bmp->height = height;
    bmp->block_size = size;
    bmp->block_count = block_count;
    for (uint16_t i = 0; i < CGA_HI_BMP_MAX_BLOCKS; ++i)    // all slots, so a later rise in block_count finds NULLs
        bmp->blocks[i] = NULL;
    return bmp;

error:
    perror(__FUNCTION__);
    return NULL;
}

void cga_hi_bmp_deinit(cga_hi_bmp_t* bmp) {
    if (!bmp) return;
    cga_hi_bmp_free_blocks(bmp, bmp->block_count);
}

cga_hi_bmp_t* cga_hi_bmp_new(uint16_t width, uint16_t height, uint16_t block_count) {
    cga_hi_bmp_t* bmp;

    bmp = malloc(sizeof(*bmp));
    if (!bmp) { errno = ENOMEM; goto error; }
    if (!cga_hi_bmp_init(bmp, width, height, block_count)) goto release;     // init reports the error
    return bmp;

release:
    free(bmp);
    return NULL;
error:
    perror(__FUNCTION__);
    return NULL;
}

void cga_hi_bmp_free(cga_hi_bmp_t* bmp) {
    if (!bmp) return;
    cga_hi_bmp_deinit(bmp);
    free(bmp);
}

uint32_t cga_hi_bmp_save_raw(const char* file_path, const cga_hi_bmp_t* bmp) {
    int i, err;
    FILE* f;
    uint32_t size;

    if (!file_path || !bmp) { errno = EINVAL; goto error; }
    if (bmp->block_count == 0 || bmp->block_count > CGA_HI_BMP_MAX_BLOCKS) { errno = EINVAL; goto error; }
    for (i = 0; i < bmp->block_count; ++i)
        if (!bmp->blocks[i]) { errno = EINVAL; goto error; }
    f = fopen(file_path, "wb");
    if (!f) goto error;
    size = CGA_HI_BMP_OFFSET_BLOCKS;                  // header only, no stale pointers
    if (!fwrite(bmp, size, 1, f)) goto corrupt;
    for (i = 0; i < bmp->block_count; ++i) {
        if (!fwrite(bmp->blocks[i], bmp->block_size, 1, f)) goto corrupt;
        size += bmp->block_size;
    }
    if (fclose(f) == EOF) { err = EIO; goto discard; }
    return size;

corrupt:
    err = EIO;
    fclose(f);
discard:
    remove(file_path);
    fprintf(stderr, "write failed, %s removed\n", file_path);
    errno = err;
error:
    perror(__FUNCTION__);
    return 0;
}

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
 * the stored size is checked against the size calculated from width x height
 * returns bitmap or NULL on error
 */
cga_hi_bmp_t* cga_hi_bmp_load_raw(const char* file_path) {
    int err;                    // errno preserved across cleanup
    FILE* f;
    cga_hi_bmp_t* bmp;
    uint16_t hdr[CGA_HI_BMP_OFFSET_BLOCKS >> 1];  // width, height, block_size, block_count
    uint16_t i;

    // 1. open and read the header
    if (!file_path) { errno = EINVAL; goto error; }
    f = fopen(file_path, "rb");
    if (!f) { err = errno; fprintf(stderr, "file \"%s\" cannot be opened\n", file_path); errno = err; goto error; }   // perror gives the reason
    if (!fread(hdr, sizeof hdr, 1, f)) { errno = EIO; goto close; }
    // 2. create the bitmap, cga_hi_bmp_new validates dimensions and block_count
    bmp = cga_hi_bmp_new(hdr[CGA_HI_BMP_OFFSET_WIDTH >> 1],
                         hdr[CGA_HI_BMP_OFFSET_HEIGHT >> 1],
                         hdr[CGA_HI_BMP_OFFSET_BLOCK_COUNT >> 1]);
    if (!bmp) goto close;
    // 3. stored size must agree, catches corrupt or foreign files
    if (bmp->block_size != hdr[CGA_HI_BMP_OFFSET_BLOCK_SIZE >> 1]) { errno = EINVAL; goto release; }
    // 4. allocate and read each data block in order
    if (!cga_hi_bmp_alloc_blocks(bmp, bmp->block_count)) goto release;
    for (i = 0; i < bmp->block_count; ++i)
        if (!fread(bmp->blocks[i], bmp->block_size, 1, f)) { errno = EIO; goto release; }
    fclose(f);                  // read only, nothing to flush
    return bmp;

release:
    err = errno;
    cga_hi_bmp_free(bmp);       // frees all blocks and struct
    errno = err;
close:
    err = errno;
    if (feof(f)) fprintf(stderr, "file \"%s\" is shorter than expected\n", file_path);
    fclose(f);
    errno = err;                                    // undo any clobbering by cleanup
error:
    perror(__FUNCTION__);
    return NULL;
}

char** cga_hi_bmp_alloc_blocks(cga_hi_bmp_t* bmp, uint16_t block_count) {
    if (!bmp || block_count == 0 || block_count > bmp->block_count) { errno = EINVAL; goto error; }
    for (uint16_t i = 0; i < block_count; ++i)
        if (!cga_hi_bmp_alloc_block(bmp, i)) goto release;
    return bmp->blocks;
release:
    cga_hi_bmp_free_blocks(bmp, block_count);
error:
    perror(__FUNCTION__);
    return NULL;
}

void cga_hi_bmp_free_blocks(cga_hi_bmp_t* bmp, uint16_t block_count) {
    if (!bmp || block_count > bmp->block_count) goto error;
    for (uint16_t i = 0; i < block_count; ++i)
        cga_hi_bmp_free_block(bmp, i);
    return;
error:
    errno = EINVAL;
    perror(__FUNCTION__);
}

char* cga_hi_bmp_alloc_block(cga_hi_bmp_t* bmp, uint16_t i) {
    if (!bmp || i >= bmp->block_count) { errno = EINVAL; goto error; }
    if (bmp->blocks[i]) return bmp->blocks[i];
    bmp->blocks[i] = malloc(bmp->block_size);
    if (!bmp->blocks[i]) { errno = ENOMEM; goto error; }
    return bmp->blocks[i];
error:
    perror(__FUNCTION__);
    return NULL;
}

void cga_hi_bmp_free_block(cga_hi_bmp_t* bmp, uint16_t i) {
    if (!bmp || i >= bmp->block_count) { errno = EINVAL; goto error; }
    free(bmp->blocks[i]);
    bmp->blocks[i] = NULL;
    return;
error:
    perror(__FUNCTION__);
}


void cga_hi_bmp_top(const cga_hi_bmp_t* bmp) {
    if (!bmp) { errno = EINVAL; goto error; }
    uint16_t n = (bmp->block_size < CGA_HI_BMP_TOP_BYTES) ? bmp->block_size : CGA_HI_BMP_TOP_BYTES;
    printf("cga_hi_bmp_t @%p\n%u x %u pixels, %u bytes x %u block(s)\n",
           (void*)bmp, bmp->width, bmp->height, bmp->block_size, bmp->block_count);
    for (uint16_t i = 0; i < bmp->block_count; ++i) {
        printf("[%u] %p ", i, (void*)bmp->blocks[i]);
        if (bmp->blocks[i])
            for (uint16_t j = 0; j < n; ++j)
                printf("%02X ", (unsigned char)bmp->blocks[i][j]);
        else
            printf("NULL");
        printf("\n");
    }
    return;
error:
    perror(__FUNCTION__);
}
