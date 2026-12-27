/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#include "cga_hi_bmp_strip.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "cga_hi_bmp.h"
#include "cga_hi_bmp_slice.h"

cga_hi_bmp_strip_t* cga_hi_bmp_strip_new(cga_hi_bmp_t* bmp, uint16_t cell_height) {
    cga_hi_bmp_strip_t* strip;

    if (!bmp || !cell_height || bmp->height % cell_height != 0) { errno = EINVAL; goto error; }
    strip = malloc(sizeof(*strip));
    if (!strip) { errno = ENOMEM; goto error; }
    strip->bmp = bmp;
    strip->cell_height = cell_height;
    strip->cell_count = bmp->height / cell_height;
    return strip;

error:
    perror(__FUNCTION__);
    return NULL;
}

void cga_hi_bmp_strip_free(cga_hi_bmp_strip_t* strip) {
    if (!strip) return;
    cga_hi_bmp_free(strip->bmp);
    free(strip);
}

uint32_t cga_hi_bmp_strip_save_raw(const char* file_path, const cga_hi_bmp_strip_t* strip) {
    int err;
    FILE* f;
    uint32_t size;
    uint16_t ftr[CGA_HI_BMP_STRIP_FOOTER_SIZE >> 1];    // cell_height, cell_count

    if (!file_path || !strip) { errno = EINVAL; goto error; }
    // 1. the bitmap, save_raw creates the file and removes it on its own failure
    size = cga_hi_bmp_save_raw(file_path, strip->bmp);
    if (!size) goto error;
    // 2. append the footer
    ftr[CGA_HI_BMP_STRIP_FOOTER_CELL_HEIGHT >> 1] = strip->cell_height;
    ftr[CGA_HI_BMP_STRIP_FOOTER_CELL_COUNT >> 1] = strip->cell_count;
    f = fopen(file_path, "ab");
    if (!f) { err = errno; goto discard; }           // a .CG8 without a footer, remove it
    if (!fwrite(ftr, sizeof ftr, 1, f)) goto corrupt;
    size += sizeof ftr;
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

cga_hi_bmp_strip_t* cga_hi_bmp_strip_load_raw(const char* file_path) {
    int err;
    FILE* f;
    cga_hi_bmp_t* bmp;
    cga_hi_bmp_strip_t* strip;
    uint16_t ftr[CGA_HI_BMP_STRIP_FOOTER_SIZE >> 1];    // cell_height, cell_count

    // 1. open and read bitmap
    if (!file_path) { errno = EINVAL; goto error; }
    f = fopen(file_path, "rb");
    if (!f) { err = errno; fprintf(stderr, "file \"%s\" cannot be opened\n", file_path); errno = err; goto error; }   // perror gives the reason
    bmp = cga_hi_bmp_load_raw(file_path);
    if (!bmp) goto close;
    // 2. read strip footer, the end of the file
    if (fseek(f, -(long)sizeof ftr, SEEK_END)) { errno = EIO; goto release; }
    if (!fread(ftr, sizeof ftr, 1, f)) { errno = EIO; goto release; }
    // 3. wrap the bitmap, new checks cell_height divides the height exactly
    strip = cga_hi_bmp_strip_new(bmp, ftr[CGA_HI_BMP_STRIP_FOOTER_CELL_HEIGHT >> 1]);
    if (!strip) { errno = EIO; goto release; }
    if (strip->cell_count != ftr[CGA_HI_BMP_STRIP_FOOTER_CELL_COUNT >> 1]) { cga_hi_bmp_strip_free(strip); errno = EIO; goto close; }   // frees bmp too
    fclose(f);                  // read only, nothing to flush
    return strip;

release:
    err = errno;
    cga_hi_bmp_free(bmp);       // frees bmp on failed footer
    errno = err;
close:
    err = errno;
    if (feof(f)) fprintf(stderr, "file \"%s\" is shorter than expected\n", file_path);
    fclose(f);
    errno = err;
error:
    perror(__FUNCTION__);
    return NULL;
}

cga_hi_bmp_slice_t* cga_hi_bmp_strip_slice(const cga_hi_bmp_strip_t* strip, uint16_t n) {
    cga_hi_bmp_slice_t* slice;

    if (!strip || n >= strip->cell_count) { errno = EINVAL; goto error; }
    slice = cga_hi_bmp_slice_new(strip->bmp, n * strip->cell_height, strip->cell_height);
    if (!slice) goto error;
    return slice;

error:
    perror(__FUNCTION__);
    return NULL;
}
