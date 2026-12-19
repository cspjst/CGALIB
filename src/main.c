/*
#include "CGA/cga_puts.h"
#include "TEST/test_cga_blit.h"

int main() {
    cga_puts("Test CGALIB!");
    test_blit();
    return 0;
}
*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "include/BIOS/bios_clock_services.h"
#include "include/BIOS/bios_clock_constants.h"

#include "CGA/HI/cga_hi_bmp.h"
#include "CGA/HI/cga_hi_bmp_pbm.h"
#include "CGA/HI/cga_hi_bmp_strip.h"

#define NARGS   3
#define NBLOCKS CGA_HI_BMP_MAX_BLOCKS
#define ST8_EXT ".ST8"
#define USAGE   "usage: pbm2str8 <file.pbm> <cell height>\n"

int do_convert(const char* in_file, const char* out_file, uint16_t cell_height) {
    bios_ticks_since_midnight_t t1, t2;
    cga_hi_bmp_strip_t* strip;
    bios_read_system_clock(&t1);
    cga_hi_bmp_t* bmp = cga_hi_bmp_load_pbm(in_file, NBLOCKS);
    if (!bmp) return 1;
    if (bmp->height % cell_height) {
        fprintf(stderr, "file \"%s\" height %u is not a multiple of cell height %u\n",
                in_file, bmp->height, cell_height);
        goto release;
    }
    if (!cga_hi_bmp_invert(bmp->blocks[0], bmp->blocks[0], bmp->block_size)) goto release;  // PBM 1 = black, CGA 1 = white
    if (!cga_hi_bmp_rotate_right_all(bmp)) goto release;                          // blocks 1..7 from block 0
    strip = cga_hi_bmp_strip_new(bmp, cell_height);
    if (!strip) goto release;                                                     // bmp still ours
    if (!cga_hi_bmp_strip_save_raw(out_file, strip)) goto free_strip;
    bios_read_system_clock(&t2);
    printf("%s -> %s %u x %u x %u blocks, %u cells x %u high, conversion time = %fsec\n",
           in_file, out_file, bmp->width, bmp->height, bmp->block_count,
           strip->cell_count, strip->cell_height,
           (double)(t2 - t1) / BIOS_TICKS_PER_SECOND);
    cga_hi_bmp_strip_free(strip);                                                 // frees bmp too
    return 0;

free_strip:
    cga_hi_bmp_strip_free(strip);
    return 1;
release:
    cga_hi_bmp_free(bmp);
    return 1;
}

int main(int argc, char* argv[]) {
    char st8file[_MAX_PATH];
    char* end;
    unsigned long n;

    if (argc != NARGS) {
        fprintf(stderr, USAGE);
        return 1;
    }
    // 1. cell height, 1..65535 and nothing after the digits
    n = strtoul(argv[2], &end, 10);
    if (end == argv[2] || *end || n == 0 || n > 0xFFFFu) {
        fprintf(stderr, "cell height \"%s\" not 1..65535\n", argv[2]);
        return 1;
    }
    // 2. output name, same drive, path and name with .ST8 in place of any extension
    if (strlen(argv[1]) + sizeof(ST8_EXT) > _MAX_PATH) {
        fprintf(stderr, "path \"%s\" too long\n", argv[1]);
        return 1;
    }
    strcpy(st8file, argv[1]);
    char* name = strrchr(st8file, '\\');
    if (!name) name = strrchr(st8file, ':');
    name = name ? name + 1 : st8file;
    char* ext = strrchr(name, '.');
    if (ext) *ext = '\0';               // no extension: append one
    strcat(st8file, ST8_EXT);
    return do_convert(argv[1], st8file, (uint16_t)n);
}
