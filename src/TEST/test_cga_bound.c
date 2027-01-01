/**
 * Tests for cga_hi_bound. Written by Claude.
 */
#include "test_cga_bound.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/ENV/env_video_mode.h"

#include "../CGA/HI/cga_hi_bound.h"

#define VRAM_BYTES  16384
#define MAX_BYTES   6       // a row of the widest image
#define MAX_ROWS    24
#define GUARD       0x5A    // after the save-under buffer

static uint8_t __far* const vram = (uint8_t __far*)0xB8000000UL;
static uint16_t seed = 1;

static uint16_t rnd() {
    seed ^= seed << 7;
    seed ^= seed >> 9;
    seed ^= seed << 8;
    return seed;
}

static uint32_t at(int x, int y) {
    return ((uint32_t)(uint16_t)y << 16) | (uint16_t)x;
}

static long errors;
static long drawn;
static uint8_t* before;
static uint8_t* expect;

// one draw and save-under round trip of a w x h image at x, y
static void check(const char** bmps, const char** masks, int x, int y, uint16_t w, uint16_t h, int torus) {
    cga_hi_bounder_t* bounder = torus ? cga_hi_bound_torus : cga_hi_bound_hang;
    char under[MAX_BYTES * MAX_ROWS + 1];
    uint16_t bytes = (w + 7) / 8;
    int shown = 0;
    _fmemcpy(vram, before, VRAM_BYTES);
    memcpy(expect, before, VRAM_BYTES);
    for (int r = 0; r < (int)h; ++r)
        for (int b = 0; b < (int)bytes; ++b) {
            int col = (x - (x & 7)) / 8 + b;
            int row = y + r;
            if (torus) {
                col = (col % 80 + 80) % 80;
                row = (int)(((long)y + r) % 200 + 200) % 200;
            }
            if (col >= 0 && col < 80 && row >= 0 && row < 200) {
                uint16_t v = (row & 1) * 0x2000 + (row / 2) * 80 + col;
                expect[v] = (expect[v] & masks[x & 7][r * bytes + b]) | bmps[x & 7][r * bytes + b];
                shown = 1;
            }
        }
    drawn += shown;
    under[bytes * h] = GUARD;
    cga_hi_block_copy_bound(under, at(x, y), w, h, bounder);
    cga_hi_blit_draw_bound(bmps, masks, at(x, y), w, h, bounder);
    if (_fmemcmp(vram, expect, VRAM_BYTES)) ++errors;
    cga_hi_block_paste_bound(under, at(x, y), w, h, bounder);
    if (_fmemcmp(vram, before, VRAM_BYTES)) ++errors;
    if (under[bytes * h] != GUARD) ++errors;
}

static void check_all(const char** bmps, const char** masks, int torus) {
    static const int xs[] = { -49, -48, -47, -41, -40, -9, -8, -7, -1, 0, 1, 7, 8, 300, 591, 592, 593, 599, 600, 607,
                              623, 624, 625, 631, 632, 633, 639, 640, 641, 32767, -32767 };
    static const int ys[] = { -25, -24, -23, -2, -1, 0, 1, 100, 175, 176, 177, 198, 199, 200, 201, 32767, -32767 };
    long n = 0;
    errors = drawn = 0;
    for (int i = 0; i < sizeof(xs) / sizeof(xs[0]); ++i)
        for (int j = 0; j < sizeof(ys) / sizeof(ys[0]); ++j) {
            check(bmps, masks, xs[i], ys[j], 48, 24, torus);    // even bytes a row
            check(bmps, masks, xs[i], ys[j], 40, 23, torus);    // odd
            n += 2;
        }
    for (int i = 0; i < 500; ++i, ++n)
        check(bmps, masks, (int)(rnd() % 760) - 60, (int)(rnd() % 260) - 30, rnd() % 48 + 1, rnd() % 24 + 1, torus);
    printf("cga_hi_bound_%s: %ld positions, %ld showing, %ld errors\n", torus ? "torus" : "hang", n, drawn, errors);
    fflush(stdout);                         // or a failed assert loses it when the output goes to a file
    assert(errors == 0);
}

void test_cga_bound() {
    const char* bmps[8];
    const char* masks[8];
    char* art = malloc(2 * 8 * MAX_BYTES * MAX_ROWS);       // one allocation, so images and masks share a segment
    bios_video_mode_t original;
    before = malloc(VRAM_BYTES);
    expect = malloc(VRAM_BYTES);
    assert(art && before && expect);
    for (int i = 0; i < 2 * 8 * MAX_BYTES * MAX_ROWS; ++i) art[i] = (char)rnd();
    for (int i = 0; i < VRAM_BYTES; ++i) before[i] = (uint8_t)rnd();
    for (int i = 0; i < 8; ++i) {
        bmps[i] = art + i * MAX_BYTES * MAX_ROWS;
        masks[i] = art + (8 + i) * MAX_BYTES * MAX_ROWS;
    }
    original = env_set_video_mode(BIOS_CGA_GRAPHICS_MONOCHROME_640X200);
    check_all(bmps, masks, 0);
    check_all(bmps, masks, 1);
    env_set_video_mode(original);
    free(expect);
    free(before);
    free(art);
    printf("PASS\n");
}
