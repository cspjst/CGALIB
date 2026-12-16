#ifndef CGA_HI_BMP_STACK_H
#define CGA_HI_BMP_STACK_H

#include "cga_hi_bmp.h"

typedef struct cga_hi_bmp_stack_private_t cga_hi_bmp_stack_t;

void cga_hi_bmp_stack_load_raw(const char* file_path);

void cga_hi_bmp_stack_free(cga_hi_bmp_stack_t* bmp_stack); 

cga_hi_bmp_t* cga_hi_bmp_stack_get(uint16_t bmp_id);

#endif
