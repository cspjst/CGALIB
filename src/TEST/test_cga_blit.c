#include "test_cga_blit.h"

#include <stdio.h>
#include <stdlib.h>

#include "../include/ENV/env_video_mode.h"

#include "../CGA/cga_types.h"
#include "../CGA/HI/cga_hi_bmp.h"
#include "../CGA/HI/cga_hi_bmp_pbm.h"
#include "../CGA/HI/cga_hi_blit.h"
//#include "../CGA/HI/cga_hi_cls.h"
#include "../CGA/cga_sync.h"

void test_hi_blit_paste() {
    cga_point_t p;
    char file[] = "../img/cardpack.pbm";
    cga_hi_bmp_t* bmp = cga_hi_bmp_load_pbm_P4(file, 8);
    if(!bmp) return;
    printf("file %s read %u bytes\n", file, bmp->size);
    if(!cga_hi_bmp_invert(bmp->data[0], bmp->data[0], bmp->size)) goto release;
    printf("file %s inverted\n", file);
    if(!cga_hi_bmp_rotate_right_all(bmp)) goto release;
    printf("file %s rotated x %u\n", file, bmp->nblocks);
    printf("switch mode press <ENTER>\n");
    getchar();
    bios_video_mode_t old = env_set_video_mode(BIOS_CGA_GRAPHICS_MONOCHROME_640X200);
    for(uint16_t i = 0; i < 8; ++i) {
        p.x = 272 + i * 9;              // byte step + i pixel offset, so x & 7 == i
        p.y = 4 + i * 4;                // 4 + 28 + 160 = 192, fits in 200 lines
        cga_sync();
        cga_hi_blit_paste(bmp->data, p.u, bmp->width, 160);
        getchar();
    }
    getchar();
    env_set_video_mode(old);
release:
    cga_hi_bmp_free(bmp);
}

void test_blit() {
    test_hi_blit_paste();
}
