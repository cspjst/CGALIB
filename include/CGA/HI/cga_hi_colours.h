/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#ifndef CGA_HI_COLOURS_H
#define CGA_HI_COLOURS_H

/**
 *  @name    Pixel values
 *  @brief   High resolution (640x200, 2 colour) pixel values.
 *  @details Each value is pre-shifted into bit 7, the position of the
 *  leftmost pixel in a video byte, so plot can bitshift rightward.
 *  A set pixel shows the foreground colour from the Colour Select Register.
 *  @{
 */
typedef enum {
    CGA_HI_BLACK    = 0x00,     // 0xxx xxxx  black
    CGA_HI_COLOUR   = 0x80      // 1xxx xxxx  foreground colour (colour select reg)
} cga_hi_colour_t;
/** @} */

/**
 *  @name    Foreground colours
 *  @brief   The 16 IRGB colours for bits 0-3 of the Colour Select Register (3D9h).
 *  @details In mode 6 these bits set the foreground colour of every set pixel - background is always black.
 *  The BIOS sets white (1111) on a mode set and keeps a shadow of the register at 0040:0066h.
 *  Bit 3 is intensity, bits 2-0 are red, green, blue.
 *  @warn Needs a real CGA or a CGA emulation: VGA (e.g. DOSBox-X machine=svga_s3) ignores 3D9h in mode 6.
 *  @{
 */
typedef enum {
    CGA_BLACK = 0,  // 0000
    CGA_BLUE,       // 0001
    CGA_GREEN,      // 0010
    CGA_CYAN,       // 0011
    CGA_RED,        // 0100
    CGA_MAGENTA,    // 0101
    CGA_BROWN,      // 0110 (the monitor halves the green of dark yellow)
    CGA_LTGRAY,     // 0111 (IBM: "dark white")
    CGA_DKGRAY,     // 1000 (IBM: "light black")
    CGA_LTBLUE,     // 1001
    CGA_LTGREEN,    // 1010
    CGA_LTCYAN,     // 1011
    CGA_LTRED,      // 1100
    CGA_LTMAGENTA,  // 1101
    CGA_YELLOW,     // 1110 (high-intensity brown)
    CGA_WHITE       // 1111
} cga_palette_colour_t;
/** @} */

#endif
