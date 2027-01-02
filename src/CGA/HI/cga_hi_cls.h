/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#ifndef CGA_HI_CLS_H
#define CGA_HI_CLS_H

#include "cga_hi_colours.h"

/**
 * clear the screen to black
 */
void cga_hi_cls();

/**
 * clear the screen to black, or to the foreground colour
 */
void cga_hi_cls_colour(cga_hi_colour_t c);

#endif
