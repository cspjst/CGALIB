#include "cga_hi_blit.h"

#include <stdint.h>

void cga_hi_sprite_paste(char* const* bmps, uint32_t p, uint16_t w, uint16_t h) {
    if (!bmps || !w || !h) return;
    cga_hi_sprite_paste_raw(bmps, p, w, h);
}
