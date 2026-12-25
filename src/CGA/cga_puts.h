/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#ifndef CGA_PUTS_H
#define CGA_PUTS_H

void cga_puts(char* str);
#pragma aux cga_puts "*" parm [dx ax] modify [ax dx ds];

#endif
