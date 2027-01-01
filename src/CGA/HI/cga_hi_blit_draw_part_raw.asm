; (c) 2027 Jeremy Simon Thornton
; cga_hi_blit_draw_part_raw
; draw part of a masked bitmap, a piece that is on screen, to CGA mode 6 VRAM at pixel x,y in one pass:
; VRAM = (VRAM AND mask) OR image, using the pre-rotated blocks for x mod 8
; handles the odd/even bank interleave per row
; as cga_hi_blit_draw_raw, but starts skip bytes into the blocks, and steps over gap bytes after each row
; no clipping, caller ensures the piece lies within 640 x 200 (a bounder works the piece out)
; NB caller ensures masks[x mod 8] and bmps[x mod 8] share a segment
; (true for slices of one strip, which share each preshift block)
;
; entry: DX:AX -> char* const* bmps[8]   BX x   CX y
; stack: masks (far), skip, gap, w, h (routine pops); w is the visible width
;
; registers in the row loops:
;   DS:SI -> mask byte    DS:[SI+BX] -> image byte    ES:DI -> VRAM
;   BP word width    CX word counter    DX row counter

RUN_PATCH   equ 0C0DEh      ; placeholder imm16, overwritten at runtime

.8086
.model  large

include cga_hi_defs.inc

extrn   CGA_ROW_OFFSETS:word

.code
    public  cga_hi_blit_draw_part_raw
    cga_hi_blit_draw_part_raw PROC
        push    bp                          ; BP -> stack args
        mov     bp, sp                      ; masks [bp+6], skip [bp+10], gap [bp+12], w [bp+14], h [bp+16]
        cld                                 ; incremental LODSW STOSW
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
        ; 2. setup DS:SI->mask block masks[x mod 8], BX = image - mask
        and     bx, 7                       ; x mod 8
        shl     bx, 1                       ; dword index
        shl     bx, 1
        mov     ds, dx                      ; DS:SI -> bmps table
        mov     si, ax
        mov     ax, [si + bx]               ; AX = image block offset (segment = mask's)
        lds     si, [bp + 6]                ; DS:SI -> masks table
        lds     si, [si + bx]               ; DS:SI -> mask block
        sub     ax, si                      ; image - mask
        mov     bx, ax                      ; DS:[SI+BX] -> image block
        add     si, [bp + 10]               ; first visible byte, mask and image alike
        ; 2.1 patch the step over the hidden bytes of each row
        mov     ax, [bp + 12]               ; AX = gap
        mov     word ptr cs:[OG0 + 2], ax
        mov     word ptr cs:[OG1 + 2], ax
        mov     word ptr cs:[EG0 + 2], ax
        mov     word ptr cs:[EG1 + 2], ax
        ; 3.0 setup bitmap byte width
        mov     ax, [bp + 14]               ; AX = visible width
        add     ax, 7                       ; round up to byte
        shr     ax, 1                       ; pixel width -> byte width
        shr     ax, 1                       ; w / 8
        shr     ax, 1                       ; poor old 8086
        mov     cx, ax                      ; CX = byte width
        ; 3.1 patch stride forward to bank 1
        mov     dx, CGA_BANK1_STRIDE        ; bank 0 row -> bank 1 row below
        sub     dx, ax                      ; bank stride - byte width
        mov     word ptr cs:[OB1 + 2], dx
        mov     word ptr cs:[EB1 + 2], dx
        ; 3.2 patch stride back to bank 0 next row
        mov     dx, CGA_BANK0_NEXT          ; bank 1 row -> next bank 0 row (2000h - 80)
        add     dx, ax                      ; bank stride + byte width
        mov     word ptr cs:[OB0 + 2], dx
        mov     word ptr cs:[EB0 + 2], dx
        ; 3.3 counters
        mov     dx, [bp + 16]               ; DX row counter = h
        mov     bp, cx                      ; BP = byte width (args done with)
        shr     bp, 1                       ; BP word width, CF = odd byte
        jnc     WEVEN                       ; even byte width only needs words
        ; 4.0 odd byte width at least 1 byte and 0 or more words per row
WODD:   test    di, CGA_BANK_BIT
        jnz     OBANK1
        ; 4.1 draw bank 0 rows
OBANK0: lodsb                               ; AL mask byte, SI++
        and     al, es:[di]                 ; AL &= VRAM
        or      al, [si + bx - 1]           ; AL |= image byte
        stosb                               ; VRAM = AL, DI++
        mov     cx, bp                      ; load word width counter
        jcxz    OBYTE0                      ; no words
OROW0:  lodsw                               ; AX mask word, SI += 2
        and     ax, es:[di]                 ; AX &= VRAM
        or      ax, [si + bx - 2]           ; AX |= image word
        stosw                               ; VRAM = AX, DI += 2
        loop    OROW0                       ; for whole row
OBYTE0:
OG0:    add     si, RUN_PATCH               ; patched: gap, the hidden bytes of the row
        dec     dx
        jz      DONE
OB1:    add     di, RUN_PATCH               ; patched: bank 1 stride - byte width
        ; 4.2 draw bank 1 rows
OBANK1: lodsb                               ; AL mask byte, SI++
        and     al, es:[di]                 ; AL &= VRAM
        or      al, [si + bx - 1]           ; AL |= image byte
        stosb                               ; VRAM = AL, DI++
        mov     cx, bp                      ; load word width counter
        jcxz    OBYTE1                      ; no words
OROW1:  lodsw                               ; AX mask word, SI += 2
        and     ax, es:[di]                 ; AX &= VRAM
        or      ax, [si + bx - 2]           ; AX |= image word
        stosw                               ; VRAM = AX, DI += 2
        loop    OROW1                       ; for whole row
OBYTE1:
OG1:    add     si, RUN_PATCH               ; patched: gap, the hidden bytes of the row
        dec     dx
        jz      DONE
OB0:    sub     di, RUN_PATCH               ; patched: bank 0 next + byte width
        jmp     OBANK0
        ; 5.0 even byte width ergo 1 or more words per row
WEVEN:  dec     bx                          ; setup BX for image
        dec     bx
        test    di, CGA_BANK_BIT
        jnz     EBANK1
        ; 5.1 draw bank 0 row
EBANK0: mov     cx, bp                      ; load word width counter
EROW0:  lodsw                               ; AX mask word, SI += 2
        and     ax, es:[di]                 ; AX &= VRAM
        or      ax, [si + bx]               ; AX |= image word
        stosw                               ; VRAM = AX, DI += 2
        loop    EROW0                       ; for whole row
EG0:    add     si, RUN_PATCH               ; patched: gap, the hidden bytes of the row
        dec     dx
        jz      DONE
EB1:    add     di, RUN_PATCH               ; patched: bank 1 stride - byte width
        ; 5.2 draw bank 1 row
EBANK1: mov     cx, bp                      ; load word width counter
EROW1:  lodsw                               ; AX mask word, SI += 2
        and     ax, es:[di]                 ; AX &= VRAM
        or      ax, [si + bx]               ; AX |= image word
        stosw                               ; VRAM = AX, DI += 2
        loop    EROW1                       ; for whole row
EG1:    add     si, RUN_PATCH               ; patched: gap, the hidden bytes of the row
        dec     dx
        jz      DONE
EB0:    sub     di, RUN_PATCH               ; patched: bank 0 next + byte width
        jmp     EBANK0

DONE:   pop     bp
        ret     12                          ; pop masks (far), skip, gap, w and h
    cga_hi_blit_draw_part_raw ENDP

end
