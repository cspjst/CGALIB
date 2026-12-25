/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#include "cga_hi_bmp_pbm.h"

#include <stdint.h>
#include <stdio.h>
#include <errno.h>

#define PBM_MAGIC_P4    0x3450u
#define PBM_LINE_SIZE   80

cga_hi_bmp_t* cga_hi_bmp_load_pbm(const char* file_path, uint16_t block_count) {
    char line[PBM_LINE_SIZE];
    FILE* f;
    cga_hi_bmp_t* bmp = NULL;
    uint16_t width, height;

    if (!file_path) { errno = EINVAL; goto error; }
    f = fopen(file_path, "rb");
    if (!f) goto error;
    if (!fgets(line, PBM_LINE_SIZE, f)) goto close;
    if (*(uint16_t*)line != PBM_MAGIC_P4) { fprintf(stderr, "file \"%s\" not PB4 raw binary raster\n", file_path); errno = EINVAL; goto close; }
    while (fgets(line, sizeof(line), f) && (line[0] == '#')) {}
    if (sscanf(line, "%hu %hu", &width, &height) != 2) { errno = EINVAL; goto close; }
    bmp = cga_hi_bmp_new(width, height, block_count);
    if (!bmp) goto close;
    if (!cga_hi_bmp_alloc_blocks(bmp, block_count)) goto release;
    if (!fread(bmp->blocks[0], bmp->block_size, 1, f)) { errno = EINVAL; goto release; }
    fclose(f);
    return bmp;

release:
    cga_hi_bmp_free(bmp);
close:
    if (feof(f)) fprintf(stderr, "file \"%s\" is shorter than expected\n", file_path);
    fclose(f);
error:
    fprintf(stderr, "file \"%s\" caused error in function:\n", file_path);
    perror(__FUNCTION__);
    return NULL;
}

uint32_t cga_hi_bmp_save_pbm(const char* file_path, const cga_hi_bmp_t* bmp) {
    FILE* f;
    int n;
    int err;

    if (!file_path || !bmp || !bmp->blocks[0]) { errno = EINVAL; goto error; }
    f = fopen(file_path, "wb");
    if (!f) goto error;
    n = fprintf(f, "P4\n%u %u\n", bmp->width, bmp->height);
    if (n < 0) goto corrupt;
    if (!fwrite(bmp->blocks[0], bmp->block_size, 1, f)) goto corrupt;
    if (fclose(f) == EOF) { err = EIO; goto discard; }
    return (uint32_t)n + bmp->block_size;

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
