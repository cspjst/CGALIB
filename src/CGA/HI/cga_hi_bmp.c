/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#include "cga_hi_bmp.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

cga_hi_bmp_t* cga_hi_bmp_new(uint16_t width, uint16_t height, uint16_t block_count) {
    uint16_t size;
    cga_hi_bmp_t* bmp;

    if (block_count == 0 || block_count > CGA_HI_BMP_MAX_BLOCKS) { errno = EINVAL; goto error; }
    size = ((width + 7) >> 3) * height;
    if (!size) { errno = EINVAL; goto error; }
    bmp = malloc(sizeof(*bmp));
    if (!bmp) { errno = ENOMEM; goto error; }
    bmp->width = width;
    bmp->height = height;
    bmp->block_size = size;
    bmp->block_count = block_count;
    for (uint16_t i = 0; i < CGA_HI_BMP_MAX_BLOCKS; ++i)    // all slots, so a later rise in block_count finds NULLs
        bmp->blocks[i] = NULL;
    return bmp;

error:
    perror(__FUNCTION__);
    return NULL;
}

void cga_hi_bmp_free(cga_hi_bmp_t* bmp) {
    if (!bmp) return;
    cga_hi_bmp_free_blocks(bmp, bmp->block_count);
    free(bmp);
}

cga_hi_bmp_slice_t* cga_hi_bmp_slice_new(const cga_hi_bmp_t* bmp, uint16_t y, uint16_t height) {
    uint16_t bytewidth;
    uint16_t size;
    uint16_t offset;
    cga_hi_bmp_slice_t* slice;

    if (!bmp || y >= bmp->height || height > bmp->height - y) { errno = EINVAL; goto error; }    // no y + height wrap
    bytewidth = (bmp->width + 7) >> 3;
    size = bytewidth * height;
    if (!size) { errno = EINVAL; goto error; }                  // height 0
    offset = y * bytewidth;                                     // < block_size, no overflow
    slice = malloc(sizeof(*slice));
    if (!slice) { errno = ENOMEM; goto error; }
    slice->width = bmp->width;
    slice->height = height;
    slice->block_size = size;
    slice->block_count = bmp->block_count;
    for (uint16_t i = 0; i < slice->block_count; ++i)
        slice->blocks[i] = bmp->blocks[i] + offset;
    return slice;

error:
    perror(__FUNCTION__);
    return NULL;
}

void cga_hi_bmp_slice_free(cga_hi_bmp_slice_t* slice) {
    if (!slice) return;
    free(slice);
}

