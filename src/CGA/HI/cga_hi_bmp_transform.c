/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#include "cga_hi_bmp_transform.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>

char* cga_hi_bmp_invert(char* src, char* dst, uint16_t size) {
    if (!src || !dst || !size) { errno = EINVAL; goto error; }
    __asm {
        // 1. setup the registers
        cld                         ; lodsw/stosw go forwards
        mov     cx, size            ; CX = byte counter
        lds     si, src             ; DS:SI -> source bitmap
        les     di, dst             ; ES:DI -> destination bitmap
        shr     cx, 1               ; CX = word counter, CF = odd byte
        jcxz    ODD                 ; less than a word
        // 2. invert bits
INVERT: lodsw                       ; grab next word of the bmp data
        not     ax                  ; invert, flags untouched
        stosw                       ; store inverted word
        loop    INVERT
        // 3. invert any odd trailing byte
ODD:    jnc     DONE                ; CF from shr still intact
        lodsb
        not     al
        stosb
DONE:
    }
    return dst;
error:
    perror(__FUNCTION__);
    return NULL;
}
