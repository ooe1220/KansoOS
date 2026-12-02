#include "../lib/stdint.h"
#include "vbe.h"    /* For vbe_mode_info_t *vbe */

/* Match only the field layout of struct gfx_buf in user-space gfx.h.
   The kernel does not include gfx.h.
   The duplicate definition should be resolved eventually. */
typedef struct {
    uint32_t base;    /* DRAWBUF_ADDR (0xB00000) */
    int      width;   /* 800 */
    int      height;  /* 600 */
} gfx_buf_t;

int gfx_do_flip(const void *arg)
{
    const gfx_buf_t *b = (const gfx_buf_t *)arg;
    if (!b || !vbe) return -1;

    /* Start of the raw 16 bpp pixel data. With no header, this is base itself. */
    const uint8_t *src = (const uint8_t *)b->base;
    int      w  = b->width;
    int      h  = b->height;
    uint32_t rs = (uint32_t)w * 2;        /* Bytes per row = width * 2 */

    /* Get the VRAM base and pitch from the VBE mode information. */
    uint8_t *vram = (uint8_t *)vbe->vram_addr;
    uint32_t vram_pitch = (uint32_t)vbe->lfb_pitch;

/*
    for (int y = 0; y < h; y++) {
        const uint8_t *s = src + (uint32_t)y * rs;
        uint8_t       *d = vram + (uint32_t)y * vram_pitch;
        for (uint32_t x = 0; x < rs; x++)
            d[x] = s[x];
    }
*/
    // Copying four bytes at a time substantially improved performance.
    for (int y = 0; y < h; y++) {
       const uint8_t *s = src + (uint32_t)y * rs;
       uint8_t       *d = vram + (uint32_t)y * vram_pitch;

        for (uint32_t x = 0; x < rs; x += 4)
            *(uint32_t *)(d + x) = *(const uint32_t *)(s + x);
    }
    return 0;
}