uint32_t cga_hi_bmp_save_raw(const char* file_path, const cga_hi_bmp_t* bmp) {
    int i, err;
    FILE* f;
    uint32_t size;

    if (!file_path || !bmp) { errno = EINVAL; goto error; }
    if (bmp->block_count == 0 || bmp->block_count > CGA_HI_BMP_MAX_BLOCKS) { errno = EINVAL; goto error; }
    for (i = 0; i < bmp->block_count; ++i)
        if (!bmp->blocks[i]) { errno = EINVAL; goto error; }
    f = fopen(file_path, "wb");
    if (!f) goto error;
    size = CGA_HI_BMP_OFFSET_BLOCKS;                  // header only, no stale pointers
    if (!fwrite(bmp, size, 1, f)) goto corrupt;
    for (i = 0; i < bmp->block_count; ++i) {
        if (!fwrite(bmp->blocks[i], bmp->block_size, 1, f)) goto corrupt;
        size += bmp->block_size;
    }
    if (fclose(f) == EOF) { err = EIO; goto discard; }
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
 *   0  W   width         pixels
 *   2  W   height        pixels
 *   4  W   block_size    bytes per block
 *   6  W   block_count   number of blocks
 *   8  ..  block_count x block_size bytes, block 0 first
 *
 * the stored size is checked against the size calculated from width x height
 * returns bitmap or NULL on error
 */
cga_hi_bmp_t* cga_hi_bmp_load_raw(const char* file_path) {
    int err;                    // errno preserved across cleanup
    FILE* f;
    cga_hi_bmp_t* bmp;
    uint16_t hdr[CGA_HI_BMP_OFFSET_BLOCKS >> 1];  // width, height, block_size, block_count
    uint16_t i;

    // 1. open and read the header
    if (!file_path) { errno = EINVAL; goto error; }
    f = fopen(file_path, "rb");
    if (!f) { err = errno; fprintf(stderr, "file \"%s\" cannot be opened\n", file_path); errno = err; goto error; }   // perror gives the reason
    if (!fread(hdr, sizeof hdr, 1, f)) { errno = EIO; goto close; }
    // 2. create the bitmap, cga_hi_bmp_new validates dimensions and block_count
    bmp = cga_hi_bmp_new(hdr[CGA_HI_BMP_OFFSET_WIDTH >> 1],
                         hdr[CGA_HI_BMP_OFFSET_HEIGHT >> 1],
                         hdr[CGA_HI_BMP_OFFSET_BLOCK_COUNT >> 1]);
    if (!bmp) goto close;
    // 3. stored size must agree, catches corrupt or foreign files
    if (bmp->block_size != hdr[CGA_HI_BMP_OFFSET_BLOCK_SIZE >> 1]) { errno = EINVAL; goto release; }
    // 4. allocate and read each data block in order
    if (!cga_hi_bmp_alloc_blocks(bmp, bmp->block_count)) goto release;
    for (i = 0; i < bmp->block_count; ++i)
        if (!fread(bmp->blocks[i], bmp->block_size, 1, f)) { errno = EIO; goto release; }
    fclose(f);                  // read only, nothing to flush
    return bmp;

release:
    err = errno;
    cga_hi_bmp_free(bmp);       // frees all blocks and struct
    errno = err;
close:
    err = errno;
    if (feof(f)) fprintf(stderr, "file \"%s\" is shorter than expected\n", file_path);
    fclose(f);
    errno = err;                                    // undo any clobbering by cleanup
error:
    perror(__FUNCTION__);
    return NULL;
}

char** cga_hi_bmp_alloc_blocks(cga_hi_bmp_t* bmp, uint16_t block_count) {
    if (!bmp || block_count == 0 || block_count > bmp->block_count) { errno = EINVAL; goto error; }
    for (uint16_t i = 0; i < block_count; ++i)
        if (!cga_hi_bmp_alloc_block(bmp, i)) goto release;
    return bmp->blocks;
release:
    cga_hi_bmp_free_blocks(bmp, block_count);
error:
    perror(__FUNCTION__);
    return NULL;
}

void cga_hi_bmp_free_blocks(cga_hi_bmp_t* bmp, uint16_t block_count) {
    if (!bmp || block_count > bmp->block_count) goto error;
    for (uint16_t i = 0; i < block_count; ++i)
        cga_hi_bmp_free_block(bmp, i);
    return;
error:
    errno = EINVAL;
    perror(__FUNCTION__);
}

char* cga_hi_bmp_alloc_block(cga_hi_bmp_t* bmp, uint16_t i) {
    if (!bmp || i >= bmp->block_count) { errno = EINVAL; goto error; }
    if (bmp->blocks[i]) return bmp->blocks[i];
    bmp->blocks[i] = malloc(bmp->block_size);
    if (!bmp->blocks[i]) { errno = ENOMEM; goto error; }
    return bmp->blocks[i];
error:
    perror(__FUNCTION__);
    return NULL;
}

void cga_hi_bmp_free_block(cga_hi_bmp_t* bmp, uint16_t i) {
    if (!bmp || i >= bmp->block_count) { errno = EINVAL; goto error; }
    free(bmp->blocks[i]);
    bmp->blocks[i] = NULL;
    return;
error:
    perror(__FUNCTION__);
}

char* cga_hi_bmp_invert(char* src, char* dst, uint16_t size) {
    if (!src || !dst || !size) { errno = EINVAL; goto error; }
    __asm {
        // 1. setup the registers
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
DONE:
    }
    return dst;
error:
    perror(__FUNCTION__);
    return NULL;
}

char* cga_hi_bmp_rotate_right(char* src, char* dst, uint16_t w, uint16_t h) {
    if (!src || !dst) { errno = EINVAL; goto error; }
    __asm {
        // 1. setup the registers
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
DONE:
    }
    return dst;
error:
    perror(__FUNCTION__);
    return NULL;
}

cga_hi_bmp_t* cga_hi_bmp_rotate_right_all(cga_hi_bmp_t* bmp) {
    if (!bmp) { errno = EINVAL; goto error; }
    for (uint16_t i = 1; i < bmp->block_count; ++i)
        if (!cga_hi_bmp_rotate_right(bmp->blocks[i - 1], bmp->blocks[i], bmp->width, bmp->height)) return NULL;
    return bmp;
error:
    perror(__FUNCTION__);
    return NULL;
}

void cga_hi_bmp_top(const cga_hi_bmp_t* bmp) {
    if (!bmp) { errno = EINVAL; goto error; }
    uint16_t n = (bmp->block_size < CGA_HI_BMP_TOP_BYTES) ? bmp->block_size : CGA_HI_BMP_TOP_BYTES;
    printf("cga_hi_bmp_t @%p\n%u x %u pixels, %u bytes x %u block(s)\n",
           (void*)bmp, bmp->width, bmp->height, bmp->block_size, bmp->block_count);
    for (uint16_t i = 0; i < bmp->block_count; ++i) {
        printf("[%u] %p ", i, (void*)bmp->blocks[i]);
        if (bmp->blocks[i])
            for (uint16_t j = 0; j < n; ++j)
                printf("%02X ", (unsigned char)bmp->blocks[i][j]);
        else
            printf("NULL");
        printf("\n");
    }
    return;
error:
    perror(__FUNCTION__);
}
