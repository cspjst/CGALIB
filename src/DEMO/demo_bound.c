/**
 * A playing card that hangs off the edges of the screen, or wraps round them. Written by Claude.
 */
#include "demo_bound.h"

#include <conio.h>
#include <stdint.h>
#include <stdio.h>

#include "../include/ENV/env_video_mode.h"

#include "../CGA/cga_sync.h"
#include "../CGA/HI/cga_hi_bmp.h"
#include "../CGA/HI/cga_hi_bmp_pbm.h"
#include "../CGA/HI/cga_hi_bmp_rotate.h"
#include "../CGA/HI/cga_hi_bmp_slice.h"
#include "../CGA/HI/cga_hi_bmp_transform.h"
#include "../CGA/HI/cga_hi_bound.h"

#define CARD_W      40
#define CARD_H      40
#define CARD_MASK   53                          // the cell with the mask all the cards share
#define CARD_FACE   0
#define SCREEN_W    640
#define SCREEN_H    200
#define MAX_SPEED   16

static uint8_t __far* const vram = (uint8_t __far*)0xB8000000UL;
static volatile uint32_t __far* const ticks = (volatile uint32_t __far*)0x0040006CUL;   // BIOS, 18.2 a second

static int16_t x, y, dx, dy;
static int torus;

static uint32_t at(int16_t x, int16_t y) {
    return ((uint32_t)(uint16_t)y << 16) | (uint16_t)x;
}

// 50% grey, so a badly restored background shows
static void dither() {
    for (uint16_t i = 0; i < 8000; ++i) {
        vram[i] = 0x55;
        vram[0x2000 + i] = 0xAA;
    }
}

static int16_t wrap(int16_t v, int16_t size) {
    if (v < 0) return v + size;
    return v >= size ? v - size : v;
}

static void move() {
    x += dx;
    y += dy;
    if (torus) {
        x = wrap(x, SCREEN_W);
        y = wrap(y, SCREEN_H);
    } else {                                    // right off the screen, then back
        if (x < -CARD_W) { x = -CARD_W; dx = -dx; }
        if (x > SCREEN_W) { x = SCREEN_W; dx = -dx; }
        if (y < -CARD_H) { y = -CARD_H; dy = -dy; }
        if (y > SCREEN_H) { y = SCREEN_H; dy = -dy; }
    }
}

/**
 * wait until the card can be moved from row a to row b without the beam catching it
 * + split across the top and bottom edges: wait for the beam to pass the part at the top; the part at the bottom is
 *   then done long before the beam gets there
 */
static void sync(int16_t a, int16_t b, uint16_t cutoff) {
    int16_t top = a < b ? a : b;
    int16_t bottom = (a < b ? b : a) + CARD_H;
    if (torus && bottom > SCREEN_H) {
        int16_t ta = a + CARD_H > SCREEN_H ? a + CARD_H - SCREEN_H : (a < SCREEN_H / 2 ? a + CARD_H : 0);
        int16_t tb = b + CARD_H > SCREEN_H ? b + CARD_H - SCREEN_H : (b < SCREEN_H / 2 ? b + CARD_H : 0);
        cga_sync_row(ta > tb ? ta : tb);
        return;
    }
    if (top < 0) top = 0;
    if (bottom > SCREEN_H) bottom = SCREEN_H;
    if (bottom < 1) bottom = 1;
    if (top >= SCREEN_H) top = SCREEN_H - 1;
    cga_sync_area(top, bottom, cutoff);
}

static int16_t faster(int16_t speed, int16_t by) {
    speed += by;
    if (speed > MAX_SPEED) return MAX_SPEED;
    return speed < -MAX_SPEED ? -MAX_SPEED : speed;
}

// act on a key; 0 to quit
static int key(int k) {
    switch (k) {
    case 27: case 13: return 0;
    case ' ': dx = dy = 0; break;
    case 't': case 'T': torus = 1; x = wrap(x, SCREEN_W); y = wrap(y, SCREEN_H); break;
    case 'h': case 'H': torus = 0; break;
    case 0:                                     // an arrow: its scan code follows
        switch (getch()) {
        case 72: dy = faster(dy, -1); break;
        case 80: dy = faster(dy, 1); break;
        case 75: dx = faster(dx, -1); break;
        case 77: dx = faster(dx, 1); break;
        }
    }
    return 1;
}

static cga_hi_bmp_t* load() {
    cga_hi_bmp_t* bmp = cga_hi_bmp_load_pbm("..\\img\\CARDPACK.PBM", CGA_HI_BMP_MAX_BLOCKS);
    if (!bmp) return NULL;
    cga_hi_bmp_invert(bmp->blocks[0], bmp->blocks[0], bmp->block_size);     // PBM has black as 1, CGA white
    if (!cga_hi_bmp_rotate_right_all(bmp)) { cga_hi_bmp_free(bmp); return NULL; }
    return bmp;
}

void demo_bound() {
    static char under[CARD_W / 8 * CARD_H];
    cga_hi_bmp_slice_t face, mask;
    cga_hi_bmp_t* bmp;
    bios_video_mode_t original;
    uint16_t cutoff;
    uint32_t frames = 0, t0, t;
    int running = 1;

    printf("Edges: T wraps, H hangs, arrows steer, space stops, ESC quits\nloading the cards...\n");
    bmp = load();
    if (!bmp) { printf("can't load the cards\n"); return; }
    if (!cga_hi_bmp_slice_init(&face, bmp, CARD_FACE * CARD_H, CARD_H)
        || !cga_hi_bmp_slice_init(&mask, bmp, CARD_MASK * CARD_H, CARD_H)) { cga_hi_bmp_free(bmp); return; }
    printf("press a key to start\n");
    getch();

    original = env_set_video_mode(BIOS_CGA_GRAPHICS_MONOCHROME_640X200);
    cutoff = cga_sync_can_race() ? 70 : 0xFFFF;
    dither();
    torus = 1;
    x = 560; y = 120; dx = 3; dy = 1;
    cga_hi_block_copy_bound(under, at(x, y), CARD_W, CARD_H, cga_hi_bound_torus);
    t0 = *ticks;
    while (running) {
        cga_hi_bounder_t* bounder = torus ? cga_hi_bound_torus : cga_hi_bound_hang;
        int16_t ox = x, oy = y;
        move();
        sync(oy, y, cutoff);
        cga_hi_block_paste_bound(under, at(ox, oy), CARD_W, CARD_H, bounder);
        cga_hi_block_copy_bound(under, at(x, y), CARD_W, CARD_H, bounder);
        cga_hi_blit_draw_bound(face.blocks, mask.blocks, at(x, y), CARD_W, CARD_H, bounder);
        ++frames;
        if (kbhit()) {                          // put the background back with the bounder that saved it
            cga_hi_block_paste_bound(under, at(x, y), CARD_W, CARD_H, bounder);
            running = key(getch());
            cga_hi_block_copy_bound(under, at(x, y), CARD_W, CARD_H, torus ? cga_hi_bound_torus : cga_hi_bound_hang);
        }
    }
    t = *ticks - t0;
    env_set_video_mode(original);
    cga_hi_bmp_free(bmp);
    if (t) printf("%lu frames, %lu a second\n", frames, frames * 182UL / (t * 10UL));
}
