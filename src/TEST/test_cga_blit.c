#include "test_cga_blit.h"

#include <stdio.h>
#include <stdlib.h>

#include "../include/ENV/env_video_mode.h"

#include "../CGA/cga_types.h"
#include "../CGA/HI/cga_hi_bmp.h"
#include "../CGA/HI/cga_hi_bmp_pbm.h"
#include "../CGA/HI/cga_hi_blit.h"
#include "../CGA/HI/cga_hi_cls.h"
#include "../CGA/HI/cga_hi_line.h"
#include "../CGA/HI/cga_hi_plot.h"
#include "../CGA/cga_sync.h"
#include "../CGA/HI/cga_hi_fgcol.h"
#include "../CGA/HI/cga_hi_bmp_strip.h"

#define TEST_CARD_HEIGHT    40      // CARDPACK.CG8 is a strip of 40 x 40 cards
#define TEST_CARDS          13      // one suit, 13 ENTERs + final stay under 25 echoed lines

void test_hi_blit_paste() {
    cga_point_t p;
    char file[] = "..\\img\\cardpack.cg8";
    //cga_hi_bmp_t* bmp = cga_hi_bmp_load_raw(file);    // already inverted and preshifted by pbm2cg8
    cga_hi_bmp_strip_t* strip =cga_hi_bmp_strip_new(
        cga_hi_bmp_load_raw(file),
        TEST_CARD_HEIGHT
    );
    if(!strip) return;
    printf("file %s read %u x %u bytes, %u cards\n", file, strip->bmp->block_count, strip->bmp->block_size, strip->bmp->height / TEST_CARD_HEIGHT);
    printf("expect a fanned suit, each card over the last, every x mod 8 in the first 8\n");
    printf("switch mode press <ENTER>\n");
    getchar();
    bios_video_mode_t old = env_set_video_mode(BIOS_CGA_GRAPHICS_MONOCHROME_640X200);
    for(uint16_t i = 0; i < TEST_CARDS; ++i) {
        cga_hi_bmp_slice_t* card = cga_hi_bmp_strip_slice(strip, i);
        if(!card) break;
        p.x = 37 + i * 13;              // 13 is odd: x mod 8 = 5,2,7,4,1,6,3,0 over the first 8 cards
        p.y = 20 + i * 4;               // each card overlaps the last by 27 x 36 pixels
        cga_sync();
        cga_hi_blit_paste(card->blocks, p.u, card->width, card->height);
        cga_hi_bmp_slice_free(card);
        getchar();
    }
    getchar();
    env_set_video_mode(old);
    cga_hi_bmp_strip_free(strip);
}

void test_hi_screen_paste() {
    char file[] = "..\\img\\jokerneg.pbm";
    cga_hi_bmp_t* bmp = cga_hi_bmp_load_pbm(file, 1);    // already inverted by pbm2neg
    if(!bmp) return;
    printf("file %s read %u x %u, %u bytes\n", file, bmp->width, bmp->height, bmp->block_size);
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
    cga_hi_screen_paste(bmp->blocks[0]);
    getchar();
    env_set_video_mode(old);
    cga_hi_bmp_free(bmp);
}

// border, diagonals, a fan of lines and a row of points over both banks
static void draw_hi_pattern() {
    cga_point_t p1, p2;
    p1.x = 0;   p1.y = 0;   cga_hi_hline(p1.u, 640, CGA_HI_COLOUR);
    p1.x = 0;   p1.y = 199; cga_hi_hline(p1.u, 640, CGA_HI_COLOUR);
    p1.x = 0;   p1.y = 0;   cga_hi_vline(p1.u, 200, CGA_HI_COLOUR);
    p1.x = 639; p1.y = 0;   cga_hi_vline(p1.u, 200, CGA_HI_COLOUR);
    p1.x = 0;   p1.y = 0;   p2.x = 639; p2.y = 199; cga_hi_bresenham_line(p1.u, p2.u, CGA_HI_COLOUR);
    p1.x = 639; p1.y = 0;   p2.x = 0;   p2.y = 199; cga_hi_bresenham_line(p1.u, p2.u, CGA_HI_COLOUR);
    p1.x = 320; p1.y = 100;
    for(uint16_t i = 0; i < 640; i += 40) {
        p2.x = i; p2.y = 10;
        cga_hi_bresenham_line(p1.u, p2.u, CGA_HI_COLOUR);
    }
    for(uint16_t i = 0; i < 640; i += 4) {
        p1.x = i; p1.y = 180 + (i & 7);     // odd and even rows, every bit position
        cga_hi_plot(p1.u, CGA_HI_COLOUR);
    }
}

void test_hi_screen_copy() {
    cga_hi_bmp_t* bmp = cga_hi_bmp_new(640, 200, 1);
    if(!bmp) return;
    if(!cga_hi_bmp_alloc_blocks(bmp, 1)) { cga_hi_bmp_free(bmp); return; }
    printf("switch mode press <ENTER>\n");
    getchar();
    bios_video_mode_t old = env_set_video_mode(BIOS_CGA_GRAPHICS_MONOCHROME_640X200);
    // 1. draw the test pattern
    draw_hi_pattern();
    getchar();
    // 2. copy VRAM into the bitmap, negate it, clear the screen
    cga_sync();
    cga_hi_screen_copy(bmp->blocks[0]);
    cga_hi_bmp_invert(bmp->blocks[0], bmp->blocks[0], bmp->block_size);
    cga_hi_cls();
    getchar();
    // 3. paste back: expect the same drawing in negative
    cga_sync();
    cga_hi_screen_paste(bmp->blocks[0]);
    getchar();
    env_set_video_mode(old);
    cga_hi_bmp_free(bmp);
}

