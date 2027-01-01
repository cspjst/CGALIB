/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2027 Jeremy Simon Thornton
 */
#include "cga_sync_vga.h"

#include "cga_sync.h"

#include "../include/ENV/env_vga_detect_adapter.h"

#define VGA_LINES       449     // scan lines in a refresh, seen and unseen
#define VGA_TO_TOP      37      // from the start of vertical retrace to line 0
#define VGA_MARGIN      2       // one of the mode's own lines more, to be safely past

#define TIMER_COUNT     0x40    // counter 0, which the BIOS keeps running; it counts down
#define TIMER_CONTROL   0x43    // 0 here holds the count still to be read

static uint16_t refresh;        // one refresh in timer counts, whatever a count is worth

bool cga_sync_vga_init() {
    if (!env_vga_detect_adapter()) return false;
    __asm {
        .8086
        push    ds
        mov     ax, seg refresh             ; DS is scratch in Watcom, so it may point anywhere
        mov     ds, ax                      ; DS -> our data
        pushf
        cli                                 ; an interrupt would hide the retrace, 64 us long
        mov     dx, 3DAh                    ; CGA status register
        // 1. the start of one vertical retrace
END1:   in      al, dx
        test    al, 08h
        jnz     END1                        ; in retrace, wait for it to end
START1: in      al, dx
        test    al, 08h
        jz      START1                      ; wait for retrace to start
        xor     al, al
        out     TIMER_CONTROL, al
        in      al, TIMER_COUNT
        mov     bl, al
        in      al, TIMER_COUNT
        mov     bh, al                      ; BX = the time then
        // 2. and of the next
END2:   in      al, dx
        test    al, 08h
        jnz     END2
START2: in      al, dx
        test    al, 08h
        jz      START2
        xor     al, al
        out     TIMER_CONTROL, al
        in      al, TIMER_COUNT
        mov     ah, al
        in      al, TIMER_COUNT
        xchg    al, ah                      ; AX = the time now
        // 3. what went by
        sub     bx, ax                      ; it counts down
        mov     refresh, bx
        popf
        pop     ds
    }
    return true;
}

void cga_sync_area_vga(uint16_t top, uint16_t bottom, uint16_t cutoff) {
    uint16_t lines;
    if (top >= cutoff) { cga_sync(); return; }
    lines = VGA_TO_TOP + 2 * bottom + VGA_MARGIN;       // scan lines until the beam is past
    __asm {
        .8086
        push    ds
        mov     ax, seg refresh             ; DS is scratch in Watcom, so it may point anywhere
        mov     ds, ax                      ; DS -> our data
        // 1. how long is that?
        mov     ax, refresh
        mul     lines
        mov     bx, VGA_LINES
        div     bx
        mov     bx, ax                      ; BX = timer counts to wait
        // 2. wait for the start of vertical retrace
        mov     dx, 3DAh                    ; CGA status register
VEND:   in      al, dx
        test    al, 08h
        jnz     VEND                        ; in retrace, wait for it to end
VSTART: in      al, dx
        test    al, 08h
        jz      VSTART                      ; wait for retrace to start
        // 3. and then for that long
        pushf
        cli                                 ; the two halves must be from one count
        xor     al, al
        out     TIMER_CONTROL, al
        in      al, TIMER_COUNT
        mov     cl, al
        in      al, TIMER_COUNT
        mov     ch, al                      ; CX = the time then
        popf
WAITING:pushf
        cli
        xor     al, al
        out     TIMER_CONTROL, al
        in      al, TIMER_COUNT
        mov     ah, al
        in      al, TIMER_COUNT
        xchg    al, ah                      ; AX = the time now
        popf
        mov     dx, cx
        sub     dx, ax                      ; DX = what has gone by, as it counts down
        cmp     dx, bx
        jb      WAITING
        pop     ds
    }
}
