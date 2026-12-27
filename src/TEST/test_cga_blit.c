/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#include "test_cga_blit.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../include/ENV/env_video_mode.h"
#include "../include/BIOS/bios_clock_services.h"
#include "../include/BIOS/bios_keyboard_services.h"

#include "../CGA/cga_types.h"
#include "../CGA/HI/cga_hi_bmp.h"
#include "../CGA/HI/cga_hi_bmp_pbm.h"
#include "../CGA/HI/cga_hi_bmp_slice.h"
#include "../CGA/HI/cga_hi_bmp_transform.h"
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
    if (!strip) return;
    printf("file %s read %u x %u bytes, %u cards\n", file, strip->bmp->block_count, strip->bmp->block_size, strip->bmp->height / TEST_CARD_HEIGHT);
    printf("expect a fanned suit, each card over the last, every x mod 8 in the first 8\n");
    printf("switch mode press <ENTER>\n");
    getchar();
    bios_video_mode_t old = env_set_video_mode(BIOS_CGA_GRAPHICS_MONOCHROME_640X200);
    for (uint16_t i = 0; i < TEST_CARDS; ++i) {
        cga_hi_bmp_slice_t* card = cga_hi_bmp_strip_slice(strip, i);
        if (!card) break;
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
    char file[] = "..\\img\\JOKERNEG.PBM";
    cga_hi_bmp_t* bmp = cga_hi_bmp_load_pbm(file, 1);    // already inverted by pbm2neg
    if (!bmp) return;
    printf("file %s read %u x %u, %u bytes\n", file, bmp->width, bmp->height, bmp->block_size);
    if (bmp->width != 640 || bmp->height != 200) {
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
    for (uint16_t i = 0; i < 640; i += 40) {
        p2.x = i; p2.y = 10;
        cga_hi_bresenham_line(p1.u, p2.u, CGA_HI_COLOUR);
    }
    for (uint16_t i = 0; i < 640; i += 4) {
        p1.x = i; p1.y = 180 + (i & 7);     // odd and even rows, every bit position
        cga_hi_plot(p1.u, CGA_HI_COLOUR);
    }
}

void test_hi_screen_copy() {
    cga_hi_bmp_t* bmp = cga_hi_bmp_new(640, 200, 1);
    if (!bmp) return;
    if (!cga_hi_bmp_alloc_blocks(bmp, 1)) { cga_hi_bmp_free(bmp); return; }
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
    if (!bmp) return;
    printf("file %s read %u x %u bytes\n", file, bmp->block_count, bmp->block_size);
    printf("x steps by 1, y by 1: expect a step right only when x & 7 == 0\n");
    printf("switch mode press <ENTER>\n");
    getchar();
    bios_video_mode_t old = env_set_video_mode(BIOS_CGA_GRAPHICS_MONOCHROME_640X200);
    for (uint16_t i = 0; i < 20; ++i) {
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
    if (!bmp) return;
    if (!cga_hi_bmp_alloc_blocks(bmp, 1)) { cga_hi_bmp_free(bmp); return; }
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
    if (!bmp) return;
    cga_hi_bmp_strip_t* strip = cga_hi_bmp_strip_new(bmp, TEST_CARD_HEIGHT);
    if (!strip) { cga_hi_bmp_free(bmp); return; }
    cga_hi_bmp_slice_t* mask = cga_hi_bmp_strip_slice(strip, TEST_MASK_CELL);
    if (!mask) { cga_hi_bmp_strip_free(strip); return; }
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
    for (uint16_t i = 0; i < TEST_HOLES; ++i) {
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

#define TEST_FACES          52      // CARDPACK.CG8 cells 0..51 are the card faces
#define TEST_BACK_FIRST     54      // cells 54..59 are the card backs
#define TEST_BACKS          6
#define TEST_SCATTER        24      // cards per background

// a 50% dithered grey screen, AAh even rows and 55h odd rows, as a row-order 640 x 200 raster for cga_hi_screen_paste
static cga_hi_bmp_t* new_grey() {
    cga_hi_bmp_t* grey = cga_hi_bmp_new(640, 200, 1);
    if (!grey) return NULL;
    if (!cga_hi_bmp_alloc_blocks(grey, 1)) { cga_hi_bmp_free(grey); return NULL; }
    for (uint16_t y = 0; y < 200; ++y)
        memset(grey->blocks[0] + y * 80, (y & 1) ? 0x55 : 0xAA, 80);
    return grey;
}

// draw TEST_SCATTER random cards, faces and backs (mask AND, then card OR), at random on-screen positions
static void scatter_cards(const cga_hi_bmp_strip_t* strip, cga_hi_bmp_slice_t* mask) {
    cga_point_t p;
    srand(1);                                       // same cards and places on every background
    for (uint16_t i = 0; i < TEST_SCATTER; ++i) {
        uint16_t n = rand() % (TEST_FACES + TEST_BACKS);
        if (n >= TEST_FACES) n += TEST_BACK_FIRST - TEST_FACES;     // skip cells 52 and 53
        cga_hi_bmp_slice_t* card = cga_hi_bmp_strip_slice(strip, n);
        if (!card) return;
        p.x = rand() % (640 - card->width + 1);
        p.y = rand() % (200 - card->height + 1);
        cga_hi_blit_draw(card->blocks, mask->blocks, p.u, card->width, card->height);
        cga_hi_bmp_slice_free(card);
    }
}

// scatter masked cards over black, then over a 50% dithered grey (AAh even rows, 55h odd rows)
void test_hi_blit_draw() {
    char file[] = "..\\img\\cardpack.cg8";
    cga_hi_bmp_t* bmp = cga_hi_bmp_load_raw(file);    // already inverted and preshifted by pbm2cg8
    if (!bmp) return;
    cga_hi_bmp_strip_t* strip = cga_hi_bmp_strip_new(bmp, TEST_CARD_HEIGHT);
    if (!strip) { cga_hi_bmp_free(bmp); return; }
    cga_hi_bmp_slice_t* mask = cga_hi_bmp_strip_slice(strip, TEST_MASK_CELL);
    if (!mask) { cga_hi_bmp_strip_free(strip); return; }
    cga_hi_bmp_t* grey = new_grey();
    if (!grey) goto release;
    printf("file %s, %u cells, mask is cell %u\n", file, strip->cell_count, TEST_MASK_CELL);
    printf("expect %u faces and backs with clean rounded corners over black, then the same over grey\n", TEST_SCATTER);
    printf("switch mode press <ENTER>\n");
    getchar();
    bios_video_mode_t old = env_set_video_mode(BIOS_CGA_GRAPHICS_MONOCHROME_640X200);
    // 1. black background
    cga_hi_cls();
    scatter_cards(strip, mask);
    getchar();
    // 2. dithered grey background: the corners and the margin must keep the dither
    cga_sync();
    cga_hi_screen_paste(grey->blocks[0]);
    scatter_cards(strip, mask);
    getchar();
    env_set_video_mode(old);
release:
    cga_hi_bmp_free(grey);                          // NULL safe
    cga_hi_bmp_slice_free(mask);
    cga_hi_bmp_strip_free(strip);                   // frees bmp too
}

// sin(2 pi i / 256) x 256, cos(a) = TEST_SIN[(a + 64) & 255], no floating point on the 8086
static const int16_t TEST_SIN[256] = {
       0,    6,   13,   19,   25,   31,   38,   44,   50,   56,   62,   68,   74,   80,   86,   92,
      98,  104,  109,  115,  121,  126,  132,  137,  142,  147,  152,  157,  162,  167,  172,  177,
     181,  185,  190,  194,  198,  202,  206,  209,  213,  216,  220,  223,  226,  229,  231,  234,
     237,  239,  241,  243,  245,  247,  248,  250,  251,  252,  253,  254,  255,  255,  256,  256,
     256,  256,  256,  255,  255,  254,  253,  252,  251,  250,  248,  247,  245,  243,  241,  239,
     237,  234,  231,  229,  226,  223,  220,  216,  213,  209,  206,  202,  198,  194,  190,  185,
     181,  177,  172,  167,  162,  157,  152,  147,  142,  137,  132,  126,  121,  115,  109,  104,
      98,   92,   86,   80,   74,   68,   62,   56,   50,   44,   38,   31,   25,   19,   13,    6,
       0,   -6,  -13,  -19,  -25,  -31,  -38,  -44,  -50,  -56,  -62,  -68,  -74,  -80,  -86,  -92,
     -98, -104, -109, -115, -121, -126, -132, -137, -142, -147, -152, -157, -162, -167, -172, -177,
    -181, -185, -190, -194, -198, -202, -206, -209, -213, -216, -220, -223, -226, -229, -231, -234,
    -237, -239, -241, -243, -245, -247, -248, -250, -251, -252, -253, -254, -255, -255, -256, -256,
    -256, -256, -256, -255, -255, -254, -253, -252, -251, -250, -248, -247, -245, -243, -241, -239,
    -237, -234, -231, -229, -226, -223, -220, -216, -213, -209, -206, -202, -198, -194, -190, -185,
    -181, -177, -172, -167, -162, -157, -152, -147, -142, -137, -132, -126, -121, -115, -109, -104,
     -98,  -92,  -86,  -80,  -74,  -68,  -62,  -56,  -50,  -44,  -38,  -31,  -25,  -19,  -13,   -6,
};

#define TEST_CIRCLE_CARDS   (TEST_FACES + TEST_BACKS)   // the whole strip but cells 52 and 53
#define TEST_CIRCLE_RY      80      // rows: card centre stays 20..180, the card on screen
#define TEST_CIRCLE_RX      192     // columns: 80 x 2.4, mode 6 pixels are 2.4 times taller than wide on 4:3

// every face and back, cells 0..51 then 54..59, drawn masked around a circle over the grey
void test_hi_blit_circle() {
    cga_point_t p;
    char file[] = "..\\img\\cardpack.cg8";
    cga_hi_bmp_t* bmp = cga_hi_bmp_load_raw(file);    // already inverted and preshifted by pbm2cg8
    if (!bmp) return;
    cga_hi_bmp_strip_t* strip = cga_hi_bmp_strip_new(bmp, TEST_CARD_HEIGHT);
    if (!strip) { cga_hi_bmp_free(bmp); return; }
    cga_hi_bmp_slice_t* mask = cga_hi_bmp_strip_slice(strip, TEST_MASK_CELL);
    if (!mask) { cga_hi_bmp_strip_free(strip); return; }
    cga_hi_bmp_t* grey = new_grey();
    if (!grey) goto release;
    printf("file %s, %u cells, %u cards around a circle\n", file, strip->cell_count, TEST_CIRCLE_CARDS);
    printf("expect a ring of faces then backs over grey, clean corners, each card over the last\n");
    printf("switch mode press <ENTER>\n");
    getchar();
    bios_video_mode_t old = env_set_video_mode(BIOS_CGA_GRAPHICS_MONOCHROME_640X200);
    cga_sync();
    cga_hi_screen_paste(grey->blocks[0]);
    for (uint16_t i = 0; i < TEST_CIRCLE_CARDS; ++i) {
        uint16_t n = (i < TEST_FACES) ? i : i + TEST_BACK_FIRST - TEST_FACES;   // skip cells 52 and 53
        uint8_t a = (uint8_t)((i * 256u) / TEST_CIRCLE_CARDS);                  // angle, 0 = 3 o'clock, clockwise
        cga_hi_bmp_slice_t* card = cga_hi_bmp_strip_slice(strip, n);
        if (!card) break;
        // centre 320,100, then card top left: offset by half the card
        p.x = 320 + (int16_t)(((int32_t)TEST_CIRCLE_RX * TEST_SIN[(uint8_t)(a + 64)]) >> 8) - (card->width >> 1);
        p.y = 100 + (int16_t)(((int32_t)TEST_CIRCLE_RY * TEST_SIN[a]) >> 8) - (card->height >> 1);
        cga_hi_blit_draw(card->blocks, mask->blocks, p.u, card->width, card->height);
        cga_hi_bmp_slice_free(card);
    }
    getchar();
    env_set_video_mode(old);
release:
    cga_hi_bmp_free(grey);                          // NULL safe
    cga_hi_bmp_slice_free(mask);
    cga_hi_bmp_strip_free(strip);                   // frees bmp too
}

#define DRAG_FILE           "DRAGTIME.TXT"  // appended, one block per run, 8.3
#define DRAG_CELL           0       // the card dragged
#define DRAG_TRIPS          2       // there and back, per path
#define DRAG_MAX_FRAMES     (DRAG_TRIPS * 2 * 600)  // horizontal is the longest path
#define DRAG_TICKS_PER_DAY  0x1800B0UL              // midnight rollover
#define DRAG_US_PER_TICK    54925UL                 // 1 / 18.2065 Hz

static uint32_t drag_path[DRAG_MAX_FRAMES];         // positions, prepared before timing

// fill drag_path with DRAG_TRIPS round trips from x0,y0 by dx,dy for steps steps, returns the frame count
static uint16_t drag_make_path(uint16_t x0, uint16_t y0, int16_t dx, int16_t dy, uint16_t steps) {
    cga_point_t p;
    uint16_t n = 0;
    for (uint16_t t = 0; t < DRAG_TRIPS; ++t) {
        for (uint16_t i = 0; i < steps; ++i) {           // there
            p.x = x0 + dx * i; p.y = y0 + dy * i;
            drag_path[n++] = p.u;
        }
        for (uint16_t i = steps; i > 0; --i) {           // and back
            p.x = x0 + dx * i; p.y = y0 + dy * i;
            drag_path[n++] = p.u;
        }
    }
    return n;
}

static uint32_t drag_ticks() {
    bios_ticks_since_midnight_t t;
    bios_read_system_clock(&t);
    return (uint32_t)t;
}

// start a drag run: grey screen, first frame drawn outside the timing (nothing to restore yet),
// then wait for a tick edge, returns the start tick
static uint32_t drag_start(cga_hi_bmp_slice_t* card, cga_hi_bmp_slice_t* mask, cga_hi_bmp_t* under, cga_hi_bmp_t* grey) {
    uint32_t start, end;
    cga_sync();
    cga_hi_screen_paste(grey->blocks[0]);
    cga_hi_block_copy(under->blocks[0], drag_path[0], under->width, under->height);
    cga_hi_blit_draw(card->blocks, mask->blocks, drag_path[0], card->width, card->height);
    start = drag_ticks();
    while ((end = drag_ticks()) == start) ;              // align to a tick edge
    return end;
}

// ticks since start, across midnight
static uint32_t drag_end(uint32_t start) {
    uint32_t end = drag_ticks();
    if (end < start) end += DRAG_TICKS_PER_DAY;
    return end - start;
}

// one free running drag along drag_path: restore the save-under and save the new background, then draw the card
// returns ticks taken
static uint32_t drag_run_free(uint16_t frames, cga_hi_bmp_slice_t* card, cga_hi_bmp_slice_t* mask,
                              cga_hi_bmp_t* under, cga_hi_bmp_t* grey) {
    uint32_t start = drag_start(card, mask, under, grey);
    for (uint16_t i = 1; i < frames; ++i) {
        cga_hi_block_paste_copy(under->blocks[0], drag_path[i - 1], drag_path[i], under->width, under->height);
        cga_hi_blit_draw(card->blocks, mask->blocks, drag_path[i], card->width, card->height);
    }
    return drag_end(start);
}

// race or chase, decided per frame by the card's top line (CGA mode 6, 86Box XT, 6.3 ms update):
// the beam reaches display line 0 about 2.4 ms after the retrace starts, then 63.5 us per line
// race:  start at the retrace, done before the beam reaches the top if that is below about line 62
// chase: start once the beam has passed the bottom, done before the next retrace if the top is
//        above about line 80 (bottom above about line 120)
// the two overlap between 62 and 80, so one threshold covers the screen; recompute it if the
// update gets longer (a bigger card, more actors)
#define DRAG_RACE_Y         70
// always chase: every top is above this cutoff, for DOSBox-X in mode 6, where the retrace bit
// pulses twice per refresh and a race would start mid-screen (cga_sync_can_race returns 0)
#define DRAG_CHASE_ONLY     0xFFFF

// one synced drag along drag_path: as drag_run_free, with one wait per frame:
// cga_sync_area over the union of the old and the new position, racing when its top
// is at or below the cutoff (DRAG_RACE_Y or DRAG_CHASE_ONLY) and chasing otherwise, so the update finishes within
// the refresh and the beam never catches the card
// returns ticks taken
static uint32_t drag_run_sync(uint16_t frames, uint16_t cutoff, cga_hi_bmp_slice_t* card, cga_hi_bmp_slice_t* mask,
                              cga_hi_bmp_t* under, cga_hi_bmp_t* grey) {
    uint32_t start = drag_start(card, mask, under, grey);
    for (uint16_t i = 1; i < frames; ++i) {
        uint16_t y_old = (uint16_t)(drag_path[i - 1] >> 16);
        uint16_t y_new = (uint16_t)(drag_path[i] >> 16);
        cga_sync_area(y_old < y_new ? y_old : y_new, (y_old > y_new ? y_old : y_new) + under->height, cutoff);
        cga_hi_block_paste_copy(under->blocks[0], drag_path[i - 1], drag_path[i], under->width, under->height);
        cga_hi_blit_draw(card->blocks, mask->blocks, drag_path[i], card->width, card->height);
    }
    return drag_end(start);
}

// drag a card over the grey: horizontal across the centre, vertical, diagonal, each free and synced
// the synced runs race or chase, or only chase if cga_sync_can_race finds a double retrace pulse
// times every run and appends the results to DRAG_FILE, for 86Box and the IBM XT
void test_hi_blit_drag() {
    static const char* names[3] = { "horiz", "vert", "diag" };
    uint16_t frames[3];
    uint32_t ticks[3][2];
    uint16_t cutoff;
    char file[] = "cardpack.cg8";
    cga_hi_bmp_t* under = NULL;
    cga_hi_bmp_t* grey = NULL;
    cga_hi_bmp_t* bmp = cga_hi_bmp_load_raw(file);    // already inverted and preshifted by pbm2cg8
    if (!bmp) return;
    cga_hi_bmp_strip_t* strip = cga_hi_bmp_strip_new(bmp, TEST_CARD_HEIGHT);
    if (!strip) { cga_hi_bmp_free(bmp); return; }
    cga_hi_bmp_slice_t* mask = cga_hi_bmp_strip_slice(strip, TEST_MASK_CELL);
    cga_hi_bmp_slice_t* card = cga_hi_bmp_strip_slice(strip, DRAG_CELL);
    if (!mask || !card) goto release;
    // the save-under: block copy and paste are byte aligned, and the card's 8 pixel margin
    // takes the shift, so a card-sized block at the same x,y covers every byte drawn
    under = cga_hi_bmp_new(card->width, card->height, 1);
    if (!under || !cga_hi_bmp_alloc_blocks(under, 1)) goto release;
    grey = new_grey();
    if (!grey) goto release;
    printf("drag card %u over grey: horizontal, vertical, diagonal, %u round trips each,\n", DRAG_CELL, DRAG_TRIPS);
    printf("free running then synced to retrace, results appended to %s\n", DRAG_FILE);
    printf("switch mode press <ENTER>\n");
    getchar();
    bios_video_mode_t old = env_set_video_mode(BIOS_CGA_GRAPHICS_MONOCHROME_640X200);
    cutoff = cga_sync_can_race() ? DRAG_RACE_Y : DRAG_CHASE_ONLY;       // must be in mode 6
    for (uint16_t k = 0; k < 3; ++k) {
        if (k == 0) frames[k] = drag_make_path(0, 80, 1, 0, 600);      // x 0..600 at the centre row
        if (k == 1) frames[k] = drag_make_path(300, 0, 0, 1, 160);     // y 0..160 at the centre column
        if (k == 2) frames[k] = drag_make_path(220, 0, 1, 1, 160);     // x 220..380, y 0..160
        ticks[k][0] = drag_run_free(frames[k], card, mask, under, grey);
        ticks[k][1] = drag_run_sync(frames[k], cutoff, card, mask, under, grey);
    }
    env_set_video_mode(old);
    // frames/s x 10 and us/frame in whole numbers, no floating point
    FILE* f = fopen(DRAG_FILE, "a");
    time_t now = time(NULL);
    const char* sync = cutoff == DRAG_CHASE_ONLY ? "double retrace pulse, chase only" : "single retrace pulse, race or chase";
    if (f) fprintf(f, "run %s", ctime(&now));
    printf("%s, cutoff %u\n", sync, cutoff);
    if (f) fprintf(f, "%s, cutoff %u\n", sync, cutoff);
    printf("path  sync  frames  ticks  fps     us/frame\n");
    if (f) fprintf(f, "path  sync  frames  ticks  fps     us/frame\n");
    for (uint16_t k = 0; k < 3; ++k)
        for (uint16_t s = 0; s < 2; ++s) {
            uint32_t t = ticks[k][s] ? ticks[k][s] : 1;
            uint32_t fps10 = (uint32_t)frames[k] * 182065UL / (t * 1000UL);
            uint32_t us = t * DRAG_US_PER_TICK / frames[k];
            printf("%-5s %-5s %6u  %5lu  %3lu.%lu  %8lu\n", names[k], s ? "sync" : "free", frames[k], t, fps10 / 10, fps10 % 10, us);
            if (f) fprintf(f, "%-5s %-5s %6u  %5lu  %3lu.%lu  %8lu\n", names[k], s ? "sync" : "free", frames[k], t, fps10 / 10, fps10 % 10, us);
        }
    if (f) { fprintf(f, "\n"); fclose(f); }
    else printf("could not open %s\n", DRAG_FILE);
    getchar();
release:
    cga_hi_bmp_free(grey);                          // NULL safe
    cga_hi_bmp_free(under);
    cga_hi_bmp_slice_free(card);
    cga_hi_bmp_slice_free(mask);
    cga_hi_bmp_strip_free(strip);                   // frees bmp too
}

#define SYNC_MAX_X          600     // 640 - 40, a multiple of both x steps
#define SYNC_MAX_Y          160     // 200 - 40
#define SYNC_KEY_ENTER      0x0D

// has ENTER been pressed? never waits, drops any other key
static uint8_t sync_enter() {
    bios_key_status_t status;
    bios_key_t key;
    bios_get_keystroke_status(&status);
    if (!status.pressed) return 0;
    bios_wait_for_keystroke_and_read(&key);         // take it out of the buffer
    return (key.combined & 0xFF) == SYNC_KEY_ENTER;
}

// bounce the card around the grey screen from the top left, dx,dy per frame, one synced step per frame, until ENTER
static void sync_run(int16_t dx, int16_t dy, uint16_t cutoff, cga_hi_bmp_slice_t* card, cga_hi_bmp_slice_t* mask,
                     cga_hi_bmp_t* under, cga_hi_bmp_t* grey) {
    cga_point_t p, q;                               // this frame's position, the last one's
    p.x = 0; p.y = 0;
    cga_sync();
    cga_hi_screen_paste(grey->blocks[0]);
    cga_hi_block_copy(under->blocks[0], p.u, under->width, under->height);
    cga_hi_blit_draw(card->blocks, mask->blocks, p.u, card->width, card->height);
    do {
        q = p;
        if (dx > 0 ? p.x >= SYNC_MAX_X : p.x == 0) dx = -dx;     // bounce off the edges
        if (dy > 0 ? p.y >= SYNC_MAX_Y : p.y == 0) dy = -dy;
        p.x += dx; p.y += dy;
        cga_sync_area(q.y < p.y ? q.y : p.y, (q.y > p.y ? q.y : p.y) + under->height, cutoff);
        cga_hi_block_paste_copy(under->blocks[0], q.u, p.u, under->width, under->height);
        cga_hi_blit_draw(card->blocks, mask->blocks, p.u, card->width, card->height);
    } while (!sync_enter());
}

// sync visualiser: one card bouncing around the grey screen, first at x 1 y 1 per frame, then at x 2 y 1
// (mode 6 pixels are about 2.4 times taller than wide, so 2 across by 1 down is close to a square step)
// nothing is timed, it is for watching: the card should glide with no tearing anywhere on the screen
// it passes through every line, so where cga_sync_can_race allows it, it both races (top at or below
// DRAG_RACE_Y) and chases (above), and a tear in one zone only points to that wait
void test_hi_sync_visual() {
    char file[] = "cardpack.cg8";
    uint16_t cutoff;
    cga_hi_bmp_t* under = NULL;
    cga_hi_bmp_t* grey = NULL;
    cga_hi_bmp_t* bmp = cga_hi_bmp_load_raw(file);    // already inverted and preshifted by pbm2cg8
    if (!bmp) return;
    cga_hi_bmp_strip_t* strip = cga_hi_bmp_strip_new(bmp, TEST_CARD_HEIGHT);
    if (!strip) { cga_hi_bmp_free(bmp); return; }
    cga_hi_bmp_slice_t* mask = cga_hi_bmp_strip_slice(strip, TEST_MASK_CELL);
    cga_hi_bmp_slice_t* card = cga_hi_bmp_strip_slice(strip, DRAG_CELL);
    if (!mask || !card) goto release;
    under = cga_hi_bmp_new(card->width, card->height, 1);       // save-under, as test_hi_blit_drag
    if (!under || !cga_hi_bmp_alloc_blocks(under, 1)) goto release;
    grey = new_grey();
    if (!grey) goto release;
    printf("sync visualiser: card %u bouncing, expect no tearing\n", DRAG_CELL);
    printf("<ENTER> to start at x 1 y 1, <ENTER> to restart at x 2 y 1, <ENTER> to exit\n");
    getchar();
    bios_video_mode_t old = env_set_video_mode(BIOS_CGA_GRAPHICS_MONOCHROME_640X200);
    cutoff = cga_sync_can_race() ? DRAG_RACE_Y : DRAG_CHASE_ONLY;       // must be in mode 6
    sync_run(1, 1, cutoff, card, mask, under, grey);
    sync_run(2, 1, cutoff, card, mask, under, grey);
    env_set_video_mode(old);
    printf("%s\n", cutoff == DRAG_CHASE_ONLY ? "was chase only" : "was race or chase");
release:
    cga_hi_bmp_free(grey);                          // NULL safe
    cga_hi_bmp_free(under);
    cga_hi_bmp_slice_free(card);
    cga_hi_bmp_slice_free(mask);
    cga_hi_bmp_strip_free(strip);                   // frees bmp too
}

void test_blit() {
    //test_hi_screen_paste();
    //test_hi_screen_copy();
    //test_hi_block_paste();
    //test_hi_block_copy();
    //test_hi_blit_paste();
    //test_hi_blit_and();
    //test_hi_blit_draw();
    //test_hi_blit_circle();
    test_hi_sync_visual();
    test_hi_blit_drag();
}
