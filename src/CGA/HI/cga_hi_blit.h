/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 *
 * CGA mode 6 (640 x 200) bitmap transfers, named by how x is used:
 * + sprite - pixel positioned: bmps[] and masks[] hold 8 preshifted copies
 *            and x mod 8 picks the copy
 * + block  - byte aligned: the low 3 bits of x are ignored, used for the
 *            save-under (grab before drawing, put to restore)
 * w is in pixels, rounded up to whole bytes. All routines handle the
 * odd/even bank interleave per row. No clipping: the caller ensures the
 * area lies within 640 x 200.
 */
#ifndef CGA_HI_BLIT_H
#define CGA_HI_BLIT_H

#include <stdint.h>

/**
 * opaque paste of the preshifted bitmap for x mod 8 at pixel x,y
 * p packs the position: y in the high word, x in the low word
 * does nothing if bmps is NULL or w or h is 0
 */
void cga_hi_sprite_paste(char* const* bmps, uint32_t p, uint16_t w, uint16_t h);

/**
 * unchecked asm entry for cga_hi_sprite_paste
 * caller guarantees bmps != NULL, w > 0, h > 0, no clipping
 */
void cga_hi_sprite_paste_raw(char* const* bmps, uint32_t p, uint16_t w, uint16_t h);
// "*" undecorated name for .asm; args in regs: bmps DX:AX, p CX:BX (CX = y, BX = x), w DI, h SI
// modify: registers the asm clobbers, so the caller won't rely on them surviving (DS, BP preserved by callee)
#pragma aux cga_hi_sprite_paste_raw "*" parm [dx ax] [cx bx] [di] [si] modify [ax bx cx dx si di es];

/**
 * masked draw at pixel x,y: AND the preshifted mask for x mod 8 into VRAM,
 * then OR the matching preshifted image
 */
void cga_hi_sprite_draw(const char** bmps, const char** masks, uint16_t x, uint16_t y, uint16_t w, uint16_t h);

/**
 * copy the byte-aligned area at x,y from VRAM into buf
 */
void cga_hi_block_copy(char* buf, uint16_t x, uint16_t y, uint16_t w, uint16_t h);

/**
 * paste buf to the byte-aligned area at x,y in VRAM, the mirror of cga_hi_block_copy
 */
void cga_hi_block_paste(const char* buf, uint16_t x, uint16_t y, uint16_t w, uint16_t h);

#endif
