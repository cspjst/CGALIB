/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#include "test_cga_pbm.h"
#include "../CGA/HI/cga_hi_bmp.h"
#include "../CGA/HI/cga_hi_bmp_pbm.h"

#include <stdint.h>
#include <stdio.h>
#include <errno.h>

#define TEST_PBM_FILE   "test_pbm.pbm"      // 8.3 safe
#define TEST_WIDTH      20                  // must match "20 10" in headers below
#define TEST_HEIGHT     10
#define TEST_SIZE       (((TEST_WIDTH + 7) >> 3) * TEST_HEIGHT)
#define TEST_NBLOCKS    8
#define TEST_PATTERN(j) ((char)((j) * 7 + 1))

static int failures;

#define CHECK(cond) do { if (!(cond)) { ++failures; \
    printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); } } while (0)

/**
 * write a pbm test file, text header followed by nbytes of patterned data
 */
static void write_pbm(const char* header, uint16_t nbytes) {
    char data[TEST_SIZE];
    uint16_t j;
    FILE* f = fopen(TEST_PBM_FILE, "wb");
    if (!f) { perror(__FUNCTION__); return; }
    for (j = 0; j < TEST_SIZE; ++j)
        data[j] = TEST_PATTERN(j);
    fputs(header, f);
    if (nbytes) fwrite(data, nbytes, 1, f);
    fclose(f);
}

/**
 * load a valid file with a comment line, check header, data and blocks
 */
static void test_valid() {
    cga_hi_bmp_t* bmp;
    uint16_t i, j;

    write_pbm("P4\n# test comment\n20 10\n", TEST_SIZE);
    bmp = cga_hi_bmp_load_pbm(TEST_PBM_FILE, TEST_NBLOCKS);
    CHECK(bmp);
    if (!bmp) goto release;
    CHECK(bmp->width == TEST_WIDTH);
    CHECK(bmp->height == TEST_HEIGHT);
    CHECK(bmp->block_size == TEST_SIZE);
    CHECK(bmp->block_count == TEST_NBLOCKS);
    // 1. block 0 holds the file data
    for (j = 0; j < TEST_SIZE; ++j)
        if (bmp->blocks[0][j] != TEST_PATTERN(j)) break;
    CHECK(j == TEST_SIZE);
    // 2. remaining blocks allocated ready for rotation
    for (i = 1; i < bmp->block_count; ++i)
        CHECK(bmp->blocks[i]);
release:
    cga_hi_bmp_free(bmp);
    remove(TEST_PBM_FILE);
}

/**
 * every malformed input must return NULL
 */
static void test_invalid() {
    // 1. arguments and missing file
    CHECK(!cga_hi_bmp_load_pbm(NULL, 1));
    remove(TEST_PBM_FILE);
    CHECK(!cga_hi_bmp_load_pbm(TEST_PBM_FILE, 1));
    // 2. empty file
    write_pbm("", 0);
    CHECK(!cga_hi_bmp_load_pbm(TEST_PBM_FILE, 1));
    // 3. wrong magic, P1 is ascii pbm
    write_pbm("P1\n20 10\n", TEST_SIZE);
    CHECK(!cga_hi_bmp_load_pbm(TEST_PBM_FILE, 1));
    // 4. comments but no dimensions
    write_pbm("P4\n# only a comment\n", 0);
    CHECK(!cga_hi_bmp_load_pbm(TEST_PBM_FILE, 1));
    // 5. non numeric dimensions
    write_pbm("P4\nabc def\n", TEST_SIZE);
    CHECK(!cga_hi_bmp_load_pbm(TEST_PBM_FILE, 1));
    // 6. zero width, size 0 rejected by cga_hi_bmp_new
    write_pbm("P4\n0 10\n", 0);
    CHECK(!cga_hi_bmp_load_pbm(TEST_PBM_FILE, 1));
    // 7. data one byte short
    write_pbm("P4\n20 10\n", TEST_SIZE - 1);
    CHECK(!cga_hi_bmp_load_pbm(TEST_PBM_FILE, 1));
    // 8. block_count out of range on a good file
    write_pbm("P4\n20 10\n", TEST_SIZE);
    CHECK(!cga_hi_bmp_load_pbm(TEST_PBM_FILE, 0));
    CHECK(!cga_hi_bmp_load_pbm(TEST_PBM_FILE, CGA_HI_BMP_MAX_BLOCKS + 1));
    remove(TEST_PBM_FILE);
}

int test_cga_pbm() {
    failures = 0;
    printf("test_cga_pbm: error messages below are expected from negative tests\n");
    test_valid();
    test_invalid();
    getchar();
    printf("test_cga_pbm: %s, %d failure(s)\n", failures ? "FAIL" : "PASS", failures);
    return failures;
}
