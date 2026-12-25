/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#include "cga_hi_fgcol.h"
#include "../cga_constants.h"

void cga_hi_set_foreground_colour(cga_palette_colour_t colour) {
    __asm {
        .8086
        mov     cl, al
        mov     ax, CGA_BDA_SEGMENT      ; BDA segment
        mov     es, ax                   ; preserve DS
        mov     al, es:[CGA_BDA_PALETTE] ; read BDA palette shadow
        and     al, 0F0h                 ; preserve bits 7..4
        or      al, cl                   ; merge foreground colour
        mov     es:[CGA_BDA_PALETTE], al ; update BDA shadow
        mov     dx, CGA_PALETTE_REG      ; port 3D9h
        out     dx, al
    }
}
