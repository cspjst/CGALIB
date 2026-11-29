#include "cga_hi_blit.h"

#include "../cga_constants.h"
#include "../cga_row_offsets.h" // IWYU pragma: keep

void cga_hi_blit_paste(const char** bmps, uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
    // __watcall DX:AX bmps BX x CX y
    __asm {

        mov     di, CGA_VIDEO_RAM_SEGMENT   ; load the VRAM segment address
        mov     es, di                      ; transer segment into ES
        mov     ds, dx                      ; seg bmps
        mov     si, ax                      ; DS:SI -> bmp.data[]
        mov     di, bx                      ; DI copy x
        and     bx, 7                       ; x mod 8
        shl     bx, 1                       ; BX word ptr
        mov     dx, [si + bx]               ; seg bmp.data[BX]
        mov     ax, [si + bx + 2]           ; DX:AX -> block
        xchg    bx, cx                      ; BX y CX 2(x mod 8)
        shl     bx, 1                       ; turn y into a word table index
        mov     si, seg CGA_ROW_OFFSETS     ; load the TABLE segment address
        mov     ds, si                      ; transer segment into DS
        mov     bx, CGA_ROW_OFFSETS[bx]     ; load the VRAM row offset address
        shr     di, 1                       ; calculate column byte x / 8
        shr     di, 1                       ; 8086 limited to single step shifts
        shr     di, 1
        add     bx, di                      ; BX offset + column byte


    }
}
