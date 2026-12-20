/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 *
 * CGA mode 6 (640 x 200) bitmap transfers, named by how x is used:
 * + screen - the whole 640 x 200 screen, no position or size
 * + block  - byte aligned: the low 3 bits of x are ignored, used for the save-under (copy before drawing, paste to restore)
 * + blit   - pixel positioned: bmps[] and masks[] hold 8 preshifted copies and x mod 8 picks the copy
 * @note width w is in pixels, rounded up to whole bytes.
 * All routines handle the odd/even bank interleave per row.
 * @warn No clipping: the caller ensures the area lies within 640 x 200.
 */
#ifndef CGA_HI_BLIT_H
#define CGA_HI_BLIT_H

#include <stdint.h>

#include "../cga_sync.h"

/**
 * paste a full-screen 640 x 200 image from buf to VRAM, the mirror of
 * cga_hi_screen_copy: buf is the same row-order raster, 80 bytes x 200 rows
 * (16,000 bytes); the bank interleave is done here
 */
void cga_hi_screen_paste(const char* buf);

/**
 * copy the full 640 x 200 screen from VRAM into buf
 * buf gets a row-order raster, 80 bytes x 200 rows (16,000 bytes), e.g. the
 * blocks[0] of a cga_hi_bmp_t; the bank interleave is undone here
 */
void cga_hi_screen_copy(char* buf);

/**
 * paste buf to the byte-aligned area at x,y in VRAM, the mirror of cga_hi_block_copy
 * p packs the position: y in the high word, x in the low word
 */
void cga_hi_block_paste(const char* buf, uint32_t p, uint16_t w, uint16_t h);

/**
 * unchecked asm entry for cga_hi_block_paste
 * caller guarantees buf != NULL, w > 0, h > 0, no clipping
 */
void cga_hi_block_paste_raw(const char* buf, uint32_t p, uint16_t w, uint16_t h);
// "*" undecorated name for .asm; args in regs: buf DX:AX, p CX:BX (CX = y, BX = x); w, h on the stack, routine pops
// modify: registers the asm clobbers, so the caller won't rely on them surviving (BP preserved by callee)
#pragma aux cga_hi_block_paste_raw "*" parm routine [dx ax] [cx bx] modify [ax bx cx dx si di ds es];

/**
 * copy the byte-aligned area at x,y from VRAM into buf, the mirror of cga_hi_block_paste
 * p packs the position: y in the high word, x in the low word
 * does nothing if buf is NULL or w or h is 0
 */
void cga_hi_block_copy(char* buf, uint32_t p, uint16_t w, uint16_t h);

/**
 * unchecked asm entry for cga_hi_block_copy
 * caller guarantees buf != NULL, w > 0, h > 0, no clipping
 */
void cga_hi_block_copy_raw(char* buf, uint32_t p, uint16_t w, uint16_t h);
// "*" undecorated name for .asm; args in regs: buf DX:AX, p CX:BX (CX = y, BX = x); w, h on the stack, routine pops
// modify: registers the asm clobbers, so the caller won't rely on them surviving
#pragma aux cga_hi_block_copy_raw "*" parm routine [dx ax] [cx bx] modify [ax bx cx dx si di ds es];

/**
 * opaque paste of the preshifted bitmap for x mod 8 at pixel x,y
 * p packs the position: y in the high word, x in the low word
 * does nothing if bmps is NULL or w or h is 0
 */
void cga_hi_blit_paste(const char** bmps, uint32_t p, uint16_t w, uint16_t h);

/**
 * unchecked asm entry for cga_hi_blit_paste
 * caller guarantees bmps != NULL, w > 0, h > 0, no clipping
 */
void cga_hi_blit_paste_raw(const char** bmps, uint32_t p, uint16_t w, uint16_t h);
// "*" undecorated name for .asm; args in regs: bmps DX:AX, p CX:BX (CX = y, BX = x); w, h on the stack, routine pops
// modify: registers the asm clobbers, so the caller won't rely on them surviving
#pragma aux cga_hi_blit_paste_raw "*" parm routine [dx ax] [cx bx] modify [ax bx cx dx si di ds es];

/**
 * AND the preshifted bitmaps for x mod 8 into VRAM at pixel x,y
 * p packs the position: y in the high word, x in the low word
 * does nothing if bmps is NULL or w or h is 0
 */
void cga_hi_blit_and(const char** bmps, uint32_t p, uint16_t w, uint16_t h);

/**
 * unchecked asm entry for cga_hi_blit_and
 * caller guarantees bmps != NULL, w > 0, h > 0, no clipping
 */
void cga_hi_blit_and_raw(const char** bmps, uint32_t p, uint16_t w, uint16_t h);
// "*" undecorated name for .asm; args in regs: bmps DX:AX, p CX:BX (CX = y, BX = x); w, h on the stack, routine pops
// modify: registers the asm clobbers, so the caller won't rely on them surviving
#pragma aux cga_hi_blit_and_raw "*" parm routine [dx ax] [cx bx] modify [ax bx cx dx si di ds es];

/**
 * OR the preshifted bitmaps for x mod 8 into VRAM at pixel x,y
 * p packs the position: y in the high word, x in the low word
 * does nothing if bmps is NULL or w or h is 0
 */
void cga_hi_blit_or(const char** bmps, uint32_t p, uint16_t w, uint16_t h);

/**
 * unchecked asm entry for cga_hi_blit_or
 * caller guarantees bmps != NULL, w > 0, h > 0, no clipping
 */
void cga_hi_blit_or_raw(const char** bmps, uint32_t p, uint16_t w, uint16_t h);
// "*" undecorated name for .asm; args in regs: bmps DX:AX, p CX:BX (CX = y, BX = x); w, h on the stack, routine pops
// modify: registers the asm clobbers, so the caller won't rely on them surviving
#pragma aux cga_hi_blit_or_raw "*" parm routine [dx ax] [cx bx] modify [ax bx cx dx si di ds es];


/**
 * Draw (mask then image) into VRAM at pixel x,y:
 * AND the preshifted mask for x mod 8 into VRAM then OR the matching preshifted image
 * p packs the position: y in the high word, x in the low word
 */
inline void cga_hi_blit_draw(const char** bmps, const char** masks, uint32_t p, uint16_t w, uint16_t h) {
    if (!bmps || !masks || !w || !h) return;
    cga_sync();
    cga_hi_blit_and_raw(masks, p, w, h);
    cga_hi_blit_or_raw(bmps, p, w, h);
}


#endif
