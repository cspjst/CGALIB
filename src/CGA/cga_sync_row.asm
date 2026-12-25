; (c) 2026 Jeremy Simon Thornton
; cga_sync_row
; 1. wait for the start of CGA vertical retrace
; 2. then for the beam to finish drawing the first row display lines
; thus, the caller can update any area above that line without the beam catching it
; aka "chase the beam"
; returns as display line row - 1 ends; row 0 returns as line 0 starts,
; row 200 as the last line ends, at the start of vertical blanking
;
; reads the CGA status register 3DAh:
; + bit 3 set during vertical retrace
; + bit 0 set whenever the display is blanked, horizontal or vertical - ie it stays set from the end of line 199 to the start of line 0
; NB an interrupt longer than one line (63.5 us) mid-count misses a line, so the wait ends late, the safe direction
; non CGA hardware never sets bit 3 on 3DAh, so this hangs there, as cga_sync
;
; entry: AX row (0..200)

.8086
.model  large

CGA_STATUS_PORT     equ 3DAh
CGA_STATUS_VRETRACE equ 08h
CGA_STATUS_BLANK    equ 01h

.code
    public  cga_sync_row
    cga_sync_row PROC
        mov     cx, ax                      ; CX = lines to count
        mov     dx, CGA_STATUS_PORT         ; CGA status register
        ; 1. wait for the start of vertical retrace (as cga_sync)
VEND:   in      al, dx
        test    al, CGA_STATUS_VRETRACE
        jnz     VEND                        ; in retrace, wait for it to end
VSTART: in      al, dx
        test    al, CGA_STATUS_VRETRACE
        jz      VSTART                      ; wait for retrace to start
        ; 2. wait for display line 0 to start
TOP:    in      al, dx
        test    al, CGA_STATUS_BLANK
        jnz     TOP                         ; blanked until line 0
        jcxz    DONE                        ; row 0: the top is enough
        ; 3. count the ends of lines
LEND:   in      al, dx
        test    al, CGA_STATUS_BLANK
        jz      LEND                        ; drawing, wait for this line to end
        dec     cx
        jz      DONE                        ; row lines drawn
LNEXT:  in      al, dx
        test    al, CGA_STATUS_BLANK
        jnz     LNEXT                       ; blanked, wait for the next line
        jmp     LEND

DONE:   ret
    cga_sync_row ENDP

end
