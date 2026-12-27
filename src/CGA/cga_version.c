/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#include "cga_version.h"
#include "../include/BIOS/bios_version.h"
#include "../include/ENV/env_version.h"

#if BIOS_VERSION_FULL < CGA_MIN_BIOS_VERSION
#pragma message("found BIOSLIB " BIOS_VERSION_STRING)
#error vendored BIOSLIB headers incorrect version
#endif

#if ENV_VERSION_FULL < CGA_MIN_ENV_VERSION
#pragma message("found ENVLIB " ENV_VERSION_STRING)
#error vendored ENVLIB headers incorrect version
#endif

unsigned int cga_version() {
    return CGA_VERSION;
}

const char* cga_version_string() {
    return CGA_VERSION_STRING;
}
