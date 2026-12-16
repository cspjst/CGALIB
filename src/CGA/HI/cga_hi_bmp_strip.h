#ifndef CGA_HI_BMP_STRIP_H
#define CGA_HI_BMP_STRIP_H

#include "cga_hi_bmp.h"

typedef struct cga_hi_bmp_strip_private_t cga_hi_bmp_strip_t;

void cga_hi_bmp_strip_load_raw(const char* file_path);

void cga_hi_bmp_strip_free(cga_hi_bmp_stack_t* bmp_stack); 

cga_hi_bmp_t* cga_hi_bmp_strip_get_ptr(uint16_t bmp_id);

#endif
