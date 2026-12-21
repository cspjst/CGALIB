/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 *
 * CGA vertical retrace helpers, inlined by Watcom #pragma aux
 *
 * both read the CGA status register, port 3DAh, bit 3 set during vertical retrace
 * literals are used because the preprocessor does not expand inside the asm strings
 *   3DAh = CGA_STATUS_PORT
 *   08h  = CGA_STATUS_VRETRACE
 *
 * @warn non CGA hardware (e.g. MDA status at 3BAh) never sets this bit on 3DAh, so cga_sync will hang there
 */
#ifndef CGA_SYNC_H
#define CGA_SYNC_H

#include <stdint.h>

/**
 * test CGA vertical retrace, never waits
 * returns non zero if in vertical retrace
 */
uint8_t cga_risky_sync(void);
#pragma aux cga_risky_sync =                                        \
    "mov    dx, 3DAh"       /* CGA status register */               \
    "in     al, dx"         /* single read */                       \
    "and    al, 08h"        /* bit 3 vertical retrace */            \
    value [al]                                                      \
    modify exact [ax dx];

/**
 * wait for the start of CGA vertical retrace
 * if already in retrace, waits for it to end first, so the caller
 * always gets the full retrace period
 *
 * jumps are hand encoded so no labels clash when inlined more than once
 * each loop is 5 bytes: in 1, test 2, jcc 2, so 0xFB (-5) jumps back to its in
 * re-calculate the offsets if either loop body is ever changed
 */
void cga_sync(void);
#pragma aux cga_sync =                                              \
    "mov    dx, 3DAh"       /* CGA status register */               \
    0xEC                    /* in   al, dx */                       \
    0xA8 0x08               /* test al, 08h */                      \
    0x75 0xFB               /* jnz  -5, in retrace wait for end */  \
    0xEC                    /* in   al, dx */                       \
    0xA8 0x08               /* test al, 08h */                      \
    0x74 0xFB               /* jz   -5, wait for start */           \
    modify exact [ax dx];

/**
 * 1. wait for the start of CGA vertical retrace
 * 2. then for the beam to finish the first row display lines (0..200)
 * Thus an area wholly above that line can be updated without the beam catching it (chase the beam)
 * returns as display line row - 1 ends; row 0 returns as line 0 starts, row 200 as the last line ends
 * an interrupt longer than one line (63.5 us) mid-count makes the wait end late
 * the CPU waits up to row x 63.5 us, 12.7 ms for row 200
 * @warn hangs on non CGA hardware, as cga_sync
 */
void cga_sync_row(uint16_t row);
// "*" undecorated name for .asm; row in AX
#pragma aux cga_sync_row "*" parm [ax] modify exact [ax cx dx];

/**
 * wait so that an update of display lines top .. bottom - 1 isn't caught by the beam
 * race:  top >= cutoff, returns at the start of vertical retrace (as cga_sync);
 *        the update must finish before the beam reaches line top
 * chase: top < cutoff, also waits for the beam to finish line bottom - 1 (as cga_sync_row);
 *        the update must finish before the next retrace
 * the cutoff depends on how long the update takes, in display lines of 63.5 us:
 *   race is safe while top >= update lines - 38, chase while bottom <= 224 - update lines
 * e.g. a 6.3 ms update (99 lines): race from line 61, chase to bottom 125, cutoff about 70
 * @warn hangs on non CGA hardware, as cga_sync
 */
void cga_sync_area(uint16_t top, uint16_t bottom, uint16_t cutoff);
// "*" undecorated name for .asm; top in AX, bottom in BX, cutoff in CX
#pragma aux cga_sync_area "*" parm [ax] [bx] [cx] modify exact [ax cx dx];

/**
 * can an update race the beam from the start of vertical retrace?
 * returns 1 if it can, the retrace bit pulses once per refresh (real CGA, 86Box)
 *         0 if it can't, it pulses more than once (DOSBox-X in mode 6) or never (non CGA hardware)
 *
 * why: DOSBox-X in mode 6 raises 3DAh bit 3 twice per refresh, the extra pulse mid-screen
 *      cga_sync returns on either, so racing the beam from it tears; chasing the beam doesn't,
 *      as counting display lines carries on past the extra pulse
 * how: counts the pulses over 4 BIOS ticks (220 ms), about 13 at 60 Hz or 26 at 120 Hz, 1 to 19 returns 1
 *      it tests the behaviour, not the name, so a DOSBox-X without the extra pulse returns 1
 *      and any other emulator with it returns 0
 * use: once at start up, after setting the video mode, to choose the cutoff for cga_sync_area
 *          uint16_t cutoff = cga_sync_can_race() ? 70 : 0xFFFF;    // race or chase : always chase
 *
 * takes 220 to 275 ms, as it first waits for a tick to start
 * @note a 1 doesn't mean real hardware, only that the retrace can be trusted
 * @note doesn't hang on non CGA hardware, unlike cga_sync, but there a 0 doesn't mean chase:
 *       cga_sync, cga_sync_row and cga_sync_area all hang there
 * @warn call it in the mode to be used: in text mode DOSBox-X pulses once, so returns 1
 * @warn interrupts must be enabled, the BIOS tick is the clock
 */
uint8_t cga_sync_can_race(void);
// "*" undecorated name for .asm; result in AL
#pragma aux cga_sync_can_race "*" value [al] modify exact [ax bx cx dx es];

#endif
