; (c) 2026 Jeremy Simon Thornton
; cga_hi_block_paste_raw
; paste a row-order raster to CGA mode 6 VRAM at the byte containing x,y
; the low 3 bits of x are ignored, handles the odd/even bank interleave per row
; no clipping, caller ensures the area lies within 640 x 200
;
; entry: DX:AX -> const char* buf   BX x   CX y   stack: w, h (routine pops)

.8086
.model  large

include cga_hi_defs.inc

extrn   CGA_ROW_OFFSETS:word

.code
    public  cga_hi_block_paste_raw
    cga_hi_block_paste_raw PROC
        push    bp                          ; BP used as the bank 1 stride
        mov     bp, sp                      ; BP -> stack args: w [bp+6], h [bp+8]
        cld                                 ; incremental MOVSB & MOVSW
        ; 1. setup ES:DI->VRAM block start byte
        mov     di, CGA_VIDEO_RAM_SEGMENT   ; setup ES as VRAM segment
        mov     es, di
        mov     di, seg CGA_ROW_OFFSETS     ; load the TABLE segment address
        mov     ds, di                      ; transfer segment into DS
        xchg    bx, cx                      ; BX = y CX = x
        shl     bx, 1                       ; BX word pointer
        mov     di, ds:CGA_ROW_OFFSETS[bx]  ; load the VRAM row offset address
        shr     cx, 1                       ; calculate column byte x / 8
        shr     cx, 1                       ; 8086 limited to single step shifts
        shr     cx, 1
        add     di, cx                      ; ES:DI->VRAM start byte
        ; 2. setup DS:SI->raster data
        mov     ds, dx                      ; buf segment
        mov     si, ax                      ; buf offset
        ; 3.0 setup bitmap byte width
        mov     dx, [bp + 8]                ; DX row counter = h
        mov     ax, [bp + 6]                ; AX = width
        add     ax, 7                       ; round up to byte
        shr     ax, 1                       ; pixel width -> byte width
        shr     ax, 1                       ; w / 8
        shr     ax, 1                       ; poor old 8086
        ; 3.1 stride forward to bank 1 with BP
        mov     bp, CGA_BANK1_STRIDE        ; bank 0 row -> bank 1 row below
        sub     bp, ax                      ; bank stride - byte width
        ; 3.2 stride back to bank 0 next row with BX
        mov     bx, CGA_BANK0_NEXT          ; bank 1 row -> next bank 0 row (2000h - 80)
        add     bx, ax                      ; bank stride + byte width
        shr     ax, 1                       ; AX word width, CF = odd byte
        jnc     WEVEN                       ; even byte width only need MOVSW
        ; 4.0 odd byte width at least 1 byte and 0 or more words per row
WODD:   test    di, CGA_BANK_BIT            ; starting bank?
        jnz     OBANK1
        ; 4.1 paste bank 0 row
OBANK0: movsb                               ; paste first byte
        mov     cx, ax                      ; load word width counter
        rep     movsw                       ; paste subsequent words (if any)
        dec     dx                          ; row counter
        jz      DONE
        add     di, bp                      ; stride forward to bank 1
        ; 4.2 paste bank 1 row
OBANK1: movsb                               ; paste first byte
        mov     cx, ax                      ; load word width counter
        rep     movsw                       ; paste subsequent words (if any)
        dec     dx                          ; row counter
        jz      DONE
        sub     di, bx                      ; stride backward to bank 0
        jmp     OBANK0                      ; loop until done
        ; 5.0 even byte width ergo 1 or more words per row
WEVEN:  test    di, CGA_BANK_BIT            ; starting bank?
        jnz     EBANK1
        ; 5.1 paste bank 0 row
EBANK0: mov     cx, ax                      ; load word width
        rep     movsw                       ; paste at least 1 word
        dec     dx                          ; row counter
        jz      DONE
        add     di, bp                      ; stride forward to bank 1
        ; 5.2 paste bank 1 row
EBANK1: mov     cx, ax                      ; load word width
        rep     movsw                       ; paste at least 1 word
        dec     dx                          ; row counter
        jz      DONE
        sub     di, bx                      ; stride backward to bank 0
        jmp     EBANK0                      ; loop until done

DONE:   pop     bp
        ret     4                           ; pop w and h
    cga_hi_block_paste_raw ENDP

end
