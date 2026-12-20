; (c) 2026 Jeremy Simon Thornton
; cga_hi_block_paste_copy_raw
; move a save-under in one call: paste buf to the byte-aligned area at the old x,y,
; then copy the byte-aligned area at the new x,y from VRAM into buf
; the paste finishes before the copy starts, so the two areas may overlap
; the low 3 bits of x are ignored, handles the odd/even bank interleave per row
; no clipping, caller ensures both areas lie within 640 x 200
;
; entry: DX:AX -> char* buf   BX old x   CX old y
; stack: new p (x low word, y high word), w, h (routine pops)
;
; registers in the row loops, as cga_hi_block_paste_raw and cga_hi_block_copy_raw:
;   paste: DS:SI -> buf    ES:DI -> VRAM
;   copy:  DS:SI -> VRAM   ES:DI -> buf
;   AX word width   BP bank 1 stride   BX bank 0 stride   CX rep count   DX row counter
; the stack holds, top first: h for the paste, h for the copy, buf offset, buf segment, new VRAM offset

.8086
.model  large

include cga_hi_defs.inc

extrn   CGA_ROW_OFFSETS:word

.code
    public  cga_hi_block_paste_copy_raw
    cga_hi_block_paste_copy_raw PROC
        push    bp                          ; BP used as the bank 1 stride
        mov     bp, sp                      ; new x [bp+6], new y [bp+8], w [bp+10], h [bp+12]
        cld                                 ; incremental MOVSB & MOVSW
        ; 1. old and new VRAM start bytes
        mov     di, seg CGA_ROW_OFFSETS     ; load the TABLE segment address
        mov     ds, di                      ; transfer segment into DS
        xchg    bx, cx                      ; BX = old y CX = old x
        shl     bx, 1                       ; BX word pointer
        mov     di, ds:CGA_ROW_OFFSETS[bx]  ; load the VRAM row offset address
        shr     cx, 1                       ; calculate column byte x / 8
        shr     cx, 1                       ; 8086 limited to single step shifts
        shr     cx, 1
        add     di, cx                      ; DI = old VRAM start byte (paste)
        mov     bx, [bp + 8]                ; BX = new y
        shl     bx, 1                       ; BX word pointer
        mov     si, ds:CGA_ROW_OFFSETS[bx]  ; load the VRAM row offset address
        mov     cx, [bp + 6]                ; CX = new x
        shr     cx, 1                       ; calculate column byte x / 8
        shr     cx, 1
        shr     cx, 1
        add     si, cx                      ; SI = new VRAM start byte (copy)
        ; 2. keep what the copy needs, then setup the paste
        mov     cx, [bp + 12]               ; CX = h
        push    si                          ; new VRAM offset
        push    dx                          ; buf segment
        push    ax                          ; buf offset
        push    cx                          ; h for the copy
        push    cx                          ; h for the paste
        mov     ds, dx                      ; DS:SI -> buf
        mov     si, ax
        mov     ax, CGA_VIDEO_RAM_SEGMENT   ; ES:DI -> old VRAM start byte
        mov     es, ax
        ; 3.0 setup bitmap byte width
        mov     cx, [bp + 10]               ; CX = width
        add     cx, 7                       ; round up to byte
        shr     cx, 1                       ; pixel width -> byte width
        shr     cx, 1                       ; w / 8
        shr     cx, 1                       ; poor old 8086
        ; 3.1 stride forward to bank 1 with BP (args done with)
        mov     bp, CGA_BANK1_STRIDE        ; bank 0 row -> bank 1 row below
        sub     bp, cx                      ; bank stride - byte width
        ; 3.2 stride back to bank 0 next row with BX
        mov     bx, CGA_BANK0_NEXT          ; bank 1 row -> next bank 0 row (2000h - 80)
        add     bx, cx                      ; bank stride + byte width
        ; 3.3 counters
        pop     dx                          ; DX row counter = h
        mov     ax, cx                      ; AX = byte width
        shr     ax, 1                       ; AX word width, CF = odd byte
        jnc     PEVEN                       ; even byte width only need MOVSW
        ; 4.0 paste, odd byte width at least 1 byte and 0 or more words per row
