/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2027 Jeremy Simon Thornton
 *
 * CGA mode 6 drawing that may cross the edges of the screen
 * a bounder is a function that is told where an image wants to be, and works out which pieces of it to draw
 * + the blit and the save-under take the same bounder and so the same pieces: they can't disagree
 * + sides are cut by whole bytes, as the edges of the screen are byte boundaries and the images are preshifted
 * + an image wholly on the screen goes through the same fast blit as cga_hi_blit_draw
 * @note positions are read as signed here: x = 65535 is -1, one pixel off the left
 */
#ifndef CGA_HI_BOUND_H
#define CGA_HI_BOUND_H

#include <stdint.h>

#include "../cga_types.h"

#define CGA_HI_MAX_PIECES   4       // an image wrapped round a corner

/**
 * a piece of an image, wholly on the screen
 */
typedef struct {
    cga_point_t at;     // where it goes; x mod 8 is the whole image's, and picks the preshifted block
    uint16_t skip;      // bytes into the block where the piece starts
    uint16_t gap;       // bytes to step over at the end of each row, hidden
    uint16_t w;         // pixels, whole bytes
    uint16_t h;         // rows
} cga_hi_piece_t;

/**
 * a bounder: fills pieces, which has room for CGA_HI_MAX_PIECES, for a w x h image at p
 * p packs the position: y in the high word, x in the low word, both signed
 * @return how many pieces, 0 if none of the image shows
 */
typedef uint16_t cga_hi_bounder_t(uint32_t p, uint16_t w, uint16_t h, cga_hi_piece_t* pieces);

/**
 * a bounder that lets an image hang off any edge: one piece, the part on the screen, or none
 */
uint16_t cga_hi_bound_hang(uint32_t p, uint16_t w, uint16_t h, cga_hi_piece_t* pieces);

/**
 * a bounder that makes the screen a torus: what goes off one edge comes on at the opposite one
 * 1 piece, or 2 across an edge, or 4 across a corner; the piece at the image's top left is always the first
 * any position will do, x and y are wrapped first
 * @note quickest when x and y are within a screen or so of the real one: they are wrapped by adding, not by dividing
 * @note an image larger than the screen is cut off where it would meet itself
 */
uint16_t cga_hi_bound_torus(uint32_t p, uint16_t w, uint16_t h, cga_hi_piece_t* pieces);

/**
 * cga_hi_blit_draw for the pieces that bounder finds
 * does nothing if bmps, masks or bounder is NULL or w or h is 0
 * @warn bmps[x mod 8] and masks[x mod 8] must share a segment (true for slices of one strip)
 */
void cga_hi_blit_draw_bound(const char** bmps, const char** masks, uint32_t p, uint16_t w, uint16_t h,
                            cga_hi_bounder_t* bounder);

/**
 * cga_hi_block_copy for the pieces that bounder finds, one after another in buf: a save-under
 * buf needs no more room than for cga_hi_block_copy
 * does nothing if buf or bounder is NULL or w or h is 0
 */
void cga_hi_block_copy_bound(char* buf, uint32_t p, uint16_t w, uint16_t h, cga_hi_bounder_t* bounder);

/**
 * paste back what cga_hi_block_copy_bound saved
 * @warn give it the same p, w, h and bounder
 */
void cga_hi_block_paste_bound(const char* buf, uint32_t p, uint16_t w, uint16_t h, cga_hi_bounder_t* bounder);

/**
 * unchecked asm entry for one piece: VRAM = (VRAM AND mask) OR image, as cga_hi_blit_draw_raw
 * caller guarantees bmps != NULL, masks != NULL, w > 0, h > 0, and the piece wholly on the screen
 * @warn bmps[x mod 8] and masks[x mod 8] must share a segment (true for slices of one strip)
 */
void cga_hi_blit_draw_part_raw(const char** bmps, uint32_t p, const char** masks, uint16_t skip, uint16_t gap,
                               uint16_t w, uint16_t h);
// "*" undecorated name for .asm; args in regs: bmps DX:AX, p CX:BX (CX = y, BX = x);
// masks (far), skip, gap, w, h on the stack, routine pops
// modify: registers the asm clobbers, so the caller won't rely on them surviving (BP preserved by callee)
#pragma aux cga_hi_blit_draw_part_raw "*" parm routine [dx ax] [cx bx] modify [ax bx cx dx si di ds es];

#endif
