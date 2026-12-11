; cga_hi_blit_paste_raw
; paste a bitmap to CGA mode 6 VRAM at pixel x,y using the pre-rotated
; block for x mod 8, handles the odd/even bank interleave per row
;
; UNCHECKED: caller guarantees bmps != NULL, w > 0, h > 0 and that the
; bitmap lies within 640 x 200 (no clipping). Use cga_hi_blit_paste for
; the checked entry.
;
; entry:  DX:AX -> char* const* bmps[8]   BX x   CX y   DI w   SI h
; exit:   AX BX CX DX SI DI ES trashed, DS BP preserved
; conv:   #pragma aux "*" register call, far (large model)

        .8086
        .model  large
        include cga_hi_defs.inc

        extrn   CGA_ROW_OFFSETS:word       ; far data, 200 row offsets

        .code
        public  cga_hi_blit_paste_raw
cga_hi_blit_paste_raw PROC
        push    ds                      ; DS = DGROUP for the caller
        push    bp                      ; BP used as bank 0 stride
        cld                             ; movs go forwards
        push    si                      ; park h, popped into BX at step 6
        mov     bp, di                  ; park w in BP until step 6
; 1. ES = VRAM segment
        mov     di, CGA_VIDEO_RAM_SEGMENT
        mov     es, di
; 2. DS:SI -> bmps[x mod 8]
        mov     ds, dx
        mov     si, ax
        mov     di, bx                  ; DI copy x
        and     bx, 7                   ; x mod 8
        shl     bx, 1                   ; dword index
        shl     bx, 1
; 3. DX:AX -> pre-rotated block
        mov     ax, [si + bx]           ; offset
        mov     dx, [si + bx + 2]       ; segment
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
; 6. byte width and row counter
        mov     cx, bp                  ; CX w
        add     cx, 7                   ; round up to row stride
        shr     cx, 1                   ; byte width w / 8
        shr     cx, 1
        shr     cx, 1
        pop     bx                      ; BX h row counter
; 7. bank strides
        mov     dx, CGA_BANK1_STRIDE
        sub     dx, cx                  ; DX = bank 1 stride - byte width
        mov     bp, CGA_BANK0_NEXT
        add     bp, cx                  ; BP = bank 0 next + byte width
        shr     cx, 1                   ; word width, CF = odd byte
        mov     ax, cx                  ; AX word width reload
        jnc     WEVEN
; 8.1 odd byte width
WODD:   test    di, CGA_BANK_BIT        ; starting bank
        jnz     OBANK1
OBANK0: mov     cx, ax
        movsb                           ; odd byte first
        rep     movsw                   ; remaining words (if any)
        dec     bx
        jz      DONE
        add     di, dx                  ; down to bank 1 row
OBANK1: mov     cx, ax
        movsb
        rep     movsw
        dec     bx
        jz      DONE
        sub     di, bp                  ; back to next bank 0 row
        jmp     OBANK0
; 8.2 even byte width
WEVEN:  test    di, CGA_BANK_BIT
        jnz     EBANK1
EBANK0: mov     cx, ax
        rep     movsw
        dec     bx
        jz      DONE
        add     di, dx
EBANK1: mov     cx, ax
        rep     movsw
        dec     bx
        jz      DONE
        sub     di, bp
        jmp     EBANK0

DONE:   pop     bp
        pop     ds
        ret                             ; retf, large model
cga_hi_blit_paste_raw ENDP
        end
