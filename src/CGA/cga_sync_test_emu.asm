; cga_sync_test_emu
; does this machine's vertical retrace bit pulse more than once per refresh?
; a real CGA (and 86Box) raises 3DAh bit 3 once per refresh, 60 times a second
; DOSBox-X in mode 6 raises it twice, 120 times a second, the extra pulse arriving mid-screen,
; so code that waits for the retrace and races the beam starts half a screen out and tears
;
; how it works: count the pulses over a known time and see which rate they fit
; + the clock is the BIOS tick count at 0040:006C, 18.2 per second, 54.9 ms each,
;   so the answer doesn't depend on CPU speed or emulator cycles
; + 4 ticks = 219.7 ms, in which the bit rises:
;       13 or 14 times  at 60 Hz    real CGA, 86Box
;       15 or 16 times  at 70 Hz    VGA running mode 6
;       26 or 27 times  at 120 Hz   DOSBox-X mode 6
;   20 splits them with room on both sides
; + the wait is for the tick count to change, not to reach a value, so midnight (count back to 0) is harmless
; + the ticks end the loop, not the retrace, so unlike cga_sync it doesn't hang on non CGA hardware:
;   the bit never changes there, the count stays 0 and the answer is 0
; NB the tick is IRQ 0, so interrupts must be on, or the count never moves and this hangs
;
; exit:  AL 1 = more than one pulse per refresh, 0 = one (or none)
; uses:  AH last state of bit 3   BX last tick seen   CL pulses   CH ticks to go   ES BIOS data area

.8086
.model  large

CGA_STATUS_PORT     equ 3DAh
CGA_STATUS_VRETRACE equ 08h
BDA_SEGMENT         equ 40h                 ; BIOS data area
BDA_TICKS           equ 6Ch                 ; low word of the tick count
TEST_TICKS          equ 4                   ; how long to count for
TEST_PULSES         equ 20                  ; this many or more is a double pulse

.code
    public  cga_sync_test_emu
    cga_sync_test_emu PROC
        mov     ax, BDA_SEGMENT
        mov     es, ax
        mov     dx, CGA_STATUS_PORT         ; CGA status register
        mov     cx, TEST_TICKS * 256        ; CH = ticks to go, CL = 0 pulses
        ; 1. wait for a tick to start, so that all the ticks counted are whole ones
        mov     bx, es:[BDA_TICKS]
ALIGN0: cmp     bx, es:[BDA_TICKS]
        je      ALIGN0                      ; same tick
        mov     bx, es:[BDA_TICKS]          ; BX = the tick just started
        ; 1.1 note the state of the bit now, so a pulse already under way isn't counted
        in      al, dx
        and     al, CGA_STATUS_VRETRACE
        mov     ah, al                      ; AH = last state
        ; 2. has the bit changed?
POLL:   in      al, dx
        and     al, CGA_STATUS_VRETRACE     ; AL = 8 in retrace, 0 not
        cmp     al, ah
        je      TICK                        ; no change
        mov     ah, al                      ; remember the new state
        ; 2.1 count it if it rose (0 to 8), a fall (8 to 0) is the end of a pulse already counted
        test    al, al
        jz      TICK
        inc     cl                          ; one more pulse
        ; 3. has the tick changed?
TICK:   cmp     bx, es:[BDA_TICKS]
        je      POLL                        ; same tick, keep polling
        mov     bx, es:[BDA_TICKS]
        dec     ch
        jnz     POLL                        ; ticks to go
        ; 4. which rate do the pulses fit?
        xor     ax, ax                      ; AL = 0, one pulse per refresh
        cmp     cl, TEST_PULSES
        jb      DONE
        inc     ax                          ; AL = 1, more than one
DONE:   ret
    cga_sync_test_emu ENDP

end
