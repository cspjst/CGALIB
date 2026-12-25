/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */

#include "CGA/cga_puts.h"
#include "TEST/test_cga_blit.h"

int main() {
    cga_puts("Test CGALIB!");
    test_blit();
    return 0;
}
