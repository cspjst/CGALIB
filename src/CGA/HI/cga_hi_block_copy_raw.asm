; (c) 2026 Jeremy Simon Thornton
; cga_hi_block_copy_raw
; copy the byte-aligned area at x,y from CGA mode 6 VRAM into a row-order raster
; the low 3 bits of x are ignored, handles the odd/even bank interleave per row
; no clipping, caller ensures the area lies within 640 x 200
; the mirror of cga_hi_block_paste: the strides step SI through VRAM instead of DI
;
; entry: DX:AX -> char* buf   BX x   CX y   stack: w, h (routine pops)

.8086
.model  large

include cga_hi_defs.inc

extrn   CGA_ROW_OFFSETS:word

.code
    public  cga_hi_block_copy_raw
    cga_hi_block_copy_raw PROC
        push    bp                          ; BP used as the bank 1 stride
        mov     bp, sp                      ; BP -> stack args: w [bp+6], h [bp+8]
        cld                                 ; incremental MOVSW
        ; 1. setup DS:SI->VRAM block start byte
        mov     si, seg CGA_ROW_OFFSETS     ; load the TABLE segment address
        mov     ds, si                      ; transfer segment into DS
        xchg    bx, cx                      ; BX = y CX = x
        shl     bx, 1                       ; BX word pointer
        mov     si, ds:CGA_ROW_OFFSETS[bx]  ; load the VRAM row offset address
        shr     cx, 1                       ; calculate column byte x / 8
        shr     cx, 1                       ; 8086 limited to single step shifts
        shr     cx, 1
        add     si, cx                      ; SI = VRAM start byte
        mov     cx, CGA_VIDEO_RAM_SEGMENT   ; table done, DS = VRAM segment
        mov     ds, cx                      ; DS:SI->VRAM start byte
        ; 2. setup ES:DI->raster buffer
        mov     es, dx                      ; buf segment
        mov     di, ax                      ; buf offset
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
WODD:   test    si, CGA_BANK_BIT            ; starting bank?
        jnz     OBANK1
        ; 4.1 copy bank 0 row
OBANK0: mov     cx, ax                      ; load word width
        movsb                               ; copy first byte
        rep     movsw                       ; copy subsequent words (if any)
        dec     dx                          ; row counter
        jz      DONE
        add     si, bp                      ; stride forward to bank 1
        ; 4.2 copy bank 1 row
OBANK1: mov     cx, ax                      ; load word width
        movsb                               ; copy first byte
        rep     movsw                       ; copy subsequent words (if any)
        dec     dx                          ; row counter
        jz      DONE
        sub     si, bx                      ; stride backward to bank 0
        jmp     OBANK0                      ; loop until done
        ; 5.0 even byte width ergo 1 or more words per row
WEVEN:  test    si, CGA_BANK_BIT            ; starting bank?
        jnz     EBANK1
        ; 5.1 copy bank 0 row
EBANK0: mov     cx, ax                      ; load word width
        rep     movsw                       ; copy at least 1 word
        dec     dx                          ; row counter
        jz      DONE
        add     si, bp                      ; stride forward to bank 1
        ; 5.2 copy bank 1 row
EBANK1: mov     cx, ax                      ; load word width
        rep     movsw                       ; copy at least 1 word
        dec     dx                          ; row counter
        jz      DONE
        sub     si, bx                      ; stride backward to bank 0
        jmp     EBANK0                      ; loop until done

DONE:   pop     bp
        ret     4                           ; pop w and h
    cga_hi_block_copy_raw ENDP

end
