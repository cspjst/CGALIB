#include "test_cga_blit.h"

#include <stdio.h>

#include "../include/ENV/env_video_mode.h"

#include "../CGA/cga_types.h"
#include "../CGA/HI/cga_hi_bmp.h"
#include "../CGA/HI/cga_hi_bmp_pbm.h"
#include "../CGA/HI/cga_hi_blit.h"
//#include "../CGA/HI/cga_hi_cls.h"
#include "../CGA/cga_sync.h"
#include "../CGA/HI/cga_hi_fgcol.h"

void test_hi_blit_paste() {
    cga_point_t p;
    char file[] = "..\\img\\cardpack.cg8";
    cga_hi_bmp_t* bmp = cga_hi_bmp_load_raw(file);    // already inverted and preshifted by pbm2cg8
    if(!bmp) return;
    printf("file %s read %u x %u bytes\n", file, bmp->nblocks, bmp->size);
    printf("switch mode press <ENTER>\n");
    getchar();
    bios_video_mode_t old = env_set_video_mode(BIOS_CGA_GRAPHICS_MONOCHROME_640X200);
    for(uint16_t i = 0; i < 8; ++i) {
        p.x = 272 + i * 9;              // byte step + i pixel offset, so x & 7 == i
        p.y = 4 + i * 4;                // 4 + 28 + 160 = 192, fits in 200 lines
        cga_sync();
        cga_hi_blit_paste((const char**)bmp->data, p.u, bmp->width, 160);
        getchar();
    }
    getchar();
    env_set_video_mode(old);
    cga_hi_bmp_free(bmp);
}

void test_hi_screen_paste() {
    char file[] = "..\\img\\jokerneg.pbm";
    cga_hi_bmp_t* bmp = cga_hi_bmp_load_pbm_P4(file, 1);    // already inverted by pbm2neg
    if(!bmp) return;
    printf("file %s read %u x %u, %u bytes\n", file, bmp->width, bmp->height, bmp->size);
    if(bmp->width != 640 || bmp->height != 200) {
        printf("not a 640 x 200 screen image\n");
        cga_hi_bmp_free(bmp);
        return;
    }
    printf("switch mode press <ENTER>\n");
    getchar();
    bios_video_mode_t old = env_set_video_mode(BIOS_CGA_GRAPHICS_MONOCHROME_640X200);
    cga_hi_set_foreground_colour(CGA_YELLOW);
    cga_sync();
    cga_hi_screen_paste(bmp->data[0]);
    getchar();
    env_set_video_mode(old);
    cga_hi_bmp_free(bmp);
}

void test_blit() {
    //test_hi_blit_paste();
    test_hi_screen_paste();
}
