#ifndef CGA_HI_BLIT_H
#define CGA_HI_BLIT_H

#include <stdint.h>

/**
 * paste a bitmap to CGA mode 6 VRAM at pixel x,y using the pre-rotated
 * block for x mod 8, handles the odd/even bank interleave per row
 * no clipping, caller ensures bitmap lies within 640 x 200
 */
void cga_hi_blit_paste(char* const* bmps, uint32_t p, uint16_t w, uint16_t h);

/**
 * unchecked asm entry for cga_hi_blit_paste
 * @warning caller guarantees bmps != NULL, w > 0, h > 0, no clipping
 */
void cga_hi_blit_paste_raw(char* const* bmps, uint32_t p, uint16_t w, uint16_t h);
// "*" undecorated name for .asm; args in regs: bmps DX:AX, p CX:BX (CX = y, BX = x), w DI, h SI
// modify: registers the asm clobbers, so the caller won't rely on them surviving (DS, BP preserved by callee)
#pragma aux cga_hi_blit_paste_raw "*" parm [dx ax] [cx bx] [di] [si] modify [ax bx cx dx si di es];

void cga_hi_blit_grab(char* grab, uint16_t x, uint16_t y, uint16_t w, uint16_t h);

void cga_hi_blit(const char** bmps, const char** masks, char* grab, uint16_t x, uint16_t y, uint16_t w, uint16_t h);

#endif
