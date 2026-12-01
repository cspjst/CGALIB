#ifndef CGA_SYNC_H
#define CGA_SYNC_H

#include <stdint.h>

/**
 * CGA vertical retrace helpers, inlined by Watcom #pragma aux
 *
 * both read the CGA status register, port 3DAh, bit 3 set during vertical retrace
 * literals are used because the preprocessor does not expand inside the asm strings
 *   3DAh = CGA_STATUS_PORT
 *   08h  = CGA_STATUS_VRETRACE
 *
 * non CGA hardware (e.g. MDA status at 3BAh) never sets this bit on 3DAh,
 * so cga_sync will hang there
 */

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

#endif
