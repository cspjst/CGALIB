#include "cga_hi_bmp.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

cga_hi_bmp_t* cga_hi_bmp_new(uint16_t width, uint16_t height, uint16_t nblocks) {
    cga_hi_bmp_t* bmp;
    uint16_t size;
    if (nblocks == 0 || nblocks > CGA_BMP_HI_MAX_DATA_BLOCKS) { errno = EINVAL; goto error; }
    size = ((width + 7) >> 3) * height;
    if (!size) { errno = EINVAL; goto error; }
    bmp = malloc(sizeof(*bmp));
    if(!bmp) { errno = ENOMEM; goto error; }
    bmp->width = width;
    bmp->height = height;
    bmp->size = size;
    bmp->nblocks = nblocks;
    for(uint16_t i = 0; i < nblocks; ++i)
        bmp->data[i] = NULL;
    return bmp;
error:
    perror(__FUNCTION__);
    return NULL;
}

void cga_hi_bmp_free(cga_hi_bmp_t* bmp) {
    if (!bmp) return;
    cga_hi_bmp_free_data(bmp, bmp->nblocks);
    free(bmp);
}

char** cga_hi_bmp_alloc_data(cga_hi_bmp_t* bmp, uint16_t nblocks) {
    if (!bmp || nblocks == 0 || nblocks > bmp->nblocks) { errno = EINVAL; goto error; }
    for (uint16_t i = 0; i < nblocks; ++i)
        if (!cga_hi_bmp_alloc_block(bmp, i)) goto release;
    return bmp->data;
release:
    cga_hi_bmp_free_data(bmp, nblocks);
error:
    perror(__FUNCTION__);
    return NULL;
}

void cga_hi_bmp_free_data(cga_hi_bmp_t* bmp, uint16_t nblocks) {
    if (!bmp || nblocks > bmp->nblocks) goto error;
    for (uint16_t i = 0; i < nblocks; ++i)
        cga_hi_bmp_free_block(bmp, i);
    return;
error:
    errno = EINVAL;
    perror(__FUNCTION__);
}

char* cga_hi_bmp_alloc_block(cga_hi_bmp_t* bmp, uint16_t i) {
    if (!bmp || i >= bmp->nblocks) { errno = EINVAL; goto error; }
    if (bmp->data[i]) return bmp->data[i];
    bmp->data[i] = malloc(bmp->size);
    if (!bmp->data[i]) { errno = ENOMEM; goto error; }
    return bmp->data[i];
error:
    perror(__FUNCTION__);
    return NULL;
}

void cga_hi_bmp_free_block(cga_hi_bmp_t* bmp, uint16_t i) {
    if (!bmp || i >= bmp->nblocks) { errno = EINVAL; goto error; }
    free(bmp->data[i]);
    bmp->data[i] = NULL;
    return;
error:
    perror(__FUNCTION__);
}

char* cga_hi_bmp_invert(char* src, char* dst, uint16_t size) {
    if(!src || !dst || !size) { errno = EINVAL; goto error; }
    __asm {
        // 1. setup the registers
        push    ds                  ; protect DS
        cld                         ; lodsw/stosw go forwards
        mov     cx, size            ; CX = byte counter
        lds     si, src             ; DS:SI -> source bitmap
        les     di, dst             ; ES:DI -> destination bitmap
        shr     cx, 1               ; CX = word counter, CF = odd byte
        jcxz    ODD                 ; less than a word
        // 2. invert bits
INVERT: lodsw                       ; grab next word of the bmp data
        not     ax                  ; invert, flags untouched
        stosw                       ; store inverted word
        loop    INVERT
        // 3. invert any odd trailing byte
ODD:    jnc     DONE                ; CF from shr still intact
        lodsb
        not     al
        stosb
DONE:   pop     ds                  ; restore DS
    }
    return dst;
error:
    perror(__FUNCTION__);
    return NULL;
}

char* cga_hi_bmp_rotate_right(char* src, char* dst, uint16_t w, uint16_t h) {
    if(!src || !dst) { errno = EINVAL; goto error; }
    __asm {
        // 1. setup the registers
        push    ds                  ; protect DS
        cld                         ; lodsb/stosb go forwards
        mov     dx, h               ; DX = height
        mov     cx, w               ; CX = width
        lds     si, src             ; DS:SI -> source bitmap
        les     di, dst             ; ES:DI -> destination bitmap
        // 2. calculate byte width of the bitmap
        add     cx, 7               ; fix: round up, matches bitmap row stride
        shr     cx, 1               ; div 8 to get byte width
        shr     cx, 1               ; hi res mode 8 pixels per byte
        shr     cx, 1               ; poor old single shift 8086/88
        mov     bx, cx              ; BX = byte width for every row
        jcxz    DONE                ; invalid width 0
        test    dx, dx
        jz      DONE                ; invalid height 0
        // 3.0 setup the carry flag with the last pixel of the row
ROW:    mov     cx, bx              ; reload byte width
        mov     al, [si + bx - 1]   ; last byte of row
        rcr     al, 1               ; its LSB -> CF
        // 3.1 process a row
COL:    lodsb                       ; grab next byte of the row
        rcr     al, 1               ; CF->MSB and LSB->CF
        stosb                       ; store rotated byte
        loop    COL
        // 4. next row
        dec     dx
        jnz     ROW
DONE:   pop     ds                  ; restore DS
    }
    return dst;
error:
    perror(__FUNCTION__);
    return NULL;
}

