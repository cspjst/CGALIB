; cga_hi_blit_paste
; paste a bitmap to CGA mode 6 VRAM at pixel x,y using the pre-rotated
; block for x mod 8, handles the odd/even bank interleave per row
; no clipping, caller ensures bitmap lies within 640 x 200
;
; NOTE: this routine is about testing self-modifying code: the bank strides are
; patched into the loop's add/sub imm16s at runtime (placeholder RUN_PATCH),
; where cga_hi_block_paste_raw keeps the same strides in BP and BX
;
; entry: DX:AX -> char* const* bmps[8]   BX x   CX y   stack: w, h (routine pops)

RUN_PATCH   equ 0C0DEh      ; placeholder imm16, overwritten at runtime

.8086
.model  large

include cga_hi_defs.inc

extrn   CGA_ROW_OFFSETS:word

.code
    public  cga_hi_blit_paste_raw
    cga_hi_blit_paste_raw PROC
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
        shr     ax, 1                       ; AX word width, CF = odd byte
        jnc     WEVEN                       ; even byte width only need MOVSW
        ; 7.1 odd byte width
WODD:   test    di, CGA_BANK_BIT
        jnz     OBANK1
OBANK0: mov     cx, ax
        movsb
        rep     movsw
        dec     dx
        jz      DONE
OB1:    add     di, RUN_PATCH           ; patched: bank 1 stride - byte width
OBANK1: mov     cx, ax
        movsb
        rep     movsw
        dec     dx
        jz      DONE
OB0:    sub     di, RUN_PATCH           ; patched: bank 0 next + byte width
        jmp     OBANK0
        ; 7.2 even byte width
WEVEN:  test    di, CGA_BANK_BIT
        jnz     EBANK1
EBANK0: mov     cx, ax
        rep     movsw
        dec     dx
        jz      DONE
EB1:    add     di, RUN_PATCH
EBANK1: mov     cx, ax
        rep     movsw
        dec     dx
        jz      DONE
EB0:    sub     di, RUN_PATCH
        jmp     EBANK0

DONE:   pop     bp
        ret     4                           ; pop w and h
    cga_hi_blit_paste_raw ENDP

end
