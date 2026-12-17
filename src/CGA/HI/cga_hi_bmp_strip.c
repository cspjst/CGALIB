#include "cga_hi_bmp_strip.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#include "cga_hi_bmp.h"

cga_hi_bmp_strip_t* cga_hi_bmp_strip_new(cga_hi_bmp_t* bmp, uint16_t cell_height) {
    if (!bmp || !cell_height || bmp->height % cell_height != 0) { errno = EINVAL; goto error; }
    cga_hi_bmp_strip_t* strip = malloc(sizeof(*strip));
    if(!strip) { errno = ENOMEM; goto error; }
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
    FILE* f;
    uint32_t size;

}

cga_hi_bmp_strip_t* cga_hi_bmp_strip_load_raw(const char* file_path) {

}
