#include "vbe.h"
#include "x86/console.h"
#include "lib/stddef.h"
#include "fontdata.h"
#include "debug/debug_print.h"

// Use RGB565.

vbe_mode_info_t *vbe = NULL; // Keep this global for now because the BMP renderer also needs it.

static uint16_t *fb_base = NULL;   // Fixed at 16 bpp (two bytes per pixel).
static uint32_t  fb_pitch = 0;     // Bytes per scan line
static uint32_t  fb_width  = 0;
static uint32_t  fb_height = 0;

static uint16_t *backbuf   = NULL; // Back buffer, currently dedicated to user drawing.
//#define BACKBUF_ADDR  0x00A00000u  // Back buffer address

/* ---------------------------------------------------------
 * Initialize VBE.
 * --------------------------------------------------------- */
void vbe_video_init(void)
{
    uint32_t addr = MODEINFO_PTR;
    vbe = (vbe_mode_info_t *)addr;
    if (!vbe) return;

    fb_base   = (uint16_t *)(uintptr_t)vbe->vram_addr;
    fb_pitch  = vbe->lfb_pitch;
    fb_width  = vbe->x_res;
    fb_height = vbe->y_res;

    //backbuf  = (uint16_t *)BACKBUF_ADDR;

    vbe_clear(0x0000); /* Black */
}

/* ---------------------------------------------------------
 * Clear the screen.
 *
 * color: 16-bit RGB565 value.
 * --------------------------------------------------------- */
void vbe_clear(uint16_t color)
{
    if (!fb_base) return;

    for (uint32_t y = 0; y < fb_height; y++) {
        uint8_t *row_bytes = (uint8_t *)fb_base + y * fb_pitch; // Use byte addressing to locate the scan line.
        uint16_t *row = (uint16_t *)row_bytes; // Use 16-bit elements to advance by two bytes per pixel.

        for (uint32_t x = 0; x < fb_width; x++) {
            row[x] = color;
        }
    }

    // Back buffer
/*
    for (uint32_t y = 0; y < fb_height; y++) {
        uint16_t *row = (uint16_t *)((uint8_t *)backbuf + y * fb_pitch); 
        for (uint32_t x = 0; x < fb_width; x++) {
            row[x] = color;
        }
    }
*/

}

/* ---------------------------------------------------------
 * Draw one pixel (16 bpp, no conversion).
 * --------------------------------------------------------- */
static void putpixel(int x, int y, uint16_t color)
{
    if (!fb_base) return;
    if (x < 0 || x >= (int)fb_width || y < 0 || y >= (int)fb_height) return;

    uint8_t *row_bytes = (uint8_t *)fb_base + y * fb_pitch;
    uint16_t *p = (uint16_t *)(row_bytes + x * 2);

    *p = color;
}

/* ---------------------------------------------------------
 * Draw a character.
 * --------------------------------------------------------- */
void draw_char(int x, int y, char c, uint16_t fg_color)
{
    if (!fb_base) return;

    const uint8_t *glyph = &fontdata_8x16[(unsigned char)c * 16];

    for (int row = 0; row < 16; row++) {
        uint8_t bits = glyph[row];
        for (int col = 0; col < 8; col++) {
            if (bits & (0x80 >> col)) {
                putpixel(x + col, y + row, fg_color);
            }
        }
    }
}

/* ---------------------------------------------------------
 * Draw a rectangle.
 * --------------------------------------------------------- */
void draw_rect(int x, int y, int w, int h, uint16_t color)
{
    if (!fb_base) return;

    for (int row = 0; row < h; row++) {
        for (int col = 0; col < w; col++) {
            putpixel(x + col, y + row, color);
        }
    }
}

/* ---------------------------------------------------------
 * Copy the entire back buffer to VRAM.
 * --------------------------------------------------------- */
/*
void vbe_flip(void)
{
    if (!fb_base || !backbuf) return;
    uint8_t *src = (uint8_t *)backbuf;
    uint8_t *dst = (uint8_t *)fb_base;

    uint32_t fb_size = fb_pitch * fb_height;
    // Copy 32 bits at a time.
    for (uint32_t i = 0; i < fb_size; i += 4)
        *(uint32_t *)(dst + i) = *(uint32_t *)(src + i);
}
*/
