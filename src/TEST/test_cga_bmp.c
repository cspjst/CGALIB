/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#include "test_cga_bmp.h"
#include "../CGA/HI/cga_hi_bmp.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>

#define TEST_RAW_FILE   "test_bmp.raw"      // 8.3 safe
#define TEST_WIDTH      20                  // not a multiple of 8, exercises rounding
#define TEST_HEIGHT     10
#define TEST_NBLOCKS    8

static int failures;

#define CHECK(cond) do { if (!(cond)) { ++failures; \
    printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); } } while (0)

/**
 * write a bare raw header, no blocks, for negative tests
 */
static void write_header(uint16_t width, uint16_t height, uint16_t size, uint16_t block_count) {
    uint16_t hdr[CGA_HI_BMP_OFFSET_BLOCKS >> 1];
    FILE* f = fopen(TEST_RAW_FILE, "wb");
    if (!f) { perror(__FUNCTION__); return; }
    hdr[CGA_HI_BMP_OFFSET_WIDTH >> 1]   = width;
    hdr[CGA_HI_BMP_OFFSET_HEIGHT >> 1]  = height;
    hdr[CGA_HI_BMP_OFFSET_BLOCK_SIZE >> 1]    = size;
    hdr[CGA_HI_BMP_OFFSET_BLOCK_COUNT >> 1] = block_count;
    fwrite(hdr, sizeof hdr, 1, f);
    fclose(f);
}

/**
 * save a patterned bitmap, load it back, compare header and every block
 */
static void test_round_trip() {
    cga_hi_bmp_t* src;
    cga_hi_bmp_t* dst = NULL;
    char** data;
    uint16_t i, j;

    src = cga_hi_bmp_new(TEST_WIDTH, TEST_HEIGHT, TEST_NBLOCKS);
    CHECK(src);
    if (!src) return;
    CHECK(src->block_size == ((TEST_WIDTH + 7) >> 3) * TEST_HEIGHT);
    data = cga_hi_bmp_alloc_blocks(src, src->block_count);
    CHECK(data);
    if (!data) goto release;
    // 1. distinct pattern per block so a block mix-up is caught
    for (i = 0; i < src->block_count; ++i)
        for (j = 0; j < src->block_size; ++j)
            src->blocks[i][j] = (char)(i * 31 + j);
    // 2. save, size returned is header + all blocks
    CHECK(cga_hi_bmp_save_raw(TEST_RAW_FILE, src) ==
          CGA_HI_BMP_OFFSET_BLOCKS + (uint32_t)src->block_count * src->block_size);
    // 3. load and compare
    dst = cga_hi_bmp_load_raw(TEST_RAW_FILE);
    CHECK(dst);
    if (!dst) goto release;
    CHECK(dst->width == src->width);
    CHECK(dst->height == src->height);
    CHECK(dst->block_size == src->block_size);
    CHECK(dst->block_count == src->block_count);
    for (i = 0; i < src->block_count; ++i) {
        CHECK(dst->blocks[i] && dst->blocks[i] != src->blocks[i]);
        CHECK(!memcmp(dst->blocks[i], src->blocks[i], src->block_size));
    }
release:
    cga_hi_bmp_free(dst);
    cga_hi_bmp_free(src);
    remove(TEST_RAW_FILE);
}

/**
 * save must reject bad arguments and leave no file behind
 */
static void test_save_invalid() {
    cga_hi_bmp_t* bmp;
    FILE* f;

    remove(TEST_RAW_FILE);
    CHECK(!cga_hi_bmp_save_raw(TEST_RAW_FILE, NULL));
    bmp = cga_hi_bmp_new(TEST_WIDTH, TEST_HEIGHT, TEST_NBLOCKS);
    CHECK(bmp);
    if (!bmp) return;
    CHECK(!cga_hi_bmp_save_raw(NULL, bmp));
    CHECK(!cga_hi_bmp_save_raw(TEST_RAW_FILE, bmp));   // blocks not allocated
    f = fopen(TEST_RAW_FILE, "rb");
    CHECK(!f);                                          // no file created
    if (f) fclose(f);
    cga_hi_bmp_free(bmp);
    remove(TEST_RAW_FILE);
}

/**
 * load must reject missing, short and inconsistent files
 */
static void test_load_invalid() {
    uint16_t size = ((TEST_WIDTH + 7) >> 3) * TEST_HEIGHT;

    // 1. missing file
    remove(TEST_RAW_FILE);
    CHECK(!cga_hi_bmp_load_raw(TEST_RAW_FILE));
    // 2. valid header but no data
    write_header(TEST_WIDTH, TEST_HEIGHT, size, TEST_NBLOCKS);
    CHECK(!cga_hi_bmp_load_raw(TEST_RAW_FILE));
    // 3. stored size disagrees with width x height
    write_header(TEST_WIDTH, TEST_HEIGHT, size + 1, TEST_NBLOCKS);
    CHECK(!cga_hi_bmp_load_raw(TEST_RAW_FILE));
    // 4. too many blocks
    write_header(TEST_WIDTH, TEST_HEIGHT, size, CGA_HI_BMP_MAX_BLOCKS + 1);
    CHECK(!cga_hi_bmp_load_raw(TEST_RAW_FILE));
    remove(TEST_RAW_FILE);
}

int test_cga_bmp() {
    failures = 0;
    printf("test_cga_bmp: error messages below are expected from negative tests\n");
    test_round_trip();
    test_save_invalid();
    test_load_invalid();
    printf("test_cga_bmp: %s, %d failure(s)\n", failures ? "FAIL" : "PASS", failures);
    return failures;
}
