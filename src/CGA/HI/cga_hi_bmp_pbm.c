#include "cga_hi_bmp_pbm.h"

#include <stdint.h>
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>

#define PBM_MAGIC_P4    0x3450u
#define PBM_LINE_SIZE   80

cga_hi_bmp_t* cga_hi_bmp_load_pbm_P4(const char* file_path, uint16_t nblocks) {
    char line[PBM_LINE_SIZE];
    FILE* f;
    cga_hi_bmp_t* bmp = NULL;
    uint16_t width, height;

    if(!file_path) { errno = EINVAL; goto error; }
    f = fopen(file_path, "rb");
    if(!f) goto error;
    if(!fgets(line, PBM_LINE_SIZE, f)) goto close;
    if(*(uint16_t*)line != PBM_MAGIC_P4) { fprintf(stderr, "file \"%s\" not PB4 raw binary raster\n", file_path); errno = EINVAL; goto close; }
    while (fgets(line, sizeof(line), f) && (line[0] == '#')) {}
    if (sscanf(line, "%hu %hu", &width, &height) != 2) { errno = EINVAL; goto close; }
    bmp = cga_hi_bmp_new(width, height, nblocks);
    if(!bmp) goto close;
    if(!cga_hi_bmp_alloc_data(bmp, nblocks)) goto release;
    if(!fread(bmp->data[0], bmp->size, 1, f)) { errno = EINVAL; goto release; }
    fclose(f);
    return bmp;

release:
    cga_hi_bmp_free(bmp);
close:
    if(feof(f)) fprintf(stderr, "file \"%s\" is shorter than expected\n", file_path);
    fclose(f);
error:
    fprintf(stderr, "file \"%s\" caused error in function:\n", file_path);
    perror(__FUNCTION__);
    return NULL;
}
