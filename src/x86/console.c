#include "console.h"
#include "vbe.h"
#include "string.h"
#include "timer.h"
#include "./lib/itoa.h"

// Character size and screen layout (800x600, 8x16 font)
#define CHAR_W  8
#define CHAR_H  16
#define COLS    (800 / CHAR_W)
#define ROWS    (600 / CHAR_H)

/* =========================================================
 * Colors encoded as RGB565 uint16_t values
 * ========================================================= */
#define COLOR_BLACK   0x0000
#define COLOR_WHITE   0xFFFF
#define COLOR_RED     0xF800
#define COLOR_GREEN   0x07E0
#define COLOR_BLUE    0x001F
#define COLOR_YELLOW  0xFFE0

#define FG_COLOR  COLOR_GREEN   // Text color
#define BG_COLOR  COLOR_BLACK    // Background color

void cursor_clear(void);

// Cursor position
int cx = 0;
int cy = 0;

// Text buffer
static char text_buf[ROWS][COLS];

/* ---------------------------------------------------------
 * Initialize the console.
 * --------------------------------------------------------- */
void console_init(void) {
    cx = 0;
    cy = 0;
    vbe_video_init();
    vbe_clear(BG_COLOR);

    for (int y = 0; y < ROWS; y++)
        for (int x = 0; x < COLS; x++)
            text_buf[y][x] = ' ';
}

/* ---------------------------------------------------------
 * Scroll up by one row.
 * --------------------------------------------------------- */
/* This approach is slow because it reads from VRAM.
static void scroll(void) {
    uint8_t *fb = (uint8_t *)vbe->vram_addr;
    uint32_t pitch = vbe->lfb_pitch;

    // Shift up by 16 pixels. memmove handles the overlap.
    for (int y = CHAR_H; y < 600; y += CHAR_H) {
        uint8_t *dst = fb + (y - CHAR_H) * pitch;
        uint8_t *src = fb + y * pitch;
        memcpy(dst, src, pitch * CHAR_H);
    }

    // Clear the bottom row with the background color.
    draw_rect(0, (ROWS - 1) * CHAR_H, COLS * CHAR_W, CHAR_H, BG_COLOR);

    cy = ROWS - 1;
    cx = 0;
}
*/
static void scroll(void) {
    // Shift text_buf up one row.
    for (int y = 0; y < ROWS - 1; y++) {
        memcpy(text_buf[y], text_buf[y + 1], COLS);
    }
    memset(text_buf[ROWS - 1], ' ', COLS);

    // Clear the screen with the background color.
    vbe_clear(BG_COLOR);

    // Redraw the contents of text_buf in VRAM.
    for (int y = 0; y < ROWS; y++) {
        for (int x = 0; x < COLS; x++) {
            draw_char(x * CHAR_W, y * CHAR_H, text_buf[y][x], FG_COLOR);
        }
    }

    cy = ROWS - 1;
    cx = 0;
}

/* ---------------------------------------------------------
 * Draw or erase the cursor.
 * --------------------------------------------------------- */
void cursor_clear(void) {
    draw_rect(cx * CHAR_W, cy * CHAR_H, 2, CHAR_H, BG_COLOR);
}

void cursor_draw(void) {
    draw_rect(cx * CHAR_W, cy * CHAR_H, 2, CHAR_H, FG_COLOR);
}

/* ---------------------------------------------------------
 * Print one character.
 * --------------------------------------------------------- */
void kputc(char c) {
    cursor_clear();

    if (c == '\n') {
        cx = 0;
        cy++;
    } else if (c == '\b') {
        if (cx > 0) {
            cx--;
            text_buf[cy][cx] = ' ';
            if (cy < ROWS && cx < COLS) {
                draw_rect(cx * CHAR_W, cy * CHAR_H, CHAR_W, CHAR_H, BG_COLOR);
            }
        }
    } else {
        text_buf[cy][cx] = c;
        draw_char(cx * CHAR_W, cy * CHAR_H, c, FG_COLOR);
        cx++;
    }

    if (cy >= ROWS) {
        scroll();
    }

    cursor_draw();
}

/* ---------------------------------------------------------
 * Print a string.
 * --------------------------------------------------------- */
void kputs(const char *s) {
    while (*s) {
        kputc(*s++);
    }
}

/* ---------------------------------------------------------
 * Clear the screen.
 * --------------------------------------------------------- */
void console_clear(void) {
    vbe_clear(BG_COLOR);
    cx = 0;
    cy = 0;

    for (int y = 0; y < ROWS; y++)
        for (int x = 0; x < COLS; x++)
            text_buf[y][x] = ' ';
}



void kprintf(const char* format, ...) {
    // Variadic arguments
    char* arg_ptr = (char*)&format + sizeof(char*);
    const char* p = format;
    char buffer[32];
    
    while (*p) {
        if (*p == '%') {
            p++;
            switch (*p) {
                case '%':  // %% -> %
                    kputc('%');
                    break;
                    
                case 'c':  // %c -> character
                    kputc(*((char*)arg_ptr));
                    arg_ptr += sizeof(char);
                    break;
                    
                case 's':  // %s -> string
                    kputs(*((char**)arg_ptr));
                    arg_ptr += sizeof(char*);
                    break;
                    
                case 'd':  // %d -> signed integer
                case 'i':
                    itoa(*((int*)arg_ptr), buffer);
                    kputs(buffer);
                    arg_ptr += sizeof(int);
                    break;
                    
                case 'u':  // %u -> unsigned integer
                    utoa(*((unsigned int*)arg_ptr), buffer, 10);
                    kputs(buffer);
                    arg_ptr += sizeof(unsigned int);
                    break;
                    
                case 'x':  // %x -> hexadecimal integer
                    utoa(*((unsigned int*)arg_ptr), buffer, 16);
                    kputs(buffer);
                    arg_ptr += sizeof(unsigned int);
                    break;
                    
                default:  // Print unrecognized specifiers literally.
                    kputc('%');
                    kputc(*p);
                    break;
            }
        } else {
            kputc(*p);
        }
        p++;
    }
}
