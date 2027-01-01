/**
 * Tests for cga_hi_bound. Written by Claude.
 */
#ifndef TEST_CGA_BOUND_H
#define TEST_CGA_BOUND_H

/**
 * draws and save-unders hanging off every edge, then wrapped round it, each compared byte for byte with a slow reference in C
 * the whole 16 KB of VRAM is compared, so a byte written off the visible screen fails too
 */
void test_cga_bound();

#endif
