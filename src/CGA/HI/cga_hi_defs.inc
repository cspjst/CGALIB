; CGA mode 6 constants, keep in step with the C headers
CGA_VIDEO_RAM_SEGMENT   equ 0B800h
CGA_BANK_BIT            equ 2000h      ; set = odd rows (bank 1)
CGA_BANK1_STRIDE        equ 2000h      ; bank 0 row -> bank 1 row below
CGA_BANK0_NEXT          equ 1FB0h      ; bank 1 row -> next bank 0 row (2000h - 80)
