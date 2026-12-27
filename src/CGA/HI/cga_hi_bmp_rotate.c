/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#include "cga_hi_bmp_rotate.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>

#include "cga_hi_bmp.h"

char* cga_hi_bmp_rotate_right(char* src, char* dst, uint16_t w, uint16_t h) {
    if (!src || !dst) { errno = EINVAL; goto error; }
    __asm {
        // 1. setup the registers
        cld                         ; lodsb/stosb go forwards
        mov     dx, h               ; DX = height
        mov     cx, w               ; CX = width
        lds     si, src             ; DS:SI -> source bitmap
        les     di, dst             ; ES:DI -> destination bitmap
        // 2. calculate byte width of the bitmap
        add     cx, 7               ; fix: round up, matches bitmap row stride
        shr     cx, 1               ; div 8 to get byte width
        shr     cx, 1               ; hi res mode 8 pixels per byte
        shr     cx, 1               ; poor old single shift 8086/88
        mov     bx, cx              ; BX = byte width for every row
        jcxz    DONE                ; invalid width 0
        test    dx, dx
        jz      DONE                ; invalid height 0
        // 3.0 setup the carry flag with the last pixel of the row
ROW:    mov     cx, bx              ; reload byte width
        mov     al, [si + bx - 1]   ; last byte of row
        rcr     al, 1               ; its LSB -> CF
        // 3.1 process a row
COL:    lodsb                       ; grab next byte of the row
        rcr     al, 1               ; CF->MSB and LSB->CF
        stosb                       ; store rotated byte
        loop    COL
        // 4. next row
        dec     dx
        jnz     ROW
DONE:
    }
    return dst;
error:
    perror(__FUNCTION__);
    return NULL;
}

cga_hi_bmp_t* cga_hi_bmp_rotate_right_all(cga_hi_bmp_t* bmp) {    if (!bmp) { errno = EINVAL; goto error; }
    for (uint16_t i = 1; i < bmp->block_count; ++i)
        if (!cga_hi_bmp_rotate_right(bmp->blocks[i - 1], bmp->blocks[i], bmp->width, bmp->height)) return NULL;
    return bmp;
error:
    perror(__FUNCTION__);
    return NULL;
}
