/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2027 Jeremy Simon Thornton
 */
#include "cga_hi_bound.h"

#include <stddef.h>

#include "../cga_constants.h"
#include "cga_hi_blit.h"

#define WIDTH   (CGA_BYTES_PER_ROW * 8)
#define HEIGHT  CGA_ROWS_PER_SCREEN

uint16_t cga_hi_bound_hang(uint32_t p, uint16_t w, uint16_t h, cga_hi_piece_t* pieces) {
    int16_t x = (int16_t)p;
    int16_t y = (int16_t)(p >> 16);
    int16_t col = x >> 3;                           // byte column, rounded down: -1 is column -1
    uint16_t bytes = (w + 7) >> 3;                  // the whole image's row
    uint16_t left = 0;                              // hidden bytes off the left
    uint16_t top = 0;                               // hidden rows off the top
    uint16_t show;                                  // visible bytes in a row

    if (x >= (int16_t)WIDTH || y >= (int16_t)HEIGHT) return 0;
    if (col < 0) { left = -col; col = 0; }
    if (y < 0) { top = -y; y = 0; }
    if (left >= bytes || top >= h) return 0;

    show = bytes - left;
    if (show > CGA_BYTES_PER_ROW - col) show = CGA_BYTES_PER_ROW - col;
    h -= top;
    if (h > HEIGHT - y) h = HEIGHT - y;

    pieces->at.x = (col << 3) | (x & 7);
    pieces->at.y = y;
    pieces->skip = top * bytes + left;
    pieces->gap = bytes - show;
    pieces->w = show << 3;
    pieces->h = h;
    return 1;
}

uint16_t cga_hi_bound_torus(uint32_t p, uint16_t w, uint16_t h, cga_hi_piece_t* pieces) {
    int16_t x = (int16_t)p;
    int16_t y = (int16_t)(p >> 16);
    uint16_t bytes = (w + 7) >> 3;                  // the whole image's row
    uint16_t cols[2], rows[2];                      // sizes before and after the edge, in bytes and in rows
    uint16_t col, n = 0;

    while (x < 0) x += WIDTH;
    while (x >= (int16_t)WIDTH) x -= WIDTH;
    while (y < 0) y += HEIGHT;
    while (y >= (int16_t)HEIGHT) y -= HEIGHT;
    col = x >> 3;

    cols[0] = CGA_BYTES_PER_ROW - col;
    if (cols[0] > bytes) cols[0] = bytes;
    cols[1] = bytes - cols[0];
    if (cols[1] > col) cols[1] = col;
    rows[0] = HEIGHT - y;
    if (rows[0] > h) rows[0] = h;
    rows[1] = h - rows[0];
    if (rows[1] > (uint16_t)y) rows[1] = y;

    for (uint16_t j = 0; j < 2; ++j) {
        if (!rows[j]) continue;
        for (uint16_t i = 0; i < 2; ++i) {
            if (!cols[i]) continue;
            pieces->at.x = (i ? 0 : col << 3) | (x & 7);    // 640 is a multiple of 8: the same block both sides
            pieces->at.y = j ? 0 : y;
            pieces->skip = (j ? rows[0] * bytes : 0) + (i ? cols[0] : 0);
            pieces->gap = bytes - cols[i];
            pieces->w = cols[i] << 3;
            pieces->h = rows[j];
            ++pieces;
            ++n;
        }
    }
    return n;
}

void cga_hi_blit_draw_bound(const char** bmps, const char** masks, uint32_t p, uint16_t w, uint16_t h,
                            cga_hi_bounder_t* bounder) {
    cga_hi_piece_t pieces[CGA_HI_MAX_PIECES];
    cga_hi_piece_t* piece = pieces;
    uint16_t n;
    if (!bmps || !masks || !w || !h || !bounder) return;
    for (n = bounder(p, w, h, pieces); n; --n, ++piece) {
        if (piece->skip | piece->gap)
            cga_hi_blit_draw_part_raw(bmps, piece->at.u, masks, piece->skip, piece->gap, piece->w, piece->h);
        else
            cga_hi_blit_draw_raw(bmps, piece->at.u, masks, piece->w, piece->h);
    }
}

void cga_hi_block_copy_bound(char* buf, uint32_t p, uint16_t w, uint16_t h, cga_hi_bounder_t* bounder) {
    cga_hi_piece_t pieces[CGA_HI_MAX_PIECES];
    cga_hi_piece_t* piece = pieces;
    uint16_t n;
    if (!buf || !w || !h || !bounder) return;
    for (n = bounder(p, w, h, pieces); n; --n, ++piece) {
        cga_hi_block_copy_raw(buf, piece->at.u, piece->w, piece->h);
        buf += (piece->w >> 3) * piece->h;
    }
}

void cga_hi_block_paste_bound(const char* buf, uint32_t p, uint16_t w, uint16_t h, cga_hi_bounder_t* bounder) {
    cga_hi_piece_t pieces[CGA_HI_MAX_PIECES];
    cga_hi_piece_t* piece = pieces;
    uint16_t n;
    if (!buf || !w || !h || !bounder) return;
    for (n = bounder(p, w, h, pieces); n; --n, ++piece) {
        cga_hi_block_paste_raw(buf, piece->at.u, piece->w, piece->h);
        buf += (piece->w >> 3) * piece->h;
    }
}
