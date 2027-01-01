/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#ifndef CGA_VERSION_H
#define CGA_VERSION_H

#define CGA_VERSION_MAJOR  0
#define CGA_VERSION_MINOR  4
#define CGA_VERSION_PATCH  0

/**
 * single comparable value: 0xMMmm (major high byte, minor low byte)
 * matches the way DOS reports its own version (major in AH, minor in AL)
 */
#define CGA_VERSION        ((CGA_VERSION_MAJOR << 8) | CGA_VERSION_MINOR)

/**
 * full comparable value: 0xMMmmpp (major, minor and patch a byte each), a long
 * for the minimum-version checks, which must be able to name a patch
 */
#define CGA_VERSION_FULL   ((CGA_VERSION_MAJOR * 65536L) | (CGA_VERSION_MINOR << 8) | CGA_VERSION_PATCH)

#define CGA_VERSION_STRING "0.4.0"

#define CGA_MIN_BIOS_VERSION 0x000900
#define CGA_MIN_ENV_VERSION  0x000000

/**
* @brief   Version of CGA.LIB as built.
*
* Packed as 0xMMmm: major in the high byte, minor in the low byte.
* Compare with the CGA_VERSION macro to detect a header/library mismatch.
*/
unsigned int cga_version();

/**
* @brief   Full version string of CGA.LIB as built, e.g. "1.2.3".
*
* Includes the patch number, which cga_version() omits.
*/
const char* cga_version_string();

#endif
