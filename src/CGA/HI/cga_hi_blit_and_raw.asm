; (c) 2026 Jeremy Simon Thornton
; cga_hi_blit_and_raw
; AND a bitmap to CGA mode 6 VRAM at pixel x,y using the pre-rotated
; block for x mod 8, handles the odd/even bank interleave per row
; no clipping, caller ensures bitmap lies within 640 x 200
;
; entry: DX:AX -> char* const* bmps[8]   BX x   CX y
; stack: w, h (routine pops)

RUN_PATCH   equ 0C0DEh      ; placeholder imm16, overwritten at runtime

.8086
.model  large

include cga_hi_defs.inc

extrn   CGA_ROW_OFFSETS:word

.code
    public  cga_hi_blit_and_raw
    cga_hi_blit_and_raw PROC
        push    bp                          ; BP -> stack args
        mov     bp, sp                      ; w [bp+6], h [bp+8]
        cld                                 ; incremental MOVSW
        ; 1. setup ES:DI->VRAM block start byte
        mov     di, CGA_VIDEO_RAM_SEGMENT   ; setup ES as VRAM segment
        mov     es, di
        mov     di, seg CGA_ROW_OFFSETS     ; load the TABLE segment address
        mov     ds, di                      ; transfer segment into DS
        xchg    bx, cx                      ; BX = y CX = x
        shl     bx, 1                       ; BX word pointer
        mov     di, ds:CGA_ROW_OFFSETS[bx]  ; load the VRAM row offset address
        mov     bx, cx                      ; BX = x, kept for x mod 8
        shr     cx, 1                       ; calculate column byte x / 8
        shr     cx, 1                       ; 8086 limited to single step shifts
        shr     cx, 1
        add     di, cx                      ; ES:DI->VRAM start byte
        ; 2. setup DS:SI->preshifted block bmps[x mod 8]
        mov     ds, dx                      ; DS:SI -> bmps table
        mov     si, ax
        and     bx, 7                       ; x mod 8
        shl     bx, 1                       ; dword index
        shl     bx, 1
        lds     si, [si + bx]               ; DS:SI -> pre-rotated block
        ; 3.0 setup bitmap byte width
        mov     dx, [bp + 8]                ; DX row counter = h
        mov     ax, [bp + 6]                ; AX = width
        add     ax, 7                       ; round up to byte
        shr     ax, 1                       ; pixel width -> byte width
        shr     ax, 1                       ; w / 8
        shr     ax, 1                       ; poor old 8086
        ; 3.1 patch stride forward to bank 1
        mov     bx, CGA_BANK1_STRIDE        ; bank 0 row -> bank 1 row below
        sub     bx, ax                      ; bank stride - byte width
        mov     word ptr cs:[OB1 + 2], bx
        mov     word ptr cs:[EB1 + 2], bx
        ; 3.2 patch stride back to bank 0 next row
        mov     bx, CGA_BANK0_NEXT          ; bank 1 row -> next bank 0 row (2000h - 80)
        add     bx, ax                      ; bank stride + byte width
        mov     word ptr cs:[OB0 + 2], bx
        mov     word ptr cs:[EB0 + 2], bx
        mov     bx, ax
        shr     bx, 1                       ; BX word width, CF = odd byte
        jnc     WEVEN                       ; even byte width only need MOVSW
        ; 4.0 odd byte width at least 1 byte and 0 or more words per row
WODD:   test    di, CGA_BANK_BIT
        jnz     OBANK1
        ; 4.1 AND bank 0 rows
OBANK0: lodsb                               ; AL pixel byte
        and     al, es:[di]                 ; AL &= VRAM
        stosb                               ; VRAM = AL, DI++
        mov     cx, bx                      ; load word width counter
        jcxz    OBYTE0                      ; no words
OROW0:  lodsw                               ; AX pixel word
        and     ax, es:[di]                 ; AX &= VRAM
        stosw                               ; VRAM = AX, DI += 2
        loop    OROW0                       ; for whole row
OBYTE0: dec     dx
        jz      DONE
OB1:    add     di, RUN_PATCH               ; patched: bank 1 stride - byte width
        ; 4.2 AND bank 1 rows
OBANK1: lodsb                               ; AL pixel byte
        and     al, es:[di]                 ; AL &= VRAM
        stosb                               ; VRAM = AL, DI++
        mov     cx, bx                      ; load word width counter
        jcxz    OBYTE1                      ; no words
OROW1:  lodsw                               ; AX pixel word
        and     ax, es:[di]                 ; AX &= VRAM
        stosw                               ; VRAM = AX, DI += 2
        loop    OROW1                       ; for whole row
OBYTE1: dec     dx
        jz      DONE
OB0:    sub     di, RUN_PATCH               ; patched: bank 0 next + byte width
        jmp     OBANK0
        ; 5.0 even byte width ergo 1 or more words per row
WEVEN:  test    di, CGA_BANK_BIT
        jnz     EBANK1
        ; 5.1 AND bank 0 row
EBANK0: mov     cx, bx                      ; load word width counter
EROW0:  lodsw                               ; AX pixel word
        and     ax, es:[di]                 ; AX &= VRAM
        stosw                               ; VRAM = AX, DI += 2
        loop    EROW0                       ; for whole row
        dec     dx
        jz      DONE
EB1:    add     di, RUN_PATCH
        ; 5.2 AND bank 1 row
EBANK1: mov     cx, bx
EROW1:  lodsw                               ; AX pixel word
        and     ax, es:[di]                 ; AX &= VRAM
        stosw                               ; VRAM = AX, DI += 2
        loop    EROW1                       ; for whole row
        dec     dx
        jz      DONE
EB0:    sub     di, RUN_PATCH
        jmp     EBANK0

DONE:   pop     bp
        ret     4                           ; pop w and h
    cga_hi_blit_and_raw ENDP

end
