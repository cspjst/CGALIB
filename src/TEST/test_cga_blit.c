#include "test_cga_blit.h"

#include <stdio.h>
#include <stdlib.h>

#include "../include/ENV/env_video_mode.h"

#include "../CGA/cga_types.h"
#include "../CGA/HI/cga_hi_bmp.h"
#include "../CGA/HI/cga_hi_bmp_pbm.h"
#include "../CGA/HI/cga_hi_blit.h"

void test_hi_blit_paste() {
    cga_point_t p;
    p.x = 272;
    p.y = 20;
    char file[] = "../img/cardpack.pbm";
    cga_hi_bmp_t* bmp = calloc(1, sizeof(*bmp));
    printf("file %s read %li bytes\n", file, cga_hi_bmp_load_pbm_P4(file, bmp, 0));
    if(!bmp->nblocks) return;
    //cga_hi_bmp_top(bmp);
    cga_hi_bmp_invert(bmp->data[0], bmp->data[0], bmp->size);
    //cga_hi_bmp_top(bmp);
    getchar();
    bios_video_mode_t old = env_set_video_mode(BIOS_CGA_GRAPHICS_MONOCHROME_640X200);
    cga_hi_blit_paste(bmp->data, p.u, bmp->width, 160);
    getchar();
    env_set_video_mode(old);
}


void test_blit() {
    test_hi_blit_paste();
}
