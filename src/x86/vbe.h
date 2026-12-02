
#ifndef VBE_H
#define VBE_H

#include "stdint.h"

#define MODEINFO_PTR (*(volatile uint32_t *)0x8002) // Address of the mode information block obtained by the assembly code that runs before kernel_main.

typedef struct {
    /* === 0x00 - 0x27: Basic mode information === */
    uint16_t mode_attr;        // +0x00 Mode attributes
    uint8_t  win_attr[2];      // +0x02 Window A/B attributes
    uint16_t win_gran;         // +0x04 Window granularity
    uint16_t win_size;         // +0x06 Window size (KB)
    uint16_t win_seg[2];       // +0x08 Window A/B segment addresses
    uint32_t win_func;         // +0x0C Window function pointer (far)
    uint16_t pitch;            // +0x10 Bytes per scan line
    uint16_t x_res;            // +0x12 Horizontal resolution
    uint16_t y_res;            // +0x14 Vertical resolution
    uint8_t  x_charsz;         // +0x16 Character cell width
    uint8_t  y_charsz;         // +0x17 Character cell height
    uint8_t  planes;           // +0x18 Number of planes
    uint8_t  bpp;              // +0x19 Bits per pixel
    uint8_t  banks;            // +0x1A Number of banks
    uint8_t  mem_model;        // +0x1B Memory model
    uint8_t  bank_size;        // +0x1C Bank size (KB)
    uint8_t  img_pages;        // +0x1D Number of image pages
    uint8_t  reserved1;        // +0x1E Reserved
    uint8_t  red_mask;         // +0x1F Red mask width
    uint8_t  red_pos;          // +0x20 Red field bit position
    uint8_t  green_mask;       // +0x21 Green mask width
    uint8_t  green_pos;        // +0x22 Green field bit position
    uint8_t  blue_mask;        // +0x23 Blue mask width
    uint8_t  blue_pos;         // +0x24 Blue field bit position
    uint8_t  rsvd_mask;        // +0x25 Reserved mask width
    uint8_t  rsvd_pos;         // +0x26 Reserved field bit position
    uint8_t  directcolor;      // +0x27 Direct-color mode information

    /* === 0x28 - 0x33: Linear framebuffer (LFB) information === */
    uint32_t vram_addr;        // +0x28 LFB physical address
    uint32_t offscreen_ptr;    // +0x2C Off-screen memory offset
    uint16_t offscreen_size;   // +0x30 Off-screen memory size (KB)

    /* === 0x32 - 0xFF: VBE 2.0+ extensions === */
    uint16_t lfb_pitch;        // +0x32 LFB bytes per scan line (VBE 2.0+)
    uint8_t  bpp2;             // +0x34 LFB bits per pixel (VBE 2.0+)
    uint8_t  reserved2[189];   // +0x35 - 0xFF Reserved (zero)
} __attribute__((packed)) vbe_mode_info_t;

extern vbe_mode_info_t *vbe;

void vbe_video_init(void);
void vbe_clear(uint16_t bg_color);
void draw_char(int x, int y, char c, uint16_t fg_color);
void draw_rect(int x, int y, int w, int h, uint16_t color);

void vbe_flip(void);

#endif