PODD:   test    di, CGA_BANK_BIT            ; starting bank?
        jnz     POBANK1
        ; 4.1 paste bank 0 row
POBANK0:movsb                               ; paste first byte
        mov     cx, ax                      ; load word width counter
        rep     movsw                       ; paste subsequent words (if any)
        dec     dx                          ; row counter
        jz      CODD
        add     di, bp                      ; stride forward to bank 1
        ; 4.2 paste bank 1 row
POBANK1:movsb                               ; paste first byte
        mov     cx, ax                      ; load word width counter
        rep     movsw                       ; paste subsequent words (if any)
        dec     dx                          ; row counter
        jz      CODD
        sub     di, bx                      ; stride backward to bank 0
        jmp     POBANK0                     ; loop until done
        ; 5.0 paste, even byte width ergo 1 or more words per row
PEVEN:  test    di, CGA_BANK_BIT            ; starting bank?
        jnz     PEBANK1
        ; 5.1 paste bank 0 row
PEBANK0:mov     cx, ax                      ; load word width
        rep     movsw                       ; paste at least 1 word
        dec     dx                          ; row counter
        jz      CEVEN
        add     di, bp                      ; stride forward to bank 1
        ; 5.2 paste bank 1 row
PEBANK1:mov     cx, ax                      ; load word width
        rep     movsw                       ; paste at least 1 word
        dec     dx                          ; row counter
        jz      CEVEN
        sub     di, bx                      ; stride backward to bank 0
        jmp     PEBANK0                     ; loop until done
        ; 6.0 copy, odd byte width
CODD:   pop     dx                          ; DX row counter = h
        pop     di                          ; ES:DI -> buf
        pop     es
        pop     si                          ; DS:SI -> new VRAM start byte
        mov     cx, CGA_VIDEO_RAM_SEGMENT
        mov     ds, cx
        test    si, CGA_BANK_BIT            ; starting bank?
        jnz     COBANK1
        ; 6.1 copy bank 0 row
COBANK0:mov     cx, ax                      ; load word width
        movsb                               ; copy first byte
        rep     movsw                       ; copy subsequent words (if any)
        dec     dx                          ; row counter
        jz      DONE
        add     si, bp                      ; stride forward to bank 1
        ; 6.2 copy bank 1 row
COBANK1:mov     cx, ax                      ; load word width
        movsb                               ; copy first byte
        rep     movsw                       ; copy subsequent words (if any)
        dec     dx                          ; row counter
        jz      DONE
        sub     si, bx                      ; stride backward to bank 0
        jmp     COBANK0                     ; loop until done
        ; 7.0 copy, even byte width
CEVEN:  pop     dx                          ; DX row counter = h
        pop     di                          ; ES:DI -> buf
        pop     es
        pop     si                          ; DS:SI -> new VRAM start byte
        mov     cx, CGA_VIDEO_RAM_SEGMENT
        mov     ds, cx
        test    si, CGA_BANK_BIT            ; starting bank?
        jnz     CEBANK1
        ; 7.1 copy bank 0 row
CEBANK0:mov     cx, ax                      ; load word width
        rep     movsw                       ; copy at least 1 word
        dec     dx                          ; row counter
        jz      DONE
        add     si, bp                      ; stride forward to bank 1
        ; 7.2 copy bank 1 row
CEBANK1:mov     cx, ax                      ; load word width
        rep     movsw                       ; copy at least 1 word
        dec     dx                          ; row counter
        jz      DONE
        sub     si, bx                      ; stride backward to bank 0
        jmp     CEBANK0                     ; loop until done

DONE:   pop     bp
        ret     8                           ; pop new p, w and h
    cga_hi_block_paste_copy_raw ENDP

end
