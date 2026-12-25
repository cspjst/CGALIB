/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#include "cga_hi_blit.h"

#include <stdint.h>

#include "../cga_constants.h"
#include "../cga_row_offsets.h" // IWYU pragma: keep

void cga_hi_screen_paste(const char* buf) {
    __asm {
        .8086
        cld                                 ; incremental MOVSW
        lds     si, buf                     ; DS:SI -> linear source
        mov     di, CGA_VIDEO_RAM_SEGMENT   ; load even VRAM segment address
        mov     es, di                      ; ES:DI -> VRAM
        xor     di, di                      ; 0 is an even number so bank 0
        mov     dx, CGA_ROWS_PER_BANK       ; 100 rows/bank

ROWS:   mov     cx, CGA_WORDS_PER_ROW       ; load REP count
        rep     movsw                       ; copy 40 word row to bank 0
        add     di, 1FB0h                   ; 2000h - 80: start of bank 1 row
        mov     cx, CGA_WORDS_PER_ROW       ; load REP count
        rep     movsw                       ; copy 40 word row to bank 1
        sub     di, 2000h                   ; start of next bank 0 row
        dec     dx                          ; next 2 rows
        jnz     ROWS                        ; until done
    }
}

void cga_hi_screen_copy(char* buf) {
    __asm {
        .8086
        cld                                 ; incremental MOVSW
        les     di, buf                     ; ES:DI -> linear destination
        mov     si, CGA_VIDEO_RAM_SEGMENT   ; load even VRAM segment address
        mov     ds, si                      ; DS:SI -> VRAM
        xor     si, si                      ; 0 is an even number so bank 0
        mov     dx, CGA_ROWS_PER_BANK       ; 100 rows/bank

ROWS:   mov     cx, CGA_WORDS_PER_ROW       ; load REP count
        rep     movsw                       ; copy 40 word row from bank 0
        add     si, 1FB0h                   ; 2000h - 80: start of bank 1 row
        mov     cx, CGA_WORDS_PER_ROW       ; load REP count
        rep     movsw                       ; copy 40 word row from bank 1
        sub     si, 2000h                   ; start of next bank 0 row
        dec     dx                          ; next 2 rows
        jnz     ROWS                        ; until done
    }
}

void cga_hi_block_paste(const char* buf, uint32_t p, uint16_t w, uint16_t h) {
    if (!buf || !w || !h) return;
    cga_hi_block_paste_raw(buf, p, w, h);
}

void cga_hi_block_copy(char* buf, uint32_t p, uint16_t w, uint16_t h) {
    if (!buf || !w || !h) return;
    cga_hi_block_copy_raw(buf, p, w, h);
}

void cga_hi_block_paste_copy(char* buf, uint32_t p_old, uint32_t p_new, uint16_t w, uint16_t h) {
    if (!buf || !w || !h) return;
    cga_hi_block_paste_copy_raw(buf, p_old, p_new, w, h);
}

void cga_hi_blit_paste(const char** bmps, uint32_t p, uint16_t w, uint16_t h) {
    if (!bmps || !w || !h) return;
    cga_hi_blit_paste_raw(bmps, p, w, h);
}
