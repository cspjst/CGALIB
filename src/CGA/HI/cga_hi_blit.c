#include "cga_hi_blit.h"

#include "../cga_constants.h"
#include "../cga_row_offsets.h" // IWYU pragma: keep

#include <stdint.h>

void cga_hi_blit_paste(char* const* bmps, uint32_t p, uint16_t w, uint16_t h) {
    if(!bmps || !w || !h) return;
    __asm {
        push    ds
        cld                                     ; movs go forwards
        // 1. setup ES as the VRAM segment
        mov     di, CGA_VIDEO_RAM_SEGMENT       ; load the VRAM segment address
        mov     es, di                          ; transfer segment into ES
        // 2. setup DS:SI -> bitmap char** array
        mov     cx, word ptr p                  ; CX x
        mov     bx, word ptr p + 2              ; BX y
        lds     si, bmps                        ; DS:SI -> bmp.data
        mov     di, cx                          ; DI copy x
        and     cx, 7                           ; CX index as x mod 8
        shl     cx, 1                           ; CX 32 bit ptr
        shl     cx, 1                           ; 8086 single shifts only
        add     si, cx                          ; DS:SI -> bmp.data[x mod 8]
        // 3. setup DX:AX -> correct block of bitmap raster data
        mov     ax, [si]                        ; offset bmp.data[x mod 8]
        mov     dx, [si + 2]                    ; segment, DX:AX -> block
        // 4. setup DI as the VRAM offset first byte first row of bitmap
        shl     bx, 1                           ; turn y into a word table index
        mov     cx, seg CGA_ROW_OFFSETS         ; load the TABLE segment address
        mov     ds, cx                          ; transfer segment into DS
        mov     bx, CGA_ROW_OFFSETS[bx]         ; load the VRAM row offset address
        shr     di, 1                           ; calculate column byte x / 8
        shr     di, 1                           ; 8086 limited to single step shifts
        shr     di, 1
        add     di, bx                          ; DI = column byte + VRAM y offset
        // 5. setup DS:SI -> correct block of bitmap raster data
        mov     ds, dx
        mov     si, ax                          ; DS:SI->bmp ES:DI-> VRAM
        // 6. prepare byte column and row counters
        mov     cx, w                           ; CX bitmap pixel width
        add     cx, 7                           ; round up, matches bitmap row stride
        shr     cx, 1                           ; calculate bitmap byte width w / 8
        shr     cx, 1                           ; 8086 limited to single step shifts
        shr     cx, 1
        mov     bx, h                           ; BX bitmap pixel height
        // 7.0 prepare bank offset strides
        // 7.1 DX bank 1 stride - byte-width
        mov     dx, 2000h                       ; bank 1 stride
        sub     dx, cx                          ; DX = bank 1 stride - byte-width
        // 7.2 BP bank 0 stride - byte-width
        push    bp                              ; preserve BP for watcall cleanup
        mov     bp, 1FB0h                       ; bank 0 next line
        add     bp, cx                          ; BP = bank 0 stride - byte-width
        // 7.3 select odd/even byte width loops
        shr     cx, 1                           ; convert to word-width counter
        mov     ax, cx                          ; AX word-width
        jnc     WEVEN
        // 8.1 run odd byte width column row loops
WODD:   test    di, CGA_BANK_BIT                ; select starting bank
        jnz     OBANK1                          ; bit set
OBANK0: mov     cx, ax                          ; CX restore word-width
        movsb                                   ; 1st byte of row to VRAM bank 0
        rep     movsw                           ; subsequent words to VRAM (if any)
        dec     bx                              ; countdown row counter
        jz      END
        add     di, dx                          ; bank 1 next line
OBANK1: mov     cx, ax                          ; CX word-width
        movsb                                   ; 1st byte of row to VRAM bank 1
        rep     movsw                           ; subsequent words to VRAM (if any)
        dec     bx                              ; countdown row counter
        jz      END
        sub     di, bp                          ; bank 0 next line
        jmp     OBANK0                          ; loop rows remaining
        // 8.2 run even byte width column row loops
WEVEN:  test    di, CGA_BANK_BIT                ; select starting bank
        jnz     EBANK1                          ; bit set
EBANK0: mov     cx, ax                          ; CX restore word-width
        rep     movsw                           ; row words to VRAM bank 0
        dec     bx                              ; countdown row counter
        jz      END
        add     di, dx                          ; bank 1 next line
EBANK1: mov     cx, ax                          ; CX word-width
        rep     movsw                           ; row words to VRAM bank 1
        dec     bx                              ; countdown row counter
        jz      END
        sub     di, bp                          ; bank 0 next line
        jmp     EBANK0                          ; loop rows remaining

END:    pop     bp                              ; restore BP for watcall cleanup
        pop     ds
    }
}