cga_hi_bmp_t* cga_hi_bmp_rotate_right_all(cga_hi_bmp_t* bmp) {
    if(!bmp) { errno = EINVAL; goto error; }
    for(uint16_t i = 1; i < bmp->nblocks; ++i)
        if(!cga_hi_bmp_rotate_right(bmp->data[i - 1], bmp->data[i], bmp->width, bmp->height)) return NULL;
    return bmp;
error:
    perror(__FUNCTION__);
    return NULL;
}

void cga_hi_bmp_top(const cga_hi_bmp_t* bmp) {
    if(!bmp) { errno = EINVAL; goto error; }
    uint16_t n = (bmp->size < CGA_BMP_HI_TOP_BYTES) ? bmp->size : CGA_BMP_HI_TOP_BYTES;
    printf("cga_hi_bmp_t @%p\n%u x %u pixels, %u bytes x %u block(s)\n",
           (void*)bmp, bmp->width, bmp->height, bmp->size, bmp->nblocks);
    for(uint16_t i = 0; i < bmp->nblocks; ++i) {
        printf("[%u] %p ", i, (void*)bmp->data[i]);
        if(bmp->data[i])
            for(uint16_t j = 0; j < n; ++j)
                printf("%02X ", (unsigned char)bmp->data[i][j]);
        else
            printf("NULL");
        printf("\n");
    }
    return;
error:
    perror(__FUNCTION__);
}

uint32_t cga_hi_bmp_save_raw(const char* file_path, const cga_hi_bmp_t* bmp) {
    FILE* f;
    uint32_t size;
    uint16_t i;
    int err;

    if(!file_path || !bmp) { errno = EINVAL; goto error; }
    if(bmp->nblocks == 0 || bmp->nblocks > CGA_BMP_HI_MAX_DATA_BLOCKS) { errno = EINVAL; goto error; }
    for(i = 0; i < bmp->nblocks; ++i)
        if(!bmp->data[i]) { errno = EINVAL; goto error; }
    f = fopen(file_path, "wb");
    if(!f) goto error;
    size = CGA_BMP_HI_OFFSET_DATA;                  // header only, no stale pointers
    if(!fwrite(bmp, size, 1, f)) goto corrupt;
    for(i = 0; i < bmp->nblocks; ++i) {
        if(!fwrite(bmp->data[i], bmp->size, 1, f)) goto corrupt;
        size += bmp->size;
    }
    if(fclose(f) == EOF) { err = EIO; goto discard; }
    return size;

corrupt:
    err = EIO;
    fclose(f);
discard:
    remove(file_path);
    fprintf(stderr, "write failed, %s removed\n", file_path);
    errno = err;
error:
    perror(__FUNCTION__);
    return 0;
}

/**
 * load a raw bitmap file written by cga_hi_bmp_save_raw
 *
 * file layout (little endian):
 *   0  W   width     pixels
 *   2  W   height    pixels
 *   4  W   size      bytes per data block
 *   6  W   nblocks   number of data blocks
 *   8  ..  nblocks x size bytes of data, block 0 first
 *
 * the stored size is checked against the size calculated from width x height
 * returns bitmap or NULL on error
 */
cga_hi_bmp_t* cga_hi_bmp_load_raw(const char* file_path) {
    FILE* f;
    cga_hi_bmp_t* bmp = NULL;
    uint16_t hdr[CGA_BMP_HI_OFFSET_DATA >> 1];      // width, height, size, nblocks
    uint16_t i;
    int err;                                        // errno preserved across cleanup

    // 1. open and read the header
    if(!file_path) { errno = EINVAL; goto error; }
    f = fopen(file_path, "rb");
    if(!f) goto error;
    if(!fread(hdr, sizeof hdr, 1, f)) { errno = EIO; goto close; }
    // 2. create the bitmap, cga_hi_bmp_new validates dimensions and nblocks
    bmp = cga_hi_bmp_new(hdr[CGA_BMP_HI_OFFSET_WIDTH >> 1],
                         hdr[CGA_BMP_HI_OFFSET_HEIGHT >> 1],
                         hdr[CGA_BMP_HI_OFFSET_NBLOCKS >> 1]);
    if(!bmp) goto close;
    // 3. stored size must agree, catches corrupt or foreign files
    if(bmp->size != hdr[CGA_BMP_HI_OFFSET_SIZE >> 1]) { errno = EINVAL; goto release; }
    // 4. allocate and read each data block in order
    if(!cga_hi_bmp_alloc_data(bmp, bmp->nblocks)) goto release;
    for(i = 0; i < bmp->nblocks; ++i)
        if(!fread(bmp->data[i], bmp->size, 1, f)) { errno = EIO; goto release; }
    fclose(f);                                      // read only, nothing to flush
    return bmp;

release:
    err = errno;
    cga_hi_bmp_free(bmp);                           // frees all blocks and struct
    errno = err;
close:
    err = errno;
    if(feof(f)) fprintf(stderr, "file \"%s\" is shorter than expected\n", file_path);
    fclose(f);
    errno = err;                                    // undo any clobbering by cleanup
error:
    perror(__FUNCTION__);
    return NULL;
}
