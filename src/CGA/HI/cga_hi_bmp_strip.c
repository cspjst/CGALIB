#include "cga_hi_bmp_strip.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "cga_hi_bmp.h"

cga_hi_bmp_strip_t* cga_hi_bmp_strip_new(cga_hi_bmp_t* bmp, uint16_t cell_height) {
    if (!bmp || !cell_height || bmp->height % cell_height != 0) { errno = EINVAL; goto error; }
    cga_hi_bmp_strip_t* strip = malloc(sizeof(*strip));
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
    if (!file_path || !strip) { errno = EINVAL; goto error; }
    // 1. the bitmap, save_raw creates the file and removes it on its own failure
    uint32_t size = cga_hi_bmp_save_raw(file_path, strip->bmp);
    if (!size) goto error;
    // 2. append the cell fields in struct order
    FILE* f = fopen(file_path, "ab");
    if (!f) { err = errno; goto discard; }           // a .CG8 without cell fields, remove it
    if (!fwrite(&strip->cell_height, sizeof(strip->cell_height), 1, f)) goto corrupt;
    size += sizeof(strip->cell_height);
    if (!fwrite(&strip->cell_count, sizeof(strip->cell_count), 1, f)) goto corrupt;
    size += sizeof(strip->cell_count);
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

}
