/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#ifndef CGA_HI_BMP_PBM_H
#define CGA_HI_BMP_PBM_H

#include <stdint.h>

#include "cga_hi_bmp.h"

/**
 * The PBM (P4) bitstream file format is a close match to the 1-bit-per-pixel (1bpp)
 * 8 pixels per byte, MSB..LSB left..right pixel, CGA mode 6 "hi res" layout.
 * Each row is padded to a whole byte, matching ((width + 7) >> 3) bytes per row.
 * However, and rather bizarrely, the PBM format pixel 1 is black and 0 is white.
 *
 * Only the strict form of the header is supported, one field group per line:
 *   P4\n
 *   # optional comment lines\n
 *   <width> <height>\n
 *   <binary raster data>
 * The looser form allowed by the netpbm spec, with fields separated by any
 * whitespace (e.g. "P4 64 32\n" on one line), is not supported.
 */
cga_hi_bmp_t* cga_hi_bmp_load_pbm(const char* file_path, uint16_t block_count);

/**
 * save data block 0 of a bitmap as a PBM (P4) file in the strict header form
 * read by cga_hi_bmp_load_pbm, with no comment lines:
 *   P4\n
 *   <width> <height>\n
 *   <binary raster data>
 * The data is written as is, so invert it first to keep PBM's 1 = black.
 * On a failed write the partial file is removed.
 * returns bytes written or 0
 */
uint32_t cga_hi_bmp_save_pbm(const char* file_path, const cga_hi_bmp_t* bmp);

#endif