void test_hi_block_paste() {
    cga_point_t p;
    char file[] = "..\\img\\cardpack.cg8";
    cga_hi_bmp_t* bmp = cga_hi_bmp_load_raw(file);    // block 0 is the unshifted, inverted strip
    if(!bmp) return;
    printf("file %s read %u x %u bytes\n", file, bmp->block_count, bmp->block_size);
    printf("x steps by 1, y by 1: expect a step right only when x & 7 == 0\n");
    printf("switch mode press <ENTER>\n");
    getchar();
    bios_video_mode_t old = env_set_video_mode(BIOS_CGA_GRAPHICS_MONOCHROME_640X200);
    for(uint16_t i = 0; i < 20; ++i) {
        p.x = 275 + i;                  // 275..294: starts mid-byte, crosses 280, 288
        p.y = 4 + i;                    // 4..23: 20 steps + final ENTER stay under 25 echoed lines, no scroll
        cga_sync();
        cga_hi_block_paste(bmp->blocks[0], p.u, bmp->width, 160);   // card 0, opaque, trail left behind
        getchar();
    }
    getchar();
    env_set_video_mode(old);
    cga_hi_bmp_free(bmp);
}

void test_hi_block_copy() {
    cga_point_t p;
    // 200 x 97 pixels: 25 bytes wide (odd, movsb + rep movsw), odd height
    cga_hi_bmp_t* bmp = cga_hi_bmp_new(200, 97, 1);
    if(!bmp) return;
    if(!cga_hi_bmp_alloc_blocks(bmp, 1)) { cga_hi_bmp_free(bmp); return; }
    printf("block %u x %u, %u bytes\n", bmp->width, bmp->height, bmp->block_size);
    printf("expect: pattern, then a negative block in place, then the negative alone at 8,8\n");
    printf("switch mode press <ENTER>\n");
    getchar();
    bios_video_mode_t old = env_set_video_mode(BIOS_CGA_GRAPHICS_MONOCHROME_640X200);
    // 1. draw the test pattern
    draw_hi_pattern();
    getchar();
    // 2. copy the block at 163,51 (byte 20 = x 160, odd row so bank 1 first), negate it,
    //    paste it back: the lines must run on unbroken into the negative area
    p.x = 163; p.y = 51;
    cga_sync();
    cga_hi_block_copy(bmp->blocks[0], p.u, bmp->width, bmp->height);
    cga_hi_bmp_invert(bmp->blocks[0], bmp->blocks[0], bmp->block_size);
    cga_hi_block_paste(bmp->blocks[0], p.u, bmp->width, bmp->height);
    getchar();
    // 3. clear and paste the negative alone at 8,8 (even row so bank 0 first)
    cga_hi_cls();
    p.x = 8; p.y = 8;
    cga_sync();
    cga_hi_block_paste(bmp->blocks[0], p.u, bmp->width, bmp->height);
    getchar();
    env_set_video_mode(old);
    cga_hi_bmp_free(bmp);
}

#define TEST_MASK_CELL      53      // CARDPACK.CG8 cell 53 is the card mask
#define TEST_HOLES          12      // all drawn before one ENTER

// AND the card mask over a white screen: each blit should punch a card-shaped black hole
void test_hi_blit_and() {
    cga_point_t p;
    char file[] = "..\\img\\cardpack.cg8";
    cga_hi_bmp_t* bmp = cga_hi_bmp_load_raw(file);    // already inverted and preshifted by pbm2cg8
    if(!bmp) return;
    cga_hi_bmp_strip_t* strip = cga_hi_bmp_strip_new(bmp, TEST_CARD_HEIGHT);
    if(!strip) { cga_hi_bmp_free(bmp); return; }
    cga_hi_bmp_slice_t* mask = cga_hi_bmp_strip_slice(strip, TEST_MASK_CELL);
    if(!mask) { cga_hi_bmp_strip_free(strip); return; }
    printf("file %s, %u cells, mask is cell %u, %u x %u\n", file, strip->cell_count, TEST_MASK_CELL, mask->width, mask->height);
    printf("expect a white screen, then %u card-shaped black holes\n", TEST_HOLES);
    printf("switch mode press <ENTER>\n");
    getchar();
    bios_video_mode_t old = env_set_video_mode(BIOS_CGA_GRAPHICS_MONOCHROME_640X200);
    // 1. clear to white
    cga_sync();
    cga_hi_cls_colour(CGA_HI_COLOUR);
    getchar();
    // 2. scatter the holes, fixed seed so every run is the same, all on screen
    srand(1);
    for(uint16_t i = 0; i < TEST_HOLES; ++i) {
        p.x = rand() % (640 - mask->width + 1);
        p.y = rand() % (200 - mask->height + 1);
        cga_sync();
        cga_hi_blit_and_raw(mask->blocks, p.u, mask->width, mask->height);
    }
    getchar();
    env_set_video_mode(old);
    cga_hi_bmp_slice_free(mask);
    cga_hi_bmp_strip_free(strip);                   // frees bmp too
}

void test_blit() {
    //test_hi_screen_paste();
    //test_hi_screen_copy();
    //test_hi_block_paste();
    //test_hi_block_copy();
    //test_hi_blit_paste();
    test_hi_blit_and();
}
