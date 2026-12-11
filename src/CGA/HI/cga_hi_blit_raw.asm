; cga_hi_blit_paste
; paste a bitmap to CGA mode 6 VRAM at pixel x,y using the pre-rotated
; block for x mod 8, handles the odd/even bank interleave per row
; no clipping, caller ensures bitmap lies within 640 x 200
;
; entry: DX:AX -> char* const* bmps[8]   BX x   CX y   DI w   SI h

RUN_PATCH   equ 0C0DEh      ; placeholder imm16, overwritten at runtime

.8086
.model  large

include cga_hi_defs.inc

extrn   CGA_ROW_OFFSETS:word

.code
    public  cga_hi_blit_paste_raw
    cga_hi_blit_paste_raw PROC
        push    ds
        cld
        ; 0. byte width, then patch strides into the loops
        add     di, 7                   ; round up to row stride
        shr     di, 1                   ; DI byte width w / 8
        shr     di, 1
        shr     di, 1
        push    si                      ; park h
        mov     si, CGA_BANK1_STRIDE
        sub     si, di                  ; bank 1 stride - byte width
        mov     word ptr cs:[OB1 + 2], si
        mov     word ptr cs:[EB1 + 2], si
        mov     si, CGA_BANK0_NEXT
        add     si, di                  ; bank 0 next + byte width
        mov     word ptr cs:[OB0 + 2], si
        mov     word ptr cs:[EB0 + 2], si
        push    di                      ; park byte width (DI needed for x)
        ; 1. ES = VRAM segment
        mov     si, CGA_VIDEO_RAM_SEGMENT
        mov     es, si
        ; 2. DS:SI -> bmps[x mod 8]
        mov     ds, dx
        mov     si, ax
        mov     di, bx                  ; DI copy x
        and     bx, 7                   ; x mod 8
        shl     bx, 1                   ; dword index
        shl     bx, 1
        ; 3. DX:AX -> pre-rotated block
        mov     ax, [si + bx]
        mov     dx, [si + bx + 2]
        ; 4. DI = VRAM offset of first byte, first row
        shl     cx, 1                   ; y word table index
        mov     bx, cx
        mov     cx, seg CGA_ROW_OFFSETS
        mov     ds, cx
        mov     bx, ds:CGA_ROW_OFFSETS[bx]
        shr     di, 1                   ; column byte x / 8
        shr     di, 1
        shr     di, 1
        add     di, bx
        ; 5. DS:SI -> block, ES:DI -> VRAM
        mov     ds, dx
        mov     si, ax
        ; 6. counters
        pop     ax                      ; AX byte width
        pop     dx                      ; DX h row counter
        shr     ax, 1                   ; AX word width, CF = odd byte
        jnc     WEVEN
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

        DONE:   pop     ds
        ret
    cga_hi_blit_paste_raw ENDP

end
