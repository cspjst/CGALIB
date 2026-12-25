; (c) 2026 Jeremy Simon Thornton
; cga_sync_area
; wait so that an update of display lines top .. bottom - 1 isn't caught by the beam
; + race:  top >= cutoff, return at the start of vertical retrace (as cga_sync),
;          the update must finish before the beam reaches line top
; + chase: top < cutoff, also wait for the beam to finish line bottom - 1 (as cga_sync_row),
;          the update must finish before the next retrace
; the cutoff depends on how long the caller's update takes, so the caller sets it:
; race is safe while top >= update lines - 38 (blank lines from vsync to line 0)
; chase is safe while bottom <= 224 - update lines (the vsync line)
;
; reads the CGA status register 3DAh:
; + bit 3 set during vertical retrace
; + bit 0 set whenever the display is blanked, horizontal or vertical - ie it stays set from the end of line 199 to the start of line 0
; NB an interrupt longer than one line (63.5 us) mid-count misses a line, so the chase ends late, the safe direction
; non CGA hardware never sets bit 3 on 3DAh, so this hangs there, as cga_sync
;
; entry: AX top   BX bottom (0..200)   CX cutoff

.8086
.model  large

CGA_STATUS_PORT     equ 3DAh
CGA_STATUS_VRETRACE equ 08h
CGA_STATUS_BLANK    equ 01h

.code
    public  cga_sync_area
    cga_sync_area PROC
        cmp     ax, cx                      ; top - cutoff, unsigned
        mov     cx, bx                      ; CX = lines to count (MOV leaves the flags)
        mov     dx, CGA_STATUS_PORT         ; CGA status register
        jb      CHASE                       ; top above the cutoff
        ; 1. race: wait for the start of vertical retrace and go
RVEND:  in      al, dx
        test    al, CGA_STATUS_VRETRACE
        jnz     RVEND                       ; in retrace, wait for it to end
RVSTART:in      al, dx
        test    al, CGA_STATUS_VRETRACE
        jz      RVSTART                     ; wait for retrace to start
        ret
        ; 2. chase: wait for the start of vertical retrace
CHASE:
CVEND:  in      al, dx
        test    al, CGA_STATUS_VRETRACE
        jnz     CVEND                       ; in retrace, wait for it to end
CVSTART:in      al, dx
        test    al, CGA_STATUS_VRETRACE
        jz      CVSTART                     ; wait for retrace to start
        ; 2.1 wait for display line 0 to start
TOP:    in      al, dx
        test    al, CGA_STATUS_BLANK
        jnz     TOP                         ; blanked until line 0
        jcxz    DONE                        ; bottom 0: the top is enough
        ; 2.2 count the ends of lines
LEND:   in      al, dx
        test    al, CGA_STATUS_BLANK
        jz      LEND                        ; drawing, wait for this line to end
        dec     cx
        jz      DONE                        ; bottom lines drawn
LNEXT:  in      al, dx
        test    al, CGA_STATUS_BLANK
        jnz     LNEXT                       ; blanked, wait for the next line
        jmp     LEND

DONE:   ret
    cga_sync_area ENDP

end
