#ifndef CGA_HI_BLIT_H
#define CGA_HI_BLIT_H

#include "cga_hi_bmp.h"

void cga_hi_blit_paste(const char** bmps, uint16_t x, uint16_t y, uint16_t w, uint16_t h);

void cga_hi_blit_grab(char* grab, uint16_t x, uint16_t y, uint16_t w, uint16_t h);

void cga_hi_blit(const char** bmps, const char** masks, char* grab, uint16_t x, uint16_t y, uint16_t w, uint16_t h);

#endif
