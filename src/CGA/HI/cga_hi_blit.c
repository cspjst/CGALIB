#include "cga_hi_blit.h"

#include "../cga_constants.h"
#include "../cga_row_offsets.h" // IWYU pragma: keep

#include <stdint.h>
#include <stdio.h>

void cga_hi_blit_paste(const char** bmps, uint32_t p, uint16_t w, uint16_t h) {
    // __watcall DX:AX bmps BX x CX y
    uint16_t bmp_data_seg, bmp_data_off, bmp_x, bmp_y;
    bmp_data_seg = bmp_data_off = bmp_x = bmp_y = 0;
    __asm {

        //lds     si, bmps
        //mov     dx, ds
        //mov     ax, si

        //mov     bmp_data_seg, dx
        //mov     bmp_data_off, ax
        //mov     bmp_x, bx
        //mov     bmp_y, cx

        mov     di, CGA_VIDEO_RAM_SEGMENT   ; load the VRAM segment address
        mov     es, di                      ; transer segment into ES
        lds     si, bmps                    ; DS:SI -> bmp.data[]
        mov     di, bx                      ; DI copy x
        and     bx, 7                       ; x mod 8
        shl     bx, 1                       ; BX word ptr
        add     si, bx
        mov     ax, [si]               ; seg bmp.data[BX]
        mov     dx, [si + 2]           ; DX:AX -> block
        xchg    bx, cx                      ; BX y CX 2(x mod 8)
        shl     bx, 1                       ; turn y into a word table index
        mov     si, seg CGA_ROW_OFFSETS     ; load the TABLE segment address
        mov     ds, si                      ; transer segment into DS
        mov     bx, CGA_ROW_OFFSETS[bx]     ; load the VRAM row offset address
        shr     di, 1                       ; calculate column byte x / 8
        shr     di, 1                       ; 8086 limited to single step shifts
        shr     di, 1
        add     di, bx                      ; DI = column byte + VRAM y offset
        mov     ds, dx
        mov     si, ax                      ; DS:SI->bmp ES:DI-> VRAM
        mov     cx, w
        shr     cx, 1                       ; calculate byte width
        shr     cx, 1                       ; 8086 limited to single step shifts
        shr     cx, 1
        mov     ax, cx
        mov     bx, h

PASTE:  mov     cx, ax
        rep movsb
        add     di, 2000h - 75h
        dec     bx
        jz      END
        mov     cx, ax
        rep movsb
        sub     di, 2000h - 75h
        dec     bx
        jz      END
        jmp     PASTE
END:
    }
    //printf("bmps %p DS:SI %04X:%04X x = %i, y = %i\n", bmps, bmp_data_seg, bmp_data_off, bmp_x, bmp_y);
}
